// Audio and video through the FFmpeg tools found on the PATH: the details ffprobe reads of a file, an audio file's waveform and a
// video's frame.

function b32 Prog__HasExtension(String path, const String *extensions, u32 count)
{
    Index dot = StrIndexChar(path, '.', SSF_SearchBackwards);
    if (!dot.exists) return false;
    String extension = StrFrom(path, dot.value + 1);
    for (u32 i = 0; i < count; ++i) if (Prog__EqualFolded(extension, extensions[i])) return true;
    return false;
}

// TypeScript's .ts and device trees' .dts are left out, which are more often those than media; camcorders' .mts stays, rarer as TypeScript.
function b32 Prog_IsAudio(String path)
{
    const String extensions[] = { S("mp3"), S("flac"), S("wav"), S("ogg"), S("oga"), S("opus"), S("m4a"), S("aac"), S("wma"), S("aif"), S("aiff"), S("ape"),
                                  S("wv"), S("mka"), S("ac3") };
    return Prog__HasExtension(path, extensions, CArrayCount(extensions));
}

function b32 Prog_IsVideo(String path)
{
    const String extensions[] = { S("mp4"), S("mkv"), S("mov"), S("avi"), S("webm"), S("wmv"), S("flv"), S("m4v"), S("mpg"), S("mpeg"), S("m2ts"),
                                  S("mts"), S("3gp"), S("ogv") };
    return Prog__HasExtension(path, extensions, CArrayCount(extensions));
}

// What the inspector plays: audio, and video with its sound.
function b32 Prog_IsPlayable(String path) { return Prog_IsAudio(path) || Prog_IsVideo(path); }

// A number as ffprobe writes one, "48000", "5.000000" or a ratio such as a frame rate's "30000/1001"; 0 for one it does not.
function f64 Prog__MediaNumber(String text)
{
    f64 result = 0, scale = 0;
    u64 i = 0;
    for (; i < text.length && ((text.value[i] >= '0' && text.value[i] <= '9') || text.value[i] == '.'); ++i) {
        if (text.value[i] == '.') scale = 1;
        else if (scale > 0) result += (text.value[i] - '0') * (scale /= 10);
        else result = result * 10 + (text.value[i] - '0');
    }
    if (i < text.length && text.value[i] == '/') {
        f64 below = Prog__MediaNumber(StrFrom(text, i + 1));
        result = below > 0 ? result / below : 0;
    }
    return result;
}

// The value of `key` in one of ffprobe's compact lines, "key=value|key=value".
function String Prog__MediaField(String line, String key)
{
    for (u64 at = 0; at < line.length;) {
        Index bar = StrIndexChar(StrFrom(line, at), '|', SSF_CountOnFail);
        String field = StrFromTo(line, at, (i64)(at + bar.value));
        at += bar.value + 1;
        if (field.length > key.length && field.value[key.length] == '=' && StrIsEqual(StrFromTo(field, 0, (i64)key.length), key)) return StrFrom(field, key.length + 1);
    }
    return (String){0};
}

// The details ffprobe reads of the media file at `path`, a "label\tvalue" line each, with the labels in English, translated where shown;
// empty when ffprobe is not there or reads nothing. Its length in seconds goes into `seconds`, a video's frames a second into `fps`, and the
// second its times count from into `start`, which a recording cut out of a broadcast has far from 0.
function String Prog_MediaDetails(Arena *arena, String path, const P_CancelToken *cancel, f64 *seconds, f64 *fps, f64 *start)
{
    *seconds = *fps = *start = 0;
    Scratch scratch = GetScratchEx(arena);
    String arguments[] = { S("ffprobe"), S("-v"), S("error"), S("-show_entries"),
                           S("format=duration,start_time,bit_rate:stream=codec_type,codec_name,width,height,avg_frame_rate,sample_rate,channels:stream_disposition=attached_pic"), S("-of"), S("compact=p=0"), path };
    String output = {0};
    StrBuilder text = {0};
    if (P_RunCommandWith(scratch.arena, Prog_ParentPath(path), arguments, CArrayCount(arguments), NULL, 0, 10000, &output, false, cancel)) {
        ArrayStr lines = StrSplit(scratch.arena, output, '\n');
        f64 duration = 0, bitrate = 0;
        b32 video = false, audio = false;
        for (u64 i = 0; i < lines.header.count; ++i) {
            String line = lines.v[i];
            if (line.length && line.value[line.length - 1] == '\r') --line.length;
            String type = Prog__MediaField(line, S("codec_type")), codec = Prog__MediaField(line, S("codec_name"));
            // An audio file's cover comes as a video stream of one picture, which is no video.
            if (StrIsEqual(type, S("video")) && StrIsEqual(Prog__MediaField(line, S("disposition:attached_pic")), S("1"))) continue;
            if (StrIsEqual(type, S("video")) && !video) {
                video = true;
                f64 rate = Prog__MediaNumber(Prog__MediaField(line, S("avg_frame_rate")));
                *fps = rate;
                StrBuildStr(arena, &text, StrFormat(scratch.arena, "%S\t%S, %u×%u", TrMark("Video"), codec, (u32)Prog__MediaNumber(Prog__MediaField(line, S("width"))),
                                                    (u32)Prog__MediaNumber(Prog__MediaField(line, S("height")))));
                // A whole rate without decimals, as "30 fps", and NTSC's as "29.97 fps".
                if (rate > 0) StrBuildStr(arena, &text, StrFormat(scratch.arena, rate - floor(rate) < 0.005 ? ", %.0f fps" : ", %.2f fps", rate));
                StrBuildChar(arena, &text, '\n');
            } else if (StrIsEqual(type, S("audio")) && !audio) {
                audio = true;
                StrBuildStr(arena, &text, StrFormat(scratch.arena, "%S\t%S, %.1f kHz, %u ch\n", TrMark("Audio"), codec, Prog__MediaNumber(Prog__MediaField(line, S("sample_rate"))) / 1000,
                                                    (u32)Prog__MediaNumber(Prog__MediaField(line, S("channels")))));
            } else if (!type.length) {
                duration = Prog__MediaNumber(Prog__MediaField(line, S("duration")));
                *start = Prog__MediaNumber(Prog__MediaField(line, S("start_time")));
                bitrate = Prog__MediaNumber(Prog__MediaField(line, S("bit_rate")));
            }
        }
        *seconds = duration;
        if (duration > 0) {
            u32 seconds = (u32)(duration + 0.5), hours = seconds / 3600;
            String clock = hours ? StrFormat(scratch.arena, "%u:%02u:%02u", hours, seconds / 60 % 60, seconds % 60) : StrFormat(scratch.arena, "%u:%02u", seconds / 60, seconds % 60);
            StrBuildStr(arena, &text, StrFormat(scratch.arena, "%S\t%S\n", TrMark("Duration"), clock));
        }
        if (bitrate > 0) StrBuildStr(arena, &text, StrFormat(scratch.arena, "%S\t%.0f kb/s\n", TrMark("Bitrate"), bitrate / 1000));
    }
    ReleaseScratch(scratch);
    return text.buffer;
}

// A picture ffmpeg draws of the media file at `path` with `filter`, before the input with `before` (such as a time to seek to), into `image`;
// false without ffmpeg. Drawn once a run for each file and kind, into the run's folder. With `keyframe`, the video's first keyframe from that
// time on is decoded alone, which is soon there however far apart its keyframes are; false when there is none.
// It is drawn under a name of its own first, so that one stopped halfway leaves no part of a picture to be taken for the whole.
function b32 Prog__MediaPicture(Arena *arena, String path, String kind, String before, b32 keyframe, String filter, const P_CancelToken *cancel, i32 side,
                                P_Image *image, i32 *width, i32 *height)
{
    Scratch scratch = GetScratchEx(arena);
    String folder = P_RunFolder(scratch.arena);
    b32 result = false;
    if (folder.length) {
        String picture = Prog_JoinPath(scratch.arena, folder, StrFormat(scratch.arena, "%S-%016" PRIx64 ".png", kind, MapHashBytes(path.value, path.length)));
        String arguments[20];
        u32 count = 0;
        arguments[count++] = S("ffmpeg"), arguments[count++] = S("-v"), arguments[count++] = S("error"), arguments[count++] = S("-y");
        if (keyframe) arguments[count++] = S("-skip_frame"), arguments[count++] = S("nokey");
        if (before.length) arguments[count++] = S("-ss"), arguments[count++] = before;
        arguments[count++] = S("-i"), arguments[count++] = path, arguments[count++] = S("-lavfi"), arguments[count++] = filter;
        local_persist atomic_uint drawings;
        String drawing = StrFormat(scratch.arena, "%S-%u.png", StrFromTo(picture, 0, (i64)picture.length - 4), atomic_fetch_add(&drawings, 1));
        arguments[count++] = S("-frames:v"), arguments[count++] = S("1"), arguments[count++] = drawing;
        String output = {0};
        b32 drawn = P_PathExists(picture);
        if (!drawn) {
            if (P_RunCommandWith(scratch.arena, folder, arguments, count, NULL, 0, 60000, &output, true, cancel)) P_ReplaceFile(scratch.arena, drawing, picture);
            if (P_PathExists(drawing)) P_DeleteItems(scratch.arena, &drawing, 1, false, NULL);
            // Another job's drawing of the same file may have been moved there meanwhile.
            drawn = P_PathExists(picture);
        }
        result = drawn && P_LoadImageFile(arena, picture, side, image, width, height);
    }
    ReleaseScratch(scratch);
    return result;
}

// An audio file's waveform, both channels in one, its louder parts drawn taller on a clear ground.
function b32 Prog_MediaWaveform(Arena *arena, String path, const P_CancelToken *cancel, i32 side, P_Image *image, i32 *width, i32 *height)
{
    return Prog__MediaPicture(arena, path, S("wave"), (String){0}, false, S("showwavespic=s=1600x400:colors=white:split_channels=0:scale=sqrt"), cancel, side, image,
                              width, height);
}

// The video frames read last, up to Prog_FrameCacheBytes of their pixels, so that going back to a video shows its frame without starting ffmpeg
// again; the one used longest ago goes first. Each is keyed by its path and its file's time, so a video changed since is read again.
// ponytail: one lock over all of it, held while a frame is copied in or out, as the previews read one video at a time.
#define Prog_FrameCacheBytes (UINT64_C(64) << 20)
typedef struct Prog__CachedFrame {
    Arena arena;   // its pixels
    u64 key, used;
    u32 *pixels;
    i32 width, height, sourceWidth, sourceHeight;
} Prog__CachedFrame;
global struct {
    atomic_flag lock;
    Prog__CachedFrame frames[32];
    u64 bytes, clock;
} Prog__frameCache = { .lock = ATOMIC_FLAG_INIT };

function void Prog__FrameCacheLock(void) { while (atomic_flag_test_and_set_explicit(&Prog__frameCache.lock, memory_order_acquire)) {} }
function void Prog__FrameCacheUnlock(void) { atomic_flag_clear_explicit(&Prog__frameCache.lock, memory_order_release); }

function u64 Prog__FrameKey(String path, f64 duration)
{
    u64 key = MapHashBytes(path.value, path.length) ^ ((u64)P_FileModifiedTime(path) * UINT64_C(0x9E3779B97F4A7C15));
    return key ^ (u64)(duration * 1000) ^ (key == 0);
}

function b32 Prog__FrameCacheGet(Arena *arena, u64 key, P_Image *image, i32 *width, i32 *height)
{
    b32 found = false;
    Prog__FrameCacheLock();
    for (u32 i = 0; i < CArrayCount(Prog__frameCache.frames) && !found; ++i) {
        Prog__CachedFrame *frame = &Prog__frameCache.frames[i];
        if (frame->key != key || !frame->pixels) continue;
        u64 count = (u64)frame->width * (u64)frame->height;
        image->pixels = ArenaPushArrayNoZero(arena, count, u32);
        MemCopy(image->pixels, frame->pixels, count * sizeof(u32));
        image->width = frame->width, image->height = frame->height;
        *width = frame->sourceWidth, *height = frame->sourceHeight;
        frame->used = ++Prog__frameCache.clock;
        found = true;
    }
    Prog__FrameCacheUnlock();
    return found;
}

function void Prog__FrameCachePut(u64 key, const P_Image *image, i32 width, i32 height)
{
    u64 bytes = (u64)image->width * (u64)image->height * sizeof(u32);
    if (!image->pixels || bytes > Prog_FrameCacheBytes) return;
    Prog__FrameCacheLock();
    // Room for it: the frames used longest ago go until it fits, and a free slot is taken, or the oldest one's.
    for (;;) {
        Prog__CachedFrame *oldest = NULL, *empty = NULL;
        for (u32 i = 0; i < CArrayCount(Prog__frameCache.frames); ++i) {
            Prog__CachedFrame *frame = &Prog__frameCache.frames[i];
            if (!frame->pixels) { if (!empty) empty = frame; continue; }
            if (!oldest || frame->used < oldest->used) oldest = frame;
        }
        if (empty && Prog__frameCache.bytes + bytes <= Prog_FrameCacheBytes) {
            empty->pixels = ArenaPushArrayNoZero(&empty->arena, bytes / sizeof(u32), u32);
            MemCopy(empty->pixels, image->pixels, bytes);
            empty->key = key, empty->used = ++Prog__frameCache.clock;
            empty->width = image->width, empty->height = image->height, empty->sourceWidth = width, empty->sourceHeight = height;
            Prog__frameCache.bytes += bytes;
            break;
        }
        if (!oldest) break;
        Prog__frameCache.bytes -= (u64)oldest->width * (u64)oldest->height * sizeof(u32);
        ArenaRelease(&oldest->arena);
        *oldest = (Prog__CachedFrame){0};
    }
    Prog__FrameCacheUnlock();
}

// A video's frame a tenth of the way in, its first keyframe from there on, or its first in one too short to tell, for one the system has no
// picture of. One with no keyframe past there has the very frame decoded, which is slower.
function b32 Prog_MediaFrame(Arena *arena, String path, f64 duration, const P_CancelToken *cancel, i32 side, P_Image *image, i32 *width, i32 *height)
{
    u64 key = Prog__FrameKey(path, duration);
    if (Prog__FrameCacheGet(arena, key, image, width, height)) return true;
    Scratch scratch = GetScratchEx(arena);
    String at = StrFormat(scratch.arena, "%.2f", duration * 0.1);
    String filter = S("scale='min(1600,iw)':-2");
    b32 result = Prog__MediaPicture(arena, path, S("frame"), at, true, filter, cancel, side, image, width, height) ||
                 Prog__MediaPicture(arena, path, S("frame"), at, false, filter, cancel, side, image, width, height);
    ReleaseScratch(scratch);
    if (result) Prog__FrameCachePut(key, image, *width, *height);
    return result;
}

// The length of the media file at `path` in milliseconds, 0 when ffprobe does not tell.
function u64 Prog_MediaLength(Arena *arena, String path, const P_CancelToken *cancel)
{
    String arguments[] = { S("ffprobe"), S("-v"), S("error"), S("-show_entries"), S("format=duration"), S("-of"), S("csv=p=0"), path };
    String output = {0};
    Scratch scratch = GetScratchEx(arena);
    b32 read = P_RunCommandWith(scratch.arena, Prog_ParentPath(path), arguments, CArrayCount(arguments), NULL, 0, 10000, &output, false, cancel);
    u64 result = read ? (u64)(Prog__MediaNumber(output) * 1000) : 0;
    ReleaseScratch(scratch);
    return result;
}

// `seconds` as "0:42" or "1:02:03", for how long a download has left.
function String Prog__MediaClock(Arena *arena, u64 seconds)
{
    u64 hours = seconds / 3600;
    return hours ? StrFormat(arena, "%u:%02u:%02u", (u32)hours, (u32)(seconds / 60 % 60), (u32)(seconds % 60)) : StrFormat(arena, "%u:%02u", (u32)(seconds / 60), (u32)(seconds % 60));
}

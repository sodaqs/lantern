// Videos compressed, on the graphics card when it has an encoder, and audio files made into other formats, with ffmpeg.

// The graphics cards' encoders, tried in this order, then the processor's.
typedef enum Prog_Encoder {
    Prog_Encoder_Nvidia,
    Prog_Encoder_Amd,
    Prog_Encoder_Intel,
    Prog_Encoder_Software,
    Prog_Encoder_Count,
} Prog_Encoder;

// The encoder of each card for each codec (HEVC, H.264, AV1), and the processor's.
global const char *const Prog_EncoderNames[3][Prog_Encoder_Count] = {
    { "hevc_nvenc", "hevc_amf", "hevc_qsv", "libx265" },
    { "h264_nvenc", "h264_amf", "h264_qsv", "libx264" },
    { "av1_nvenc", "av1_amf", "av1_qsv", "libsvtav1" },
};

// The first encoder for `codec` that encodes here, found by encoding a moment of a plain picture with each, since FFmpeg lists the cards'
// encoders whether or not such a card is in the machine. Found once a run, on whichever thread asks first; one stopped by `cancel` is not kept.
function Prog_Encoder Prog_VideoEncoder(u32 codec, const P_CancelToken *cancel)
{
    local_persist atomic_uint found[3];
    codec = Min(codec, 2u);
    u32 known = atomic_load(&found[codec]);
    if (known) return (Prog_Encoder)(known - 1);
    Prog_Encoder result = Prog_Encoder_Software;
    Scratch scratch = GetScratch();
    for (u32 e = 0; e < Prog_Encoder_Software && !P_IsCancelled(cancel); ++e) {
        String arguments[] = { S("ffmpeg"), S("-v"), S("error"), S("-f"), S("lavfi"), S("-i"), S("color=s=256x256:d=0.1"), S("-frames:v"), S("1"), S("-c:v"),
                               StrFromCStr(Prog_EncoderNames[codec][e]), S("-f"), S("null"), S("-") };
        String output = {0};
        if (P_RunCommandWith(scratch.arena, P_RunFolder(scratch.arena), arguments, CArrayCount(arguments), NULL, 0, 20000, &output, true, cancel)) {
            result = (Prog_Encoder)e;
            break;
        }
    }
    ReleaseScratch(scratch);
    if (!P_IsCancelled(cancel)) atomic_store(&found[codec], (u32)result + 1);
    return result;
}

// Whether MP4 holds every audio track of the media file at `path` as it is, which a file without any does too.
function b32 Prog__AudioFitsMp4(Arena *arena, String path, const P_CancelToken *cancel)
{
    String arguments[] = { S("ffprobe"), S("-v"), S("error"), S("-select_streams"), S("a"), S("-show_entries"), S("stream=index,codec_name"), S("-of"), S("csv=p=0"), path };
    String output = {0};
    if (!P_RunCommandWith(arena, Prog_ParentPath(path), arguments, CArrayCount(arguments), NULL, 0, 10000, &output, false, cancel)) return false;
    const String copied[] = { S("aac"), S("mp3"), S("opus"), S("ac3"), S("eac3"), S("flac"), S("alac") };
    ArrayStr lines = StrSplit(arena, output, '\n');
    for (u64 i = 0; i < lines.header.count; ++i) {
        // "1,aac", a track's index and codec; one ffprobe does not know has no codec, and does not fit.
        String line = lines.v[i];
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        if (!line.length) continue;
        Index comma = StrIndexChar(line, ',', SSF_None);
        String codec = comma.exists ? StrFrom(line, comma.value + 1) : (String){0};
        b32 fits = false;
        for (u32 c = 0; c < CArrayCount(copied); ++c) fits |= StrIsEqual(codec, copied[c]);
        if (!fits) return false;
    }
    return true;
}

// What ffmpeg's -progress lines and messages say as they come: how far it is, at what speed, and the last message, for an error.
typedef struct Prog__Encoding {
    P_Progress *progress;
    u64 base;
    String name;
    char pending[512];
    u64 pendingLength;
    char message[256];
    u64 messageLength;
} Prog__Encoding;

function void Prog__EncodingLine(Prog__Encoding *encoding, String line)
{
    if (line.length && line.value[line.length - 1] == '\r') --line.length;
    Index equals = StrIndexChar(line, '=', SSF_None);
    String key = equals.exists ? StrFromTo(line, 0, (i64)equals.value) : (String){0}, value = equals.exists ? StrFrom(line, equals.value + 1) : (String){0};
    while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
    if (StrIsEqual(key, S("out_time_us")) && encoding->progress) {
        // Done is counted in milliseconds of video, after those of the videos before this one.
        u64 done = encoding->base + (u64)(Prog__MediaNumber(value) / 1000);
        atomic_store(&encoding->progress->doneBytes, Min(done, atomic_load(&encoding->progress->totalBytes)));
    } else if (StrIsEqual(key, S("speed")) && encoding->progress && value.length && value.value[0] != 'N') {
        Scratch scratch = GetScratch();
        P_ProgressName(encoding->progress, StrFormat(scratch.arena, "%S \u00B7 %S", encoding->name, value));
        ReleaseScratch(scratch);
    } else if (!equals.exists && line.length) {
        encoding->messageLength = Min(line.length, sizeof(encoding->message));
        MemCopy(encoding->message, line.value, encoding->messageLength);
    }
}

function void Prog__EncodingOutput(void *user, String text)
{
    Prog__Encoding *encoding = user;
    for (u64 i = 0; i < text.length; ++i) {
        char c = text.value[i];
        if (c == '\n') {
            Prog__EncodingLine(encoding, StrMake(encoding->pending, encoding->pendingLength));
            encoding->pendingLength = 0;
        } else if (encoding->pendingLength < sizeof(encoding->pending)) {
            encoding->pending[encoding->pendingLength++] = c;
        }
    }
}

// Encodes the video at `path` again into an MP4 file beside it, "<name> (compressed).mp4" or numbered past one taken, whose path goes into `placed`.
// It encodes with `codec` (HEVC, H.264 or AV1) at the constant quality `quality`, 0 best to 51, on the graphics card when one has an encoder for it.
// Every audio track goes along, copied when MP4 holds it as it is and AAC otherwise; subtitles stay behind, as MP4 holds few kinds.
// `progress` counts the video's milliseconds after `base`; a cancel or a failure leaves no output.
function P_FileError Prog_CompressVideo(Arena *arena, String path, u32 codec, u32 quality, u64 base, P_Progress *progress, const P_CancelToken *cancel, String *placed)
{
    Scratch scratch = GetScratchEx(arena);
    codec = Min(codec, 2u);
    Prog_Encoder encoder = Prog_VideoEncoder(codec, cancel);
    b32 copy = Prog__AudioFitsMp4(scratch.arena, path, cancel);
    if (P_IsCancelled(cancel)) {
        ReleaseScratch(scratch);
        return (P_FileError){ .code = 1 };
    }
    // The name is taken by an empty file just before ffmpeg starts, which another compression of the same video then numbers past.
    String folder = Prog_ParentPath(path), made = {0};
    P_FileError taken = P_CreateItem(arena, folder, StrFormat(scratch.arena, "%S (compressed).mp4", Prog__NameStem(Prog_EntryLeaf(path))), false, &made);
    if (taken.code) {
        ReleaseScratch(scratch);
        return taken;
    }
    String output = Prog_JoinPath(arena, folder, made);
    String q = StrFormat(scratch.arena, "%u", quality);
    String arguments[48];
    u32 count = 0;
#define Prog__Argument(text) (arguments[count++] = (text))
    Prog__Argument(S("ffmpeg")), Prog__Argument(S("-hide_banner")), Prog__Argument(S("-nostdin")), Prog__Argument(S("-v")), Prog__Argument(S("error")), Prog__Argument(S("-y"));
    Prog__Argument(S("-i")), Prog__Argument(path), Prog__Argument(S("-map")), Prog__Argument(S("0:v:0")), Prog__Argument(S("-map")), Prog__Argument(S("0:a?"));
    Prog__Argument(S("-c:v")), Prog__Argument(StrFromCStr(Prog_EncoderNames[codec][encoder]));
    if (encoder == Prog_Encoder_Nvidia) {
        Prog__Argument(S("-preset")), Prog__Argument(S("p6")), Prog__Argument(S("-tune")), Prog__Argument(S("hq")), Prog__Argument(S("-rc")), Prog__Argument(S("vbr"));
        Prog__Argument(S("-cq")), Prog__Argument(q), Prog__Argument(S("-b:v")), Prog__Argument(S("0"));
    } else if (encoder == Prog_Encoder_Amd) {
        Prog__Argument(S("-quality")), Prog__Argument(S("quality")), Prog__Argument(S("-rc")), Prog__Argument(S("cqp"));
        Prog__Argument(S("-qp_i")), Prog__Argument(q), Prog__Argument(S("-qp_p")), Prog__Argument(q);
        if (codec != 2) Prog__Argument(S("-qp_b")), Prog__Argument(q);
    } else if (encoder == Prog_Encoder_Intel) {
        Prog__Argument(S("-preset")), Prog__Argument(S("slower")), Prog__Argument(S("-global_quality")), Prog__Argument(q);
    } else {
        Prog__Argument(S("-crf")), Prog__Argument(q), Prog__Argument(S("-preset")), Prog__Argument(codec == 2 ? S("8") : S("medium"));
    }
    // H.264's encoders take 8 bits only; HEVC is tagged so that Apple's players take it.
    if (codec == 1) Prog__Argument(S("-pix_fmt")), Prog__Argument(S("yuv420p"));
    if (codec == 0) Prog__Argument(S("-tag:v")), Prog__Argument(S("hvc1"));
    Prog__Argument(S("-c:a")), Prog__Argument(copy ? S("copy") : S("aac"));
    if (!copy) Prog__Argument(S("-b:a")), Prog__Argument(S("192k"));
    Prog__Argument(S("-sn")), Prog__Argument(S("-movflags")), Prog__Argument(S("+faststart")), Prog__Argument(S("-progress")), Prog__Argument(S("pipe:1"));
    Prog__Argument(S("-nostats")), Prog__Argument(output);
#undef Prog__Argument
    Prog__Encoding encoding = { .progress = progress, .base = base, .name = Prog_EntryLeaf(path) };
    if (progress) P_ProgressName(progress, encoding.name);
    b32 done = P_RunCommandStream(Prog_ParentPath(output), arguments, count, true, Prog__EncodingOutput, &encoding, cancel, progress);
    P_FileError result = {0};
    if (!done) {
        P_DeleteItems(scratch.arena, &output, 1, false, NULL);
        String message = encoding.messageLength ? StrCopy(arena, StrMake(encoding.message, encoding.messageLength)) : TrMark("FFmpeg is not installed, or could not read the video");
        result = (P_FileError){ .code = 1, .message = message };
    }
    *placed = output;
    ReleaseScratch(scratch);
    return result;
}

// What audio is converted to: its name in the settings and as shown, the folder it goes into beside the files by default, its extension, and
// the encoder's arguments.
global const String Prog_AudioFormats[] = { SInit("mp3-320"), SInit("mp3-v0"), SInit("aac-256"), SInit("opus-160"), SInit("flac") };
global const String Prog_AudioFormatLabels[] = { NoTrInit("MP3 320"), NoTrInit("MP3 V0"), NoTrInit("AAC 256"), NoTrInit("Opus 160"), NoTrInit("FLAC") };
global const char *const Prog_AudioFormatFolders[] = { "MP3", "MP3", "AAC", "Opus", "FLAC" };
global const char *const Prog_AudioFormatExtensions[] = { "mp3", "mp3", "m4a", "opus", "flac" };
global const char *const Prog_AudioFormatEncoders[][4] = {
    { "libmp3lame", "-b:a", "320k" }, { "libmp3lame", "-q:a", "0" }, { "aac", "-b:a", "256k" }, { "libopus", "-b:a", "160k" }, { "flac", "-compression_level", "8" },
};

// The format the audio files `paths` are converted to: `format`, or the next one after it when all of them are in it already, as converting a
// file into its own format only loses quality.
function u32 Prog_ConvertFormat(u32 format, const String *paths, u64 count)
{
    u32 formats = (u32)CArrayCount(Prog_AudioFormats);
    format = Min(format, formats - 1);
    for (u32 tries = 0; tries < formats; ++tries, format = (format + 1) % formats) {
        String extension = StrFromCStr(Prog_AudioFormatExtensions[format]);
        b32 all = count != 0;
        for (u64 i = 0; i < count && all; ++i) all = Prog__HasExtension(paths[i], &extension, 1);
        if (!all) break;
    }
    return format;
}

// Converts the audio file at `path` to `format` into the folder `folder` beside it, made when missing, as "<name>.<extension>", numbered past
// one taken, whose path goes into `placed`. The tags go along, and the cover where the new file holds one. `progress` counts the audio's
// milliseconds after `base`; a cancel or a failure leaves no output.
function P_FileError Prog_ConvertAudio(Arena *arena, String path, u32 format, String folder, u64 base, P_Progress *progress, const P_CancelToken *cancel, String *placed)
{
    *placed = (String){0};
    format = Min(format, (u32)CArrayCount(Prog_AudioFormats) - 1);
    Scratch scratch = GetScratchEx(arena);
    String parent = Prog_ParentPath(path), into = Prog_JoinPath(scratch.arena, parent, folder), made = {0};
    P_FileError result = {0};
    if (P_PathExists(into) && !P_IsDirectory(into)) result = (P_FileError){ .code = 1, .message = TrMark("A file has the name of the folder converted audio goes into") };
    else if (!P_IsDirectory(into)) result = P_CreateItem(scratch.arena, parent, folder, true, &made);
    String extension = StrFromCStr(Prog_AudioFormatExtensions[format]);
    if (!result.code) result = P_CreateItem(arena, into, StrFormat(scratch.arena, "%S.%S", Prog__NameStem(Prog_EntryLeaf(path)), extension), false, &made);
    if (result.code) {
        ReleaseScratch(scratch);
        return result;
    }
    String output = Prog_JoinPath(arena, into, made);
    const char *const *encoder = Prog_AudioFormatEncoders[format];
    b32 cover = Prog_AudioHoldsCover(output);
    String arguments[40];
    u32 count = 0;
    // Ogg's and Opus' tags come of their audio stream, the others' of the file.
    b32 streamTags = Prog__AudioStreamTags(path);
    const String start[] = { S("ffmpeg"), S("-hide_banner"), S("-nostdin"), S("-v"), S("error"), S("-y"), S("-i"), path, S("-map"), S("0:a:0"), S("-map_metadata"),
                             streamTags ? S("0:s:a:0") : S("0") };
    for (u32 i = 0; i < CArrayCount(start); ++i) arguments[count++] = start[i];
    // A cover goes along as it is; Opus holds none.
    if (cover) {
        const String pictured[] = { S("-map"), S("0:v?"), S("-c:v"), S("copy"), S("-disposition:v"), S("attached_pic") };
        for (u32 i = 0; i < CArrayCount(pictured); ++i) arguments[count++] = pictured[i];
    }
    arguments[count++] = S("-c:a"), arguments[count++] = StrFromCStr(encoder[0]);
    arguments[count++] = StrFromCStr(encoder[1]), arguments[count++] = StrFromCStr(encoder[2]);
    // Ogg's tags are its audio stream's, which take the file's.
    if (StrIsEqual(extension, S("opus"))) arguments[count++] = S("-map_metadata:s:a:0"), arguments[count++] = streamTags ? S("0:s:a:0") : S("0:g");
    if (StrIsEqual(extension, S("mp3"))) arguments[count++] = S("-id3v2_version"), arguments[count++] = S("3");
    const String finish[] = { S("-progress"), S("pipe:1"), S("-nostats"), output };
    for (u32 i = 0; i < CArrayCount(finish); ++i) arguments[count++] = finish[i];
    Prog__Encoding encoding = { .progress = progress, .base = base, .name = Prog_EntryLeaf(path) };
    if (progress) P_ProgressName(progress, encoding.name);
    if (!P_RunCommandStream(into, arguments, count, true, Prog__EncodingOutput, &encoding, cancel, progress)) {
        P_DeleteItems(scratch.arena, &output, 1, false, NULL);
        String message = encoding.messageLength ? StrCopy(arena, StrMake(encoding.message, encoding.messageLength)) : TrMark("FFmpeg is not installed, or could not read the file");
        result = (P_FileError){ .code = 1, .message = message };
    } else {
        *placed = output;
    }
    ReleaseScratch(scratch);
    return result;
}

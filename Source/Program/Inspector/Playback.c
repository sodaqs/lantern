// Audio and video as they play: decoded by ffmpeg for the platform's sound, a video's frames ahead into a ring, and its small pictures.

// The folder converted audio goes into: `folder` as set, else the format's own.
function String Prog_AudioFolder(u32 format, String folder)
{
    return folder.length ? folder : StrFromCStr(Prog_AudioFormatFolders[Min(format, (u32)CArrayCount(Prog_AudioFormats) - 1)]);
}

// Where a seek of five seconds from `at` goes in audio `length` long, both in milliseconds: back to the start at most, and on to half a second
// short of the end, so that what is left still plays; a length not known, 0, has no end to stop at.
function u64 Prog_SeekTarget(u64 at, u64 length, b32 back)
{
    u64 step = 5000, to = back ? (at > step ? at - step : 0) : at + step;
    if (length && to + 500 > length) to = length > 500 ? length - 500 : 0;
    return to;
}

// Whether `hash` is among the `count` in `seen` already; one that is not is added to them, which have room for it.
function b32 Prog_NoteHash(u64 *seen, u64 *count, u64 hash)
{
    for (u64 i = 0; i < *count; ++i) if (seen[i] == hash) return true;
    seen[(*count)++] = hash;
    return false;
}

// The sound ffmpeg decodes, as 16-bit stereo at 48 kHz, played as it comes at the volume set as it goes, and how far it has been heard.
#define Prog_PlayerRate 48000
typedef struct Prog__Player {
    P_Progress *progress;
    P_Audio *audio;
    const atomic_uint *volume;
    const atomic_bool *held;
    u64 start;    // milliseconds in
    P_CancelToken *stop;  // the job's, requested once the sound device is gone, which stops the decoding too
    u8 carry[4];  // a frame the last piece cut in two
    u32 carried;
} Prog__Player;

// The whole frames of what came, after the part of one the last piece left, at the volume set now, into `arena`.
function i16 *Prog__PlayerFrames(Prog__Player *player, Arena *arena, String text, u64 *frames)
{
    u64 bytes = player->carried + text.length, whole = bytes / 4;
    i16 *samples = ArenaPushArrayNoZero(arena, Max(whole * 2, (u64)1), i16);
    if (whole) {
        u8 *into = (u8 *)samples;
        MemCopy(into, player->carry, player->carried);
        MemCopy(into + player->carried, text.value, whole * 4 - player->carried);
        player->carried = (u32)(bytes - whole * 4);
        MemCopy(player->carry, text.value + text.length - player->carried, player->carried);
    } else {
        MemCopy(player->carry + player->carried, text.value, text.length);
        player->carried = (u32)bytes;
    }
    // Loudness grows as the square of the setting, which the ear hears as even steps.
    f32 level = (f32)Min(atomic_load(player->volume), 100u) / 100.0f, gain = level * level;
    for (u64 i = 0; i < whole * 2; ++i) samples[i] = (i16)((f32)samples[i] * gain);
    *frames = whole;
    return samples;
}

function void Prog__PlayerOutput(void *user, String text)
{
    Prog__Player *player = user;
    if (!player->audio) return;
    Scratch scratch = GetScratch();
    u64 frames = 0;
    i16 *samples = Prog__PlayerFrames(player, scratch.arena, text, &frames);
    // A few hundredths of a second at a time, so that how far it has been heard keeps up rather than jumping by a whole piece.
    for (u64 at = 0; at < frames; at += 1536) {
        // Held for a video's first frame, ffmpeg goes on decoding ahead into the pipe, so that the sound starts as soon as it is let go.
        while (player->held && atomic_load(player->held) && !P_IsCancelled(player->stop)) P_Sleep(1);
        // Paused, what came is kept and what is queued is held, so that the sound stops at once rather than playing on through what ffmpeg
        // wrote ahead before it was suspended; how far it has been heard holds too, and a video's frames with it.
        if (player->progress && atomic_load(&player->progress->paused)) {
            P_AudioPause(player->audio, true);
            while (atomic_load(&player->progress->paused) && !P_IsCancelled(player->stop)) P_Sleep(5);
            P_AudioPause(player->audio, false);
            if (P_IsCancelled(player->stop)) break;
        }
        u32 slice = (u32)Min(frames - at, (u64)1536);
        u64 heard = P_AudioWrite(player->audio, samples + at * 2, slice);
        if (heard == UINT64_MAX) {
            P_RequestCancel(player->stop);
            break;
        }
        if (player->progress) atomic_store(&player->progress->doneBytes, player->start + heard * 1000 / Prog_PlayerRate);
    }
    ReleaseScratch(scratch);
}

// What decodes a video for the inspector: its frames, and the job's cancel, which stops it waiting for room.
typedef struct Prog__VideoDecoding {
    Prog_VideoFrames *frames;
    const P_CancelToken *cancel;
} Prog__VideoDecoding;

// Puts what ffmpeg wrote into the ring a frame at a time, waiting while the ring is full: as long as the window takes none, ffmpeg waits
// to write, as a paused video does.
function void Prog__VideoOutput(void *user, String text)
{
    Prog__VideoDecoding *decoding = user;
    Prog_VideoFrames *video = decoding->frames;
    u64 size = (u64)video->width * (u64)video->height * 4;
    for (u64 at = 0; at < text.length;) {
        u64 written = atomic_load(&video->written);
        while (written - atomic_load(&video->taken) >= Prog_VideoRing) {
            if (P_IsCancelled(decoding->cancel)) return;
            P_Sleep(2);
        }
        u8 *slot = video->pixels + (written % Prog_VideoRing) * size;
        u64 part = Min(size - video->filled, (u64)(text.length - at));
        MemCopy(slot + video->filled, text.value + at, part);
        video->filled += part;
        at += part;
        if (video->filled == size) {
            video->filled = 0;
            atomic_store(&video->written, written + 1);
        }
    }
}

// Decodes the video at `path` for the inspector from `video->start` milliseconds in, `video->fps` frames a second at `video->width` by
// `video->height`, into its ring as the window takes them; then waits for the window to take those still in it, so that the last frames show
// too. False when ffmpeg is not there or cannot decode it. A cancel stops it at once.
function b32 Prog_PlayVideo(Arena *arena, String path, Prog_VideoFrames *video, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratchEx(arena);
    String filter = StrFormat(scratch.arena, "fps=%.3f,scale=%d:%d:flags=bilinear", video->fps, video->width, video->height);
    String arguments[] = { S("ffmpeg"), S("-hide_banner"), S("-loglevel"), S("error"), S("-nostdin"), S("-ss"), StrFormat(scratch.arena, "%.3f", (f64)video->start / 1000),
                           S("-i"), path, S("-an"), S("-sn"), S("-dn"), S("-vf"), filter, S("-pix_fmt"), S("rgba"), S("-f"), S("rawvideo"), S("-") };
    Prog__VideoDecoding decoding = { video, cancel };
    b32 result = P_RunCommandStream(Prog_ParentPath(path), arguments, CArrayCount(arguments), false, Prog__VideoOutput, &decoding, cancel, NULL);
    atomic_store(&video->ended, 1u);
    while (!P_IsCancelled(cancel) && atomic_load(&video->taken) < atomic_load(&video->written)) P_Sleep(5);
    ReleaseScratch(scratch);
    return result;
}

// The next of a video's small pictures to read from its keyframes, into `tiles`, Prog_StripBatch at most and half as many at first, which come
// sooner: spread over all of it, then between those, so that what has come covers it evenly. Their number.
function u32 Prog_StripNear(const u8 *states, u8 *tiles)
{
    u32 result = 0, most = Prog_StripBatch / 2;
    for (u32 i = 0; i < Prog_StripTiles; ++i) if (states[i]) most = Prog_StripBatch;
    for (u32 step = 128, first = 1; step; step /= 2, first = 0) {
        // Every other one was a wider step's.
        for (u32 i = first ? 0 : step; i < Prog_StripTiles && result < most; i += first ? step : 2 * step) if (!states[i]) tiles[result++] = (u8)i;
    }
    return result;
}

// Those to read from their very times, `share` seconds apart, with the pointer at `at`: the one there, or the nearest a few off that is not yet, and
// those next to it away from the pointer, a few seconds of the video in all, one after another in `tiles`. Their number.
function u32 Prog_StripExact(const u8 *states, u32 at, f64 share, u8 *tiles)
{
    u32 most = (u32)MinF64(MaxF64(Prog_StripSpanSeconds / MaxF64(share, 0.001), 1), Prog_StripBatch), from = Prog_StripTiles, result = 0;
    for (u32 off = 0; off <= 5 && from == Prog_StripTiles; ++off) {
        if (at + off < Prog_StripTiles && states[at + off] < Prog_StripTile_Exact) from = at + off;
        else if (at >= off && states[at - off] < Prog_StripTile_Exact) from = at - off;
    }
    if (from == Prog_StripTiles) return 0;
    if (from < at) for (u32 end = from; from > 0 && end - from + 1 < most && states[from - 1] < Prog_StripTile_Exact;) --from;
    for (; result < most && from + result < Prog_StripTiles && states[from + result] < Prog_StripTile_Exact; ++result) tiles[result] = (u8)(from + result);
    return result;
}

// Which of them shows for the pointer at `at`: its own from its very time, or one that near to it, else its own or the nearest there is;
// Prog_StripTiles while there is none near.
function u32 Prog_StripShown(const u8 *states, u32 at, f64 share)
{
    for (u32 pass = 0; pass < 2; ++pass) {
        for (u32 off = 0; off <= 8 && (pass || (f64)off * share <= Prog_StripSpanSeconds); ++off) {
            if (at >= off && (states[at - off] == Prog_StripTile_Exact || (pass && states[at - off] == Prog_StripTile_Near))) return at - off;
            if (at + off < Prog_StripTiles && (states[at + off] == Prog_StripTile_Exact || (pass && states[at + off] == Prog_StripTile_Near))) return at + off;
        }
    }
    return Prog_StripTiles;
}

// Reads the small pictures `tiles` asks for of the video at `path`, whose count becomes how many came, in their order. False when none did, as
// when ffmpeg is not there or cannot decode it.
function b32 Prog_ReadVideoTiles(Arena *arena, String path, Prog_VideoTiles *tiles, const P_CancelToken *cancel)
{
    Scratch scratch = GetScratchEx(arena);
    f64 share = tiles->seconds / Prog_StripTiles;
    u64 size = (u64)tiles->width * (u64)tiles->height * 4;
    String count = StrFormat(scratch.arena, "%u", tiles->count), scale = StrFormat(scratch.arena, "scale=%d:%d:flags=bilinear", tiles->width, tiles->height), output = {0};
    if (tiles->exact) {
        // One after another from the first's time. At their size it does not show that a frame nothing else needs is passed over, nor what a codec
        // smooths at last, which takes a third of the time off.
        String filter = StrFormat(scratch.arena, "fps=%u/%u:round=up:start_time=0,%S", Prog_StripTiles * 1000, (u32)MaxF64(tiles->seconds * 1000, 1), scale);
        String arguments[] = { S("ffmpeg"), S("-hide_banner"), S("-loglevel"), S("error"), S("-nostdin"), S("-skip_loop_filter"), S("all"), S("-skip_frame"), S("noref"),
                               S("-ss"), StrFormat(scratch.arena, "%.3f", ((f64)tiles->tiles[0] + 0.5) * share), S("-i"), path, S("-an"), S("-sn"), S("-dn"),
                               S("-vf"), filter, S("-frames:v"), count, S("-pix_fmt"), S("rgba"), S("-f"), S("rawvideo"), S("-") };
        P_RunCommandWith(scratch.arena, Prog_ParentPath(path), arguments, CArrayCount(arguments), NULL, 0, 20000, &output, false, cancel);
    } else {
        // One ffmpeg goes from place to place by a list of the same file, the last of them once more, as the filter gives each as the next comes.
        // Said to be hours long, the places lie so far apart that the filter gives exactly one picture for each, whether two keyframes come of it
        // or none.
        StrBuilder list = {0}, quoted = {0};
        for (u64 i = 0; i < path.length; ++i) {
            if (path.value[i] == '\'') StrBuildStr(scratch.arena, &quoted, S("'\\''"));
            else StrBuildChar(scratch.arena, &quoted, path.value[i]);
        }
        StrBuildStr(scratch.arena, &list, S("ffconcat version 1.0\n"));
        for (u32 i = 0; i <= tiles->count; ++i) {
            f64 at = tiles->start + ((f64)tiles->tiles[Min(i, tiles->count - 1)] + 0.5) * share;
            StrBuildStr(scratch.arena, &list, StrFormat(scratch.arena, "file 'file:%S'\ninpoint %.3f\noutpoint %.3f\nduration 10000\n", quoted.buffer, at, at + 0.001));
        }
        String filter = StrFormat(scratch.arena, "fps=1/10000:round=near:start_time=0,%S", scale);
        String arguments[] = { S("ffmpeg"), S("-hide_banner"), S("-loglevel"), S("error"), S("-threads"), S("1"), S("-skip_frame"), S("nokey"), S("-protocol_whitelist"), S("file,pipe"),
                               S("-f"), S("concat"), S("-safe"), S("0"), S("-i"), S("pipe:0"), S("-an"), S("-sn"), S("-dn"),
                               S("-vf"), filter, S("-frames:v"), count, S("-pix_fmt"), S("rgba"), S("-f"), S("rawvideo"), S("-") };
        P_RunCommandInput(scratch.arena, Prog_ParentPath(path), arguments, CArrayCount(arguments), list.buffer, 20000, &output, cancel);
    }
    tiles->count = (u32)Min((u64)tiles->count, output.length / size);
    tiles->pixels = ArenaPushArrayNoZero(arena, Max(tiles->count * size / 4, (u64)1), u32);
    MemCopy(tiles->pixels, output.value, tiles->count * size);
    ReleaseScratch(scratch);
    return tiles->count > 0;
}

// Plays the audio file at `path` from `start` milliseconds in, decoded by ffmpeg and played by the system's sound at `volume`, 0 to 100,
// read as it plays, keeping `progress`'s done count at the milliseconds heard; pausing `progress` pauses it, `held`, which may be NULL, holds
// it while decoding on, and a cancel stops it at once. False when ffmpeg is not there or cannot decode it, or there is no sound to play it on.
function b32 Prog_PlayAudio(Arena *arena, String path, u64 start, const atomic_uint *volume, const atomic_bool *held, P_Progress *progress, P_CancelToken *cancel)
{
    Scratch scratch = GetScratchEx(arena);
    String arguments[] = { S("ffmpeg"), S("-hide_banner"), S("-loglevel"), S("error"), S("-nostdin"), S("-ss"), StrFormat(scratch.arena, "%.3f", (f64)start / 1000),
                           S("-i"), path, S("-vn"), S("-f"), S("s16le"), S("-ac"), S("2"), S("-ar"), StrFormat(scratch.arena, "%u", Prog_PlayerRate), S("-") };
    Prog__Player player = { .progress = progress, .audio = P_AudioOpen(arena, Prog_PlayerRate, 2), .volume = volume, .held = held, .start = start, .stop = cancel };
    b32 result = player.audio && P_RunCommandStream(Prog_ParentPath(path), arguments, CArrayCount(arguments), false, Prog__PlayerOutput, &player, cancel, progress);
    // To its end, what is queued is heard first.
    P_AudioClose(player.audio, result && !P_IsCancelled(cancel));
    ReleaseScratch(scratch);
    return result;
}

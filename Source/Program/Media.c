// The tags' labels, by Prog_AudioTagKeys.
global const String Prog_AudioTagLabels[Prog_AudioTagCount] = {
    TrInit("Title"), TrInit("Artist"), TrInit("Album"), TrInit("Album artist"), TrInit("Year"), TrInit("Track"), TrInit("Genre"), TrInit("Comment"),
};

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

// What yt-dlp writes as it downloads, through the lines its templates mark: the title and a playlist's count, how far each part is with
// its speed and time left and where it is written, the finished files, and its errors.
typedef struct Prog__Fetch {
    P_Progress *progress;
    Arena *arena;         // where the finished files' paths go
    ArrayStr *placed;
    u64 placedBefore;     // how many of `placed` were there before
    char pending[2048];
    u64 pendingLength;
    char title[256];
    u64 titleLength;
    char part[512];       // the part being written, removed when the download stops short
    u64 partLength;
    char message[256];
    u64 messageLength;
} Prog__Fetch;

function void Prog__FetchKeep(char *into, u64 room, u64 *length, String text)
{
    *length = Min(text.length, room);
    MemCopy(into, text.value, *length);
}

function void Prog__FetchLine(Prog__Fetch *fetch, String line)
{
    if (line.length && line.value[line.length - 1] == '\r') --line.length;
    Scratch scratch = GetScratch();
    // The lines the app asked yt-dlp to print, each after its marker; the progress one's marker is a prefix of none of the others.
    String title = S("LANTERNTITLE "), done = S("LANTERNDONE "), item = S("LANTERNITEM "), progress = S("LANTERN ");
    if (line.length > title.length && Prog__StartsAt(line, 0, title)) {
        Prog__FetchKeep(fetch->title, sizeof(fetch->title), &fetch->titleLength, StrFrom(line, title.length));
        if (fetch->progress) P_ProgressName(fetch->progress, StrMake(fetch->title, fetch->titleLength));
    } else if (line.length > done.length && Prog__StartsAt(line, 0, done)) {
        ArrayPush(fetch->arena, *fetch->placed, StrCopy(fetch->arena, StrFrom(line, done.length)));
        fetch->partLength = 0;
        if (fetch->progress) atomic_store(&fetch->progress->doneItems, fetch->placed->header.count - fetch->placedBefore);
    } else if (line.length > item.length && Prog__StartsAt(line, 0, item)) {
        // A playlist's video count, "NA" for a video alone.
        u64 count = (u64)Prog__MediaNumber(StrFrom(line, item.length));
        if (fetch->progress && count > 1) atomic_store(&fetch->progress->totalItems, count);
    } else if (line.length > progress.length && Prog__StartsAt(line, 0, progress)) {
        // Downloaded, total, estimated total, speed and seconds left, "NA" for those not known yet, then the part's name, which may hold spaces.
        String fields[5] = {0}, rest = StrFrom(line, progress.length);
        for (u32 i = 0; i < 5; ++i) {
            Index space = StrIndexChar(rest, ' ', SSF_CountOnFail);
            fields[i] = StrFromTo(rest, 0, (i64)space.value);
            rest = StrFrom(rest, Min(space.value + 1, rest.length));
        }
        Prog__FetchKeep(fetch->part, sizeof(fetch->part), &fetch->partLength, rest);
        if (fetch->progress) {
            u64 total = (u64)Prog__MediaNumber(fields[1]);
            if (!total) total = (u64)Prog__MediaNumber(fields[2]);
            atomic_store(&fetch->progress->totalBytes, total);
            atomic_store(&fetch->progress->doneBytes, Min((u64)Prog__MediaNumber(fields[0]), total));
            StrBuilder name = {0};
            StrBuildStr(scratch.arena, &name, fetch->titleLength ? StrMake(fetch->title, fetch->titleLength) : rest);
            f64 speed = Prog__MediaNumber(fields[3]);
            if (speed > 0) StrBuildStr(scratch.arena, &name, StrFormat(scratch.arena, " \u00B7 %S/s", Prog_FormatSize(scratch.arena, (u64)speed)));
            if (fields[4].length && fields[4].value[0] != 'N') StrBuildStr(scratch.arena, &name, StrFormat(scratch.arena, " \u00B7 %S", Prog__MediaClock(scratch.arena, (u64)Prog__MediaNumber(fields[4]))));
            P_ProgressName(fetch->progress, name.buffer);
        }
    } else if (line.length > 7 && StrIsEqual(StrFromTo(line, 0, 7), S("ERROR: "))) {
        Prog__FetchKeep(fetch->message, sizeof(fetch->message), &fetch->messageLength, StrFrom(line, 7));
    }
    ReleaseScratch(scratch);
}

function void Prog__FetchOutput(void *user, String text)
{
    Prog__Fetch *fetch = user;
    for (u64 i = 0; i < text.length; ++i) {
        char c = text.value[i];
        if (c == '\n') {
            Prog__FetchLine(fetch, StrMake(fetch->pending, fetch->pendingLength));
            fetch->pendingLength = 0;
        } else if (fetch->pendingLength < sizeof(fetch->pending)) {
            fetch->pending[fetch->pendingLength++] = c;
        }
    }
}

// Whether `text` is a web address yt-dlp may download from: http or https, without spaces.
function b32 Prog_IsWebUrl(String text)
{
    b32 web = (text.length > 8 && Prog__EqualFolded(StrFromTo(text, 0, 8), S("https://"))) || (text.length > 7 && Prog__EqualFolded(StrFromTo(text, 0, 7), S("http://")));
    return web && !StrIndexChar(text, ' ', SSF_None).exists && !StrIndexChar(text, '\n', SSF_None).exists;
}

// Downloads the video at the web address `url` into `folder` with yt-dlp, at its best quality as MP4, or with `audio` its sound alone as MP3,
// named after its title; with `playlist`, the address of a video in a playlist downloads all of it, as a playlist's own address always does.
// The finished files go into `placed`; a video that fails is passed over, a cancel or a failure leaves no part behind, and it fails only when
// nothing came down.
function P_FileError Prog_DownloadUrl(Arena *arena, String url, String folder, b32 audio, b32 playlist, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed)
{
    Scratch scratch = GetScratchEx(arena);
    String arguments[32];
    u32 count = 0;
#define Prog__Argument(text) (arguments[count++] = (text))
    Prog__Argument(S("yt-dlp")), Prog__Argument(S("--encoding")), Prog__Argument(S("utf-8")), Prog__Argument(S("--newline")), Prog__Argument(S("--no-colors"));
    Prog__Argument(playlist ? S("--yes-playlist") : S("--no-playlist")), Prog__Argument(S("--progress")), Prog__Argument(S("--no-simulate"));
    if (audio) {
        Prog__Argument(S("-f")), Prog__Argument(S("ba/b")), Prog__Argument(S("-x")), Prog__Argument(S("--audio-format")), Prog__Argument(S("mp3"));
        Prog__Argument(S("--audio-quality")), Prog__Argument(S("0"));
    } else {
        Prog__Argument(S("-f")), Prog__Argument(S("bv*+ba/b")), Prog__Argument(S("--merge-output-format")), Prog__Argument(S("mp4"));
    }
    Prog__Argument(S("--progress-template"));
    Prog__Argument(S("download:LANTERN %(progress.downloaded_bytes)s %(progress.total_bytes)s %(progress.total_bytes_estimate)s %(progress.speed)s %(progress.eta)s %(progress.tmpfilename)s"));
    Prog__Argument(S("--print")), Prog__Argument(S("before_dl:LANTERNITEM %(playlist_count)s"));
    Prog__Argument(S("--print")), Prog__Argument(S("before_dl:LANTERNTITLE %(title)s"));
    Prog__Argument(S("--print")), Prog__Argument(S("after_move:LANTERNDONE %(filepath)s"));
    Prog__Argument(S("-o")), Prog__Argument(S("%(title)s.%(ext)s")), Prog__Argument(S("--")), Prog__Argument(url);
#undef Prog__Argument
    Prog__Fetch *fetch = ArenaPushStruct(scratch.arena, Prog__Fetch);
    fetch->progress = progress;
    fetch->arena = arena;
    fetch->placed = placed;
    fetch->placedBefore = placed->header.count;
    if (progress) {
        atomic_store(&progress->totalItems, 1);
        P_ProgressName(progress, url);
    }
    P_RunCommandStream(folder, arguments, count, true, Prog__FetchOutput, fetch, cancel, progress);
    // The part of a video that stopped short is removed; a finished one's is gone by then.
    // Only a part's file in the folder itself, as the name comes from the video's title, which a page could make look like a line of its own.
    String leaf = StrMake(fetch->part, fetch->partLength);
    b32 bare = !StrIndexChar(leaf, '/', SSF_None).exists && !StrIndexChar(leaf, '\\', SSF_None).exists;
    if (bare && leaf.length > 5 && StrIsEqual(StrFrom(leaf, leaf.length - 5), S(".part"))) {
        String part = Prog_JoinPath(scratch.arena, folder, leaf);
        if (P_PathExists(part)) P_DeleteItems(scratch.arena, &part, 1, false, NULL);
    }
    P_FileError result = {0};
    if (placed->header.count == fetch->placedBefore) {
        String message = fetch->messageLength ? StrCopy(arena, StrMake(fetch->message, fetch->messageLength)) : TrMark("yt-dlp is not installed, or found nothing to download there");
        result = (P_FileError){ .code = 1, .message = message };
    }
    ReleaseScratch(scratch);
    return result;
}

function b32 Prog_IsMagnet(String text)
{
    return text.length > 8 && Prog__EqualFolded(StrFromTo(text, 0, 8), S("magnet:?"));
}

// Whether `text` is a torrent Aria2 Next downloads: a magnet link, or a .torrent file or web address.
function b32 Prog_IsTorrent(String text)
{
    if (Prog_IsMagnet(text)) return true;
    return text.length > 8 && Prog__EqualFolded(StrFrom(text, text.length - 8), S(".torrent")) && !StrIndexChar(text, '\n', SSF_None).exists;
}

// A size as Aria2 Next writes one, "263.0MiB" or "1.4GiB", in bytes; 0 for one no disk holds.
function u64 Prog__TorrentBytes(String text)
{
    f64 number = Prog__MediaNumber(text);
    u64 unit = 1;
    if (StrIndexChar(text, 'K', SSF_None).exists) unit = UINT64_C(1) << 10;
    else if (StrIndexChar(text, 'M', SSF_None).exists) unit = UINT64_C(1) << 20;
    else if (StrIndexChar(text, 'G', SSF_None).exists) unit = UINT64_C(1) << 30;
    else if (StrIndexChar(text, 'T', SSF_None).exists) unit = UINT64_C(1) << 40;
    f64 bytes = number * (f64)unit;
    return bytes > 0 && bytes < 1e18 ? (u64)bytes : 0;
}

// A time as Aria2 Next writes one, "1h5m30s", in seconds.
function u64 Prog__TorrentSeconds(String text)
{
    u64 result = 0, number = 0;
    for (u64 i = 0; i < text.length; ++i) {
        char c = text.value[i];
        if (c >= '0' && c <= '9') number = number * 10 + (u64)(c - '0');
        else result += number * (c == 'h' ? 3600 : c == 'm' ? 60 : 1), number = 0;
    }
    return result;
}

// What Aria2 Next writes as it downloads: its readout of how far it is, "[#gid 30.0MiB/263.0MiB(11%) CN:31 DL:22.0MiB ETA:10s]", a line a
// second, the finished download's path, or its name for a torrent, and why one failed.
typedef struct Prog__Torrent {
    P_Progress *progress;
    String name;
    char pending[1024];
    u64 pendingLength;
    char done[1024];
    u64 doneLength;
    char message[256];
    u64 messageLength;
} Prog__Torrent;

function void Prog__TorrentLine(Prog__Torrent *torrent, String line)
{
    while (line.length && line.value[0] == ' ') line = StrFrom(line, 1);
    Index notice = StrIndexStr(line, NoTr("[notice] Download complete: "), SSF_None);
    // "[notice] Download <gid> failed: <why>" of a download, and what stops it before one starts.
    Index error = StrIndexStr(line, S("[error] "), SSF_None), early = StrIndexStr(line, NoTr("Exception caught: "), SSF_None);
    Index failed = StrIndexStr(line, NoTr("[notice] Download "), SSF_None).exists ? StrIndexStr(line, S(" failed: "), SSF_None) : (Index){0};
    if (notice.exists) {
        Prog__FetchKeep(torrent->done, sizeof(torrent->done), &torrent->doneLength, StrFrom(line, notice.value + 28));
    } else if (failed.exists) {
        Prog__FetchKeep(torrent->message, sizeof(torrent->message), &torrent->messageLength, StrFrom(line, failed.value + 9));
    } else if (error.exists || early.exists) {
        Prog__FetchKeep(torrent->message, sizeof(torrent->message), &torrent->messageLength, StrFrom(line, error.exists ? error.value + 8 : early.value + 18));
    } else if (line.length > 2 && line.value[0] == '[' && line.value[1] == '#' && torrent->progress) {
        Scratch scratch = GetScratch();
        StrBuilder name = {0};
        StrBuildStr(scratch.arena, &name, torrent->name);
        // The peers go last, as the least of what a card cut short leaves out.
        String peers = {0};
        u64 at = StrIndexChar(line, ' ', SSF_CountOnFail).value + 1;
        for (String rest = StrFrom(line, Min(at, line.length)); rest.length;) {
            Index space = StrIndexChar(rest, ' ', SSF_CountOnFail);
            String field = StrFromTo(rest, 0, (i64)space.value);
            rest = StrFrom(rest, Min(space.value + 1, rest.length));
            if (field.length && field.value[field.length - 1] == ']') --field.length;
            Index slash = StrIndexChar(field, '/', SSF_None);
            if (slash.exists && !StrIndexChar(field, ':', SSF_None).exists) {
                u64 total = Prog__TorrentBytes(StrFrom(field, slash.value + 1));
                atomic_store(&torrent->progress->totalBytes, total);
                atomic_store(&torrent->progress->doneBytes, Min(Prog__TorrentBytes(StrFromTo(field, 0, (i64)slash.value)), total));
            } else if (field.length > 3 && StrIsEqual(StrFromTo(field, 0, 3), S("DL:"))) {
                StrBuildStr(scratch.arena, &name, StrFormat(scratch.arena, " \u00B7 %S/s", Prog_FormatSize(scratch.arena, Prog__TorrentBytes(StrFrom(field, 3)))));
            } else if (field.length > 3 && StrIsEqual(StrFromTo(field, 0, 3), S("CN:"))) {
                peers = StrFormat(scratch.arena, " \u00B7 %S %S", StrFrom(field, 3), S("peers"));
            } else if (field.length > 4 && StrIsEqual(StrFromTo(field, 0, 4), S("ETA:"))) {
                StrBuildStr(scratch.arena, &name, StrFormat(scratch.arena, " \u00B7 %S", Prog__MediaClock(scratch.arena, Prog__TorrentSeconds(StrFrom(field, 4)))));
            }
        }
        if (peers.length) StrBuildStr(scratch.arena, &name, peers);
        P_ProgressName(torrent->progress, name.buffer);
        ReleaseScratch(scratch);
    }
}

function void Prog__TorrentOutput(void *user, String text)
{
    Prog__Torrent *torrent = user;
    // A carriage return ends a line as a newline does: Windows' lines end with both.
    for (u64 i = 0; i < text.length; ++i) {
        char c = text.value[i];
        if (c == '\n' || c == '\r') {
            Prog__TorrentLine(torrent, StrMake(torrent->pending, torrent->pendingLength));
            torrent->pendingLength = 0;
        } else if (torrent->pendingLength < sizeof(torrent->pending)) {
            torrent->pending[torrent->pendingLength++] = c;
        }
    }
}

// The bytes of the bencoded string at `at` in `b`, its length, a colon and them; {0} where there is none.
function String Prog__BencodeString(String b, u64 at)
{
    u64 length = 0, digits = 0;
    for (; at < b.length && b.value[at] >= '0' && b.value[at] <= '9' && digits < 18; ++at, ++digits) length = length * 10 + (u64)(b.value[at] - '0');
    if (!digits || at >= b.length || b.value[at] != ':' || length > b.length - at - 1) return (String){0};
    return StrMake(b.value + at + 1, length);
}

// Where the bencoded value at `at` in `b` ends, or 0 for one that is not whole; lists and dictionaries nest at most 64 deep.
function u64 Prog__BencodeEnd(String b, u64 at, u32 depth)
{
    if (at >= b.length || depth > 64) return 0;
    char c = b.value[at];
    if (c == 'i') {
        Index end = StrIndexChar(StrFrom(b, at), 'e', SSF_None);
        return end.exists ? at + end.value + 1 : 0;
    }
    if (c == 'l' || c == 'd') {
        for (++at; at < b.length && b.value[at] != 'e';) {
            at = Prog__BencodeEnd(b, at, depth + 1);
            if (!at) return 0;
        }
        return at < b.length ? at + 1 : 0;
    }
    String text = Prog__BencodeString(b, at);
    return text.value ? (u64)(text.value - b.value) + text.length : 0;
}

// The bencoded number at `at`, a size, which is never below zero.
function u64 Prog__BencodeNumber(String b, u64 at)
{
    u64 result = 0;
    if (at >= b.length || b.value[at] != 'i') return 0;
    for (++at; at < b.length && b.value[at] >= '0' && b.value[at] <= '9'; ++at) result = result * 10 + (u64)(b.value[at] - '0');
    return result;
}

// Where the value under `key` in the bencoded dictionary at `at` starts, or 0 without one.
function u64 Prog__BencodeFind(String b, u64 at, String key)
{
    if (at >= b.length || b.value[at] != 'd') return 0;
    for (u64 p = at + 1; p < b.length && b.value[p] != 'e';) {
        String name = Prog__BencodeString(b, p);
        if (!name.value) return 0;
        u64 value = (u64)(name.value - b.value) + name.length;
        if (StrIsEqual(name, key)) return value;
        p = Prog__BencodeEnd(b, value, 1);
        if (!p) return 0;
    }
    return 0;
}

// The text under `key` in the dictionary at `at`, or its UTF-8 copy under `utf8` where an old client wrote its own code page in the plain one.
function u64 Prog__BencodeFindText(String b, u64 at, String key, String utf8)
{
    u64 found = Prog__BencodeFind(b, at, utf8);
    return found ? found : Prog__BencodeFind(b, at, key);
}

// A name or a step of a file's path that stays inside the torrent's folder: none of ".", "..", nothing, or a slash.
function b32 Prog__TorrentPart(String part)
{
    if (!part.length || StrIsEqual(part, S(".")) || StrIsEqual(part, S(".."))) return false;
    // A backslash is a separator on Windows only; elsewhere it is a character of the name, as in "AC\DC".
#if defined(_WIN32)
    b32 backslash = true;
#else
    b32 backslash = false;
#endif
    for (u64 i = 0; i < part.length; ++i) if (part.value[i] == '/' || (backslash && part.value[i] == '\\')) return false;
    return true;
}

function b32 Prog_ReadTorrent(Arena *arena, String bytes, Prog_TorrentInfo *info)
{
    *info = (Prog_TorrentInfo){0};
    // Checked whole first, so that what follows reads only values that end.
    if (!Prog__BencodeEnd(bytes, 0, 0)) return false;
    u64 at = Prog__BencodeFind(bytes, 0, S("info"));
    if (!at) return false;
    info->name = StrCopy(arena, Prog__BencodeString(bytes, Prog__BencodeFindText(bytes, at, S("name"), S("name.utf-8"))));
    // Names that would step out of the download's folder, which removing a stopped download's files would follow, make no torrent.
    if (!Prog__TorrentPart(info->name)) return false;
    u64 files = Prog__BencodeFind(bytes, at, S("files"));
    if (!files) {
        // One file, which the name names.
        u64 length = Prog__BencodeFind(bytes, at, S("length"));
        if (!length || !info->name.length) return false;
        info->files = ArenaPushArray(arena, 1, Prog_TorrentFile);
        info->files[0] = (Prog_TorrentFile){ .path = info->name, .size = Prog__BencodeNumber(bytes, length) };
        info->fileCount = 1;
        info->single = true;
        info->size = info->files[0].size;
        return true;
    }
    if (bytes.value[files] != 'l') return false;
    u32 count = 0;
    for (u64 p = files + 1; bytes.value[p] != 'e'; p = Prog__BencodeEnd(bytes, p, 1)) ++count;
    info->files = ArenaPushArray(arena, Max(count, 1u), Prog_TorrentFile);
    for (u64 p = files + 1; bytes.value[p] != 'e'; p = Prog__BencodeEnd(bytes, p, 1)) {
        Prog_TorrentFile *file = &info->files[info->fileCount++];
        file->size = Prog__BencodeNumber(bytes, Prog__BencodeFind(bytes, p, S("length")));
        String attributes = Prog__BencodeString(bytes, Prog__BencodeFind(bytes, p, S("attr")));
        file->pad = StrIndexChar(attributes, 'p', SSF_None).exists;
        u64 path = Prog__BencodeFindText(bytes, p, S("path"), S("path.utf-8"));
        StrBuilder joined = {0};
        for (u64 q = path + 1; path && bytes.value[path] == 'l' && bytes.value[q] != 'e'; q = Prog__BencodeEnd(bytes, q, 2)) {
            String part = Prog__BencodeString(bytes, q);
            if (!Prog__TorrentPart(part)) return false;
            if (joined.buffer.length) StrBuildStr(arena, &joined, S("/"));
            StrBuildStr(arena, &joined, part);
        }
        file->path = joined.buffer;
        info->size += file->size;
    }
    return info->fileCount > 0;
}

function String Prog_TorrentSelection(Arena *arena, const Prog_TorrentInfo *info, const b8 *skip)
{
    StrBuilder text = {0};
    b32 all = true;
    for (u32 i = 0; i < info->fileCount;) {
        if (skip[i] || info->files[i].pad) {
            all = false;
            ++i;
            continue;
        }
        u32 last = i;
        while (last + 1 < info->fileCount && !skip[last + 1] && !info->files[last + 1].pad) ++last;
        if (text.buffer.length) StrBuildStr(arena, &text, S(","));
        StrBuildStr(arena, &text, last > i ? StrFormat(arena, "%u-%u", i + 1, last + 1) : StrFormat(arena, "%u", i + 1));
        i = last + 1;
    }
    return all ? (String){0} : text.buffer;
}

function void Prog_TorrentSkip(String selection, const Prog_TorrentInfo *info, b8 *skip)
{
    for (u32 i = 0; i < info->fileCount; ++i) skip[i] = selection.length > 0 || info->files[i].pad;
    for (String rest = selection; rest.length;) {
        Index comma = StrIndexChar(rest, ',', SSF_CountOnFail);
        String range = StrFromTo(rest, 0, (i64)comma.value);
        rest = StrFrom(rest, Min(comma.value + 1, rest.length));
        Index dash = StrIndexChar(range, '-', SSF_None);
        u64 first = 0, last = 0;
        String from = dash.exists ? StrFromTo(range, 0, (i64)dash.value) : range, to = dash.exists ? StrFrom(range, dash.value + 1) : range;
        for (u64 i = 0; i < from.length && from.value[i] >= '0' && from.value[i] <= '9'; ++i) first = first * 10 + (u64)(from.value[i] - '0');
        for (u64 i = 0; i < to.length && to.value[i] >= '0' && to.value[i] <= '9'; ++i) last = last * 10 + (u64)(to.value[i] - '0');
        for (u64 i = first; i && i <= last && i <= info->fileCount; ++i) skip[i - 1] = false;
    }
}

function b32 Prog_TorrentResumeDone(String resume, const u64 *sizes, u64 count, u64 *done)
{
    Scratch scratch = GetScratch();
    Prog_TorrentInfo info = {0};
    b32 result = Prog_ReadTorrent(scratch.arena, resume, &info) && info.fileCount == count;
    for (u64 i = 0; result && i < count; ++i) result = info.files[i].size == sizes[i];
    if (result) {
        // The bits of the pieces that are there, the first one highest.
        String pieces = Prog__BencodeString(resume, Prog__BencodeFind(resume, 0, S("pieces")));
        u64 length = Prog__BencodeNumber(resume, Prog__BencodeFind(resume, Prog__BencodeFind(resume, 0, S("info")), S("piece length")));
        result = length && length <= UINT64_C(1) << 30;
        for (u64 i = 0, start = 0; result && i < count; start += sizes[i], ++i) {
            u64 end = start + sizes[i];
            done[i] = 0;
            for (u64 piece = start / length; piece * length < end && piece / 8 < pieces.length; ++piece) {
                if ((u8)pieces.value[piece / 8] & (0x80 >> (piece % 8))) done[i] += Min(end, (piece + 1) * length) - Max(start, piece * length);
            }
        }
    }
    ReleaseScratch(scratch);
    return result;
}

// A part of a torrent's path as Aria2 Next names it: what a file's name cannot hold as an underscore, slashes and the characters that show
// nothing or turn the text around left out, no dot or space at its end on Windows, and one of 240 characters, or bytes on Linux, cut there but
// for a short extension. One that would step out of its folder without what is left out is an underscore.
function String Prog__TorrentPartName(Arena *arena, String part)
{
    u8 *text = ArenaPushArray(arena, part.length + 1, u8);
    u64 length = 0, counted = 0;
    b32 extension = false;
#if defined(_WIN32)
    b32 windows = true;
#else
    b32 windows = false;
#endif
    for (u64 at = 0; at < part.length;) {
        u64 start = at;
        rune c = StrDecodeUtf8(part, &at);
        if (c == '/' || c == '\\' || c == 0x061C || c == 0xFEFF || IsBetween(c, 0x200B, 0x200F) || IsBetween(c, 0x202A, 0x202E) || IsBetween(c, 0x2060, 0x2064) || IsBetween(c, 0x2066, 0x2069)) continue;
        b32 broken = c == 0xFFFD && at - start == 1, forbidden = windows && (c == '?' || c == '<' || c == '>' || c == '"' || c == '|' || c == '*' || c == ':');
        if (broken || forbidden || c < 32 || IsBetween(c, 0x7F, 0x9F)) {
            // One for all the bytes that would follow, where the text is not UTF-8.
            u8 lead = (u8)part.value[start];
            if (broken) at = Min(start + (lead < 0xC0 || lead >= 0xFC ? 1 : lead >= 0xF8 ? 5 : lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : 2), part.length);
            text[length++] = '_', ++counted;
            continue;
        }
        MemCopy(text + length, part.value + start, at - start);
        length += at - start;
        counted += windows ? 1 : at - start;
        if (counted >= 240 && !extension) {
            u64 dot = part.length - 1, least = Max(part.length > 10 ? part.length - 10 : 0, start);
            while (dot > least && part.value[dot] != '.') --dot;
            if (dot <= least) break;
            extension = true;
            at = dot;
        }
    }
    b32 dots = length <= 2;
    for (u64 i = 0; i < length; ++i) dots = dots && text[i] == '.';
    while (windows && length && (text[length - 1] == '.' || text[length - 1] == ' ')) --length;
    return dots || !length ? S("_") : StrMake((const char *)text, length);
}

function String Prog_TorrentFilePath(Arena *arena, const Prog_TorrentInfo *info, String folder, u32 file)
{
    String result = Prog_JoinPath(arena, folder, Prog__TorrentPartName(arena, info->name));
    if (info->single) return result;
    for (String rest = info->files[file].path; rest.length;) {
        Index slash = StrIndexChar(rest, '/', SSF_CountOnFail);
        result = Prog_JoinPath(arena, result, Prog__TorrentPartName(arena, StrFromTo(rest, 0, (i64)slash.value)));
        rest = StrFrom(rest, Min(slash.value + 1, rest.length));
    }
    return result;
}

// The 16 hex digits Aria2 Next knows the download of `source` by, the same each time it runs and never all zeros.
function String Prog__TorrentId(Arena *arena, String source)
{
    return StrFormat(arena, "%016" PRIx64, Max(MapHashBytes(source.value, source.length), UINT64_C(1)));
}

function String Prog_TorrentState(Arena *arena, String cache, String source)
{
    return cache.length ? StrFormat(arena, "%S/%S", Prog_JoinPath(arena, cache, NoTr("Torrents")), Prog__TorrentId(arena, source)) : (String){0};
}

function String Prog_TorrentResume(Arena *arena, String cache, String source)
{
    return cache.length ? StrFormat(arena, "%S/bittorrent/torrents/%S.fastresume", Prog_TorrentState(arena, cache, source), Prog__TorrentId(arena, source)) : (String){0};
}

// The folder Aria2 Next keeps how far the download of `source` is in, made when it is not there; empty where it cannot be.
function String Prog__MakeTorrentState(Arena *arena, String cache, String source)
{
    String state = Prog_TorrentState(arena, cache, source), all = Prog_ParentPath(state), made = {0};
    if (!state.length || P_PathExists(state)) return state;
    // Another download may be making the folder of them all right now, which leaves this one a numbered folder that is not needed.
    if (!P_PathExists(all) && !P_CreateItem(arena, cache, Prog_EntryLeaf(all), true, &made).code && !StrIsEqual(made, Prog_EntryLeaf(all))) {
        String other = Prog_JoinPath(arena, cache, made);
        P_DeleteItems(arena, &other, 1, false, NULL);
    }
    return P_CreateItem(arena, all, Prog_EntryLeaf(state), true, &made).code ? (String){0} : state;
}

// Lets go of what Aria2 Next kept of a download into `folder` that is over: its state, and the file beside what came down that holds the ends
// of files left out, whose pieces the chosen ones share.
function void Prog__DropTorrentState(Arena *arena, String cache, String source, String folder)
{
    String gone[2] = { Prog_TorrentState(arena, cache, source) }, resume = {0};
    u64 count = 1;
    if (!gone[0].length || !P_PathExists(gone[0])) return;
    if (P_ReadFile(arena, Prog_TorrentResume(arena, cache, source), &resume) && Prog__BencodeEnd(resume, 0, 0)) {
        // Named by the torrent's info hash, the first 20 bytes of the newer kind when it has one, which is all zeros when not.
        String hash = Prog__BencodeString(resume, Prog__BencodeFind(resume, 0, S("info-hash2")));
        b32 newer = false;
        for (u64 i = 0; i < hash.length; ++i) newer |= hash.value[i] != 0;
        if (!newer) hash = Prog__BencodeString(resume, Prog__BencodeFind(resume, 0, S("info-hash")));
        StrBuilder name = {0};
        StrBuildStr(arena, &name, S("."));
        for (u64 i = 0; i < Min(hash.length, (u64)20); ++i) StrBuildStr(arena, &name, StrFormat(arena, "%02x", (u32)(u8)hash.value[i]));
        StrBuildStr(arena, &name, S(".parts"));
        String parts = Prog_JoinPath(arena, folder, name.buffer);
        if (hash.length >= 20 && P_PathExists(parts)) gone[count++] = parts;
    }
    P_DeleteItems(arena, gone, count, false, NULL);
}

function void Prog_DiscardTorrent(Arena *arena, String cache, String source, String folder)
{
    Scratch scratch = GetScratchEx(arena);
    String state = Prog_TorrentState(scratch.arena, cache, source), bytes = {0};
    Prog_TorrentInfo info = {0};
    if (state.length && P_PathExists(Prog_JoinPath(scratch.arena, state, S(Prog__TorrentMark))) && P_ReadFile(scratch.arena, source, &bytes) && Prog_ReadTorrent(scratch.arena, bytes, &info)) {
        ArrayStr gone = {0};
        for (u32 i = 0; i < info.fileCount; ++i) {
            String path = Prog_TorrentFilePath(scratch.arena, &info, folder, i);
            if (P_PathExists(path)) ArrayPush(scratch.arena, gone, path);
        }
        if (gone.header.count) P_DeleteItems(scratch.arena, gone.v, gone.header.count, false, NULL);
        // Then the folders that held them, up to the torrent's own, each only once nothing else is in it.
        String top = Prog_JoinPath(scratch.arena, folder, Prog__TorrentPartName(scratch.arena, info.name));
        for (u32 i = 0; !info.single && i < info.fileCount; ++i) {
            String at = Prog_ParentPath(Prog_TorrentFilePath(scratch.arena, &info, folder, i));
            for (; at.length >= top.length && P_PathExists(at); at = Prog_ParentPath(at)) {
                P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, at, NULL);
                if (listing.errorCode || listing.files.header.count) break;
                P_DeleteItems(scratch.arena, &at, 1, false, NULL);
            }
        }
    }
    Prog__DropTorrentState(scratch.arena, cache, source, folder);
    ReleaseScratch(scratch);
}

function void Prog_TidyTorrents(Arena *arena, String cache, const String *sources, u64 count)
{
    Scratch scratch = GetScratchEx(arena);
    String all = Prog_JoinPath(scratch.arena, cache, NoTr("Torrents"));
    P_DirectoryResult listing = {0};
    if (cache.length && P_PathExists(all)) listing = P_EnumerateDirectory(scratch.arena, all, NULL);
    for (u64 i = 0; !listing.errorCode && i < listing.files.header.count; ++i) {
        const P_File *file = &listing.files.v[i];
        b32 keep = P_NowUnix() - file->modifiedTimeUnix < 30 * 86400;
        for (u64 s = 0; !keep && s < count; ++s) keep = StrIsEqual(file->name, Prog__TorrentId(scratch.arena, sources[s]));
        String path = Prog_JoinPath(scratch.arena, all, file->name);
        if (!keep) P_DeleteItems(scratch.arena, &path, 1, false, NULL);
    }
    ReleaseScratch(scratch);
}

// The arguments every run of Aria2 Next takes, for a download into `folder` that keeps how far it is in `state`, into `arguments`; how many.
function u32 Prog__AriaArguments(Arena *arena, String *arguments, String folder, String state, String source)
{
    u32 count = 0;
    arguments[count++] = S("aria2-next");
    arguments[count++] = StrFormat(arena, "--dir=%S", folder);
    if (state.length) arguments[count++] = StrFormat(arena, "--state-dir=%S", state);
    arguments[count++] = StrFormat(arena, "--gid=%S", Prog__TorrentId(arena, source));
    arguments[count++] = S("--state-save-interval=5");
    arguments[count++] = S("--seed-time=0");
    arguments[count++] = S("--follow-torrent=false");
    // Without a port opened on the router, which closing takes a quarter of a minute more once all is down.
    arguments[count++] = S("--bt-port-mapping=false");
    arguments[count++] = S("--summary-interval=0");
    arguments[count++] = S("--console-log-level=notice");
    arguments[count++] = S("--enable-color=false");
    arguments[count++] = S("--file-allocation=none");
    arguments[count++] = S("--show-console-readout=true");
    return count;
}

// Downloads the torrent file `source` into `folder` with Aria2 Next, only the files `selection` names when it names any, without seeding after.
// What came down goes into `placed`. How far it is is kept in the folder `cache` every few seconds, so that a quit keeps what is down already,
// which downloading it again goes on from.
function P_FileError Prog_DownloadTorrent(Arena *arena, String cache, String source, String folder, String selection, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed)
{
    Scratch scratch = GetScratchEx(arena);
    b32 begins = !P_PathExists(Prog_TorrentState(scratch.arena, cache, source));
    String state = Prog__MakeTorrentState(scratch.arena, cache, source), bytes = {0}, top = {0}, arguments[16];
    Prog_TorrentInfo info = {0};
    if (P_ReadFile(scratch.arena, source, &bytes) && Prog_ReadTorrent(scratch.arena, bytes, &info)) top = Prog_JoinPath(scratch.arena, folder, Prog__TorrentPartName(scratch.arena, info.name));
    if (begins && state.length && top.length) {
        b32 there = P_PathExists(top);
        if (there && !info.single) {
            there = false;
            for (u32 i = 0; !there && i < info.fileCount; ++i) there = P_PathExists(Prog_TorrentFilePath(scratch.arena, &info, folder, i));
        }
        if (!there) P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state, S(Prog__TorrentMark)), source);
    }
    u32 count = Prog__AriaArguments(scratch.arena, arguments, folder, state, source);
    if (selection.length) arguments[count++] = StrFormat(scratch.arena, "--select-file=%S", selection);
    arguments[count++] = S("--");
    arguments[count++] = source;
    Prog__Torrent *torrent = ArenaPushStruct(scratch.arena, Prog__Torrent);
    torrent->progress = progress;
    torrent->name = Prog__NameStem(Prog_EntryLeaf(source));
    if (progress) {
        atomic_store(&progress->totalItems, 1);
        P_ProgressName(progress, torrent->name);
    }
    b32 done = P_RunCommandStream(folder, arguments, count, true, Prog__TorrentOutput, torrent, cancel, progress);
    P_FileError result = {0};
    if (done) {
        if (top.length && P_PathExists(top)) ArrayPush(arena, *placed, StrCopy(arena, top));
        if (progress) atomic_store(&progress->doneItems, 1);
        Prog__DropTorrentState(scratch.arena, cache, source, folder);
    } else {
        String message = torrent->messageLength ? StrCopy(arena, StrMake(torrent->message, torrent->messageLength)) : TrMark("Aria2 Next is not installed, or could not download the torrent");
        result = (P_FileError){ .code = 1, .message = message };
        // One that failed before it began keeps nothing to go on from.
        if (!P_IsCancelled(cancel) && !P_PathExists(Prog_TorrentResume(scratch.arena, cache, source))) Prog__DropTorrentState(scratch.arena, cache, source, folder);
    }
    ReleaseScratch(scratch);
    return result;
}

// A torrent's name made fit for a file's: the characters Windows forbids and line breaks as underscores, no dot or space at its end, and a
// little over 200 bytes at most, cut between characters.
function String Prog__TorrentFileName(Arena *arena, String name)
{
    u64 length = Min(name.length, (u64)200);
    while (length && length < name.length && ((u8)name.value[length] & 0xC0) == 0x80) --length;
    u8 *text = ArenaPushArray(arena, length + 1, u8);
    for (u64 i = 0; i < length; ++i) {
        u8 c = (u8)name.value[i];
        text[i] = c < 32 || c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*' ? '_' : c;
    }
    while (length && (text[length - 1] == '.' || text[length - 1] == ' ')) --length;
    String result = length ? StrMake((const char *)text, length) : NoTr("Torrent");
    // A name the system would refuse for a new file, as a device's such as CON on Windows, is none.
    return P_NameError(arena, StrFormat(arena, "%S.torrent", result)).code ? NoTr("Torrent") : result;
}

// The bencoded value at `at` as it is written.
function String Prog__BencodeWhole(String b, u64 at)
{
    u64 end = Prog__BencodeEnd(b, at, 0);
    return end ? StrMake(b.value + at, end - at) : (String){0};
}

// The .torrent of a magnet link, made of what Aria2 Next keeps of its download, `resume`: the metadata its peers gave, with the trackers and
// the web addresses the link names; empty until they gave it.
function String Prog__MagnetTorrent(Arena *arena, String resume)
{
    if (!Prog__BencodeEnd(resume, 0, 0)) return (String){0};
    u64 info = Prog__BencodeFind(resume, 0, S("info")), trackers = Prog__BencodeFind(resume, 0, S("trackers")), seeds = Prog__BencodeFind(resume, 0, S("url-list"));
    if (!info || resume.value[info] != 'd') return (String){0};
    StrBuilder result = {0};
    StrBuildStr(arena, &result, S("d"));
    // The trackers are lists of them by how soon each is asked, the very first of which goes alone too, for programs that know only one.
    if (trackers && resume.value[trackers] == 'l' && resume.value[trackers + 1] == 'l' && Prog__BencodeString(resume, trackers + 2).length) {
        StrBuildStr(arena, &result, S("8:announce"));
        StrBuildStr(arena, &result, Prog__BencodeWhole(resume, trackers + 2));
        StrBuildStr(arena, &result, S("13:announce-list"));
        StrBuildStr(arena, &result, Prog__BencodeWhole(resume, trackers));
    }
    StrBuildStr(arena, &result, S("4:info"));
    StrBuildStr(arena, &result, Prog__BencodeWhole(resume, info));
    if (seeds && resume.value[seeds] == 'l' && resume.value[seeds + 1] != 'e') {
        StrBuildStr(arena, &result, S("8:url-list"));
        StrBuildStr(arena, &result, Prog__BencodeWhole(resume, seeds));
    }
    StrBuildStr(arena, &result, S("e"));
    return result.buffer;
}

// Writes a magnet link's .torrent, `bytes`, into `folder` under the torrent's name; its path, or that of the file of that name already there
// with the same bytes, and empty when it cannot be written.
function String Prog__SaveMagnetTorrent(Arena *arena, String folder, String bytes)
{
    Prog_TorrentInfo info = {0};
    String there = {0};
    if (!bytes.length) return (String){0};
    Prog_ReadTorrent(arena, bytes, &info);
    String stem = Prog__TorrentFileName(arena, info.name), path = Prog_JoinPath(arena, folder, StrFormat(arena, "%S.torrent", stem));
    if (P_ReadFile(arena, path, &there) && StrIsEqual(there, bytes)) return path;
    path = Prog_JoinPath(arena, folder, Prog__FreeName(arena, folder, stem, S(".torrent")));
    return !P_WriteFile(arena, path, bytes).code ? path : (String){0};
}

function P_FileError Prog_FetchTorrent(Arena *arena, String cache, String source, String folder, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed)
{
    Scratch scratch = GetScratchEx(arena);
    b32 magnet = Prog_IsMagnet(source);
    String state = Prog__MakeTorrentState(scratch.arena, cache, source), arguments[16];
    u32 count = Prog__AriaArguments(scratch.arena, arguments, magnet && state.length ? state : folder, state, source);
    // A magnet link's download is over once its files are known, as it is to take a file no torrent has: it keeps the metadata it got, which
    // its .torrent is made of, and ends.
    if (magnet) arguments[count++] = S("--select-file=2147483647");
    arguments[count++] = S("--");
    arguments[count++] = source;
    Prog__Torrent *torrent = ArenaPushStruct(scratch.arena, Prog__Torrent);
    torrent->progress = progress;
    torrent->name = magnet ? TrMark("Magnet link") : Prog__NameStem(Prog_EntryLeaf(source));
    if (progress) {
        atomic_store(&progress->totalItems, 1);
        P_ProgressName(progress, torrent->name);
    }
    b32 done = P_RunCommandStream(folder, arguments, count, true, Prog__TorrentOutput, torrent, cancel, progress);
    String file = {0}, resume = {0};
    if (magnet && !P_IsCancelled(cancel) && P_ReadFile(scratch.arena, Prog_TorrentResume(scratch.arena, cache, source), &resume)) {
        file = Prog__SaveMagnetTorrent(scratch.arena, folder, Prog__MagnetTorrent(scratch.arena, resume));
    } else if (done && !magnet && torrent->doneLength) {
        file = StrMake(torrent->done, torrent->doneLength);
    }
    Prog__DropTorrentState(scratch.arena, cache, source, folder);
    P_FileError result = {0};
    if (file.length) {
        ArrayPush(arena, *placed, StrCopy(arena, file));
        if (progress) atomic_store(&progress->doneItems, 1);
    } else {
        String message = torrent->messageLength ? StrCopy(arena, StrMake(torrent->message, torrent->messageLength)) : TrMark("Aria2 Next is not installed, or could not fetch the torrent");
        result = (P_FileError){ .code = 1, .message = message };
    }
    ReleaseScratch(scratch);
    return result;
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

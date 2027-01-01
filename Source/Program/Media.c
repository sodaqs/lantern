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

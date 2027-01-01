// Downloads: a web address with yt-dlp, and a torrent with Aria2 Next.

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

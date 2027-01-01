// A .torrent file: its files read, those ticked, and how much of each is there.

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

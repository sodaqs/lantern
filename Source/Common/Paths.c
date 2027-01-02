// Paths as strings: joined, taken apart and compared, and the names the systems do not take.

function String Prog_JoinPath(Arena *arena, String path, String name)
{
    // This PC's and the Recycle Bin's items are named by their whole paths, and the Network's computers by their servers'.
    if (StrIsEqual(path, Prog_ThisPC) || P_IsTrashFolder(path)) return StrCopy(arena, name);
    if (path.length && StrIsEqual(path, P_NetworkFolder())) return StrFormat(arena, "//%S", name);
    return StrFormat(arena, "%S%s%S", path, path.length && path.value[path.length - 1] == '/' ? "" : "/", name);
}

// Why `name` cannot be an item's new name on any system, or nothing: a separator, a name of dots alone, or one of spaces alone, which
// is all but invisible in a list; what else the system refuses, P_NameError says.
function String Prog_NameProblem(String name)
{
    b32 spaces = name.length > 0;
    for (u64 i = 0; i < name.length && spaces; ++i) spaces = name.value[i] == ' ';
    if (spaces) return TrMark("A name can't be only spaces");
    if (StrIndexChar(name, '/', SSF_None).exists) return TrMark("A name can't contain /");
    if (StrIsEqual(name, S(".")) || StrIsEqual(name, S(".."))) return TrMark("A name can't be . or ..");
    return (String){0};
}

// The last component of an entry's name, which in an expanded listing is a path.
function String Prog_EntryLeaf(String name)
{
    Index slash = StrIndexChar(name, '/', SSF_SearchBackwards);
    return slash.exists ? StrFromTo(name, slash.value + 1, (i64)name.length) : name;
}

// The folder an entry is in, relative to the shown folder; empty for its own items.
function String Prog_EntryParent(String name)
{
    Index slash = StrIndexChar(name, '/', SSF_SearchBackwards);
    return slash.exists ? StrFromTo(name, 0, (i64)slash.value) : (String){0};
}

// The scheme's length with its "://", or 0 for a path or anything else without one.
function u64 Prog_SchemeLength(String text)
{
    Index scheme = StrIndexStr(text, S("://"), SSF_None);
    if (!scheme.exists || scheme.value < 2) return 0;
    for (u64 i = 0; i < scheme.value; ++i) {
        u8 c = Prog_FoldAscii((u8)text.value[i]);
        if (!((c >= 'a' && c <= 'z') || (i && ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.')))) return 0;
    }
    return scheme.value + 3;
}

// The part of a server's address, or of a path on it, that names the server; the whole of any other path.
function String Prog_ServerRoot(String address)
{
    u64 scheme = Prog_SchemeLength(address);
    if (!scheme) return address;
    return StrFromTo(address, 0, (i64)(scheme + StrIndexChar(StrFrom(address, scheme), '/', SSF_CountOnFail).value));
}

function String Prog_ParentPath(String path)
{
    u64 root = 1;
    if (path.length >= 3 && path.value[1] == ':' && path.value[2] == '/') {
        root = 3;
    } else if (path.length >= 2 && path.value[0] == '/' && path.value[1] == '/') {
        u64 start = 2;
        u32 components = 2;
        if (path.length >= 4 && path.value[2] == '?' && path.value[3] == '/') {
            start = 4;
            components = 1;
            if (path.length >= 8 && Prog_FoldAscii((u8)path.value[4]) == 'u' && Prog_FoldAscii((u8)path.value[5]) == 'n' && Prog_FoldAscii((u8)path.value[6]) == 'c' && path.value[7] == '/') {
                start = 8;
                components = 2;
            }
        }
        root = path.length;
        for (u64 i = start; i < path.length; ++i) {
            if (path.value[i] == '/' && --components == 0) {
                root = i + 1;
                break;
            }
        }
    } else if (P_IsServerPath(path)) {
        root = Min(Prog_ServerRoot(path).length + 1, path.length);
    }
    u64 end = path.length;
    while (end > root && path.value[end - 1] == '/') --end;
    while (end > root && path.value[end - 1] != '/') --end;
    if (end > root) --end;
    return StrMake(path.value, end);
}

// Whether `path` is `root` or inside it.
function b32 Prog_IsUnder(String path, String root)
{
    if (!root.length || path.length < root.length || !StrIsEqual(StrFromTo(path, 0, (i64)root.length), root)) return false;
    return path.length == root.length || root.value[root.length - 1] == '/' || path.value[root.length] == '/';
}

// Where `path` is after the items `from` moved to `to`: in the place of the one it was or was inside, else where it was.
function String Prog_MovedPath(Arena *arena, String path, const String *from, const String *to, u64 count)
{
    // An item merged into one already there has no place of its own, and what was under it is left as it was.
    for (u64 m = 0; m < count; ++m) if (to[m].length && Prog_IsUnder(path, from[m])) return StrFormat(arena, "%S%S", to[m], StrFrom(path, from[m].length));
    return path;
}

// The user's home folder; empty when there is none.
function String Prog_HomePath(Arena *arena)
{
    Scratch scratch = GetScratchEx(arena);
    P_ArrayPlace places = P_UserPlaces(scratch.arena);
    String result = {0};
    for (u64 i = 0; i < places.header.count && !result.length; ++i) if (places.v[i].home) result = StrCopy(arena, places.v[i].path);
    ReleaseScratch(scratch);
    return result;
}

// Whether `path` is `folder` or inside it.
function b32 Prog_PathInside(String path, String folder)
{
    if (!folder.length || path.length < folder.length || !StrIsEqual(StrFromTo(path, 0, (i64)folder.length), folder)) return false;
    return path.length == folder.length || folder.value[folder.length - 1] == '/' || path.value[folder.length] == '/';
}

// `name` without its extension, and an archive's both of .tar.gz and the like.
function String Prog_NameStem(String name)
{
    Index dot = StrIndexChar(name, '.', SSF_SearchBackwards);
    if (!dot.exists || !dot.value) return name;
    String stem = StrFromTo(name, 0, (i64)dot.value);
    if (stem.length > 4 && Prog_EqualFolded(StrFrom(stem, stem.length - 4), S(".tar"))) stem.length -= 4;
    return stem;
}

// The last component of a folder path, or the whole path for a root such as "C:/" or "/".
function String Prog_FolderName(String path)
{
    String trimmed = path;
    while (trimmed.length > 1 && trimmed.value[trimmed.length - 1] == '/' && trimmed.value[trimmed.length - 2] != ':') --trimmed.length;
    Index slash = StrIndexChar(trimmed, '/', SSF_SearchBackwards);
    return slash.exists && slash.value + 1 < trimmed.length ? StrFrom(trimmed, slash.value + 1) : trimmed;
}

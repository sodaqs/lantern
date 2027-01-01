// A computer made up for the tests: one user's folders, drives, pictures and repository, a clock that stands still and programs that always
// answer alike, so that what Lantern shows of it is the same on every machine and on any day. It lies between the platform and the program:
// while TestWorldOn, the program's calls below end here and nothing of them reaches the system; otherwise they pass through to it.

global b32 TestWorldOn;
global atomic_ullong TestWorldClock;  // what PlatformNowMicroseconds says
global String TestWorldSettings;      // what Settings.conf holds

#define TestWorldNow INT64_C(1778760000)  // 2026-05-14 12:00:00 UTC
#if defined(_WIN32)
#define TestWorldHome "C:/Users/Ann"
#define TestWorldRoot "C:/"
#define TestWorldData "D:/"
#define TestWorldUsers "/Users/"
#else
#define TestWorldHome "/home/ann"
#define TestWorldRoot "/"
#define TestWorldData "/run/media/ann/Data/"
#define TestWorldUsers "/home/"
#endif

// "~" is the home folder, "/" the system's drive and "!" the other one; a folder's path ends with a slash. What `text` a file has is its
// contents, and its size when `size` is 0.
typedef struct TestWorldFile {
    const char *path;
    u64 size;
    i32 hoursOld;
    String text;
} TestWorldFile;

global const TestWorldFile TestWorldFiles[] = {
    { "~/Desktop/", 0, 30, {0} },
    { "~/Documents/", 0, 2, {0} },
    { "~/Downloads/", 0, 5, {0} },
    { "~/Music/", 0, 400, {0} },
    { "~/Pictures/", 0, 90, {0} },
    { "~/Projects/", 0, 1, {0} },
    { "~/Videos/", 0, 700, {0} },
    { "~/Desktop/To do.txt", 0, 30, SInit("Call the bank\nWater the plants\n") },
    { "~/Documents/Taxes/", 0, 3000, {0} },
    { "~/Documents/Travel/", 0, 50, {0} },
    { "~/Documents/.drafts/", 0, 60, {0} },
    { "~/Documents/Budget 2026.xlsx", 41337, 2, {0} },
    { "~/Documents/Contract.pdf", 1887437, 26, SInit("%PDF-1.7\n") },
    { "~/Documents/Letter to the landlord about the broken window.docx", 23552, 74, {0} },
    { "~/Documents/Notes.txt", 0, 3, SInit("Shopping\n\n- bread\n- apples, two kilos\n- a very long line that goes on past the edge of the inspector, so that it has to be wrapped there or cut short\n") },
    { "~/Documents/backup.zip", 0, 8000, SInit("PK\3\4\24\0\0\0\10\0\1\2\3\4\5\6\7\10\11\0\377\376\375 and more") },
    { "~/Documents/\xD0\x9F\xD0\xBB\xD0\xB0\xD0\xBD.txt", 0, 12, SInit("\xD0\x9F\xD0\xBB\xD0\xB0\xD0\xBD\n") },
    { "~/Documents/Travel/Tickets.pdf", 90112, 51, {0} },
    { "~/Documents/Travel/Map.png", 734003, 52, {0} },
    { "~/Documents/Travel/Lisbon/", 0, 53, {0} },
    { "~/Documents/Travel/Lisbon/Hotel.txt", 0, 53, SInit("Rua Augusta 24\n") },
    { "~/Downloads/installer.exe", 73400320, 5, {0} },
    { "~/Downloads/archive.7z", 12582912, 29, {0} },
    { "~/Downloads/cube.obj", 0, 31, SInit("v 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nv 0 0 1\nv 1 0 1\nf 1 2 3 4\nf 1 2 6 5\n") },
    { "~/Downloads/two films.torrent", 0, 32, SInit("d4:infod5:filesld6:lengthi1048576e4:pathl5:a.mkveed6:lengthi2097152e4:pathl5:parts5:b.mkveee4:name9:Two films"
                                                    "12:piece lengthi16384e6:pieces20:aaaaaaaaaaaaaaaaaaaaee") },
    { "~/Downloads/Many/", 0, 6, {0} },
    { "~/Music/Song.mp3", 8388608, 401, {0} },
    { "~/Music/Interview.flac", 104857600, 402, {0} },
    { "~/Pictures/Beach.jpg", 4194304, 91, {0} },
    { "~/Pictures/City at night.jpg", 5242880, 92, {0} },
    { "~/Pictures/Forest.jpg", 3145728, 93, {0} },
    { "~/Pictures/Logo.svg", 0, 94, SInit("<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 8 8\"><path d=\"M0 0h8v8H0z\"/></svg>\n") },
    { "~/Pictures/Screenshot.png", 524288, 95, {0} },
    { "~/Videos/Mountains.mp4", 1288490188, 701, {0} },
    { "~/Videos/Sea.mkv", 880803840, 702, {0} },
    { "~/Projects/site/", 0, 1, {0} },
    { "~/Projects/site/.git/", 0, 1, {0} },
    { "~/Projects/site/.git/HEAD", 0, 1, SInit("ref: refs/heads/main\n") },
    { "~/Projects/site/src/", 0, 1, {0} },
    { "~/Projects/site/src/main.c", 0, 1, SInit("#include <stdio.h>\n\n// Says hello.\nint main(void)\n{\n\tprintf(\"Hello, %s\\n\", \"world\");\n\treturn 0;  // 0x10\n}\n") },
    { "~/Projects/site/src/new.c", 0, 1, SInit("static int unused;\n") },
    { "~/Projects/site/README.md", 0, 200, SInit("# Site\n\nA page about *nothing* with a [link](index.html).\n\n```\nmake\n```\n") },
    { "~/Projects/site/index.html", 0, 1, SInit("<!DOCTYPE html>\n<title>Site</title>\n<p class=\"a\">Hello &amp; welcome</p>\n") },
    { "~/Projects/site/notes.txt", 0, 1, SInit("later\n") },
    { TestWorldUsers, 0, 9000, {0} },
    { "/Programs/", 0, 9000, {0} },
    { "/System/", 0, 9000, {0} },
    { "/Temporary/", 0, 20, {0} },
    { "!Backups/", 0, 500, {0} },
    { "!Films/", 0, 600, {0} },
    { "!disk image.iso", 4700000000, 610, {0} },
    { "~/.lantern/", 0, 1, {0} },
    { "~/.lantern/Bookmarks.conf", 0, 1, SInit(TestWorldHome "/Documents\n" TestWorldHome "/Projects/site\n" TestWorldData "Films\n" TestWorldHome "/Gone\n") },
    { "~/.lantern/Recents.conf", 0, 1, SInit(TestWorldHome "/Projects/site\n" TestWorldHome "/Downloads\n" TestWorldHome "/Pictures\n") },
    { "~/.lantern/Groups.conf", 0, 1, SInit("0\tWork\t" TestWorldHome "/Projects\t" TestWorldHome "/Documents/Taxes\n") },
    { "~/.lantern/Evening.scheme", 0, 1, SInit("Background = #102030\nText = #F0E0D0\n") },
    { "~/.lantern/Servers.conf", 0, 1, SInit("Web\tsftp://ann@example.com:2222/var/www\t\n") },
};
// How many files "~/Downloads/Many" has, by numbers alone.
#define TestWorldMany 400

// `path` as the table has it, without a slash at its end, or nothing when it is outside this world.
function String TestWorld__Short(Arena *arena, String path)
{
    String roots[] = { S(TestWorldHome), S(TestWorldData), S(TestWorldRoot) };
    const char *marks[] = { "~", "!", "/" };
    while (path.length > 1 && path.value[path.length - 1] == '/' && !StrIsEqual(path, roots[1]) && !StrIsEqual(path, roots[2])) --path.length;
    for (u32 i = 0; i < CArrayCount(roots); ++i) {
        String root = roots[i];
        if (path.length < root.length || !StrIsEqual(StrFromTo(path, 0, (i64)root.length), root)) continue;
        if (!i && path.length > root.length && path.value[root.length] != '/') continue;
        return StrFormat(arena, "%s%S", marks[i], StrFrom(path, root.length));
    }
    return (String){0};
}

function P_File TestWorld__File(String name, const TestWorldFile *from, b32 folder)
{
    P_File result = { .name = name, .kind = folder ? P_FileKind_Directory : P_FileKind_File, .metadataValid = true, .hidden = name.length && name.value[0] == '.' };
    result.size = folder ? 0 : from->size ? from->size : from->text.length;
    result.modifiedTimeUnix = TestWorldNow - (i64)from->hoursOld * 3600;
    result.createdTimeUnix = result.modifiedTimeUnix - 86400;
    result.accessedTimeUnix = result.modifiedTimeUnix + 60;
#if defined(__linux__)
    result.mode = folder ? 0755 : 0644;
    result.links = 1;
#endif
    return result;
}

// The item at `path`; `text` is what it holds.
function b32 TestWorld__Find(String path, P_File *file, String *text)
{
    Scratch scratch = GetScratch();
    String at = TestWorld__Short(scratch.arena, path);
    b32 result = false;
    for (u64 i = 0; i < CArrayCount(TestWorldFiles) && at.length && !result; ++i) {
        String known = StrFromCStr(TestWorldFiles[i].path);
        b32 folder = known.value[known.length - 1] == '/';
        if (folder) --known.length;
        if (!StrIsEqual(known, at)) continue;
        Index slash = StrIndexChar(path, '/', SSF_SearchBackwards);
        *file = TestWorld__File(slash.exists ? StrFrom(path, slash.value + 1) : path, &TestWorldFiles[i], folder);
        *text = TestWorldFiles[i].text;
        result = true;
    }
    // What ffmpeg draws for the program is there as soon as it is asked for.
    if (!result && at.length > 10 && StrIsEqual(StrFromTo(at, 0, 6), S("~/Run/")) && StrIsEqual(StrFrom(at, at.length - 4), S(".png"))) {
        *file = TestWorld__File(StrFrom(path, path.length - (at.length - 6)), &(TestWorldFile){ .size = 4096 }, false);
        *text = (String){0};
        result = true;
    }
    if (!result && (StrIsEqual(at, S("~")) || StrIsEqual(at, S("/")) || StrIsEqual(at, S("!")))) {
        *file = TestWorld__File(path, &(TestWorldFile){0}, true);
        *text = (String){0};
        result = true;
    }
    if (!result && StrIsEqual(at, S("~/.lantern/Settings.conf")) && TestWorldSettings.length) {
        *file = TestWorld__File(S("Settings.conf"), &(TestWorldFile){ .text = TestWorldSettings }, false);
        *text = TestWorldSettings;
        result = true;
    }
    ReleaseScratch(scratch);
    return result;
}

function P_DirectoryResult TestWorld_EnumerateDirectory(Arena *arena, String path, const P_CancelToken *cancel)
{
    if (!TestWorldOn) return P_EnumerateDirectory(arena, path, cancel);
    P_DirectoryResult result = {0};
    P_File folder = {0};
    String text = {0};
    if (!TestWorld__Find(path, &folder, &text) || folder.kind != P_FileKind_Directory) {
        result.errorCode = 1;
        result.errorString = S("There is no such folder in the tests' world.");
        return result;
    }
    result.hidden = folder.hidden;
    Scratch scratch = GetScratchEx(arena);
    String at = TestWorld__Short(scratch.arena, path);
    if (at.value[at.length - 1] != '/' && at.value[at.length - 1] != '!') at = StrFormat(scratch.arena, "%S/", at);
    for (u64 i = 0; i < CArrayCount(TestWorldFiles); ++i) {
        String known = StrFromCStr(TestWorldFiles[i].path);
        b32 inner = known.value[known.length - 1] == '/';
        if (inner) --known.length;
        if (known.length <= at.length || !StrIsEqual(StrFromTo(known, 0, (i64)at.length), at)) continue;
        String name = StrFrom(known, at.length);
        if (StrIndexChar(name, '/', 0).exists) continue;
        ArrayPush(arena, result.files, TestWorld__File(name, &TestWorldFiles[i], inner));
    }
    if (StrIsEqual(at, S("~/Downloads/Many/"))) {
        for (u32 i = 0; i < TestWorldMany; ++i) {
            TestWorldFile numbered = { .size = 1000 + (u64)i * 37, .hoursOld = (i32)(i % 90) };
            ArrayPush(arena, result.files, TestWorld__File(StrFormat(arena, "File %03u.%s", i, i % 3 ? "txt" : "jpg"), &numbered, false));
        }
    }
    ReleaseScratch(scratch);
    return result;
}

function P_DirectoryResult TestWorld_EnumerateDirectoryWithIds(Arena *arena, String path, const P_CancelToken *cancel)
{
    return TestWorldOn ? TestWorld_EnumerateDirectory(arena, path, cancel) : P_EnumerateDirectoryWithIds(arena, path, cancel);
}

function b32 TestWorld_PathExists(String path)
{
    P_File file;
    String text;
    return TestWorldOn ? TestWorld__Find(path, &file, &text) : P_PathExists(path);
}

function b32 TestWorld_IsDirectory(String path)
{
    P_File file;
    String text;
    return TestWorldOn ? TestWorld__Find(path, &file, &text) && file.kind == P_FileKind_Directory : P_IsDirectory(path);
}

function b32 TestWorld_FileSize(String path, u64 *size)
{
    if (!TestWorldOn) return P_FileSize(path, size);
    P_File file;
    String text;
    if (!TestWorld__Find(path, &file, &text)) return false;
    *size = file.size;
    return true;
}

function i64 TestWorld_FileModifiedTime(String path)
{
    P_File file;
    String text;
    return !TestWorldOn ? P_FileModifiedTime(path) : TestWorld__Find(path, &file, &text) ? file.modifiedTimeUnix : 0;
}

function i64 TestWorld_FileCreatedTime(String path)
{
    P_File file;
    String text;
    return !TestWorldOn ? P_FileCreatedTime(path) : TestWorld__Find(path, &file, &text) ? file.createdTimeUnix : 0;
}

function P_FileError TestWorld_FileStampOf(Arena *arena, String path, P_FileStamp *stamp)
{
    if (!TestWorldOn) return P_FileStampOf(arena, path, stamp);
    P_File file;
    String text;
    if (!TestWorld__Find(path, &file, &text)) return (P_FileError){ 1, S("There is no such file in the tests' world.") };
    *stamp = (P_FileStamp){ .size = file.size, .modified = file.modifiedTimeUnix };
    return (P_FileError){0};
}

// What is at `offset` of a file of this world, `limit` bytes at most.
function b32 TestWorld__Read(Arena *arena, String path, u64 offset, u64 limit, String *contents)
{
    P_File file;
    String text;
    if (!TestWorld__Find(path, &file, &text) || file.kind != P_FileKind_File || !text.length) return false;
    *contents = offset < text.length ? StrCopy(arena, StrFromTo(text, offset, (i64)(offset + Min(limit, text.length - offset)))) : (String){0};
    return true;
}

function b32 TestWorld_ReadFile(Arena *arena, String path, String *contents)
{
    return TestWorldOn ? TestWorld__Read(arena, path, 0, UINT64_MAX, contents) : P_ReadFile(arena, path, contents);
}

function b32 TestWorld_ReadFileStart(Arena *arena, String path, u64 limit, String *contents)
{
    return TestWorldOn ? TestWorld__Read(arena, path, 0, limit, contents) : P_ReadFileStart(arena, path, limit, contents);
}

function b32 TestWorld_ReadFileAt(Arena *arena, String path, u64 offset, u64 limit, String *contents)
{
    return TestWorldOn ? TestWorld__Read(arena, path, offset, limit, contents) : P_ReadFileAt(arena, path, offset, limit, contents);
}

function b32 TestWorld_CountFolder(Arena *arena, String path, P_DirectoryTotals *totals, ArrayStr *subfolders, Arena *linkedArena, P_LinkedFiles *linked)
{
    if (!TestWorldOn) return P_CountFolder(arena, path, totals, subfolders, linkedArena, linked);
    P_DirectoryResult listing = TestWorld_EnumerateDirectory(arena, path, NULL);
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        const P_File *file = &listing.files.v[i];
        if (file->kind == P_FileKind_Directory) {
            ++totals->folders;
            ArrayPush(arena, *subfolders, file->name);
        } else {
            ++totals->files;
            totals->bytes += file->size;
        }
    }
    return !listing.errorCode;
}

function String TestWorld_AbsolutePath(Arena *arena, String path)
{
    return TestWorldOn ? StrCopy(arena, path) : P_AbsolutePath(arena, path);
}

function b32 TestWorld_RealPath(Arena *arena, String path, String *real)
{
    if (!TestWorldOn) return P_RealPath(arena, path, real);
    *real = StrCopy(arena, path);
    return true;
}

// The clock, and the date as no system's own settings write it.
function u64 TestWorld_NowMicroseconds(void) { return TestWorldOn ? atomic_load(&TestWorldClock) : PlatformNowMicroseconds(); }
function i64 TestWorld_NowUnix(void) { return TestWorldOn ? TestWorldNow : P_NowUnix(); }
function i64 TestWorld_LocalOffset(i64 timeUnix) { return TestWorldOn ? 0 : P_LocalOffset(timeUnix); }

function String TestWorld__Date(Arena *arena, i64 timeUnix, b32 time)
{
    // Days since 0000-03-01 to a date, as in Howard Hinnant's "chrono-compatible low-level date algorithms".
    i64 days = (timeUnix - ((timeUnix % 86400) + 86400) % 86400) / 86400 + 719468, seconds = ((timeUnix % 86400) + 86400) % 86400;
    i64 era = (days >= 0 ? days : days - 146096) / 146097, day = days - era * 146097;
    i64 year = (day - day / 1460 + day / 36524 - day / 146096) / 365, ofYear = day - (365 * year + year / 4 - year / 100), month = (5 * ofYear + 2) / 153;
    u32 d = (u32)(ofYear - (153 * month + 2) / 5 + 1), m = (u32)(month < 10 ? month + 3 : month - 9), y = (u32)(year + era * 400 + (m <= 2));
    return time ? StrFormat(arena, "%04u-%02u-%02u %02u:%02u", y, m, d, (u32)(seconds / 3600), (u32)(seconds / 60 % 60)) : StrFormat(arena, "%04u-%02u-%02u", y, m, d);
}

function String TestWorld_FormatFileTime(Arena *arena, i64 timeUnix) { return TestWorldOn ? TestWorld__Date(arena, timeUnix, true) : P_FormatFileTime(arena, timeUnix); }
function String TestWorld_FormatFileDate(Arena *arena, i64 timeUnix) { return TestWorldOn ? TestWorld__Date(arena, timeUnix, false) : P_FormatFileDate(arena, timeUnix); }

function P_ArrayPlace TestWorld_UserPlaces(Arena *arena)
{
    if (!TestWorldOn) return P_UserPlaces(arena);
    P_ArrayPlace result = {0};
    ArrayPush(arena, result, ((P_Place){ .name = S("Ann"), .path = S(TestWorldHome), .home = true }));
    String names[] = { S("Desktop"), S("Documents"), S("Downloads"), S("Music"), S("Pictures"), S("Videos") };
    for (u32 i = 0; i < CArrayCount(names); ++i) ArrayPush(arena, result, ((P_Place){ .name = names[i], .path = StrFormat(arena, "%s/%S", TestWorldHome, names[i]) }));
    return result;
}

function P_ArrayPlace TestWorld_Drives(Arena *arena, b32 quick)
{
    if (!TestWorldOn) return P_Drives(arena, quick);
    P_ArrayPlace result = {0};
    ArrayPush(arena, result, ((P_Place){ .name = S("System"), .path = S(TestWorldRoot), .totalBytes = UINT64_C(512000000000), .freeBytes = UINT64_C(61000000000),
                                         .type = S("Local Disk"), .fileSystem = S("NTFS"), .id = S("SYSTEM01") }));
    ArrayPush(arena, result, ((P_Place){ .name = S("Data"), .path = S(TestWorldData), .totalBytes = UINT64_C(2000000000000), .freeBytes = UINT64_C(1400000000000),
                                         .type = S("Local Disk"), .fileSystem = S("ext4"), .id = S("DATA0002") }));
    return result;
}

function P_ArrayPlace TestWorld_CloudPlaces(Arena *arena) { return TestWorldOn ? (P_ArrayPlace){0} : P_CloudPlaces(arena); }
function P_ArrayPlace TestWorld_PinnedFolders(Arena *arena) { return TestWorldOn ? (P_ArrayPlace){0} : P_PinnedFolders(arena); }
function P_ArrayPlace TestWorld_ServerShares(Arena *arena, String server, const P_CancelToken *cancel) { return TestWorldOn ? (P_ArrayPlace){0} : P_ServerShares(arena, server, cancel); }
function ArrayStr TestWorld_SearchPlaces(Arena *arena) { return TestWorldOn ? (ArrayStr){0} : P_SearchPlaces(arena); }
function ArrayStr TestWorld_PathRoots(Arena *arena) { return TestWorldOn ? (ArrayStr){0} : P_PathRoots(arena); }
function P_DriveKind TestWorld_PathDriveKind(String path) { return TestWorldOn ? P_DriveKind_SolidState : P_PathDriveKind(path); }
function b32 TestWorld_ReadVolumeTree(Arena *arena, String root, u64 most, const P_CancelToken *cancel, P_VolumeTree *tree) { return !TestWorldOn && P_ReadVolumeTree(arena, root, most, cancel, tree); }
function String TestWorld_TrashFolder(Arena *arena) { return TestWorldOn ? S(TestWorldHome "/Trash") : P_TrashFolder(arena); }
function b32 TestWorld_TrashHasItems(void) { return TestWorldOn || P_TrashHasItems(); }
function P_ArrayTrashed TestWorld_ListTrash(Arena *arena, String path, const P_CancelToken *cancel) { return TestWorldOn ? (P_ArrayTrashed){0} : P_ListTrash(arena, path, cancel); }
function String TestWorld_RunFolder(Arena *arena) { return TestWorldOn ? S(TestWorldHome "/Run") : P_RunFolder(arena); }

// The system's choices.
function b32 TestWorld_PrefersDarkColors(void) { return TestWorldOn || P_PrefersDarkColors(); }
function b32 TestWorld_LongPathsEnabled(void) { return TestWorldOn || P_LongPathsEnabled(); }
function b32 TestWorld_DeleteAsks(String folder) { return !TestWorldOn && P_DeleteAsks(folder); }
function b32 TestWorld_WinEKeyWaits(void) { return !TestWorldOn && P_WinEKeyWaits(); }
function b32 TestWorld_IconThemeChanged(void) { return !TestWorldOn && P_IconThemeChanged(); }
function b32 TestWorld_OpensInApp(String path) { return !TestWorldOn && P_OpensInApp(path); }
function b32 TestWorld_CanInstall(void) { return TestWorldOn || P_CanInstall(); }
function P_Install TestWorld_InstallState(Arena *arena) { return TestWorldOn ? (P_Install){ .folder = S(TestWorldHome "/Programs/Lantern") } : P_InstallState(arena); }
function String TestWorld_SystemLanguage(Arena *arena) { return TestWorldOn ? S("") : P_SystemLanguage(arena); }
function String TestWorld_EnvironmentValue(Arena *arena, String name) { return TestWorldOn ? (String){0} : P_EnvironmentValue(arena, name); }
function b32 TestWorld_ProgramFound(String name) { return TestWorldOn || P_ProgramFound(name); }
function b32 TestWorld_DirectoryWatchStart(P_DirectoryWatch *watch, String path, P_JobWakeCallback *wake, void *user) { return !TestWorldOn && P_DirectoryWatchStart(watch, path, wake, user); }
function b32 TestWorld_DirectoryWatchStartTree(P_DirectoryWatch *watch, String path, P_JobWakeCallback *wake, void *user) { return !TestWorldOn && P_DirectoryWatchStartTree(watch, path, wake, user); }

// git and ffprobe answer, and ffmpeg, whose pictures TestWorld__Find knows; every other program fails.
function b32 TestWorld__Run(Arena *arena, const String *arguments, u32 count, String *output)
{
    String all = {0};
    Scratch scratch = GetScratchEx(arena);
    for (u32 i = 0; i < count; ++i) all = StrFormat(scratch.arena, "%S %S", all, arguments[i]);
    local_persist const struct { String program, word, answer; } answers[] = {
        { SInit("git"), SInit("rev-list"), SInit("1\t2\n") },
        { SInit("git"), SInit("status"), SInit(" M index.html\0?? notes.txt\0A  src/new.c\0") },
        { SInit("git"), SInit("diff"), SInit("README.md\0") },
        { SInit("git"), SInit("for-each-ref"), SInit("design\nmain\n") },
        { SInit("ffprobe"), SInit(".mp4"), SInit("codec_type=video|codec_name=h264|width=1920|height=1080|avg_frame_rate=30/1|disposition:attached_pic=0\n"
                                                 "codec_type=audio|codec_name=aac|sample_rate=48000|channels=2|disposition:attached_pic=0\nduration=754.5|start_time=0|bit_rate=13660000\n") },
        { SInit("ffprobe"), SInit(".mp3"), SInit("codec_type=audio|codec_name=mp3|sample_rate=44100|channels=2|disposition:attached_pic=0\nduration=209.7|start_time=0|bit_rate=320000\n") },
        { SInit("ffmpeg"), SInit(".png"), SInit("") },
    };
    b32 result = false;
    for (u32 i = 0; i < CArrayCount(answers) && !result; ++i) {
        result = count && StrIsEqual(arguments[0], answers[i].program) && StrIndexStr(all, answers[i].word, SSF_None).exists;
        if (result) *output = answers[i].answer;
    }
    ReleaseScratch(scratch);
    return result;
}

function b32 TestWorld_RunCommand(Arena *arena, String directory, const String *arguments, u32 count, u32 timeout, String *output, b32 errors)
{
    return TestWorldOn ? TestWorld__Run(arena, arguments, count, output) : P_RunCommand(arena, directory, arguments, count, timeout, output, errors);
}

function b32 TestWorld_RunCommandWith(Arena *arena, String directory, const String *arguments, u32 count, const String *environment, u32 environmentCount, u32 timeout,
                                      String *output, b32 errors, const P_CancelToken *cancel)
{
    return TestWorldOn ? TestWorld__Run(arena, arguments, count, output)
                       : P_RunCommandWith(arena, directory, arguments, count, environment, environmentCount, timeout, output, errors, cancel);
}

function b32 TestWorld_RunCommandInput(Arena *arena, String directory, const String *arguments, u32 count, String input, u32 timeout, String *output, const P_CancelToken *cancel)
{
    return !TestWorldOn && P_RunCommandInput(arena, directory, arguments, count, input, timeout, output, cancel);
}

function b32 TestWorld_RunCommandStream(String directory, const String *arguments, u32 count, b32 errors, P_CommandOutput *output, void *user, const P_CancelToken *cancel, P_Progress *progress)
{
    return !TestWorldOn && P_RunCommandStream(directory, arguments, count, errors, output, user, cancel, progress);
}

function P_Audio *TestWorld_AudioOpen(Arena *arena, u32 rate, u32 channels) { return TestWorldOn ? NULL : P_AudioOpen(arena, rate, channels); }

// Pictures, each a plain color of its path's.
function b32 TestWorld__Picture(Arena *arena, String path, i32 width, i32 height, P_Image *image)
{
    u32 color = 0xFF000000u | (u32)(MapHashBytes(path.value, path.length) & 0xFFFFFF);
    *image = (P_Image){ .pixels = ArenaPushArray(arena, (u64)width * (u64)height, u32), .width = width, .height = height };
    for (i32 i = 0; i < width * height; ++i) image->pixels[i] = color;
    return true;
}

function b32 TestWorld__IsPicture(String path)
{
    String kinds[] = { S(".jpg"), S(".png"), S(".svg"), S(".pdf") };
    b32 result = false;
    for (u32 i = 0; i < CArrayCount(kinds); ++i) result |= path.length > kinds[i].length && StrIsEqual(StrFrom(path, path.length - kinds[i].length), kinds[i]);
    return result && TestWorld_PathExists(path);
}

function b32 TestWorld_LoadImageFile(Arena *arena, String path, i32 maxSide, P_Image *image, i32 *sourceWidth, i32 *sourceHeight)
{
    if (!TestWorldOn) return P_LoadImageFile(arena, path, maxSide, image, sourceWidth, sourceHeight);
    if (!TestWorld__IsPicture(path)) return false;
    *sourceWidth = 1600, *sourceHeight = 1000;
    i32 width = Min(1600, maxSide);
    return TestWorld__Picture(arena, path, width, width * 5 / 8, image);
}

function b32 TestWorld_LoadImageDraft(Arena *arena, String path, i32 side, P_Image *image, i32 *sourceWidth, i32 *sourceHeight)
{
    return !TestWorldOn && P_LoadImageDraft(arena, path, side, image, sourceWidth, sourceHeight);
}

function b32 TestWorld_LoadFileThumbnail(Arena *arena, String path, P_FileKind kind, i32 size, b32 thumbnailOnly, const P_CancelToken *cancel, P_Image *image)
{
    if (!TestWorldOn) return P_LoadFileThumbnail(arena, path, kind, size, thumbnailOnly, cancel, image);
    if (thumbnailOnly && !TestWorld__IsPicture(path)) return false;
    return TestWorld__Picture(arena, path, size, Max(size * 5 / 8, 1), image);
}

function b32 TestWorld_LoadCachedThumbnail(Arena *arena, String path, P_FileKind kind, i32 size, P_Image *image) { return !TestWorldOn && P_LoadCachedThumbnail(arena, path, kind, size, image); }

function b32 TestWorld_LoadFileIcon(Arena *arena, String path, P_FileKind kind, i32 size, f32 scale, b32 exact, P_Image *image)
{
    return TestWorldOn ? TestWorld__Picture(arena, path, size, size, image) : P_LoadFileIcon(arena, path, kind, size, scale, exact, image);
}

function b32 TestWorld_LoadAppIcon(Arena *arena, i32 size, P_Image *image) { return TestWorldOn ? TestWorld__Picture(arena, S("Lantern"), size, size, image) : P_LoadAppIcon(arena, size, image); }

function u32 TestWorld_PdfPages(Arena *arena, String path, u32 most, f32 **sizes)
{
    if (!TestWorldOn) return P_PdfPages(arena, path, most, sizes);
    u32 count = Min(most, 3u);
    *sizes = ArenaPushArray(arena, (u64)count * 2, f32);
    for (u32 i = 0; i < count; ++i) (*sizes)[i * 2] = 595, (*sizes)[i * 2 + 1] = 842;
    return count;
}

function b32 TestWorld_LoadPdfPage(Arena *arena, String path, u32 page, i32 width, P_Image *image)
{
    return TestWorldOn ? TestWorld__Picture(arena, StrFormat(arena, "%S %u", path, page), width, width * 842 / 595, image) : P_LoadPdfPage(arena, path, page, width, image);
}

function String TestWorld__Extension(String path)
{
    Index dot = StrIndexChar(path, '.', SSF_SearchBackwards);
    return dot.exists ? StrFrom(path, dot.value + 1) : (String){0};
}

function String TestWorld_FileTypeName(Arena *arena, String name, P_FileKind kind)
{
    if (!TestWorldOn) return P_FileTypeName(arena, name, kind);
    return kind == P_FileKind_Directory ? S("File folder") : kind == P_FileKind_Drive ? S("Local Disk") : StrFormat(arena, "%S file", TestWorld__Extension(name));
}

function String TestWorld_FileTypeKey(Arena *arena, String path, P_FileKind kind)
{
    return TestWorldOn ? StrFormat(arena, "type %u %S", (u32)kind, kind == P_FileKind_File ? TestWorld__Extension(path) : (String){0}) : P_FileTypeKey(arena, path, kind);
}

function String TestWorld_FileIconKey(Arena *arena, String path, P_FileKind kind) { return TestWorldOn ? TestWorld_FileTypeKey(arena, path, kind) : P_FileIconKey(arena, path, kind); }
function String TestWorld_FileThumbnailKey(Arena *arena, String path, P_FileKind kind) { return TestWorldOn ? StrFormat(arena, "thumbnail %S", path) : P_FileThumbnailKey(arena, path, kind); }

// Every archive holds the same three things.
function P_DirectoryResult TestWorld_EnumerateArchive(Arena *arena, String archive, String inner, const P_CancelToken *cancel)
{
    if (!TestWorldOn) return P_EnumerateArchive(arena, archive, inner, cancel);
    P_DirectoryResult result = {0};
    TestWorldFile old = { .size = 2048, .hoursOld = 9000 };
    if (!inner.length) ArrayPush(arena, result.files, TestWorld__File(S("Old"), &old, true));
    ArrayPush(arena, result.files, TestWorld__File(S("Read me.txt"), &old, false));
    ArrayPush(arena, result.files, TestWorld__File(S("Scan.png"), &old, false));
    return result;
}

function b32 TestWorld_ListArchive(Arena *arena, String path, u64 limit, const P_CancelToken *cancel, P_FileArray *files)
{
    if (!TestWorldOn) return P_ListArchive(arena, path, limit, cancel, files);
    *files = TestWorld_EnumerateArchive(arena, path, (String){0}, cancel).files;
    return true;
}

// The system's menu for some items, with a submenu, or for the folder itself.
function b32 TestWorld_ContextMenuOpen(Arena *arena, String directory, const String *names, u64 count, P_ContextMenu *menu)
{
    if (!TestWorldOn) return P_ContextMenuOpen(arena, directory, names, count, menu);
    P_MenuItem items[] = {
        { .label = S("Open"), .verb = S("open"), .id = 1, .isDefault = true },
        { .label = S("Open with"), .id = 2, .firstChild = 9, .childCount = 2 },
        { .separator = true },
        { .label = S("Cut"), .verb = S("cut"), .id = 3, .action = P_MenuAction_Cut },
        { .label = S("Copy"), .verb = S("copy"), .id = 4, .action = P_MenuAction_Copy },
        { .separator = true },
        { .label = S("Delete"), .verb = S("delete"), .id = 5, .action = P_MenuAction_Trash },
        { .label = S("Print"), .id = 6, .disabled = true },
        { .label = S("Properties"), .verb = S("properties"), .id = 7 },
        { .label = S("Editor"), .id = 8 },
        { .label = S("Viewer"), .id = 9 },
    };
    P_MenuItem background[] = { { .label = S("New folder"), .id = 1, .action = P_MenuAction_NewFolder }, { .label = S("Paste"), .id = 2, .action = P_MenuAction_Paste, .disabled = true } };
    const P_MenuItem *from = count ? items : background;
    u32 total = count ? CArrayCount(items) : CArrayCount(background);
    *menu = (P_ContextMenu){ .items = ArenaPushArray(arena, total, P_MenuItem), .count = total, .rootCount = count ? 9 : total };
    for (u32 i = 0; i < total; ++i) menu->items[i] = from[i];
    return true;
}

function void TestWorld_ContextMenuPrepare(String directory, const String *names, u64 count) { if (!TestWorldOn) P_ContextMenuPrepare(directory, names, count); }
function void TestWorld_ContextMenuWarm(String directory, String name) { if (!TestWorldOn) P_ContextMenuWarm(directory, name); }
function void TestWorld_ContextMenuClose(P_ContextMenu *menu) { if (!TestWorldOn) P_ContextMenuClose(menu); }

// A transfer stands still halfway while TestWorldHolds, so that its card can be seen; TestWorldHeld counts those that do.
global atomic_bool TestWorldHolds;
global atomic_uint TestWorldHeld;

function P_FileError TestWorld_TransferItems(Arena *arena, const String *paths, u64 count, String directory, b32 move, P_Progress *progress, ArrayStr *placed, const P_CancelToken *cancel)
{
    if (!TestWorldOn) return P_TransferItems(arena, paths, count, directory, move, progress, placed, cancel);
    if (atomic_load(&TestWorldHolds) && progress) {
        atomic_store(&progress->totalBytes, 1000000000);
        atomic_store(&progress->doneBytes, 400000000);
        atomic_store(&progress->totalItems, 5);
        atomic_store(&progress->doneItems, 2);
        P_ProgressName(progress, S("Mountains.mp4"));
        atomic_fetch_add(&TestWorldHeld, 1);
        while (atomic_load(&TestWorldHolds) && !P_IsCancelled(cancel)) P_Sleep(1);
        atomic_fetch_sub(&TestWorldHeld, 1);
    }
    return (P_FileError){ 1, S("Nothing changes in the tests' world.") };
}

// What would change something, or start a program, does nothing here. What Lantern saves of its own is taken as saved.
#define TestWorld__Refuses(name, parameters, ...) \
    function P_FileError TestWorld_##name parameters { return TestWorldOn ? (P_FileError){ 1, S("Nothing changes in the tests' world.") } : P_##name(__VA_ARGS__); }
TestWorld__Refuses(ExtractArchive, (Arena *arena, String archive, String inner, const String *names, u64 count, String directory, P_Progress *progress, const P_CancelToken *cancel),
                   arena, archive, inner, names, count, directory, progress, cancel)
TestWorld__Refuses(AddToArchive, (Arena *arena, String archive, String inner, const String *paths, u64 count, u32 level, P_Progress *progress, const P_CancelToken *cancel),
                   arena, archive, inner, paths, count, level, progress, cancel)
TestWorld__Refuses(OpenPath, (Arena *arena, String path, P_FileOrder order), arena, path, order)
TestWorld__Refuses(OpenUrl, (Arena *arena, String url), arena, url)
TestWorld__Refuses(OpenFileExplorer, (Arena *arena, String path), arena, path)
TestWorld__Refuses(OpenWindow, (Arena *arena, String path, String option), arena, path, option)
TestWorld__Refuses(OpenConsole, (Arena *arena, String directory), arena, directory)
TestWorld__Refuses(Restart, (Arena *arena, String executable), arena, executable)
TestWorld__Refuses(ReplaceExecutable, (Arena *arena, String executable, String replacement), arena, executable, replacement)
TestWorld__Refuses(RenamePath, (Arena *arena, String directory, String from, String to), arena, directory, from, to)
TestWorld__Refuses(SetMode, (Arena *arena, String path, u16 mode), arena, path, mode)
TestWorld__Refuses(CreateItem, (Arena *arena, String directory, String name, b32 folder, String *created), arena, directory, name, folder, created)
TestWorld__Refuses(CreateLink, (Arena *arena, String directory, String target, String *created), arena, directory, target, created)
TestWorld__Refuses(TrashItems, (Arena *arena, const String *paths, u64 count), arena, paths, count)
TestWorld__Refuses(EmptyTrash, (Arena *arena, b32 confirm), arena, confirm)
TestWorld__Refuses(RestoreTrash, (Arena *arena, String bin, const String *paths, u64 count), arena, bin, paths, count)
TestWorld__Refuses(DeleteItems, (Arena *arena, const String *paths, u64 count, b32 confirm, const P_CancelToken *cancel), arena, paths, count, confirm, cancel)
TestWorld__Refuses(ReplaceFile, (Arena *arena, String from, String to), arena, from, to)
TestWorld__Refuses(InstallApply, (Arena *arena, b32 desktopShortcut, b32 onPath, b32 setDefault, b32 contextMenu, P_MenuLabels labels), arena, desktopShortcut, onPath, setDefault, contextMenu, labels)
TestWorld__Refuses(Uninstall, (Arena *arena), arena)
TestWorld__Refuses(ContextMenuInvoke, (Arena *arena, P_ContextMenu *menu, u32 id), arena, menu, id)
#undef TestWorld__Refuses

function P_FileError TestWorld_WriteFile(Arena *arena, String path, String contents) { return TestWorldOn ? (P_FileError){0} : P_WriteFile(arena, path, contents); }
function P_FileError TestWorld_AppendFile(Arena *arena, String path, String contents, b32 restart) { return TestWorldOn ? (P_FileError){0} : P_AppendFile(arena, path, contents, restart); }
function b32 TestWorld_StartSelf(void) { return !TestWorldOn && P_StartSelf(); }
function b32 TestWorld_SetLongPaths(b32 on) { return !TestWorldOn && P_SetLongPaths(on); }
function b32 TestWorld_DragFiles(String directory, const String *names, u64 count) { return !TestWorldOn && P_DragFiles(directory, names, count); }
function b32 TestWorld_ShowProperties(String directory, const String *names, u64 count) { return !TestWorldOn && P_ShowProperties(directory, names, count); }
function String TestWorld_PickFile(Arena *arena, String title, String kind, String patterns) { return TestWorldOn ? (String){0} : P_PickFile(arena, title, kind, patterns); }
function b32 TestWorld_RefreshInstallEntry(void) { return !TestWorldOn && P_RefreshInstallEntry(); }
function void TestWorld_RemoveStaleRunFolders(void) { if (!TestWorldOn) P_RemoveStaleRunFolders(); }
function P_ServerReply TestWorld_ServerConnect(Arena *arena, const P_ServerLogin *login, const P_CancelToken *cancel)
{
    return TestWorldOn ? (P_ServerReply){ .error = { 1, S("It asks for a password.") }, .need = P_ServerNeed_Answer, .question = S("ann@example.com's password: ") } : P_ServerConnect(arena, login, cancel);
}

function u64 TestRealNow(void) { return PlatformNowMicroseconds(); }

// From here on the program's calls come to the ones above.
#define PlatformNowMicroseconds TestWorld_NowMicroseconds
#define P_NowUnix TestWorld_NowUnix
#define P_LocalOffset TestWorld_LocalOffset
#define P_FormatFileTime TestWorld_FormatFileTime
#define P_FormatFileDate TestWorld_FormatFileDate
#define P_EnumerateDirectory TestWorld_EnumerateDirectory
#define P_EnumerateDirectoryWithIds TestWorld_EnumerateDirectoryWithIds
#define P_PathExists TestWorld_PathExists
#define P_IsDirectory TestWorld_IsDirectory
#define P_FileSize TestWorld_FileSize
#define P_FileModifiedTime TestWorld_FileModifiedTime
#define P_FileCreatedTime TestWorld_FileCreatedTime
#define P_FileStampOf TestWorld_FileStampOf
#define P_ReadFile TestWorld_ReadFile
#define P_ReadFileStart TestWorld_ReadFileStart
#define P_ReadFileAt TestWorld_ReadFileAt
#define P_CountFolder TestWorld_CountFolder
#define P_AbsolutePath TestWorld_AbsolutePath
#define P_RealPath TestWorld_RealPath
#define P_UserPlaces TestWorld_UserPlaces
#define P_Drives TestWorld_Drives
#define P_CloudPlaces TestWorld_CloudPlaces
#define P_PinnedFolders TestWorld_PinnedFolders
#define P_ServerShares TestWorld_ServerShares
#define P_SearchPlaces TestWorld_SearchPlaces
#define P_PathRoots TestWorld_PathRoots
#define P_PathDriveKind TestWorld_PathDriveKind
#define P_ReadVolumeTree TestWorld_ReadVolumeTree
#define P_TrashFolder TestWorld_TrashFolder
#define P_TrashHasItems TestWorld_TrashHasItems
#define P_ListTrash TestWorld_ListTrash
#define P_RunFolder TestWorld_RunFolder
#define P_PrefersDarkColors TestWorld_PrefersDarkColors
#define P_LongPathsEnabled TestWorld_LongPathsEnabled
#define P_DeleteAsks TestWorld_DeleteAsks
#define P_WinEKeyWaits TestWorld_WinEKeyWaits
#define P_IconThemeChanged TestWorld_IconThemeChanged
#define P_OpensInApp TestWorld_OpensInApp
#define P_CanInstall TestWorld_CanInstall
#define P_InstallState TestWorld_InstallState
#define P_SystemLanguage TestWorld_SystemLanguage
#define P_EnvironmentValue TestWorld_EnvironmentValue
#define P_ProgramFound TestWorld_ProgramFound
#define P_DirectoryWatchStart TestWorld_DirectoryWatchStart
#define P_DirectoryWatchStartTree TestWorld_DirectoryWatchStartTree
#define P_RunCommand TestWorld_RunCommand
#define P_RunCommandWith TestWorld_RunCommandWith
#define P_RunCommandInput TestWorld_RunCommandInput
#define P_RunCommandStream TestWorld_RunCommandStream
#define P_AudioOpen TestWorld_AudioOpen
#define P_LoadImageFile TestWorld_LoadImageFile
#define P_LoadImageDraft TestWorld_LoadImageDraft
#define P_LoadFileThumbnail TestWorld_LoadFileThumbnail
#define P_LoadCachedThumbnail TestWorld_LoadCachedThumbnail
#define P_LoadFileIcon TestWorld_LoadFileIcon
#define P_LoadAppIcon TestWorld_LoadAppIcon
#define P_PdfPages TestWorld_PdfPages
#define P_LoadPdfPage TestWorld_LoadPdfPage
#define P_FileTypeName TestWorld_FileTypeName
#define P_FileTypeKey TestWorld_FileTypeKey
#define P_FileIconKey TestWorld_FileIconKey
#define P_FileThumbnailKey TestWorld_FileThumbnailKey
#define P_EnumerateArchive TestWorld_EnumerateArchive
#define P_ListArchive TestWorld_ListArchive
#define P_ContextMenuOpen TestWorld_ContextMenuOpen
#define P_ContextMenuPrepare TestWorld_ContextMenuPrepare
#define P_ContextMenuWarm TestWorld_ContextMenuWarm
#define P_ContextMenuClose TestWorld_ContextMenuClose
#define P_ContextMenuInvoke TestWorld_ContextMenuInvoke
#define P_ExtractArchive TestWorld_ExtractArchive
#define P_AddToArchive TestWorld_AddToArchive
#define P_OpenPath TestWorld_OpenPath
#define P_OpenUrl TestWorld_OpenUrl
#define P_OpenFileExplorer TestWorld_OpenFileExplorer
#define P_OpenWindow TestWorld_OpenWindow
#define P_OpenConsole TestWorld_OpenConsole
#define P_Restart TestWorld_Restart
#define P_ReplaceExecutable TestWorld_ReplaceExecutable
#define P_RenamePath TestWorld_RenamePath
#define P_SetMode TestWorld_SetMode
#define P_CreateItem TestWorld_CreateItem
#define P_CreateLink TestWorld_CreateLink
#define P_TransferItems TestWorld_TransferItems
#define P_TrashItems TestWorld_TrashItems
#define P_EmptyTrash TestWorld_EmptyTrash
#define P_RestoreTrash TestWorld_RestoreTrash
#define P_DeleteItems TestWorld_DeleteItems
#define P_ReplaceFile TestWorld_ReplaceFile
#define P_InstallApply TestWorld_InstallApply
#define P_Uninstall TestWorld_Uninstall
#define P_WriteFile TestWorld_WriteFile
#define P_AppendFile TestWorld_AppendFile
#define P_StartSelf TestWorld_StartSelf
#define P_SetLongPaths TestWorld_SetLongPaths
#define P_DragFiles TestWorld_DragFiles
#define P_ShowProperties TestWorld_ShowProperties
#define P_PickFile TestWorld_PickFile
#define P_RefreshInstallEntry TestWorld_RefreshInstallEntry
#define P_RemoveStaleRunFolders TestWorld_RemoveStaleRunFolders
#define P_ServerConnect TestWorld_ServerConnect

// Archives: looked into as folders, taken out of and packed.

// The archives the inspector lists by their extension; the system is asked only for these, since it is slow to say no.
function b32 Prog_IsArchive(String path)
{
    local_persist const String extensions[] = { SInit(".zip"), SInit(".7z"), SInit(".rar"), SInit(".tar"), SInit(".tgz"), SInit(".gz"), SInit(".bz2"), SInit(".xz"), SInit(".zst"), SInit(".cab"), SInit(".jar") };
    for (u32 i = 0; i < CArrayCount(extensions); ++i) {
        String tail = path.length >= extensions[i].length ? StrFrom(path, path.length - extensions[i].length) : (String){0};
        if (Prog_EqualFolded(tail, extensions[i])) return true;
    }
    return false;
}

// Whether the file named `name` is an archive that opens as a folder.
function b32 Prog_IsArchiveName(String name)
{
    local_persist const String endings[] = {
        SInit(".zip"), SInit(".jar"), SInit(".7z"), SInit(".rar"), SInit(".tar"), SInit(".tgz"), SInit(".tar.gz"), SInit(".tbz2"), SInit(".tar.bz2"), SInit(".txz"),
        SInit(".tar.xz"), SInit(".tar.zst"), SInit(".cab"),
    };
    for (u32 i = 0; i < CArrayCount(endings); ++i) {
        if (name.length > endings[i].length && Prog_EqualFolded(StrFrom(name, name.length - endings[i].length), endings[i])) return true;
    }
    return false;
}

// Splits a path that goes into an archive, "C:/x/a.zip/docs", into the archive file and the path inside it, empty at its top; false for any
// other. Only the names are read, so a folder merely named like an archive is told apart by Prog_InArchive, which looks at the disk.
function b32 Prog_ArchiveSplit(String path, String *archive, String *inner)
{
    // One on a server opens as any other file there, from a copy.
    if (P_IsServerPath(path)) return false;
    for (u64 at = 0; at < path.length;) {
        u64 end = at + StrIndexChar(StrFrom(path, at), '/', SSF_CountOnFail).value;
        if (end > at && Prog_IsArchiveName(StrFromTo(path, at, (i64)end))) {
            *archive = StrFromTo(path, 0, (i64)end);
            *inner = StrFrom(path, end + 1);
            while (inner->length && inner->value[inner->length - 1] == '/') --inner->length;
            return true;
        }
        at = end + 1;
    }
    return false;
}

// Prog_ArchiveSplit where the archive is a file rather than a folder of that name. Reads the disk, so for jobs.
function b32 Prog_InArchive(String path, String *archive, String *inner)
{
    return Prog_ArchiveSplit(path, archive, inner) && P_PathExists(*archive) && !P_IsDirectory(*archive);
}

// The folder a panel watches for its listing to change: the shown one, or for a folder inside an archive the one the archive is in, where it
// changes as the archive file is written.
function String Prog_WatchedFolder(Prog_State *state)
{
    String archive = {0}, inner = {0};
    return state->tab.directory.archive && Prog_ArchiveSplit(state->tab.directory.path, &archive, &inner) ? Prog_ParentPath(archive) : state->tab.directory.path;
}

// Whether `path` goes through an archive inside another, as "a.zip/b.zip/folder" does, by its names alone.
function b32 Prog_ArchiveNested(String path)
{
    String archive = {0}, inner = {0}, deeper = {0}, rest = {0};
    return Prog_ArchiveSplit(path, &archive, &inner) && Prog_ArchiveSplit(inner, &deeper, &rest);
}

// A copy on disk of the file `inner` of the archive file `archive`, taken out into this run's folder the first time and kept for the next;
// empty for one that does not come out, and with `fileOnly` for a folder of that name. Each archive folder gets a folder of its own there,
// named by a hash of its path.
// ponytail: a copy is kept while the archive changes under it; its modified time in the hash would take the change.
function String Prog__ArchiveTakeOut(Arena *arena, String archive, String inner, b32 fileOnly, P_Progress *progress, const P_CancelToken *cancel)
{
    String run = P_RunFolder(arena);
    if (!run.length) return (String){0};
    String name = Prog_EntryLeaf(inner), within = Prog_EntryParent(inner), folder = StrFormat(arena, "%S/%S", archive, within);
    u64 hash = UINT64_C(14695981039346656037);
    for (u64 i = 0; i < folder.length; ++i) hash = (hash ^ (u8)folder.value[i]) * UINT64_C(1099511628211);
    String hex = StrFormat(arena, "%016" PRIx64, hash), into = Prog_JoinPath(arena, run, hex), copy = Prog_JoinPath(arena, into, name);
    if (P_PathExists(copy)) return fileOnly && P_IsDirectory(copy) ? (String){0} : copy;
    if (fileOnly) {
        P_DirectoryResult listing = P_EnumerateArchive(arena, archive, within, cancel);
        b32 file = false;
        for (u64 i = 0; i < listing.files.header.count && !file; ++i) file = listing.files.v[i].kind != P_FileKind_Directory && StrIsEqual(listing.files.v[i].name, name);
        if (!file) return (String){0};
    }
    String made = {0};
    if (!P_IsDirectory(into) && (P_CreateItem(arena, run, hex, true, &made).code || !StrIsEqual(made, hex))) return (String){0};
    return !P_ExtractArchive(arena, archive, within, &name, 1, into, progress, cancel).code && P_PathExists(copy) ? copy : (String){0};
}

// Prog_InArchive through archives inside archives: one inside the archive is read from its copy taken out, as deep as they go, so that
// `archive` is always a file on disk and `inner` the path in it. Reads the disk and takes archives out, so for jobs.
function b32 Prog_ResolveArchive(Arena *arena, String path, String *archive, String *inner, const P_CancelToken *cancel)
{
    if (!Prog_InArchive(path, archive, inner)) return false;
    String deeper = {0}, rest = {0};
    while (Prog_ArchiveSplit(*inner, &deeper, &rest) && !P_IsCancelled(cancel)) {
        String copy = Prog__ArchiveTakeOut(arena, *archive, deeper, true, NULL, cancel);
        if (!copy.length) break;
        *archive = copy;
        *inner = rest;
    }
    return true;
}

// A copy on disk of the file at `path` inside an archive, perhaps one inside another, taken out as Prog__ArchiveTakeOut does; empty for a
// file that is not in one or does not come out.
function String Prog_ArchiveCopy(Arena *arena, String path, P_Progress *progress, const P_CancelToken *cancel)
{
    String archive = {0}, inner = {0};
    if (!Prog_ResolveArchive(arena, path, &archive, &inner, cancel) || !inner.length) return (String){0};
    return Prog__ArchiveTakeOut(arena, archive, inner, false, progress, cancel);
}

// What the items of an archive come to: its folders, with entries of their own or only in the paths of what they hold, each once, then its
// files and their size.
function P_DirectoryTotals Prog_ArchiveTotals(const P_FileArray *items)
{
    P_DirectoryTotals result = { .complete = true };
    Scratch scratch = GetScratch();
    struct { MapHeader header; struct { String key; u64 value; } *v; } folders = {0};
    for (u64 i = 0; i < items->header.count; ++i) {
        String name = items->v[i].name;
        b32 folder = items->v[i].kind == P_FileKind_Directory;
        if (!folder) ++result.files, result.bytes += items->v[i].size;
        for (u64 at = 0; at <= name.length; ++at) {
            if (at < name.length ? name.value[at] != '/' : !folder) continue;
            String above = StrFromTo(name, 0, (i64)at);
            if (MapsIndex(folders, above).exists) continue;
            MapsPut(scratch.arena, folders, above, 1);
            ++result.folders;
        }
    }
    ReleaseScratch(scratch);
    return result;
}

// Whether the inspector lists `entry`, a row of the current panel, as a folder because it is an archive; every file while the inspector
// shows bytes is previewed as a file.
function b32 Prog_PreviewsArchive(const Prog_State *state, const Prog_Entry *entry)
{
    return entry->file.kind != P_FileKind_Directory && Prog_IsArchiveName(entry->file.name) && !state->inspector.hex;
}

// What an archive holds, a line each in its order: the size right aligned, then the path inside it, a folder's ending in '/'; first a line
// with the counts and the total size, and `cut` adds a last line saying there is more.
function String Prog_ArchiveListing(Arena *arena, const P_FileArray *items, b32 cut)
{
    P_DirectoryTotals totals = Prog_ArchiveTotals(items);
    u64 folders = totals.folders, files = totals.files, bytes = totals.bytes;
    StrBuilder text = {0};
    StrBuildStr(arena, &text, StrFormat(arena, "%" PRIu64 " %s, %" PRIu64 " %s, %S\n\n", folders, folders == 1 ? "folder" : "folders", files,
                                        files == 1 ? "file" : "files", Prog_FormatSize(arena, bytes)));
    for (u64 i = 0; i < items->header.count; ++i) {
        const P_File *item = &items->v[i];
        b32 folder = item->kind == P_FileKind_Directory;
        String size = folder ? (String){0} : Prog_FormatSize(arena, item->size);
        for (u64 pad = size.length; pad < 10; ++pad) StrBuildChar(arena, &text, ' ');
        StrBuildStr(arena, &text, StrFormat(arena, "%S  %S%s\n", size, item->name, folder ? "/" : ""));
    }
    if (cut) StrBuildStr(arena, &text, S("...\n"));
    return text.buffer;
}

// Asks for the password of the encrypted archive `archive`, unless it has one, the box was dismissed for it last, or it asks already.
function void Prog_AskArchivePassword(Prog_State *state, String archive)
{
    if (!archive.length || state->files.passwordArchive.length || P_ArchiveHasPassword(archive) || MapHashBytes(archive.value, archive.length) == state->files.passwordDismissed) return;
    ArenaClear(&state->files.passwordArena);
    state->files.passwordArchive = StrCopy(&state->files.passwordArena, archive);
    state->files.password = (Prog_TextEdit){0};
    state->files.passwordWrong = state->files.passwordTrying = false;
}

function void Prog_ClosePassword(Prog_State *state)
{
    ArenaClear(&state->files.passwordArena);
    state->files.passwordArchive = (String){0};
    state->files.password = state->files.passwordShown = (Prog_TextEdit){0};
    state->files.passwordWrong = state->files.passwordTrying = false;
}

typedef struct Prog__PasswordInput {
    String archive;
    String password;
} Prog__PasswordInput;

function void Prog__PasswordRun(P_Job *job)
{
    const Prog__PasswordInput *input = job->input;
    b32 *opens = job->result = ArenaPushStruct(&job->arena, b32);
    *opens = P_ArchiveCheckPassword(input->archive, input->password, &job->cancelToken);
}

// A password that opens it is kept for the archive, and what failed for the want of it is tried again; a wrong one is selected to type over.
function b32 Prog__PasswordDone(Prog_State *state, P_Job *job)
{
    const Prog__PasswordInput *input = job->input;
    const b32 *opens = job->result;
    if (!state->files.passwordArchive.length || !StrIsEqual(input->archive, state->files.passwordArchive)) return false;
    state->files.passwordTrying = false;
    if (opens && *opens) {
        P_ArchiveSetPassword(input->archive, input->password);
        Prog_ClosePassword(state);
        Prog_Reload(state);
        // Other panels in the archive list it again too, as the inspector's list of it, whose names may have been encrypted.
        u32 back = state->currentPanel;
        for (u32 p = 0; p < state->panelCount; ++p) {
            Prog_UsePanel(state, p);
            // An inspector showing it reads it again, for its counts.
            if (StrIsEqual(state->preview.path, input->archive)) state->preview.path = (String){0};
            if (p == back) continue;
            String shown = state->tab.directory.path;
            if (shown.length >= input->archive.length && StrIsEqual(StrFromTo(shown, 0, (i64)input->archive.length), input->archive) &&
                (shown.length == input->archive.length || shown.value[input->archive.length] == '/')) {
                Prog_Reload(state);
            }
        }
        Prog_UsePanel(state, back);
    } else {
        state->files.passwordWrong = true;
        state->files.password.anchor = 0;
        state->files.password.cursor = state->files.password.length;
    }
    return true;
}

global const Prog_JobType Prog_ArchivePasswordJob = { .name = "ArchivePassword", .queue = Prog_Queue_Quick, .run = Prog__PasswordRun, .done = Prog__PasswordDone };

// Tries the password typed on the archive that asks for it.
function void Prog_TryArchivePassword(Prog_State *state)
{
    if (state->files.passwordTrying || !state->files.password.length) return;
    P_Job *job = Prog_JobCreate(state, &Prog_ArchivePasswordJob, Prog_JobOwner_Window);
    Prog__PasswordInput *input = job->input = ArenaPushStruct(&job->arena, Prog__PasswordInput);
    input->archive = StrCopy(&job->arena, state->files.passwordArchive);
    input->password = StrCopy(&job->arena, Prog_EditText(&state->files.password));
    P_JobSubmit(job);
    state->files.passwordTrying = true;
    state->files.passwordWrong = false;
}

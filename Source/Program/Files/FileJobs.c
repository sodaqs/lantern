// Work on files without a card: into the bin and out of it, deleting for good, and new files, folders and shortcuts.

typedef struct Prog__FileInput {
    String folder;   // where the items are, or go; the bin's for what is done to it
    String *paths;
    u64 count;
    String name;     // a new item's
    b32 directory;   // the new item is a folder
    b32 confirm;     // the system asks before it deletes
} Prog__FileInput;

// A new item, or the last of the new shortcuts.
typedef struct Prog__Created {
    P_FileError error;
    String name;
} Prog__Created;

// The drive index, the sidebar's tree and the panels showing a server learn that what is in `folder` changed.
function void Prog__FolderChanged(Prog_State *state, String folder)
{
    Prog_IndexRefresh(state, folder);
    Prog_TreeChanged(state, folder);
    Prog_ServerListsChanged(state, folder, false);
}

// So do they of the folders the items `paths` were in, but for `folder`, which they know of.
function void Prog__FoldersLeft(Prog_State *state, String folder, const String *paths, u64 count)
{
    String last = folder;
    for (u64 i = 0; i < count; ++i) {
        String parent = Prog_ParentPath(paths[i]);
        if (!StrIsEqual(parent, last)) Prog__FolderChanged(state, parent);
        last = parent;
    }
}

// The notice of work that failed, which is muted by `key`; false for none. One stopped from its card, with Escape or in the system's own progress
// window ends without one.
function b32 Prog__NotifyFailed(Prog_State *state, const P_Job *job, P_FileError error, Prog_NoticeKind kind, String key, String failed)
{
    if (!error.code || P_IsCancelled(&job->cancelToken) || P_FileErrorIsCancel(error)) return false;
    Prog_Notify(state, kind, key, failed, error.message);
    return true;
}

// Reloading now shows the result without waiting for the watch, and the places, one of whose folders may be gone, are listed again.
function void Prog__WorkSettled(Prog_State *state, P_FileError error)
{
    if (!error.code) Prog_Reload(state);
    state->sidebar.placesTime = 0;
}

function P_FileError Prog__WorkError(const P_Job *job)
{
    return job->result ? *(const P_FileError *)job->result : (P_FileError){0};
}

// What is gone leaves the disk usage shown, which keeps the rest as it was scanned; the folder it was in is chosen in its place.
function void Prog__UsageLeft(Prog_State *state, const String *paths, u64 count)
{
    for (u64 i = 0; i < count; ++i) {
        u32 left = Prog_UsageRemove(&state->usage.scan, paths[i]);
        if (left == UINT32_MAX) continue;
        state->usage.selected = left;
        state->usage.file = state->usage.hover = UINT32_MAX;
        state->usage.cellsFor = (R_Rect){0};
    }
}

function void Prog__TrashRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_TrashItems(&job->arena, input->paths, input->count);
}

function b32 Prog__TrashDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError error = Prog__WorkError(job);
    Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
    Prog__FolderChanged(state, input->folder);
    Prog__FoldersLeft(state, input->folder, input->paths, input->count);
    // One that fails leaves the files as they were, which is no harm done.
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Warning, S("trash.failed"), Tr("Remove failed"));
    if (!error.code) {
        // Items sent to the bin can be taken back out.
        Prog_PushUndo(state, Prog_UndoKind_Trash, NULL, input->paths, input->count);
        Prog__UsageLeft(state, input->paths, input->count);
    }
    Prog__WorkSettled(state, error);
    return true;
}

function void Prog__DeleteRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_DeleteItems(&job->arena, input->paths, input->count, input->confirm, &job->cancelToken);
}

function b32 Prog__DeleteDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError error = Prog__WorkError(job);
    // The bin's icon shows whether it holds anything.
    if (P_IsTrashFolder(input->folder)) Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
    Prog__FolderChanged(state, input->folder);
    Prog__FoldersLeft(state, input->folder, input->paths, input->count);
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Warning, S("delete.failed"), Tr("Delete failed"));
    if (!error.code) Prog__UsageLeft(state, input->paths, input->count);
    Prog__WorkSettled(state, error);
    return true;
}

// The bin holds other items now: its listing, which has no watcher to see it, is read again, even after work that failed halfway, and its icon.
function void Prog__BinChanged(Prog_State *state, String bin, P_FileError error)
{
    if (error.code && P_IsTrashFolder(state->tab.directory.path)) Prog_Reload(state);
    Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
    Prog__FolderChanged(state, bin);
    Prog__WorkSettled(state, error);
}

function void Prog__EmptyTrashRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_EmptyTrash(&job->arena, input->confirm);
}

function b32 Prog__EmptyTrashDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError error = Prog__WorkError(job);
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Warning, S("delete.failed"), Tr("Delete failed"));
    Prog__BinChanged(state, input->folder, error);
    return true;
}

function void Prog__RestoreRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_RestoreTrash(&job->arena, input->folder, input->paths, input->count);
}

function b32 Prog__RestoreDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_FileError error = Prog__WorkError(job);
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Error, S("restore.failed"), Tr("Restore failed"));
    Prog__BinChanged(state, input->folder, error);
    return true;
}

function void Prog__BinWaitRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    P_WaitGone(input->paths, input->count, 10000);
}

function b32 Prog__BinWaitDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    Prog__BinChanged(state, input->folder, (P_FileError){0});
    return true;
}

function void Prog__CreateRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    Prog__Created *result = job->result = ArenaPushStruct(&job->arena, Prog__Created);
    result->error = P_CreateItem(&job->arena, input->folder, input->name, input->directory, &result->name);
}

function b32 Prog__CreateDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    const Prog__Created *made = job->result;
    P_FileError error = Prog__WorkError(job);
    Prog__FolderChanged(state, input->folder);
    Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Error, S("create.failed"), Tr("Create failed"));
    if (made && !error.code) {
        // It is selected once the listing shows it, and renamed.
        String name = Prog_ListedName(&state->frameArena, state, input->folder, made->name), path = Prog_JoinPath(&state->frameArena, input->folder, made->name);
        if (name.length && Prog_SelectNext(state, name)) state->browser.selectRename = true;
        Prog_PushUndo(state, Prog_UndoKind_Create, NULL, &path, 1);
    }
    Prog__WorkSettled(state, error);
    return true;
}

// Shortcuts to the pasted files, the last one's name kept to be selected.
function void Prog__LinkRun(P_Job *job)
{
    const Prog__FileInput *input = job->input;
    Prog__Created *result = job->result = ArenaPushStruct(&job->arena, Prog__Created);
    for (u64 i = 0; i < input->count && !result->error.code && !P_IsCancelled(&job->cancelToken); ++i) {
        result->error = P_CreateLink(&job->arena, input->folder, input->paths[i], &result->name);
    }
}

function b32 Prog__LinkDone(Prog_State *state, P_Job *job)
{
    const Prog__FileInput *input = job->input;
    const Prog__Created *made = job->result;
    P_FileError error = Prog__WorkError(job);
    Prog__FolderChanged(state, input->folder);
    if (!Prog__NotifyFailed(state, job, error, Prog_NoticeKind_Error, S("pasteshortcut.failed"), Tr("Paste shortcut failed")) && made) {
        String name = Prog_ListedName(&state->frameArena, state, input->folder, made->name);
        if (name.length) Prog_SelectNext(state, name);
    }
    Prog__WorkSettled(state, error);
    return true;
}

global const Prog_JobType Prog_TrashJob = { .name = "Trash", .queue = Prog_Queue_Long, .run = Prog__TrashRun, .done = Prog__TrashDone };
global const Prog_JobType Prog_DeleteJob = { .name = "Delete", .queue = Prog_Queue_Long, .run = Prog__DeleteRun, .done = Prog__DeleteDone };
global const Prog_JobType Prog_EmptyTrashJob = { .name = "EmptyTrash", .queue = Prog_Queue_Long, .run = Prog__EmptyTrashRun, .done = Prog__EmptyTrashDone };
global const Prog_JobType Prog_RestoreJob = { .name = "Restore", .queue = Prog_Queue_Long, .run = Prog__RestoreRun, .done = Prog__RestoreDone };
global const Prog_JobType Prog_BinWaitJob = { .name = "BinWait", .queue = Prog_Queue_Long, .run = Prog__BinWaitRun, .done = Prog__BinWaitDone };
global const Prog_JobType Prog_CreateJob = { .name = "Create", .queue = Prog_Queue_Long, .run = Prog__CreateRun, .done = Prog__CreateDone };
global const Prog_JobType Prog_LinkJob = { .name = "Link", .queue = Prog_Queue_Long, .run = Prog__LinkRun, .done = Prog__LinkDone };

function void Prog__StartFileJob(Prog_State *state, const Prog_JobType *type, const Prog__FileInput *wanted)
{
    if (!wanted->folder.length) return;
    P_Job *job = Prog_JobCreate(state, type, Prog_PanelId(state));
    Prog__FileInput *input = job->input = ArenaPushStruct(&job->arena, Prog__FileInput);
    *input = *wanted;
    input->folder = StrCopy(&job->arena, wanted->folder);
    input->name = StrCopy(&job->arena, wanted->name);
    input->paths = ArenaPushArray(&job->arena, Max(wanted->count, (u64)1), String);
    for (u64 i = 0; i < wanted->count; ++i) input->paths[i] = StrCopy(&job->arena, wanted->paths[i]);
    P_JobSubmit(job);
}

// Sends the items `paths` of `folder` to the bin.
function void Prog_TrashPaths(Prog_State *state, String *paths, u64 count, String folder)
{
    if (count) Prog__StartFileJob(state, &Prog_TrashJob, &(Prog__FileInput){ .folder = folder, .paths = paths, .count = count });
}

// Deletes the items `paths` of `folder` for good; with `confirm`, once the system has asked.
function void Prog_DeletePaths(Prog_State *state, String *paths, u64 count, String folder, b32 confirm)
{
    if (count) Prog__StartFileJob(state, &Prog_DeleteJob, &(Prog__FileInput){ .folder = folder, .paths = paths, .count = count, .confirm = confirm });
}

// Empties every drive's bin, `bin` being the one shown or the system drive's; with `confirm`, once the system has asked.
function void Prog_EmptyTrash(Prog_State *state, String bin, b32 confirm)
{
    Prog__StartFileJob(state, &Prog_EmptyTrashJob, &(Prog__FileInput){ .folder = bin, .confirm = confirm });
}

// Puts the items `paths` of `bin` back where they came from, or all it holds without any.
function void Prog_RestorePaths(Prog_State *state, String *paths, u64 count, String bin)
{
    Prog__StartFileJob(state, &Prog_RestoreJob, &(Prog__FileInput){ .folder = bin, .paths = paths, .count = count });
}

// Waits until the items `paths` have left `bin`, after a command of its menu, and then shows it without them.
function void Prog_AwaitLeftBin(Prog_State *state, String *paths, u64 count, String bin)
{
    if (count) Prog__StartFileJob(state, &Prog_BinWaitJob, &(Prog__FileInput){ .folder = bin, .paths = paths, .count = count });
}

// Makes an empty file in `folder`, or a folder, named `name` or that with a number when it is taken.
function void Prog_CreateItem(Prog_State *state, String folder, String name, b32 directory)
{
    Prog__StartFileJob(state, &Prog_CreateJob, &(Prog__FileInput){ .folder = folder, .name = name, .directory = directory });
}

// Makes shortcuts in `folder` to the items `paths`.
function void Prog_LinkPaths(Prog_State *state, String *paths, u64 count, String folder)
{
    if (count) Prog__StartFileJob(state, &Prog_LinkJob, &(Prog__FileInput){ .folder = folder, .paths = paths, .count = count });
}

// Opening a file, and showing one in its folder.

typedef struct Prog__OpenInput {
    String path;
    P_FileOrder order;     // the folder's, for a program that goes on to the files beside it
    P_Progress *progress;  // its card's, or NULL without one
} Prog__OpenInput;

// A file inside an archive opens from its copy taken out.
function void Prog__OpenRun(P_Job *job)
{
    const Prog__OpenInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    String copy = Prog_ArchiveCopy(&job->arena, input->path, input->progress, &job->cancelToken);
    if (!P_IsCancelled(&job->cancelToken)) *error = P_OpenPath(&job->arena, copy.length ? copy : input->path, input->order);
}

function void Prog__ExplorerRun(P_Job *job)
{
    const Prog__OpenInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_OpenFileExplorer(&job->arena, input->path);
}

function void Prog__OpenGone(Prog_State *state, P_Job *job)
{
    Prog_FreeTransfer(state, job);
}

function b32 Prog__OpenDone(Prog_State *state, P_Job *job)
{
    const Prog__OpenInput *input = job->input;
    const P_FileError *error = job->result;
    Prog_FreeTransfer(state, job);
    if (!error || !error->code) return false;
    Prog_Notify(state, Prog_NoticeKind_Error, S("open.failed"), StrFormat(&state->frameArena, TrF("Couldn't open \"%S\""), Prog_FolderName(input->path)), error->message);
    return true;
}

global const Prog_JobType Prog_OpenJob = { .name = "Open", .queue = Prog_Queue_Quick, .run = Prog__OpenRun, .done = Prog__OpenDone, .gone = Prog__OpenGone };
global const Prog_JobType Prog_ExplorerJob = { .name = "Explorer", .queue = Prog_Queue_Quick, .run = Prog__ExplorerRun, .done = Prog__OpenDone };

// Opens the file at `path` in its program, from a job. One inside an archive is taken out first, with a card of how far that is when there is
// a free slot for it.
function void Prog_OpenFile(Prog_State *state, String path)
{
    if (P_IsServerPath(path)) {
        Prog_OpenServerFile(state, path);
        return;
    }
    // A torrent without a program of its own downloads beside itself.
    String archive = {0}, inner = {0};
    if (Prog_IsTorrent(path) && !Prog_ArchiveSplit(path, &archive, &inner) && !P_OpensInApp(path)) {
        Prog_DownloadTorrentFile(state, path);
        return;
    }
    P_Job *job = Prog_JobCreate(state, &Prog_OpenJob, Prog_PanelId(state));
    Prog__OpenInput *input = job->input = ArenaPushStruct(&job->arena, Prog__OpenInput);
    input->order = (P_FileOrder){ state->tab.directory.sort, (b8)state->tab.directory.descending };
    input->path = StrCopy(&job->arena, path);
    for (u32 i = 0; Prog_ArchiveSplit(path, &archive, &inner) && inner.length && i < Prog_MaxTransfers; ++i) {
        Prog_Transfer *transfer = &state->files.transfers[i];
        if (transfer->job) continue;
        String name = Prog_EntryLeaf(path);
        *transfer = (Prog_Transfer){ .job = job, .opening = true, .started = PlatformNowMicroseconds(), .targetLength = (u32)Min(name.length, sizeof(transfer->target)) };
        MemCopy(transfer->target, name.value, transfer->targetLength);
        input->progress = &transfer->progress;
        break;
    }
    P_JobSubmit(job);
}

// Shows `folder` in the system's file manager, or its own start without one.
function void Prog_OpenInExplorer(Prog_State *state, String folder)
{
    P_Job *job = Prog_JobCreate(state, &Prog_ExplorerJob, Prog_PanelId(state));
    Prog__OpenInput *input = job->input = ArenaPushStruct(&job->arena, Prog__OpenInput);
    input->path = StrCopy(&job->arena, folder);
    P_JobSubmit(job);
}

typedef struct Prog__TargetInput {
    String path;
    u64 generation;  // of the listing it was asked from, as it shows nothing once another folder shows
    b32 inTab;
} Prog__TargetInput;

function void Prog__TargetRun(P_Job *job)
{
    const Prog__TargetInput *input = job->input;
    String *real = job->result = ArenaPushStruct(&job->arena, String);
    if (!P_RealPath(&job->arena, input->path, real)) *real = input->path;
}

function b32 Prog__TargetDone(Prog_State *state, P_Job *job)
{
    const Prog__TargetInput *input = job->input;
    const String *real = job->result;
    if (real && input->generation == state->panel.generation) Prog_ShowInFolder(state, *real, input->inTab);
    return true;
}

global const Prog_JobType Prog_TargetJob = { .name = "Target", .queue = Prog_Queue_Quick, .run = Prog__TargetRun, .done = Prog__TargetDone };

// Shows the item at `path` selected in the folder it really is in, a shortcut's or link's target's, which a job finds, as a slow drive may take a
// while to say; in a new tab with `inTab`.
function void Prog_ShowTarget(Prog_State *state, String path, b32 inTab)
{
    P_Job *job = Prog_JobCreate(state, &Prog_TargetJob, Prog_PanelId(state));
    Prog__TargetInput *input = job->input = ArenaPushStruct(&job->arena, Prog__TargetInput);
    input->path = StrCopy(&job->arena, path);
    input->generation = state->panel.generation;
    input->inTab = inTab;
    P_JobSubmit(job);
}

function void Prog_OpenRow(Prog_State *state, u64 row)
{
    if (state->panel.loading || row >= state->tab.directory.count) return;
    Prog_Entry *entry = &state->tab.directory.entries[row];
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, entry->file.name);
    // An archive opens as a folder when no program of its own is set to open it, one inside another too.
    if (entry->file.kind == P_FileKind_Directory || (Prog_IsArchiveName(entry->file.name) && !P_IsServerPath(path) && !P_OpensInApp(path))) {
        Prog_RequestDirectory(state, path, true, 0);
    } else {
        Prog_AddRecent(state, path, true, entry->file.hidden);
        Prog_OpenFile(state, path);
    }
}

// Shows `folder` with `item` in it selected, when there is one: in the tab of a panel that shows it, the active ones first, or else in the
// active tab. With `inspect`, the inspector opens on it, as for a torrent, whose files it lists with how far each has come.
function void Prog_Reveal(Prog_State *state, String folder, String item, b32 inspect)
{
    folder = StrCopy(&state->frameArena, folder);
    item = StrCopy(&state->frameArena, item);
    u32 panel = UINT32_MAX, tab = 0;
    for (u32 n = 0; n < state->panelCount && panel == UINT32_MAX; ++n) {
        u32 p = (state->activePanel + n) % state->panelCount;
        if (state->panels[p].inspectorOf) continue;
        Prog_UsePanel(state, p);
        for (u32 t = 0; t < state->panel.tabCount && panel == UINT32_MAX; ++t) {
            u32 at = (state->panel.activeTab + t) % state->panel.tabCount;
            if (Prog_SamePath(Prog_TabPath(state, at), folder)) panel = p, tab = at;
        }
    }
    Prog_ActivatePanel(state, panel != UINT32_MAX ? panel : state->activePanel);
    if (panel != UINT32_MAX) Prog_SelectTab(state, tab);
    if (item.length) Prog_ShowInFolder(state, Prog_JoinPath(&state->frameArena, folder, item), false);
    else if (!Prog_SamePath(Prog_TabPath(state, state->panel.activeTab), folder)) Prog_RequestDirectory(state, folder, true, 0);
    if (inspect) state->preview.shown = true;
}

// Opening a file, and showing one in its folder.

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
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_Open;
    input->generation = state->generation;
    input->sort = state->directory.sort;
    input->descending = state->directory.descending;
    input->path = StrCopy(&job->arena, path);
    for (u32 i = 0; Prog_ArchiveSplit(path, &archive, &inner) && inner.length && i < Prog_MaxTransfers; ++i) {
        Prog_Transfer *transfer = &state->transfers[i];
        if (transfer->job) continue;
        String name = Prog_EntryLeaf(path);
        *transfer = (Prog_Transfer){ .job = job, .opening = true, .started = PlatformNowMicroseconds(), .targetLength = (u32)Min(name.length, sizeof(transfer->target)) };
        MemCopy(transfer->target, name.value, transfer->targetLength);
        input->progress = &transfer->progress;
        break;
    }
    job->input = input;
    P_JobSubmit(job);
}

function void Prog_OpenRow(Prog_State *state, u64 row)
{
    if (state->loading || row >= state->directory.count) return;
    Prog_Entry *entry = &state->directory.entries[row];
    String path = Prog_JoinPath(&state->frameArena, state->directory.path, entry->file.name);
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
        for (u32 t = 0; t < state->tabCount && panel == UINT32_MAX; ++t) {
            u32 at = (state->activeTab + t) % state->tabCount;
            if (Prog_SamePath(Prog_TabPath(state, at), folder)) panel = p, tab = at;
        }
    }
    Prog_ActivatePanel(state, panel != UINT32_MAX ? panel : state->activePanel);
    if (panel != UINT32_MAX) Prog_SelectTab(state, tab);
    if (item.length) Prog_ShowInFolder(state, Prog_JoinPath(&state->frameArena, folder, item), false);
    else if (!Prog_SamePath(Prog_TabPath(state, state->activeTab), folder)) Prog_RequestDirectory(state, folder, true, 0);
    if (inspect) state->previewShown = true;
}

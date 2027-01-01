// The drives and the network's shares, the disks that come and go among them.

// Adds the last run's devices to a listing for the opening window, or keeps those a full one found, in the file `input->name`.
function void Prog_RememberDevices(Arena *arena, const Prog_JobInput *input, Prog_Places *result)
{
    result->devicesHash = input->devicesHash;
    if (!input->name.length) return;
    String text = {0};
    if (input->opening) {
        P_ReadFile(arena, input->name, &text);
        for (String rest = text; rest.length;) {
            Index end = StrIndexChar(rest, '\n', SSF_None);
            String line = end.exists ? StrFromTo(rest, 0, (i64)end.value) : rest;
            rest = end.exists ? StrFrom(rest, end.value + 1) : (String){0};
            Index tab = StrIndexChar(line, '\t', SSF_None);
            if (!tab.exists || !tab.value) continue;
            String name = StrFromTo(line, 0, (i64)tab.value);
            ArrayPush(arena, result->drives, ((P_Place){ .name = name, .path = StrFormat(arena, "%S/%S", Prog_ThisPC, name), .type = StrFrom(line, tab.value + 1), .device = true }));
        }
        result->devicesHash = MapHashBytes(text.value, text.length);
        return;
    }
    StrBuilder devices = {0};
    for (u64 i = 0; i < result->drives.header.count; ++i) {
        const P_Place *drive = &result->drives.v[i];
        // Only those of This PC, which Windows names; Linux's are read from the mounts at once.
        if (drive->device && Prog_PathInside(drive->path, Prog_ThisPC)) StrBuildStr(arena, &devices, StrFormat(arena, "%S\t%S\n", drive->name, drive->type));
    }
    text = devices.buffer;
    result->devicesHash = MapHashBytes(text.value, text.length);
    if (result->devicesHash != input->devicesHash) P_WriteFile(arena, input->name, text);
}

// Asks the known servers for their shares once they change, and every half minute while the sidebar keeps its places current; without any,
// Storage lists none.
function void Prog_RequestShares(Prog_State *state)
{
    Scratch scratch = GetScratch();
    ArrayStr paths = {0}, mapped = {0}, servers = {0};
    for (u64 i = 0; i < state->drives.header.count; ++i) if (state->drives.v[i].remote.length) ArrayPush(scratch.arena, mapped, state->drives.v[i].remote);
    for (u64 i = 0; i < mapped.header.count; ++i) ArrayPush(scratch.arena, paths, mapped.v[i]);
    for (u64 i = 0; i < state->bookmarks.header.count; ++i) ArrayPush(scratch.arena, paths, state->bookmarks.v[i]);
    for (u64 i = 0; i < state->recents.header.count; ++i) ArrayPush(scratch.arena, paths, state->recents.v[i]);
    ArrayPush(scratch.arena, paths, state->directory.path);
    for (u64 i = 0; i < paths.header.count; ++i) {
        String server = Prog_PathServer(paths.v[i]);
        b32 known = !server.length;
        for (u64 k = 0; k < servers.header.count && !known; ++k) known = Prog_EqualFolded(servers.v[k], server);
        if (!known) ArrayPush(scratch.arena, servers, server);
    }
    u64 key = 0;
    for (u64 i = 0; i < servers.header.count; ++i) key = key * 31 + MapHashBytes(servers.v[i].value, servers.v[i].length);
    u64 now = PlatformNowMicroseconds();
    if (!servers.header.count) {
        ArenaRelease(&state->sharesArena);
        state->shares = (P_ArrayPlace){0};
        state->sharesKey = 0;
    } else if (!state->sharesJob && (key != state->sharesKey || now - state->sharesTime >= Millions(30))) {
        state->sharesKey = key;
        state->sharesTime = now;
        P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
        input->kind = Prog_JobKind_Shares;
        input->pathCount = servers.header.count;
        input->paths = ArenaPushArray(&job->arena, input->pathCount, String);
        for (u64 i = 0; i < input->pathCount; ++i) input->paths[i] = StrCopy(&job->arena, servers.v[i]);
        input->rowCount = mapped.header.count;
        input->names = ArenaPushArray(&job->arena, Max(input->rowCount, (u64)1), String);
        for (u64 i = 0; i < input->rowCount; ++i) input->names[i] = StrCopy(&job->arena, mapped.v[i]);
        job->input = input;
        state->sharesJob = job;
        P_JobSubmit(job);
    }
    ReleaseScratch(scratch);
}

// A drive with a medium to read: its size, or its file system, which an audio CD shows without one; a busy drive is taken to have one.
function b32 Prog__HasMedium(const P_Place *drive) { return drive->totalBytes || drive->fileSystem.length || drive->busy || drive->device; }

// The listed drive `path` is on, or NULL.
function const P_Place *Prog_PathDrive(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->drives.header.count; ++i) if (Prog_IsUnder(path, state->drives.v[i].path)) return &state->drives.v[i];
    return NULL;
}

// The name of the server `path` is on, as the list has it, else its address.
function String Prog_ServerName(const Prog_State *state, String path)
{
    String root = Prog_ServerRoot(path);
    for (u32 i = 0; i < state->serverCount; ++i) if (StrIsEqual(state->servers[i].root, root)) return state->servers[i].name;
    return Prog_ServerShown(root);
}

// What a tab calls `path`: a drive's root by the drive's name, as "DVD RW Drive (E:)", and other folders by their own.
function String Prog_PathName(const Prog_State *state, String path)
{
    if (StrIsEqual(path, Prog_ThisPC)) return Tr("This PC");
    if (path.length && StrIsEqual(path, P_NetworkFolder())) return Tr("Network");
    for (u64 i = 0; P_IsTrashFolder(path) && i < state->places.header.count; ++i) {
        if (P_IsTrashFolder(state->places.v[i].path)) return state->places.v[i].name;
    }
    // A server's root goes by the name the server has in the list.
    if (P_IsServerPath(path) && path.length <= Prog_ServerRoot(path).length + 1) return Prog_ServerName(state, path);
    const P_Place *drive = Prog_PathDrive(state, path);
    return drive && drive->name.length && StrIsEqual(drive->path, path) ? drive->name : Prog_FolderName(path);
}

// This PC is listed again in the panels that show it once a drive comes, goes, or changes its name, medium or state; free space alone, which changes all the time, waits for a reload.
function void Prog_RelistDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after)
{
    b32 same = before.header.count == after.header.count;
    for (u64 i = 0; i < before.header.count && same; ++i) {
        const P_Place *a = &before.v[i], *b = &after.v[i];
        same = StrIsEqual(a->path, b->path) && StrIsEqual(a->name, b->name) && StrIsEqual(a->fileSystem, b->fileSystem) && a->busy == b->busy &&
               a->totalBytes == b->totalBytes;
    }
    if (same) return;
    u32 panel = state->currentPanel;
    for (u32 p = 0; p < state->panelCount; ++p) {
        Prog_UsePanel(state, p);
        if (StrIsEqual(state->directory.path, Prog_ThisPC) && !state->directoryJob) Prog_Reload(state);
    }
    Prog_UsePanel(state, panel);
}

// Tabs on drives that went away or have no medium, such as an ejected disc, go where a new tab would; there is nothing to show there.
function void Prog_LeaveLostDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after)
{
    // A listing that found no drives at all failed rather than saw them all go.
    if (!after.header.count) return;
    u32 panel = state->currentPanel;
    for (u64 d = 0; d < before.header.count; ++d) {
        String root = before.v[d].path;
        b32 kept = false;
        for (u64 i = 0; i < after.header.count && !kept; ++i) kept = StrIsEqual(after.v[i].path, root) && Prog__HasMedium(&after.v[i]);
        if (kept) continue;
        for (u32 p = 0; p < state->panelCount; ++p) {
            Prog_UsePanel(state, p);
            for (u32 t = 0; t < state->tabCount; ++t) {
                if (!Prog_IsUnder(Prog_TabPath(state, t), root)) continue;
                String path = Prog_NewTabPath(state, &state->frameArena, Prog_ThisPC);
                if (Prog_IsUnder(path, root)) path = Prog_ThisPC;
                if (t == state->activeTab) {
                    Prog_RequestDirectory(state, path, true, 0);
                } else {
                    // A hidden tab is put back in its slot with the new folder.
                    Prog_CloseTab(state, t);
                    Prog_OpenTab(state, path, t, false);
                }
            }
        }
    }
    Prog_UsePanel(state, panel);
}

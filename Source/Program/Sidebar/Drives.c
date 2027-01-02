// The drives and the network's shares, the disks that come and go among them.

// The shares the servers `servers` have, but those among `mapped`, which network drives stand for.
typedef struct Prog__SharesInput {
    String *servers;
    u64 serverCount;
    String *mapped;
    u64 mappedCount;
} Prog__SharesInput;

function void Prog__SharesRun(P_Job *job)
{
    const Prog__SharesInput *input = job->input;
    // Each server's shares but those a network drive already stands for.
    P_ArrayPlace *result = job->result = ArenaPushStruct(&job->arena, P_ArrayPlace);
    ProfileScope("ListShares") {
        for (u64 s = 0; s < input->serverCount && !P_IsCancelled(&job->cancelToken); ++s) {
            P_ArrayPlace shares = P_ServerShares(&job->arena, input->servers[s], &job->cancelToken);
            for (u64 i = 0; i < shares.header.count; ++i) {
                b32 mapped = false;
                for (u64 m = 0; m < input->mappedCount && !mapped; ++m) mapped = Prog_EqualFolded(input->mapped[m], shares.v[i].path);
                if (!mapped) ArrayPush(&job->arena, *result, shares.v[i]);
            }
        }
    }
}

function b32 Prog__SharesDone(Prog_State *state, P_Job *job)
{
    if (state->sidebar.sharesJob == job) state->sidebar.sharesJob = NULL;
    if (!job->result || P_IsCancelled(&job->cancelToken)) return false;
    ArenaRelease(&state->sidebar.sharesArena);
    state->sidebar.sharesArena = job->arena;
    job->arena = (Arena){0};
    state->sidebar.shares = *(P_ArrayPlace *)job->result;
    return true;
}

global const Prog_JobType Prog_SharesJob = { .name = "Shares", .queue = Prog_Queue_Long, .run = Prog__SharesRun, .done = Prog__SharesDone };

// Asks the known servers for their shares once they change, and every half minute while the sidebar keeps its places current; without any,
// Storage lists none.
function void Prog__RequestShares(Prog_State *state)
{
    Scratch scratch = GetScratch();
    ArrayStr paths = {0}, mapped = {0}, servers = {0};
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) if (state->sidebar.drives.v[i].remote.length) ArrayPush(scratch.arena, mapped, state->sidebar.drives.v[i].remote);
    for (u64 i = 0; i < mapped.header.count; ++i) ArrayPush(scratch.arena, paths, mapped.v[i]);
    for (u64 i = 0; i < state->sidebar.bookmarks.header.count; ++i) ArrayPush(scratch.arena, paths, state->sidebar.bookmarks.v[i]);
    for (u64 i = 0; i < state->browser.recents.header.count; ++i) ArrayPush(scratch.arena, paths, state->browser.recents.v[i]);
    ArrayPush(scratch.arena, paths, state->tab.directory.path);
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
        ArenaRelease(&state->sidebar.sharesArena);
        state->sidebar.shares = (P_ArrayPlace){0};
        state->sidebar.sharesKey = 0;
    } else if (!state->sidebar.sharesJob && (key != state->sidebar.sharesKey || now - state->sidebar.sharesTime >= Millions(30))) {
        state->sidebar.sharesKey = key;
        state->sidebar.sharesTime = now;
        P_Job *job = Prog_JobCreate(state, &Prog_SharesJob, Prog_JobOwner_Window);
        Prog__SharesInput *input = job->input = ArenaPushStruct(&job->arena, Prog__SharesInput);
        input->serverCount = servers.header.count;
        input->servers = ArenaPushArray(&job->arena, input->serverCount, String);
        for (u64 i = 0; i < input->serverCount; ++i) input->servers[i] = StrCopy(&job->arena, servers.v[i]);
        input->mappedCount = mapped.header.count;
        input->mapped = ArenaPushArray(&job->arena, Max(input->mappedCount, (u64)1), String);
        for (u64 i = 0; i < input->mappedCount; ++i) input->mapped[i] = StrCopy(&job->arena, mapped.v[i]);
        state->sidebar.sharesJob = job;
        P_JobSubmit(job);
    }
    ReleaseScratch(scratch);
}

// A drive with a medium to read: its size, or its file system, which an audio CD shows without one; a busy drive is taken to have one.
function b32 Prog__HasMedium(const P_Place *drive) { return drive->totalBytes || drive->fileSystem.length || drive->busy || drive->device; }

// The listed drive `path` is on, or NULL.
function const P_Place *Prog_PathDrive(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) if (Prog_IsUnder(path, state->sidebar.drives.v[i].path)) return &state->sidebar.drives.v[i];
    return NULL;
}

// The name of the server `path` is on, as the list has it, else its address.
function String Prog_ServerName(const Prog_State *state, String path)
{
    String root = Prog_ServerRoot(path);
    for (u32 i = 0; i < state->servers.count; ++i) if (StrIsEqual(state->servers.v[i].root, root)) return state->servers.v[i].name;
    return Prog_ServerShown(root);
}

// What a tab calls `path`: a drive's root by the drive's name, as "DVD RW Drive (E:)", and other folders by their own.
function String Prog_PathName(const Prog_State *state, String path)
{
    if (StrIsEqual(path, Prog_ThisPC)) return Tr("This PC");
    if (path.length && StrIsEqual(path, P_NetworkFolder())) return Tr("Network");
    for (u64 i = 0; P_IsTrashFolder(path) && i < state->sidebar.places.header.count; ++i) {
        if (P_IsTrashFolder(state->sidebar.places.v[i].path)) return state->sidebar.places.v[i].name;
    }
    // A server's root goes by the name the server has in the list.
    if (P_IsServerPath(path) && path.length <= Prog_ServerRoot(path).length + 1) return Prog_ServerName(state, path);
    const P_Place *drive = Prog_PathDrive(state, path);
    return drive && drive->name.length && StrIsEqual(drive->path, path) ? drive->name : Prog_FolderName(path);
}

// Has the places listed again now, as after a folder of theirs may have gone, the drives too, as one came or went, or the folders pinned in Explorer.
function void Prog_LookAtPlaces(Prog_State *state) { state->sidebar.placesTime = 0; }
function void Prog_LookAtDrives(Prog_State *state) { state->sidebar.drivesChanged = true; }
function void Prog_LookAtPinned(Prog_State *state) { state->sidebar.pinnedTime = 0; }

// This PC is listed again in the panels that show it once a drive comes, goes, or changes its name, medium or state; free space alone, which changes all the time, waits for a reload.
function void Prog__RelistDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after)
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
        if (StrIsEqual(state->tab.directory.path, Prog_ThisPC) && !state->panel.directoryJob) Prog_Reload(state);
    }
    Prog_UsePanel(state, panel);
}

// Tabs on drives that went away or have no medium, such as an ejected disc, go where a new tab would; there is nothing to show there.
function void Prog__LeaveLostDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after)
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
            for (u32 t = 0; t < state->panel.tabCount; ++t) {
                if (!Prog_IsUnder(Prog_TabPath(state, t), root)) continue;
                String path = Prog_NewTabPath(state, &state->frameArena, Prog_ThisPC);
                if (Prog_IsUnder(path, root)) path = Prog_ThisPC;
                if (t == state->panel.activeTab) {
                    Prog_RequestDirectory(state, path, true, 0);
                } else {
                    // A hidden tab is put back in its slot with the new folder.
                    u32 slot = Prog_SlotOfTab(state, t);
                    Prog_CloseTab(state, t);
                    Prog_OpenTabInSlot(state, path, slot, false);
                }
            }
        }
    }
    Prog_UsePanel(state, panel);
}

// Devices.conf in the cache folder: the phones and cameras of the last full listing, a line each of a name and a type, a tab apart, for the
// next run's window to open with, rather than have their rows come in a moment later and move those after them.
#define Prog_DevicesFile S("Devices.conf")

typedef struct Prog__PlacesInput {
    b32 opening;        // for the window's first frame, with the last run's devices, as naming them is slow; they are listed right after
    b32 pinned;         // the folders pinned to Explorer's Quick access are read too
    b32 clouds;         // the cloud drives' folders are read too
    String devices;     // Devices.conf
    u64 devicesHash;    // of its lines as last read or written, which are written again once they change
    String *bookmarks;  // looked for
    u64 bookmarkCount;
} Prog__PlacesInput;

typedef struct Prog__PlacesFound {
    P_ArrayPlace places;
    P_ArrayPlace drives;
    ArrayStr roots;
    ArrayStr searched;    // P_SearchPlaces
    ArrayStr missing;     // the bookmarks whose folders are gone
    P_ArrayPlace pinned;  // P_PinnedFolders, when the job was asked to read them
    b32 pinnedRead;
    P_ArrayPlace clouds;  // P_CloudPlaces, likewise
    b32 cloudsRead;
    u64 devicesHash;
} Prog__PlacesFound;

// Adds the last run's devices to a listing for the opening window, or keeps those a full one found, in the file `input->devices`.
function void Prog__RememberDevices(Arena *arena, const Prog__PlacesInput *input, Prog__PlacesFound *result)
{
    result->devicesHash = input->devicesHash;
    if (!input->devices.length) return;
    String text = {0};
    if (input->opening) {
        P_ReadFile(arena, input->devices, &text);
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
    if (result->devicesHash != input->devicesHash) P_WriteFile(arena, input->devices, text);
}

function void Prog__PlacesRun(P_Job *job)
{
    const Prog__PlacesInput *input = job->input;
    Prog__PlacesFound *result = job->result = ArenaPushStruct(&job->arena, Prog__PlacesFound);
    ProfileScope("ListPlaces") {
        ProfileScope("UserPlaces") result->places = P_UserPlaces(&job->arena);
        ProfileScope("Drives") result->drives = P_Drives(&job->arena, input->opening);
        Prog__RememberDevices(&job->arena, input, result);
        ProfileScope("PathRoots") result->roots = P_PathRoots(&job->arena);
        ProfileScope("SearchPlaces") result->searched = P_SearchPlaces(&job->arena);
        if (input->pinned) ProfileScope("PinnedFolders") result->pinned = P_PinnedFolders(&job->arena), result->pinnedRead = true;
        if (input->clouds) ProfileScope("CloudPlaces") result->clouds = P_CloudPlaces(&job->arena), result->cloudsRead = true;
        for (u64 i = 0; i < input->bookmarkCount; ++i) if (!P_PathExists(input->bookmarks[i])) ArrayPush(&job->arena, result->missing, input->bookmarks[i]);
    }
}

function b32 Prog__PlacesDone(Prog_State *state, P_Job *job)
{
    const Prog__PlacesInput *input = job->input;
    if (state->sidebar.placesJob == job) state->sidebar.placesJob = NULL;
    // The first listing left the devices out, for the window to open without them; they are asked for now.
    if (input->opening) state->sidebar.placesTime = 0;
    state->sidebar.devicesRemembered = input->opening;
    Prog__PlacesFound *result = job->result;
    if (!result) return false;
    state->sidebar.devicesHash = result->devicesHash;
    Prog__LeaveLostDrives(state, state->sidebar.drives, result->drives);
    Prog__RelistDrives(state, state->sidebar.drives, result->drives);
    // A busy drive keeps the name it last had, which it may give only once it answers.
    for (u64 i = 0; i < result->drives.header.count; ++i) {
        P_Place *drive = &result->drives.v[i];
        const P_Place *known = drive->busy ? Prog_PathDrive(state, drive->path) : NULL;
        if (known && StrIsEqual(known->path, drive->path)) drive->name = StrCopy(&job->arena, known->name);
    }
    ArenaRelease(&state->sidebar.placesArena);
    state->sidebar.placesArena = job->arena;
    job->arena = (Arena){0};
    // This PC leads the places, and the Network follows it.
    state->sidebar.places = (P_ArrayPlace){0};
    ArrayPush(&state->sidebar.placesArena, state->sidebar.places, ((P_Place){ .name = Prog_ThisPC, .path = Prog_ThisPC }));
    if (P_NetworkFolder().length) ArrayPush(&state->sidebar.placesArena, state->sidebar.places, ((P_Place){ .name = P_NetworkFolder(), .path = P_NetworkFolder() }));
    if (result->cloudsRead) {
        ArenaClear(&state->sidebar.cloudArena);
        state->sidebar.clouds = (P_ArrayPlace){0};
        for (u64 i = 0; i < result->clouds.header.count; ++i) {
            P_Place place = result->clouds.v[i];
            place.name = StrCopy(&state->sidebar.cloudArena, place.name), place.path = StrCopy(&state->sidebar.cloudArena, place.path);
            ArrayPush(&state->sidebar.cloudArena, state->sidebar.clouds, place);
        }
    }
    // The cloud drives' folders follow the home folder, as in Explorer, but for those among the places already.
    for (u64 i = 0; i < result->places.header.count; ++i) {
        ArrayPush(&state->sidebar.placesArena, state->sidebar.places, result->places.v[i]);
        for (u64 c = 0; result->places.v[i].home && c < state->sidebar.clouds.header.count; ++c) {
            b32 known = false;
            for (u64 k = 0; k < result->places.header.count && !known; ++k) known = Prog_EqualFolded(result->places.v[k].path, state->sidebar.clouds.v[c].path);
            if (!known) ArrayPush(&state->sidebar.placesArena, state->sidebar.places, state->sidebar.clouds.v[c]);
        }
    }
    // Explorer's pinned folders, which the bookmarks show after their own.
    if (result->pinnedRead) {
        ArenaClear(&state->sidebar.pinnedArena);
        state->sidebar.pinned = (P_ArrayPlace){0};
        for (u64 i = 0; i < result->pinned.header.count; ++i) {
            P_Place place = result->pinned.v[i];
            place.name = StrCopy(&state->sidebar.pinnedArena, place.name), place.path = StrCopy(&state->sidebar.pinnedArena, place.path);
            ArrayPush(&state->sidebar.pinnedArena, state->sidebar.pinned, place);
        }
    }
    Prog__OrderPlaces(state);
    Prog__OrderDrives(state, &result->drives);
    state->sidebar.drives = result->drives;
    state->sidebar.pathRoots = result->roots;
    for (u64 c = 0; c < state->sidebar.clouds.header.count; ++c) ArrayPush(&state->sidebar.placesArena, state->sidebar.pathRoots, state->sidebar.clouds.v[c].path);
    state->sidebar.searchPlaces = result->searched;
    state->sidebar.missingBookmarks = result->missing;
    Prog__RequestShares(state);
    return true;
}

global const Prog_JobType Prog_PlacesJob = { .name = "Places", .queue = Prog_Queue_Quick, .run = Prog__PlacesRun, .done = Prog__PlacesDone };

// Drives are listed again every few seconds while the sidebar shows them, and at once when the system tells of one coming or going.
function void Prog__PlacesTick(Prog_State *state, u64 now)
{
    if (state->sidebar.placesJob || !(state->sidebar.placesWanted || state->sidebar.drivesChanged)) return;
    if (!state->sidebar.drivesChanged && state->sidebar.placesTime && now - state->sidebar.placesTime < Millions(5)) return;
    b32 clouds = !state->sidebar.cloudsRead || state->sidebar.drivesChanged;
    state->sidebar.drivesChanged = false;
    state->sidebar.placesTime = now;
    P_Job *job = Prog_JobCreate(state, &Prog_PlacesJob, Prog_JobOwner_Window);
    Prog__PlacesInput *input = job->input = ArenaPushStruct(&job->arena, Prog__PlacesInput);
    // The pinned folders are read less often, as asking the shell for them takes longer than listing the drives.
    input->pinned = state->options.pinnedPlaces && (!state->sidebar.pinnedTime || now - state->sidebar.pinnedTime >= Prog_PinnedMicroseconds);
    if (input->pinned) state->sidebar.pinnedTime = now;
    input->clouds = clouds;
    input->opening = state->opening && !state->sidebar.places.header.count;
    if (state->cacheDirectory.length) input->devices = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_DevicesFile);
    input->devicesHash = state->sidebar.devicesHash;
    state->sidebar.cloudsRead = true;
    input->bookmarkCount = state->sidebar.bookmarks.header.count;
    input->bookmarks = ArenaPushArray(&job->arena, Max(input->bookmarkCount, (u64)1), String);
    for (u64 i = 0; i < input->bookmarkCount; ++i) input->bookmarks[i] = StrCopy(&job->arena, state->sidebar.bookmarks.v[i]);
    state->sidebar.placesJob = job;
    P_JobSubmit(job);
}

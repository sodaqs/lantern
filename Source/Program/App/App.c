// The program from start to end: its state made, its settings read, what waits for the first frame, and its state let go of.

// Whether the window has what its first frame should show: the folder listed, the sidebar's places, and every file icon the last build drew.
function b32 Prog_ReadyToShow(const Prog_State *state)
{
    return !state->loading && !state->directoryJob && (state->places.header.count || !state->placesWanted) && !state->iconsPending;
}

// Starts what of the system is slow the first time, for the current panel's folder, off this thread, before it is asked for.
function void Prog__WarmUp(Prog_State *state)
{
    if (state->opening) return;
    // The first PDF listed in the run has a page of it drawn and dropped: the system's renderer takes seconds to start, which the first PDF
    // shown in the inspector would otherwise wait for.
    for (u64 i = 0; state->warmPdf && !Prog_Distant(state) && i < state->directory.count; ++i) {
        String name = state->directory.entries[i].file.name;
        if (state->directory.entries[i].file.kind == P_FileKind_Directory || name.length < 4 || !Prog__EqualFolded(StrFrom(name, name.length - 4), S(".pdf"))) continue;
        state->warmPdf = false;
        P_Job *warm = P_JobCreate(&state->longJobs, Prog__DirectoryJob);
        Prog_JobInput *warmInput = ArenaPushStruct(&warm->arena, Prog_JobInput);
        warmInput->kind = Prog_JobKind_WarmPdf;
        warmInput->path = Prog_JoinPath(&warm->arena, state->directory.path, name);
        warm->input = warmInput;
        P_JobSubmit(warm);
    }
    if (state->warmMenus && state->directory.count) {
        state->warmMenus = false;
        u64 file = 0;
        while (file + 1 < state->directory.count && state->directory.entries[file].file.kind == P_FileKind_Directory) ++file;
        P_Job *warm = P_JobCreate(&state->longJobs, Prog__DirectoryJob);
        Prog_JobInput *warmInput = ArenaPushStruct(&warm->arena, Prog_JobInput);
        warmInput->kind = Prog_JobKind_WarmMenu;
        warmInput->path = StrCopy(&warm->arena, state->directory.path);
        warmInput->name = StrCopy(&warm->arena, state->directory.entries[file].file.name);
        warm->input = warmInput;
        P_JobSubmit(warm);
    }
}

// Removes, in a job, what the runs that are over left in their run folders: the files taken out of archives to be opened or previewed,
// which another program may have had open while they ran; and what is kept of torrents' downloads long given up. The app's start does it, not
// every state, so that the tests leave them be.
function void Prog_TidyRunFolders(Prog_State *state)
{
    P_Job *job = P_JobCreate(&state->longJobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_Tidy;
    input->cache = StrCopy(&job->arena, state->cacheDirectory);
    input->pathCount = state->torrents.header.count;
    input->paths = ArenaPushArray(&job->arena, input->pathCount + 1, String);
    for (u64 i = 0; i < input->pathCount; ++i) {
        String line = state->torrents.v[i];
        input->paths[i] = StrCopy(&job->arena, StrFromTo(line, 0, (i64)StrIndexChar(line, '\t', SSF_CountOnFail).value));
    }
    job->input = input;
    P_JobSubmit(job);
}

// The window shows: what waited while it opened starts, in every panel.
function void Prog_Opened(Prog_State *state)
{
    if (!state->opening) return;
    state->opening = false;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
        Prog__MeasureFolders(state);
        if (state->gitAgain && !state->gitJob) Prog_RequestGitStatus(state, state->directory.path);
        Prog__WarmUp(state);
    }
    Prog__UsePanel(state, state->activePanel);
    Prog_TidyRunFolders(state);
}

function void Prog_LoadSettings(Prog_State *state, String configDirectory, String cacheDirectory)
{
    ArenaClear(&state->settingsArena);
    state->configDirectory = StrCopy(&state->settingsArena, configDirectory);
    state->cacheDirectory = StrCopy(&state->settingsArena, cacheDirectory);
    Prog__ReadUpdate(state);
    if (!configDirectory.length) return;
    b32 found = false;
    Prog__LoadList(state, Prog_BookmarksFile, &state->bookmarkArena, &state->bookmarks, &found);
    Prog_LoadLayouts(state);
    // The sidebar's groups stay open or closed from the last run, whatever the window starts with.
    Scratch session = GetScratch();
    String text = {0};
    if (P_ReadFile(session.arena, Prog_JoinPath(session.arena, configDirectory, Prog_SessionFile), &text)) {
        // The window's size comes back whatever the start opens, the last run's panels or the folders it was given.
        text = Prog__ApplyWindowLine(text);
        ArrayStr lines = StrSplit(session.arena, text, '\n');
        for (u64 l = 0; l < lines.header.count; ++l) {
            String line = lines.v[l];
            // The groups' order, every group once, the user's own as Groups.conf has them.
            if (line.length > 11 && StrIsEqual(StrFromTo(line, 0, 11), S("grouporder "))) {
                line = StrFrom(line, 11);
                u32 count = Prog_SidebarGroupCount(state), seen = 0, read = 0;
                u8 order[Prog_SidebarGroupMax] = {0};
                for (u64 group = 0; read < count && Prog__TakeNumber(&line, &group) && group < count && !(seen & (1u << group)); ++read) {
                    seen |= 1u << group;
                    order[read] = (u8)group;
                }
                if (read == count) {
                    MemCopy(state->groupOrder, order, sizeof(order));
                    state->groupsOrdered = true;
                }
                continue;
            }
            if (line.length < 7 || !StrIsEqual(StrFromTo(line, 0, 7), S("groups "))) continue;
            line = StrFrom(line, 7);
            for (u32 g = 0; g < Prog_Group_Count; ++g) {
                u64 toggled = 0;
                if (Prog__TakeNumber(&line, &toggled)) state->groupToggled[g] = toggled != 0;
            }
        }
    }
    ReleaseScratch(session);
    if (!found) {
        Scratch scratch = GetScratch();
        P_ArrayPlace places = P_UserPlaces(scratch.arena);
        String *paths = ArenaPushArray(scratch.arena, places.header.count + 1, String);
        u64 count = 0;
        for (u64 i = 0; i < places.header.count; ++i) {
            String name = places.v[i].name;
            if (StrIsEqual(name, S("Desktop")) || StrIsEqual(name, S("Documents")) || StrIsEqual(name, S("Downloads")) || StrIsEqual(name, S("Pictures"))) paths[count++] = places.v[i].path;
        }
        Prog__SetList(&state->bookmarkArena, &state->bookmarks, paths, count);
        ReleaseScratch(scratch);
    }
    Prog__LoadRecents(state);
    Prog__LoadList(state, Prog_FolderViewsFile, &state->folderViewArena, &state->folderViews, &found);
    Prog__LoadList(state, Prog_MenuPinsFile, &state->menuPinArena, &state->menuPins, &found);
    Prog_ListLanguages(state);
    Prog__LoadList(state, Prog_MenuHiddenFile, &state->menuHiddenArena, &state->menuHidden, &found);
    Prog__LoadList(state, Prog_MenuOrderFile, &state->menuOrderArena, &state->menuOrder, &found);
    Prog__LoadList(state, Prog_PlacesHiddenFile, &state->placesHiddenArena, &state->placesHidden, &found);
    Prog__LoadList(state, Prog_PlacesOrderFile, &state->placesOrderArena, &state->placesOrder, &found);
    Prog__LoadUserGroups(state);
    Prog__LoadServers(state);
    Prog__LoadList(state, Prog_MutedNoticesFile, &state->mutedArena, &state->mutedNotices, &found);
    Prog__LoadList(state, Prog_TorrentsFile, &state->torrentArena, &state->torrents, &found);
    Prog__LoadList(state, Prog_QuickCommandsFile, &state->quickArena, &state->quickCommands, &found);
    if (!found) Prog__DefaultQuick(state);
    Prog_ReloadSettingsFile(state);
    // Recents kept only for a run start empty.
    if (state->storeRecents != Prog_StoreRecents_Persistent) Prog__SetRecents(state, NULL, NULL, 0);
    P_DirectoryWatchStop(&state->configWatch);
    P_DirectoryWatchStart(&state->configWatch, configDirectory, state->jobs.wake, state->jobs.wakeUser);
}

// Settings.conf, or the defaults without it, with the custom schemes it can name read again first.
// Without a settings folder, the lines set for this run stand in for the file.
function void Prog_ReloadSettingsFile(Prog_State *state)
{
    Scratch scratch = GetScratch();
    String text = {0};
    state->settingsHash = Prog__SettingsHash(state, &text, scratch.arena);
    if (!state->configDirectory.length) text = state->runSettings;
    Prog_LoadSchemes(state);
    Prog_ApplySettings(state, text);
    ReleaseScratch(scratch);
}

// A start without folders to open: the last run's panels and tabs, or the place the settings name.
function void Prog_StartUp(Prog_State *state)
{
    // A layout that is gone leaves the last run's panels.
    String layout = StrMake((const char *)state->startupLayout, state->startupLayoutLength);
    if (layout.length && Prog_ApplyLayout(state, layout)) return;
    if (state->startup == Prog_Startup_LastSession || layout.length) {
        Prog_LoadSession(state);
        return;
    }
    Scratch scratch = GetScratch();
    String home = state->startup == Prog_Startup_Home ? Prog_HomePath(scratch.arena) : (String){0};
    Prog_RequestDirectory(state, home.length ? home : Prog_ThisPC, true, 0);
    ReleaseScratch(scratch);
}

function b32 Prog_Init(Prog_State *state, String path, P_JobWakeCallback *wake, void *user)
{
    state->longPaths = P_LongPathsEnabled();
    if (!P_JobsInit(&state->jobs, &state->jobsArena, 0, wake, user)) {
        ArenaRelease(&state->jobsArena);
        return false;
    }
    // Four for thumbnails, which decode large photos side by side; a spinning disk gets one of them at a time.
    if (!P_JobsInit(&state->thumbnailJobs, &state->thumbnailJobsArena, 4, wake, user)) {
        P_JobsShutdown(&state->jobs);
        ArenaRelease(&state->jobsArena);
        ArenaRelease(&state->thumbnailJobsArena);
        return false;
    }
    if (!P_JobsInit(&state->toolJobs, &state->toolJobsArena, Prog_TransferSlots + 5, wake, user)) {
        P_JobsShutdown(&state->thumbnailJobs);
        P_JobsShutdown(&state->jobs);
        ArenaRelease(&state->jobsArena);
        ArenaRelease(&state->thumbnailJobsArena);
        ArenaRelease(&state->toolJobsArena);
        return false;
    }
    if (!P_JobsInit(&state->tagJobs, &state->tagJobsArena, 1, wake, user)) {
        P_JobsShutdown(&state->toolJobs);
        P_JobsShutdown(&state->thumbnailJobs);
        P_JobsShutdown(&state->jobs);
        ArenaRelease(&state->jobsArena);
        ArenaRelease(&state->thumbnailJobsArena);
        ArenaRelease(&state->toolJobsArena);
        ArenaRelease(&state->tagJobsArena);
        return false;
    }
    if (!P_JobsInit(&state->longJobs, &state->longJobsArena, Prog_MaxTransfers + 4, wake, user)) {
        P_JobsShutdown(&state->tagJobs);
        P_JobsShutdown(&state->toolJobs);
        P_JobsShutdown(&state->thumbnailJobs);
        P_JobsShutdown(&state->jobs);
        ArenaRelease(&state->jobsArena);
        ArenaRelease(&state->thumbnailJobsArena);
        ArenaRelease(&state->toolJobsArena);
        ArenaRelease(&state->tagJobsArena);
        ArenaRelease(&state->longJobsArena);
        return false;
    }
    // Settings loaded after replace it with the starred commands.
    Prog__DefaultQuick(state);
    Prog__EnsureTab(state);
    Arena temporary = {0};
    // This PC is no folder to resolve.
    String absolute = StrIsEqual(path, Prog_ThisPC) ? path : P_AbsolutePath(&temporary, path);
    if (absolute.length) Prog_RequestDirectory(state, absolute, true, 0);
    else state->error = Tr("Cannot resolve the initial directory");
    ArenaRelease(&temporary);
    return true;
}

function void Prog_Release(Prog_State *state)
{
    Prog_CloseMenu(state);
    if (state->mcpWanted) PlatformControlStop();
    state->mcpWanted = false;
    // The session is written while the panels still hold it, by whichever window closes last, so that one is the next run's.
    if (state->configDirectory.length && state->panelCount && !state->leavesSession) {
        Scratch scratch = GetScratch();
        P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, Prog_SessionFile), Prog_LayoutText(scratch.arena, state));
        ReleaseScratch(scratch);
    }
    // Watch threads wake the window, like the workers, so they stop first.
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog__UsePanel(state, panel);
        Prog__ReleaseCurrentPanel(state);
    }
    ArenaRelease(&state->menuArena);
    P_DirectoryWatchStop(&state->configWatch);
    ArenaRelease(&state->configWatch.arena);
    P_DirectoryWatchStop(&state->openedWatch);
    ArenaRelease(&state->openedWatch.arena);
    // A disk usage scan stops rather than walking a drive to its end first.
    if (state->usageJob) P_RequestCancel(&state->usageJob->cancelToken);
    P_JobsShutdown(&state->longJobs);
    P_JobsShutdown(&state->tagJobs);
    P_JobsShutdown(&state->toolJobs);
    P_JobsShutdown(&state->thumbnailJobs);
    P_JobsShutdown(&state->jobs);
    // Shutting down drops saves still waiting in the queue, and the workers are done, so the lists are written once more here.
    if (state->configDirectory.length) {
        Scratch scratch = GetScratch();
        ArrayStr lists[3] = { state->bookmarks, state->recents, state->torrents };
        String files[3] = { Prog_BookmarksFile, Prog_RecentsFile, Prog_TorrentsFile };
        for (u32 i = 0; i < 3; ++i) {
            // The torrents only when there are some or their save was still on its way, so that a run without any leaves no file.
            if (i == 2 && !state->torrents.header.count && !state->saving[8]) continue;
            String text = i == 1 ? Prog__RecentsText(scratch.arena, state) : Prog__ListText(scratch.arena, lists[i]);
            P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, files[i]), text);
        }
        ReleaseScratch(scratch);
    }
    UI_Release(&state->ui);
    ArenaRelease(&state->usage.arena);
    ArenaRelease(&state->usageCellsArena);
    ArenaRelease(&state->frameArena);
    ArenaRelease(&state->iconArena);
    for (u32 i = 0; i < Prog_ThumbnailSlots; ++i) ArenaRelease(&state->thumbnailSlots[i].arena);
    ArenaRelease(&state->folderPictureArena);
    ArenaRelease(&state->jobsArena);
    ArenaRelease(&state->thumbnailJobsArena);
    ArenaRelease(&state->toolJobsArena);
    ArenaRelease(&state->tagJobsArena);
    ArenaRelease(&state->longJobsArena);
    ArenaRelease(&state->bulkArena);
    R_TextureRelease(state->bulkCover);
    ArenaRelease(&state->thumbnailWaitArena);
    ArenaRelease(&state->warmArena);
    ArenaRelease(&state->closedArena);
    ArenaRelease(&state->confirmArena);
    ArenaRelease(&state->placesArena);
    ArenaRelease(&state->drivesSeenArena);
    ArenaRelease(&state->sharesArena);
    ArenaRelease(&state->placesHiddenArena);
    ArenaRelease(&state->placesOrderArena);
    Prog_ReleaseServers(state);
    ArenaRelease(&state->openedArena);
    ArenaRelease(&state->userGroupsArena);
    ArenaRelease(&state->settingsArena);
    ArenaRelease(&state->runSettingsArena);
    ArenaRelease(&state->bookmarkArena);
    ArenaRelease(&state->recentArena);
    ArenaRelease(&state->undoArena);
    ArenaRelease(&state->redoArena);
    ArenaRelease(&state->menuPinArena);
    ArenaRelease(&state->mutedArena);
    ArenaRelease(&state->quickArena);
    ArenaRelease(&state->sizeArena);
    ArenaRelease(&state->sidebarTreeArena);
    ArenaRelease(&state->tipArena);
    ArenaRelease(&state->gotoArena);
    ArenaRelease(&state->gotoHistoryArena);
    ArenaRelease(&state->filesArena);
    ArenaRelease(&state->filesListArena);
    ArenaRelease(&state->knownArena);
    ArenaRelease(&state->indexTouchedArena);
    Prog_IndexRelease(&state->index);
    Prog_IndexRelease(&state->savedIndex);
    ArenaRelease(&state->gotoFoundArena);
    ArenaRelease(&state->gotoRowsArena);
    for (u32 i = 0; i < Prog_LongLines; ++i) ArenaRelease(&state->longLines[i].arena);
    ArenaRelease(&state->previewArena);
    *state = (Prog_State){0};
}

// The window's look as the settings in `configDirectory` choose it, read before anything else is, so that the window opens so rather than
// turning so with the first frame: see-through over its backdrop, or in its color.
// That color is the scheme's, the system's light one where the settings follow the system, a color.window of their own, or glass.window's
// while the window is see-through.
function void Prog_StartupWindow(String configDirectory, PlatformWindowDesc *desc)
{
    Scratch scratch = GetScratch();
    String text = {0}, theme = {0}, light = {0}, dark = {0};
    b32 system = true, transparent = true, own = false, glassOwn = false;
    u8 backdrop = PlatformBackdrop_Acrylic, opening = Prog_WindowOpening_Standard;
    R_Color glass = {0}, window = {0}, color;
    if (configDirectory.length) P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, S("Settings.conf")), &text);
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        while (line.length && line.value[0] == ' ') line = StrFrom(line, 1);
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!line.length || line.value[0] == '#' || !equals.exists) continue;
        String name = StrFromTo(line, 0, (i64)equals.value), value = StrFrom(line, equals.value + 1);
        while (name.length && name.value[name.length - 1] == ' ') --name.length;
        while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
        // A theme line replaces the colors set before it; an empty one leaves the theme to the system.
        if (StrIsEqual(name, S("theme")) && value.length) theme = value, own = false, system = false;
        else if (StrIsEqual(name, S("theme.light"))) light = value;
        else if (StrIsEqual(name, S("theme.dark"))) dark = value;
        else if (StrIsEqual(name, S("transparent"))) transparent = Prog__SettingOn(value);
        else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionOpenings[i])) opening = (u8)i;
        }
        else if (StrIsEqual(name, S("glass.window")) && Prog__ParseColor(value, &color)) glass = color, glassOwn = true;
        else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionBackdrops[i])) backdrop = (u8)i;
        }
        else if (StrIsEqual(name, S("color.window")) && Prog__ParseColor(value, &color)) window = color, own = true;
    }
    b32 lightMode = system && !P_PrefersDarkColors();
    String scheme = lightMode ? (light.length ? light : S("light")) : system ? dark : theme;
    u32 groups[Prog_ColorGroupCount];
    if (Prog__BuiltInScheme(scheme, groups) == UINT32_MAX && scheme.length) {
        // A custom one's file, by its name in either case.
        P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, configDirectory, NULL);
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            String file = listing.files.v[i].name, colors = {0};
            if (file.length != scheme.length + Prog_SchemeExtension.length || !Prog__EqualFolded(file, StrFormat(scratch.arena, "%S%S", scheme, Prog_SchemeExtension))) continue;
            if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, file), &colors)) Prog__ReadSchemeText(colors, groups);
            break;
        }
    }
    u32 result = groups[Prog_Option_ColorClear - Prog_Option_ColorClear];
    b32 tinted = transparent && glassOwn;
    R_Color chosen = tinted ? glass : own && !lightMode ? window : (R_Color){0};
    if (tinted || (own && !lightMode)) result = (u32)(chosen.r * 255 + 0.5f) << 16 | (u32)(chosen.g * 255 + 0.5f) << 8 | (u32)(chosen.b * 255 + 0.5f);
    desc->background = result;
    desc->transparent = transparent;
    desc->backdrop = backdrop;
    desc->solid = opening == Prog_WindowOpening_Smooth;
    desc->atOnce = opening == Prog_WindowOpening_Instant;
    ReleaseScratch(scratch);
}

// How much of its glass a see-through window shows at `now`, 0 to 1. While the system eases it in, it draws no blur behind it, so that the window
// would be clear; it is as good as opaque instead until `backdropAt`, and turns to glass over a fifth of a second from then.
function f32 Prog_OpeningGlass(u64 backdropAt, u64 now, b32 animate)
{
    if (now < backdropAt) return 0;
    f32 t = backdropAt && animate ? MinF32((f32)(now - backdropAt) / 200000.0f, 1) : 1;
    return t * t * (3 - 2 * t);
}

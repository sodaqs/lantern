// The program from start to end: its state made, its settings read, what waits for the first frame, and its state let go of.

// Whether the window has what its first frame should show: the folder listed, the sidebar's places, and every file icon the last build drew.
function b32 Prog_ReadyToShow(const Prog_State *state)
{
    return !state->panel.loading && !state->panel.directoryJob && (state->sidebar.places.header.count || !state->sidebar.placesWanted) && !state->icons.pending;
}

typedef struct Prog__TidyInput {
    String cache;
    String *torrents;  // those still downloading or waiting, whose downloads stay
    u64 torrentCount;
} Prog__TidyInput;

function void Prog__TidyRun(P_Job *job)
{
    const Prog__TidyInput *input = job->input;
    P_RemoveStaleRunFolders();
    Prog_TidyTorrents(&job->arena, input->cache, input->torrents, input->torrentCount);
    b32 *waits = job->result = ArenaPushStruct(&job->arena, b32);
    *waits = P_RefreshInstallEntry();
}

function b32 Prog__TidyDone(Prog_State *state, P_Job *job)
{
    const b32 *waits = job->result;
    if (waits && *waits) Prog_NotifyWinEKey(state);
    return false;
}

global const Prog_JobType Prog_TidyJob = { .name = "Tidy", .queue = Prog_Queue_Long, .run = Prog__TidyRun, .done = Prog__TidyDone };

// Removes, in a job, what the runs that are over left in their run folders: the files taken out of archives to be opened or previewed,
// which another program may have had open while they ran; and what is kept of torrents' downloads long given up; and brings the installed
// app's entry up to date. The app's start does it, not every state, so that the tests leave them be.
function void Prog_TidyRunFolders(Prog_State *state)
{
    P_Job *job = Prog_JobCreate(state, &Prog_TidyJob, Prog_JobOwner_Window);
    Prog__TidyInput *input = job->input = ArenaPushStruct(&job->arena, Prog__TidyInput);
    input->cache = StrCopy(&job->arena, state->cacheDirectory);
    input->torrentCount = state->torrents.v.header.count;
    input->torrents = ArenaPushArray(&job->arena, input->torrentCount + 1, String);
    for (u64 i = 0; i < input->torrentCount; ++i) {
        String line = state->torrents.v.v[i];
        input->torrents[i] = StrCopy(&job->arena, StrFromTo(line, 0, (i64)StrIndexChar(line, '\t', SSF_CountOnFail).value));
    }
    P_JobSubmit(job);
}

// The window shows: what waited while it opened starts, in every panel.
function void Prog_Opened(Prog_State *state)
{
    if (!state->opening) return;
    state->opening = false;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        Prog_MeasureFolders(state);
        if (state->gitPanel.again && !state->gitPanel.job) Prog_RequestGitStatus(state, state->tab.directory.path);
        Prog_WarmPdf(state);
        Prog_WarmMenu(state);
    }
    Prog_UsePanel(state, state->activePanel);
    Prog_TidyRunFolders(state);
}

function void Prog_LoadSettings(Prog_State *state, String configDirectory, String cacheDirectory)
{
    ArenaClear(&state->settingsArena);
    state->configDirectory = StrCopy(&state->settingsArena, configDirectory);
    state->cacheDirectory = StrCopy(&state->settingsArena, cacheDirectory);
    Prog_ReadUpdate(state);
    if (!configDirectory.length) return;
    b32 found = false;
    Prog_LoadList(state, Prog_BookmarksFile, &state->sidebar.bookmarkArena, &state->sidebar.bookmarks, &found);
    Prog_LoadLayouts(state);
    // The sidebar's groups stay open or closed from the last run, whatever the window starts with.
    Scratch session = GetScratch();
    String text = {0};
    if (P_ReadFile(session.arena, Prog_JoinPath(session.arena, configDirectory, Prog_SessionFile), &text)) {
        // The window's size comes back whatever the start opens, the last run's panels or the folders it was given.
        text = Prog_ApplyWindowLine(text);
        ArrayStr lines = StrSplit(session.arena, text, '\n');
        for (u64 l = 0; l < lines.header.count; ++l) {
            String line = lines.v[l];
            // The groups' order, every group once, the user's own as Groups.conf has them.
            if (line.length > 11 && StrIsEqual(StrFromTo(line, 0, 11), S("grouporder "))) {
                line = StrFrom(line, 11);
                u32 count = Prog_SidebarGroupCount(state), seen = 0, read = 0;
                u8 order[Prog_SidebarGroupMax] = {0};
                for (u64 group = 0; read < count && Prog_TakeNumber(&line, &group) && group < count && !(seen & (1u << group)); ++read) {
                    seen |= 1u << group;
                    order[read] = (u8)group;
                }
                if (read == count) {
                    MemCopy(state->sidebar.groupOrder, order, sizeof(order));
                    state->sidebar.groupsOrdered = true;
                }
                continue;
            }
            if (line.length < 7 || !StrIsEqual(StrFromTo(line, 0, 7), S("groups "))) continue;
            line = StrFrom(line, 7);
            for (u32 g = 0; g < Prog_Group_Count; ++g) {
                u64 toggled = 0;
                if (Prog_TakeNumber(&line, &toggled)) state->sidebar.groupToggled[g] = toggled != 0;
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
        Prog_SetList(&state->sidebar.bookmarkArena, &state->sidebar.bookmarks, paths, count);
        ReleaseScratch(scratch);
    }
    Prog_LoadRecents(state);
    Prog_LoadList(state, Prog_FolderViewsFile, &state->browser.folderViewArena, &state->browser.folderViews, &found);
    Prog_LoadList(state, Prog_MenuPinsFile, &state->menu.pinArena, &state->menu.pins, &found);
    Prog_ListLanguages(state);
    Prog_LoadList(state, Prog_MenuHiddenFile, &state->menu.hiddenArena, &state->menu.hidden, &found);
    Prog_LoadList(state, Prog_MenuOrderFile, &state->menu.orderArena, &state->menu.order, &found);
    Prog_LoadList(state, Prog_PlacesHiddenFile, &state->sidebar.placesHiddenArena, &state->sidebar.placesHidden, &found);
    Prog_LoadList(state, Prog_PlacesOrderFile, &state->sidebar.placesOrderArena, &state->sidebar.placesOrder, &found);
    Prog_LoadUserGroups(state);
    Prog_LoadServers(state);
    Prog_LoadList(state, Prog_MutedNoticesFile, &state->muted.arena, &state->muted.kinds, &found);
    Prog_LoadList(state, Prog_TorrentsFile, &state->torrents.arena, &state->torrents.v, &found);
    Prog_LoadList(state, Prog_QuickCommandsFile, &state->palette.quickArena, &state->palette.quickCommands, &found);
    if (!found) Prog_DefaultQuick(state);
    Prog_ReloadSettingsFile(state);
    // Recents kept only for a run start empty.
    if (state->options.storeRecents != Prog_StoreRecents_Persistent) Prog_SetRecents(state, NULL, NULL, 0);
    P_DirectoryWatchStop(&state->settings.watch);
    P_DirectoryWatchStart(&state->settings.watch, configDirectory, state->wake, state->wakeUser);
}

// A start without folders to open: the last run's panels and tabs, or the place the settings name.
function void Prog_StartUp(Prog_State *state)
{
    // A layout that is gone leaves the last run's panels.
    String layout = StrMake((const char *)state->options.startupLayout, state->options.startupLayoutLength);
    if (layout.length && Prog_ApplyLayout(state, layout)) return;
    if (state->options.startup == Prog_Startup_LastSession || layout.length) {
        Prog_LoadSession(state);
        return;
    }
    Scratch scratch = GetScratch();
    String home = state->options.startup == Prog_Startup_Home ? Prog_HomePath(scratch.arena) : (String){0};
    Prog_RequestDirectory(state, home.length ? home : Prog_ThisPC, true, 0);
    ReleaseScratch(scratch);
}

function b32 Prog_Init(Prog_State *state, String path, P_JobWakeCallback *wake, void *user)
{
    state->settings.longPaths = P_LongPathsEnabled();
    state->wake = wake;
    state->wakeUser = user;
    // The quick ones by the processor. For the tools a worker for each transfer slot, two for the players, as one stopped may still be ending, and
    // for a fetch and a pull of two repositories; for the long ones a worker for each transfer slot, and four for the rest.
    const u32 workers[Prog_Queue_Count] = { [Prog_Queue_Thumbnails] = 4, [Prog_Queue_Tools] = Prog_TransferSlots + 5, [Prog_Queue_Tags] = 1, [Prog_Queue_Long] = Prog_MaxTransfers + 4 };
    b32 ready = true;
    for (u32 i = 0; i < Prog_Queue_Count && ready; ++i) ready = P_JobsInit(&state->queues[i], &state->queueArenas[i], workers[i], wake, user);
    if (!ready) {
        for (u32 i = 0; i < Prog_Queue_Count; ++i) {
            P_JobsShutdown(&state->queues[i]);
            ArenaRelease(&state->queueArenas[i]);
        }
        return false;
    }
    // Settings loaded after replace it with the starred commands.
    Prog_DefaultQuick(state);
    Prog_EnsureTab(state);
    Arena temporary = {0};
    // This PC is no folder to resolve.
    String absolute = StrIsEqual(path, Prog_ThisPC) ? path : P_AbsolutePath(&temporary, path);
    if (absolute.length) Prog_RequestDirectory(state, absolute, true, 0);
    else state->panel.error = Tr("Cannot resolve the initial directory");
    ArenaRelease(&temporary);
    return true;
}

// The next job that is done, of the quick ones first.
function P_Job *Prog__NextDone(Prog_State *state)
{
    P_Job *result = NULL;
    for (u32 i = 0; i < Prog_Queue_Count && !result; ++i) result = P_JobTakeCompleted(&state->queues[i]);
    return result;
}

// Gives a finished job back to who asked for it: to its panel, or once that is closed, only for the state to let go of it. True when what is
// shown changed.
function b32 Prog__TakeJob(Prog_State *state, P_Job *job)
{
    const Prog_JobType *type = job->type;
    b32 result = false;
    u32 panel = job->owner == Prog_JobOwner_Window ? state->activePanel : Prog_PanelIndex(state, job->owner);
    if (panel != UINT32_MAX) {
        Prog_UsePanel(state, panel);
        result = type->done && type->done(state, job);
    } else if (type->gone) {
        type->gone(state, job);
    }
    P_JobRelease(job);
    return result;
}

// Gives what the jobs that are done came to back to who asked for it. True when what is shown changed.
function b32 Prog__TakeJobs(Prog_State *state)
{
    b32 result = false;
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) result |= Prog__TakeJob(state, job);
    Prog_UsePanel(state, state->activePanel);
    return result;
}

// Before each frame: what happens by itself, and what the jobs that are done came to. True when what is shown changed. The order matters: the
// settings come first, as the rest goes by them, and git, the torrents and the inspector after the jobs are taken, as they go on from what those
// brought. Every tick leaves the active panel the current one.
function b32 Prog_Tick(Prog_State *state)
{
    u64 now = PlatformNowMicroseconds();
    Prog_EnsurePanel(state);
    b32 result = Prog_SettingsTick(state);
    result |= Prog_BrowserTick(state, now);
    Prog_UpdatesTick(state);
    Prog_SidebarTick(state, now);
    Prog_GoToTick(state, now);
    result |= Prog_ServersTick(state, now);
    result |= Prog__TakeJobs(state);
    Prog_GitTick(state, now);
    Prog_TorrentsTick(state);
    Prog_LookUpPrograms(state);
    Prog_InspectorTick(state);
    return result;
}

function void Prog_Release(Prog_State *state)
{
    Prog_CloseMenu(state);
    if (state->window.mcpWanted) PlatformControlStop();
    state->window.mcpWanted = false;
    // The session is written while the panels still hold it, by whichever window closes last, so that one is the next run's.
    if (state->configDirectory.length && state->panelCount && !state->window.leavesSession) {
        Scratch scratch = GetScratch();
        P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, Prog_SessionFile), Prog_LayoutText(scratch.arena, state));
        ReleaseScratch(scratch);
    }
    // Watch threads wake the window, like the workers, so they stop first.
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        Prog_ReleaseCurrentPanel(state);
    }
    ArenaRelease(&state->menu.arena);
    P_DirectoryWatchStop(&state->settings.watch);
    ArenaRelease(&state->settings.watch.arena);
    P_DirectoryWatchStop(&state->opened.watch);
    ArenaRelease(&state->opened.watch.arena);
    // A disk usage scan stops rather than walking a drive to its end first.
    if (state->usage.job) P_RequestCancel(&state->usage.job->cancelToken);
    for (u32 i = Prog_Queue_Count; i--;) P_JobsShutdown(&state->queues[i]);
    // Shutting down drops saves still waiting in the queue, and the workers are done, so the lists are written once more here.
    if (state->configDirectory.length) {
        Scratch scratch = GetScratch();
        ArrayStr lists[3] = { state->sidebar.bookmarks, state->browser.recents, state->torrents.v };
        String files[3] = { Prog_BookmarksFile, Prog_RecentsFile, Prog_TorrentsFile };
        for (u32 i = 0; i < 3; ++i) {
            // The torrents only when there are some or their save was still on its way, so that a run without any leaves no file.
            if (i == 2 && !state->torrents.v.header.count && !state->saves.saving[8]) continue;
            String text = i == 1 ? Prog_RecentsText(scratch.arena, state) : Prog_ListText(scratch.arena, lists[i]);
            P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, files[i]), text);
        }
        ReleaseScratch(scratch);
    }
    UI_Release(&state->ui);
    ArenaRelease(&state->usage.scan.arena);
    ArenaRelease(&state->usage.cellsArena);
    ArenaRelease(&state->frameArena);
    ArenaRelease(&state->icons.arena);
    for (u32 i = 0; i < Prog_ThumbnailSlots; ++i) ArenaRelease(&state->icons.thumbnailSlots[i].arena);
    ArenaRelease(&state->icons.folderPictureArena);
    // The jobs of the connections still being made lie in the queues' arenas.
    Prog_ReleaseServers(state);
    for (u32 i = 0; i < Prog_Queue_Count; ++i) ArenaRelease(&state->queueArenas[i]);
    ArenaRelease(&state->inspector.bulkArena);
    R_TextureRelease(state->inspector.bulkCover);
    ArenaRelease(&state->icons.thumbnailWaitArena);
    ArenaRelease(&state->icons.warmArena);
    ArenaRelease(&state->browser.closedArena);
    ArenaRelease(&state->files.confirmArena);
    ArenaRelease(&state->sidebar.placesArena);
    ArenaRelease(&state->sidebar.drivesSeenArena);
    ArenaRelease(&state->sidebar.sharesArena);
    ArenaRelease(&state->sidebar.placesHiddenArena);
    ArenaRelease(&state->sidebar.placesOrderArena);
    ArenaRelease(&state->opened.arena);
    ArenaRelease(&state->sidebar.userGroupsArena);
    ArenaRelease(&state->settingsArena);
    ArenaRelease(&state->settings.runArena);
    ArenaRelease(&state->sidebar.bookmarkArena);
    ArenaRelease(&state->browser.recentArena);
    ArenaRelease(&state->files.undoArena);
    ArenaRelease(&state->files.redoArena);
    ArenaRelease(&state->menu.pinArena);
    ArenaRelease(&state->muted.arena);
    ArenaRelease(&state->palette.quickArena);
    ArenaRelease(&state->browser.sizeArena);
    ArenaRelease(&state->sidebar.treeArena);
    ArenaRelease(&state->inspector.tipArena);
    ArenaRelease(&state->goTo.arena);
    ArenaRelease(&state->goTo.historyArena);
    ArenaRelease(&state->browser.filesArena);
    ArenaRelease(&state->browser.filesListArena);
    ArenaRelease(&state->goTo.knownArena);
    ArenaRelease(&state->index.touchedArena);
    Prog_IndexRelease(&state->index.drives);
    Prog_IndexRelease(&state->index.last);
    ArenaRelease(&state->goTo.foundArena);
    ArenaRelease(&state->goTo.rowsArena);
    for (u32 i = 0; i < Prog_LongLines; ++i) ArenaRelease(&state->inspector.longLines[i].arena);
    ArenaRelease(&state->preview.arena);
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
        else if (StrIsEqual(name, S("transparent"))) transparent = Prog_SettingOn(value);
        else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionOpenings[i])) opening = (u8)i;
        }
        else if (StrIsEqual(name, S("glass.window")) && Prog_ParseColor(value, &color)) glass = color, glassOwn = true;
        else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionBackdrops[i])) backdrop = (u8)i;
        }
        else if (StrIsEqual(name, S("color.window")) && Prog_ParseColor(value, &color)) window = color, own = true;
    }
    b32 lightMode = system && !P_PrefersDarkColors();
    String scheme = lightMode ? (light.length ? light : S("light")) : system ? dark : theme;
    u32 groups[Prog_ColorGroupCount];
    if (Prog_BuiltInScheme(scheme, groups) == UINT32_MAX && scheme.length) {
        // A custom one's file, by its name in either case.
        P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, configDirectory, NULL);
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            String file = listing.files.v[i].name, colors = {0};
            if (file.length != scheme.length + Prog_SchemeExtension.length || !Prog_EqualFolded(file, StrFormat(scratch.arena, "%S%S", scheme, Prog_SchemeExtension))) continue;
            if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, file), &colors)) Prog_ReadSchemeText(colors, groups);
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

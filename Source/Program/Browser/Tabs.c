// Tabs: opened, closed, moved and dropped.

function void Prog__SwapTab(Prog_State *state, Prog_Tab *tab)
{
#define Prog__SwapField(type, name) { type swap = state->name; state->name = tab->name; tab->name = swap; }
    Prog_TabFields(Prog__SwapField)
#undef Prog__SwapField
}

function void Prog__ReleaseTab(Prog_Tab *tab)
{
    Prog_ReleasePreview(&tab->preview);
    ArenaRelease(&tab->tab.directoryArena);
    ArenaRelease(&tab->tab.historyArena);
    ArenaRelease(&tab->tab.treeArena);
    ArenaRelease(&tab->tab.treeAllArena);
    ArenaRelease(&tab->tab.groupArena);
    ArenaRelease(&tab->tab.viewArena);
    *tab = (Prog_Tab){0};
}

// The folder tab `index` shows, or is about to show when it has not listed one yet.
function String Prog_TabPath(const Prog_State *state, u32 index)
{
    b32 shown = index == state->panel.activeTab;
    const Prog_Directory *directory = shown ? &state->tab.directory : &state->panel.tabs[index].tab.directory;
    const ArrayStr *history = shown ? &state->tab.history : &state->panel.tabs[index].tab.history;
    u64 at = shown ? state->tab.historyAt : state->panel.tabs[index].tab.historyAt;
    if (directory->path.length) return directory->path;
    if (shown && state->panel.directoryJob) return ((Prog_ListInput *)state->panel.directoryJob->input)->path;
    return at < history->header.count ? history->v[at] : (String){0};
}

// Where a new tab opens, by the settings; `current` stands in for the shown folder.
function String Prog_NewTabPath(Prog_State *state, Arena *arena, String current)
{
    if (state->options.newTab == Prog_NewTab_Root) return Prog_ThisPC;
    String home = state->options.newTab == Prog_NewTab_Home ? Prog_HomePath(arena) : (String){0};
    return home.length ? home : current;
}

function b32 Prog_RoomForTab(Prog_State *state)
{
    Prog_EnsureTab(state);
    if (state->panel.tabCount < Prog_MaxTabs) return true;
    Prog_Notify(state, Prog_NoticeKind_Warning, S("tabs.full"), Tr("No room for another tab"), Tr("Close a tab to open one more."));
    return false;
}

// Opens `path` in a new tab before the tab `at`, its index being that then.
function b32 Prog_OpenTab(Prog_State *state, String path, u32 at, b32 activate)
{
    if (!path.length || !Prog_RoomForTab(state)) return false;
    // What only connecting to its server tells the folder of opens once that is done.
    if (Prog_IsServerAddress(path) && (!P_IsServerPath(path) || path.length == Prog_ServerRoot(path).length)) {
        Prog_OpenServer(state, StrCopy(&state->frameArena, path), (String){0}, true);
        return true;
    }
    at = Min(at, state->panel.tabCount);
    u32 settings = Prog_SettingsSlot(state);
    if (settings != UINT32_MAX && at <= settings) state->browser.settingsTab.at = settings + 1;
    MemMove(&state->panel.tabs[at + 1], &state->panel.tabs[at], (state->panel.tabCount - at) * sizeof(Prog_Tab));
    ++state->panel.tabCount;
    if (at <= state->panel.activeTab) ++state->panel.activeTab;
    Prog_Tab *tab = &state->panel.tabs[at];
    // It starts in the default view, by name in Details with the usual columns and its inspector closed, whatever the shown tab has; a locked folder brings back its own.
    *tab = (Prog_Tab){ .id = ++state->nextTabId, .tab.showHidden = state->tab.showHidden, .tab.zoom = Prog_DefaultView(state).zoom };
    // The tab lists its folder when it is first shown.
    ArrayPush(&tab->tab.historyArena, tab->tab.history, StrCopy(&tab->tab.historyArena, path));
    if (activate) Prog_SelectTab(state, at);
    return true;
}

// A window of its own for `path`, the run started for it told This PC by a flag, as it is no folder, and the tab's `traits` by another.
function P_FileError Prog_OpenWindow(Prog_State *state, String path, String traits)
{
    String option = traits.length ? StrFormat(&state->frameArena, "--tab=%S", traits) : (String){0};
    return P_OpenWindow(&state->frameArena, StrIsEqual(path, Prog_ThisPC) ? S("--this-pc") : path, option);
}

// The most selected names a moved tab takes along, which keeps the command line of a window started for it within the system's limit.
#define Prog_TabTraitNames 500

// What a tab takes along besides its folder when it moves, as "zoom=300\tscroll=120\tfocus=name\tselect=name\tselect=other": its zoom, how
// far its list is scrolled while it is shown, the item it has focused and the items selected.
function String Prog_TabTraits(Prog_State *state, u32 index)
{
    b32 shown = index == state->panel.activeTab;
    const Prog_Tab *tab = &state->panel.tabs[index];
    u32 zoom = shown ? state->tab.zoom : tab->tab.zoom;
    const Prog_Directory *directory = shown ? &state->tab.directory : &tab->tab.directory;
    b32 focused = shown ? state->tab.hasFocus : tab->tab.hasFocus;
    u64 row = shown ? state->tab.focusedRow : tab->tab.focusedRow;
    StrBuilder text = {0};
    StrBuildStr(&state->frameArena, &text, StrFormat(&state->frameArena, "zoom=%u", zoom));
    UI_Block *list = shown && UI ? UI_Find(UI_KeyFromStr(Prog_PanelKeySeed(Prog_PanelId(state)), S("Files"))) : NULL;
    if (list && list->scrollOffset.y > 0) StrBuildStr(&state->frameArena, &text, StrFormat(&state->frameArena, "\tscroll=%u", (u32)list->scrollOffset.y));
    if (focused && row < directory->count) StrBuildStr(&state->frameArena, &text, StrFormat(&state->frameArena, "\tfocus=%S", directory->entries[row].file.name));
    u32 names = 0;
    for (u64 i = 0; i < directory->count && names < Prog_TabTraitNames; ++i) {
        if (!directory->entries[i].selected) continue;
        StrBuildStr(&state->frameArena, &text, StrFormat(&state->frameArena, "\tselect=%S", directory->entries[i].file.name));
        ++names;
    }
    return text.buffer;
}

// Gives the shown tab the `traits` Prog_TabTraits wrote, as it lands where it was moved: its zoom at once, and its scroll, focused item and
// selection once listed.
function void Prog_ApplyTabTraits(Prog_State *state, String traits)
{
    ArrayStr parts = StrSplit(&state->frameArena, traits, '\t');
    Prog_PickNone(state);
    state->panel.pickScrollSet = false;
    for (u64 i = 0; i < parts.header.count; ++i) {
        String part = parts.v[i];
        if (StrIsEqual(StrFromTo(part, 0, 5), S("zoom="))) {
            u64 zoom = 0;
            String digits = StrFrom(part, 5);
            if (Prog_TakeNumber(&digits, &zoom)) state->tab.zoom = Prog_ZoomFromSaved(zoom);
        } else if (StrIsEqual(StrFromTo(part, 0, 7), S("scroll="))) {
            u64 scroll = 0;
            String digits = StrFrom(part, 7);
            if (Prog_TakeNumber(&digits, &scroll)) state->panel.pickScroll = (f32)scroll, state->panel.pickScrollSet = true;
        } else if (StrIsEqual(StrFromTo(part, 0, 7), S("select="))) {
            Prog_PickNext(state, StrFrom(part, 7));
        } else if (StrIsEqual(StrFromTo(part, 0, 6), S("focus="))) {
            Prog_SelectNext(state, StrFrom(part, 6));
        }
    }
}

// Folders a later run of the program handed this one, a line each, each in a new tab of the active panel after its shown one, the last shown.
// A tab dragged over from another window follows its folder with its traits, after a tab character. Flags before the folders, as the run
// was given them, say how they open: --replace in the shown tab, which stays shown with the next ones in tabs behind it, --split or
// --split=bottom each in a new split of the active panel, and --inspect with the inspector showing a file given.
function void Prog_OpenPaths(Prog_State *state, String text)
{
    // A tab dragged over from another window goes into the strip slot it made room in, else after the active panel's shown tab.
    u32 into = state->browser.foreignDrag && state->browser.foreignOver ? Prog_PanelIndex(state, state->browser.foreignPanel) : UINT32_MAX;
    state->browser.foreignDrag = false;
    if (into != UINT32_MAX) Prog_ActivatePanel(state, into);
    Prog_UsePanel(state, state->activePanel);
    ArrayStr lines = StrSplit(&state->frameArena, text, '\n');
    b32 replace = false, inspect = false, kept = false, select = false;
    u32 splitKind = Prog_SplitKind_None;
    for (u64 i = 0; i < lines.header.count; ++i) {
        String line = lines.v[i];
        if (line.length > 2 && line.value[0] == '-' && line.value[1] == '-') {
            replace |= StrIsEqual(line, S("--replace"));
            inspect |= StrIsEqual(line, S("--inspect"));
            // The items that follow shown selected in their folders, folders too, as a file manager's ShowItems asks.
            select |= StrIsEqual(line, S("--select"));
            // Go To over whatever program started this, as its global key opens it.
            if (StrIsEqual(line, S("--go-to"))) Prog_QueueCommand(state, Prog_CommandKind_GoToAnywhere, 1, 0, 0);
            if (StrIsEqual(line, S("--split")) || StrIsEqual(line, S("--split=right"))) splitKind = Prog_SplitKind_Horizontal;
            if (StrIsEqual(line, S("--split=bottom"))) splitKind = Prog_SplitKind_Vertical;
            continue;
        }
        Index split = StrIndexChar(line, '\t', SSF_None);
        String path = split.exists ? StrFromTo(line, 0, (i64)split.value) : line;
        if (!path.length) continue;
        Prog_LeaveSettings(state);
        u32 count = state->panel.tabCount;
        b32 file = !split.exists && !P_IsServerPath(path) && P_PathExists(path) && (select || !P_IsDirectory(path));
        if (splitKind != Prog_SplitKind_None || replace) {
            String folder = file ? Prog_ParentPath(path) : path;
            if (splitKind != Prog_SplitKind_None) Prog_SplitPanel(state, state->activePanel, (Prog_SplitKind)splitKind, false, folder);
            else Prog_RequestDirectory(state, folder, true, 0);
            if (file) Prog_SelectNext(state, Prog_FolderName(path));
            // The next folders in tabs of their own after the one replaced, which stays shown, as showing another would stop its listing.
            kept |= replace;
            replace = false;
            if (file && inspect) Prog_ShowInspector(&state->preview, true);
            continue;
        }
        // A file, as Show in Lantern passes one, opens its folder with it selected.
        if (file) {
            if (Prog_ShowInFolder(state, path, true) && inspect) Prog_ShowInspector(&state->preview, true);
            continue;
        }
        if (into != UINT32_MAX) Prog_OpenTabInSlot(state, path, state->browser.foreignSlot, !kept);
        else Prog_OpenTab(state, path, state->panel.activeTab + 1, !kept);
        into = UINT32_MAX;
        if (split.exists && state->panel.tabCount > count) Prog_ApplyTabTraits(state, StrFrom(lines.v[i], split.value + 1));
    }
}

// Shows the item at `path` selected in its folder, in a new tab after the active one with `inTab`; false when it cannot, as with no room for another tab, which Prog_OpenTab's notice says.
function b32 Prog_ShowInFolder(Prog_State *state, String path, b32 inTab)
{
    String parent = Prog_ParentPath(path), name = Prog_FolderName(path);
    if (!parent.length || StrIsEqual(parent, path) || name.length > sizeof(state->browser.selectText)) return false;
    if (inTab && !Prog_OpenTab(state, parent, state->panel.activeTab + 1, true)) return false;
    Prog_LeaveSettings(state);
    Prog_SelectNext(state, name);
    // It scrolls into sight, though a tab from the session would start scrolled where it was.
    state->panel.pickScrollSet = false;
    if (!inTab) {
        // A tab not listed yet goes to its folder, rather than taking it again into its history.
        state->tab.expanded = false;
        Prog_RequestDirectory(state, parent, !Prog_SamePath(parent, Prog_TabPath(state, state->panel.activeTab)), 0);
    }
    return true;
}

function void Prog_SelectTab(Prog_State *state, u32 index)
{
    Prog_EnsureTab(state);
    if (index >= state->panel.tabCount) return;
    // A tab shown leaves the Settings tab, were it the one shown before that.
    Prog_LeaveSettings(state);
    Prog_CloseMenu(state);
    if (index == state->panel.activeTab) return;
    // Work tied to the rows of the tab being left stops; a listing on its way is dropped, so that tab keeps the folder it showed.
    Prog_DropRename(state);
    Prog_TypeInFilter(state, false);
    state->browser.hasHoverRow = false;
    if (state->panel.directoryJob) {
        P_RequestCancel(&state->panel.directoryJob->cancelToken);
        state->panel.directoryJob = NULL;
        ++state->panel.generation;
    }
    state->panel.loading = false;
    if (state->panel.measureJob) {
        P_RequestCancel(&state->panel.measureJob->cancelToken);
        state->panel.measureJob = NULL;
    }
    P_DirectoryWatchStop(&state->panel.watch);
    Prog__StopTreeWatches(state);
    state->panel.watchDirty = false;
    Prog_ShowError(state, (String){0});

    Prog_HoldPreview(state);
    Prog__SwapTab(state, &state->panel.tabs[state->panel.activeTab]);
    state->panel.activeTab = index;
    Prog__SwapTab(state, &state->panel.tabs[index]);
    Prog_ResumePreview(state);
    // The inspector's folder list lists the tab's folder.
    if (!state->panels[state->currentPanel].inspectorOf) {
        if (state->preview.shown && state->preview.folder && state->preview.path.length) Prog_ListInInspector(state, state->preview.path);
        else Prog_DropInspectorPanel(state, state->panels[state->currentPanel].id);
    }

    // Totals of the old listing are matched by name, as after a refresh.
    ++state->panel.listing;
    state->panel.restoreScroll = true;
    if (state->tab.directory.path.length) {
        // The tab's folder may have changed while it was hidden.
        P_DirectoryWatchStart(&state->panel.watch, Prog_WatchedFolder(state), state->wake, state->wakeUser);
        Prog_StartTreeWatches(state);
        Prog_Reload(state);
    } else if (state->tab.historyAt < state->tab.history.header.count) {
        Prog_RequestDirectory(state, state->tab.history.v[state->tab.historyAt], false, state->tab.historyAt);
    }
}

// The panels of the layout, leaving out the ones an inspector lists a folder in.
function u32 Prog_LayoutPanels(const Prog_State *state)
{
    // A panel sliding out is gone already.
    u32 result = 0;
    for (u32 i = 0; i < state->panelCount; ++i) result += state->panels[i].inspectorOf == 0 && state->panels[i].id != state->browser.closingPanel;
    return result;
}

// Closes at once the panel sliding out, if one is, keeping the panel the keyboard is in active.
function void Prog_FinishClosingPanel(Prog_State *state)
{
    if (!state->browser.closingPanel) return;
    u32 closing = Prog_PanelIndex(state, state->browser.closingPanel);
    u64 active = state->panels[state->activePanel].id;
    state->browser.closingPanel = 0;
    if (closing == UINT32_MAX) return;
    Prog_ClosePanel(state, closing);
    // Only made current again, as activating it would end a rename open in it against the panel made active meanwhile.
    u32 kept = Prog_PanelIndex(state, active);
    if (kept != UINT32_MAX && kept != state->activePanel) {
        Prog_UsePanel(state, kept);
        state->activePanel = kept;
    }
}

function void Prog_CloseTab(Prog_State *state, u32 index)
{
    Prog_EnsureTab(state);
    // A panel's only tab closes the panel, and the last panel's last tab the window.
    if (index < state->panel.tabCount && state->panel.tabCount == 1 && Prog_LayoutPanels(state) <= 1) {
        // With the Settings tab beside it the window stays and shows that, and a new tab takes the place of the closed one.
        if (state->browser.settingsTab.open) Prog_OpenTab(state, Prog_NewTabPath(state, &state->frameArena, Prog_TabPath(state, index)), 1, false);
        if (state->panel.tabCount > 1) {
            Prog_CloseTab(state, 0);
            Prog_ShowSettings(state);
            return;
        }
        state->browser.closedLastTab = true;
        PlatformWindowClose();
        return;
    }
    if (index < state->panel.tabCount && state->panel.tabCount == 1) {
        String path = Prog_TabPath(state, index);
        if (path.length) ArrayPush(&state->browser.closedArena, state->browser.closedTabs, StrCopy(&state->browser.closedArena, path));
        Prog_ClosePanelSliding(state, state->currentPanel);
        return;
    }
    if (index >= state->panel.tabCount || state->panel.tabCount == 1) return;
    String path = Prog_TabPath(state, index);
    if (path.length) ArrayPush(&state->browser.closedArena, state->browser.closedTabs, StrCopy(&state->browser.closedArena, path));
    // The neighbor to the right takes over a closed shown tab, else the one to the left; the Settings tab, while it is shown, stays so.
    b32 settings = state->browser.settingsTab.shown;
    u32 settingsSlot = Prog_SettingsSlot(state);
    if (index == state->panel.activeTab) Prog_SelectTab(state, index + 1 < state->panel.tabCount ? index + 1 : index - 1);
    state->browser.settingsTab.shown = settings;
    if (settingsSlot != UINT32_MAX && index < settingsSlot) state->browser.settingsTab.at = settingsSlot - 1;
    Prog__ReleaseTab(&state->panel.tabs[index]);
    MemMove(&state->panel.tabs[index], &state->panel.tabs[index + 1], (state->panel.tabCount - index - 1) * sizeof(Prog_Tab));
    --state->panel.tabCount;
    state->panel.tabs[state->panel.tabCount] = (Prog_Tab){0};
    if (state->panel.activeTab > index) --state->panel.activeTab;
}

// The window stays open, which its last tab closed had it close.
function void Prog_StayOpen(Prog_State *state) { state->browser.closedLastTab = false; }

function void Prog_MoveTab(Prog_State *state, u32 from, u32 to)
{
    Prog_EnsureTab(state);
    if (from >= state->panel.tabCount || to >= state->panel.tabCount || from == to) return;
    Prog_Tab moved = state->panel.tabs[from];
    if (from < to) MemMove(&state->panel.tabs[from], &state->panel.tabs[from + 1], (to - from) * sizeof(Prog_Tab));
    else MemMove(&state->panel.tabs[to + 1], &state->panel.tabs[to], (from - to) * sizeof(Prog_Tab));
    state->panel.tabs[to] = moved;
    u32 active = state->panel.activeTab;
    if (active == from) active = to;
    else if (from < active && active <= to) --active;
    else if (to <= active && active < from) ++active;
    state->panel.activeTab = active;
}

// The tabs the palette's text finds in its tab mode, best first: folder names holding it as typed, then paths that do, then names holding its letters in order.
// `out` has room for one more than Prog_MaxTabs; returns how many it holds.
function u32 Prog_TabMatches(const Prog_State *state, u32 *out)
{
    String text = Prog_EditText(&state->palette.text);
    u32 count = 0;
    for (u32 tier = 0; tier < 3; ++tier) {
        for (u32 slot = 0, slots = Prog_SlotCount(state); slot < slots && count <= Prog_MaxTabs; ++slot) {
            u32 i = Prog_TabInSlot(state, slot);
            b32 settings = i == Prog_SettingsIndex;
            String path = settings ? (String){0} : Prog_TabPath(state, i), name = settings ? Prog_CommandLabel(Prog_CommandKind_OpenOptions) : Prog_PathName(state, path);
            b32 named = Prog_ContainsFolded(name, text);
            b32 within = !named && Prog_ContainsFolded(path, text);
            b32 letters = !named && !within && Prog_FilterMatch(name, text, NULL);
            if ((tier == 0 && named) || (tier == 1 && within) || (tier == 2 && letters)) out[count++] = i;
        }
    }
    return count;
}

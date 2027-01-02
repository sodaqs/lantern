// The panels and tabs as text, for the next start and the saved layouts.

// One record per line: the layout's split nodes, then each panel and its tabs; a tab's path ends its line, so it may hold spaces.
function String Prog_SessionText(Arena *arena, Prog_State *state)
{
    // A panel sliding out is not kept.
    Prog_FinishClosingPanel(state);
    Prog_EnsureTab(state);
    StrBuilder text = {0};
    u32 active = state->activePanel;
    // The inspectors' panels are left out, and the others numbered among themselves.
    u32 numbers[Prog_MaxPanels] = {0}, count = 0;
    for (u32 p = 0; p < state->panelCount; ++p) numbers[p] = state->panels[p].inspectorOf ? UINT32_MAX : count++;
    u32 shown = state->panels[active].inspectorOf ? Prog_PanelIndex(state, state->panels[active].inspectorOf) : active;
    StrBuildStr(arena, &text, StrFormat(arena, "session 1\nactive %u\nsidebar %u\n", shown < state->panelCount ? numbers[shown] : 0, state->sidebar.hidden ? 1u : 0u));
    if (state->sidebar.width > 0) StrBuildStr(arena, &text, StrFormat(arena, "sidebarwidth %u\n", (u32)(state->sidebar.width + 0.5f)));
    StrBuildStr(arena, &text, S("groups"));
    for (u32 g = 0; g < Prog_Group_Count; ++g) StrBuildStr(arena, &text, state->sidebar.groupToggled[g] ? S(" 1") : S(" 0"));
    StrBuildChar(arena, &text, '\n');
    if (state->sidebar.groupsOrdered) {
        StrBuildStr(arena, &text, S("grouporder"));
        for (u32 g = 0; g < Prog_SidebarGroupCount(state); ++g) StrBuildStr(arena, &text, StrFormat(arena, " %u", (u32)state->sidebar.groupOrder[g]));
        StrBuildChar(arena, &text, '\n');
    }
    for (u32 i = 0; i < Prog_MaxSplits; ++i) {
        const Prog_Split *split = &state->splits[i];
        if (split->kind == Prog_SplitKind_None) continue;
        u32 panel = split->kind == Prog_SplitKind_Panel ? Prog_PanelIndex(state, split->panel) : UINT32_MAX;
        StrBuildStr(arena, &text, StrFormat(arena, "split %u %u %u %u %u %u\n", i, (u32)split->kind, (u32)split->first, (u32)split->second,
                                            panel < state->panelCount ? numbers[panel] : 0, (u32)(split->ratio * 1e6f)));
    }
    for (u32 p = 0; p < state->panelCount; ++p) {
        if (numbers[p] == UINT32_MAX) continue;
        Prog_UsePanel(state, p);
        // The panel's own view, not a locked folder's, which comes back with the folder.
        Prog_ViewSettings own = state->ownView ? state->ownSettings : Prog_CurrentView(state);
        StrBuildStr(arena, &text, StrFormat(arena, "panel %u %u %u\n", numbers[p], own.zoom, state->activeTab));
        if (state->miller) StrBuildStr(arena, &text, StrFormat(arena, "miller %u 1\n", numbers[p]));
        StrBuildStr(arena, &text, StrFormat(arena, "order %u %u %u %u\n", numbers[p], (u32)own.sort, own.descending ? 1u : 0u, (u32)own.folders));
        StrBuildStr(arena, &text, StrFormat(arena, "columns %u %S\n", numbers[p], Prog_ColumnsText(arena, own.columns)));
        // Its inspector's, from the inspector's panel while it is open.
        Prog_ViewSettings inspector = state->inspectorView;
        u32 inner = Prog_InspectorPanel(state, state->panels[p].id, false);
        if (inner != UINT32_MAX) {
            Prog_UsePanel(state, inner);
            inspector = Prog_CurrentView(state);
            Prog_UsePanel(state, p);
        }
        StrBuildStr(arena, &text, StrFormat(arena, "inspector %u %u %u %u %u %S\n", numbers[p], inspector.zoom, (u32)inspector.sort, inspector.descending ? 1u : 0u,
                                            (u32)inspector.folders, Prog_ColumnsText(arena, inspector.columns)));
        for (u32 t = 0; t < state->tabCount; ++t) {
            // The last tab closed comes back as a new tab would open.
            String path = state->closedLastTab ? Prog_NewTabPath(state, arena, Prog_TabPath(state, t)) : Prog_TabPath(state, t);
            StrBuildStr(arena, &text, StrFormat(arena, "tab %u %S\n", numbers[p], path));
            // Its filter and what it hides, which the tab opens with again.
            b32 shown = t == state->activeTab;
            const Prog_TextEdit *filter = shown ? &state->filter : &state->tabs[t].filter;
            b32 sticky = shown ? state->filterSticky : state->tabs[t].filterSticky, expanded = shown ? state->expanded : state->tabs[t].expanded;
            b32 hideFolders = shown ? state->hideFolders : state->tabs[t].hideFolders, hideFiles = shown ? state->hideFiles : state->tabs[t].hideFiles;
            if (filter->length || sticky || expanded || hideFolders || hideFiles) {
                StrBuildStr(arena, &text, StrFormat(arena, "filter %u %u %u %u %u %S\n", numbers[p], sticky ? 1u : 0u, expanded ? 1u : 0u, hideFolders ? 1u : 0u,
                                                    hideFiles ? 1u : 0u, Prog_EditText(filter)));
            }
            // A tree, with the folders unfolded in it, a tab between each.
            if (shown ? state->tree : state->tabs[t].tree) {
                const ArrayStr *open = shown ? &state->treeOpen : &state->tabs[t].treeOpen;
                StrBuildStr(arena, &text, StrFormat(arena, "tree %u ", numbers[p]));
                for (u64 o = 0; o < open->header.count; ++o) StrBuildStr(arena, &text, StrFormat(arena, o ? "\t%S" : "%S", open->v[o]));
                StrBuildChar(arena, &text, '\n');
            }
            // What its items are grouped by, its own rather than a locked folder's.
            b32 own = shown ? state->ownView : state->tabs[t].ownView;
            u32 groupBy = own ? (shown ? state->ownSettings : state->tabs[t].ownSettings).groupBy : shown ? state->groupBy : state->tabs[t].groupBy;
            if (groupBy) StrBuildStr(arena, &text, StrFormat(arena, "group %u %u\n", numbers[p], groupBy));
            // Its inspector, open in this tab alone.
            // The last tab closed comes back without its inspector, which was of its folder.
            if (!state->closedLastTab && (shown ? state->preview.shown : state->tabs[t].preview.shown)) StrBuildStr(arena, &text, StrFormat(arena, "inspect %u\n", numbers[p]));
        }
    }
    Prog_UsePanel(state, active);
    return text.buffer;
}

// Rebuilds the panels and tabs of `text` in a state that has just started with one panel and one tab; returns false, changing nothing, when `text` does not describe a whole layout.
function b32 Prog_RestoreSession(Prog_State *state, String text)
{
    Prog_EnsureTab(state);
    if (state->panelCount != 1 || state->tabCount != 1) return false;
    Scratch scratch = GetScratch();
    Prog_Split splits[Prog_MaxSplits] = {0};
    u32 splitPanel[Prog_MaxSplits] = {0};
    typedef struct { b32 sticky, expanded, hideFolders, hideFiles; String text; } Filter;
    typedef struct { b32 on; String folders; } Tree;
    struct { u32 zoom, activeTab, tabCount; b32 miller; String tabs[Prog_MaxTabs]; Filter filters[Prog_MaxTabs]; Tree trees[Prog_MaxTabs]; u8 groupBy[Prog_MaxTabs]; b32 inspect[Prog_MaxTabs]; Prog_ViewSettings view, inspector; } *panels =
        ArenaPushArray(scratch.arena, Prog_MaxPanels, typeof(*panels));
    u64 panelCount = 0, active = 0, sidebarHidden = 0, sidebarWidth = 0;
    b32 valid = false;
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        Index space = StrIndexChar(line, ' ', SSF_CountOnFail);
        String word = StrFromTo(line, 0, (i64)space.value), rest = StrFrom(line, Min(space.value + 1, line.length));
        u64 a = 0, b = 0, c = 0, d = 0, e = 0, f = 0;
        if (StrIsEqual(word, S("session"))) valid = Prog_TakeNumber(&rest, &a) && a == 1;
        else if (StrIsEqual(word, S("active"))) Prog_TakeNumber(&rest, &active);
        else if (StrIsEqual(word, S("sidebar"))) Prog_TakeNumber(&rest, &sidebarHidden);
        else if (StrIsEqual(word, S("sidebarwidth"))) Prog_TakeNumber(&rest, &sidebarWidth);
        else if (StrIsEqual(word, S("split"))) {
            if (!(Prog_TakeNumber(&rest, &a) && Prog_TakeNumber(&rest, &b) && Prog_TakeNumber(&rest, &c) && Prog_TakeNumber(&rest, &d) && Prog_TakeNumber(&rest, &e) && Prog_TakeNumber(&rest, &f))
                || a >= Prog_MaxSplits || b >= Prog_SplitKind_Count || c >= Prog_MaxSplits || d >= Prog_MaxSplits || e >= Prog_MaxPanels) valid = false;
            else {
                splits[a] = (Prog_Split){ .kind = (u8)b, .first = (u8)c, .second = (u8)d, .ratio = (f32)f / 1e6f };
                splitPanel[a] = (u32)e;
            }
        } else if (StrIsEqual(word, S("panel"))) {
            if (!(Prog_TakeNumber(&rest, &a) && Prog_TakeNumber(&rest, &b) && Prog_TakeNumber(&rest, &c)) || a != panelCount || a >= Prog_MaxPanels) valid = false;
            else panels[panelCount++] = (typeof(*panels)){ .zoom = Prog_ZoomFromSaved(b), .activeTab = (u32)c };
        } else if (StrIsEqual(word, S("order"))) {
            // A panel's sort, its direction and where its folders go; older sessions have none and keep the defaults.
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && Prog_TakeNumber(&rest, &b) && Prog_TakeNumber(&rest, &c) && Prog_TakeNumber(&rest, &d)) {
                panels[a].view.sort = (u8)Min(b, (u64)Prog_Sort_Count - 1);
                panels[a].view.descending = c != 0;
                panels[a].view.folders = (u8)Min(d, (u64)Prog_FolderSort_Count - 1);
            }
        } else if (StrIsEqual(word, S("columns"))) {
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount) Prog_ParseColumns(rest, &panels[a].view.columns);
        } else if (StrIsEqual(word, S("miller"))) {
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && Prog_TakeNumber(&rest, &b)) panels[a].miller = b != 0;
        } else if (StrIsEqual(word, S("inspector"))) {
            u64 g = 0;
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && Prog_TakeNumber(&rest, &b) && Prog_TakeNumber(&rest, &c) && Prog_TakeNumber(&rest, &d) &&
                Prog_TakeNumber(&rest, &g)) {
                Prog_ViewSettings *view = &panels[a].inspector;
                *view = (Prog_ViewSettings){ Prog_ZoomFromSaved(b), (u8)Min(c, (u64)Prog_Sort_Count - 1), d != 0, (u8)Min(g, (u64)Prog_FolderSort_Count - 1), {0}, Prog_GroupBy_None };
                Prog_ParseColumns(rest, &view->columns);
            }
        } else if (StrIsEqual(word, S("tab"))) {
            if (!Prog_TakeNumber(&rest, &a) || a + 1 != panelCount) valid = false;
            else if (rest.length && panels[a].tabCount < Prog_MaxTabs) panels[a].tabs[panels[a].tabCount++] = rest;
        } else if (StrIsEqual(word, S("filter"))) {
            // The last tab's; older sessions have none.
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && panels[a].tabCount && Prog_TakeNumber(&rest, &b) && Prog_TakeNumber(&rest, &c) &&
                Prog_TakeNumber(&rest, &d) && Prog_TakeNumber(&rest, &e)) {
                panels[a].filters[panels[a].tabCount - 1] = (Filter){ b != 0, c != 0, d != 0, e != 0, rest };
            }
        } else if (StrIsEqual(word, S("tree"))) {
            // The last tab's, its unfolded folders a tab apart.
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && panels[a].tabCount) panels[a].trees[panels[a].tabCount - 1] = (Tree){ true, rest };
        } else if (StrIsEqual(word, S("group"))) {
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && panels[a].tabCount && Prog_TakeNumber(&rest, &b)) {
                panels[a].groupBy[panels[a].tabCount - 1] = (u8)Min(b, (u64)Prog_GroupBy_Count - 1);
            }
        } else if (StrIsEqual(word, S("inspect"))) {
            if (Prog_TakeNumber(&rest, &a) && a + 1 == panelCount && panels[a].tabCount) panels[a].inspect[panels[a].tabCount - 1] = true;
        }
    }
    // The tree from the root must reach every panel once, each with a tab.
    u32 reached[Prog_MaxPanels] = {0};
    u32 stack[Prog_MaxSplits * 2], depth = 0, visits = 0;
    if (valid && splits[0].kind != Prog_SplitKind_None) stack[depth++] = 0;
    else valid = false;
    while (valid && depth) {
        u32 node = stack[--depth];
        const Prog_Split *split = &splits[node];
        if (++visits > Prog_MaxSplits) valid = false;
        else if (split->kind == Prog_SplitKind_Panel) valid = splitPanel[node] < panelCount && !reached[splitPanel[node]]++;
        else if (split->kind == Prog_SplitKind_None || split->first == node || split->second == node) valid = false;
        else {
            stack[depth++] = split->first;
            stack[depth++] = split->second;
        }
    }
    for (u32 p = 0; valid && p < panelCount; ++p) valid = reached[p] == 1 && panels[p].tabCount;
    if (valid) {
        state->sidebar.hidden = sidebarHidden != 0;
        state->sidebar.width = sidebarWidth ? UI_Clamp((f32)sidebarWidth, Prog_SidebarMin, Prog_SidebarMax) : 0;
        for (u32 p = 0; p < panelCount; ++p) {
            if (p) {
                state->panels[p] = (Prog_Panel){ .id = ++state->nextPanelId };
                state->panelCount = p + 1;
            }
            Prog_ActivatePanel(state, p);
            Prog_EnsureTab(state);
            // The saved view is the panel's own, which a locked folder's, from the start's first folder, would otherwise stand in for.
            state->ownView = false;
            state->zoom = panels[p].zoom;
            state->miller = panels[p].miller;
            state->sort = panels[p].view.sort;
            state->descending = panels[p].view.descending;
            state->folderSort = panels[p].view.folders;
            state->columnSet = panels[p].view.columns;
            state->inspectorView = panels[p].inspector;
            // The first tab drops whatever it was about to list, and the rows it shows, and starts over in its folder.
            ArenaClear(&state->directoryArena);
            state->directory = (Prog_Directory){0};
            state->hasFocus = state->hasAnchor = false;
            state->selectedCount = state->viewCount = state->viewFolders = state->groupCount = 0;
            ArenaClear(&state->historyArena);
            state->history = (ArrayStr){0};
            ArrayPush(&state->historyArena, state->history, StrCopy(&state->historyArena, panels[p].tabs[0]));
            state->historyAt = 0;
            // Its other tabs have the panel's saved view too, which new tabs otherwise start without.
            for (u32 t = 1; t < panels[p].tabCount; ++t) {
                Prog_OpenTab(state, panels[p].tabs[t], t, false);
                Prog_Tab *tab = &state->tabs[t];
                tab->zoom = panels[p].zoom;
                tab->sort = panels[p].view.sort;
                tab->descending = panels[p].view.descending;
                tab->folderSort = panels[p].view.folders;
                tab->columnSet = panels[p].view.columns;
            }
            for (u32 t = 0; t < panels[p].tabCount; ++t) {
                const Filter *saved = &panels[p].filters[t];
                Prog_Tab *tab = &state->tabs[t];
                Prog_TextEdit *filter = t ? &tab->filter : &state->filter;
                filter->length = filter->cursor = filter->anchor = (u32)Min(saved->text.length, (u64)sizeof(filter->text) - 1);
                MemCopy(filter->text, saved->text.value, filter->length);
                ++filter->version;
                *(t ? &tab->filterSticky : &state->filterSticky) = saved->sticky;
                *(t ? &tab->expanded : &state->expanded) = saved->expanded;
                *(t ? &tab->hideFolders : &state->hideFolders) = saved->hideFolders;
                *(t ? &tab->hideFiles : &state->hideFiles) = saved->hideFiles;
                const Tree *tree = &panels[p].trees[t];
                *(t ? &tab->tree : &state->tree) = tree->on;
                ArrayStr folders = tree->folders.length ? StrSplit(scratch.arena, tree->folders, '\t') : (ArrayStr){0};
                Prog_SetList(t ? &tab->treeArena : &state->treeArena, t ? &tab->treeOpen : &state->treeOpen, folders.v, folders.header.count);
                *(t ? &tab->groupBy : &state->groupBy) = panels[p].groupBy[t];
                *(t ? &tab->preview.shown : &state->preview.shown) = panels[p].inspect[t];
            }
            Prog_RequestDirectory(state, panels[p].tabs[0], false, 0);
            if (panels[p].activeTab < state->tabCount) Prog_SelectTab(state, panels[p].activeTab);
        }
        for (u32 i = 0; i < Prog_MaxSplits; ++i) {
            state->splits[i] = splits[i];
            if (splits[i].kind == Prog_SplitKind_Panel) state->splits[i].panel = state->panels[splitPanel[i]].id;
        }
        Prog_ActivatePanel(state, active < panelCount ? (u32)active : 0);
    }
    ReleaseScratch(scratch);
    return valid;
}

function void Prog_LoadSession(Prog_State *state)
{
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    String text = {0};
    if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, Prog_SessionFile), &text)) Prog_RestoreSession(state, text);
    ReleaseScratch(scratch);
}

#define Prog_LayoutsFile S("Layouts.conf")

// The layouts saved in Layouts.conf, each a "layout" line with its name, its text, and an "end" line.
function void Prog_LoadLayouts(Prog_State *state)
{
    ArenaClear(&state->layoutsArena);
    state->layoutNames = state->layoutTexts = (ArrayStr){0};
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    String text = {0}, name = {0};
    StrBuilder body = {0};
    b32 inside = false;
    ArrayStr lines = P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, Prog_LayoutsFile), &text) ? StrSplit(scratch.arena, text, '\n') : (ArrayStr){0};
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        if (!inside && line.length > 7 && StrIsEqual(StrFromTo(line, 0, 7), S("layout "))) {
            name = StrFrom(line, 7);
            body = (StrBuilder){0};
            inside = true;
        } else if (inside && StrIsEqual(line, S("end"))) {
            if (name.length && state->layoutNames.header.count < Prog_MaxLayouts) {
                ArrayPush(&state->layoutsArena, state->layoutNames, StrCopy(&state->layoutsArena, name));
                ArrayPush(&state->layoutsArena, state->layoutTexts, StrCopy(&state->layoutsArena, body.buffer));
            }
            inside = false;
        } else if (inside) {
            StrBuildStr(scratch.arena, &body, line);
            StrBuildChar(scratch.arena, &body, '\n');
        }
    }
    ReleaseScratch(scratch);
}

// What a layout and the session on exit keep: the window's content size, as it is when not maximized, whether it is maximized and, where
// the system says, where it is on the screen, then the session's panels, tabs and sidebar.
function String Prog_LayoutText(Arena *arena, Prog_State *state)
{
    i32 width, height, x = 0, y = 0;
    PlatformWindowRestoredSize(&width, &height);
    String at = PlatformWindowRestoredPosition(&x, &y) ? StrFormat(arena, " %d %d", x, y) : (String){0};
    return StrFormat(arena, "window %d %d %u%S\n%S", width, height, PlatformWindowIsMaximized() ? 1u : 0u, at, Prog_SessionText(arena, state));
}

// The window's size, maximized state and place as the last run's session left them, for the window to open at.
function void Prog_SessionWindow(String configDirectory, PlatformWindowDesc *desc)
{
    if (!configDirectory.length) return;
    Scratch scratch = GetScratch();
    String text = {0};
    if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, Prog_SessionFile), &text) && text.length > 7 && StrIsEqual(StrFromTo(text, 0, 7), S("window "))) {
        // Only its first line, as the place after the rest is missing from sessions saved before it was kept.
        String rest = StrFromTo(text, 7, (i64)StrIndexChar(text, '\n', SSF_CountOnFail).value);
        u64 width = 0, height = 0, maximized = 0;
        i64 x = 0, y = 0;
        if (Prog_TakeNumber(&rest, &width) && Prog_TakeNumber(&rest, &height) && Prog_TakeNumber(&rest, &maximized) && width < 65536 && height < 65536) {
            desc->contentWidth = (i32)width, desc->contentHeight = (i32)height, desc->maximized = maximized != 0;
            if (Prog_TakeSigned(&rest, &x) && Prog_TakeSigned(&rest, &y)) desc->placed = true, desc->x = (i32)x, desc->y = (i32)y;
        }
    }
    ReleaseScratch(scratch);
}

// Sizes the window from the "window" line `text` starts with, when it does, and gives the text after it.
function String Prog_ApplyWindowLine(String text)
{
    Index end = StrIndexChar(text, '\n', SSF_CountOnFail);
    String first = StrFromTo(text, 0, (i64)end.value);
    if (first.length <= 7 || !StrIsEqual(StrFromTo(first, 0, 7), S("window "))) return text;
    String rest = StrFrom(first, 7);
    u64 width = 0, height = 0, maximized = 0;
    if (Prog_TakeNumber(&rest, &width) && Prog_TakeNumber(&rest, &height) && Prog_TakeNumber(&rest, &maximized)) PlatformWindowSetSize((i32)width, (i32)height, maximized != 0);
    return StrFrom(text, Min(end.value + 1, text.length));
}

// Gives the layout named `name`, matched without case, the text `text`, after the others when it is new, or with `remove` takes it out;
// Layouts.conf is written again at once, as this happens only from a command.
function void Prog_SetLayout(Prog_State *state, String name, String text, b32 remove)
{
    Arena kept = {0};
    ArrayStr names = {0}, texts = {0};
    b32 placed = false;
    for (u64 i = 0; i < state->layoutNames.header.count; ++i) {
        b32 same = Prog_EqualFolded(state->layoutNames.v[i], name);
        placed |= same;
        if (same && remove) continue;
        ArrayPush(&kept, names, StrCopy(&kept, same ? name : state->layoutNames.v[i]));
        ArrayPush(&kept, texts, StrCopy(&kept, same ? text : state->layoutTexts.v[i]));
    }
    if (!placed && !remove && names.header.count < Prog_MaxLayouts) {
        ArrayPush(&kept, names, StrCopy(&kept, name));
        ArrayPush(&kept, texts, StrCopy(&kept, text));
    }
    ArenaRelease(&state->layoutsArena);
    state->layoutsArena = kept;
    state->layoutNames = names;
    state->layoutTexts = texts;
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    StrBuilder file = {0};
    for (u64 i = 0; i < names.header.count; ++i) StrBuildStr(scratch.arena, &file, StrFormat(scratch.arena, "layout %S\n%Send\n", names.v[i], texts.v[i]));
    P_FileError error = P_WriteFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, Prog_LayoutsFile), file.buffer);
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("layouts.failed"), Tr("Couldn't save the layouts"), error.message);
    }
    ReleaseScratch(scratch);
}

// Puts the window in the layout named `name`: its size, then its panels and tabs in place of the shown ones, which are closed first.
function b32 Prog_ApplyLayout(Prog_State *state, String name)
{
    String text = {0};
    for (u64 i = 0; i < state->layoutNames.header.count && !text.length; ++i) if (Prog_EqualFolded(state->layoutNames.v[i], name)) text = state->layoutTexts.v[i];
    if (!text.length) return false;
    Scratch scratch = GetScratch();
    text = Prog_ApplyWindowLine(StrCopy(scratch.arena, text));
    // The panels but the shown one, then its tabs but the shown one.
    Prog_KeepOnePanel(state, false);
    for (u32 guard = 0; state->tabCount > 1 && guard < Prog_MaxTabs; ++guard) Prog_CloseTab(state, state->activeTab ? 0 : 1);
    b32 result = Prog_RestoreSession(state, text);
    ReleaseScratch(scratch);
    return result;
}

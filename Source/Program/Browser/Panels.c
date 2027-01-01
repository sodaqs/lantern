// Panels: split, closed, resized and moved between, each with fields of its own in the state while it is current.

// `{0}` state has one tab: the shown one.
function void Prog__EnsureTab(Prog_State *state)
{
    Prog__EnsurePanel(state);
    if (!state->tabs) state->tabs = ArenaPushArray(&state->tabArena, Prog_MaxTabs, Prog_Tab);
    if (state->tabCount) return;
    state->tabCount = 1;
    state->tabs[0].id = ++state->nextTabId;
}

// `{0}` state has one panel, current and active, filling the whole layout.
function void Prog__EnsurePanel(Prog_State *state)
{
    if (state->panelCount) return;
    state->panelCount = 1;
    state->panels[0].id = ++state->nextPanelId;
    state->currentPanel = state->activePanel = 0;
    state->splits[0] = (Prog_Split){ .kind = Prog_SplitKind_Panel, .panel = state->panels[0].id };
}

function u32 Prog_PanelIndex(const Prog_State *state, u64 id)
{
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (state->panels[i].id == id) return i;
    }
    return UINT32_MAX;
}

function void Prog__SwapPanel(Prog_State *state, Prog_Panel *panel)
{
#define Prog__SwapField(type, name) { type swap = state->name; state->name = panel->name; panel->name = swap; }
    Prog_TabFields(Prog__SwapField)
    Prog_PanelFields(Prog__SwapField)
#undef Prog__SwapField
}

// Makes panel `index` current: its fields move into Prog_State and the current one's go back to its slot.
// Other panels are current only briefly, to build their UI or take their jobs' results; the active one is current between frames.
function void Prog__UsePanel(Prog_State *state, u32 index)
{
    Prog__EnsurePanel(state);
    if (index >= state->panelCount || index == state->currentPanel) return;
    Prog__SwapPanel(state, &state->panels[state->currentPanel]);
    Prog__SwapPanel(state, &state->panels[index]);
    state->currentPanel = index;
}

// Gives panel `index` the keyboard: a rename commits and a menu closes, since both belong to the panel they were in.
function void Prog__ActivatePanel(Prog_State *state, u32 index)
{
    Prog__EnsurePanel(state);
    if (index >= state->panelCount) return;
    if (index != state->activePanel) {
        if (state->renaming) Prog__EndRename(state, true);
        Prog_CloseMenu(state);
        state->hasHoverRow = false;
    }
    Prog__UsePanel(state, index);
    state->activePanel = index;
}

function void Prog__ReleaseCurrentPanel(Prog_State *state)
{
    for (u32 i = 0; state->millerColumns && i < Prog_MillerSlots; ++i) {
        Prog_MillerColumn *column = &state->millerColumns->v[i];
        if (column->job) P_RequestCancel(&column->job->cancelToken);
        P_DirectoryWatchStop(&column->watch);
        ArenaRelease(&column->arena);
        ArenaRelease(&column->pathArena);
    }
    ArenaRelease(&state->millerArena);
    if (state->directoryJob) P_RequestCancel(&state->directoryJob->cancelToken);
    if (state->measureJob) P_RequestCancel(&state->measureJob->cancelToken);
    P_DirectoryWatchStop(&state->watch);
    ArenaRelease(&state->watch.arena);
    P_DirectoryWatchStop(&state->gitWatch);
    P_DirectoryWatchStop(&state->gitDirWatch);
    Prog__StopTreeWatches(state);
    ArenaRelease(&state->directoryArena);
    ArenaRelease(&state->historyArena);
    ArenaRelease(&state->treeArena);
    ArenaRelease(&state->treeAllArena);
    ArenaRelease(&state->groupArena);
    ArenaRelease(&state->viewArena);
    ArenaRelease(&state->errorArena);
    ArenaRelease(&state->pickArena);
    Prog__ReleasePreview(&state->previewArena, state->previewTexture, state->previewCover, &state->model, &state->pdf, state->previewJob, state->hexPageJob);
    Prog__ReleaseTextWindow(&state->textWindowArena, &state->textIndexArena, &state->textFindArena, state->textWindowJob, state->textIndexJob, state->textFindJob);
    for (u32 i = 0; i < state->tabCount; ++i) {
        if (i != state->activeTab) Prog__ReleaseTab(&state->tabs[i]);
    }
    ArenaRelease(&state->tabArena);
#define Prog__ZeroField(type, name) state->name = (type){0};
    Prog_TabFields(Prog__ZeroField)
    Prog_PanelFields(Prog__ZeroField)
#undef Prog__ZeroField
}

function u32 Prog__SplitOf(const Prog_State *state, u64 panel)
{
    for (u32 i = 0; i < Prog_MaxSplits; ++i) {
        if (state->splits[i].kind == Prog_SplitKind_Panel && state->splits[i].panel == panel) return i;
    }
    return UINT32_MAX;
}

function u32 Prog__FreeSplit(const Prog_State *state)
{
    for (u32 i = 1; i < Prog_MaxSplits; ++i) {
        if (state->splits[i].kind == Prog_SplitKind_None) return i;
    }
    return UINT32_MAX;
}

// The first panel of the subtree at `node`, in reading order.
function u64 Prog__FirstPanelOf(const Prog_State *state, u32 node)
{
    while (node < Prog_MaxSplits && state->splits[node].kind != Prog_SplitKind_Panel && state->splits[node].kind != Prog_SplitKind_None) node = state->splits[node].first;
    return node < Prog_MaxSplits ? state->splits[node].panel : 0;
}

// The panels below layout node `node` in reading order, left to right and top to bottom, into `out`; returns how many there are.
function u32 Prog__PanelsInOrder(const Prog_State *state, u32 node, u64 *out, u32 count)
{
    if (node >= Prog_MaxSplits || count >= Prog_MaxPanels) return count;
    const Prog_Split *split = &state->splits[node];
    if (split->kind == Prog_SplitKind_Panel) {
        out[count++] = split->panel;
        return count;
    }
    if (split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) return count;
    count = Prog__PanelsInOrder(state, split->first, out, count);
    return Prog__PanelsInOrder(state, split->second, out, count);
}

// How many panels the splits of `kind` at `node` lay side by side: a split of that kind adds up its two sides, and anything else is one.
function u32 Prog__RunLength(const Prog_State *state, u32 node, Prog_SplitKind kind)
{
    if (node >= Prog_MaxSplits) return 0;
    const Prog_Split *split = &state->splits[node];
    return split->kind == kind ? Prog__RunLength(state, split->first, kind) + Prog__RunLength(state, split->second, kind) : 1;
}

// Gives each of the panels side by side in the run of splits that `node` heads the same room, and with `all` the runs inside them too.
function void Prog__EvenSplits(Prog_State *state, u32 node, b32 all)
{
    if (node >= Prog_MaxSplits) return;
    Prog_Split *split = &state->splits[node];
    if (split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) return;
    u32 first = Prog__RunLength(state, split->first, (Prog_SplitKind)split->kind), second = Prog__RunLength(state, split->second, (Prog_SplitKind)split->kind);
    split->ratio = (f32)first / (f32)Max(first + second, 1u);
    if (all || (split->first < Prog_MaxSplits && state->splits[split->first].kind == split->kind)) Prog__EvenSplits(state, split->first, all);
    if (all || (split->second < Prog_MaxSplits && state->splits[split->second].kind == split->kind)) Prog__EvenSplits(state, split->second, all);
}

// The split that holds layout node `node`, or UINT32_MAX for the root.
function u32 Prog__SplitParent(const Prog_State *state, u32 node)
{
    for (u32 i = 0; i < Prog_MaxSplits; ++i) {
        const Prog_Split *split = &state->splits[i];
        if ((split->kind == Prog_SplitKind_Horizontal || split->kind == Prog_SplitKind_Vertical) && (split->first == node || split->second == node)) return i;
    }
    return UINT32_MAX;
}

// Gives the panels beside the active one in its row or column the same room, or with `all` every panel of the layout in its own.
function void Prog_EvenPanels(Prog_State *state, b32 all)
{
    if (all) {
        Prog__EvenSplits(state, 0, true);
        return;
    }
    // A panel's inspector is laid out inside it.
    const Prog_Panel *panel = &state->panels[state->activePanel];
    u32 run = Prog__SplitParent(state, Prog__SplitOf(state, panel->inspectorOf ? panel->inspectorOf : panel->id));
    for (u32 up; run != UINT32_MAX && (up = Prog__SplitParent(state, run)) != UINT32_MAX && state->splits[up].kind == state->splits[run].kind;) run = up;
    if (run != UINT32_MAX) Prog__EvenSplits(state, run, false);
}

// Swaps the two sides of the split the active panel is in, so that it and what is beside it trade places at the same sizes.
function void Prog_SwapPanels(Prog_State *state)
{
    const Prog_Panel *panel = &state->panels[state->activePanel];
    u32 parent = Prog__SplitParent(state, Prog__SplitOf(state, panel->inspectorOf ? panel->inspectorOf : panel->id));
    if (parent == UINT32_MAX) return;
    Prog_Split *split = &state->splits[parent];
    u8 first = split->first;
    split->first = split->second;
    split->second = first;
    if (split->ratio > 0) split->ratio = 1 - split->ratio;
}

// Splits panel `index` in two along `kind`, the new panel `before` it or after it, and makes the new one, which shows `path`, active.
// Returns the new panel's index, or UINT32_MAX when there is no room.
function u32 Prog_SplitPanel(Prog_State *state, u32 index, Prog_SplitKind kind, b32 before, String path)
{
    Prog__EnsureTab(state);
    if (state->panelCount >= Prog_MaxPanels || index >= state->panelCount || !path.length) return UINT32_MAX;
    // Halves too narrow or too short to show a list in are not made; a panel not laid out yet has no size to go by.
    R_Rect rect = index == state->currentPanel ? state->panelRect : state->panels[index].panelRect;
    // The scale the UI was last built at, the settings' included.
    f32 unit = state->iconScale > 0 ? state->iconScale : 1;
    f32 room = kind == Prog_SplitKind_Horizontal ? rect.x1 - rect.x0 : rect.y1 - rect.y0, least = (kind == Prog_SplitKind_Horizontal ? 240.0f : 160.0f) * unit;
    if (room > 0 && room * 0.5f < least) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("split.room"), Tr("No room to split"), Tr("The panel is too small to split this way."));
        return UINT32_MAX;
    }
    u32 leaf = Prog__SplitOf(state, state->panels[index].id);
    u32 kept = Prog__FreeSplit(state);
    if (leaf == UINT32_MAX || kept == UINT32_MAX) return UINT32_MAX;
    state->splits[kept] = state->splits[leaf];
    u32 added = Prog__FreeSplit(state);
    if (added == UINT32_MAX) {
        state->splits[kept] = (Prog_Split){0};
        return UINT32_MAX;
    }
    u32 at = state->panelCount++;
    // The new panel starts in the settings' view by name, as a new tab does, with the hidden-item choice of the one it splits; a locked folder brings back its own view.
    b32 current = index == state->currentPanel;
    state->panels[at] = (Prog_Panel){
        .id = ++state->nextPanelId,
        .splitMicroseconds = PlatformNowMicroseconds(),
        .showHidden = current ? state->showHidden : state->panels[index].showHidden,
        .zoom = Prog_DefaultView(state).zoom,
    };
    state->splits[added] = (Prog_Split){ .kind = Prog_SplitKind_Panel, .panel = state->panels[at].id };
    state->splits[leaf] = (Prog_Split){ .kind = (u8)kind, .first = (u8)(before ? added : kept), .second = (u8)(before ? kept : added), .ratio = 0.5f };
    Prog__ActivatePanel(state, at);
    Prog__EnsureTab(state);
    Prog_RequestDirectory(state, path, true, 0);
    return at;
}

// The panel the inspector of panel `owner` (an id) lists folders in, made when `make` asks and there is room; UINT32_MAX without one.
// It starts with the owner's order and hidden-item choice, in Details.
function u32 Prog_InspectorPanel(Prog_State *state, u64 owner, b32 make)
{
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (state->panels[i].inspectorOf == owner) return i;
    }
    u32 from = Prog_PanelIndex(state, owner);
    if (!make || from == UINT32_MAX || state->panelCount >= Prog_MaxPanels) return UINT32_MAX;
    b32 current = from == state->currentPanel;
    Prog_ViewSettings view = current ? state->inspectorView : state->panels[from].inspectorView;
    u32 at = state->panelCount++;
    state->panels[at] = (Prog_Panel){
        .id = ++state->nextPanelId,
        .inspectorOf = owner,
        .zoom = view.zoom, .sort = view.sort, .descending = view.descending, .folderSort = view.folders, .columnSet = view.columns, .groupBy = view.groupBy,
        .showHidden = current ? state->showHidden : state->panels[from].showHidden,
    };
    return at;
}

// Scans the disk usage of `path` for the inspector, unless it shows it already or a scan of it runs; a scan of another folder stops.
// `again` scans it even so.
function void Prog_RequestUsage(Prog_State *state, String path, b32 again)
{
    if (!path.length) return;
    if (state->usageJob) {
        if (!again && StrIsEqual(((Prog_JobInput *)state->usageJob->input)->path, path)) return;
        P_RequestCancel(&state->usageJob->cancelToken);
        state->usageJob = NULL;
    } else if (!again && StrIsEqual(state->usage.path, path)) {
        return;
    }
    P_Job *job = P_JobCreate(&state->toolJobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_Usage;
    input->path = StrCopy(&job->arena, path);
    job->input = input;
    state->usageJob = job;
    P_JobSubmit(job);
}

// Lists `path`, a folder in the current panel, in its inspector's panel.
function void Prog_ListInInspector(Prog_State *state, String path)
{
    u64 owner = state->panels[state->currentPanel].id;
    u32 inner = Prog_InspectorPanel(state, owner, true);
    if (inner == UINT32_MAX) return;
    Prog__UsePanel(state, inner);
    Prog__EnsureTab(state);
    Prog_RequestDirectory(state, path, true, 0);
    Prog__UsePanel(state, Prog_PanelIndex(state, owner));
}

// Closes the inspector's panel of panel `owner` (an id), if it has one; the keyboard goes back to the owner from it.
function void Prog_DropInspectorPanel(Prog_State *state, u64 owner)
{
    u32 index = Prog_InspectorPanel(state, owner, false);
    if (index == UINT32_MAX) return;
    u64 active = state->panels[state->activePanel].id, current = state->panels[state->currentPanel].id;
    if (active == state->panels[index].id) {
        if (state->renaming) Prog__EndRename(state, false);
        Prog_CloseMenu(state);
        active = owner;
    }
    if (current == state->panels[index].id) current = owner;
    Prog__UsePanel(state, index);
    // The owner keeps how it listed folders, for the next time.
    Prog_ViewSettings view = Prog_CurrentView(state);
    Prog__UsePanel(state, Prog_PanelIndex(state, owner));
    state->inspectorView = view;
    Prog__UsePanel(state, index);
    Prog__ReleaseCurrentPanel(state);
    Prog__UsePanel(state, Prog_PanelIndex(state, current));
    MemMove(&state->panels[index], &state->panels[index + 1], (state->panelCount - index - 1) * sizeof(Prog_Panel));
    --state->panelCount;
    state->panels[state->panelCount] = (Prog_Panel){0};
    state->currentPanel = Prog_PanelIndex(state, current);
    state->activePanel = Prog_PanelIndex(state, active);
}

// Closes panel `index`, whose neighbor in the layout takes its space; the last panel stays.
function void Prog_ClosePanel(Prog_State *state, u32 index)
{
    Prog__EnsurePanel(state);
    if (state->panelCount <= 1 || index >= state->panelCount) return;
    u64 id = state->panels[index].id;
    u32 leaf = Prog__SplitOf(state, id), parent = UINT32_MAX;
    for (u32 i = 0; i < Prog_MaxSplits && leaf != UINT32_MAX; ++i) {
        Prog_Split *split = &state->splits[i];
        if ((split->kind == Prog_SplitKind_Horizontal || split->kind == Prog_SplitKind_Vertical) && (split->first == leaf || split->second == leaf)) parent = i;
    }
    if (parent == UINT32_MAX) return;
    Prog_DropInspectorPanel(state, id);
    index = Prog_PanelIndex(state, id);
    // The sibling's subtree moves up into the parent's node.
    u32 sibling = state->splits[parent].first == leaf ? state->splits[parent].second : state->splits[parent].first;
    state->splits[parent] = state->splits[sibling];
    state->splits[sibling] = state->splits[leaf] = (Prog_Split){0};
    u32 next = Prog_PanelIndex(state, Prog__FirstPanelOf(state, parent));
    // Released while current, so that its fields are live; the slot left behind is empty.
    // A menu opens in the active panel, so one open in another panel, as during a closing panel's slide, stays open.
    if (state->renaming && index == state->activePanel) Prog__EndRename(state, false);
    if (index == state->activePanel) Prog_CloseMenu(state);
    Prog__UsePanel(state, index);
    Prog__ReleaseCurrentPanel(state);
    Prog__UsePanel(state, next);
    MemMove(&state->panels[index], &state->panels[index + 1], (state->panelCount - index - 1) * sizeof(Prog_Panel));
    --state->panelCount;
    state->panels[state->panelCount] = (Prog_Panel){0};
    if (state->currentPanel > index) --state->currentPanel;
    state->activePanel = state->currentPanel;
}

// Closes panel `index` once it has slid out of the layout, toward the side it is on; at once without animations, or for an inspector's panel.
function void Prog_ClosePanelSliding(Prog_State *state, u32 index)
{
    if (index >= state->panelCount) return;
    u64 id = state->panels[index].id;
    if (state->closingPanel == id) return;
    // One closing already is let go first.
    if (state->closingPanel) {
        Prog_FinishClosingPanel(state);
        index = Prog_PanelIndex(state, id);
        if (index == UINT32_MAX) return;
    }
    if (!UI || !UI->animate || state->panels[index].inspectorOf) {
        Prog_ClosePanel(state, index);
        return;
    }
    state->closingPanel = id;
    state->closingSince = UI->nowMicroseconds;
    // The side it leaves to takes the keyboard at once.
    u32 leaf = Prog__SplitOf(state, id);
    for (u32 i = 0; i < Prog_MaxSplits && leaf != UINT32_MAX; ++i) {
        const Prog_Split *split = &state->splits[i];
        if ((split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) || (split->first != leaf && split->second != leaf)) continue;
        u32 next = Prog_PanelIndex(state, Prog__FirstPanelOf(state, split->first == leaf ? split->second : split->first));
        if (next != UINT32_MAX) Prog__ActivatePanel(state, next);
        break;
    }
}

// Leaves the active panel, or the one whose inspector it is, as the only one, without inspector panels or zoom; with `remember`, the
// closed panels' tabs go to the closed tabs, for Reopen Closed Tab.
function void Prog_KeepOnePanel(Prog_State *state, b32 remember)
{
    Prog_CloseMenu(state);
    if (state->renaming) Prog__EndRename(state, false);
    u64 keep = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    u64 owners[Prog_MaxPanels] = {0};
    u32 ownerCount = 0;
    for (u32 i = 0; i < state->panelCount; ++i) if (!state->panels[i].inspectorOf) owners[ownerCount++] = state->panels[i].id;
    for (u32 i = 0; i < ownerCount; ++i) Prog_DropInspectorPanel(state, owners[i]);
    for (u32 guard = 0; state->panelCount > 1 && guard < Prog_MaxPanels; ++guard) {
        u32 index = Prog_PanelIndex(state, keep) == 0 ? 1 : 0;
        if (remember) {
            Prog__UsePanel(state, index);
            for (u32 i = 0; i < state->tabCount; ++i) {
                String path = Prog_TabPath(state, i);
                if (path.length) ArrayPush(&state->closedArena, state->closedTabs, StrCopy(&state->closedArena, path));
            }
        }
        Prog_ClosePanel(state, index);
    }
    Prog__ActivatePanel(state, 0);
    state->zoomedPanel = 0;
}

function void Prog_DropTab(Prog_State *state, Prog_TabDropTarget drop)
{
    u32 from = Prog_PanelIndex(state, drop.fromPanel), into = Prog_PanelIndex(state, drop.panel);
    if (from == UINT32_MAX) return;
    Prog__ActivatePanel(state, from);
    if (drop.fromSlot >= state->tabCount) return;
    String path = StrCopy(&state->frameArena, Prog_TabPath(state, drop.fromSlot));
    if (!path.length) return;
    String traits = Prog__TabTraits(state, drop.fromSlot);
    b32 shown = drop.fromSlot == state->activeTab;
    ArrayStr history = shown ? state->history : state->tabs[drop.fromSlot].history;
    u64 historyAt = shown ? state->historyAt : state->tabs[drop.fromSlot].historyAt;
    String *saved = ArenaPushArray(&state->frameArena, history.header.count + 1, String);
    for (u64 i = 0; i < history.header.count; ++i) saved[i] = StrCopy(&state->frameArena, history.v[i]);
    // A tab that has not listed its folder yet has no history of it.
    if (historyAt >= history.header.count || !StrIsEqual(saved[historyAt], path)) {
        saved[0] = path;
        history.header.count = 1;
        historyAt = 0;
    }
    b32 alone = state->tabCount == 1;
    switch (drop.kind) {
        case Prog_TabDrop_Strip:
        case Prog_TabDrop_Into: {
            if (into == UINT32_MAX) return;
            if (into == from && !drop.copy) {
                // Within its strip a tab only changes place.
                if (drop.kind == Prog_TabDrop_Strip) Prog_MoveTab(state, drop.fromSlot, drop.slot > drop.fromSlot ? drop.slot - 1 : drop.slot);
                return;
            }
            Prog__ActivatePanel(state, into);
            u32 at = Min(drop.kind == Prog_TabDrop_Into ? state->tabCount : drop.slot, state->tabCount);
            u32 count = state->tabCount;
            Prog_OpenTab(state, path, at, false);
            if (state->tabCount == count) return;
            Prog_Tab *tab = &state->tabs[at];
            Prog__SetList(&tab->historyArena, &tab->history, saved, history.header.count);
            tab->historyAt = historyAt;
            Prog_SelectTab(state, at);
            Prog_ApplyTabTraits(state, traits);
        } break;
        case Prog_TabDrop_Left:
        case Prog_TabDrop_Right:
        case Prog_TabDrop_Top:
        case Prog_TabDrop_Bottom: {
            // A panel's only tab moving beside the panel would only leave it where it is.
            if (into == UINT32_MAX || (into == from && alone && !drop.copy)) return;
            b32 across = drop.kind == Prog_TabDrop_Left || drop.kind == Prog_TabDrop_Right;
            b32 before = drop.kind == Prog_TabDrop_Left || drop.kind == Prog_TabDrop_Top;
            if (Prog_SplitPanel(state, into, across ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical, before, path) == UINT32_MAX) return;
            // The listing on its way finds `path` already in the history, where it adds nothing.
            Prog__SetList(&state->historyArena, &state->history, saved, history.header.count);
            state->historyAt = historyAt;
            Prog_ApplyTabTraits(state, traits);
        } break;
        case Prog_TabDrop_Window: {
            // Over another of the program's windows it goes there, and over anything else into a window of its own.
            if (PlatformOtherWindowAtPointer(StrFormat(&state->frameArena, "%S\t%S", path, traits))) break;
            P_FileError error = Prog_OpenWindow(state, path, traits);
            if (error.code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
                return;
            }
        } break;
        default: return;
    }
    if (drop.copy) return;
    // The tab leaves where it was; its panel closes when it was the only one there.
    u64 landed = Prog__PanelId(state);
    from = Prog_PanelIndex(state, drop.fromPanel);
    if (from == UINT32_MAX) return;
    Prog__ActivatePanel(state, from);
    Prog_CloseTab(state, drop.fromSlot);
    u32 back = Prog_PanelIndex(state, landed);
    if (back != UINT32_MAX) Prog__ActivatePanel(state, back);
}

// Activates the panel beside the active one toward (`dx`, `dy`) in the last layout: the nearest one past that edge that overlaps it across, the most overlapping among equally near ones.
function void Prog_FocusPanelToward(Prog_State *state, i32 dx, i32 dy)
{
    Prog__ActivatePanel(state, state->activePanel);
    R_Rect from = state->panelRect;
    u32 best = UINT32_MAX;
    f32 bestGap = 0, bestOverlap = 0;
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (i == state->currentPanel || state->panels[i].inspectorOf) continue;
        R_Rect r = state->panels[i].panelRect;
        f32 gap = dx > 0 ? r.x0 - from.x1 : dx < 0 ? from.x0 - r.x1 : dy > 0 ? r.y0 - from.y1 : from.y0 - r.y1;
        f32 overlap = dx ? MinF32(r.y1, from.y1) - MaxF32(r.y0, from.y0) : MinF32(r.x1, from.x1) - MaxF32(r.x0, from.x0);
        if (gap < -1 || overlap <= 0) continue;
        if (best == UINT32_MAX || gap < bestGap - 1 || (gap <= bestGap + 1 && overlap > bestOverlap)) {
            best = i;
            bestGap = gap;
            bestOverlap = overlap;
        }
    }
    if (best != UINT32_MAX) Prog__ActivatePanel(state, best);
}

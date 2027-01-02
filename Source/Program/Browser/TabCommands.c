// What the commands of tabs, panels and layouts do.

function void Prog_OnSelectTab(Prog_State *state, const Prog_Command *command)
{
    // A tab shown from the strip over the Settings screen leaves it.
    state->settings.open = false;
    Prog_SelectTab(state, (u32)command->row);
}

function void Prog_OnCloseTabAt(Prog_State *state, const Prog_Command *command) { Prog_CloseTab(state, (u32)command->row); }
function void Prog_OnMoveTab(Prog_State *state, const Prog_Command *command) { Prog_MoveTab(state, (u32)command->row, (u32)command->target); }

function void Prog_OnTabNew(Prog_State *state, const Prog_Command *command)
{
    state->settings.open = false;
    // A new tab shows what the settings say, after all the others, and a duplicate the current tab's folder, beside it.
    String path = Prog_TabPath(state, state->panel.activeTab);
    b32 fresh = command->kind == Prog_CommandKind_TabNew;
    if (fresh) path = Prog_NewTabPath(state, &state->frameArena, path);
    Prog_OpenTab(state, path, fresh ? state->panel.tabCount : state->panel.activeTab + 1, true);
}

function void Prog_OnTabShiftLeft(Prog_State *state, const Prog_Command *command) { if (state->panel.activeTab) Prog_MoveTab(state, state->panel.activeTab, state->panel.activeTab - 1); }
function void Prog_OnTabShiftRight(Prog_State *state, const Prog_Command *command) { Prog_MoveTab(state, state->panel.activeTab, state->panel.activeTab + 1); }
function void Prog_OnTabClose(Prog_State *state, const Prog_Command *command) { Prog_CloseTab(state, state->panel.activeTab); }

// The panel goes with all its tabs, which Reopen Closed Tab brings back; the last panel takes the window with it.
function void Prog_OnTabCloseAll(Prog_State *state, const Prog_Command *command)
{
    if (Prog_LayoutPanels(state) <= 1) {
        PlatformWindowClose();
        return;
    }
    for (u32 i = 0; i < state->panel.tabCount; ++i) {
        String path = Prog_TabPath(state, i);
        if (path.length) ArrayPush(&state->browser.closedArena, state->browser.closedTabs, StrCopy(&state->browser.closedArena, path));
    }
    Prog_ClosePanelSliding(state, state->currentPanel);
}

function void Prog_OnTabCloseOthers(Prog_State *state, const Prog_Command *command)
{
    b32 left = command->kind != Prog_CommandKind_TabCloseRightTabs, right = command->kind != Prog_CommandKind_TabCloseLeftTabs;
    while (right && state->panel.activeTab + 1 < state->panel.tabCount) Prog_CloseTab(state, state->panel.tabCount - 1);
    while (left && state->panel.activeTab > 0) Prog_CloseTab(state, 0);
}

function void Prog_OnTabReopen(Prog_State *state, const Prog_Command *command)
{
    if (state->browser.closedTabs.header.count) {
        String path = state->browser.closedTabs.v[--state->browser.closedTabs.header.count];
        Prog_OpenTab(state, path, state->panel.activeTab + 1, true);
    }
}

function void Prog_OnTabStep(Prog_State *state, const Prog_Command *command)
{
    // Wraps around at either end.
    u32 count = Max(state->panel.tabCount, 1u);
    Prog_SelectTab(state, (state->panel.activeTab + (command->kind == Prog_CommandKind_TabSelectNext ? 1 : count - 1)) % count);
}

function void Prog_OnTabSelect(Prog_State *state, const Prog_Command *command) { Prog_SelectTab(state, (u32)(command->kind - Prog_CommandKind_TabSelect1)); }
function void Prog_OnTabSelectLast(Prog_State *state, const Prog_Command *command) { if (state->panel.tabCount) Prog_SelectTab(state, state->panel.tabCount - 1); }

function void Prog_OnSplit(Prog_State *state, const Prog_Command *command)
{
    // The new panel's tab opens where a new tab would.
    String path = Prog_NewTabPath(state, &state->frameArena, Prog_TabPath(state, state->panel.activeTab));
    Prog_SplitPanel(state, state->activePanel, command->kind == Prog_CommandKind_SplitRight ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical, false, path);
}

function void Prog_OnPanelEvenSiblings(Prog_State *state, const Prog_Command *command) { Prog_EvenPanels(state, false); }
function void Prog_OnPanelEvenAll(Prog_State *state, const Prog_Command *command) { Prog_EvenPanels(state, true); }
function void Prog_OnPanelSwap(Prog_State *state, const Prog_Command *command) { Prog_SwapPanels(state); }

// A split grows by a twentieth a press.
function void Prog_OnPanelViewport(Prog_State *state, const Prog_Command *command)
{
    const Prog_Panel *panel = &state->panels[state->activePanel];
    u32 leaf = Prog_SplitOf(state, panel->inspectorOf ? panel->inspectorOf : panel->id), parent = Prog_SplitParent(state, leaf);
    if (parent == UINT32_MAX) return;
    Prog_Split *split = &state->splits[parent];
    f32 step = (command->kind == Prog_CommandKind_PanelIncreaseViewport) == (split->first == leaf) ? 0.05f : -0.05f;
    split->ratio = UI_Clamp((split->ratio > 0 ? split->ratio : 0.5f) + step, 0.1f, 0.9f);
}

function void Prog_OnPanelResetLayout(Prog_State *state, const Prog_Command *command) { Prog_KeepOnePanel(state, true); }

function void Prog_OnTogglePanelZoom(Prog_State *state, const Prog_Command *command)
{
    // The panel the keyboard is in, or the one whose inspector it is in.
    u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    state->browser.zoomedPanel = state->browser.zoomedPanel ? 0 : owner;
}

function void Prog_OnTabDrop(Prog_State *state, const Prog_Command *command) { Prog_DropTab(state, state->browser.tabDropped); }

function void Prog_OnPanelStep(Prog_State *state, const Prog_Command *command)
{
    u64 order[Prog_MaxPanels];
    u32 count = Prog_PanelsInOrder(state, 0, order, 0), at = 0;
    if (count < 2) return;
    for (u32 i = 0; i < count; ++i) if (order[i] == state->panels[state->activePanel].id) at = i;
    at = command->kind == Prog_CommandKind_PanelSelectNext ? (at + 1) % count : (at + count - 1) % count;
    u32 index = Prog_PanelIndex(state, order[at]);
    if (index != UINT32_MAX) Prog_ActivatePanel(state, index);
}

function void Prog_OnPanelHover(Prog_State *state, const Prog_Command *command) {}
function void Prog_OnPanelLeft(Prog_State *state, const Prog_Command *command) { Prog_FocusPanelToward(state, -1, 0); }
function void Prog_OnPanelRight(Prog_State *state, const Prog_Command *command) { Prog_FocusPanelToward(state, 1, 0); }
function void Prog_OnPanelUp(Prog_State *state, const Prog_Command *command) { Prog_FocusPanelToward(state, 0, -1); }
function void Prog_OnPanelDown(Prog_State *state, const Prog_Command *command) { Prog_FocusPanelToward(state, 0, 1); }

function void Prog_OnResizeSplit(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_MaxSplits) state->splits[command->row].ratio = UI_Clamp((f32)command->target / 1e6f, 0.1f, 0.9f);
}

function void Prog_OnLayoutsSave(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    state->palette.open = false;
    state->browser.layoutSaving = true;
    state->browser.layoutName = (Prog_TextEdit){0};
}

function void Prog_OnLayoutsLoad(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    state->palette.open = true;
    state->palette.mode = Prog_PaletteMode_Layouts;
    state->palette.text = (Prog_TextEdit){0};
    state->palette.highlight = 0;
    state->palette.wheeled = false;
    state->palette.wheelRows = 0;
}

function void Prog_OnLayoutSaveButton(Prog_State *state, const Prog_Command *command) { Prog_LayoutSaveButton(state, (u32)command->row); }

function void Prog_OnLayoutDelete(Prog_State *state, const Prog_Command *command)
{
    u32 matches[Prog_MaxLayouts];
    u32 count = Prog_LayoutMatches(state, matches);
    if (command->row < count) Prog_AskLayout(state, Prog_LayoutAsk_Delete, state->browser.layoutNames.v[matches[command->row]]);
}

function void Prog_OnLayoutAnswer(Prog_State *state, const Prog_Command *command) { Prog_LayoutAnswer(state, command->row != 0); }

function b32 Prog_HasPanels(const Prog_State *state, Prog_CommandKind kind)
{
    u64 order[Prog_MaxPanels];
    return Prog_PanelsInOrder(state, 0, order, 0) > 1;
}

function b32 Prog_CanZoomPanel(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasPanels(state, kind) || state->browser.zoomedPanel; }
function b32 Prog_CanResetPanels(const Prog_State *state, Prog_CommandKind kind) { return state->panelCount > 1 || state->browser.zoomedPanel; }
function b32 Prog_HasTabs(const Prog_State *state, Prog_CommandKind kind) { return state->panel.tabCount > 1; }
function b32 Prog_HasTabsLeft(const Prog_State *state, Prog_CommandKind kind) { return state->panel.activeTab > 0; }
function b32 Prog_HasTabsRight(const Prog_State *state, Prog_CommandKind kind) { return state->panel.activeTab + 1 < state->panel.tabCount; }
function b32 Prog_HasTab(const Prog_State *state, Prog_CommandKind kind) { return state->panel.tabCount > (u32)(kind - Prog_CommandKind_TabSelect1); }
function b32 Prog_CanReopenTab(const Prog_State *state, Prog_CommandKind kind) { return state->browser.closedTabs.header.count != 0; }

// What the commands of tabs, panels and layouts do.

function void Prog_OnSelectTab(Prog_State *state, const Prog_Command *command) { Prog_ShowTab(state, (u32)command->row); }

function void Prog_OnCloseTabAt(Prog_State *state, const Prog_Command *command)
{
    if ((u32)command->row == Prog_SettingsIndex) Prog_CloseSettingsTab(state);
    else Prog_CloseTab(state, (u32)command->row);
}

function void Prog_OnMoveTab(Prog_State *state, const Prog_Command *command) { Prog_MoveTab(state, (u32)command->row, (u32)command->target); }

function void Prog_OnTabNew(Prog_State *state, const Prog_Command *command)
{
    // A new tab shows what the settings say, after all the others, and a duplicate the current tab's folder, beside it.
    String path = Prog_TabPath(state, state->panel.activeTab);
    b32 fresh = command->kind == Prog_CommandKind_TabNew;
    if (fresh) path = Prog_NewTabPath(state, &state->frameArena, path);
    Prog_OpenTabInSlot(state, path, fresh ? Prog_SlotCount(state) : Prog_SlotOfTab(state, state->panel.activeTab) + 1, true);
}

function void Prog_OnTabShiftLeft(Prog_State *state, const Prog_Command *command)
{
    u32 slot = Prog_ShownSlot(state);
    if (slot) Prog_MoveToSlot(state, Prog_TabInSlot(state, slot), slot - 1);
}

function void Prog_OnTabShiftRight(Prog_State *state, const Prog_Command *command)
{
    u32 slot = Prog_ShownSlot(state);
    Prog_MoveToSlot(state, Prog_TabInSlot(state, slot), slot + 2);
}

function void Prog_OnTabClose(Prog_State *state, const Prog_Command *command)
{
    // With the keyboard in an inspector's folder list, the tab is its panel's.
    u64 owner = state->panels[state->currentPanel].inspectorOf;
    if (owner) Prog_ActivatePanel(state, Prog_PanelIndex(state, owner));
    if (state->browser.settingsTab.shown) Prog_CloseSettingsTab(state);
    else Prog_CloseTab(state, state->panel.activeTab);
}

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
    // The Settings tab gives the keyboard back to the panel it was in as it goes, which keeps it were it not the one that closes.
    u64 closing = Prog_PanelId(state);
    if (Prog_SettingsSlot(state) != UINT32_MAX) Prog_CloseSettingsTab(state);
    u64 kept = Prog_PanelId(state);
    Prog_ClosePanelSliding(state, Prog_PanelIndex(state, closing));
    u32 back = Prog_PanelIndex(state, kept);
    if (kept != closing && back != UINT32_MAX && state->panels[back].inspectorOf != closing) Prog_ActivatePanel(state, back);
}

// Whether `kind`, which closes the tabs beside the shown one, closes the one in `slot`. With the Settings tab shown, the folder shown before it
// stays too, as a panel has a folder to go back to.
function b32 Prog__ClosesSlot(const Prog_State *state, Prog_CommandKind kind, u32 slot)
{
    u32 shown = Prog_ShownSlot(state);
    if (slot == shown || Prog_TabInSlot(state, slot) == state->panel.activeTab) return false;
    return kind != (slot < shown ? Prog_CommandKind_TabCloseRightTabs : Prog_CommandKind_TabCloseLeftTabs);
}

function void Prog_OnTabCloseOthers(Prog_State *state, const Prog_Command *command)
{
    for (u32 slot = Prog_SlotCount(state); slot-- > 0;) {
        if (!Prog__ClosesSlot(state, command->kind, slot)) continue;
        u32 index = Prog_TabInSlot(state, slot);
        if (index == Prog_SettingsIndex) Prog_CloseSettingsTab(state);
        else Prog_CloseTab(state, index);
    }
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
    u32 count = Max(Prog_SlotCount(state), 1u);
    Prog_ShowTab(state, Prog_TabInSlot(state, (Prog_ShownSlot(state) + (command->kind == Prog_CommandKind_TabSelectNext ? 1 : count - 1)) % count));
}

function void Prog_OnTabSelect(Prog_State *state, const Prog_Command *command)
{
    u32 slot = (u32)(command->kind - Prog_CommandKind_TabSelect1);
    if (slot < Prog_SlotCount(state)) Prog_ShowTab(state, Prog_TabInSlot(state, slot));
}

function void Prog_OnTabSelectLast(Prog_State *state, const Prog_Command *command) { if (state->panel.tabCount) Prog_ShowTab(state, Prog_TabInSlot(state, Prog_SlotCount(state) - 1)); }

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
    Prog_ClosePalette(state);
    Prog_TypeName(state, (String){0});
}

function void Prog_OnLayoutsLoad(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    Prog_OpenPalette(state, Prog_PaletteMode_Layouts);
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
function b32 Prog_HasTabs(const Prog_State *state, Prog_CommandKind kind) { return Prog_SlotCount(state) > 1; }
function b32 Prog_HasTabsLeft(const Prog_State *state, Prog_CommandKind kind) { return Prog_ShownSlot(state) > 0; }
function b32 Prog_HasTabsRight(const Prog_State *state, Prog_CommandKind kind) { return Prog_ShownSlot(state) + 1 < Prog_SlotCount(state); }
function b32 Prog_HasTabsBeside(const Prog_State *state, Prog_CommandKind kind)
{
    for (u32 slot = 0; slot < Prog_SlotCount(state); ++slot) if (Prog__ClosesSlot(state, kind, slot)) return true;
    return false;
}

function b32 Prog_HasTab(const Prog_State *state, Prog_CommandKind kind) { return Prog_SlotCount(state) > (u32)(kind - Prog_CommandKind_TabSelect1); }
function b32 Prog_CanReopenTab(const Prog_State *state, Prog_CommandKind kind) { return state->browser.closedTabs.header.count != 0; }

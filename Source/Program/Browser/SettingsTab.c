// The Settings tab: one for the window, among the folders' tabs of a panel's strip, where it stays until it is closed, and while it is shown
// the Settings screen takes the panels' place. The strip's slots count it in, which the tabs' own indexes do not.

// The slot it has in the current panel's strip, or UINT32_MAX when it is not there.
function u32 Prog_SettingsSlot(const Prog_State *state)
{
    const Prog_SettingsPlace *settings = &state->browser.settingsTab;
    return settings->open && settings->panel == Prog_PanelId(state) ? Min(settings->at, state->panel.tabCount) : UINT32_MAX;
}

// How many tabs the current panel's strip has, this one counted in.
function u32 Prog_SlotCount(const Prog_State *state) { return state->panel.tabCount + (Prog_SettingsSlot(state) != UINT32_MAX ? 1 : 0); }

// The tab in slot `slot` of the current panel's strip, by its index or as Prog_SettingsIndex.
function u32 Prog_TabInSlot(const Prog_State *state, u32 slot)
{
    u32 settings = Prog_SettingsSlot(state);
    return slot == settings ? Prog_SettingsIndex : slot > settings ? slot - 1 : slot;
}

function u32 Prog_SlotOfTab(const Prog_State *state, u32 index)
{
    u32 settings = Prog_SettingsSlot(state);
    return index == Prog_SettingsIndex ? settings : index >= settings ? index + 1 : index;
}

// The slot of the tab the current panel shows.
function u32 Prog_ShownSlot(const Prog_State *state)
{
    b32 settings = state->browser.settingsTab.shown && Prog_SettingsSlot(state) != UINT32_MAX;
    return Prog_SlotOfTab(state, settings ? Prog_SettingsIndex : state->panel.activeTab);
}

// Puts it in the active panel's strip, past the others; a panel that only lists a folder for an inspector has no strip of its own.
function void Prog__PlaceSettings(Prog_State *state)
{
    Prog_SettingsPlace *settings = &state->browser.settingsTab;
    const Prog_Panel *active = &state->panels[state->activePanel];
    u32 index = active->inspectorOf ? Prog_PanelIndex(state, active->inspectorOf) : state->activePanel;
    if (index == UINT32_MAX) index = state->activePanel;
    settings->panel = state->panels[index].id;
    settings->at = index == state->currentPanel ? state->panel.tabCount : state->panels[index].panel.tabCount;
}

// Shows it, opening it when there is none.
function void Prog_ShowSettings(Prog_State *state)
{
    Prog_EnsureTab(state);
    Prog_SettingsPlace *settings = &state->browser.settingsTab;
    if (!settings->open) Prog__PlaceSettings(state);
    if (!settings->shown) settings->back = state->panels[state->activePanel].id;
    settings->open = settings->shown = true;
    // Its strip is the one that shows, whose tabs the keys go through.
    Prog_ActivatePanel(state, Prog_PanelIndex(state, settings->panel));
}

// Leaves it in its strip and shows the panels.
function void Prog_LeaveSettings(Prog_State *state) { state->browser.settingsTab.shown = false; }

// Leaves it for what was shown before it, in the panel the keyboard was in.
function void Prog_GoBackFromSettings(Prog_State *state)
{
    if (!state->browser.settingsTab.shown) return;
    Prog_LeaveSettings(state);
    u32 back = state->browser.settingsTab.back == state->browser.closingPanel ? UINT32_MAX : Prog_PanelIndex(state, state->browser.settingsTab.back);
    if (back != UINT32_MAX) Prog_ActivatePanel(state, back);
}

function void Prog_CloseSettingsTab(Prog_State *state)
{
    Prog_GoBackFromSettings(state);
    state->browser.settingsTab = (Prog_SettingsPlace){0};
}

// Shows tab `index` of the current panel, or the Settings tab for Prog_SettingsIndex.
function void Prog_ShowTab(Prog_State *state, u32 index)
{
    if (index == Prog_SettingsIndex) Prog_ShowSettings(state);
    else Prog_SelectTab(state, index);
}

// Moves a tab within its strip, to before the tab that is in slot `slot`.
function void Prog_MoveToSlot(Prog_State *state, u32 index, u32 slot)
{
    u32 count = Prog_SlotCount(state), from = Prog_SlotOfTab(state, index), settings = Prog_SettingsSlot(state);
    if (from >= count) return;
    // The tabs past it close up where it was.
    u32 to = Min(slot, count) > from ? Min(slot, count) - 1 : slot;
    if (index == Prog_SettingsIndex) {
        state->browser.settingsTab.at = to;
    } else if (settings == UINT32_MAX) {
        Prog_MoveTab(state, index, to);
    } else {
        u32 rest = settings > from ? settings - 1 : settings;
        Prog_MoveTab(state, index, to > rest ? to - 1 : to);
        state->browser.settingsTab.at = to > rest ? rest : rest + 1;
    }
}

// Opens a tab in slot `slot`; where that is beside the Settings tab, on the side the slot says, while Prog_OpenTab puts it before.
function b32 Prog_OpenTabInSlot(Prog_State *state, String path, u32 slot, b32 activate)
{
    u32 settings = Prog_SettingsSlot(state);
    b32 past = settings != UINT32_MAX && slot > settings;
    if (!Prog_OpenTab(state, path, past ? slot - 1 : slot, activate)) return false;
    if (past) state->browser.settingsTab.at = settings;
    return true;
}

// The Settings tab dropped: in its strip it changes place, and in another panel's it goes there. It is no folder to split a panel for or to
// open a window on.
function void Prog_DropSettings(Prog_State *state, Prog_TabDropTarget drop)
{
    Prog_SettingsPlace *settings = &state->browser.settingsTab;
    u32 into = Prog_PanelIndex(state, drop.panel);
    if (!settings->open || drop.kind != Prog_TabDrop_Strip || into == UINT32_MAX) return;
    if (drop.panel == settings->panel) {
        Prog_ActivatePanel(state, into);
        Prog_MoveToSlot(state, Prog_SettingsIndex, drop.slot);
    } else {
        settings->panel = drop.panel, settings->at = drop.slot;
    }
}

// Shows the folder `path`, which a press on a place asks for: in the shown tab, or while that is the Settings tab in a tab of its strip that has it
// already, else in a new one beside it, rather than in place of the folder of the tab shown before.
function void Prog_ShowFolder(Prog_State *state, String path)
{
    if (!state->browser.settingsTab.shown) {
        if (!StrIsEqual(path, state->tab.directory.path)) Prog_RequestDirectory(state, path, true, 0);
        return;
    }
    for (u32 i = 0; i < state->panel.tabCount; ++i) {
        u32 at = (state->panel.activeTab + i) % state->panel.tabCount;
        if (!Prog_PathsEqual(Prog_TabPath(state, at), path)) continue;
        Prog_SelectTab(state, at);
        return;
    }
    Prog_OpenTabInSlot(state, path, Prog_ShownSlot(state) + 1, true);
}

// Its panel gone, it goes on to the active one's strip.
function void Prog_SettleSettingsTab(Prog_State *state)
{
    const Prog_SettingsPlace *settings = &state->browser.settingsTab;
    if (settings->open && (settings->panel == state->browser.closingPanel || Prog_PanelIndex(state, settings->panel) == UINT32_MAX)) Prog__PlaceSettings(state);
}

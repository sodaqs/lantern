// Which part of the window a key or a click goes to.

// What the system says of itself: its drives, its colors, folders another run of the program hands over and an agent's request.
function void Prog__SystemEvent(Prog_State *state, const PlatformEvent *event)
{
    if (event->kind == PlatformEventKind_DrivesChanged) Prog_LookAtDrives(state);
    // The settings take the system's new mode, and with it its scheme.
    if (event->kind == PlatformEventKind_ColorsChanged && state->options.systemScheme) Prog_ReloadSettingsFile(state);
    if (event->kind == PlatformEventKind_OpenPaths) Prog_OpenPaths(state, event->text);
    if (event->kind == PlatformEventKind_FocusChanged && !event->panel) Prog_NoticesFocus(state, event->focused);
    if (event->kind == PlatformEventKind_TabHover) Prog_TabHover(state, event);
    // A request on the control channel is answered at once, from what the window shows now.
    if (event->kind == PlatformEventKind_ControlRequest) {
        Scratch scratch = GetScratch();
        PlatformControlReply(event->id, Prog_ControlAnswer(state, scratch.arena, event->text));
        ReleaseScratch(scratch);
    }
}

// What is open over the panels, or is being typed in, takes the keyboard from them, and some of it the wheel and presses, each offered the event
// in turn: the first that takes it keeps it from the rest.
function b32 Prog__OverInput(Prog_State *state, PlatformEvent *event, u64 order)
{
    if (Prog_RebindInput(state, event, order) || Prog_NoticeInput(state, event, order)) return true;
    Prog_MenuPress(state, event);
    if (Prog_TabDragInput(state, event) || Prog_SetupInput(state, event, order) || Prog_MutedInput(state, event, order) || Prog_SchemesInput(state, event, order) ||
        Prog_HexInput(state, event, order) || Prog_TagInput(state, event, order) || Prog_MenuEditorInput(state, event, order) || Prog_SliderInput(state, event, order) ||
        Prog_BranchesInput(state, event, order) || Prog_ColorPickerInput(state, event, order) || Prog_OpenedInput(state, event, order) ||
        Prog_LayoutAskInput(state, event, order) || Prog_ServerInput(state, event, order) || Prog_PasswordInput(state, event, order) || Prog_LayoutNameInput(state, event, order)) return true;
    // The palette takes the keyboard: typing finds commands, Up and Down pick one, Enter runs it and Escape closes.
    if (state->palette.open) {
        Prog_PaletteInput(state, event, order);
        return true;
    }
    // Over the Settings screen a menu has the keyboard first, and so has the sidebar once it was given it there.
    if (state->browser.settingsTab.shown && (Prog_MenuInput(state, event, order) || Prog_SidebarInput(state, event, order))) return true;
    return Prog_SettingsInput(state, event, order) || Prog_TypesInput(state, event, order) || Prog_SidebarInput(state, event, order) || Prog_FilesPopupInput(state, event, order) ||
           Prog_DeleteInput(state, event, order) || Prog_RenameInput(state, event, order);
}

// The wheel with Ctrl zooms instead of scrolling, the contents of the inspector under the pointer, panel `inspected`'s, or the list; with Alt it
// steps the font size, and with Alt and Shift the spacing. Fine-grained wheels add up to whole steps.
function b32 Prog__WheelInput(Prog_State *state, const PlatformEvent *event, u32 inspected, u64 order)
{
    if (event->kind != PlatformEventKind_MouseWheel || !(event->mods & (KeyMod_Control | KeyMod_Alt))) return false;
    if (event->mods & KeyMod_Control) {
        b32 inspector = inspected != UINT32_MAX;
        Prog_CommandKind in = inspector ? Prog_CommandKind_InspectorIncreaseContentsSize : Prog_CommandKind_ZoomIn;
        Prog_CommandKind out = inspector ? Prog_CommandKind_InspectorDecreaseContentsSize : Prog_CommandKind_ZoomOut;
        state->window.zoomWheel += event->wheelY;
        if (!inspector) Prog_ShowZoom(state);
        // The inspector under the pointer zooms, its panel taking the keyboard.
        u64 panel = inspector ? state->panels[inspected].id : Prog_PanelId(state);
        for (; state->window.zoomWheel >= 1; state->window.zoomWheel -= 1) Prog_QueueCommand(state, in, 0, 0, order)->panel = panel;
        for (; state->window.zoomWheel <= -1; state->window.zoomWheel += 1) Prog_QueueCommand(state, out, 0, 0, order)->panel = panel;
        return true;
    }
    b32 spacing = (event->mods & KeyMod_Shift) != 0;
    state->window.sizeWheel += event->wheelY;
    for (; state->window.sizeWheel >= 1; state->window.sizeWheel -= 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_IncreaseSpacing : Prog_CommandKind_IncreaseFontSize, 0, 0, order);
    for (; state->window.sizeWheel <= -1; state->window.sizeWheel += 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_DecreaseSpacing : Prog_CommandKind_DecreaseFontSize, 0, 0, order);
    return true;
}

// Gives `event` to what it goes to.
function void Prog__GiveEvent(Prog_State *state, PlatformEvent *event, u64 order)
{
    // A key that ran a command does not also type its character, such as Shift+F's F or Space's space.
    b32 swallowed = event->kind == PlatformEventKind_Text && state->swallowText;
    if (swallowed || event->kind == PlatformEventKind_KeyDown) state->swallowText = false;
    if (swallowed) return;
    Prog_InspectorPress(state, event);
    // A press in another panel's inspector gives that panel the keyboard, as one in its list does.
    u32 inspected = Prog_InspectorAt(state, event->x, event->y);
    if (event->kind == PlatformEventKind_MouseDown && inspected != UINT32_MAX) {
        u64 active = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
        if (active != state->panels[inspected].id) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, order)->panel = state->panels[inspected].id;
    }
    if (Prog__OverInput(state, event, order)) return;
    Prog_FilterPress(state, event);
    if (Prog_MenuInput(state, event, order) || Prog_InspectorFilterInput(state, event, order) || Prog_TypedInput(state, event, order) ||
        Prog__WheelInput(state, event, inspected, order) || event->kind != PlatformEventKind_KeyDown) return;
    // Escape cancels a copy or move that waits on a question about a taken name, unless the filter box has the keyboard.
    for (u32 i = 0; i < Prog_TransferSlots && event->key == Key_Escape && !event->mods && !state->panel.filtering; ++i) {
        if (!state->files.transfers[i].job || !atomic_load(&state->files.transfers[i].progress.asking)) continue;
        Prog_QueueCommand(state, Prog_CommandKind_TransferCancel, i, 0, order);
        return;
    }
    if (!Prog_FilterInput(state, event, order)) Prog_PressHotkey(state, event, order);
}

function void Prog_HandleInput(Prog_State *state, PlatformEventList events)
{
    Prog_HoldGlobalKeys(state);
    // The control channel listens while the settings turn it on, in the main window, as the agents' server asks the settings folder's.
    // One another window held is tried again every few seconds, for when that one closes.
    b32 wanted = state->options.mcp && !state->window.separateWindow && state->configDirectory.length;
    if (wanted && !state->window.mcpWanted && PlatformNowMicroseconds() >= state->window.mcpRetryAt) {
        state->window.mcpWanted = PlatformControlListen(state->configDirectory);
        if (!state->window.mcpWanted) state->window.mcpRetryAt = PlatformNowMicroseconds() + Millions(5), Prog_WakeAt(state, state->window.mcpRetryAt);
    } else if (!wanted && state->window.mcpWanted) {
        state->window.mcpWanted = false;
        PlatformControlStop();
    }
    u64 order = 0;
    for (PlatformEvent *event = events.first; event; event = event->next) {
        ++order;
        Prog__SystemEvent(state, event);
        Prog__GiveEvent(state, event, order);
    }
}

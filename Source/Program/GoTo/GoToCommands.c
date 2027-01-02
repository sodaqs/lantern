// What the commands of Go To and the palettes do.

// Go To's key runs its row instead, as Ctrl+Enter does; from the palette it has nothing to select.
function void Prog_OnGoToSelectInPanel(Prog_State *state, const Prog_Command *command) {}

function void Prog_OnPaletteQuickToggle(Prog_State *state, const Prog_Command *command)
{
    if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) return;
    // A star adds the command at Quick's end; taken out, it goes back to its own group.
    String name = Prog_Commands[command->row].name;
    b32 was = Prog_IsQuick(state, (Prog_CommandKind)command->row);
    String *names = ArenaPushArray(&state->frameArena, state->palette.quickCommands.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->palette.quickCommands.header.count; ++i) if (!StrIsEqual(state->palette.quickCommands.v[i], name)) names[count++] = state->palette.quickCommands.v[i];
    if (!was) names[count++] = name;
    Prog_SetList(&state->palette.quickArena, &state->palette.quickCommands, names, count);
    Prog_SaveList(state, Prog_QuickCommandsFile, state->palette.quickCommands);
}

function void Prog_OnCommandPalette(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    b32 quick = command->kind == Prog_CommandKind_QuickCommandsOpen;
    state->palette.open = !state->palette.open || state->palette.mode != Prog_PaletteMode_Commands || state->palette.quick != quick;
    state->palette.mode = Prog_PaletteMode_Commands;
    state->palette.quick = (b8)quick;
    state->palette.text = (Prog_TextEdit){0};
    state->palette.highlight = 0;
    state->palette.scroll = 0;
    state->palette.wheeled = false;
    state->palette.wheelRows = 0;
}

function void Prog_OnGoTo(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    b32 edit = command->kind == Prog_CommandKind_EditPath;
    if (!edit) Prog_CheckRecents(state);
    Prog_RefreshSshHosts(state);
    state->goTo.drives = false;
    // A window of its own is Go To's alone: the shown folder's path is edited where it shows.
    b32 open = edit || !(state->goTo.apart || (state->palette.open && state->palette.mode == Prog_PaletteMode_GoTo));
    b32 apart = !edit && !state->options.gotoInside && PlatformHasPanel();
    state->goTo.apart = open && apart;
    state->palette.open = open && !apart;
    state->goTo.outside = command->kind == Prog_CommandKind_GoToAnywhere && command->row;
    // Nor does a palette that was open or closing show behind it.
    if (state->goTo.apart) state->palette.shown = false, state->palette.closedAt = 0;
    else if (open && command->kind == Prog_CommandKind_GoToAnywhere) PlatformWindowRaise();
    state->palette.mode = Prog_PaletteMode_GoTo;
    state->palette.text = (Prog_TextEdit){0};
    state->palette.highlight = 0;
    state->goTo.scroll = 0;
    state->palette.wheelRows = 0;
    ArenaClear(&state->goTo.historyArena);
    state->goTo.history = (ArrayStr){0};
    state->goTo.historyAt = 0;
    if (edit && state->tab.directory.path.length) {
        Prog_GoToSetText(state, P_NativePath(&state->frameArena, Prog_JoinPath(&state->frameArena, state->tab.directory.path, S(""))), false);
        state->palette.text.anchor = 0;
        state->palette.highlight = UINT32_MAX;
    }
}

function void Prog_OnGoToHistory(Prog_State *state, const Prog_Command *command)
{
    b32 back = command->kind == Prog_CommandKind_GoToBack;
    if (back ? state->goTo.historyAt == 0 : state->goTo.historyAt + 1 >= state->goTo.history.header.count) return;
    state->goTo.historyAt = back ? state->goTo.historyAt - 1 : state->goTo.historyAt + 1;
    Prog_GoToSetText(state, state->goTo.history.v[state->goTo.historyAt], false);
}

function void Prog_OnGoToUp(Prog_State *state, const Prog_Command *command)
{
    u32 count;
    String folder;
    Prog_GoToMatches(state, &count, &folder);
    String parent = Prog_ParentPath(folder);
    // Above a root there are only the recent folders and the bookmarks again.
    if (!folder.length) return;
    if (!parent.length || StrIsEqual(parent, folder)) Prog_GoToSetText(state, S(""), true);
    else Prog_GoToExpand(state, parent);
}

function void Prog_OnGoToFold(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_GoToSection_Folder) state->goTo.folded[command->row] = !state->goTo.folded[command->row];
    else if (command->row >= Prog_GoToSection_Count && command->row < Prog_GoToSection_Count + Prog_MaxUserGroups) state->goTo.groupsFolded ^= 1u << (command->row - Prog_GoToSection_Count);
    state->palette.highlight = 0;
    state->goTo.easeSection = (u32)command->row;
    state->goTo.easeStart = PlatformNowMicroseconds();
    state->goTo.easeFolding = Prog_GoToFolded(state, (u32)command->row);
}

function void Prog_OnTabList(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    state->palette.open = !(state->palette.open && state->palette.mode == Prog_PaletteMode_Tabs);
    state->palette.mode = Prog_PaletteMode_Tabs;
    state->palette.text = (Prog_TextEdit){0};
    state->palette.highlight = 0;
}

function void Prog_OnPaletteClose(Prog_State *state, const Prog_Command *command) { Prog_CloseGoTo(state); }
function void Prog_OnPaletteToggleDetails(Prog_State *state, const Prog_Command *command) { state->palette.compact = !state->palette.compact; }

function void Prog_OnPaletteRun(Prog_State *state, const Prog_Command *command)
{
    if (!state->palette.open && !state->goTo.apart) return;
    if (state->palette.mode == Prog_PaletteMode_GoTo) {
        u32 count;
        String folder;
        Prog_GoToItem *found = Prog_GoToMatches(state, &count, &folder);
        u64 chosen = command->row == UINT64_MAX ? state->palette.highlight : command->row;
        // With nothing found, the text itself is the place to go.
        Prog_GoToItem item = chosen < count ? found[chosen] : (Prog_GoToItem){ .path = Prog_GoToPath(state, Prog_EditText(&state->palette.text)), .section = Prog_GoToSection_Folder };
        item.path = Prog_GoToResolved(state, item.path);
        b32 outside = state->goTo.apart && state->goTo.outside;
        state->palette.open = state->goTo.apart = false;
        // Ctrl shows it in the panel instead: its folder, with it selected.
        String name = Prog_FolderName(item.path), parent = Prog_ParentPath(item.path);
        b32 inPanel = (command->mods & KeyMod_Control) && parent.length && !StrIsEqual(parent, item.path);
        // A file asked for over another program opens in its app, and Lantern stays where it is; a folder brings Lantern forward with
        // it in a tab of its own, unless the shown one has it.
        // A folder shown from the Settings tab finds a tab of its own, as a place pressed does.
        b32 finds = !outside && !inPanel && !item.file && !item.connects, settings = state->browser.settingsTab.shown;
        if (!outside && !inPanel && item.file) Prog_GoBackFromSettings(state);
        else if (!finds && (inPanel || !item.file)) Prog_LeaveSettings(state);
        if (outside && (inPanel || !item.file)) {
            PlatformWindowRaise();
            if (inPanel) Prog_ShowInFolder(state, item.path, true);
            else if (item.path.length && !StrIsEqual(item.path, state->tab.directory.path)) Prog_OpenTab(state, item.path, state->panel.activeTab + 1, true);
        } else if (inPanel && settings) {
            Prog_ShowInFolder(state, item.path, true);
        } else if (inPanel && Prog_SelectNext(state, name)) {
            Prog_RequestDirectory(state, parent, !StrIsEqual(parent, state->tab.directory.path), 0);
        } else {
            Prog_GoToOpen(state, item);
        }
        return;
    }
    if (state->palette.mode == Prog_PaletteMode_Tabs) {
        u32 tabs[Prog_MaxTabs + 1];
        u32 count = Prog_TabMatches(state, tabs);
        u64 chosen = command->row == UINT64_MAX ? state->palette.highlight : command->row;
        state->palette.open = false;
        if (chosen < count) Prog_ShowTab(state, tabs[chosen]);
        return;
    }
    if (state->palette.mode == Prog_PaletteMode_Fonts) {
        u32 *found = ArenaPushArray(&state->frameArena, state->settings.fontCount + 1, u32);
        u32 count = Prog_FontMatches(state, found);
        u64 chosen = command->row == UINT64_MAX ? state->palette.highlight : command->row;
        if (chosen >= count) return;
        // The default's own family clears the setting, which keeps it the default.
        Prog_Option option = (Prog_Option)state->settings.fontOption;
        String name = state->settings.fontNames[found[chosen]];
        Prog_SetOptionText(state, option, Prog_EqualFolded(name, Prog_FontDefault(state, option)) ? (String){0} : name);
        Prog_ClosePalette(state);
        return;
    }
    if (state->palette.mode == Prog_PaletteMode_Layouts) {
        u32 found[Prog_MaxLayouts];
        u32 count = Prog_LayoutMatches(state, found);
        u64 chosen = command->row == UINT64_MAX ? state->palette.highlight : command->row;
        state->palette.open = false;
        if (chosen < count) Prog_LeaveSettings(state), Prog_ApplyLayout(state, StrCopy(&state->frameArena, state->browser.layoutNames.v[found[chosen]]));
        return;
    }
    Prog_PaletteRow rows[Prog_MaxPaletteRows];
    u32 count = Prog_PaletteMatches(state, rows);
    u64 chosen = command->row == UINT64_MAX ? state->palette.highlight : command->row;
    if (chosen >= count) return;
    // A group's title opens or closes the group.
    if (rows[chosen].kind == Prog_CommandKind_None) {
        Prog_PaletteFold(state, rows[chosen].group, (state->palette.folded & (1u << rows[chosen].group)) != 0);
        state->palette.highlight = (u32)chosen;
        return;
    }
    state->palette.open = false;
    // A command for the panels, run over the Settings screen, shows them for what it does.
    if (!Prog_SettingsHotkey(rows[chosen].kind)) Prog_GoBackFromSettings(state);
    Prog_QueueCommand(state, rows[chosen].kind, 0, 0, UINT64_MAX);
}

// What the commands of Go To and the palettes do.

// Go To's key runs its row instead, as Ctrl+Enter does; from the palette it has nothing to select.
function void Prog_OnGoToSelectInPanel(Prog_State *state, const Prog_Command *command) {}

function void Prog_OnPaletteQuickToggle(Prog_State *state, const Prog_Command *command)
{
    if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) return;
    // A star adds the command at Quick's end; taken out, it goes back to its own group.
    String name = Prog_Commands[command->row].name;
    b32 was = Prog_IsQuick(state, (Prog_CommandKind)command->row);
    String *names = ArenaPushArray(&state->frameArena, state->quickCommands.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->quickCommands.header.count; ++i) if (!StrIsEqual(state->quickCommands.v[i], name)) names[count++] = state->quickCommands.v[i];
    if (!was) names[count++] = name;
    Prog_SetList(&state->quickArena, &state->quickCommands, names, count);
    Prog_SaveList(state, Prog_QuickCommandsFile, state->quickCommands);
}

function void Prog_OnCommandPalette(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    b32 quick = command->kind == Prog_CommandKind_QuickCommandsOpen;
    state->paletteOpen = !state->paletteOpen || state->paletteMode != Prog_PaletteMode_Commands || state->paletteQuick != quick;
    state->paletteMode = Prog_PaletteMode_Commands;
    state->paletteQuick = (b8)quick;
    state->palette = (Prog_TextEdit){0};
    state->paletteHighlight = 0;
    state->paletteScroll = 0;
    state->paletteWheeled = false;
    state->paletteWheelRows = 0;
}

function void Prog_OnGoTo(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    b32 edit = command->kind == Prog_CommandKind_EditPath;
    if (!edit) Prog_CheckRecents(state);
    Prog_RefreshSshHosts(state);
    state->gotoDrives = false;
    // A window of its own is Go To's alone: the shown folder's path is edited where it shows.
    b32 open = edit || !(state->gotoApart || (state->paletteOpen && state->paletteMode == Prog_PaletteMode_GoTo));
    b32 apart = !edit && !state->gotoInside && PlatformHasPanel();
    state->gotoApart = open && apart;
    state->paletteOpen = open && !apart;
    state->gotoOutside = command->kind == Prog_CommandKind_GoToAnywhere && command->row;
    // Nor does a palette that was open or closing show behind it.
    if (state->gotoApart) state->paletteShown = false, state->paletteClosedAt = 0;
    else if (open && command->kind == Prog_CommandKind_GoToAnywhere) PlatformWindowRaise();
    state->paletteMode = Prog_PaletteMode_GoTo;
    state->palette = (Prog_TextEdit){0};
    state->paletteHighlight = 0;
    state->gotoScroll = 0;
    state->paletteWheelRows = 0;
    ArenaClear(&state->gotoHistoryArena);
    state->gotoHistory = (ArrayStr){0};
    state->gotoHistoryAt = 0;
    if (edit && state->directory.path.length) {
        Prog_GoToSetText(state, P_NativePath(&state->frameArena, Prog_JoinPath(&state->frameArena, state->directory.path, S(""))), false);
        state->palette.anchor = 0;
        state->paletteHighlight = UINT32_MAX;
    }
}

function void Prog_OnGoToHistory(Prog_State *state, const Prog_Command *command)
{
    b32 back = command->kind == Prog_CommandKind_GoToBack;
    if (back ? state->gotoHistoryAt == 0 : state->gotoHistoryAt + 1 >= state->gotoHistory.header.count) return;
    state->gotoHistoryAt = back ? state->gotoHistoryAt - 1 : state->gotoHistoryAt + 1;
    Prog_GoToSetText(state, state->gotoHistory.v[state->gotoHistoryAt], false);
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
    if (command->row < Prog_GoToSection_Folder) state->gotoFolded[command->row] = !state->gotoFolded[command->row];
    else if (command->row >= Prog_GoToSection_Count && command->row < Prog_GoToSection_Count + Prog_MaxUserGroups) state->gotoGroupsFolded ^= 1u << (command->row - Prog_GoToSection_Count);
    state->paletteHighlight = 0;
    state->gotoEaseSection = (u32)command->row;
    state->gotoEaseStart = PlatformNowMicroseconds();
    state->gotoEaseFolding = Prog_GoToFolded(state, (u32)command->row);
}

function void Prog_OnTabList(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    state->paletteOpen = !(state->paletteOpen && state->paletteMode == Prog_PaletteMode_Tabs);
    state->paletteMode = Prog_PaletteMode_Tabs;
    state->palette = (Prog_TextEdit){0};
    state->paletteHighlight = 0;
}

function void Prog_OnPaletteClose(Prog_State *state, const Prog_Command *command) { state->paletteOpen = state->gotoApart = false; }
function void Prog_OnPaletteToggleDetails(Prog_State *state, const Prog_Command *command) { state->paletteCompact = !state->paletteCompact; }

function void Prog_OnPaletteRun(Prog_State *state, const Prog_Command *command)
{
    if (!state->paletteOpen && !state->gotoApart) return;
    if (state->paletteMode == Prog_PaletteMode_GoTo) {
        u32 count;
        String folder;
        Prog_GoToItem *found = Prog_GoToMatches(state, &count, &folder);
        u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
        // With nothing found, the text itself is the place to go.
        Prog_GoToItem item = chosen < count ? found[chosen] : (Prog_GoToItem){ .path = Prog_GoToPath(state, Prog_EditText(&state->palette)), .section = Prog_GoToSection_Folder };
        item.path = Prog_GoToResolved(state, item.path);
        b32 outside = state->gotoApart && state->gotoOutside;
        state->paletteOpen = state->gotoApart = false;
        // Ctrl shows it in the panel instead: its folder, with it selected.
        String name = Prog_FolderName(item.path), parent = Prog_ParentPath(item.path);
        b32 inPanel = (command->mods & KeyMod_Control) && parent.length && !StrIsEqual(parent, item.path);
        // A file asked for over another program opens in its app, and Lantern stays where it is; a folder brings Lantern forward with
        // it in a tab of its own, unless the shown one has it.
        if (!outside || inPanel || !item.file) state->settingsOpen = false;
        if (outside && (inPanel || !item.file)) {
            PlatformWindowRaise();
            if (inPanel) Prog_ShowInFolder(state, item.path, true);
            else if (item.path.length && !StrIsEqual(item.path, state->directory.path)) Prog_OpenTab(state, item.path, state->activeTab + 1, true);
        } else if (inPanel && Prog_SelectNext(state, name)) {
            Prog_RequestDirectory(state, parent, !StrIsEqual(parent, state->directory.path), 0);
        } else {
            Prog_GoToOpen(state, item);
        }
        return;
    }
    if (state->paletteMode == Prog_PaletteMode_Tabs) {
        u32 tabs[Prog_MaxTabs];
        u32 count = Prog_TabMatches(state, tabs);
        u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
        state->paletteOpen = false;
        // A tab shown leaves the Settings screen, as a click on it in the strip does.
        if (chosen < count) state->settingsOpen = false, Prog_SelectTab(state, tabs[chosen]);
        return;
    }
    if (state->paletteMode == Prog_PaletteMode_Fonts) {
        u32 *found = ArenaPushArray(&state->frameArena, state->fontCount + 1, u32);
        u32 count = Prog_FontMatches(state, found);
        u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
        if (chosen >= count) return;
        // The default's own family clears the setting, which keeps it the default.
        Prog_Option option = (Prog_Option)state->fontOption;
        String name = state->fontNames[found[chosen]];
        Prog_SetOptionText(state, option, Prog_EqualFolded(name, Prog_FontDefault(state, option)) ? (String){0} : name);
        Prog_CloseFontPicker(state);
        return;
    }
    if (state->paletteMode == Prog_PaletteMode_Layouts) {
        u32 found[Prog_MaxLayouts];
        u32 count = Prog_LayoutMatches(state, found);
        u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
        state->paletteOpen = false;
        if (chosen < count) state->settingsOpen = false, Prog_ApplyLayout(state, StrCopy(&state->frameArena, state->layoutNames.v[found[chosen]]));
        return;
    }
    Prog_PaletteRow rows[Prog_MaxPaletteRows];
    u32 count = Prog_PaletteMatches(state, rows);
    u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
    if (chosen >= count) return;
    // A group's title opens or closes the group.
    if (rows[chosen].kind == Prog_CommandKind_None) {
        Prog_PaletteFold(state, rows[chosen].group, (state->paletteFolded & (1u << rows[chosen].group)) != 0);
        state->paletteHighlight = (u32)chosen;
        return;
    }
    state->paletteOpen = false;
    // A command for the panels, run over the Settings screen, shows them for what it does.
    if (!Prog_SettingsHotkey(rows[chosen].kind)) state->settingsOpen = false;
    Prog_QueueCommand(state, rows[chosen].kind, 0, 0, UINT64_MAX);
}

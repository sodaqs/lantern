// What the commands of the settings do: the options, the themes, the fonts, the hotkeys, the languages and Lantern Setup.

function void Prog_OnLanguageCreate(Prog_State *state, const Prog_Command *command)
{
    // Named after the language shown, as its own; an existing file of that name is opened as it is.
    if (!state->configDirectory.length) return;
    Arena *frame = &state->frameArena;
    String shown = StrMake(state->options.language.text, state->options.language.length);
    // A custom language chosen is opened again, its file made anew if it has gone.
    String name = Prog_LanguageIsCustom(shown) ? shown : StrFormat(frame, "%S (custom)", shown.length ? shown : NoTr("English"));
    String path = Prog_JoinPath(frame, state->configDirectory, StrFormat(frame, "%S.lang", name)), existing = {0};
    if (!P_ReadFile(frame, path, &existing)) P_WriteFile(frame, path, Prog_LanguageTemplate(frame, name));
    Prog_ListLanguages(state);
    Prog_SetOptionText(state, Prog_Option_Language, name);
    // The file selected in its folder in a new tab, to open in the editor of one's choice, as no program opens .lang files yet.
    String file = StrFormat(frame, "%S.lang", name);
    Prog_OpenTab(state, state->configDirectory, state->panel.activeTab + 1, true);
    ArenaClear(&state->panel.pickArena);
    state->panel.pickNames = (ArrayStr){0};
    ArrayPush(&state->panel.pickArena, state->panel.pickNames, StrCopy(&state->panel.pickArena, file));
    Prog_Notify(state, Prog_NoticeKind_Info, S("language.created"), Tr("Custom language ready"),
                StrFormat(frame, TrF("Open %S in a text editor and write the translations; each save shows at once."), file));
}

function void Prog_OnOpenSettings(Prog_State *state, const Prog_Command *command)
{
    // A first open writes every setting there is, commented out at its default.
    if (!state->configDirectory.length) return;
    String path = Prog_JoinPath(&state->frameArena, state->configDirectory, S("Settings.conf"));
    String existing = {0};
    if (!P_ReadFile(&state->frameArena, path, &existing)) P_WriteFile(&state->frameArena, path, Prog_SettingsTemplate(&state->frameArena, state));
    Prog_OpenFile(state, path);
}

function void Prog_OnToggleRecents(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_ShowRecents, !state->options.showRecents); }

function void Prog_OnIncreaseFontSize(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_FontSize, Prog_OptionValue(state, Prog_Option_FontSize) + 1);
}

function void Prog_OnDecreaseFontSize(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_FontSize, Prog_OptionValue(state, Prog_Option_FontSize) - 1);
}

function void Prog_OnResetFontSize(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_FontSize, (i32)Prog_FontPixels); }

function void Prog_OnIncreaseSpacing(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_Spacing, Prog_OptionValue(state, Prog_Option_Spacing) + 1);
}

function void Prog_OnDecreaseSpacing(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_Spacing, Prog_OptionValue(state, Prog_Option_Spacing) - 1);
}

function void Prog_OnToggleFileExtension(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_ShowFileExtension, state->options.hideExtensions); }

function void Prog_OnToggleSystemFiles(Prog_State *state, const Prog_Command *command)
{
    if (Prog_CommandApplies(Prog_CommandKind_ToggleSystemFiles)) Prog_SetOption(state, Prog_Option_ShowSystemFiles, !state->options.showSystem);
}

function void Prog_OnToggleSortRecents(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_SortRecents, !state->options.sortRecents); }
function void Prog_OnToggleCompactPath(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_ShortenedPaths, state->options.fullPaths ? 1 : 0); }
function void Prog_OnToggleBreadcrumbs(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_Breadcrumbs, state->options.noTrail ? 1 : 0); }
function void Prog_OnSetupOpen(Prog_State *state, const Prog_Command *command) { Prog_OpenSetup(state); }

function void Prog_OnSetupToggle(Prog_State *state, const Prog_Command *command)
{
    if (command->row == 0) state->setup.desktop = !state->setup.desktop;
    if (command->row == 1) state->setup.onPath = !state->setup.onPath;
    if (command->row == 2) state->setup.asDefault = !state->setup.asDefault;
    if (command->row == 3) state->setup.menu = !state->setup.menu;
}

function void Prog_OnSetupInstall(Prog_State *state, const Prog_Command *command)
{
    b32 install = command->kind == Prog_CommandKind_SetupInstall;
    // The right-click entries are written in the language shown.
    P_MenuLabels labels = { Tr("Show in Lantern"), Tr("Open in Lantern"), Tr("Open Lantern here") };
    P_FileError error = install ? P_InstallApply(&state->frameArena, state->setup.desktop, state->setup.onPath, state->setup.asDefault, state->setup.menu, labels)
                                : P_Uninstall(&state->frameArena);
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, install ? S("install.failed") : S("uninstall.failed"), install ? Tr("Install failed") : Tr("Uninstall failed"), error.message);
    } else if (install && P_WinEKeyWaits()) {
        Prog_NotifyWinEKey(state);
    }
    Prog_ReadSetup(state);
}

function void Prog_OnSetupBack(Prog_State *state, const Prog_Command *command) { state->setup.open = false; }

function void Prog_OnSetupHomepage(Prog_State *state, const Prog_Command *command)
{
    P_FileError error = P_OpenUrl(&state->frameArena, S(Prog_RepositoryUrl));
    if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("setup.homepage"), Tr("Couldn't open the page"), error.message);
}

function void Prog_OnFontPickerOpen(Prog_State *state, const Prog_Command *command) { Prog_OpenFontPicker(state, (Prog_Option)command->row); }
function void Prog_OnColorPickerOpen(Prog_State *state, const Prog_Command *command) { Prog_OpenColorPicker(state, (Prog_Option)command->row); }

function void Prog_OnColorPickerSet(Prog_State *state, const Prog_Command *command)
{
    if (state->settings.colorPicking) Prog_PickColor(state, (u32)command->row, (f32)((f64)command->target / 1e6));
}

function void Prog_OnColorPickerClose(Prog_State *state, const Prog_Command *command) { Prog_CloseColorPicker(state); }

function void Prog_OnColorPickerCancel(Prog_State *state, const Prog_Command *command)
{
    if (state->settings.colorPicking) Prog_PickHex(state, state->settings.pickerOriginal);
    Prog_CloseColorPicker(state);
}

function void Prog_OnOptionSliderEdit(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= Prog_Option_Count) return;
    Prog_BeginSliderEdit(state, (Prog_Option)command->row);
}

function void Prog_OnColorHexEdit(Prog_State *state, const Prog_Command *command)
{
    Prog_Option option = (Prog_Option)command->row;
    if (Prog_ShownScheme(state, NULL) < Prog_BuiltInSchemes || option < Prog_Option_ColorClear || option > Prog_Option_ColorCodeHeading) return;
    state->settings.hexOption = (u8)option;
    state->settings.hexEdit = (Prog_TextEdit){0};
    String text = StrFormat(&state->frameArena, "%06X", state->settings.schemeGroups[option - Prog_Option_ColorClear]);
    Prog_EditReplace(&state->settings.hexEdit, (const u8 *)text.value, (u32)text.length);
    state->settings.hexEdit.anchor = state->settings.hexEdit.cursor;
}

function void Prog_OnColorPickerEdit(Prog_State *state, const Prog_Command *command)
{
    if (!state->settings.colorPicking || command->row < 1 || command->row > 7) return;
    state->settings.pickerField = (u8)command->row;
    state->settings.pickerEdit = (Prog_TextEdit){0};
    String text = Prog_PickerFieldText(state, &state->frameArena, state->settings.pickerField);
    Prog_EditReplace(&state->settings.pickerEdit, (const u8 *)text.value, (u32)text.length);
    state->settings.pickerEdit.anchor = 0;
}

function void Prog_OnSchemesOpen(Prog_State *state, const Prog_Command *command) { Prog_OpenSchemes(state, (Prog_Option)command->row); }

function void Prog_OnSchemesPick(Prog_State *state, const Prog_Command *command)
{
    u32 count = 0;
    const String *names = state->settings.schemesOpen ? Prog_OptionChoices(state, (Prog_Option)(state->settings.schemesOpen - 1), &state->frameArena, &count) : NULL;
    if (command->row < count) Prog_SetOptionText(state, (Prog_Option)(state->settings.schemesOpen - 1), names[command->row]);
    state->settings.schemesOpen = 0;
}

function void Prog_OnSchemeFork(Prog_State *state, const Prog_Command *command)
{
    // From the dropdown for its option, or from the Settings screen's Theme Colors for the theme shown, whose colors then open.
    if (Prog_ForkScheme(state, (u32)command->row, state->settings.schemesOpen ? (Prog_Option)(state->settings.schemesOpen - 1) : Prog_Option_ColorScheme) && !state->settings.schemesOpen) {
        state->settings.colorsExpanded = true;
    }
    state->settings.schemesOpen = 0;
}

function void Prog_OnSchemeDelete(Prog_State *state, const Prog_Command *command)
{
    u64 custom = command->row - Min(command->row, (u64)Prog_BuiltInSchemes);
    if (command->row >= Prog_BuiltInSchemes && custom < state->settings.schemeNames.header.count) Prog_AskLayout(state, Prog_LayoutAsk_DeleteScheme, state->settings.schemeNames.v[custom]);
    state->settings.schemesOpen = 0;
}

function void Prog_OnHotkeyRecord(Prog_State *state, const Prog_Command *command)
{
    if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) return;
    state->settings.hotkeyKind = (u16)command->row;
    state->settings.hotkeySlot = (u8)Min(command->target, (u64)UINT8_MAX);
    state->settings.hotkeyAsking = command->kind == Prog_CommandKind_HotkeyDeleteAsk;
    state->settings.hotkeyAskAt = command->at;
}

function void Prog_OnHotkeyCancel(Prog_State *state, const Prog_Command *command) { state->settings.hotkeyKind = Prog_CommandKind_None, state->settings.hotkeyAsking = false; }

function void Prog_OnHotkeyBind(Prog_State *state, const Prog_Command *command)
{
    state->settings.hotkeyKind = Prog_CommandKind_None;
    state->settings.hotkeyAsking = false;
    if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) return;
    Prog_CommandKind kind = (Prog_CommandKind)command->row;
    // The command's hotkeys with the one rebound in its place, or after them for a new one, or left out.
    const Prog_Hotkey *found[16];
    Prog_Hotkey list[CArrayCount(found) + 1];
    u32 count = Prog_CommandHotkeys(state, kind, found, CArrayCount(found)), n = 0;
    Prog_Hotkey bound = { .key = (Key)command->pressCount, .mods = command->mods, .command = (u16)kind };
    b32 bind = command->kind == Prog_CommandKind_HotkeyBind;
    for (u32 i = 0; i < count; ++i) {
        if (i != command->target) list[n++] = *found[i];
        else if (bind) list[n++] = bound;
    }
    if (bind && command->target >= count) list[n++] = bound;
    if (command->kind == Prog_CommandKind_HotkeyRestore) n = Prog_DefaultHotkeysOf(kind, list, CArrayCount(list));
    Prog_SetHotkeys(state, kind, list, n);
}

function void Prog_OnOpenOptions(Prog_State *state, const Prog_Command *command) { Prog_ToggleSettings(state); }

function void Prog_OnSettingsTab(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= Prog_SettingsTab_Count || command->row == state->settings.tab) return;
    state->settings.tab = (u8)command->row;
    state->settings.scroll = 0;
    state->settings.typing = false;
    state->settings.schemesOpen = 0;
    state->muted.open = false;
}

function void Prog_OnSettingsGo(Prog_State *state, const Prog_Command *command)
{
    // The row's tab, scrolled to bring it into the middle, where it is lit for a moment.
    u32 row = (u32)command->row, group = 0;
    state->settings.tab = (u8)Prog_SettingsRowTab(row, &group);
    state->settings.jump = row + 1;
    state->settings.marked = row + 1;
    state->settings.markedAt = PlatformNowMicroseconds();
    state->settings.typing = false;
    state->settings.highlight = 0;
    // A color of the theme shows with the others open.
    if (row >= Prog_Option_ColorClear && row <= Prog_Option_ColorCodeHeading) state->settings.colorsExpanded = true;
}

function void Prog_OnSettingsType(Prog_State *state, const Prog_Command *command)
{
    state->settings.typing = command->row != 0;
    state->settings.highlight = 0;
    if (state->settings.typing) state->settings.schemesOpen = 0, state->muted.open = false;
}

function void Prog_OnOptionSet(Prog_State *state, const Prog_Command *command)
{
    // Theme Colors opens or closes the custom theme's colors.
    if (command->row == Prog_Option_ColorGroups) state->settings.colorsExpanded = !state->settings.colorsExpanded;
    else if (command->pressCount) Prog_PreviewOption(state, (Prog_Option)command->row, (i32)(i64)command->target);
    else Prog_SetOption(state, (Prog_Option)command->row, (i32)(i64)command->target);
}

function void Prog_OnOptionRestore(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_Option_Count) Prog_RestoreOption(state, (Prog_Option)command->row);
}

function void Prog_OnCopyVersion(Prog_State *state, const Prog_Command *command)
{
    PlatformClipboardSetText(S(LANTERN_VERSION));
    Prog_Notify(state, Prog_NoticeKind_Info, S("version.copied"), Tr("Version copied"), StrFormat(&state->frameArena, TrF("%S is on the clipboard."), S(LANTERN_VERSION)));
}

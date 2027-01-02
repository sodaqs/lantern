// Program/Settings/: the options and the themes.

// Without a settings file, every option is at its default; one set away from it goes back with a restore.
function void TestOptionDefaults(void)
{
    Prog_State state = {0};
    Prog_ApplySettings(&state, S("notices = off\n"));
    Prog_State fresh = {0};
    Prog_ApplySettings(&fresh, (String){0});
    for (u32 o = 0; o < Prog_Option_Count; ++o) Check(Prog_OptionIsDefault(&fresh, (Prog_Option)o));
    Check(!Prog_OptionIsDefault(&state, Prog_Option_Notices));
    Prog_RestoreOption(&state, Prog_Option_Notices);
    Check(Prog_OptionIsDefault(&state, Prog_Option_Notices) && state.options.noticeLevel == Prog_NoticeLevel_All);
    Prog_ApplySettings(&state, S("font = Consolas\n"));
    Check(!Prog_OptionIsDefault(&state, Prog_Option_Font));
    Prog_RestoreOption(&state, Prog_Option_Font);
    Check(Prog_OptionIsDefault(&state, Prog_Option_Font));
}

// Settings override colors, the scale and hotkeys; a rebound command loses its defaults and bad lines are skipped.
function void TestSettings(void)
{
    Prog_State state = {0};
    Prog_ApplySettings(&state, S("# comment\nscale = 1.25\ncolor.accent = #ff8000\ncolor.nothing = #000000\ncolor.text = blue\n"
                                 "hotkey.SplitRight = Ctrl+Alt+R, F6\nhotkey.Refresh = none\nhotkey.Nonsense = Ctrl+Q\n"
                                 "glass.popup = #10203080\nglass.blur = 12.5\nglass.window = nope\nglass.backdrop = Mica\n"));
    Check(state.options.uiScale > 1.24f && state.options.uiScale < 1.26f);
    Check(Prog_ThemeGlassUser.menu.b > 0.18f && Prog_ThemeGlassUser.menu.a > 0.5f && Prog_ThemeGlassUser.menu.a < 0.51f && Prog_GlassBlur == 12.5f);
    Check(Prog_ThemeGlassUser.window.a == Prog_DefaultGlassOpacity && state.options.glassBackdrop == PlatformBackdrop_Mica);
    Check(Prog_ThemeUser.accent.r == 1 && Prog_ThemeUser.accent.b == 0 && Prog_ThemeUser.text.r == TestSystemTheme().text.r);
    // An option that narrows the one above it shows only while that one is on.
    {
        Prog_State options = {0};
        u32 *rows = ArenaPushArray(&options.frameArena, Prog_SettingsMaxRows, u32);
        u8 *groups = ArenaPushArray(&options.frameArena, Prog_SettingsMaxRows, u8);
        u32 files = Prog_SettingsTabRows(&options, Prog_SettingsTab_Files, rows, groups), mouse = Prog_SettingsTabRows(&options, Prog_SettingsTab_Mouse, rows, groups);
        u32 general = Prog_SettingsTabRows(&options, Prog_SettingsTab_General, rows, groups);
        options.options.noFolderSizes = true;
        Check(Prog_SettingsTabRows(&options, Prog_SettingsTab_Files, rows, groups) == files - 3);
        options.options.singleClick = true;
        Check(Prog_SettingsTabRows(&options, Prog_SettingsTab_Mouse, rows, groups) == mouse + 1);
        String muted[] = { S("undo.nothing") };
        Prog_SetList(&options.muted.arena, &options.muted.kinds, muted, 1);
        Check(Prog_SettingsTabRows(&options, Prog_SettingsTab_General, rows, groups) == general + 1);
        ArenaRelease(&options.muted.arena);
        // Every option is on one tab, once, but those the themes' cards stand for and the theme's colors, which follow Theme Colors.
        u8 seen[Prog_Option_Count] = {0};
        for (u32 i = 0; i < CArrayCount(Prog_SettingsRows); ++i) if (Prog_SettingsRows[i].row < Prog_Option_Count) ++seen[Prog_SettingsRows[i].row];
        for (u32 o = 0; o < Prog_Option_Count; ++o) {
            b32 card = o == Prog_Option_SystemScheme || o == Prog_Option_ColorScheme, color = o >= Prog_Option_ColorClear && o <= Prog_Option_ColorCodeHeading;
            Check(seen[o] == (card || color ? 0 : 1));
        }
        // Rows are in their groups' order, each group on one tab.
        for (u32 i = 1; i < CArrayCount(Prog_SettingsRows); ++i) Check(Prog_SettingsRows[i].group >= Prog_SettingsRows[i - 1].group);
        // A custom theme's colors show while Theme Colors is open; a built-in theme has none to show.
        Check(!Prog_SettingsRowShown(&options, Prog_Option_ColorText) && Prog_SettingsRowShown(&options, Prog_Option_ColorGroups));
        // A path 200 folders deep has a crumb for every one of them.
        String built = S("/root");
        for (u32 i = 0; i < 200; ++i) built = StrFormat(&options.frameArena, "%S/a", built);
        options.tab.directory.path = built;
        options.options.noTrail = true;
        String path;
        u64 shownEnd, *ends;
        u32 crumbs = Prog_CrumbEnds(&options, &options.frameArena, &path, &shownEnd, &ends);
        Check(crumbs >= 200 && ends[crumbs - 1] == path.length);
        ArenaRelease(&options.frameArena);
    }
    // How the lists look, read back as the options show them; the defaults are {0}'s.
    {
        Prog_State look = {0};
        Check(Prog_OptionValue(&look, Prog_Option_Spacing) == 4 && Prog_OptionValue(&look, Prog_Option_InactiveOpacity) == 60 && Prog_OptionValue(&look, Prog_Option_RoundCorners));
        // The schemes are checked as chosen, whatever the system's mode, which a theme.system off leaves out.
        Prog_ApplySettings(&look, S("theme.system = off\nspacing = 7\ncorners = square\nrows.alternate = on\ninactive.opacity = 85\ntheme = light\nspacing = 99\n"));
        Check(Prog_OptionValue(&look, Prog_Option_Spacing) == 7 && !Prog_OptionValue(&look, Prog_Option_RoundCorners) && look.options.alternatingRows);
        // "light" is the light scheme, Catppuccin Latte.
        Check(Prog_OptionValue(&look, Prog_Option_InactiveOpacity) == 85 && look.settings.scheme == Prog_LightScheme && (u32)(Prog_ThemeUser.background.r * 255 + 0.5f) == 0xEF &&
              look.settings.schemeGroups[Prog_Option_ColorText - Prog_Option_ColorClear] == 0x4C4F69);
        // The default theme is the one its colors make.
        Prog_Theme made = Prog__ThemeFromScheme(Prog_SchemeColors[0]);
        Check(!MemCompare(&Prog_ThemeCustom, &made, sizeof(made)));
        // A custom scheme by its name, its colors over the default scheme's, among the choices after the built-in ones; a fork of it is named
        // as the first free custom one and shows in its place by name, and the picker changes its colors.
        Prog_SetScheme(&look, S("Mine"), S("Background = #102030\nnonsense = #ffffff\n"), false);
        Prog_ApplySettings(&look, S("theme.system = off\ntheme = mine\n"));
        Check(look.settings.scheme == Prog_BuiltInSchemes && Prog_ThemeUser.background.b > 0.18f && Prog_ThemeUser.text.r == Prog_ThemeCustom.text.r);
        u32 schemeChoices = 0;
        Prog_OptionChoices(&look, Prog_Option_ColorScheme, &look.frameArena, &schemeChoices);
        // The built-in ones show their themes' own names, and a custom one its.
        Check(StrIsEqual(Prog__OptionName(&look.frameArena, Prog_Option_ColorScheme, S("lantern-dark")), S("Lantern Dark")) &&
              StrIsEqual(Prog__OptionName(&look.frameArena, Prog_Option_LightScheme, S("catppuccin-latte")), S("Catppuccin Latte")) &&
              StrIsEqual(Prog__OptionName(&look.frameArena, Prog_Option_ColorScheme, S("Mine")), S("Mine")));
        Check(schemeChoices == Prog_BuiltInSchemes + 1 && Prog_ForkScheme(&look, Prog_BuiltInSchemes, Prog_Option_ColorScheme) && look.settings.schemeNames.header.count == 2);
        Check(StrIsEqual(look.settings.schemeNames.v[0], S("Custom1")) && look.settings.scheme == Prog_BuiltInSchemes && Prog_ThemeUser.background.b > 0.18f);
        // A fork of a built-in scheme takes the next number.
        Check(Prog_ForkScheme(&look, 0, Prog_Option_ColorScheme) && StrIsEqual(look.settings.schemeNames.v[1], S("Custom2")) && StrIsEqual(look.settings.schemeNames.v[2], S("Mine")));
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0x191919);
        look.settings.colorPicking = true;
        look.settings.colorOption = Prog_Option_ColorBackground;
        Prog_PickColor(&look, 3, 1);
        Check(Prog_OptionColor(&look, Prog_Option_ColorBackground).r == 1 && Prog_ThemeUser.background.r == 1);
        Prog_PickColor(&look, 0, 0);
        Prog_PickColor(&look, 1, 1);
        Prog_PickColor(&look, 2, 1);
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0xFF0000);
        // The number boxes: a hue typed in changes the color at once, a red past 255 stops there, and six hex digits set it all.
        look.settings.pickerField = 1;
        look.settings.pickerEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&look.settings.pickerEdit, (const u8 *)"120", 3);
        Prog_PickerTyped(&look);
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0x00FF00 && StrIsEqual(Prog_PickerFieldText(&look, &look.frameArena, 1), S("120")));
        look.settings.pickerField = 4;
        look.settings.pickerEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&look.settings.pickerEdit, (const u8 *)"999", 3);
        Prog_PickerTyped(&look);
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0xFFFF00);
        look.settings.pickerField = 7;
        look.settings.pickerEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&look.settings.pickerEdit, (const u8 *)"4A9C", 4);
        Prog_PickerTyped(&look);
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0xFFFF00);
        Prog_EditReplace(&look.settings.pickerEdit, (const u8 *)"C4", 2);
        Prog_PickerTyped(&look);
        Check(look.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0x4A9CC4 && StrIsEqual(Prog_PickerFieldText(&look, &look.frameArena, 1), S("200")));
        Prog_PickHex(&look, 0xFF0000);
        // Closing the picker keeps the colors in the scheme, by the groups' names.
        Prog_CloseColorPicker(&look);
        Check(StrIndexStr(look.settings.schemeTexts.v[1], S("Background = #FF0000\n"), SSF_None).exists);
        // A group's hex box sets the group, saved too, from six digits only; fewer leave it as it was.
        look.settings.hexOption = Prog_Option_ColorText;
        look.settings.hexEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&look.settings.hexEdit, (const u8 *)"12AB", 4);
        Prog_EndHexEdit(&look, true);
        Check(!look.settings.hexOption && look.settings.schemeGroups[Prog_Option_ColorText - Prog_Option_ColorClear] != 0x12AB);
        look.settings.hexOption = Prog_Option_ColorText;
        look.settings.hexEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&look.settings.hexEdit, (const u8 *)"12AB34", 6);
        Prog_EndHexEdit(&look, true);
        Check(look.settings.schemeGroups[Prog_Option_ColorText - Prog_Option_ColorClear] == 0x12AB34 && StrIndexStr(look.settings.schemeTexts.v[1], S("#12AB34"), SSF_None).exists);
        // The pointer's options and their defaults.
        Check(Prog_OptionValue(&look, Prog_Option_ActOnPress) && Prog_OptionValue(&look, Prog_Option_UnderlineOnHover) && Prog_OptionValue(&look, Prog_Option_Overscroll) && Prog_OptionValue(&look, Prog_Option_ClickToRename));
        Prog_ApplySettings(&look, S("click.onPress = off\nclick.single = on\nhover.underline = off\nscroll.over = off\nscroll.reverse = on\nclick.doubleToParent = on\nclick.rename = off\n"));
        Check(look.options.actOnRelease && look.options.singleClick && look.options.underlineAlways && look.options.noOverscroll && look.options.reverseScroll && look.options.doubleClickToParent && look.options.noClickRename && !Prog_OptionValue(&look, Prog_Option_ClickToRename) && !look.options.hoverToSelect);
        // Emptying the bin asks first unless turned off.
        Check(Prog_OptionValue(&look, Prog_Option_ConfirmEmptyTrash));
        Prog_ApplySettings(&look, S("trash.confirm = off\n"));
        Check(look.options.noTrashConfirm && !Prog_OptionValue(&look, Prog_Option_ConfirmEmptyTrash));
        // Borders are 1 pixel unless set in half pixels up to 3, and back to it for anything else, as the old "default".
        Check(Prog_OptionValue(&look, Prog_Option_Borders) == 0);
        Prog_ApplySettings(&look, S("borders = 2.5\n"));
        Check(look.options.borderSize == 3 && Prog_OptionValue(&look, Prog_Option_Borders) == 3);
        Prog_ApplySettings(&look, S("borders = default\n"));
        Check(look.options.borderSize == 0);
        // One window for every run, unless turned off.
        Check(Prog_OptionValue(&look, Prog_Option_SingleWindow));
        Prog_ApplySettings(&look, S("instances.single = off\n"));
        Check(look.options.separateInstances && !Prog_OptionValue(&look, Prog_Option_SingleWindow));
        Check(Prog_OptionValue(&look, Prog_Option_HighlightCode));
        Prog_ApplySettings(&look, S("inspector.highlight = false\n"));
        Check(look.options.noHighlight && !Prog_OptionValue(&look, Prog_Option_HighlightCode));
        // Names without their extensions, a folder's kept whole, and a dot file's too.
        Prog_ApplySettings(&look, S("files.extensions = off\nfiles.hidden = on\n"));
        Prog_Entry file = { .file = { .name = S("Report.final.pdf"), .kind = P_FileKind_File } }, folder = { .file = { .name = S("v1.2"), .kind = P_FileKind_Directory } };
        Prog_Entry dot = { .file = { .name = S(".gitignore"), .kind = P_FileKind_File } };
        Check(StrIsEqual(Prog_EntryName(&look, &file), S("Report.final")) && StrIsEqual(Prog_EntryName(&look, &folder), S("v1.2")) && StrIsEqual(Prog_EntryName(&look, &dot), S(".gitignore")));
        Check(look.tab.showHidden && Prog_OptionValue(&look, Prog_Option_ShowHiddenFiles));
        // Thumbnails and folder sizes by the kind of drive: by default local thumbnails, and sizes on solid-state drives only.
        Check(Prog_ShowsThumbnails(&look) && Prog_MeasuresFolders(&look) && Prog_OptionValue(&look, Prog_Option_LoadThumbnails) == 1);
        look.tab.directory.driveKind = P_DriveKind_Network;
        Check(!Prog_ShowsThumbnails(&look) && !Prog_MeasuresFolders(&look));
        Prog_ApplySettings(&look, S("thumbnails = always\nfolders.size.network = on\nfolders.size.ssd = off\ncheckboxes = on\n"));
        Check(look.options.showCheckboxes && Prog_OptionValue(&look, Prog_Option_ShowCheckboxes));
        Check(Prog_ShowsThumbnails(&look) && Prog_MeasuresFolders(&look) && Prog_OptionValue(&look, Prog_Option_LoadThumbnails) == 2);
        look.tab.directory.driveKind = P_DriveKind_SolidState;
        Check(!Prog_MeasuresFolders(&look));
        Prog_ApplySettings(&look, S("font = Consolas\ninspector.font = Cascadia Mono\n"));
        Check(StrIsEqual(StrMake(look.options.font.text, look.options.font.length), S("Consolas")) && StrIsEqual(StrMake(look.options.inspectorFont.text, look.options.inspectorFont.length), S("Cascadia Mono")));
        Prog_ApplySettings(&look, S(""));
    }
    const Prog_Hotkey *hotkey = Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_R, KeyMod_Control | KeyMod_Alt);
    Check(hotkey && hotkey->command == Prog_CommandKind_SplitRight);
    hotkey = Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_F6, 0);
    Check(hotkey && hotkey->command == Prog_CommandKind_SplitRight);
    Check(!Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_S, KeyMod_Control | KeyMod_Shift) && !Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_F5, 0));
    hotkey = Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_S, KeyMod_Control);
    Check(hotkey && hotkey->command == Prog_CommandKind_SplitBottom);
    Arena arena = {0};
    Check(StrIsEqual(Prog_HotkeyText(&arena, &state, Prog_CommandKind_SplitRight), S("Ctrl+Alt+R")));
    Check(Prog_SettingsTemplate(&arena, &state).length > 0);
    Prog_ApplySettings(&state, (String){0});
    Check(state.options.uiScale == 1 && Prog_ThemeUser.accent.r == TestSystemTheme().accent.r && Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_F5, 0));
    // The mouse's side buttons go back and forward.
    hotkey = Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_MouseX1, 0);
    Check(hotkey && hotkey->command == Prog_CommandKind_Back);
    hotkey = Prog_FindHotkey(&state, Prog_HotkeyScope_Browser, Key_None, Key_MouseX2, 0);
    Check(hotkey && hotkey->command == Prog_CommandKind_Forward);
    Check(Prog_ThemeGlassUser.menu.a == Prog_DefaultPopupOpacity && Prog_GlassBlur == Prog_DefaultGlassBlur && state.options.glassBackdrop == PlatformBackdrop_Acrylic);
    // The transparent theme is the scheme's, its window and surfaces see-through, unless the settings give tints of their own.
    Prog_ApplySettings(&state, S("theme = nord\n"));
    Check(Prog_ThemeGlassUser.text.r == Prog_ThemeUser.text.r && Prog_ThemeGlassUser.menu.b == Prog_ThemeUser.menu.b && Prog_ThemeGlassUser.menu.a == Prog_DefaultPopupOpacity);
    Check(Prog_ThemeGlassUser.window.r == Prog_ThemeUser.window.r && Prog_ThemeGlassUser.window.a == Prog_DefaultGlassOpacity && Prog_ThemeGlassUser.background.a == 0);
    Check(Prog_ThemeGlassUser.selection.g == Prog_ThemeUser.selection.g && Prog_ThemeGlassUser.selection.a < 1);
    Prog_ApplySettings(&state, S("theme = nord\nglass.popup = #102030\nglass.popupOpacity = 40\n"));
    Check(Prog_ThemeGlassUser.menu.b > 0.18f && Prog_ThemeGlassUser.menu.b < 0.19f && Prog_ThemeGlassUser.menu.a == 0.4f);
    Prog_ApplySettings(&state, S("glass.popupOpacity = 80\n"));
    Check(Prog_OptionValue(&state, Prog_Option_PopupOpacity) == 80 && !Prog_OptionIsDefault(&state, Prog_Option_PopupOpacity));
    Prog_ApplySettings(&state, (String){0});
    ArenaRelease(&arena);
}

// The options write their lines into Settings.conf, over the commented-out defaults, and apply at once; each keeps the others.
function void TestSettingsFile(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Arena arena = {0};
    String cache = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Cache"), true, &cache).code);
    cache = Prog_JoinPath(&arena, fixture->path, cache);
    state.configDirectory = state.cacheDirectory = cache;
    Prog_SetOption(&state, Prog_Option_FontSize, 16);
    Prog_SetOption(&state, Prog_Option_Animations, 0);
    Prog_SetOption(&state, Prog_Option_InspectorLayout, Prog_InspectorLayout_Below);
    Prog_SetOption(&state, Prog_Option_PopupBlur, 500);
    // A slider being dragged shows its value without saving it, until it is let go.
    Prog_PreviewOption(&state, Prog_Option_FontSize, 18);
    Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 18);
    Prog_ReloadSettingsFile(&state);
    Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 16);
    Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 16 && state.options.uiScale > 1.1f && state.options.animationsOff);
    Check(state.inspector.layout == Prog_InspectorLayout_Below && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 100);
    String settings = {0};
    Check(P_ReadFile(&arena, Prog_JoinPath(&arena, cache, S("Settings.conf")), &settings));
    ArrayStr lines = StrSplit(&arena, settings, '\n');
    u32 animations = 0, layouts = 0;
    for (u64 i = 0; i < lines.header.count; ++i) {
        animations += StrIsEqual(lines.v[i], S("animations = false")) ? 1 : 0;
        layouts += StrIsEqual(lines.v[i], S("inspector.layout = below")) ? 1 : 0;
    }
    Check(animations == 1 && layouts == 1);
    // The inspector's own layout buttons hold until the file changes the layout again.
    state.inspector.layout = Prog_InspectorLayout_Right;
    Prog_SetOption(&state, Prog_Option_Animations, 1);
    Check(state.inspector.layout == Prog_InspectorLayout_Right && !state.options.animationsOff && state.options.uiScale > 1.1f);
    // Without a config folder they hold for the run, each keeping the others too.
    {
        String folder = state.configDirectory;
        state.configDirectory = (String){0};
        Prog_SetOption(&state, Prog_Option_Animations, 0);
        Prog_SetOption(&state, Prog_Option_PopupBlur, 40);
        Check(state.options.animationsOff && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 40);
        // A reload, as the system's light and dark mode changing brings, keeps them.
        Prog_ReloadSettingsFile(&state);
        Check(state.options.animationsOff && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 40);
        state.configDirectory = folder;
        Prog_ReloadSettingsFile(&state);
    }
    // The Settings screen, in place of the panels, finds options by their words and goes to them: their tab shows, scrolled to them,
    // which are lit for a moment.
    TestBrowsingCommand(&state, Prog_CommandKind_OpenOptions, 0);
    Check(state.browser.settingsTab.shown && !state.palette.open);
    Prog_EditReplace(&state.settings.search, (const u8 *)"anim", 4);
    u32 found[6];
    Check(Prog_SettingsFind(&state, found, CArrayCount(found)) >= 1 && found[0] == Prog_Option_Animations);
    TestBrowsingCommand(&state, Prog_CommandKind_SettingsGo, found[0]);
    Check(state.settings.tab == Prog_SettingsTab_Appearance && state.settings.jump == Prog_Option_Animations + 1 && state.settings.marked == Prog_Option_Animations + 1);
    // Commands are found too, on Shortcuts, after the settings.
    state.settings.search = (Prog_TextEdit){0};
    Prog_EditReplace(&state.settings.search, (const u8 *)"Command Palette", 15);
    u32 shown = Prog_SettingsFind(&state, found, CArrayCount(found));
    b32 command = false;
    for (u32 i = 0; i < shown; ++i) command |= found[i] == Prog_SettingsRow_Command + Prog_CommandKind_CommandPalette;
    Check(command && Prog_SettingsRowTab(Prog_SettingsRow_Command + Prog_CommandKind_CommandPalette, NULL) == Prog_SettingsTab_Shortcuts);
    // In another language they are found by their English words too, and by what was typed with the other keyboard layout on.
    Prog_SetOptionText(&state, Prog_Option_Language, S("Русский"));
    Check(StrIsEqual(Prog_Tr(Prog_Options[Prog_Option_SidebarTree].label), S("Дерево папок на боковой панели")));
    const char *typings[] = { "Sidebar Folder Tree", "Lhtdj gfgjr yf ,jrjdjq gfytkb", "дерево" };
    for (u32 t = 0; t < CArrayCount(typings); ++t) {
        state.settings.search = (Prog_TextEdit){0};
        Prog_EditReplace(&state.settings.search, (const u8 *)typings[t], (u32)StrFromCStr(typings[t]).length);
        u32 count = Prog_SettingsFind(&state, found, CArrayCount(found));
        b32 hit = false;
        for (u32 i = 0; i < count; ++i) hit |= found[i] == Prog_Option_SidebarTree;
        Check(hit);
    }
    Check(StrIsEqual(Prog_OtherLayout(&state.frameArena, S("Ыфму")), S("Save")) && !Prog_OtherLayout(&state.frameArena, S("1 2")).length);
    Prog_SetOptionText(&state, Prog_Option_Language, S("English"));
    // The System card follows the system's light and dark mode, which is having no theme line; a theme's card keeps that theme, and
    // System again leaves it. While following, theme.dark is the dark one.
    Prog_SetOption(&state, Prog_Option_ColorScheme, 3);
    Check(!state.options.systemScheme && Prog_ShownScheme(&state, NULL) == 3);
    Prog_SetOption(&state, Prog_Option_SystemScheme, 1);
    Check(state.options.systemScheme);
    Prog_SetOptionText(&state, Prog_Option_DarkScheme, S("nord"));
    Check(state.options.systemScheme && Prog_OptionValue(&state, Prog_Option_DarkScheme) == 3);
    Prog_SetOption(&state, Prog_Option_SystemScheme, 0);
    Check(!state.options.systemScheme);
    Prog_SetOption(&state, Prog_Option_SystemScheme, 1);
    Check(state.options.systemScheme);
    // Typing goes into the search box, and Escape clears it, then leaves it, then closes the screen.
    state.settings.search = (Prog_TextEdit){0};
    PlatformEvent typing[] = { { .kind = PlatformEventKind_Text, .codepoint = 'x' } };
    TestRenameInput(&state, typing, CArrayCount(typing));
    Check(state.settings.typing && state.settings.search.length == 1);
    for (u32 i = 0; i < 3; ++i) {
        PlatformEvent escape[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Escape } };
        TestRenameInput(&state, escape, CArrayCount(escape));
        Check(i == 0 ? state.settings.typing && !state.settings.search.length : i == 1 ? state.browser.settingsTab.shown && !state.settings.typing : !state.browser.settingsTab.shown);
    }
    Prog_ApplySettings(&state, S(""));
    state.configDirectory = state.cacheDirectory = (String){0};
    Prog_Release(&state);
    Check(!P_DeleteItems(&arena, &cache, 1, false, NULL).code);
    ArenaRelease(&arena);
}

// A slider takes arithmetic typed into it, worked out and rounded; what does not read keeps it typing.
function void TestSliderEdit(void)
{
    Prog_State state = {0};
    Prog_BeginSliderEdit(&state, Prog_Option_Spacing);
    Check(state.settings.sliderOption == Prog_Option_Spacing + 1 && StrIsEqual(Prog_EditText(&state.settings.sliderEdit), S("4")));
    state.settings.sliderEdit = (Prog_TextEdit){0};
    Prog_EditReplace(&state.settings.sliderEdit, (const u8 *)"oops", 4);
    Check(!Prog_EndSliderEdit(&state, true) && state.settings.sliderInvalid && state.settings.sliderOption);
    state.settings.sliderEdit = (Prog_TextEdit){0};
    Prog_EditReplace(&state.settings.sliderEdit, (const u8 *)"3*2.4", 5);
    Check(Prog_EndSliderEdit(&state, true) && !state.settings.sliderOption && Prog_OptionValue(&state, Prog_Option_Spacing) == 7);
}

// A custom scheme is a file of its own in the settings folder, as Matugen renders one, read in the order of the names, its comments and
// carriage returns aside. One made in the options is written as such a file, and one taken out is deleted.
function void TestSchemeFiles(TestFileFixture *fixture)
{
    Prog_State state = { .configDirectory = fixture->path };
    Arena arena = {0};
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, fixture->path, S("Wallpaper.scheme")), S("# Lantern's colors from the wallpaper\r\nBackground = #102030\r\nText = #e2e2e9\r\n")).code);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, fixture->path, S("autumn.scheme")), S("Background = #302010\n")).code);
    Prog_LoadSchemes(&state);
    Check(state.settings.schemeNames.header.count == 2 && StrIsEqual(state.settings.schemeNames.v[0], S("autumn")) && StrIsEqual(state.settings.schemeNames.v[1], S("Wallpaper")));
    Prog_ApplySettings(&state, S("theme = wallpaper\n"));
    Check(state.settings.scheme == Prog_BuiltInSchemes + 1 && state.settings.schemeGroups[Prog_Option_ColorBackground - Prog_Option_ColorClear] == 0x102030 &&
          state.settings.schemeGroups[Prog_Option_ColorText - Prog_Option_ColorClear] == 0xE2E2E9);
    Prog_SetScheme(&state, S("Mine"), S("Background = #000000\n"), false);
    String saved = {0};
    Check(P_ReadFile(&arena, Prog_JoinPath(&arena, fixture->path, S("Mine.scheme")), &saved) && StrIsEqual(saved, S("Background = #000000\n")));
    Check(state.settings.schemeNames.header.count == 3 && StrIsEqual(state.settings.schemeNames.v[1], S("Mine")));
    Prog_SetScheme(&state, S("Mine"), (String){0}, true);
    Check(!P_PathExists(Prog_JoinPath(&arena, fixture->path, S("Mine.scheme"))) && state.settings.schemeNames.header.count == 2);
    Check(P__TestRemovePath(fixture, S("Wallpaper.scheme"), false) && P__TestRemovePath(fixture, S("autumn.scheme"), false));
    ArenaRelease(&state.settings.schemesArena);
    ArenaRelease(&arena);
}

// Program/Settings/: the options and the themes.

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
        // Paths that differ only in case are the same where the system says so, and two on Linux.
        Check(Prog_SamePath(S("/home/Music/"), S("/home/music")) == P_PathsIgnoreCase() && Prog_SamePath(S("/home/Music/"), S("/home/Music")));
        Check(Prog_PathsEqual(S("Music"), S("music")) == P_PathsIgnoreCase() && Prog_PathsEqual(S("Music"), S("Music")));
        ArenaRelease(&options.frameArena);
    }
    // A playing video shows the last of the frames decoded whose time has come, those before it being late, and none before the first's.
    {
        Prog_VideoFrames video = { .fps = 50, .start = 1000 };
        Check(Prog_VideoDue(&video, 0, 4, 999) == UINT64_MAX && Prog_VideoDue(&video, 0, 4, 1000) == 0 && Prog_VideoDue(&video, 0, 4, 1045) == 2);
        Check(Prog_VideoDue(&video, 3, 4, 1100) == 3 && Prog_VideoDue(&video, 4, 4, 2000) == UINT64_MAX);
        // The window wakes as the next frame's time comes, at once for one decoded late, and in a moment for one still on its way.
        Check(Prog_VideoNext(&video, 1, 4, 1005, 7000) == 22000 && Prog_VideoNext(&video, 1, 4, 1030, 7000) == 7000);
        Check(Prog_VideoNext(&video, 4, 4, 1050, 7000) == 37000 && Prog_VideoNext(&video, 4, 4, 2000, 7000) == 11000);
    }
    // The small pictures along a video's bar come spread over all of it first, then between, each once.
    {
        u8 states[Prog_StripTiles] = {0}, tiles[Prog_StripBatch];
        Check(Prog_StripShown(states, 50, 2) == Prog_StripTiles);
        u32 batches = 0, came = 0;
        for (u32 count; (count = Prog_StripNear(states, tiles)) != 0; ++batches) {
            if (!batches) Check(count == Prog_StripBatch / 2 && tiles[0] == 0 && tiles[1] == 64 && tiles[2] == 32 && tiles[3] == 96 && tiles[4] == 16);
            for (u32 i = 0; i < count; ++i) {
                Check(tiles[i] < Prog_StripTiles && !states[tiles[i]]);
                states[tiles[i]] = Prog_StripTile_Near;
            }
            came += count;
        }
        Check(came == Prog_StripTiles && batches == 7);
        // From their very times, as many as four seconds hold, from the one pointed at on, or up to the nearest before it.
        Check(Prog_StripExact(states, 50, 2, tiles) == 2 && tiles[0] == 50 && tiles[1] == 51);
        Check(Prog_StripExact(states, 99, 0.01, tiles) == 1 && tiles[0] == 99 && Prog_StripExact(states, 0, 0.01, tiles) == Prog_StripBatch);
        Check(Prog_StripShown(states, 50, 2) == 50);
        for (u32 i = 50; i < 56; ++i) states[i] = Prog_StripTile_Exact;
        Check(Prog_StripExact(states, 50, 2, tiles) == 2 && tiles[0] == 48 && tiles[1] == 49 && Prog_StripExact(states, 55, 9, tiles) == 1 && tiles[0] == 56);
        for (u32 i = 40; i < 60; ++i) states[i] = Prog_StripTile_Exact;
        Check(!Prog_StripExact(states, 50, 2, tiles));
        // One read from its very time shows for those beside it that are not, while it is near enough in the video.
        Check(Prog_StripShown(states, 61, 2) == 59 && Prog_StripShown(states, 62, 2) == 62 && Prog_StripShown(states, 60, 9) == 60);
        states[70] = Prog_StripTile_Missing;
        // One far off does not show for it.
        u8 few[Prog_StripTiles] = { [20] = Prog_StripTile_Exact };
        Check(Prog_StripShown(few, 28, 9) == 20 && Prog_StripShown(few, 29, 9) == Prog_StripTiles);
        Check(Prog_StripShown(states, 70, 9) == 69 && Prog_StripExact(states, 70, 9, tiles) == 1 && tiles[0] == 71);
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

// Program/App/: how the window starts, and the keys each feature is offered.

// The scheme the system's mode brings while no theme line chooses one: a build machine can be in light mode.
function Prog_Theme TestSystemTheme(void)
{
    if (P_PrefersDarkColors()) return Prog_ThemeCustom;
    u32 groups[Prog_ColorGroupCount];
    Prog_BuiltInScheme(S("light"), groups);
    return Prog__ThemeFromScheme(groups);
}

function u32 TestStartupColor(String folder)
{
    PlatformWindowDesc desc = {0};
    Prog_StartupWindow(folder, &desc);
    return desc.background;
}

// The window opens as its settings make it look: in the default scheme's color without any, their scheme's, a custom one's by its file, or
// their own color.window, which a theme line after it replaces; or see-through over the backdrop they choose.
function void TestStartupWindowColor(TestFileFixture *fixture)
{
    Arena arena = {0};
    String settings = Prog_JoinPath(&arena, fixture->path, S("Settings.conf"));
    Check(TestStartupColor(fixture->path) == Prog_SchemeColors[P_PrefersDarkColors() ? 0 : Prog_LightScheme][0]);
    Check(!P_WriteFile(&arena, settings, S("theme = lantern-dark\n")).code && TestStartupColor(fixture->path) == 0x191919);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, fixture->path, S("Night.scheme")), S("Clear = #0a0b0c\r\n")).code);
    Check(!P_WriteFile(&arena, settings, S("theme = night\n")).code && TestStartupColor(fixture->path) == 0x0A0B0C);
    Check(!P_WriteFile(&arena, settings, S("color.window = #123456\ntheme = night\n")).code && TestStartupColor(fixture->path) == 0x0A0B0C);
    Check(!P_WriteFile(&arena, settings, S("theme = night\ncolor.window = #123456\n")).code && TestStartupColor(fixture->path) == 0x123456);
    // See-through without a line that says so, as it is once the settings are read.
    PlatformWindowDesc glass = {0};
    Prog_StartupWindow(fixture->path, &glass);
    Check(glass.transparent && glass.backdrop == PlatformBackdrop_Acrylic);
    Check(!P_WriteFile(&arena, settings, S("transparent = false\n")).code);
    Prog_StartupWindow(fixture->path, &glass);
    Check(!glass.transparent && !glass.solid && !glass.atOnce);
    Check(!P_WriteFile(&arena, settings, S("window.opening = Smooth\n")).code);
    Prog_StartupWindow(fixture->path, &glass);
    Check(glass.transparent && glass.solid && !glass.atOnce);
    Check(!P_WriteFile(&arena, settings, S("window.opening = instant\n")).code);
    Prog_StartupWindow(fixture->path, &glass);
    Check(glass.transparent && !glass.solid && glass.atOnce);
    // Opaque until the system draws what is behind it, and turning to glass from then; glass from the start where it was drawn from the start.
    Check(Prog_OpeningGlass(1000000, 999999, true) == 0 && Prog_OpeningGlass(1000000, 1000000, true) == 0);
    f32 half = Prog_OpeningGlass(1000000, 1100000, true);
    Check(half > 0.49f && half < 0.51f && Prog_OpeningGlass(1000000, 1200000, true) == 1 && Prog_OpeningGlass(1000000, 9000000, true) == 1);
    Check(Prog_OpeningGlass(1000000, 999999, false) == 0 && Prog_OpeningGlass(1000000, 1000000, false) == 1 && Prog_OpeningGlass(0, 1, true) == 1);
    Check(!P_WriteFile(&arena, settings, S("theme = night\ntransparent = true\nglass.backdrop = Mica\n")).code);
    Prog_StartupWindow(fixture->path, &glass);
    Check(glass.transparent && glass.backdrop == PlatformBackdrop_Mica);
    Check(P__TestRemovePath(fixture, S("Night.scheme"), false) && P__TestRemovePath(fixture, S("Settings.conf"), false));
    ArenaRelease(&arena);
}

// Run folders of runs that are over go, with what is in them; this run's own and folders of other names stay.
// Here in a folder of the test's own rather than the real one beside the run folder.
function void TestStaleRunFolders(TestFileFixture *fixture)
{
    Arena arena = {0};
    String root = Prog_JoinPath(&arena, fixture->path, S("Runs")), made = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Runs"), true, &made).code);
    // A number no process has, odd as no Windows process's is and past where Linux numbers them, one taken for this run's, and a folder of
    // another name.
    String gone = S("2000000001"), own = S("123"), other = S("keep");
    String names[] = { gone, own, other };
    for (u32 i = 0; i < CArrayCount(names); ++i) {
        Check(!P_CreateItem(&arena, root, names[i], true, &made).code);
        String folder = Prog_JoinPath(&arena, root, names[i]);
        Check(!P_CreateItem(&arena, folder, S("inner"), true, &made).code);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, folder, S("inner/copy.txt")), S("taken out")).code);
    }
    P__RemoveStaleRunFolders(root, 123);
    Check(!P_PathExists(Prog_JoinPath(&arena, root, gone)) && P_PathExists(Prog_JoinPath(&arena, root, own)) && P_PathExists(Prog_JoinPath(&arena, root, other)));
    Check(!P_DeleteItems(&arena, &root, 1, false, NULL).code);
    ArenaRelease(&arena);
}

// Flags a run passes before its folders say how they open: --replace in the shown tab, which stays shown, the next one in a tab behind it;
// --split in a new panel beside, a file there selected in its folder, with --inspect showing the inspector.
function void TestOpenFlags(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized) {
        Check(TestWaitDirectory(&state));
        Prog_OpenPaths(&state, StrFormat(&state.frameArena, "--replace\n%S/Empty\n%S/Folder2", fixture->path, fixture->path));
        Check(TestWaitDirectory(&state) && state.panel.tabCount == 2 && state.panel.activeTab == 0 && TestEndsWith(Prog_TabPath(&state, 0), S("/Empty")) && TestEndsWith(Prog_TabPath(&state, 1), S("/Folder2")));
        u32 panels = state.panelCount;
        Prog_OpenPaths(&state, StrFormat(&state.frameArena, "--split\n--inspect\n%S/plain.txt", fixture->path));
        Check(TestWaitDirectory(&state) && state.panelCount == panels + 1 && StrIsEqual(state.tab.directory.path, fixture->path) && state.preview.shown);
        Check(state.tab.hasFocus && state.tab.focusedRow < state.tab.directory.count && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("plain.txt")));
    }
    Prog_Release(&state);
}

function void TestHotkeyDispatch(void)
{
    Prog_State state = {0};
    PlatformEvent events[] = {
        { .kind = PlatformEventKind_KeyDown, .key = Key_F5 },
        { .kind = PlatformEventKind_KeyDown, .key = Key_F5, .mods = KeyMod_Control },        // no exact binding
        { .kind = PlatformEventKind_KeyDown, .key = Key_Enter, .isRepeat = true },           // OpenFocused ignores repeats
        { .kind = PlatformEventKind_KeyDown, .key = Key_Up, .mods = KeyMod_Shift },
        { .kind = PlatformEventKind_KeyDown, .key = Key_Up, .mods = KeyMod_Alt },
        { .kind = PlatformEventKind_KeyUp, .key = Key_A, .mods = KeyMod_Control },
    };
    Prog_HandleInput(&state, TestUIEvents(events, CArrayCount(events)));
    Prog_Command *command = state.commandFirst;
    Check(command && command->kind == Prog_CommandKind_Refresh && command->inputOrder == 1);
    command = command ? command->next : NULL;
    Check(command && command->kind == Prog_CommandKind_ScrollExtendSelectPrev && command->mods == KeyMod_Shift && command->inputOrder == 4);
    command = command ? command->next : NULL;
    Check(command && command->kind == Prog_CommandKind_Up && command->inputOrder == 5);
    Check(command && command->next == NULL);

    // A key that runs a command does not also type its character, and the inspector's filter box takes what is typed while it is open.
    {
        Prog_State typing = {0};
        PlatformEvent keys[] = {
            { .kind = PlatformEventKind_KeyDown, .key = Key_Space },
            { .kind = PlatformEventKind_Text, .codepoint = ' ' },
            { .kind = PlatformEventKind_KeyDown, .key = Key_A },
            { .kind = PlatformEventKind_Text, .codepoint = 'a' },
        };
        Prog_HandleInput(&typing, TestUIEvents(keys, CArrayCount(keys)));
        Check(typing.commandFirst && typing.commandFirst->kind == Prog_CommandKind_TogglePreview && StrIsEqual(Prog_EditText(&typing.tab.filter), S("a")));
        typing.preview.filtering = true;
        PlatformEvent more[] = { { .kind = PlatformEventKind_Text, .codepoint = 'x' }, { .kind = PlatformEventKind_KeyDown, .key = Key_Space }, { .kind = PlatformEventKind_Text, .codepoint = ' ' } };
        Prog_HandleInput(&typing, TestUIEvents(more, CArrayCount(more)));
        Check(StrIsEqual(Prog_EditText(&typing.preview.filter), S("x ")) && StrIsEqual(Prog_EditText(&typing.tab.filter), S("a")));
        ArenaRelease(&typing.frameArena);
    }

    // A character key types into the filter until Character Key Action runs its hotkey; then "G G" runs on its second G, and a key bound to
    // nothing types nothing.
    {
        Prog_State filtering = {0};
        PlatformEvent keys[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_J }, { .kind = PlatformEventKind_Text, .codepoint = 'j' },
                                 { .kind = PlatformEventKind_KeyDown, .key = Key_F, .mods = KeyMod_Shift }, { .kind = PlatformEventKind_Text, .codepoint = 'F' } };
        Prog_HandleInput(&filtering, TestUIEvents(keys, CArrayCount(keys)));
        Check(!filtering.commandFirst && StrIsEqual(Prog_EditText(&filtering.tab.filter), S("jF")));
        ArenaRelease(&filtering.frameArena);

        Prog_State hotkeys = { .options.characterKeys = Prog_CharacterKeys_TriggerHotkey };
        PlatformEvent more[] = {
            { .kind = PlatformEventKind_KeyDown, .key = Key_J }, { .kind = PlatformEventKind_Text, .codepoint = 'j' },
            { .kind = PlatformEventKind_KeyDown, .key = Key_G }, { .kind = PlatformEventKind_Text, .codepoint = 'g' },
            { .kind = PlatformEventKind_KeyDown, .key = Key_G }, { .kind = PlatformEventKind_Text, .codepoint = 'g' },
            { .kind = PlatformEventKind_KeyDown, .key = Key_X }, { .kind = PlatformEventKind_Text, .codepoint = 'x' },
        };
        Prog_HandleInput(&hotkeys, TestUIEvents(more, CArrayCount(more)));
        Prog_Command *first = hotkeys.commandFirst;
        Check(first && first->kind == Prog_CommandKind_ScrollSelectNext && first->next && first->next->kind == Prog_CommandKind_ScrollSelectFirst && !first->next->next);
        Check(!hotkeys.tab.filter.length && !hotkeys.panel.filtering);
        ArenaRelease(&hotkeys.frameArena);

        Prog_Hotkey parsed = {0};
        Check(Prog_ParseHotkey(S(" z Z "), &parsed) && parsed.lead == Key_Z && parsed.key == Key_Z && !parsed.mods);
        Check(Prog_ParseHotkey(S("Ctrl + Shift + K"), &parsed) && !parsed.lead && parsed.key == Key_K && parsed.mods == (KeyMod_Control | KeyMod_Shift));
        Check(!Prog_ParseHotkey(S("Ctrl+G G"), &parsed) && !Prog_ParseHotkey(S("G Ctrl+G"), &parsed));
        Check(StrIsEqual(Prog_HotkeyString(&state.frameArena, &(Prog_Hotkey){ .key = Key_Comma, .mods = KeyMod_Control }, true), S("Ctrl+Comma")));
        Check(StrIsEqual(Prog_HotkeyString(&state.frameArena, &(Prog_Hotkey){ .key = Key_G, .lead = Key_G }, false), S("G G")));
    }

    // A chip being rebound takes the next key, which runs nothing and types nothing; a delete leaves the hotkey out, and restoring brings the
    // defaults back.
    {
        Prog_State keys = { .settings.hotkeyKind = Prog_CommandKind_CopySelection, .settings.hotkeySlot = 1 };
        PlatformEvent press[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Control, .mods = KeyMod_Control },
                                  { .kind = PlatformEventKind_KeyDown, .key = Key_F7, .mods = KeyMod_Control }, { .kind = PlatformEventKind_Text, .codepoint = 'x' } };
        Prog_HandleInput(&keys, TestUIEvents(press, CArrayCount(press)));
        Prog_Command *bind = keys.commandFirst;
        Check(bind && bind->kind == Prog_CommandKind_HotkeyBind && bind->row == Prog_CommandKind_CopySelection && bind->target == 1 && bind->pressCount == Key_F7);
        Check(bind && bind->mods == KeyMod_Control && !bind->next && !keys.tab.filter.length);
        Prog_ProcessCommands(&keys);
        const Prog_Hotkey *found = Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_F7, KeyMod_Control);
        Check(found && found->command == Prog_CommandKind_CopySelection && !Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_Y, 0));
        Check(Prog_HotkeysChanged(&keys, Prog_CommandKind_CopySelection) && !keys.settings.hotkeyKind);
        keys.commandFirst = keys.commandLast = NULL;
        Prog_QueueCommand(&keys, Prog_CommandKind_HotkeyDelete, Prog_CommandKind_CopySelection, 0, 0)->target = 0;
        Prog_ProcessCommands(&keys);
        Check(!Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_C, KeyMod_Control) && Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_F7, KeyMod_Control));
        keys.commandFirst = keys.commandLast = NULL;
        Prog_QueueCommand(&keys, Prog_CommandKind_HotkeyRestore, Prog_CommandKind_CopySelection, 0, 0);
        Prog_ProcessCommands(&keys);
        Check(Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_C, KeyMod_Control) && !Prog_HotkeysChanged(&keys, Prog_CommandKind_CopySelection));
        // Ctrl+R is Refresh's too, so both chips show the conflict.
        Prog_ApplySettings(&keys, S("hotkey.CalcDirsContents = Ctrl+R"));
        Prog_HotkeyChip chips[3];
        Check(Prog_HotkeyChips(&keys.frameArena, &keys, Prog_CommandKind_Refresh, chips, 3) == 2 && chips[0].conflict && !chips[1].conflict);
        ArenaRelease(&keys.frameArena);
    }

    // Go To From Any Program's keys are held from the system, let go while one is bound anew, and show when another program has them; a key that
    // every program types with is not held, and does not bind.
    {
        Prog_State keys = {0};
        Prog_HotkeyChip chips[3];
        TestHasPanel = true;
        Prog_HandleInput(&keys, (PlatformEventList){0});
        u32 row = Prog_SettingsRow_Command + Prog_CommandKind_GoToAnywhere, rows[Prog_SettingsMaxRows], shown = 0;
        u8 groups[Prog_SettingsMaxRows];
        for (u32 i = 0, count = Prog_SettingsTabRows(&keys, Prog_SettingsTab_Shortcuts, rows, groups); i < count; ++i) shown += rows[i] == row;
        Check(shown == 1);
        Check(TestHeldKeys == 1 && Prog_HotkeyChips(&keys.frameArena, &keys, Prog_CommandKind_GoToAnywhere, chips, 3) == 1 && !chips[0].conflict && !chips[0].idle);
        Check(!Prog_FindHotkey(&keys, Prog_HotkeyScope_Browser, Key_None, Key_P, KeyMod_Super | KeyMod_Alt));
        keys.settings.hotkeyKind = Prog_CommandKind_GoToAnywhere;
        PlatformEvent press[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_F7 } };
        Prog_HandleInput(&keys, TestUIEvents(press, 1));
        Check(!TestHeldKeys && !keys.commandFirst);
        press[0].mods = KeyMod_Control | KeyMod_Alt;
        Prog_HandleInput(&keys, TestUIEvents(press, 1));
        Check(keys.commandFirst && keys.commandFirst->kind == Prog_CommandKind_HotkeyBind);
        keys.commandFirst = keys.commandLast = NULL;
        keys.settings.hotkeyKind = 0;
        TestKeysTaken = true;
        Prog_ApplySettings(&keys, S("hotkey.GoToAnywhere = Ctrl+Alt+F7, F8"));
        Prog_HandleInput(&keys, (PlatformEventList){0});
        Check(Prog_HotkeyChips(&keys.frameArena, &keys, Prog_CommandKind_GoToAnywhere, chips, 3) == 2 && chips[0].conflict && !chips[1].conflict && chips[1].idle);
        TestKeysTaken = false;
        Prog_ApplySettings(&keys, S("hotkey.GoToAnywhere = none"));
        Prog_HandleInput(&keys, (PlatformEventList){0});
        Check(!TestHeldKeys && !keys.hotkeys.globalKeysTaken);
        // A window of its own beside the main one holds none.
        keys.window.separateWindow = true;
        Prog_ApplySettings(&keys, (String){0});
        Prog_HandleInput(&keys, (PlatformEventList){0});
        Check(!TestHeldKeys);
        TestHasPanel = false;
        ArenaRelease(&keys.frameArena);
    }

    // Escape removes a filter first, and then selects nothing.
    {
        Prog_State escape = {0};
        PlatformEvent keys[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Escape } };
        Prog_HandleInput(&escape, TestUIEvents(keys, CArrayCount(keys)));
        Check(escape.commandFirst && escape.commandFirst->kind == Prog_CommandKind_DeselectAll);
        escape.commandFirst = escape.commandLast = NULL;
        escape.panel.filtering = true;
        Prog_HandleInput(&escape, TestUIEvents(keys, CArrayCount(keys)));
        Check(escape.commandFirst && escape.commandFirst->kind == Prog_CommandKind_RemoveFilter && !escape.commandFirst->next);
        ArenaRelease(&escape.frameArena);
    }

    // Every prompt and popup that takes the keyboard closes with Escape, answering no.
    {
        P_Job waiting = {0};
        PlatformEvent keys[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Escape } };
        for (u32 which = 0; which < 8; ++which) {
            Prog_State escape = {0};
            Prog_CommandKind expected = Prog_CommandKind_None;
            switch (which) {
                case 0: escape.files.confirmingDelete = true, expected = Prog_CommandKind_DeleteCancel; break;
                case 1: escape.settings.hotkeyAsking = true, expected = Prog_CommandKind_HotkeyCancel; break;
                case 2: escape.palette.open = true, expected = Prog_CommandKind_PaletteClose; break;
                case 3: escape.menu.open = true, expected = Prog_CommandKind_ContextMenuClose; break;
                case 4: escape.files.renaming = true, expected = Prog_CommandKind_RenameCancel; break;
                case 5: escape.preview.filtering = true, expected = Prog_CommandKind_InspectorRemoveFilter; break;
                case 6: escape.browser.typesOpen = true, expected = Prog_CommandKind_TypesPopupClose; break;
                case 7: {
                    escape.files.transfers[0].job = &waiting;
                    atomic_store(&escape.files.transfers[0].progress.asking, true);
                    expected = Prog_CommandKind_TransferCancel;
                } break;
            }
            Prog_HandleInput(&escape, TestUIEvents(keys, CArrayCount(keys)));
            Check(escape.commandFirst && escape.commandFirst->kind == expected && !escape.commandFirst->next);
            ArenaRelease(&escape.frameArena);
        }
    }

    // Ctrl+Comma opens the options.
    {
        Prog_State options = {0};
        PlatformEvent keys[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Comma, .mods = KeyMod_Control }, { .kind = PlatformEventKind_Text, .codepoint = ',' } };
        Prog_HandleInput(&options, TestUIEvents(keys, CArrayCount(keys)));
        Check(options.commandFirst && options.commandFirst->kind == Prog_CommandKind_OpenOptions && !options.tab.filter.length);
        ArenaRelease(&options.frameArena);
    }

    // Ctrl+wheel over the inspector sizes its contents, and elsewhere zooms the list.
    {
        Prog_State wheel = { .panelCount = 1, .panels[0].inspectorRect = { 100, 0, 200, 100 } };
        PlatformEvent turns[] = {
            { .kind = PlatformEventKind_MouseWheel, .mods = KeyMod_Control, .x = 150, .y = 50, .wheelY = 1 },
            { .kind = PlatformEventKind_MouseWheel, .mods = KeyMod_Control, .x = 50, .y = 50, .wheelY = -1 },
        };
        Prog_HandleInput(&wheel, TestUIEvents(turns, CArrayCount(turns)));
        Prog_Command *first = wheel.commandFirst;
        Check(first && first->kind == Prog_CommandKind_InspectorIncreaseContentsSize);
        Check(first && first->next && first->next->kind == Prog_CommandKind_ZoomOut);
        // An image zooms by a steady ratio from fitting the view, keeping its middle, and no smaller than fitting.
        wheel.preview.imageFit = 0.5f;
        wheel.preview.imagePan = (UI_Vec2){ 10, -4 };
        Prog_ScaleImage(&wheel, true);
        Check(wheel.preview.imageScaleMode == Prog_ImageScale_Custom && fabsf(wheel.preview.imageScale - 0.6f) < 1e-5f && fabsf(wheel.preview.imagePan.x - 12) < 1e-4f);
        Prog_ScaleImage(&wheel, false);
        Prog_ScaleImage(&wheel, false);
        Check(fabsf(wheel.preview.imageScale - 0.5f) < 1e-5f);
        ArenaRelease(&wheel.frameArena);
    }

    // Every generated table entry names a real command and binds a key.
    for (u64 i = 0; i < CArrayCount(Prog_DefaultHotkeys); ++i) {
        Check(Prog_DefaultHotkeys[i].command > Prog_CommandKind_None && Prog_DefaultHotkeys[i].command < Prog_CommandKind_Count);
        Check(Prog_DefaultHotkeys[i].key > Key_None && Prog_DefaultHotkeys[i].key < Key_Count);
    }
    for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count; ++kind) {
        Check(Prog_Commands[kind].name.length != 0);
    }
    ArenaRelease(&state.frameArena);
}

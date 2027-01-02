// Program/GoTo/: the command palette, Go To and the drive index.

// The palette lists its groups, opens one from its title, finds commands across them by their label and description, and runs the highlighted one.
function void TestPalette(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Prog_PaletteRow matches[Prog_MaxPaletteRows];
    TestBrowsingCommand(&state, Prog_CommandKind_CommandPalette, 0);
    // Every group is open at first; with them all closed, only their titles show.
    u32 opened = Prog_PaletteMatches(&state, matches);
    state.palette.folded = (u16)((1u << Prog_CommandGroup_Count) - 1);
    u32 groups = Prog_PaletteMatches(&state, matches);
    Check(opened > groups);
    Check(state.palette.open && groups >= 5 && matches[0].group == Prog_CommandGroup_Quick && matches[0].kind == Prog_CommandKind_None);
    // Every command with a label that does anything here is in exactly one group.
    state.palette.folded = 0;
    u32 all = Prog_PaletteMatches(&state, matches), seen[Prog_CommandKind_Count] = {0};
    for (u32 i = 0; i < all; ++i) ++seen[matches[i].kind];
    for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count; ++kind) {
        Check(seen[kind] == (Prog_Commands[kind].label.length && Prog_CommandApplies((Prog_CommandKind)kind) ? 1u : 0u));
    }
    // A star moves a command into Quick, at its end, and out of its own group; taken out again, it goes back.
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteQuickToggle, Prog_CommandKind_ToggleFullscreen);
    u32 starred = Prog_PaletteMatches(&state, matches), quickAt = UINT32_MAX, inQuick = 0;
    for (u32 i = 0; i < starred; ++i) {
        if (matches[i].kind == Prog_CommandKind_ToggleFullscreen) quickAt = matches[i].group == Prog_CommandGroup_Quick ? i : UINT32_MAX - 1;
        inQuick += matches[i].group == Prog_CommandGroup_Quick && matches[i].kind ? 1u : 0u;
    }
    Check(starred == all && quickAt == inQuick && Prog_IsQuick(&state, Prog_CommandKind_ToggleFullscreen));
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteQuickToggle, Prog_CommandKind_ToggleFullscreen);
    Check(!Prog_IsQuick(&state, Prog_CommandKind_ToggleFullscreen) && Prog_PaletteMatches(&state, matches) == all);
    state.palette.folded = (u16)((1u << Prog_CommandGroup_Count) - 1);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, 0);
    Check(state.palette.open && Prog_PaletteMatches(&state, matches) > groups && matches[1].group == Prog_CommandGroup_Quick && matches[1].kind != Prog_CommandKind_None);
    // Closed, its rows stay while they ease shut, and go once they have.
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, 0);
    Check(state.palette.open && Prog__PaletteFolding(&state, Prog_CommandGroup_Quick) && Prog_PaletteMatches(&state, matches) > groups);
    state.palette.easeStart = 0;
    Check(Prog_PaletteMatches(&state, matches) == groups);
    for (const char *c = "split b"; *c; ++c) Prog_EditInsert(&state.palette.text, (rune)*c);
    Check(Prog_PaletteMatches(&state, matches) >= 1 && matches[0].kind == Prog_CommandKind_SplitBottom);
    state.palette.text = (Prog_TextEdit){0};
    for (const char *c = "split r"; *c; ++c) Prog_EditInsert(&state.palette.text, (rune)*c);
    u32 found = Prog_PaletteMatches(&state, matches);
    Check(found >= 1 && matches[0].kind == Prog_CommandKind_SplitRight);
    u32 panels = state.panelCount;
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(!state.palette.open && state.panelCount == panels + 1);
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panelCount == panels && state.activePanel == 0);
    // The palette: a key alone that types nothing, such as the Windows key, leaves the list where the wheel scrolled it, and typing
    // brings it back.
    TestBrowsingCommand(&state, Prog_CommandKind_CommandPalette, 0);
    state.palette.wheeled = true;
    PlatformEvent alone[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Super }, { .kind = PlatformEventKind_KeyDown, .key = Key_None } };
    TestRenameInput(&state, alone, CArrayCount(alone));
    Check(state.palette.wheeled);
    PlatformEvent typed[] = { { .kind = PlatformEventKind_Text, .codepoint = 'x' } };
    TestRenameInput(&state, typed, CArrayCount(typed));
    Check(!state.palette.wheeled);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteClose, 0);
    Prog_Release(&state);
}

// The finished drive index brought up to date by a folder listed again: its folders found by path whatever their case, an item no longer
// there marked gone with what was inside it, and a new one added in its folder, where the next listing finds it.
function void TestIndexPatch(void)
{
    Prog_Index index = {0};
    Prog_IndexAdd(&index, S("C:/"), UINT32_MAX, 0);
    Prog_IndexAdd(&index, S("Work"), 0, 0);
    Prog_IndexAdd(&index, S("notes.txt"), 1, Prog_IndexFlag_File);
    Prog_IndexAdd(&index, S("Old"), 1, 0);
    Prog_IndexAdd(&index, S("inside.txt"), 3, Prog_IndexFlag_File);
    Prog_IndexLink(&index);
    Check(Prog_IndexFind(&index, S("C:/")) == 0 && Prog_IndexFind(&index, S("c:/work")) == 1 && Prog_IndexFind(&index, S("C:/Work/Old")) == 3);
    Check(Prog_IndexFind(&index, S("C:/Work/notes.txt")) == UINT32_MAX && Prog_IndexFind(&index, S("C:/Missing")) == UINT32_MAX);
    P_File listed[] = { { .name = SInit("NOTES.TXT"), .kind = P_FileKind_File }, { .name = SInit("New"), .kind = P_FileKind_Directory, .hidden = true } };
    Prog_IndexApply(&index, 1, listed, CArrayCount(listed));
    Check(index.count == 6 && StrIsEqual(Prog_IndexName(&index, 5), S("New")) && index.parents[5] == 1 && index.flags[5] == Prog_IndexFlag_Hidden);
    Check(!Prog_IndexGone(&index, 2) && Prog_IndexGone(&index, 3) && Prog_IndexGone(&index, 4) && !Prog_IndexGone(&index, 5));
    Check(Prog_IndexFind(&index, S("C:/Work/Old")) == UINT32_MAX && Prog_IndexFind(&index, S("C:/Work/New")) == 5);
    // Listed again as it is, nothing changes.
    Prog_IndexApply(&index, 1, listed, CArrayCount(listed));
    Check(index.count == 6);
    Prog_IndexRelease(&index);
}

// Go To and Edit Path: the folder typed, what is offered in it, and the one picked opened.
function void TestGoTo(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    // Edit Path starts Go To on the shown folder, its path selected and nothing highlighted.
    TestBrowsingCommand(&state, Prog_CommandKind_EditPath, 0);
    String shownPath = P_NativePath(&state.frameArena, Prog_JoinPath(&state.frameArena, state.tab.directory.path, S("")));
    Check(state.palette.open && state.palette.mode == Prog_PaletteMode_GoTo && StrIsEqual(Prog_EditText(&state.palette.text), shownPath));
    Check(state.palette.text.anchor == 0 && state.palette.text.cursor == state.palette.text.length && state.palette.highlight == UINT32_MAX);
    // Escape closes the palette at once, with its text, rather than clearing it first.
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.palette.open);
    // Go To lists the folder typed, offers its subfolders starting with what follows it, and opens the one picked.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Check(state.palette.open && state.palette.mode == Prog_PaletteMode_GoTo);
    // An environment variable typed whole is put in at once, so that its folder lists.
    {
#if defined(_WIN32)
        String variable = S("%SYSTEMROOT%");
#else
        String variable = S("${HOME}");
#endif
        String expected = P_ExpandVariables(&state.frameArena, variable, true);
        Prog_EditReplace(&state.palette.text, (const u8 *)variable.value, (u32)variable.length);
        Prog__GoToExpandVariables(&state);
        Check(StrIsEqual(Prog_EditText(&state.palette.text), expected) && expected.length && !StrIsEqual(expected, variable));
        state.palette.text.anchor = 0;
        state.palette.text.cursor = state.palette.text.length;
        Prog_EditReplace(&state.palette.text, NULL, 0);
    }
    String typed = StrFormat(&state.frameArena, "%S/em", fixture->path);
    Prog_EditReplace(&state.palette.text, (const u8 *)typed.value, (u32)typed.length);
    u32 offered;
    String folder;
    Prog_GoToMatches(&state, &offered, &folder);
    Check(offered == 0 && StrIsEqual(folder, fixture->path));
    u64 start = PlatformNowMicroseconds();
    while (!state.goTo.listed && PlatformNowMicroseconds() - start < Millions(5)) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Prog_GoToItem *found = Prog_GoToMatches(&state, &offered, &folder);
    Check(state.goTo.listed && offered >= 1 && TestEndsWith(found[0].path, S("/Empty")) && !found[0].file);
    // They are kept from one look to the next, and worked out again for another text: the names that start with it, then those that hold it.
    {
        u32 again;
        Check(Prog_GoToMatches(&state, &again, &folder) == found && again == offered && StrIsEqual(state.goTo.rowsLeaf, S("em")));
        state.palette.text.anchor = state.palette.text.length - 2;
        state.palette.text.cursor = state.palette.text.length;
        Prog_EditReplace(&state.palette.text, NULL, 0);
        found = Prog_GoToMatches(&state, &again, &folder);
        Check(again == state.goTo.listing.count && again > offered);
        for (u32 i = 0; i < again; ++i) {
            Check(StrIsEqual(found[i].path, state.goTo.listing.files[i].path) && StrIsEqual(Prog_ParentPath(found[i].path), fixture->path));
        }
        Prog_EditReplace(&state.palette.text, (const u8 *)"r", 1);
        found = Prog_GoToMatches(&state, &again, &folder);
        b32 holding = false;
        u32 expected = 0;
        for (u64 i = 0; i < state.goTo.listing.count; ++i) expected += Prog_ContainsFolded(Prog_FolderName(state.goTo.listing.files[i].path), S("r")) ? 1 : 0;
        for (u32 i = 0; i < again; ++i) {
            b32 starts = Prog_StartsFolded(Prog_FolderName(found[i].path), S("r"));
            Check(!(starts && holding));
            holding |= !starts;
        }
        Check(again >= expected && holding);
        state.palette.text.anchor = state.palette.text.length - 1;
        Prog_EditReplace(&state.palette.text, (const u8 *)"em", 2);
    }
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(!state.palette.open && TestEndsWith(state.tab.directory.path, S("/Empty")));
    // Ctrl+Enter shows the folder picked in its parent, selected there.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    typed = StrFormat(&state.frameArena, "%S/em", fixture->path);
    Prog_EditReplace(&state.palette.text, (const u8 *)typed.value, (u32)typed.length);
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX, 1, 0)->mods = KeyMod_Control;
    Check(Prog_ProcessCommands(&state));
    Check(TestWaitDirectory(&state));
    u64 shownEmpty = TestEntryIndex(&state, S("Empty"));
    Check(StrIsEqual(state.tab.directory.path, fixture->path) && shownEmpty != UINT64_MAX && state.tab.directory.entries[shownEmpty].selected);
    // The folder listed for it is let go of once it has been closed a while, and not before.
    Prog_DropUnseenGoTo(&state);
    Check(state.goTo.listed && state.goTo.unseen);
    state.goTo.unseen -= Prog_UnseenMicroseconds;
    Prog_DropUnseenGoTo(&state);
    Check(!state.goTo.listed && !state.goTo.rows && !state.goTo.listing.count && !state.goTo.unseen);
    // A folder's path pasted whole, ending in a separator, highlights nothing, so that Enter goes to that folder rather than into the first in it.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    typed = P_NativePath(&state.frameArena, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2/")));
    Prog_EditReplace(&state.palette.text, (const u8 *)typed.value, (u32)typed.length);
    Prog__KeepHighlight(&state);
    Check(state.palette.highlight == UINT32_MAX);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(TestWaitDirectory(&state) && TestEndsWith(state.tab.directory.path, S("/Folder2")));
    Prog_RequestDirectory(&state, fixture->path, true, 0);
    Check(TestWaitDirectory(&state));
    Prog_Release(&state);
}

// Go To opens in a window of its own where the platform has one, unless the settings keep it inside; its key opens and closes it alike.
function void TestGoToWindow(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Arena goArena = {0};
    String home = StrCopy(&goArena, state.tab.directory.path), empty = Prog_JoinPath(&goArena, home, S("Empty")), file = Prog_JoinPath(&goArena, home, S("plain.txt"));
    u32 tabs = state.panel.tabCount, raises = TestRaises;
    TestHasPanel = true;
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Check(state.goTo.apart && !state.palette.open && state.palette.mode == Prog_PaletteMode_GoTo);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Check(!state.goTo.apart && !state.palette.open);
    // Editing the shown path stays in the window, and closes the other.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_EditPath, 0);
    Check(state.palette.open && !state.goTo.apart);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteClose, 0);
    // From Lantern a folder opens in the shown tab, with nothing to bring forward.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)empty.value, (u32)empty.length);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(!state.goTo.apart && StrIsEqual(state.tab.directory.path, empty) && state.panel.tabCount == tabs && TestRaises == raises);
    TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
    Check(StrIsEqual(state.tab.directory.path, home));
    // From another program it brings Lantern forward with the folder in a tab of its own, and the one shown already as it is.
    TestBrowsingCommand(&state, Prog_CommandKind_GoToAnywhere, 1);
    Prog_EditReplace(&state.palette.text, (const u8 *)empty.value, (u32)empty.length);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(!state.goTo.apart && StrIsEqual(state.tab.directory.path, empty) && state.panel.tabCount == tabs + 1 && TestRaises == raises + 1);
    TestBrowsingCommand(&state, Prog_CommandKind_GoToAnywhere, 1);
    Prog_EditReplace(&state.palette.text, (const u8 *)empty.value, (u32)empty.length);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(state.panel.tabCount == tabs + 1 && TestRaises == raises + 2);
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    // Ctrl shows a file in its folder there; the folder is the shown one's, so its tab is another.
    TestBrowsingCommand(&state, Prog_CommandKind_GoToAnywhere, 1);
    Prog_EditReplace(&state.palette.text, (const u8 *)file.value, (u32)file.length);
    Prog_QueueCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX, 0, 0)->mods = KeyMod_Control;
    Prog_ProcessCommands(&state);
    Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, home) && state.panel.tabCount == tabs + 1 && TestRaises == raises + 3);
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    // Another window taking the keyboard closes it, and its keys never reach the lists.
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    PlatformEvent typed[] = { { .kind = PlatformEventKind_Text, .codepoint = 'e', .panel = true }, { .kind = PlatformEventKind_FocusChanged, .panel = true } };
    Prog_HandleGoToInput(&state, TestUIEvents(typed, CArrayCount(typed)));
    Check(StrIsEqual(Prog_EditText(&state.palette.text), S("e")) && !state.tab.filter.length);
    Prog_ProcessCommands(&state);
    Check(!state.goTo.apart);
    // Turned off, it opens inside, and the key for any program brings Lantern forward with it.
    Prog_ApplySettings(&state, S("goto.window = false"));
    Check(!Prog_OptionValue(&state, Prog_Option_GoToWindow));
    TestBrowsingCommand(&state, Prog_CommandKind_GoToAnywhere, 1);
    Check(state.palette.open && !state.goTo.apart && TestRaises == raises + 4);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteClose, 0);
    Prog_ApplySettings(&state, (String){0});
    TestHasPanel = false;
    Check(Prog_OptionIsDefault(&state, Prog_Option_GoToWindow) && state.panel.tabCount == tabs && StrIsEqual(state.tab.directory.path, home));
    ArenaRelease(&goArena);
    Prog_Release(&state);
}

// The drive index walks everything below the drives, writing itself to the cache folder as it goes, and Go To finds folders and files by name.
function void TestDriveIndex(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    u32 offered;
    String folder;
    Prog_GoToItem *found;
    u64 start;
    Arena driveArena = {0};
    ArrayPush(&driveArena, state.sidebar.drives, ((P_Place){ .path = fixture->path }));
    String created = {0};
    Check(!P_CreateItem(&driveArena, fixture->path, S("Cache"), true, &created).code);
    String cache = Prog_JoinPath(&driveArena, fixture->path, created);
    state.configDirectory = state.cacheDirectory = cache;
    // It waits for Go To to search the drives.
    Prog_Tick(&state);
    Check(!state.index.started);
    state.goTo.drives = true;
    start = PlatformNowMicroseconds();
    do {
        Prog_Tick(&state);
        P__TestPause();
    } while ((!state.index.done || state.index.job || state.index.loadJob) && PlatformNowMicroseconds() - start < Millions(5));
    Check(state.index.started && state.index.done && !state.index.job && state.index.drives.count >= 2);
    // Without the drives searched, a folder opened before is found.
    Prog_AddRecent(&state, Prog_JoinPath(&driveArena, fixture->path, S("Empty")), false, false);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)"mpt", 3);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && TestEndsWith(found[0].path, S("/Empty")) && !found[0].file);
    // The drive itself is not searched: a file the walk found is offered only once it is among the recents, files being kept there too.
    String fileName = {0}, filePath = {0};
    for (u64 i = 0; i < state.index.drives.count && !fileName.length; ++i) {
        String name = Prog_IndexName(&state.index.drives, i);
        if (!(state.index.drives.flags[i] & Prog_IndexFlag_File) || (state.index.drives.flags[i] & Prog_IndexFlag_Hidden) || (name.length && name.value[0] == '.')) continue;
        char made[1024];
        fileName = name;
        filePath = StrCopy(&driveArena, Prog__IndexPathTo(made, sizeof(made), &state.index.drives, (u32)i));
    }
    Check(fileName.length);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)fileName.value, (u32)fileName.length);
    found = Prog_GoToMatches(&state, &offered, &folder);
    b32 offeredFile = false;
    for (u32 i = 0; i < offered; ++i) offeredFile |= StrIsEqual(found[i].path, filePath);
    Check(!offeredFile);
    // Alt+E searches the drive index too, which finds it after the short list.
    state.goTo.drives = true;
    for (u32 tries = 0; tries < 200; ++tries) {
        ++state.ui.frameIndex;
        found = Prog_GoToMatches(&state, &offered, &folder);
        if (!state.goTo.searching) break;
    }
    for (u32 i = 0; i < offered; ++i) offeredFile |= StrIsEqual(found[i].path, filePath);
    Check(offeredFile && !state.goTo.searching);
    state.goTo.drives = false;
    Prog_AddRecent(&state, filePath, true, false);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)fileName.value, (u32)fileName.length);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && found[0].file && StrIsEqual(found[0].path, filePath));
    // A folder the system names, such as AppData's, is searched though the places do not show it.
    ArrayPush(&driveArena, state.sidebar.searchPlaces, cache);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)created.value, (u32)created.length);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && StrIsEqual(found[0].path, cache));
    state.sidebar.searchPlaces = (ArrayStr){0};
    // A drive is found by the name it is shown by, which its folder does not have.
    state.sidebar.drives.v[0].name = S("Samsung Test Drive");
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)"samsung test", 12);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && StrIsEqual(found[0].path, fixture->path) && StrIsEqual(found[0].name, S("Samsung Test Drive")));
    // And by its volume's UUID, pasted from a disk tool, which its folder is not named by here.
    state.sidebar.drives.v[0].id = S("0008C21B08C21018");
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)"0008C21B08C21018", 16);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && StrIsEqual(found[0].path, fixture->path) && StrIsEqual(found[0].name, S("Samsung Test Drive")) && found[0].drive == &state.sidebar.drives.v[0]);
    // Ahead of a folder named after it, as GVfs keeps them.
    String named = Prog_JoinPath(&driveArena, fixture->path, S("uuid-0008C21B08C21018"));
    u64 marked = state.sidebar.bookmarks.header.count;
    String *marks = ArenaPushArray(&driveArena, marked + 1, String);
    for (u64 i = 0; i < marked; ++i) marks[i] = StrCopy(&driveArena, state.sidebar.bookmarks.v[i]);
    marks[marked] = named;
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, marks, marked + 1);
    TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
    Prog_EditReplace(&state.palette.text, (const u8 *)"0008C21B08C21018", 16);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 2 && StrIsEqual(found[0].path, fixture->path) && StrIsEqual(found[1].path, named));
    // The rows found keep their paths when the bookmarks are written anew under the same count, as following a rename does.
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, marks, marked + 1);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 2 && StrIsEqual(found[1].path, named));
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, marks, marked);
    // What the walk wrote reads back as the same entries, once its last step has put it in place.
    String saved = Prog_JoinPath(&driveArena, cache, Prog_IndexFile), contents = {0};
    start = PlatformNowMicroseconds();
    while (!P_ReadFile(&driveArena, saved, &contents) && PlatformNowMicroseconds() - start < Millions(5)) P__TestPause();
    P_Job load = {0};
    load.input = &saved;
    Prog__IndexLoadRun(&load);
    const Prog_Indexed *loaded = load.result;
    // Just written whole, it serves as the index without another walk.
    Check(loaded && loaded->count == state.index.drives.count && loaded->fresh);
    // The index it makes is whole and linked, which the app takes as its own.
    Prog_Index whole = loaded ? loaded->whole : (Prog_Index){0};
    Check(whole.count == state.index.drives.count && whole.firstChild && Prog_IndexFind(&whole, Prog_IndexName(&whole, 0)) == 0);
    for (u64 i = 0; i < whole.count; ++i) {
        Check(StrIsEqual(Prog_IndexName(&whole, i), Prog_IndexName(&state.index.drives, i)) && whole.parents[i] == state.index.drives.parents[i] && whole.flags[i] == state.index.drives.flags[i]);
    }
    Prog_IndexRelease(&whole);
    ArenaRelease(&load.arena);
    // Cut short, it is searched as far as it goes while the drives are walked again.
    {
        String cutShort = Prog_JoinPath(&driveArena, cache, S("Cut.bin"));
        Check(!P_WriteFile(&driveArena, cutShort, StrFromTo(contents, 0, (i64)contents.length - 1)).code);
        P_Job cut = {0};
        cut.input = &cutShort;
        Prog__IndexLoadRun(&cut);
        const Prog_Indexed *rest = cut.result;
        Check(rest && !rest->fresh && !rest->whole.count && rest->count + 1 == state.index.drives.count);
        for (u64 i = 0; rest && i < rest->count; ++i) Check(StrIsEqual(Prog__PackedName(rest->packed[i]), Prog_IndexName(&state.index.drives, i)) && rest->parents[i] == state.index.drives.parents[i]);
        ArenaRelease(&cut.arena);
    }
    // Long unsearched, the index goes, and is read again as Go To next searches the drives, with what was made in a folder shown meanwhile.
    {
        TestBrowsingCommand(&state, Prog_CommandKind_PaletteClose, 0);
        u64 entries = state.index.drives.count;
        state.goTo.drives = true;
        for (start = PlatformNowMicroseconds(); !state.index.saved && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
        Prog_Tick(&state);
        Check(state.index.saved && state.index.idle && state.index.drives.count == entries && state.wakeAt);
        state.index.idle -= Prog_IndexIdleMicroseconds;
        Prog_Tick(&state);
        Check(!state.index.drives.count && !state.index.drives.names && !state.index.started && !state.goTo.drives && state.index.known);
        String late = Prog_JoinPath(&driveArena, fixture->path, S("made-later.txt"));
        Check(!P_WriteFile(&driveArena, late, S("x")).code);
        Prog_IndexRefresh(&state, fixture->path);
        Prog_IndexRefresh(&state, fixture->path);
        Check(state.index.touched.header.count == 1 && !state.index.drives.count);
        TestBrowsingCommand(&state, Prog_CommandKind_GoTo, 0);
        state.goTo.drives = true;
        b32 there = false;
        for (start = PlatformNowMicroseconds(); !there && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
            Prog_Tick(&state);
            for (u64 i = entries; i < state.index.drives.count; ++i) there |= StrIsEqual(Prog_IndexName(&state.index.drives, i), S("made-later.txt"));
        }
        Check(there && state.index.done && !state.index.idle);
        Check(P__TestRemovePath(fixture, S("made-later.txt"), false));
        // Only so many folders are remembered, the last ones.
        for (u32 i = 0; i < Prog_MaxIndexTouched + 3; ++i) Prog_IndexRefresh(&state, StrFormat(&driveArena, "%S/none-%u", fixture->path, i));
        Check(state.index.touched.header.count <= Prog_MaxIndexTouched &&
              TestEndsWith(state.index.touched.v[state.index.touched.header.count - 1], StrFormat(&driveArena, "/none-%u", Prog_MaxIndexTouched + 2)));
        TestBrowsingCommand(&state, Prog_CommandKind_PaletteClose, 0);
        state.goTo.drives = false;
    }
    state.configDirectory = state.cacheDirectory = (String){0};
    state.sidebar.drives = (P_ArrayPlace){0};
    Prog_Release(&state);
    Check(!P_DeleteItems(&driveArena, &cache, 1, false, NULL).code);
    ArenaRelease(&driveArena);
}

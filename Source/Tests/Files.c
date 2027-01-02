// Program/Files/: copying, moving, renaming, deleting and undoing.

#if defined(__linux__)
// The transfer slot that waits on a question about a taken name, once one does, or UINT32_MAX after five seconds.
function u32 TestAskingTransfer(Prog_State *state)
{
    for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        for (u32 i = 0; i < Prog_MaxTransfers; ++i) if (state->files.transfers[i].job && atomic_load(&state->files.transfers[i].progress.asking)) return i;
    }
    return UINT32_MAX;
}

function void TestWaitTransfer(Prog_State *state, u32 slot)
{
    for (u64 start = PlatformNowMicroseconds(); state->files.transfers[slot].job && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(state);
}
#endif

function void TestProgramFileCommands(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Commands"), true, &created).code);
    String root = Prog_JoinPath(&arena, fixture->path, S("Commands"));
    Check(!P_CreateItem(&arena, root, S("a.txt"), false, &created).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, root, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) goto finish;
    Check(TestWaitDirectory(&state) && state.tab.directory.count == 1);

    // A new folder is selected and renamed once it shows up.
    TestFileCommand(&state, Prog_CommandKind_CreateFolder);
    u64 folder = TestEntryIndex(&state, S("New folder"));
    Check(folder != UINT64_MAX && state.files.renaming && state.tab.focusedRow == folder && StrIsEqual(Prog_EditText(&state.files.rename), S("New folder")));
    // The inspector listing it in its own panel leaves the rename going.
    Prog_ListInInspector(&state, Prog_JoinPath(&arena, root, S("New folder")));
    u32 inner = Prog_InspectorPanel(&state, state.panels[state.currentPanel].id, false);
    Check(inner != UINT32_MAX);
    for (u64 start = PlatformNowMicroseconds(); state.panels[inner].panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        if (state.panels[inner].panel.directoryJob) P__TestPause();
    }
    Check(!state.panels[inner].panel.directoryJob && state.files.renaming);
    Prog_DropInspectorPanel(&state, state.panels[state.currentPanel].id);
    TestRenameKey(&state, Key_Escape, 0);

    // Copy and Paste in the same folder makes a numbered or "- Copy" duplicate, as does Duplicate.
    Prog_SelectRow(&state, TestEntryIndex(&state, S("a.txt")), 0);
    TestRenameKey(&state, Key_C, KeyMod_Control);
    Check(TestClipboardFiles.header.count == 1 && !TestClipboardCut && StrIsEqual(TestClipboardFiles.v[0], Prog_JoinPath(&arena, root, S("a.txt"))));
    TestFileCommand(&state, Prog_CommandKind_Paste);
    Check(TestWaitCount(&state, 3) && !state.panel.error.length);
    // What was pasted is selected, and only that.
    Check(TestWaitDirectory(&state));
    Check(state.tab.selectedCount == 1 && !state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))].selected);
    // The keyboard goes with it, off the item copied.
    Check(state.tab.hasFocus && state.tab.directory.entries[state.tab.focusedRow].selected);
    Prog_SelectRow(&state, TestEntryIndex(&state, S("a.txt")), 0);
    TestFileCommand(&state, Prog_CommandKind_Duplicate);
    Check(TestWaitCount(&state, 4) && !state.panel.error.length);
    // Gone on to another item before it is done, the user keeps it rather than having the copy picked.
    Prog_SelectRow(&state, TestEntryIndex(&state, S("a.txt")), 0);
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_Duplicate, 0, 1, 0);
    Prog_ProcessCommands(&state);
    Prog_SelectRow(&state, TestEntryIndex(&state, S("New folder")), 0);
    Check(TestWaitCount(&state, 5) && TestWaitDirectory(&state) && !state.panel.error.length);
    Check(state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("New folder")) && state.tab.selectedCount == 1);

    // Cut and Paste in another folder moves.
    Prog_SelectRow(&state, TestEntryIndex(&state, S("a.txt")), 0);
    TestRenameKey(&state, Key_X, KeyMod_Control);
    Check(TestClipboardCut && Prog__EntryCut(&state, &state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))]));
    // Copying something else over it leaves it undimmed, and cutting it again dims it.
    TestRenameKey(&state, Key_C, KeyMod_Control);
    Check(!Prog__EntryCut(&state, &state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))]));
    TestRenameKey(&state, Key_X, KeyMod_Control);
    Check(Prog__EntryCut(&state, &state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))]));
    TestBrowsingCommand(&state, Prog_CommandKind_SelectRow, TestEntryIndex(&state, S("New folder")));
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, TestEntryIndex(&state, S("New folder")), 2, 0);
    Prog_ProcessCommands(&state);
    Check(TestWaitDirectory(&state) && !state.tab.directory.count);
    TestFileCommand(&state, Prog_CommandKind_Paste);
    Check(!state.panel.error.length && TestEntryIndex(&state, S("a.txt")) != UINT64_MAX);
    Check(!TestHasFile(&arena, fixture, S("Commands"), S("a.txt")) && !state.files.cutPaths.header.count);
    // Into a folder with nothing to focus, what was pasted is selected, though the listing has put the keyboard on it by itself.
    Check(TestWaitCount(&state, 1) && TestWaitDirectory(&state) && state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))].selected);

    // Pasting where the name is taken asks first, and the answer is carried out: here the file is replaced. Windows leaves taken names to the shell's own question.
#if defined(__linux__)
    {
        String other = Prog_JoinPath(&arena, root, S("a.txt")), inside = Prog_JoinPath(&arena, Prog_JoinPath(&arena, root, S("New folder")), S("a.txt")), contents = {0};
        Check(!P_WriteFile(&arena, other, S("newer")).code);
        PlatformClipboardSetFiles(&other, 1, false);
        TestBrowsingCommand(&state, Prog_CommandKind_Paste, 0);
        u32 asked = TestAskingTransfer(&state);
        Check(asked != UINT32_MAX && StrIsEqual(StrFromCStr(state.files.transfers[asked].progress.conflictName), S("a.txt")));
        if (asked != UINT32_MAX) {
            ArenaClear(&state.frameArena);
            Prog_QueueCommand(&state, Prog_CommandKind_TransferAnswer, asked, 0, 0)->target = P_Conflict_Replace;
            Prog_ProcessCommands(&state);
            TestWaitTransfer(&state, asked);
        }
        Check(TestWaitCount(&state, 1) && P_ReadFile(&arena, inside, &contents) && StrIsEqual(contents, S("newer")));
        // A drop goes the same way, and Escape cancels the copy waiting on its question.
        Check(!P_WriteFile(&arena, other, S("newest")).code);
        ArrayStr dropped = {0};
        ArrayPush(&arena, dropped, other);
        P__KeepDroppedFiles(&dropped, state.tab.directory.path, false);
        ArenaClear(&state.frameArena);
        Prog_ProcessCommands(&state);
        asked = TestAskingTransfer(&state);
        Check(asked != UINT32_MAX);
        if (asked != UINT32_MAX) {
            TestRenameKey(&state, Key_Escape, 0);
            TestWaitTransfer(&state, asked);
        }
        Check(TestWaitCount(&state, 1) && P_ReadFile(&arena, inside, &contents) && StrIsEqual(contents, S("newer")) && !state.panel.error.length);
        P_CancelToken token = {0};
        Check(!P_DeleteItems(&arena, &other, 1, false, &token).code);
        // The refresh the folder's watch defers for the files that changed comes before the next steps.
        u64 settle = PlatformNowMicroseconds();
        while (PlatformNowMicroseconds() - settle < UINT64_C(2000) * P_WatchPause) P__TestPause();
        Prog_Tick(&state);
        Check(TestWaitDirectory(&state));
    }
#endif

    // Copy As Path puts the system's form of the path on the clipboard.
    Prog_SelectRow(&state, 0, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_CopyAsPath, 0);
    Check(StrIsEqual(TestClipboard, P_NativePath(&arena, Prog_JoinPath(&arena, Prog_JoinPath(&arena, root, S("New folder")), S("a.txt")))));
    // With nothing selected it copies the shown folder's path.
    for (u64 i = 0; i < state.tab.directory.count; ++i) state.tab.directory.entries[i].selected = false;
    state.tab.selectedCount = 0;
    TestBrowsingCommand(&state, Prog_CommandKind_CopyAsPath, 0);
    Check(StrIsEqual(TestClipboard, P_NativePath(&arena, state.tab.directory.path)));
    // The path menu's Copy Path copies the crumb it opened on, a folder above the shown one too; This PC has no path to copy.
    {
        u64 shownEnd = 0;
        String crumbs = Prog_CrumbsPath(&state, &shownEnd), parent = Prog_ParentPath(state.tab.directory.path);
        Check(StrIsEqual(Prog_CrumbTarget(&state, shownEnd), state.tab.directory.path) && StrIsEqual(Prog_CrumbTarget(&state, 0), Prog_ThisPC));
        TestBrowsingCommand(&state, Prog_CommandKind_PathCopy, parent.length);
        Check(crumbs.length && StrIsEqual(TestClipboard, P_NativePath(&arena, parent)));
        PlatformClipboardSetText(S("kept"));
        TestBrowsingCommand(&state, Prog_CommandKind_PathCopy, 0);
        Check(StrIsEqual(TestClipboard, S("kept")));
    }

    // Pasting with nothing selected or on the clipboard does nothing.
    PlatformClipboardSetText(S("not files"));
    TestBrowsingCommand(&state, Prog_CommandKind_Paste, 0);
    Check(!state.panel.error.length);

    // Shift+Delete deletes for good, only once Enter confirms; Escape keeps everything.
    String inside = Prog_JoinPath(&arena, root, S("New folder"));
    Check(!P_CreateItem(&arena, inside, S("Doomed"), true, &created).code);
    Check(!P_CreateItem(&arena, Prog_JoinPath(&arena, inside, S("Doomed")), S("content.txt"), false, &created).code);
    Check(TestWaitCount(&state, 2));
    Prog_SelectRow(&state, TestEntryIndex(&state, S("Doomed")), 0);
    TestRenameKey(&state, Key_Delete, KeyMod_Shift);
    Check(state.files.confirmingDelete && state.files.confirmCount == 1 && TestEndsWith(state.files.confirmPaths[0], S("/Doomed")));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.files.confirmingDelete && TestHasFile(&arena, fixture, S("Commands/New folder"), S("Doomed")));
    TestRenameKey(&state, Key_Delete, KeyMod_Shift);
    TestRenameKey(&state, Key_Enter, 0);
    Check(!state.files.confirmingDelete && TestWaitCount(&state, 1) && !state.panel.error.length);
    Check(!TestHasFile(&arena, fixture, S("Commands/New folder"), S("Doomed")) && TestHasFile(&arena, fixture, S("Commands/New folder"), S("a.txt")));

    // Ctrl+Space selects the focused item alone, without changing the rest; Ctrl+F6 copies the selection into the next panel's folder.
    state.options.newTab = Prog_NewTab_Current;
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_Up, 0);
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_ScrollSelectFirst, 0, 0, 0)->panel = state.panels[0].id;
    Prog_ProcessCommands(&state);
    Check(state.activePanel == 0 && TestEndsWith(state.tab.directory.path, S("/New folder")));
    for (u64 i = 0; i < state.tab.directory.count; ++i) state.tab.directory.entries[i].selected = false;
    state.tab.selectedCount = 0;
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleCursorSelection, 0);
    Check(state.tab.selectedCount == 1 && state.tab.directory.entries[state.tab.focusedRow].selected);
    TestBrowsingCommand(&state, Prog_CommandKind_SelectionCopyNextPanel, 0);
    for (u64 start = PlatformNowMicroseconds(); !TestHasFile(&arena, fixture, S("Commands"), S("a.txt")) && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(TestHasFile(&arena, fixture, S("Commands"), S("a.txt")) && TestHasFile(&arena, fixture, S("Commands/New folder"), S("a.txt")));
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleCursorSelection, 0);
    Check(state.tab.selectedCount == 0);

#if defined(__linux__)
    // Trash goes to a trash inside the fixture, never the real one.
    String data = Prog_JoinPath(&arena, root, S("data"));
    const char *previous = getenv("XDG_DATA_HOME");
    String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
    setenv("XDG_DATA_HOME", P__FilePathCString(&arena, data), 1);
    Prog_SelectRow(&state, TestEntryIndex(&state, S("a.txt")), 0);
    TestFileCommand(&state, Prog_CommandKind_Trash);
    Check(!state.panel.error.length && TestEntryIndex(&state, S("a.txt")) == UINT64_MAX && TestHasFile(&arena, fixture, S("Commands/data/Trash/files"), S("a.txt")));
    // Undo takes it back out of the trash, selected, and Redo sends it there again.
    TestBrowsingCommand(&state, Prog_CommandKind_Undo, 0);
    for (u64 start = PlatformNowMicroseconds(); TestEntryIndex(&state, S("a.txt")) == UINT64_MAX && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    Check(TestWaitDirectory(&state) && !state.panel.error.length && TestEntryIndex(&state, S("a.txt")) != UINT64_MAX && !TestHasFile(&arena, fixture, S("Commands/data/Trash/files"), S("a.txt")));
    Check(state.tab.directory.entries[TestEntryIndex(&state, S("a.txt"))].selected && state.files.redo.header.count == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_Redo, 0);
    for (u64 start = PlatformNowMicroseconds(); TestEntryIndex(&state, S("a.txt")) != UINT64_MAX && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    Check(TestEntryIndex(&state, S("a.txt")) == UINT64_MAX && TestHasFile(&arena, fixture, S("Commands/data/Trash/files"), S("a.txt")));
    // A new item undone goes to the trash, and Redo takes it back out, as Explorer's Redo makes it again, selected.
    String made = {0};
    Check(!P_CreateItem(&arena, state.tab.directory.path, S("Remade"), true, &made).code);
    String remade = Prog_JoinPath(&arena, state.tab.directory.path, made);
    Prog_PushUndo(&state, Prog_UndoKind_Create, NULL, &remade, 1);
    u64 steps = state.files.undo.header.count;
    TestBrowsingCommand(&state, Prog_CommandKind_Undo, 0);
    for (u64 start = PlatformNowMicroseconds(); P_PathExists(remade) && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    for (u64 start = PlatformNowMicroseconds(); !state.files.redo.header.count && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    Check(!P_PathExists(remade) && state.files.redo.header.count == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_Redo, 0);
    for (u64 start = PlatformNowMicroseconds(); !P_PathExists(remade) && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    for (u64 start = PlatformNowMicroseconds(); state.files.undo.header.count != steps && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    Check(P_PathExists(remade) && !state.panel.error.length && state.files.undo.header.count == steps && !state.files.redo.header.count);
    if (saved.length) setenv("XDG_DATA_HOME", P__FilePathCString(&arena, saved), 1);
    else unsetenv("XDG_DATA_HOME");

    // The listing has to show the folder Redo made again first: one listing bringing both it and New folder would be two items new at
    // once, which starts no rename.
    for (u64 start = PlatformNowMicroseconds(); TestEntryIndex(&state, Prog_EntryLeaf(remade)) == UINT64_MAX && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
    }
    Check(TestWaitDirectory(&state) && TestEntryIndex(&state, Prog_EntryLeaf(remade)) != UINT64_MAX);

    // The context menu's items run the same commands.
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_ContextMenuAt, UINT64_MAX, 1, 0);
    Prog_ProcessCommands(&state);
    // The background menu ends with New, whatever comes before it.
    u32 newMenu = state.menu.open ? state.menu.content.rootCount - 1 : 0;
    Check(state.menu.open && StrIsEqual(state.menu.content.items[newMenu].label, S("New")) && state.menu.content.items[newMenu].childCount == 2);
    if (state.menu.open) {
        u32 newFolder = state.menu.content.items[newMenu].firstChild;
        Check(state.menu.content.items[newFolder].action == P_MenuAction_NewFolder);
        ArenaClear(&state.frameArena);
        Prog_QueueCommand(&state, Prog_CommandKind_ContextMenuInvoke, newFolder, 1, 0);
        Prog_ProcessCommands(&state);
        for (u64 start = PlatformNowMicroseconds(); !state.panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5);) {
            Prog_Tick(&state);
            if (!state.panel.directoryJob) P__TestPause();
        }
        Check(TestWaitDirectory(&state) && !state.menu.open && state.files.renaming && TestEntryIndex(&state, S("New folder")) != UINT64_MAX);
        TestRenameKey(&state, Key_Escape, 0);
    }
#endif
finish:
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Commands"));
    ArenaRelease(&arena);
}

// In a tree, a new item goes into the unfolded folder in focus, and a change inside one shows by itself.
function void TestTreeFileCommands(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("TreeOps"), true, &created).code);
    String root = Prog_JoinPath(&arena, fixture->path, S("TreeOps"));
    Check(!P_CreateItem(&arena, root, S("Sub"), true, &created).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, root, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) goto finish;
    Check(TestWaitDirectory(&state));
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleTreeView, 0);
    Check(TestWaitDirectory(&state));
    Prog_TreeToggle(&state, S("Sub"));
    Check(TestWaitDirectory(&state) && state.panel.treeWatches.count == 1);
    Prog_SelectRow(&state, TestEntryIndex(&state, S("Sub")), 0);
    TestFileCommand(&state, Prog_CommandKind_CreateFolder);
    for (u64 start = PlatformNowMicroseconds(); TestEntryIndex(&state, S("Sub/New folder")) == UINT64_MAX && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
    }
    Check(TestHasFile(&arena, fixture, S("TreeOps/Sub"), S("New folder")) && !TestHasFile(&arena, fixture, S("TreeOps"), S("New folder")));
    Check(state.files.renaming && state.tab.focusedRow == TestEntryIndex(&state, S("Sub/New folder")));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!P_CreateItem(&arena, Prog_JoinPath(&arena, root, S("Sub")), S("outside.txt"), false, &created).code);
    for (u64 start = PlatformNowMicroseconds(); TestEntryIndex(&state, S("Sub/outside.txt")) == UINT64_MAX && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
    }
    Check(TestEntryIndex(&state, S("Sub/outside.txt")) != UINT64_MAX);
finish:
    Prog_Release(&state);
    Check(!state.panel.treeWatches.count);
    TestRemoveTree(&arena, fixture, S("TreeOps"));
    ArenaRelease(&arena);
}

function void TestRename(TestFileFixture *fixture)
{
    Arena arena = {0};
    Check(P_RenamePath(&arena, fixture->path, S("plain.txt"), S("file2.txt")).code);
    Check(P_RenamePath(&arena, fixture->path, S("plain.txt"), S("Folder2/plain.txt")).code);
    Check(P_RenamePath(&arena, fixture->path, S("plain.txt"), S("..")).code);
    Check(P_RenamePath(&arena, fixture->path, S("plain.txt"), (String){0}).code);
    Check(!P_RenamePath(&arena, fixture->path, S("plain.txt"), S("plain2.txt")).code);
    Check(!P_RenamePath(&arena, fixture->path, S("plain2.txt"), S("plain.txt")).code);
#if defined(_WIN32)
    // Names Explorer refuses are refused with why: a device's name, alone or with an extension, a character Windows keeps out, a dot or a space last, or too long.
    {
        String made = {0};
        Check(StrIndexStr(P_CreateItem(&arena, fixture->path, S("con"), true, &made).message, S("device"), SSF_None).exists && !made.length);
        Check(P_CreateItem(&arena, fixture->path, S("Lpt1.txt"), false, &made).code && P_CreateItem(&arena, fixture->path, S("a:b"), true, &made).code);
        Check(P_CreateItem(&arena, fixture->path, S("ends."), true, &made).code && P_CreateItem(&arena, fixture->path, S("ends "), true, &made).code);
        Check(P_NameError(&arena, S("NUL.log")).code && !P_NameError(&arena, S("plain.txt")).code);
        String longName = StrFormat(&arena, "%0256d", 0);
        Check(StrIndexStr(P_CreateItem(&arena, fixture->path, longName, true, &made).message, S("255"), SSF_None).exists);
        // Shell locations name their folders as Explorer's address bar takes them; the computer, the bin and the network by Lantern's own names.
        Check(TestEndsWith(P_ShellLocation(&arena, S("shell:Windows")), S("/Windows")) && P_ShellLocation(&arena, S("shell:Windows")).value[1] == ':');
        Check(StrIsEqual(P_ShellLocation(&arena, S("::{20D04FE0-3AEA-1069-A2D8-08002B30309D}")), S("This PC")));
        Check(StrIsEqual(P_ShellLocation(&arena, S("shell:RecycleBinFolder")), P_TrashFolder(&arena)));
        Check(!P_ShellLocation(&arena, S("shell:NoSuchFolderAnywhere")).length && !P_ShellLocation(&arena, S("C:/Windows")).length);
        // A name that only starts as a device's is fine.
        Check(!P_CreateItem(&arena, fixture->path, S("console"), true, &made).code);
        String console = Prog_JoinPath(&arena, fixture->path, made);
        Check(!P_DeleteItems(&arena, &console, 1, false, NULL).code);
    }
#endif
    // Where the system has permissions, the listing has them, and they can be set; Windows has none to set.
    {
        String plainPath = Prog_JoinPath(&arena, fixture->path, S("plain.txt"));
#if defined(_WIN32)
        Check(P_SetMode(&arena, plainPath, 0755).code);
#else
        Check(!P_SetMode(&arena, plainPath, 0755).code);
        P_DirectoryResult listed = P_EnumerateDirectory(&arena, fixture->path, NULL);
        u16 mode = 0;
        for (u64 i = 0; i < listed.files.header.count; ++i) if (StrIsEqual(listed.files.v[i].name, S("plain.txt"))) mode = listed.files.v[i].mode;
        Check(mode == 0755);
        Check(!P_SetMode(&arena, plainPath, 0644).code);
#endif
    }

    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) goto finish;
    Check(TestWaitDirectory(&state));
    u64 plain = TestEntryIndex(&state, S("plain.txt"));
    Check(plain != UINT64_MAX);
    if (plain == UINT64_MAX) goto finish;

    // Files start with the name before the extension selected; Escape keeps the old name.
    Prog_BeginRename(&state, plain);
    Check(state.files.renaming && state.files.rename.anchor == 0 && state.files.rename.cursor == 5);
    TestRenameType(&state, S("ż"));
    Check(StrIsEqual(Prog_EditText(&state.files.rename), S("ż.txt")) && state.files.rename.cursor == 2);
    TestRenameKey(&state, Key_Backspace, 0);
    TestRenameKey(&state, Key_End, KeyMod_Shift);
    Check(StrIsEqual(Prog_EditText(&state.files.rename), S(".txt")) && state.files.rename.anchor == 0 && state.files.rename.cursor == 4);
    TestRenameKey(&state, Key_Left, 0);
    TestRenameKey(&state, Key_Right, 0);
    TestRenameKey(&state, Key_Left, KeyMod_Shift);
    TestRenameKey(&state, Key_Delete, 0);
    Check(StrIsEqual(Prog_EditText(&state.files.rename), S("txt")));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.files.renaming && TestEntryIndex(&state, S("plain.txt")) != UINT64_MAX);
    // A name of spaces alone, with a separator, or of dots alone is refused before it reaches the system; spaces around a name are its own.
    Check(Prog_NameProblem(S(" ")).length && Prog_NameProblem(S("   ")).length && Prog_NameProblem(S("a/b")).length && Prog_NameProblem(S("..")).length);
    Check(!Prog_NameProblem(S(" a ")).length && !Prog_NameProblem(S("...")).length && !Prog_NameProblem(S("a.txt")).length);
    // The mouse's back button cancels it too, on its way back, which with no folder before goes up.
    Prog_BeginRename(&state, TestEntryIndex(&state, S("plain.txt")));
    TestRenameType(&state, S("gone"));
    String renamedIn = StrCopy(&arena, state.tab.directory.path);
    TestRenameKey(&state, Key_MouseX1, 0);
    Check(!state.files.renaming && TestWaitDirectory(&state) && !StrIsEqual(state.tab.directory.path, renamedIn));
    TestBrowsingCommand(&state, Prog_CommandKind_Forward, 0);
    Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, renamedIn));
    Check(TestEntryIndex(&state, S("plain.txt")) != UINT64_MAX && TestEntryIndex(&state, S("gone.txt")) == UINT64_MAX);

    // Enter renames on a job, then the new name is selected.
    Prog_BeginRename(&state, TestEntryIndex(&state, S("plain.txt")));
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameType(&state, S("moved.txt"));
    TestRenameKey(&state, Key_Enter, 0);
    Check(!state.files.renaming);
    u64 start = PlatformNowMicroseconds();
    while (!state.panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
        Prog_Tick(&state);
        if (!state.panel.directoryJob) P__TestPause();
    }
    Check(TestWaitDirectory(&state) && !state.panel.error.length);
    u64 moved = TestEntryIndex(&state, S("moved.txt"));
    Check(moved != UINT64_MAX && TestEntryIndex(&state, S("plain.txt")) == UINT64_MAX);
    Check(moved != UINT64_MAX && state.tab.directory.entries[moved].selected && state.tab.selectedCount == 1 && state.tab.focusedRow == moved);
    Check(!P_RenamePath(&arena, fixture->path, S("moved.txt"), S("plain.txt")).code);
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);

    // An incremental ID, over the selected part, is the smallest number no other item's name has; Tab leaves a name unchanged and goes on to the next item.
    plain = TestEntryIndex(&state, S("plain.txt"));
    Prog_BeginRename(&state, plain);
    TestBrowsingCommand(&state, Prog_CommandKind_RenameInsertIncrementalID, 0);
    Check(state.files.renaming && StrIsEqual(Prog_EditText(&state.files.rename), S("1.txt")));
    TestRenameKey(&state, Key_Escape, 0);
    Prog_BeginRename(&state, plain);
    u64 position = Prog_ViewPosition(&state, plain);
    TestRenameKey(&state, Key_Tab, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    String next = position + 1 < state.tab.viewCount ? state.tab.directory.entries[state.tab.view[position + 1]].file.name : (String){0};
    Check(next.length ? state.files.renaming && StrIsEqual(StrMake((const char *)state.files.renameFrom, state.files.renameFromLength), next) : !state.files.renaming);
    TestRenameKey(&state, Key_Escape, 0);

    // The one item a shell command adds is selected, as an archiver's new archive is, and goes into rename after one of New's.
    Check(P__TestWriteFile(fixture, S("archived.zip"), 1, false));
    state.panel.renameCreatedUntil = PlatformNowMicroseconds() + Millions(5);
    state.panel.createdRenames = false;
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(!state.files.renaming && state.tab.selectedCount == 1 && state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("archived.zip")));
    Check(P__TestRemovePath(fixture, S("archived.zip"), false));
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(P__TestWriteFile(fixture, S("created.txt"), 1, false));
    state.panel.renameCreatedUntil = PlatformNowMicroseconds() + Millions(5);
    state.panel.createdRenames = true;
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(state.files.renaming && StrIsEqual(Prog_EditText(&state.files.rename), S("created.txt")) && state.files.rename.cursor == 7);
    Check(state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("created.txt")));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.files.renaming && !state.panel.renameCreatedUntil);
    {
        Prog_TextEdit edit = {0};
        u8 wide[2000];
        for (u32 i = 0; i < sizeof(wide); i += 2) { wide[i] = 0xC5; wide[i + 1] = 0xBC; }
        PlatformClipboardSetText(StrMake((const char *)wide, sizeof(wide)));
        Prog_EditPaste(&edit);
        Check(edit.length == 1022 && edit.text[edit.length - 2] == 0xC5);
    }
    Check(P__TestRemovePath(fixture, S("created.txt"), false));
finish:
    Prog_Release(&state);
    ArenaRelease(&arena);
}

// A move is recorded, and undoing it brings the item back under its own name.
function void TestUndo(TestFileFixture *fixture)
{
    Arena arena = {0};
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("UndoTarget"), true, &created).code);
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.txt"));
    Prog_TransferPaths(&state, &plain, 1, Prog_JoinPath(&arena, fixture->path, S("UndoTarget")), true);
    u64 start = PlatformNowMicroseconds();
    while (!state.files.undo.header.count && PlatformNowMicroseconds() - start < Millions(5)) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(state.files.undo.header.count == 1 && state.files.undo.v[0].kind == Prog_UndoKind_Move && TestHasFile(&arena, fixture, S("UndoTarget"), S("plain.txt")));
    Prog_UndoLast(&state);
    Check(state.files.undo.header.count == 0);
    start = PlatformNowMicroseconds();
    while (!TestHasFile(&arena, fixture, S(""), S("plain.txt")) && PlatformNowMicroseconds() - start < Millions(5)) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(TestHasFile(&arena, fixture, S(""), S("plain.txt")) && !TestHasFile(&arena, fixture, S("UndoTarget"), S("plain.txt")));
    Prog_UndoLast(&state);
    Check(state.notices.count && StrIsEqual(StrMake((const char *)state.notices.v[state.notices.count - 1].title, state.notices.v[state.notices.count - 1].titleLength), S("Nothing to undo")));
    // Redo moves it again, which Undo can then reverse once more.
    for (start = PlatformNowMicroseconds(); !state.files.redo.header.count && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(state.files.redo.header.count == 1);
    Prog_RedoLast(&state);
    for (start = PlatformNowMicroseconds(); !state.files.undo.header.count && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(state.files.undo.header.count == 1 && !state.files.redo.header.count && TestHasFile(&arena, fixture, S("UndoTarget"), S("plain.txt")));
    Prog_UndoLast(&state);
    for (start = PlatformNowMicroseconds(); !TestHasFile(&arena, fixture, S(""), S("plain.txt")) && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        P__TestPause();
    }
    Check(TestHasFile(&arena, fixture, S(""), S("plain.txt")));
    Prog_UndoLast(&state);
    Check(state.notices.count && StrIsEqual(StrMake((const char *)state.notices.v[state.notices.count - 1].title, state.notices.v[state.notices.count - 1].titleLength), S("Nothing to undo")));
    Check(TestWaitDirectory(&state));
    Prog_Release(&state);
    Check(P__TestRemovePath(fixture, S("UndoTarget"), true));
    ArenaRelease(&arena);
}

// Copy As Path (Smart) quotes only the paths a command line would split; Quick Commands lists the starred commands alone; Paste Shortcut's
// links are numbered when their names are taken.
function void TestPasteLinkAndQuick(TestFileFixture *fixture)
{
    Arena arena = {0};
    String paths[] = { S("C:/plain/file.txt"), S("C:/with space/a.txt"), S("C:/x&y") };
    String quoted = Prog_QuotedPaths(&arena, paths, CArrayCount(paths));
    Check(StrIsEqual(quoted, StrFormat(&arena, "%S\n\"%S\"\n\"%S\"", P_NativePath(&arena, paths[0]), P_NativePath(&arena, paths[1]), P_NativePath(&arena, paths[2]))));
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    String quick[] = { S("Refresh"), S("TabNew") };
    Prog_SetList(&state.palette.quickArena, &state.palette.quickCommands, quick, CArrayCount(quick));
    state.palette.quick = true;
    Prog_PaletteRow rows[Prog_MaxPaletteRows];
    u32 count = Prog_PaletteMatches(&state, rows);
    Check(count == 2 && rows[0].kind == Prog_CommandKind_Refresh && rows[1].kind == Prog_CommandKind_TabNew);
    // A command whose label is what is typed comes first, however far apart the letters lie in its description.
    state.palette.quick = false;
    Prog_EditReplace(&state.palette.text, (const u8 *)"hide ui", 7);
    count = Prog_PaletteMatches(&state, rows);
    Check(count && rows[0].kind == Prog_CommandKind_ToggleHideUI);
    state.palette.text = (Prog_TextEdit){0};
    String target = Prog_JoinPath(&arena, fixture->path, S("Folder10")), first = {0}, second = {0};
    Check(!P_CreateLink(&arena, fixture->path, target, &first).code && !P_CreateLink(&arena, fixture->path, target, &second).code);
    Check(first.length && second.length && !StrIsEqual(first, second));
    Check(P_PathExists(Prog_JoinPath(&arena, fixture->path, first)) && P_PathExists(Prog_JoinPath(&arena, fixture->path, second)));
    P_DeleteItems(&arena, (String[]){ Prog_JoinPath(&arena, fixture->path, first), Prog_JoinPath(&arena, fixture->path, second) }, 2, false, NULL);
    Prog_Release(&state);
    ArenaRelease(&arena);
}

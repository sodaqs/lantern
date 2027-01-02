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

// A program or a script takes the files dropped on it on Windows, whatever its name's case; a folder named so, or a document, does not.
function void TestRunsDropped(void)
{
    Prog_Entry program = { .file = { .name = S("Setup.EXE"), .kind = P_FileKind_File } }, notes = { .file = { .name = S("notes.txt"), .kind = P_FileKind_File } };
    Prog_Entry named = { .file = { .name = S("tools.cmd"), .kind = P_FileKind_Directory } };
#if defined(_WIN32)
    Check(Prog_RunsDropped(&program) && !Prog_RunsDropped(&notes) && !Prog_RunsDropped(&named));
#else
    Check(!Prog_RunsDropped(&program) && !Prog_RunsDropped(&notes) && !Prog_RunsDropped(&named));
#endif
}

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

// Archives listed, opened as folders, taken out of, added to and made.
function void TestArchives(TestFileFixture *fixture)
{
    Arena arena = {0};
    // A file that is no archive, and one that is added to archives further on.
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.bin"));
    Check(!P_WriteFile(&arena, plain, S("\x01\x02")).code);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, fixture->path, S("pixel.png")), S("p")).code);
    // An archive lists its folders and files with their paths inside it; one made by Python's zipfile, a folder "docs" holding "a.txt".
    local_persist const char zipped[] = "\x50\x4b\x03\x04\x14\x00\x00\x00\x00\x00\x9a\x0d\x50\x5d\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x05\x00\x00\x00\x64\x6f\x63\x73\x2f\x50\x4b\x03\x04\x14\x00\x00\x00\x00\x00\x9a\x0d\x50\x5d\xac\x2a\x93\xd8\x02\x00\x00\x00\x02\x00\x00\x00\x0a\x00\x00\x00\x64\x6f\x63\x73\x2f\x61\x2e\x74\x78\x74\x68\x69\x50\x4b\x01\x02\x14\x00\x14\x00\x00\x00\x00\x00\x9a\x0d\x50\x5d\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x05\x00\x00\x00\x00\x00\x00\x00\x00\x00\x10\x00\xfd\x41\x00\x00\x00\x00\x64\x6f\x63\x73\x2f\x50\x4b\x01\x02\x14\x00\x14\x00\x00\x00\x00\x00\x9a\x0d\x50\x5d\xac\x2a\x93\xd8\x02\x00\x00\x00\x02\x00\x00\x00\x0a\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x80\x01\x23\x00\x00\x00\x64\x6f\x63\x73\x2f\x61\x2e\x74\x78\x74\x50\x4b\x05\x06\x00\x00\x00\x00\x02\x00\x02\x00\x6b\x00\x00\x00\x4d\x00\x00\x00\x00\x00";
    String archive = Prog_JoinPath(&arena, fixture->path, S("pack.zip"));
    Check(!P_WriteFile(&arena, archive, StrMake(zipped, sizeof(zipped) - 1)).code);
    P_FileArray items = {0};
    Check(P_ListArchive(&arena, archive, 100, NULL, &items));
    b32 sawFolder = false, sawFile = false;
    for (u64 i = 0; i < items.header.count; ++i) {
        sawFolder |= items.v[i].kind == P_FileKind_Directory && StrIsEqual(items.v[i].name, S("docs"));
        sawFile |= items.v[i].kind == P_FileKind_File && StrIsEqual(items.v[i].name, S("docs/a.txt")) && items.v[i].size == 2;
    }
    Check(sawFolder && sawFile);
    String listing = Prog_ArchiveListing(&arena, &items, false);
    Check(StrIsEqual(StrFromTo(listing, 0, 23), S("1 folder, 1 file, 2 B\n\n")) && TestEndsWith(listing, S("       2 B  docs/a.txt\n")));
    // The inspector sums it up over its list; folders only in the paths of files count too.
    P_DirectoryTotals totals = Prog_ArchiveTotals(&items);
    Check(totals.folders == 1 && totals.files == 1 && totals.bytes == 2 && totals.complete);
    Check(StrIsEqual(Prog_ArchiveSummary(&arena, totals, 1), S("1 folder, 1 file, 2 B, packed to 1 B (50% smaller)")));
    P_FileArray implied = {0};
    ArrayPush(&arena, implied, ((P_File){ .name = S("a/b/c.txt"), .size = 10, .kind = P_FileKind_File }));
    ArrayPush(&arena, implied, ((P_File){ .name = S("a/d.txt"), .size = 10, .kind = P_FileKind_File }));
    totals = Prog_ArchiveTotals(&implied);
    Check(totals.folders == 2 && totals.files == 2 && totals.bytes == 20);
    Check(StrIsEqual(Prog_ArchiveSummary(&arena, totals, 30), S("2 folders, 2 files, 20 B, packed to 30 B (no smaller)")));
    totals.complete = false;
    Check(StrIsEqual(Prog_ArchiveSummary(&arena, totals, 30), S("Over 4 items, packed to 30 B")));
    Check(!P_ListArchive(&arena, plain, 100, NULL, &items) && !items.header.count);
    // The archive opens as a folder: a level of it at a time, files taken out of it, a copy to open or preview, and files added to it.
    {
        P_DirectoryResult top = P_EnumerateArchive(&arena, archive, (String){0}, NULL), docs = P_EnumerateArchive(&arena, archive, S("docs"), NULL);
        Check(!top.errorCode && top.files.header.count == 1 && StrIsEqual(top.files.v[0].name, S("docs")) && top.files.v[0].kind == P_FileKind_Directory);
        Check(!docs.errorCode && docs.files.header.count == 1 && StrIsEqual(docs.files.v[0].name, S("a.txt")) && docs.files.v[0].size == 2);
        String within = {0}, inside = {0}, folder = Prog_JoinPath(&arena, archive, S("docs"));
        Check(Prog_ArchiveSplit(folder, &within, &inside) && StrIsEqual(within, archive) && StrIsEqual(inside, S("docs")));
        Check(Prog_InArchive(archive, &within, &inside) && !inside.length && !Prog_ArchiveSplit(fixture->path, &within, &inside));
        String out = {0}, name = S("a.txt"), contents = {0};
        Check(!P_CreateItem(&arena, fixture->path, S("Out"), true, &out).code);
        out = Prog_JoinPath(&arena, fixture->path, S("Out"));
        Check(!P_ExtractArchive(&arena, archive, S("docs"), &name, 1, out, NULL, NULL).code);
        Check(P_ReadFile(&arena, Prog_JoinPath(&arena, out, S("a.txt")), &contents) && StrIsEqual(contents, S("hi")));
        // A file already named as an extracted file's would be while it is written is left as it is.
        {
            String again = {0};
            Check(!P_CreateItem(&arena, fixture->path, S("OutPart"), true, &again).code);
            again = Prog_JoinPath(&arena, fixture->path, S("OutPart"));
            String hidden = Prog_JoinPath(&arena, again, S(".a.txt.part")), beside = Prog_JoinPath(&arena, again, S("a.txt.part"));
            Check(!P_WriteFile(&arena, hidden, S("keep")).code && !P_WriteFile(&arena, beside, S("keep")).code);
            Check(!P_ExtractArchive(&arena, archive, S("docs"), &name, 1, again, NULL, NULL).code);
            Check(P_ReadFile(&arena, Prog_JoinPath(&arena, again, S("a.txt")), &contents) && StrIsEqual(contents, S("hi")));
            Check(P_ReadFile(&arena, hidden, &contents) && StrIsEqual(contents, S("keep")) && P_ReadFile(&arena, beside, &contents) && StrIsEqual(contents, S("keep")));
            Check(P__TestRemovePath(fixture, S("OutPart/a.txt"), false) && P__TestRemovePath(fixture, S("OutPart/.a.txt.part"), false));
            Check(P__TestRemovePath(fixture, S("OutPart/a.txt.part"), false));
#if !defined(_WIN32)
            // One left by an extraction cut short, which no run holds and none has written to for a minute, goes rather than another being
            // made beside it; one an extraction under way holds stays.
            String stale = Prog_JoinPath(&arena, again, S(".a.txt.lantern.part"));
            Check(!P_WriteFile(&arena, stale, S("stale")).code);
            // One no run holds but made a moment ago is left to its maker to lock, and the extraction goes under the next name.
            Check(!P_ExtractArchive(&arena, archive, S("docs"), &name, 1, again, NULL, NULL).code && P_PathExists(stale));
            Check(P__TestRemovePath(fixture, S("OutPart/a.txt"), false));
            P__stalePartSeconds = -1;
            i32 holder = open(P__FilePathCString(&arena, stale), O_RDONLY | O_CLOEXEC);
            Check(holder >= 0 && flock(holder, LOCK_EX) == 0);
            Check(!P_ExtractArchive(&arena, archive, S("docs"), &name, 1, again, NULL, NULL).code && P_PathExists(stale));
            Check(P__TestRemovePath(fixture, S("OutPart/a.txt"), false));
            close(holder);
            Check(!P_ExtractArchive(&arena, archive, S("docs"), &name, 1, again, NULL, NULL).code);
            Check(!P_PathExists(stale) && P_EnumerateDirectory(&arena, again, NULL).files.header.count == 1);
            P__stalePartSeconds = 60;
            Check(P__TestRemovePath(fixture, S("OutPart/a.txt"), false));
#endif
            Check(P__TestRemovePath(fixture, S("OutPart"), true));
        }
        // An archive holding a file under the name another of its files is written under comes out whole, the one out first not taken for one left behind.
        {
            String from = {0}, into = {0};
            Check(!P_CreateItem(&arena, fixture->path, S("PartFrom"), true, &from).code && !P_CreateItem(&arena, fixture->path, S("PartInto"), true, &into).code);
            from = Prog_JoinPath(&arena, fixture->path, S("PartFrom")), into = Prog_JoinPath(&arena, fixture->path, S("PartInto"));
            String names[2] = { S(".a.txt.lantern.part"), S("a.txt") }, files[2] = { Prog_JoinPath(&arena, from, names[0]), Prog_JoinPath(&arena, from, names[1]) };
            String packed = Prog_JoinPath(&arena, fixture->path, S("parts.zip"));
            Check(!P_WriteFile(&arena, files[0], S("part")).code && !P_WriteFile(&arena, files[1], S("hi")).code);
            Check(!P_AddToArchive(&arena, packed, (String){0}, files, 2, 1, NULL, NULL).code);
#if !defined(_WIN32)
            P__stalePartSeconds = -1;
#endif
            Check(!P_ExtractArchive(&arena, packed, (String){0}, names, 2, into, NULL, NULL).code);
#if !defined(_WIN32)
            P__stalePartSeconds = 60;
#endif
            Check(P_ReadFile(&arena, Prog_JoinPath(&arena, into, names[0]), &contents) && StrIsEqual(contents, S("part")));
            Check(P_ReadFile(&arena, Prog_JoinPath(&arena, into, names[1]), &contents) && StrIsEqual(contents, S("hi")));
            Check(P__TestRemovePath(fixture, S("PartFrom/.a.txt.lantern.part"), false) && P__TestRemovePath(fixture, S("PartFrom/a.txt"), false) && P__TestRemovePath(fixture, S("PartFrom"), true));
            Check(P__TestRemovePath(fixture, S("PartInto/.a.txt.lantern.part"), false) && P__TestRemovePath(fixture, S("PartInto/a.txt"), false) && P__TestRemovePath(fixture, S("PartInto"), true));
            Check(P__TestRemovePath(fixture, S("parts.zip"), false));
        }
#if defined(_WIN32)
        // A drag of the archive's items, which the shell drops, is kept by the names they take where they land, to select them there.
        {
            P__EnsureCom();
            IShellFolder *shell = P__ShellFolder(folder);
            IDataObject *data = NULL;
            Check(shell && P__ShellChildren(shell, folder, &name, 1, &P__IID_IDataObject, (void **)&data));
            if (data) {
                P__drop.bound = out;
                P__DropKeepNames(data);
                String landedIn = {0};
                ArrayStr landed = P_TakeShellDropped(&arena, &landedIn);
                Check(landed.header.count == 1 && StrIsEqual(landed.v[0], S("a.txt")) && StrIsEqual(landedIn, out));
                data->lpVtbl->Release(data);
                P__drop.bound = (String){0};
            }
            if (shell) shell->lpVtbl->Release(shell);
        }
#endif
        String copy = Prog_ArchiveCopy(&arena, Prog_JoinPath(&arena, folder, S("a.txt")), NULL, NULL);
        Check(copy.length && P_ReadFile(&arena, copy, &contents) && StrIsEqual(contents, S("hi")));
        String note = Prog_JoinPath(&arena, out, S("note.txt"));
        Check(!P_WriteFile(&arena, note, S("new")).code);
        Check(!P_AddToArchive(&arena, archive, S("docs"), &note, 1, 9, NULL, NULL).code);
        docs = P_EnumerateArchive(&arena, archive, S("docs"), NULL);
        Check(docs.files.header.count == 2 && P_EnumerateArchive(&arena, archive, (String){0}, NULL).files.header.count == 1);
        // The program lists the folder from the archive, and a transfer out of it takes the file out.
        Prog_State listed = {0};
        Check(Prog_Init(&listed, folder, NULL, NULL) && listed.queues[Prog_Queue_Quick].initialized);
        Check(TestWaitDirectory(&listed) && listed.tab.directory.archive && listed.tab.directory.count == 2 && !listed.tab.directory.error.code);
        Prog_Release(&listed);
        // A name the system's code page has no letters for goes in as it is.
        String unicode = Prog_JoinPath(&arena, out, S("ünï 日本.txt"));
        Check(!P_WriteFile(&arena, unicode, S("u")).code && !P_AddToArchive(&arena, archive, (String){0}, &unicode, 1, 9, NULL, NULL).code);
        top = P_EnumerateArchive(&arena, archive, (String){0}, NULL);
        Check(top.files.header.count == 2 && (StrIsEqual(top.files.v[0].name, S("ünï 日本.txt")) || StrIsEqual(top.files.v[1].name, S("ünï 日本.txt"))));
#if !defined(_WIN32)
        // A Linux name that is not UTF-8 goes in with each byte that starts no character as %XX.
        String latin = Prog_JoinPath(&arena, out, S("caf\xe9.txt")), latinArchive = Prog_JoinPath(&arena, out, S("latin.zip"));
        Check(!P_WriteFile(&arena, latin, S("l")).code && !P_AddToArchive(&arena, latinArchive, (String){0}, &latin, 1, 9, NULL, NULL).code);
        P_DirectoryResult latinTop = P_EnumerateArchive(&arena, latinArchive, (String){0}, NULL);
        Check(latinTop.files.header.count == 1 && StrIsEqual(latinTop.files.v[0].name, S("caf%E9.txt")));
        Check(P__TestRemovePath(fixture, S("Out/caf\xe9.txt"), false) && P__TestRemovePath(fixture, S("Out/latin.zip"), false));
#endif
        // An add counts its progress, and a cancelled one leaves the archive as it was, with nothing beside it.
        P_Progress counted = {0};
        String more = Prog_JoinPath(&arena, out, S("more.txt"));
        Check(!P_WriteFile(&arena, more, S("more")).code && !P_AddToArchive(&arena, archive, (String){0}, &more, 1, 9, &counted, NULL).code);
        Check(atomic_load(&counted.doneItems) == 1 && atomic_load(&counted.totalBytes) > 4 && atomic_load(&counted.doneBytes) >= 4);
        P_CancelToken stop = {0};
        P_RequestCancel(&stop);
        Check(P_AddToArchive(&arena, archive, (String){0}, &note, 1, 9, NULL, &stop).code && P_EnumerateArchive(&arena, archive, (String){0}, NULL).files.header.count == 3);
        Check(!P_PathExists(Prog_JoinPath(&arena, fixture->path, S(".pack.zip.part"))));
        String moved = {0}, from = Prog_JoinPath(&arena, folder, S("note.txt"));
        Check(!P_CreateItem(&arena, fixture->path, S("Out2"), true, &moved).code);
        Prog_TransferInput transfer = { .paths = &from, .pathCount = 1, .path = Prog_JoinPath(&arena, fixture->path, S("Out2")) };
        ArrayStr placed = {0};
        Check(!Prog_RunTransfer(&arena, &transfer, &placed, NULL).code);
        Check(P_ReadFile(&arena, Prog_JoinPath(&arena, transfer.path, S("note.txt")), &contents) && StrIsEqual(contents, S("new")));
        // What it took out is where it was placed, which is selected afterwards.
        Check(placed.header.count == 1 && StrIsEqual(placed.v[0], Prog_JoinPath(&arena, transfer.path, S("note.txt"))));
        // An archive inside another lists, previews and copies out from its copy taken out, but takes nothing in; a folder named as an
        // archive is a folder.
        {
            String deep = Prog_JoinPath(&arena, transfer.path, S("deep.txt")), inner = Prog_JoinPath(&arena, transfer.path, S("inner.zip"));
            String outer = Prog_JoinPath(&arena, transfer.path, S("outer.zip"));
            Check(!P_WriteFile(&arena, deep, S("deep")).code && !P_AddToArchive(&arena, inner, S("docs"), &deep, 1, 9, NULL, NULL).code);
            Check(!P_AddToArchive(&arena, outer, S("box"), &inner, 1, 9, NULL, NULL).code && !P_AddToArchive(&arena, outer, S("odd.zip"), &deep, 1, 9, NULL, NULL).code);
            String docs = StrFormat(&arena, "%S/box/inner.zip/docs", outer), resolvedArchive = {0}, resolvedInner = {0};
            Check(Prog_ArchiveNested(docs) && !Prog_ArchiveNested(StrFormat(&arena, "%S/box", outer)));
            Check(Prog_ResolveArchive(&arena, docs, &resolvedArchive, &resolvedInner, NULL) && StrIsEqual(resolvedInner, S("docs")) && TestEndsWith(resolvedArchive, S("/inner.zip")));
            Check(!StrIsEqual(resolvedArchive, outer) && P_EnumerateArchive(&arena, resolvedArchive, resolvedInner, NULL).files.header.count == 1);
            String shown = Prog_ArchiveCopy(&arena, StrFormat(&arena, "%S/deep.txt", docs), NULL, NULL);
            Check(shown.length && P_ReadFile(&arena, shown, &contents) && StrIsEqual(contents, S("deep")));
            String odd = StrFormat(&arena, "%S/odd.zip", outer);
            Check(Prog_ResolveArchive(&arena, odd, &resolvedArchive, &resolvedInner, NULL) && StrIsEqual(resolvedArchive, outer) && StrIsEqual(resolvedInner, S("odd.zip")));
            String nested = StrFormat(&arena, "%S/deep.txt", docs);
            Prog_TransferInput out3 = { .paths = &nested, .pathCount = 1, .path = Prog_JoinPath(&arena, fixture->path, S("Out2/Taken")) };
            String made = {0};
            Check(!P_CreateItem(&arena, transfer.path, S("Taken"), true, &made).code);
            ArrayStr took = {0};
            Check(!Prog_RunTransfer(&arena, &out3, &took, NULL).code && P_ReadFile(&arena, Prog_JoinPath(&arena, out3.path, S("deep.txt")), &contents) && StrIsEqual(contents, S("deep")));
            Prog_TransferInput in = { .paths = &deep, .pathCount = 1, .path = docs };
            Check(Prog_RunTransfer(&arena, &in, &took, NULL).code);
            Check(P__TestRemovePath(fixture, S("Out2/Taken/deep.txt"), false) && P__TestRemovePath(fixture, S("Out2/Taken"), true));
            Check(P__TestRemovePath(fixture, S("Out2/outer.zip"), false) && P__TestRemovePath(fixture, S("Out2/inner.zip"), false) && P__TestRemovePath(fixture, S("Out2/deep.txt"), false));
        }
        // Packing makes a new archive beside the items, and taking it out into a folder of its own puts its items there.
        {
            String packed[2] = { Prog_JoinPath(&arena, out, S("a.txt")), Prog_JoinPath(&arena, out, S("note.txt")) };
            Prog_TransferInput pack = { .op = Prog_TransferOp_Pack, .paths = packed, .pathCount = 2, .path = transfer.path, .name = S("pack2.zip") };
            ArrayStr made = {0};
            Check(!Prog_RunTransfer(&arena, &pack, &made, NULL).code && made.header.count == 1);
            String archive2 = made.header.count ? made.v[0] : (String){0};
            Check(P_EnumerateArchive(&arena, archive2, (String){0}, NULL).files.header.count == 2);
            Prog_TransferInput unpack = { .op = Prog_TransferOp_ExtractToFolder, .paths = &archive2, .pathCount = 1, .path = transfer.path, .name = S("pack2") };
            ArrayStr taken = {0};
            Check(!Prog_RunTransfer(&arena, &unpack, &taken, NULL).code && taken.header.count == 1);
            Check(taken.header.count && P_ReadFile(&arena, Prog_JoinPath(&arena, taken.v[0], S("note.txt")), &contents) && StrIsEqual(contents, S("new")));
            Check(Prog_NameStem(S("box.tar.gz")).length == 3 && StrIsEqual(Prog_NameStem(S("notes.txt")), S("notes")) && StrIsEqual(Prog_NameStem(S("README")), S("README")));
            Check(P__TestRemovePath(fixture, S("Out2/pack2/a.txt"), false) && P__TestRemovePath(fixture, S("Out2/pack2/note.txt"), false) && P__TestRemovePath(fixture, S("Out2/pack2"), true));
            Check(P__TestRemovePath(fixture, S("Out2/pack2.zip"), false));
            // Level 0 stores; 9 squeezes a text that repeats into far less.
            StrBuilder repeated = {0};
            for (u32 i = 0; i < 4000; ++i) StrBuildStr(&arena, &repeated, S("hello "));
            String text = Prog_JoinPath(&arena, transfer.path, S("text.txt")), stored = {0}, squeezed = {0};
            Check(!P_WriteFile(&arena, text, repeated.buffer).code);
            Prog_TransferInput loose = { .op = Prog_TransferOp_Pack, .archiveLevel = 0, .paths = &text, .pathCount = 1, .path = transfer.path, .name = S("stored.zip") };
            Prog_TransferInput tight = loose;
            tight.archiveLevel = 9, tight.name = S("squeezed.zip");
            ArrayStr unused = {0};
            Check(!Prog_RunTransfer(&arena, &loose, &unused, NULL).code && !Prog_RunTransfer(&arena, &tight, &unused, NULL).code);
            Check(P_ReadFile(&arena, Prog_JoinPath(&arena, transfer.path, S("stored.zip")), &stored) && P_ReadFile(&arena, Prog_JoinPath(&arena, transfer.path, S("squeezed.zip")), &squeezed));
            Check(stored.length > repeated.buffer.length && squeezed.length * 10 < stored.length);
            Check(P__TestRemovePath(fixture, S("Out2/text.txt"), false) && P__TestRemovePath(fixture, S("Out2/stored.zip"), false) && P__TestRemovePath(fixture, S("Out2/squeezed.zip"), false));
        }
        Check(P__TestRemovePath(fixture, S("Out/a.txt"), false) && P__TestRemovePath(fixture, S("Out/note.txt"), false) && P__TestRemovePath(fixture, S("Out/ünï 日本.txt"), false) && P__TestRemovePath(fixture, S("Out/more.txt"), false) &&
              P__TestRemovePath(fixture, S("Out"), true));
        Check(P__TestRemovePath(fixture, S("Out2/note.txt"), false) && P__TestRemovePath(fixture, S("Out2"), true));
        // A tar.gz rewritten to add a file stays a gzipped tar, as tar itself reads it back.
        String output = {0}, tarred = Prog_JoinPath(&arena, fixture->path, S("box.tar.gz"));
        const String make[] = { S("tar"), S("-czf"), S("box.tar.gz"), S("inside-tar.txt") };
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, fixture->path, S("inside-tar.txt")), S("t")).code);
        Check(P_RunCommand(&arena, fixture->path, make, CArrayCount(make), 10000, &output, false));
        String added = Prog_JoinPath(&arena, fixture->path, S("pixel.png"));
        Check(!P_AddToArchive(&arena, tarred, (String){0}, &added, 1, 9, NULL, NULL).code);
        const String list[] = { S("tar"), S("-tzf"), S("box.tar.gz") };
        Check(P_RunCommand(&arena, fixture->path, list, CArrayCount(list), 10000, &output, false) && StrIndexStr(output, S("inside-tar.txt"), SSF_None).exists &&
              StrIndexStr(output, S("pixel.png"), SSF_None).exists);
        Check(P_ArchiveWritable(tarred) && P_ArchiveWritable(S("a.7z")) && !P_ArchiveWritable(S("a.rar")) && !P_ArchiveWritable(S("a.cab")));
#if defined(_WIN32)
        // Windows' tar makes a 7z too, which then takes a file as well.
        String sevened = Prog_JoinPath(&arena, fixture->path, S("box.7z"));
        const String pack[] = { S("tar"), S("-a"), S("-cf"), S("box.7z"), S("inside-tar.txt") };
        Check(P_RunCommand(&arena, fixture->path, pack, CArrayCount(pack), 10000, &output, false));
        Check(!P_AddToArchive(&arena, sevened, (String){0}, &added, 1, 9, NULL, NULL).code && P_EnumerateArchive(&arena, sevened, (String){0}, NULL).files.header.count == 2);
        Check(P__TestRemovePath(fixture, S("box.7z"), false));
#endif
        Check(P__TestRemovePath(fixture, S("box.tar.gz"), false) && P__TestRemovePath(fixture, S("inside-tar.txt"), false));
    }
    Check(P__TestRemovePath(fixture, S("pack.zip"), false));
    Check(P__TestRemovePath(fixture, S("pixel.png"), false) && P__TestRemovePath(fixture, S("plain.bin"), false));
    ArenaRelease(&arena);
}

// The background jobs in the tests' world (Tests/World.c): each kind is started as the window starts it, by a command or by what is shown, and
// what it asked of the computer and what became of its result are looked at. None of this names a kind of job, so that how jobs are made and
// taken can change under these tests.

// The world as it is before a job: nothing written down, obeyed, and nothing standing still.
function void TestJobsForget(void)
{
    ArenaClear(&TestWorldNotesArena);
    TestWorldNotes = (StrBuilder){0};
}

function u32 TestJobsAsked(String line)
{
    u32 result = 0;
    String notes = TestWorldNotes.buffer;
    for (u64 at = 0; at < notes.length;) {
        u64 end = at + StrIndexChar(StrFrom(notes, at), '\n', SSF_CountOnFail).value;
        if (StrIsEqual(StrFromTo(notes, at, (i64)end), line)) ++result;
        at = end + 1;
    }
    return result;
}

// Checks that the computer was asked for `line` `count` times since TestJobsForget, and says what it was asked for instead.
#define TestAsked(line, count) TestAskedAt(StrFromCStr(line), (count), __LINE__)
function void TestAskedAt(String line, u32 count, i32 at)
{
    u32 asked = TestJobsAsked(line);
    if (asked == count) return;
    ++CheckFailures;
    fprintf(stderr, "check failed: Jobs.c:%d: asked %u times rather than %u: %.*s\nasked were:\n%.*s\n", at, asked, count, (i32)line.length, line.value, (i32)TestWorldNotes.buffer.length,
            TestWorldNotes.buffer.value);
}

// Checks that a notice of the kind `key` shows, or none at all without one, and takes them away.
#define TestNoticed(state, key) TestNoticedAt((state), StrFromCStr(key), __LINE__)
function void TestNoticedAt(Prog_State *state, String key, i32 at)
{
    b32 found = !key.length && !state->notices.count;
    for (u32 i = 0; i < state->notices.count; ++i) found |= StrIsEqual(StrMake((const char *)state->notices.v[i].key, state->notices.v[i].keyLength), key);
    if (!found) {
        ++CheckFailures;
        fprintf(stderr, "check failed: Jobs.c:%d: no notice \"%.*s\" among %u\n", at, (i32)key.length, key.value, state->notices.count);
        for (u32 i = 0; i < state->notices.count; ++i) {
            const Prog_Notice *notice = &state->notices.v[i];
            fprintf(stderr, "  %.*s: %.*s: %.*s\n", (i32)notice->keyLength, (const char *)notice->key, (i32)notice->titleLength, (const char *)notice->title, (i32)notice->messageLength,
                    (const char *)notice->message);
        }
    }
    state->notices.count = 0;
}

// Frames until `condition` holds, for what is not over when every job stands still.
#define TestJobsUntil(t, condition)                                                                           \
    do {                                                                                                      \
        u64 started = TestRealNow();                                                                          \
        while (!(condition) && TestRealNow() - started < Millions(10)) TestScreenFrame((t), NULL, 0);         \
        Check(condition);                                                                                     \
    } while (0)

// From here the calls that start with `words` stand still.
function void TestJobsStall(const char *words) { atomic_store(&TestWorldStalls, words); }

// They go on, and every job ends.
function void TestJobsGoOn(TestStage *t)
{
    atomic_store(&TestWorldStalls, NULL);
    TestScreenSettle(t);
}

function void TestJobsOpen(TestStage *t, String folder, String settings)
{
    TestScreenOpen(t, folder, settings);
    TestNoticed(t->state, "");
    TestJobsForget();
}

function b32 TestJobsShows(const Prog_State *state, String name)
{
    for (u64 i = 0; i < state->tab.directory.count; ++i) if (StrIsEqual(state->tab.directory.entries[i].file.name, name)) return true;
    return false;
}

function b32 TestJobsTransferring(const Prog_State *state)
{
    for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->files.transfers[i].job) return true;
    return false;
}

// A folder's listing, and what becomes of one that is not wanted any more.
function void TestJobsListing(TestStage *t)
{
    String documents = S(TestWorldHome "/Documents"), downloads = S(TestWorldHome "/Downloads"), pictures = S(TestWorldHome "/Pictures");
    TestJobsOpen(t, documents, S(""));
    Prog_State *state = t->state;
    Check(!state->panel.loading && StrIsEqual(state->tab.directory.path, documents) && TestJobsShows(state, S("Notes.txt")) && state->tab.history.header.count == 1);
    // A folder gone to while another is listed is the one shown, and the one in the history.
    TestJobsStall("list ~/Downloads");
    Prog_RequestDirectory(state, downloads, true, 0);
    TestScreenSettle(t);
    Check(state->panel.loading && StrIsEqual(state->tab.directory.path, documents));
    Prog_RequestDirectory(state, pictures, true, 0);
    TestScreenSettle(t);
    TestJobsGoOn(t);
    Check(!state->panel.loading && !state->panel.directoryJob && StrIsEqual(state->tab.directory.path, pictures) && TestJobsShows(state, S("Forest.jpg")));
    Check(state->tab.history.header.count == 2 && state->tab.historyAt == 1);
    // A listing whose panel closes meanwhile goes with it, and the other panel stays as it is.
    TestScreenDo(t, SplitRight, 0);
    Check(state->panelCount == 2 && state->activePanel == 1);
    TestJobsStall("list ~/Downloads");
    Prog_RequestDirectory(state, downloads, true, 0);
    TestScreenSettle(t);
    TestScreenDo(t, TabClose, 0);
    Check(state->panelCount == 1);
    TestJobsGoOn(t);
    Check(StrIsEqual(state->tab.directory.path, pictures) && state->tab.history.header.count == 2);
    // A folder that is not there leaves the panel where it was and says so; the next one listed takes that away.
    Prog_RequestDirectory(state, S(TestWorldHome "/Nowhere"), true, 0);
    TestScreenSettle(t);
    Check(StrIsEqual(state->tab.directory.path, pictures) && state->panel.error.length && state->panel.errorListing);
    Prog_RequestDirectory(state, documents, true, 0);
    TestScreenSettle(t);
    Check(StrIsEqual(state->tab.directory.path, documents) && !state->panel.error.length);
    // A name to select, and several, are once the listing that shows them comes.
    Check(Prog_SelectNext(state, S("Notes.txt")));
    Prog_Reload(state);
    TestScreenSettle(t);
    Check(state->tab.selectedCount == 1 && StrIsEqual(state->tab.directory.entries[state->tab.focusedRow].file.name, S("Notes.txt")));
    ArrayPush(&state->panel.pickArena, state->panel.pickNames, S("Contract.pdf"));
    ArrayPush(&state->panel.pickArena, state->panel.pickNames, S("backup.zip"));
    Prog_Reload(state);
    TestScreenSettle(t);
    Check(state->tab.selectedCount == 2 && !state->panel.pickNames.header.count);

    // Everything inside the folder, the rows found so far shown while the walk goes on.
    TestJobsStall("list ~/Documents/Travel");
    TestScreenDo(t, ToggleExpandFolder, 0);
    Check(state->panel.directoryJob && !state->tab.directory.expanded);
    Prog_Partial *partial = state->panel.directoryJob ? ((Prog_ListInput *)state->panel.directoryJob->input)->partial : NULL;
    Check(partial);
    for (u32 pass = 0; partial && pass < 2; ++pass) {
        Arena arena = {0};
        Prog_Entry *rows = ArenaPushArray(&arena, 1, Prog_Entry);
        rows[0].file = (P_File){ .name = pass ? S("Travel/second") : S("Travel/first"), .kind = P_FileKind_File };
        P_MutexLock(&partial->mutex);
        // The second of them is never taken, and goes with the job.
        if (partial->ready) ArenaRelease(&partial->arena);
        partial->arena = arena;
        partial->directory = (Prog_Directory){ .path = StrCopy(&partial->arena, state->tab.directory.path), .entries = rows, .count = 1, .expanded = true };
        partial->ready = true;
        P_MutexUnlock(&partial->mutex);
        if (!pass) TestScreenFrame(t, NULL, 0);
        Check(TestJobsShows(state, S("Travel/first")) && !TestJobsShows(state, S("Travel/second")));
    }
    TestJobsGoOn(t);
    Check(state->tab.directory.expanded && TestJobsShows(state, S("Travel/Lisbon/Hotel.txt")) && !TestJobsShows(state, S("Travel/first")));
    TestScreenClose(t);
}

// What the inspector shows of a file: a picture roughly first, a text too long to hold by its windows, and bytes by their pages.
function void TestJobsPreview(TestStage *t)
{
    TestJobsOpen(t, S(TestWorldHome "/Pictures"), S(""));
    Prog_State *state = t->state;
    TestJobsStall("picture ~/Pictures/Beach.jpg");
    TestScreenPick(t, S("Beach.jpg"));
    TestScreenDo(t, TogglePreview, 0);
    Check(state->preview.job && state->preview.draft && state->preview.picture && state->preview.textureWidth == Prog_DraftSide && state->preview.imageWidth == 1600);
    TestJobsGoOn(t);
    Check(!state->preview.job && !state->preview.draft && state->preview.picture && state->preview.textureWidth == 1600);
    // One that is no longer the one shown brings nothing.
    TestJobsStall("picture ~/Pictures/Forest.jpg");
    TestScreenPick(t, S("Forest.jpg"));
    TestScreenPick(t, S("Logo.svg"));
    TestJobsGoOn(t);
    Check(!state->preview.job && StrIsEqual(state->preview.path, S(TestWorldHome "/Pictures/Logo.svg")) && state->preview.vector);
    // Nor one whose panel is closed.
    TestScreenDo(t, SplitRight, 0);
    Prog_RequestDirectory(state, S(TestWorldHome "/Pictures"), true, 0);
    TestScreenSettle(t);
    TestScreenPick(t, S("Logo.svg"));
    if (!state->preview.shown) TestScreenDo(t, TogglePreview, 0);
    TestJobsStall("picture ~/Pictures/Forest.jpg");
    TestScreenPick(t, S("Forest.jpg"));
    Check(state->panelCount == 2 && state->preview.job);
    TestScreenDo(t, TabClose, 0);
    TestJobsGoOn(t);
    Check(state->panelCount == 1 && !state->preview.job && StrIsEqual(state->preview.path, S(TestWorldHome "/Pictures/Logo.svg")));
    TestScreenClose(t);

    // A PDF's pages as they are scrolled to.
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    TestScreenPick(t, S("Contract.pdf"));
    TestScreenDo(t, TogglePreview, 0);
    Check(state->preview.pdf.pageCount && state->preview.pdf.drawn[0].texture.u64[0] && !state->preview.pdf.job);
    // A panel's own picture, then a text read again as it changes.
    TestScreenPick(t, S("Notes.txt"));
    Check(StrIndexStr(state->preview.text, S("apples"), SSF_None).exists && state->preview.lineCount > 3);
    state->preview.anchor = 2, state->preview.caret = 5;
    state->preview.stamp = 1;
    TestScreenWait(t, 3000);
    Check(state->preview.stamp != 1 && state->preview.anchor == 2 && state->preview.caret == 5 && state->preview.text.length);
    TestScreenClose(t);

    // Twenty megabytes of lines, of which one has a word of its own, past the first window.
    Arena arena = {0};
    u64 lines = 400000, width = 50, special = 380000;
    u8 *text = ArenaPushArrayNoZero(&arena, lines * width, u8);
    for (u64 i = 0; i < lines; ++i) {
        u8 *line = text + i * width;
        memset(line, '.', width);
        for (u64 digit = 0, n = i; digit < 6; ++digit, n /= 10) line[5 - digit] = (u8)('0' + n % 10);
        if (i == special) memcpy(line + 10, "needle", 6);
        line[width - 1] = '\n';
    }
    TestWorldFile more[] = { { .path = "~/Documents/long.txt", .hoursOld = 1, .text = { (const char *)text, lines * width } } };
    TestWorldMore = more, TestWorldMoreCount = 1;
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    TestScreenPick(t, S("long.txt"));
    TestScreenDo(t, TogglePreview, 0);
    Check(state->preview.windowed && state->preview.offset == 0 && state->preview.text.length <= Prog_TextWindow && state->preview.textIndex.done && state->preview.textIndex.lines == lines);
    Prog_RequestTextWindow(state, special * width, special, 0, true);
    TestScreenSettle(t);
    // The window that came has the lines before the one gone to too, which is at the top.
    Check(!state->preview.textWindowJob && state->preview.offset && state->preview.offset == state->preview.firstLine * width && StrIndexStr(state->preview.text, S("needle"), SSF_None).exists &&
          state->preview.textTopLine == special);
    TestScreenDo(t, InspectorStartFilter, 0);
    TestScreenType(t, S("needle"));
    TestScreenWait(t, 1000);
    Check(!state->preview.textFindJob && state->preview.textFind.done && state->preview.textFind.count == 1 && state->preview.textFind.numbers[0] == special);
    TestScreenKey(t, Key_Escape, 0);
    // Its bytes: the first page, others as they are gone to, and a word found in them.
    TestScreenDo(t, InspectorToggleHex, 0);
    Check(state->preview.hex && state->preview.hexPageCount == (lines * width + Prog_HexPageBytes - 1) / Prog_HexPageBytes && state->preview.hexPages[0]);
    TestScreenDo(t, InspectorStartFind, 0);
    TestScreenType(t, S("needle"));
    Prog_FindHex(state);
    TestScreenSettle(t);
    TestScreenWait(t, 500);
    u64 found = special * width + 10;
    Check(!state->preview.hexFindJob && state->preview.anchor == found && state->preview.caret == found + 6 && !state->preview.hexPageJob && state->preview.hexPages[found / Prog_HexPageBytes]);
    TestNoticed(state, "");
    TestScreenType(t, S("s"));
    Prog_FindHex(state);
    TestScreenSettle(t);
    TestNoticed(state, "hex.notfound");
    TestScreenClose(t);
    TestWorldMore = NULL, TestWorldMoreCount = 0;
    ArenaRelease(&arena);

    // A model with a part that is seen through.
    TestWorldFile model[] = {
        { .path = "~/Documents/glass.obj", .hoursOld = 1, .text = SInit("mtllib glass.mtl\nv 0 0 0\nv 1 0 0\nv 1 1 0\nv 0 1 0\nusemtl solid\nf 1 2 3\nusemtl glass\nf 1 3 4\n") },
        { .path = "~/Documents/glass.mtl", .hoursOld = 1, .text = SInit("newmtl solid\nKd 1 0 0\nnewmtl glass\nKd 0 1 0\nd 0.5\n") },
    };
    TestWorldMore = model, TestWorldMoreCount = CArrayCount(model);
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    TestScreenPick(t, S("glass.obj"));
    TestScreenDo(t, TogglePreview, 0);
    Check(state->preview.model.partCount == 2 && state->preview.model.seeTriangles == 1);
    TestScreenClose(t);
    TestWorldMore = NULL, TestWorldMoreCount = 0;
}

// Files copied, moved, deleted, made and packed, and all of it undone and done again.
function void TestJobsTransfers(TestStage *t)
{
    String film = S(TestWorldHome "/Videos/Sea.mkv"), here = S(TestWorldHome "/Documents");
    P_Trashed kept[] = { { .file = { .name = S("bin-7.mkv"), .kind = P_FileKind_File, .size = 5 }, .name = S("Sea.mkv"), .original = here, .deletedTimeUnix = TestWorldNow },
                         { .file = { .name = S("bin-3.mkv"), .kind = P_FileKind_File, .size = 4 }, .name = S("Sea.mkv"), .original = here, .deletedTimeUnix = TestWorldNow - 60 } };
    P_ArrayTrashed bin = { .header = { .count = 2 }, .v = kept };
    TestJobsOpen(t, here, S(""));
    Prog_State *state = t->state;
    PlatformClipboardSetFiles(&film, 1, false);
    TestScreenDo(t, Paste, 0);
    TestAsked("copy to ~/Documents, ~/Videos/Sea.mkv", 1);
    Check(state->files.undo.header.count == 1 && state->files.undo.v[0].kind == Prog_UndoKind_Copy && !TestJobsTransferring(state) && state->panel.pickNames.header.count == 1);
    TestScreenDo(t, Undo, 0);
    TestAsked("trash ~/Documents/Sea.mkv", 1);
    Check(!state->files.undo.header.count && state->files.redo.header.count == 1 && !state->files.undoJob);
    // Done again it comes out of the bin, the one deleted last; with nothing there it cannot.
    TestWorldBin = bin;
    TestScreenDo(t, Redo, 0);
    TestAsked("restore bin-7.mkv", 1);
    Check(state->files.undo.header.count == 1 && !state->files.redo.header.count);
    TestScreenDo(t, Undo, 0);
    TestWorldBin = (P_ArrayTrashed){0};
    TestScreenDo(t, Redo, 0);
    TestNoticed(state, "redo.failed");
    Check(!state->files.undo.header.count && !state->files.redo.header.count);

    // A move goes back to where it was.
    TestJobsForget();
    PlatformClipboardSetFiles(&film, 1, true);
    TestScreenDo(t, Paste, 0);
    TestAsked("move to ~/Documents, ~/Videos/Sea.mkv", 1);
    Check(state->files.undo.header.count == 1 && state->files.undo.v[0].kind == Prog_UndoKind_Move);
    TestScreenDo(t, Undo, 0);
    TestAsked("move to ~/Videos, ~/Documents/Sea.mkv", 1);
    TestScreenDo(t, Redo, 0);
    TestAsked("move to ~/Documents, ~/Videos/Sea.mkv", 2);

    // To the bin and out of it, and with two steps asked for while one goes on.
    TestScreenPick(t, S("Notes.txt"));
    TestScreenDo(t, Trash, 0);
    TestAsked("trash ~/Documents/Notes.txt", 1);
    Check(state->files.undo.header.count == 2 && state->files.undo.v[1].kind == Prog_UndoKind_Trash);
    TestScreenDo(t, CreateFolder, 0);
    TestAsked("make folder ~/Documents, New folder", 1);
    Check(state->files.undo.header.count == 3 && state->files.undo.v[2].kind == Prog_UndoKind_Create);
    P_Trashed notes[] = { { .file = { .name = S("bin-9.txt"), .kind = P_FileKind_File }, .name = S("Notes.txt"), .original = here, .deletedTimeUnix = TestWorldNow } };
    TestWorldBin = (P_ArrayTrashed){ .header = { .count = 1 }, .v = notes };
    TestJobsForget();
    TestJobsStall("trash ~/Documents/New folder");
    TestScreenDo(t, Undo, 0);
    TestScreenDo(t, Undo, 0);
    Check(state->files.undoJob && state->files.undoMore == 1);
    TestJobsGoOn(t);
    TestAsked("trash ~/Documents/New folder", 1);
    TestAsked("restore bin-9.txt", 1);
    Check(!state->files.undoJob && !state->files.undoMore && state->files.undo.header.count == 1 && state->files.redo.header.count == 2);
    // A new step made while one is undone drops what Redo would have made of it.
    TestJobsStall("move to");
    TestScreenDo(t, Undo, 0);
    TestScreenDo(t, CreateFile, 0);
    TestAsked("make file ~/Documents, New file", 1);
    TestJobsGoOn(t);
    Check(state->files.undo.header.count == 1 && state->files.undo.v[0].kind == Prog_UndoKind_Create && !state->files.redo.header.count);
    TestWorldBin = (P_ArrayTrashed){0};

    // One stopped from its card ends without a word, and so does one whose panel is closed.
    TestJobsForget();
    PlatformClipboardSetFiles(&film, 1, false);
    TestJobsStall("copy to");
    TestScreenDo(t, Paste, 0);
    Check(state->files.transfers[0].job && StrIsEqual(StrMake((const char *)state->files.transfers[0].target, state->files.transfers[0].targetLength), S("Documents")));
    TestScreenDo(t, TransferCancel, 0);
    TestJobsGoOn(t);
    TestNoticed(state, "");
    Check(!TestJobsTransferring(state) && state->files.undo.header.count == 1);
    TestScreenDo(t, SplitRight, 0);
    TestJobsStall("copy to");
    TestScreenDo(t, Paste, 0);
    TestScreenDo(t, TabClose, 0);
    Check(state->panelCount == 1 && TestJobsTransferring(state));
    TestJobsGoOn(t);
    TestNoticed(state, "");
    Check(!TestJobsTransferring(state) && state->files.undo.header.count == 1);
    // An undo whose panel is closed leaves the next one its turn.
    TestScreenDo(t, CreateFile, 0);
    TestScreenDo(t, SplitRight, 0);
    TestJobsStall("trash");
    TestScreenDo(t, Undo, 0);
    TestScreenDo(t, Undo, 0);
    Check(state->files.undoJob && state->files.undoMore == 1);
    TestScreenDo(t, TabClose, 0);
    TestJobsGoOn(t);
    Check(!state->files.undoJob && !state->files.undoMore);

    // Deleted for good after the question.
    TestJobsForget();
    TestScreenPick(t, S("Notes.txt"));
    TestScreenDo(t, SelectionDelete, 0);
    TestScreenDo(t, DeleteConfirm, 0);
    TestAsked("delete ~/Documents/Notes.txt", 1);
    TestScreenDo(t, PasteLink, 0);
    TestAsked("link ~/Documents, ~/Videos/Sea.mkv", 1);
    // Packed beside the file, and an archive taken out here and into a folder of its own.
    TestScreenPick(t, S("Notes.txt"));
    TestScreenDo(t, CompressZip, 0);
    TestAsked("pack ~/Documents/Notes.zip, , ~/Documents/Notes.txt", 1);
    TestScreenPick(t, S("backup.zip"));
    TestScreenDo(t, ExtractHere, 0);
    TestAsked("extract ~/Documents/backup.zip, , Old, ~/Documents", 1);
    TestScreenDo(t, ExtractToFolder, 0);
    TestAsked("make folder ~/Documents, backup", 1);
    TestAsked("extract ~/Documents/backup.zip, , Old, ~/Documents/backup", 1);
    TestNoticed(state, "");

    // All of them refused, each in words of its own.
    TestWorldObeys = false;
    u64 steps = state->files.undo.header.count;
    TestScreenDo(t, Paste, 0);
    TestNoticed(state, "copy.failed");
    PlatformClipboardSetFiles(&film, 1, true);
    TestScreenDo(t, Paste, 0);
    TestNoticed(state, "move.failed");
    PlatformClipboardSetFiles(&film, 1, false);
    TestScreenDo(t, PasteLink, 0);
    TestNoticed(state, "pasteshortcut.failed");
    TestScreenPick(t, S("backup.zip"));
    TestScreenDo(t, ExtractHere, 0);
    TestNoticed(state, "extract.failed");
    TestScreenDo(t, CompressZip, 0);
    TestNoticed(state, "compress.failed");
    TestScreenDo(t, CreateFile, 0);
    TestNoticed(state, "create.failed");
    TestScreenDo(t, SelectionDelete, 0);
    TestScreenDo(t, DeleteConfirm, 0);
    TestNoticed(state, "delete.failed");
    TestScreenDo(t, Trash, 0);
    Check(state->notices.count == 1 && state->notices.v[0].kind == Prog_NoticeKind_Warning);
    TestNoticed(state, "trash.failed");
    Check(state->files.undo.header.count == steps);
    TestScreenDo(t, Undo, 0);
    TestNoticed(state, "undo.failed");
    TestWorldObeys = true;
    PlatformClipboardSetText(S(""));
    TestScreenClose(t);
}

// The bin: what it lists, what comes back out of it, and emptied.
function void TestJobsBin(TestStage *t)
{
    P_Trashed kept[] = {
        { .file = { .name = S("bin-1"), .kind = P_FileKind_Directory, .size = 77 }, .name = S("Old plans"), .original = S(TestWorldHome "/Documents"), .deletedTimeUnix = TestWorldNow - 9000 },
        { .file = { .name = S("bin-2.txt"), .kind = P_FileKind_File, .size = 5 }, .name = S("Letter.txt"), .original = S(TestWorldHome "/Desktop"), .deletedTimeUnix = TestWorldNow },
    };
    TestWorldBin = (P_ArrayTrashed){ .header = { .count = 2 }, .v = kept };
    TestJobsOpen(t, S(TestWorldHome "/Trash"), S(""));
    Prog_State *state = t->state;
    Check(state->tab.directory.count == 2 && state->tab.directory.totalFolders == 1 && state->tab.directory.totalFiles == 1);
    const Prog_Entry *folder = &state->tab.directory.entries[0], *file = &state->tab.directory.entries[1];
    Check(StrIsEqual(folder->label, S("Old plans")) && folder->measured && folder->bytes == 77 && StrIsEqual(file->label, S("Letter.txt")));
    Check(StrIsEqual(file->original, S(TestWorldHome "/Desktop")) && file->deletedTimeUnix == TestWorldNow);
    TestScreenPick(t, S("bin-2.txt"));
    TestScreenDo(t, SelectionRestore, 0);
    TestAsked("restore bin-2.txt", 1);
    TestScreenDo(t, TrashRestoreAll, 0);
    TestAsked("restore all", 1);
    // The system's menu may still be moving its items out, which is waited for.
    TestScreenPick(t, S("bin-2.txt"));
    TestScreenDo(t, ContextMenu, 0);
    for (u32 i = 0; i < state->menu.content.count; ++i) {
        if (!StrIsEqual(state->menu.content.items[i].label, S("Editor"))) continue;
        TestScreenDo(t, ContextMenuInvoke, i);
        break;
    }
    TestAsked("run the menu's item", 1);
    TestAsked("wait for bin-2.txt", 1);
    u64 before = state->panel.listing;
    TestScreenDo(t, EmptyTrash, 0);
    if (state->files.confirmingDelete) TestScreenDo(t, DeleteConfirm, 0);
    TestAsked("empty the bin", 1);
    Check(state->panel.listing > before);
    TestNoticed(state, "");
    TestWorldObeys = false;
    TestScreenDo(t, TrashRestoreAll, 0);
    TestNoticed(state, "restore.failed");
    TestWorldObeys = true;
    TestScreenClose(t);
    TestWorldBin = (P_ArrayTrashed){0};
}

// Files renamed and opened.
function void TestJobsRename(TestStage *t)
{
    TestWorldFile more[] = { { .path = "~/Papers/", .hoursOld = 1 } };
    TestWorldMore = more, TestWorldMoreCount = 1;
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    Prog_State *state = t->state;
    Prog_RenamePath(state, S(TestWorldHome "/Documents/Notes.txt"), S("Diary.txt"));
    TestScreenSettle(t);
    TestAsked("rename ~/Documents, Notes.txt, Diary.txt", 1);
    Check(state->files.undo.header.count == 1 && state->files.undo.v[0].kind == Prog_UndoKind_Rename);
    TestScreenDo(t, Undo, 0);
    TestAsked("rename ~/Documents, Diary.txt, Notes.txt", 1);
    Prog_RenamePath(state, S(TestWorldHome "/Documents/Notes.txt"), S("a/b"));
    TestScreenSettle(t);
    TestNoticed(state, "rename.failed");
    // The folder shown, renamed, shows under its new name.
    Prog_RenamePath(state, S(TestWorldHome "/Documents"), S("Papers"));
    TestScreenSettle(t);
    Check(StrIsEqual(state->tab.directory.path, S(TestWorldHome "/Papers")) && StrIsEqual(state->tab.history.v[state->tab.historyAt], state->tab.directory.path));
    TestNoticed(state, "");
    TestScreenClose(t);
    TestWorldMore = NULL, TestWorldMoreCount = 0;

    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    TestScreenPick(t, S("Notes.txt"));
    TestScreenDo(t, OpenFocused, 0);
    TestAsked("open ~/Documents/Notes.txt", 1);
    TestScreenDo(t, ExplorerOpen, 0);
    TestAsked("open in explorer ~/Documents", 1);
    TestScreenDo(t, OpenSettings, 0);
    TestAsked("open ~/.lantern/Settings.conf", 1);
    TestNoticed(state, "");
    TestWorldObeys = false;
    TestScreenDo(t, OpenFocused, 0);
    TestNoticed(state, "open.failed");
    TestWorldObeys = true;
    // Where an item really is, in a tab of its own.
    TestScreenDo(t, OpenContainingPathInTab, 0);
    Check(state->panel.tabCount == 2 && StrIsEqual(state->tab.directory.path, S(TestWorldHome "/Documents")) && state->tab.selectedCount == 1);
    TestScreenClose(t);

    // An archive's password, tried until one opens it.
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    Prog_AskArchivePassword(state, S(TestWorldHome "/Documents/backup.zip"));
    TestScreenType(t, S("open"));
    TestScreenDo(t, ArchivePasswordButton, 0);
    Check(state->files.passwordWrong && !state->files.passwordTrying && state->files.passwordArchive.length);
    TestScreenType(t, S("sesame"));
    TestScreenDo(t, ArchivePasswordButton, 0);
    TestAsked("remember the password of ~/Documents/backup.zip", 1);
    Check(!state->files.passwordArchive.length);
    TestScreenClose(t);
}

// git: what came with a fetch shows in every panel of the repository, and pull and switch.
function void TestJobsGit(TestStage *t)
{
    String site = S(TestWorldHome "/Projects/site");
    TestJobsOpen(t, site, S(""));
    Prog_State *state = t->state;
    Check(StrIsEqual(state->gitPanel.status.branch, S("main")) && state->gitPanel.status.ahead == 1 && state->gitPanel.status.behind == 2 && state->gitPanel.status.changes == 3);
    TestAsked("run git, fetch", 0);
    TestScreenClose(t);

    TestJobsOpen(t, site, S("git.fetch = true\n"));
    state = t->state;
    TestScreenDo(t, SplitRight, 0);
    Prog_RequestDirectory(state, site, true, 0);
    TestScreenWait(t, 3000);
    TestJobsForget();
    // After five minutes again, from the panel in front, whose closing takes nothing from the other.
    atomic_fetch_add(&TestWorldClock, Millions(301));
    TestScreenWait(t, 500);
    TestJobsStall("run git, fetch");
    TestScreenDo(t, Refresh, 0);
    Check(state->git.fetchJob);
    TestScreenDo(t, TabClose, 0);
    Check(state->panelCount == 1 && state->git.fetchJob);
    TestScreenSettle(t);
    u32 asked = TestJobsAsked(S("run git, rev-list, HEAD...@{upstream}"));
    TestJobsGoOn(t);
    TestAsked("run git, fetch", 1);
    Check(!state->git.fetchJob && TestJobsAsked(S("run git, rev-list, HEAD...@{upstream}")) == asked + 1);
    TestScreenClose(t);

    // The repositories the Git column lists, fetched too once it is turned on, and counted again.
    TestJobsOpen(t, S(TestWorldHome "/Projects"), S(""));
    state = t->state;
    TestScreenDo(t, ColumnToggle, Prog_ColumnKind_Git);
    Prog_Repo *repo = MapsGetPtrNull(state->gitPanel.repos, S("site"));
    Check(repo && StrIsEqual(repo->branch, S("main")) && repo->behind == 2 && repo->changes >= 0);
    TestAsked("run git, fetch", 0);
    TestJobsForget();
    state->options.gitFetch = true;
    TestScreenSettle(t);
    TestAsked("run git, fetch", 1);
    TestAsked("run git, rev-list, HEAD...@{upstream}", 1);
    TestScreenClose(t);

    // Pulled where nothing of the user's own is in the way, and a branch switched to.
    TestWorldAnswer behind[] = { { .program = S("git"), .word = S("rev-list"), .answer = S("0\t2\n") }, { .program = S("git"), .word = S("pull"), .answer = S("") },
                                 { .program = S("git"), .word = S("switch"), .answer = S("") } };
    TestWorldAnswers = behind, TestWorldAnswerCount = CArrayCount(behind);
    TestJobsOpen(t, site, S(""));
    state = t->state;
    Check(state->gitPanel.status.pullable);
    u64 listing = state->panel.listing;
    TestScreenDo(t, GitPull, 0);
    TestAsked("run git, pull", 1);
    TestNoticed(state, "");
    Check(!state->git.pullJob && state->panel.listing > listing);
    TestScreenDo(t, GitBranchesOpen, 0);
    Check(!state->git.branchesJob && state->git.branches.header.count == 2 && state->git.branchesHighlight == 1);
    Prog_SwitchBranch(state, S("design"));
    TestScreenSettle(t);
    TestAsked("run git, switch, design", 1);
    TestNoticed(state, "");
    // Refused, with git's reason in a line without its hints.
    behind[1] = (TestWorldAnswer){ .program = S("git"), .word = S("pull"), .answer = S("fatal: no\n\thint\nhint: try again\n"), .fails = true };
    behind[2] = (TestWorldAnswer){ .program = S("git"), .word = S("switch"), .answer = S("error: index.html\n"), .fails = true };
    Prog_GitPull(state);
    TestScreenSettle(t);
    Check(state->notices.count == 1 && StrIsEqual(StrMake((const char *)state->notices.v[0].message, state->notices.v[0].messageLength), S("fatal: no hint")));
    TestNoticed(state, "pull.failed");
    Prog_SwitchBranch(state, S("design"));
    TestScreenSettle(t);
    TestNoticed(state, "switch.failed");
    // A dropdown of branches whose panel is closed is let go of.
    TestScreenDo(t, GitBranchesOpen, 0);
    TestScreenDo(t, SplitRight, 0);
    TestJobsStall("run git, for-each-ref");
    TestScreenDo(t, GitBranchesOpen, 0);
    Check(state->git.branchesJob);
    TestScreenDo(t, TabClose, 0);
    TestJobsGoOn(t);
    Check(!state->git.branchesJob);
    TestScreenClose(t);
    TestWorldAnswers = NULL, TestWorldAnswerCount = 0;
}

// Audio, video and torrents: what the programs Lantern runs are asked for.
function void TestJobsMedia(TestStage *t)
{
    TestWorldAnswer done[] = { { .program = S("ffmpeg"), .word = S(" "), .answer = S("") }, { .program = S("aria2-next"), .word = S(" "), .answer = S("") },
                               { .program = S("yt-dlp"), .word = S(" "), .answer = S("") } };
    TestWorldAnswers = done, TestWorldAnswerCount = CArrayCount(done);
    TestWorldFile more[] = { { .path = "~/Videos/Mountains (compressed).mp4", .size = 644245094, .hoursOld = 1 } };
    TestWorldMore = more, TestWorldMoreCount = 1;
    TestJobsOpen(t, S(TestWorldHome "/Videos"), S(""));
    Prog_State *state = t->state;
    TestScreenPick(t, S("Mountains.mp4"));
    TestScreenDo(t, CompressVideo, 0);
    TestNoticed(state, "video.compressed");
    // Played, its sound and its frames over at once as no program gives any.
    TestScreenDo(t, TogglePreview, 0);
    TestScreenDo(t, InspectorPlay, 0);
    TestScreenWait(t, 500);
    Check(!state->player.job && !state->player.videoJob && !state->player.video);
    TestScreenClose(t);
    TestWorldMore = NULL, TestWorldMoreCount = 0;

    // A cover chosen with the system's dialog is written, and the file read again.
    TestWorldPicked = S(TestWorldHome "/Pictures/Beach.jpg");
    TestJobsOpen(t, S(TestWorldHome "/Music"), S(""));
    state = t->state;
    TestScreenPick(t, S("Song.mp3"));
    TestScreenDo(t, TogglePreview, 0);
    TestScreenDo(t, InspectorPickCover, 0);
    Check(!state->inspector.pickingCover);
    TestAsked("ask for Choose the album cover", 1);
    TestNoticed(state, "");
    TestWorldObeys = false;
    String song = S(TestWorldHome "/Music/Song.mp3");
    Prog_SetCover(state, &song, 1, TestWorldPicked);
    TestScreenSettle(t);
    TestNoticed(state, "savetags.failed");
    TestWorldObeys = true;
    // A tag typed shows at once once it is written.
    Prog_StartTransfer(state, Prog_TransferOp_AudioTags, &song, 1, S(TestWorldHome "/Music"), S("title\tNight train"));
    TestScreenSettle(t);
    TestNoticed(state, "");
    Check(StrIsEqual(state->preview.tags.values[0], S("Night train")));
    TestScreenPick(t, S("Interview.flac"));
    TestScreenDo(t, ConvertAudio, 0);
    TestNoticed(state, "");
    TestWorldPicked = (String){0};
    TestScreenClose(t);

    // A torrent downloaded whole goes to the bin where the settings say so, and its line with it.
    TestWorldFile films[] = { { .path = "~/Downloads/Two films/", .hoursOld = 1 }, { .path = "~/Downloads/Two films/a.mkv", .size = 1048576, .hoursOld = 1 } };
    TestWorldMore = films, TestWorldMoreCount = CArrayCount(films);
    TestJobsOpen(t, S(TestWorldHome "/Downloads"), S("torrents.delete = true\n"));
    state = t->state;
    TestScreenPick(t, S("two films.torrent"));
    TestScreenDo(t, TogglePreview, 0);
    Check(state->torrent.info.fileCount == 2 && state->torrent.done && state->torrent.done[0] == 1048576 && state->torrent.done[1] == 0);
    TestJobsStall("run aria2-next");
    TestScreenDo(t, DownloadTorrent, 0);
    Check(state->torrents.v.header.count == 1 && Prog_TorrentSlot(state, state->preview.path) != UINT32_MAX);
    TestJobsGoOn(t);
    Check(!state->torrents.v.header.count && !TestJobsTransferring(state));
    TestAsked("trash ~/Downloads/two films.torrent", 1);
    TestNoticed(state, "");
    // One that fails is over too; one whose panel is closed as well.
    done[1].fails = true;
    TestScreenPick(t, S("two films.torrent"));
    TestScreenDo(t, DownloadTorrent, 0);
    TestNoticed(state, "download.failed");
    Check(!state->torrents.v.header.count);
    TestScreenDo(t, SplitRight, 0);
    Prog_RequestDirectory(state, S(TestWorldHome "/Downloads"), true, 0);
    TestScreenSettle(t);
    TestScreenPick(t, S("two films.torrent"));
    TestJobsStall("run aria2-next");
    TestScreenDo(t, DownloadTorrent, 0);
    Check(state->torrents.v.header.count == 1);
    TestScreenDo(t, TabClose, 0);
    TestJobsGoOn(t);
    TestNoticed(state, "");
    Check(Prog_LayoutPanels(state) == 1 && !state->torrents.v.header.count && !TestJobsTransferring(state));
    TestScreenClose(t);
    TestWorldMore = NULL, TestWorldMoreCount = 0;
    TestWorldAnswers = NULL, TestWorldAnswerCount = 0;
}

// An index file's entry: its parent, its flags and its name.
function void TestJobsIndexEntry(Arena *arena, StrBuilder *text, u32 parent, u8 flags, String name)
{
    u16 length = (u16)name.length;
    StrBuildStr(arena, text, StrMake((const char *)&parent, sizeof(parent)));
    StrBuildChar(arena, text, (char)flags);
    StrBuildStr(arena, text, StrMake((const char *)&length, sizeof(length)));
    StrBuildStr(arena, text, name);
}

// The index of the drives: walked, kept, and read back while it is new; and what the sidebar knows of other computers.
function void TestJobsPlaces(TestStage *t)
{
    Arena arena = {0};
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    Prog_State *state = t->state;
    TestScreenDo(t, GoTo, 0);
    state->goTo.drives = true;
    TestJobsUntil(t, state->index.done);
    TestScreenSettle(t);
    Check(Prog_IndexFind(&state->index.drives, S(TestWorldRoot "Programs")) != UINT32_MAX && state->index.saved);
    TestAsked("replace with ~/.lantern/cache/Index.bin, ~/.lantern/cache/Index.bin.walk", 1);
    TestScreenClose(t);
    // A file of a day before is searched while the drives are walked anew, and a new one serves as it is.
    StrBuilder text = {0};
    StrBuildStr(&arena, &text, Prog_IndexFileMagic);
    TestJobsIndexEntry(&arena, &text, UINT32_MAX, 0, S(TestWorldRoot));
    TestJobsIndexEntry(&arena, &text, 0, Prog_IndexFlag_File, S("only here.txt"));
    TestWorldFile index[] = { { .path = "~/.lantern/cache/Index.bin", .hoursOld = 30, .text = text.buffer } };
    TestWorldMore = index, TestWorldMoreCount = 1;
    for (u32 pass = 0; pass < 2; ++pass) {
        index[0].hoursOld = pass ? 2 : 30;
        TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
        state = t->state;
        TestScreenDo(t, GoTo, 0);
        state->goTo.drives = true;
        TestJobsStall("list " );
        TestJobsUntil(t, state->index.started && !state->index.loadJob);
        Check(pass ? state->index.done && state->index.drives.count == 2 : !state->index.done && state->index.last.count == 2);
        TestJobsGoOn(t);
        TestJobsUntil(t, state->index.done);
        Check(!state->index.last.count);
        TestScreenClose(t);
    }
    TestWorldMore = NULL, TestWorldMoreCount = 0;

    // The shares of a server a network drive is on, but for that drive's own.
    P_Place remotes[] = { { .name = S("Media"), .path = S("Z:/"), .remote = S("//nas/media"), .totalBytes = 10 }, { .name = S("photos"), .path = S("//nas/photos") } };
    TestWorldRemotes = (P_ArrayPlace){ .header = { .count = 2 }, .v = remotes };
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    Check(!state->sidebar.sharesJob && state->sidebar.shares.header.count == 1 && StrIsEqual(state->sidebar.shares.v[0].path, S("//nas/photos")));
    TestScreenClose(t);
    TestWorldRemotes = (P_ArrayPlace){0};
    ArenaRelease(&arena);
}

// What the whole window does: its lists saved, a new version found and installed, and the system's own dialogs.
function void TestJobsWindow(TestStage *t)
{
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S("places.pinned = true\n"));
    Prog_State *state = t->state;
    TestWorldFull = true;
    Prog_TogglePlaceHidden(state, 1);
    TestScreenSettle(t);
    TestNoticed(state, "save.failed");
    TestWorldFull = false;
    TestScreenDo(t, LanguageCreate, 0);
    Prog_SetLongPaths(state, !state->settings.longPaths);
    TestScreenSettle(t);
    Check(!state->settings.longPathsSetting);
    TestAsked("turn long paths off", 1);
    // A key file for a server, with the system's dialog.
    TestWorldPicked = S(TestWorldHome "/Documents/Notes.txt");
    TestScreenDo(t, ConnectToServer, 0);
    TestScreenDo(t, ServerPickKey, 0);
    Check(!state->servers.keyJob);
    TestWorldPicked = (String){0};
#if defined(_WIN32)
    // The drives in the dropdown of This PC's crumb, which comes before a drive's letter.
    Prog_OpenFilesFolder(state, Prog_ThisPC, (String){0});
    TestScreenSettle(t);
    Check(state->browser.filesListed && state->browser.filesCount == state->sidebar.drives.header.count && state->browser.filesItems[0].drive);
#endif
    TestScreenClose(t);

    // What is deleted leaves the disk usage shown.
    TestJobsOpen(t, S(TestWorldHome), S(""));
    state = t->state;
    TestScreenPick(t, S("Downloads"));
    TestScreenDo(t, TogglePreview, 0);
    TestScreenDo(t, InspectorToggleUsage, 0);
    Check(!state->usage.job && state->usage.scan.folderCount);
    String installer = S(TestWorldHome "/Downloads/installer.exe");
    u64 bytes = state->usage.scan.folders[0].bytes;
    Prog_TrashPaths(state, &installer, 1, S(TestWorldHome "/Downloads"));
    TestScreenSettle(t);
    Check(bytes - state->usage.scan.folders[0].bytes == 73400320);
    TestScreenClose(t);

    String executable = {0};
#if defined(_WIN32)
    TestWorldFile fresh[] = { { .path = "~/Run/Update/Lantern.exe", .size = 9, .hoursOld = 1 } };
    String asset = S("https://example.com/Lantern-99.0.0-windows-x64.zip"), name = S("Lantern.exe");
#else
    TestWorldFile fresh[] = { { .path = "~/Run/Update/lantern", .size = 9, .hoursOld = 1 } };
    String asset = S("https://example.com/lantern-99.0.0-linux-x64.tar.gz"), name = S("lantern");
#endif
    Arena arena = {0};
    TestWorldAnswer release[] = { { .program = S("curl"), .word = S("-o"), .answer = S("") }, { .program = S("curl"), .word = S("releases"), .answer = S("{\"tag_name\": \"v0.0.1\"}") } };
    TestWorldAnswers = release, TestWorldAnswerCount = CArrayCount(release);
    TestWorldMore = fresh, TestWorldMoreCount = 1;
    TestJobsOpen(t, S(TestWorldHome "/Documents"), S(""));
    state = t->state;
    TestScreenDo(t, CheckForUpdates, 0);
    TestNoticed(state, "update.none");
    release[1].fails = true;
    TestScreenDo(t, CheckForUpdates, 0);
    TestNoticed(state, "update.failed");
    release[1] = (TestWorldAnswer){ .program = S("curl"), .word = S("releases"), .answer = StrFormat(&arena, "{\"tag_name\": \"v99.0.0\", \"assets\": [{\"browser_download_url\": \"%S\"}]}", asset) };
    TestScreenDo(t, CheckForUpdates, 0);
    TestNoticed(state, "update.available");
    Check(StrIsEqual(state->updates.latest.version, S("99.0.0")) && StrIsEqual(state->updates.latest.asset, asset));
    // Refused first, then in the running one's place, which starts it and quits once nothing is copied any more.
    TestWorldObeys = false;
    TestScreenDo(t, UpdateInstall, 0);
    TestNoticed(state, "update.failed");
    TestWorldObeys = true;
    u32 closed = TestWindowCalls[2];
    String film = S(TestWorldHome "/Videos/Sea.mkv");
    PlatformClipboardSetFiles(&film, 1, false);
    TestJobsStall("copy to");
    TestScreenDo(t, Paste, 0);
    TestScreenDo(t, UpdateInstall, 0);
    Check(state->updates.ready && TestWindowCalls[2] == closed);
    TestJobsGoOn(t);
    Check(!state->updates.ready && TestWindowCalls[2] == closed + 1);
    executable = StrFormat(&arena, "replace ~/Run/Update/%S", name);
    Check(TestJobsAsked(executable) == 1);
    TestScreenClose(t);
    PlatformClipboardSetText(S(""));
    TestWorldMore = NULL, TestWorldMoreCount = 0;
    TestWorldAnswers = NULL, TestWorldAnswerCount = 0;
    ArenaRelease(&arena);
}

function void TestJobKinds(void)
{
    TestStage t = TestStageMade();
    TestWorldOn = TestWorldObeys = true;
    u64 start = TestRealNow();
    TestJobsListing(&t);
    TestJobsPreview(&t);
    TestJobsTransfers(&t);
    TestJobsBin(&t);
    TestJobsRename(&t);
    TestJobsGit(&t);
    TestJobsMedia(&t);
    TestJobsPlaces(&t);
    TestJobsWindow(&t);
    TestWorldOn = TestWorldObeys = false;
    printf("the jobs run in %.1f s\n", (f64)(TestRealNow() - start) / 1e6);
    ArenaRelease(&TestWorldNotesArena);
    ArenaRelease(&TestUILogArena);
}

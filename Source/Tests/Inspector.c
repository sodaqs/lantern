// Program/Inspector/: what the inspector shows of an item.

// The inspector wraps: a space that does not fit starts the next row, a word that does not moves down whole,
// and a word longer than the row is cut; tabs count to their stops.
function void TestInspectorWrap(void)
{
    u32 starts[8];
    Check(Prog__WrapLine(S("aaaa bbbb"), 9, starts, 8) == 1);
    Check(Prog__WrapLine(S("aaaa bbbb cc"), 9, starts, 8) == 2 && starts[1] == 9);
    Check(Prog__WrapLine(S("aaaa bbbbb"), 9, starts, 8) == 2 && starts[1] == 5);
    Check(Prog__WrapLine(S("abcdefghijk"), 4, starts, 8) == 3 && starts[1] == 4 && starts[2] == 8);
    Check(Prog__TextCells(S("a	b")) == 5 && Prog__WrapLine(S("		x"), 8, starts, 8) == 2 && starts[1] == 2);
    Check(Prog__WrapLine(S(""), 4, starts, 8) == 1);
}

// A file's bytes as rows of hex.
function void TestHexRows(void)
{
    Arena arena = {0};
    // The rows: offset, hex in two groups of eight, characters; fewer to a row where the view is narrow.
    String dump = Prog_HexRowText(&arena, (const u8 *)"AB\x00", 3, 0, 16, Prog_HexPlaces(3));
    Check(StrIsEqual(StrFromTo(dump, 0, 18), S("0000  41 42 00    ")) && TestEndsWith(dump, S("    AB.")) && dump.length == 4 + 2 + 49 + 1 + 3);
    String sixteen = Prog_HexRowText(&arena, (const u8 *)"0123456789abcdef", 16, 0x10, 16, Prog_HexPlaces(0x10000));
    Check(StrIsEqual(sixteen, S("0010  30 31 32 33 34 35 36 37  38 39 61 62 63 64 65 66  0123456789abcdef")) && Prog_HexPlaces(0x10001) == 5);
    Check(Prog_HexPerLine(4, 72) == 16 && Prog_HexPerLine(4, 71) == 8 && Prog_HexPerLine(4, 10) == 4);
    // A press there takes the byte of the hex column or the character it is on, the gaps going to the byte before them.
    Check(Prog_HexByteAt(4, 16, 6) == 0 && Prog_HexByteAt(4, 16, 7.5f) == 0 && Prog_HexByteAt(4, 16, 8.6f) == 1 && Prog_HexByteAt(4, 16, 31) == 8);
    Check(Prog_HexByteAt(4, 16, 56) == 0 && Prog_HexByteAt(4, 16, 60.5f) == 4 && Prog_HexByteAt(4, 16, 100) == 15);
    // Its find takes hex, two digits a byte with or without spaces between bytes, and anything else as text.
    Check(StrIsEqual(Prog_HexQuery(&arena, S("4D 5a")), S("MZ")) && StrIsEqual(Prog_HexQuery(&arena, S("4d5a90")), S("MZ\x90")));
    Check(StrIsEqual(Prog_HexQuery(&arena, S("MZ")), S("MZ")) && StrIsEqual(Prog_HexQuery(&arena, S("abc")), S("abc")) && StrIsEqual(Prog_HexQuery(&arena, S("a bc")), S("a bc")));
    ArenaRelease(&arena);
}

// A big text file's lines counted in steps: each step's first line, its number and the highlighter's state there, across a block comment
// that spans a step's start; and a window's lines from a state.
function void TestTextIndex(TestFileFixture *fixture)
{
    Arena arena = {0};
    u32 *starts = NULL;
    u8 *states = NULL;
    Check(Prog_TextLines(&arena, S("a\n/* b\nc */\nd"), Prog_Syntax_C, 0, &starts, &states) == 4 && starts[1] == 2 && starts[4] == 13 && !states[1] && states[2] && !states[3]);
    Check(StrIsEqual(Prog_WholeLines(S("one\ntwo\nthr"), false), S("one\ntwo\n")) && StrIsEqual(Prog_WholeLines(S("one\ntwo"), true), S("one\ntwo")));
    // 40 bytes a line: a comment opens at line 70000, past the third step's start, and closes at 90000.
    StrBuilder text = {0};
    for (u32 i = 0; i < 100000; ++i) {
        String body = i == 70000 ? S("/* a comment starts") : i == 90000 ? S("   and it ends */") : S("int value = 1; // a line");
        char line[40];
        for (u32 c = 0; c < sizeof(line); ++c) line[c] = c < body.length ? body.value[c] : ' ';
        line[39] = '\n';
        StrBuildStr(&arena, &text, StrMake(line, sizeof(line)));
    }
    String path = Prog_JoinPath(&arena, fixture->path, S("big.c"));
    Check(text.buffer.length == 100000 * 40 && !P_WriteFile(&arena, path, text.buffer).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state));
    state.preview.windowed = true;
    state.preview.path = state.preview.textReadPath = path;
    state.preview.size = text.buffer.length;
    Prog_RequestTextIndex(&state);
    for (u64 start = PlatformNowMicroseconds(); state.preview.textIndexJob && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) Prog_Tick(&state);
    const Prog_TextIndex *index = &state.preview.textIndex;
    Check(index->done && index->lines == 100000 && index->count == 4);
    // Each step's first line starts at or after the step's start, on the 40 bytes of each line.
    for (u64 step = 0; index->done && step < index->count; ++step) {
        u64 number = (step * Prog_TextStep + 39) / 40;
        Check(index->numbers[step] == number && index->offsets[step] == number * 40);
    }
    // The third step starts at line 52429, before the comment; the fourth at 78644, inside it.
    Check(index->count == 4 && !index->states[2] && index->states[3]);
    // Its filter finds the lines it keeps through the whole file, numbered, with where the highlighter is at each.
    String needles[] = { S("comment"), S("ends") };
    u64 numbers[] = { 70000, 90000 };
    for (u32 n = 0; n < CArrayCount(needles); ++n) {
        MemCopy(state.preview.filter.text, needles[n].value, needles[n].length);
        state.preview.filter.length = (u32)needles[n].length;
        ++state.preview.filter.version;
        Prog_RequestTextFind(&state);
        for (u64 start = PlatformNowMicroseconds(); state.preview.textFindJob && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) Prog_Tick(&state);
        const Prog_FoundLines *found = &state.preview.textFind;
        Check(found->done && found->version == state.preview.filter.version && found->count == 1 && !found->cut && found->numbers[0] == numbers[n]);
        Check(found->count == 1 && found->lines[1] == 40 && found->text.length == 40 && (found->states[0] != 0) == (n == 1));
    }
    Prog_Release(&state);
    Check(P__TestRemovePath(fixture, S("big.c"), false));
    ArenaRelease(&arena);
}

// A disk usage scan comes to what the measure does, its folders largest first, its types adding up to the whole, and a treemap inside its rectangle that starts with the root's frame.
function void TestUsage(TestFileFixture *fixture)
{
    P_CancelToken token = {0};
    Prog_TreeTotals tree = {0};
    Check(Prog_MeasureTrees(&fixture->path, 1, &tree, &token));
    P_DirectoryTotals totals = Prog_TreeTotalsTaken(&tree, true);
    Arena kept = {0};
    Prog_UsageProgress progress = {0};
    Prog_Usage usage = {0};
    Check(Prog_ScanUsage(&kept, fixture->path, &progress, &token, &usage) && usage.folderCount == totals.folders + 1);
    const Prog_UsageFolder *root = &usage.folders[0];
    Check(root->bytes == totals.bytes && root->files == totals.files && root->folders == totals.folders && atomic_load(&progress.files) == totals.files);
    b32 sorted = true, inside = false;
    for (u32 child = root->firstChild; child != UINT32_MAX; child = usage.folders[child].nextSibling) {
        u32 next = usage.folders[child].nextSibling;
        if (next != UINT32_MAX && usage.folders[next].bytes > usage.folders[child].bytes) sorted = false;
        if (StrIsEqual(usage.folders[child].name, S("Folder2"))) inside = usage.folders[child].bytes == 5 && usage.folders[child].fileCount == 1;
    }
    // Its own files are all kept, as it has few, and the one in Folder2 is that folder's.
    Check(sorted && inside && !root->restFiles && root->fileCount + 1 == root->files);
    u64 typed = 0, typedFiles = 0, texts = 0;
    for (u32 t = 0; t < usage.typeCount; ++t) {
        typed += usage.types[t].bytes, typedFiles += usage.types[t].files;
        if (t && usage.types[t].bytes > usage.types[t - 1].bytes) sorted = false;
        if (StrIsEqual(usage.types[t].extension, S("txt"))) texts = usage.types[t].bytes;
    }
    Check(sorted && typed == root->bytes && typedFiles == root->files && texts >= 21);
    Prog_UsageCell *cells = NULL;
    u32 count = Prog_UsageLayout(&kept, &usage, 0, (R_Rect){ 0, 0, 400, 300 }, &cells);
    b32 within = count > 1 && cells[0].frame && cells[0].folder == 0;
    for (u32 i = 0; i < count; ++i) within &= cells[i].rect.x0 >= 0 && cells[i].rect.y0 >= 0 && cells[i].rect.x1 <= 400 && cells[i].rect.y1 <= 300 && cells[i].rect.x1 > cells[i].rect.x0;
    Check(within);
    // An item deleted leaves it, a file and then its folder, with the folders it was in made smaller; one it does not have changes nothing.
    u32 folder2 = UINT32_MAX;
    for (u32 child = root->firstChild; child != UINT32_MAX; child = usage.folders[child].nextSibling) if (StrIsEqual(usage.folders[child].name, S("Folder2"))) folder2 = child;
    u64 bytes = root->bytes, files = root->files, folders = root->folders;
    Check(Prog_UsageRemove(&usage, Prog_JoinPath(&kept, fixture->path, S("Folder2/inside.txt"))) == folder2);
    Check(root->bytes == bytes - 5 && root->files == files - 1 && usage.folders[folder2].bytes == 0 && !usage.folders[folder2].fileCount);
    Check(StrIsEqual(Prog_UsageFolderPath(&kept, &usage, folder2), Prog_JoinPath(&kept, fixture->path, S("Folder2"))));
    Check(Prog_UsageRemove(&usage, Prog_JoinPath(&kept, fixture->path, S("Folder2"))) == 0 && root->folders == folders - 1);
    b32 linked = false;
    for (u32 child = root->firstChild; child != UINT32_MAX; child = usage.folders[child].nextSibling) linked |= child == folder2;
    Check(!linked && Prog_UsageRemove(&usage, Prog_JoinPath(&kept, fixture->path, S("missing.txt"))) == UINT32_MAX && root->files == files - 1);
    ArenaRelease(&kept);
}

// The inspector's text is selected with the pointer, a word with a double click and a line with a third, and Ctrl+C copies it rather than the file.
function void TestInspectorSelection(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Selecting"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Selecting"));
    StrBuilder note = {0};
    StrBuildStr(&arena, &note, S("hello world\nsecond line\n"));
    for (u32 i = 0; i < 200; ++i) StrBuildStr(&arena, &note, StrFormat(&arena, "row %u\n", i));
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, folder, S("note.txt")), note.buffer).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 1) {
        Prog_SelectRow(&state, 0, 0);
        state.preview.shown = true;
        state.inspector.hideNumbers = true;
        u64 start = PlatformNowMicroseconds(), now = 1;
        do {
            TestWindowFrame(&state, NULL, 0, now++);
            Prog_Tick(&state);
            P__TestPause();
        } while (!state.preview.lines && PlatformNowMicroseconds() - start < Millions(5));
        // The text view is laid out in the first frame that has it, and its place is known from the next.
        TestWindowFrame(&state, NULL, 0, now++);
        TestWindowFrame(&state, NULL, 0, now++);
        R_Rect rect = state.preview.textRect;
        Check(state.preview.lines && rect.x1 > rect.x0);
        f32 pitch = floorf((f32)Prog_InspectorFontSize + 6.8f + 0.5f), cell = R_TextWidth(&TestUIFont, S("M"));
        f32 x = rect.x0 + floorf(9.6f + 0.5f), y = rect.y0 + floorf(13.6f + 0.5f) + pitch * 0.5f;
        PlatformEvent press[] = { { .kind = PlatformEventKind_MouseMove, .x = x + 0.1f * cell, .y = y }, { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x + 0.1f * cell, .y = y } };
        PlatformEvent drag[] = { { .kind = PlatformEventKind_MouseMove, .x = x + 5.1f * cell, .y = y } };
        PlatformEvent release[] = { { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x + 5.1f * cell, .y = y } };
        TestWindowFrame(&state, press, 2, now++);
        TestWindowFrame(&state, drag, 1, now++);
        TestWindowFrame(&state, release, 1, now++);
        String selected = {0};
        Check(Prog_InspectorSelection(&state, &arena, &selected) && StrIsEqual(selected, S("hello")));
        PlatformEvent copy[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_C, .mods = KeyMod_Control } };
        TestWindowFrame(&state, copy, 1, now++);
        Check(StrIsEqual(TestClipboard, S("hello")));
        // A double click on "world" selects the word, and a third click its line.
        PlatformEvent click[] = { { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x + 8.1f * cell, .y = y }, { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x + 8.1f * cell, .y = y } };
        TestWindowFrame(&state, click, 2, now++);
        TestWindowFrame(&state, click, 2, now++);
        Check(Prog_InspectorSelection(&state, &arena, &selected) && StrIsEqual(selected, S("world")));
        TestWindowFrame(&state, click, 2, now++);
        Check(Prog_InspectorSelection(&state, &arena, &selected) && StrIsEqual(selected, S("hello world\n")));
        // Ctrl+A after a press on the text selects all of it; with the filter on, only the lines it shows are copied.
        PlatformEvent all[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_A, .mods = KeyMod_Control } };
        TestWindowFrame(&state, all, 1, now++);
        Check(Prog_InspectorSelection(&state, &arena, &selected) && StrIsEqual(selected, note.buffer));
        Prog_EditReplace(&state.preview.filter, (const u8 *)"second", 6);
        TestWindowFrame(&state, NULL, 0, now++);
        TestWindowFrame(&state, copy, 1, now++);
        Check(StrIsEqual(TestClipboard, S("second line\n")));
        TestBrowsingCommand(&state, Prog_CommandKind_InspectorRemoveFilter, 0);
        TestWindowFrame(&state, NULL, 0, now++);
        // Holding the pointer below the view while dragging scrolls it on, and the selection with it.
        PlatformEvent below[] = { { .kind = PlatformEventKind_MouseMove, .x = x, .y = rect.y1 + 200 } };
        TestWindowFrame(&state, press, 2, now++);
        TestWindowFrame(&state, below, 1, now++);
        for (u32 i = 0; i < 20; ++i) TestWindowFrame(&state, NULL, 0, now++);
        u32 inView = (u32)((rect.y1 - rect.y0) / pitch);
        Check(inView + 2 < state.preview.lineCount && state.preview.caret > state.preview.lines[inView + 2]);
        TestWindowFrame(&state, release, 1, now++);
        // A press outside the text drops it.
        PlatformEvent away[] = { { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = rect.x0 - 40, .y = y }, { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = rect.x0 - 40, .y = y } };
        TestWindowFrame(&state, away, 2, now++);
        Check(!Prog_InspectorSelection(&state, &arena, &selected));
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Selecting"));
    ArenaRelease(&arena);
}

// A file that changes while the inspector shows it is read again in place: what was selected stays where the text before it is the same.
function void TestInspectorAgain(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Changing"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Changing")), path = Prog_JoinPath(&arena, folder, S("log.txt"));
    Check(!P_WriteFile(&arena, path, S("first line\n")).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 1) {
        Prog_SelectRow(&state, 0, 0);
        state.preview.shown = true;
        String contents[] = { S("first line\n"), S("first line\nsecond line\n"), S("another\nthird line\nand more\n") };
        u64 now = 1;
        for (u32 pass = 0; pass < CArrayCount(contents); ++pass) {
            if (pass) {
                Check(!P_WriteFile(&arena, path, contents[pass]).code);
                state.preview.anchor = 0, state.preview.caret = 5;
                state.preview.submitted = state.preview.took = 0;
                Prog_Reload(&state);
            }
            u64 start = PlatformNowMicroseconds();
            do {
                TestWindowFrame(&state, NULL, 0, now++);
                Prog_Tick(&state);
                P__TestPause();
            } while (!StrIsEqual(state.preview.text, contents[pass]) && PlatformNowMicroseconds() - start < Millions(5));
            Check(StrIsEqual(state.preview.text, contents[pass]) && StrIsEqual(state.preview.path, path));
            Check(state.preview.caret == (pass == 1 ? 5u : 0u) && !state.preview.resetScroll == (pass != 0));
        }
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Changing"));
    ArenaRelease(&arena);
}

// A line that goes on and on, as all of a minified script does, is gone through once rather than every frame, and only what fits the view of it is
// made; it is gone through again as the filter or the text changes, and forgotten once it has been out of sight a while.
function void TestLongLine(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Long"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Long")), path = Prog_JoinPath(&arena, folder, S("all.js"));
    StrBuilder script = {0};
    for (u32 i = 0; i < 4000; ++i) StrBuildStr(&arena, &script, StrFormat(&arena, "if(a%u)return \"x\";", i));
    Check(!P_WriteFile(&arena, path, script.buffer).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 1) {
        Prog_SelectRow(&state, 0, 0);
        state.preview.shown = true;
        u64 now = 1;
        for (u64 start = PlatformNowMicroseconds(); !state.preview.text.length && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
            TestWindowFrame(&state, NULL, 0, now++);
            Prog_Tick(&state);
        }
        Check(StrIsEqual(state.preview.text, script.buffer) && state.preview.lineCount == 1);
        u8 *tokens = ArenaPushArray(&arena, script.buffer.length + 1, u8);
        Prog_SyntaxLine(state.preview.syntax, script.buffer, state.preview.lineStates[0], tokens);
        const u8 *kept = NULL;
        for (u32 pass = 0; pass < 4; ++pass) {
            // Shown as it is, wrapped, filtered, and as it is again.
            state.inspector.wrap = pass == 1;
            if (pass == 2) Prog_EditReplace(&state.preview.filter, (const u8 *)"ret", 3);
            if (pass == 3) {
                state.preview.filter.anchor = 0;
                Prog_EditReplace(&state.preview.filter, NULL, 0);
            }
            for (u32 i = 0; i < 3; ++i) TestWindowFrame(&state, NULL, 0, now++);
            const Prog_LongLine *line = NULL;
            for (u32 i = 0; i < Prog_LongLines; ++i) if (state.inspector.longLines[i].text == state.preview.text.value && state.inspector.longLines[i].drawn == state.ui.frameIndex) line = &state.inspector.longLines[i];
            Check(line && line->length == script.buffer.length && line->look.tokens && !MemCompare(line->look.tokens, tokens, script.buffer.length));
            if (!line) break;
            Check((line->look.tokens != kept) == (pass != 1) && (line->look.matched != NULL) == (pass == 2));
            Check(pass == 1 ? line->look.rows > 100 && line->look.rows == state.preview.rows[1] && line->look.starts[1] > 0 : line->look.rows == 1);
            if (pass == 2) Check(line->look.matched[StrIndexStr(script.buffer, S("ret"), SSF_None).value]);
            kept = line->look.tokens;
            TestWindowFrame(&state, NULL, 0, now++);
            Check(line->look.tokens == kept && line->drawn == state.ui.frameIndex);
            // Its row makes blocks for a few hundred of its 60,000 pieces at most.
            Check(state.ui.frameArena && ArenaPos(&state.frameArena) < (UINT64_C(4) << 20));
        }
        // Out of sight, it is forgotten.
        state.preview.shown = false;
        for (u32 i = 0; i < 3; ++i) TestWindowFrame(&state, NULL, 0, now++);
        for (u32 i = 0; i < Prog_LongLines; ++i) if (state.inspector.longLines[i].unseen) state.inspector.longLines[i].unseen -= Prog_UnseenMicroseconds;
        Prog_DropUnseen(&state);
        for (u32 i = 0; i < Prog_LongLines; ++i) Check(!state.inspector.longLines[i].text && !state.inspector.longLines[i].look.tokens);
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Long"));
    ArenaRelease(&arena);
}

// Which of a listing's files are audio with tags to write is worked out once for it, and anew for the next.
function void TestAudioRows(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Audio"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Audio")), names[] = { S("a.mp3"), S("b.txt"), S("c.flac"), S("d.mp3") };
    for (u32 i = 0; i < 3; ++i) Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, folder, names[i]), S("x")).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 3) {
        Prog_FindAudioRows(&state);
        const u32 *rows = state.tab.directory.audioRows;
        Check(state.tab.directory.audioCount == 2 && rows[0] == 0 && rows[1] == 2);
        Prog_FindAudioRows(&state);
        Check(state.tab.directory.audioRows == rows);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, folder, names[3]), S("x")).code);
        Prog_Reload(&state);
        Check(TestWaitDirectory(&state) && state.tab.directory.count == 4 && !state.tab.directory.audioFound);
        Prog_FindAudioRows(&state);
        Check(state.tab.directory.audioCount == 3 && state.tab.directory.audioRows[2] == 3);
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Audio"));
    ArenaRelease(&arena);
}

// The decoded sound comes in pieces that may cut a frame, which waits for the next, and plays at the volume set as it comes.
function void TestPlayerFrames(void)
{
    Arena arena = {0};
    atomic_uint volume = 50;
    Prog__Player player = { .volume = &volume };
    i16 first[3] = { 1000, -1000, 400 }, second[3] = { -400, 2000, 2000 };
    u64 frames = 0;
    i16 *heard = Prog__PlayerFrames(&player, &arena, StrMake((const char *)first, 6), &frames);
    Check(frames == 1 && heard[0] == 250 && heard[1] == -250 && player.carried == 2);
    atomic_store(&volume, 100u);
    heard = Prog__PlayerFrames(&player, &arena, StrMake((const char *)second, 6), &frames);
    Check(frames == 2 && heard[0] == 400 && heard[1] == -400 && heard[2] == 2000 && heard[3] == 2000 && player.carried == 0);
    heard = Prog__PlayerFrames(&player, &arena, StrMake((const char *)first, 2), &frames);
    Check(frames == 0 && player.carried == 2);
    ArenaRelease(&arena);
}

// A seek goes five seconds either way, and covers already saved are known.
function void TestSeeking(void)
{
    // A seek goes five seconds either way, not before the start nor into the last half second; a length not known has no end.
    Check(Prog_SeekTarget(12000, 60000, true) == 7000 && Prog_SeekTarget(3000, 60000, true) == 0 && Prog_SeekTarget(12000, 60000, false) == 17000);
    Check(Prog_SeekTarget(58000, 60000, false) == 59500 && Prog_SeekTarget(100, 300, false) == 0 && Prog_SeekTarget(58000, 0, false) == 63000);
    // Covers the same as one saved already are told apart from new ones, which are kept.
    u64 seen[3] = {0}, seenCount = 0;
    Check(!Prog_NoteHash(seen, &seenCount, 7) && Prog_NoteHash(seen, &seenCount, 7) && !Prog_NoteHash(seen, &seenCount, 9) && seenCount == 2 && Prog_NoteHash(seen, &seenCount, 9));
}

// A playing video shows the last of the frames decoded whose time has come, those before it being late, and none before the first's.
function void TestVideoFrames(void)
{
    Prog_VideoFrames video = { .fps = 50, .start = 1000 };
    Check(Prog_VideoDue(&video, 0, 4, 999) == UINT64_MAX && Prog_VideoDue(&video, 0, 4, 1000) == 0 && Prog_VideoDue(&video, 0, 4, 1045) == 2);
    Check(Prog_VideoDue(&video, 3, 4, 1100) == 3 && Prog_VideoDue(&video, 4, 4, 2000) == UINT64_MAX);
    // The window wakes as the next frame's time comes, at once for one decoded late, and in a moment for one still on its way.
    Check(Prog_VideoNext(&video, 1, 4, 1005, 7000) == 22000 && Prog_VideoNext(&video, 1, 4, 1030, 7000) == 7000);
    Check(Prog_VideoNext(&video, 4, 4, 1050, 7000) == 37000 && Prog_VideoNext(&video, 4, 4, 2000, 7000) == 11000);
}

// The small pictures along a video's bar come spread over all of it first, then between, each once.
function void TestStripTiles(void)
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

// The small pictures along a video's bar are each of their own place in it, from the keyframe before it and from its very time, in a video whose times
// start far from 0 too; and while the bar is pointed at and dragged, they come over it and what plays goes on, until letting go seeks.
function void TestVideoStrip(TestFileFixture *fixture)
{
    if (!P_ProgramFound(S("ffmpeg")) || !P_ProgramFound(S("ffprobe"))) return;
    Arena arena = {0};
    String created = {0}, said = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Videos"), true, &created).code);
    // Twenty seconds, each brighter than the last by 10, with a keyframe every ten.
    String folder = Prog_JoinPath(&arena, fixture->path, S("Videos")), names[] = { S("it's a 100% clip.mp4"), S("later.ts") };
    for (u32 n = 0; n < CArrayCount(names); ++n) {
        String make[] = { S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("nullsrc=s=160x90:r=10:d=20,format=yuv420p,geq=lum='20+10*floor(T)':cb=128:cr=128"),
                          S("-c:v"), S("mpeg4"), S("-q:v"), S("2"), S("-g"), S("100"), S("-sc_threshold"), S("1000000000"), S("-output_ts_offset"), n ? S("500") : S("0"),
                          Prog_JoinPath(&arena, folder, names[n]) };
        Check(P_RunCommand(&arena, folder, make, CArrayCount(make), 30000, &said, true));
        f64 seconds = 0, fps = 0, start = 0;
        Prog_MediaDetails(&arena, Prog_JoinPath(&arena, folder, names[n]), NULL, &seconds, &fps, &start);
        Check(seconds > 19.5 && seconds < 20.5 && fps == 10 && (n ? start > 400 : start < 1));
        for (b32 exact = false; exact <= true; ++exact) {
            Prog_VideoTiles tiles = { .width = 32, .height = 18, .start = start, .seconds = seconds, .exact = exact, .count = 4 };
            // Halfway and more in, past the second keyframe but for the first, and in an order of their own from the keyframes.
            for (u32 i = 0; i < 4; ++i) tiles.tiles[i] = exact ? (u8)(57 + i) : (u8[]){ 90, 12, 99, 55 }[i];
            // A recording without an index has no keyframes to go to.
            b32 read = Prog_ReadVideoTiles(&arena, Prog_JoinPath(&arena, folder, names[n]), &tiles, NULL);
            Check((read && tiles.count == 4) || (n && !exact));
            for (u32 i = 0; i < tiles.count; ++i) {
                f64 at = ((f64)tiles.tiles[i] + 0.5) * seconds / Prog_StripTiles;
                i32 brightness = (i32)((20 + 10 * floor(exact ? at : at < 10 ? 0 : 10) - 16) * 255.0 / 219.0), is = (i32)(tiles.pixels[(u64)i * 32 * 18 + 9 * 32 + 16] & 0xFF);
                Check(is > brightness - 6 && is < brightness + 6);
            }
        }
    }
    Prog_VideoTiles none = { .width = 32, .height = 18, .seconds = 20, .count = 4 };
    Check(!Prog_ReadVideoTiles(&arena, Prog_JoinPath(&arena, folder, S("nowhere.mp4")), &none, NULL) && !none.count);

    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 2) {
        u64 now = 1000000;
        state.preview.shown = true;
        Prog_SelectRow(&state, 0, 0);
        UI_Key seekKey = UI_KeyFromStr(Prog_PanelKeySeed(state.panels[0].id), S("VideoSeek"));
        for (u64 start = PlatformNowMicroseconds(); (!state.preview.image || state.preview.job || !UI_Find(seekKey)) && PlatformNowMicroseconds() - start < Millions(10); P__TestPause()) {
            TestWindowFrame(&state, NULL, 0, now += 20000);
            Prog_Tick(&state);
        }
        TestWindowFrame(&state, NULL, 0, now += 20000);
        UI_Block *bar = UI_Find(seekKey);
        Check(bar && bar->rect.x1 - bar->rect.x0 > 50);
        Check(!state.player.strip.hash);
        if (bar) {
            // Nothing is read until the pointer comes; then all of it is, and the one it rests at from its very time.
            f32 x = bar->rect.x0 + (bar->rect.x1 - bar->rect.x0) * 0.755f, y = (bar->rect.y0 + bar->rect.y1) * 0.5f;
            PlatformEvent over = { .kind = PlatformEventKind_MouseMove, .x = x, .y = y }, press = { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x, .y = y };
            PlatformEvent release = { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x, .y = y };
            TestWindowFrame(&state, &over, 1, now += 20000);
            b32 whole = false;
            for (u64 start = PlatformNowMicroseconds(); !whole && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) {
                TestWindowFrame(&state, NULL, 0, now += 20000);
                Prog_Tick(&state);
                whole = state.player.strip.states[75] == Prog_StripTile_Exact;
                for (u32 i = 0; i < Prog_StripTiles; ++i) whole &= state.player.strip.states[i] == Prog_StripTile_Near || state.player.strip.states[i] == Prog_StripTile_Exact;
            }
            Check(whole && state.player.strip.texture.u64[0] && state.player.strip.width == 240 && !state.player.strip.coarse);
            // Pressing and dragging changes nothing in the picture; letting go seeks there.
            TestWindowFrame(&state, &press, 1, now += 20000);
            TestWindowFrame(&state, NULL, 0, now += 20000);
            Check(state.player.scrubbing && !state.player.videoJob && !state.player.videoTexture.u64[0]);
            TestWindowFrame(&state, &release, 1, now += 20000);
            Check(!state.player.scrubbing && state.player.videoJob && state.player.videoWaiting && state.player.videoClock > 14500 && state.player.videoClock < 15700 && !state.player.videoTexture.u64[0]);
            Prog_StopPlayer(&state);
            // Another item's strip is another.
            Prog_SelectRow(&state, 1, 0);
            TestWindowFrame(&state, NULL, 0, now += 20000);
            Check(!state.player.strip.texture.u64[0] && !state.player.strip.states[75]);
        }
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Videos"));
    ArenaRelease(&arena);
}

// A progressive JPEG of one color, orange, `width` by `height`, its brightness and its two colors given in passes of their own as mozjpeg does, so
// that the first alone is gray, and padded to `size` bytes.
function String TestFlatJpeg(Arena *arena, u32 width, u32 height, u64 size)
{
    StrBuilder out = {0};
    local_persist const u8 head[] = { 0xFF, 0xD8, 0xFF, 0xDB, 0, 67, 0 };
    StrBuildStr(arena, &out, StrMake((const char *)head, sizeof(head)));
    for (u32 i = 0; i < 64; ++i) StrBuildChar(arena, &out, 4);
    u8 frame[] = { 0xFF, 0xC2, 0, 17, 8, (u8)(height >> 8), (u8)height, (u8)(width >> 8), (u8)width, 3, 1, 0x11, 0, 2, 0x11, 0, 3, 0x11, 0 };
    StrBuildStr(arena, &out, StrMake((const char *)frame, sizeof(frame)));
    // For the averages, 0 is the bit 0 and eight bits' worth follow 10; for the detail, the bit 0 ends a square with none.
    local_persist const u8 codes[] = { 0xFF, 0xC4, 0, 21, 0x00, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8,
                                       0xFF, 0xC4, 0, 20, 0x10, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    StrBuildStr(arena, &out, StrMake((const char *)codes, sizeof(codes)));
    u64 squares = (u64)((width + 7) / 8) * ((height + 7) / 8), bytes = (squares + 9 + 7) / 8;
    // 128, -128 and 200 in the first square, which the rest go on with.
    local_persist const u8 first[3][2] = { { 0xA0, 0x00 }, { 0x9F, 0xC0 }, { 0xB2, 0x00 } };
    for (u32 pass = 0; pass < 6; ++pass) {
        u32 color = pass % 3;
        u8 scan[] = { 0xFF, 0xDA, 0, 8, 1, (u8)(color + 1), 0, pass < 3 ? 0 : 1, pass < 3 ? 0 : 63, 0 };
        StrBuildStr(arena, &out, StrMake((const char *)scan, sizeof(scan)));
        for (u64 i = 0; i < bytes; ++i) StrBuildChar(arena, &out, pass < 3 && i < 2 ? (char)first[color][i] : 0);
    }
    StrBuildStr(arena, &out, S("\xFF\xD9"));
    while (out.buffer.length < size) StrBuildChar(arena, &out, 0);
    return out.buffer;
}

function b32 TestIsOrange(u32 pixel) { return (pixel & 0xFF) > 235 && ((pixel >> 8) & 0xFF) > 125 && ((pixel >> 8) & 0xFF) < 160 && ((pixel >> 16) & 0xFF) < 100 && pixel >> 24 == 255; }

// A large photo shows roughly at first, where it will show, zoomed and moved as it is meanwhile, and whole once it is read; going on to the next
// before that leaves the first unread.
function void TestDraft(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Photos"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Photos")), first = Prog_JoinPath(&arena, folder, S("a.jpg")), second = Prog_JoinPath(&arena, folder, S("b.jpg"));
    i32 width = 2816, height = 2240, shownWidth = 0, shownHeight = 0;
    String photo = TestFlatJpeg(&arena, (u32)width, (u32)height, 600000), quick = Prog_JoinPath(&arena, folder, S("c.jpg"));
    Check(!P_WriteFile(&arena, first, photo).code && !P_WriteFile(&arena, second, photo).code && !P_WriteFile(&arena, quick, TestFlatJpeg(&arena, 640, 480, 600000)).code);
    P_Image image = {0};
#if defined(_WIN32)
    u32 colored = 0;
    Check(P__JpegPasses(photo, &colored) == 6 && colored == 2);
    Check(P__JpegPasses(StrFromTo(photo, 0, 10000), &colored) == 1 && colored == UINT32_MAX);
    Check(!P__JpegPasses(S("a text file"), &colored) && !P__JpegPasses((String){0}, &colored));
#else
    // Here a rough copy is the thumbnail the system keeps, or one that libjpeg-turbo reads small.
    const char *previous = getenv("XDG_CACHE_HOME");
    String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
    setenv("XDG_CACHE_HOME", P__FilePathCString(&arena, Prog_JoinPath(&arena, fixture->path, S("Thumbnails"))), 1);
    Check(P_LoadImageDraft(&arena, first, Prog_DraftSide, &image, &shownWidth, &shownHeight) == P__TurboLoaded() && (!P__TurboLoaded() || image.width == width / 2));
    if (P__TurboLoaded()) {
        // One cut short shows as far as it goes, one that is no picture past its start does not, and at every size it is the same picture.
        i32 readWidth = 0, readHeight = 0;
        u32 *pixels = P__ReadJpeg(StrFromTo(photo, 0, 60000), 100, &readWidth, &readHeight, &shownWidth, &shownHeight);
        Check(pixels && readWidth == width / 8 && readHeight == height / 8 && shownWidth == width);
        free(pixels);
        Check(!P__ReadJpeg(S("\xFF\xD8\xFFno picture"), 100, &readWidth, &readHeight, &shownWidth, &shownHeight));
        for (i32 side = width; side > 200; side /= 2) {
            pixels = P__ReadJpeg(photo, side, &readWidth, &readHeight, &shownWidth, &shownHeight);
            Check(pixels && readWidth >= side && readWidth < side * 2 + 8 && TestIsOrange(pixels[0]) && TestIsOrange(pixels[(u64)readWidth * (u64)readHeight - 1]));
            free(pixels);
        }
        // Without the library stb_image reads it.
        void *(*open)(void) = P__turbo.open;
        P__turbo.open = NULL;
        Check(P_LoadImageFile(&arena, first, Prog_PreviewImageSide, &image, &shownWidth, &shownHeight) && image.width == width && TestIsOrange(image.pixels[0]));
        P__turbo.open = open;
    }
    Check(P_LoadFileThumbnail(&arena, first, P_FileKind_File, 500, true, NULL, &image) && P_LoadFileThumbnail(&arena, second, P_FileKind_File, 200, true, NULL, &image));
#endif
    Check(P_LoadImageDraft(&arena, first, Prog_DraftSide, &image, &shownWidth, &shownHeight) && shownWidth == width && shownHeight == height && image.width < width);
    Check(image.pixels && TestIsOrange(image.pixels[0]) && TestIsOrange(image.pixels[(u64)image.width * (u64)image.height - 1]));
    Check(!P_LoadImageDraft(&arena, quick, Prog_DraftSide, &image, &shownWidth, &shownHeight));
    Check(P_LoadImageFile(&arena, first, Prog_PreviewImageSide, &image, &shownWidth, &shownHeight) && image.width == width && image.height == height && TestIsOrange(image.pixels[0]));

    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 3) {
        u64 now = 1;
        state.preview.shown = true;
        // The first, the second with the first gone through on the way, and that one again after it was let go of out of sight.
        for (u32 pass = 0; pass < 3; ++pass) {
            if (pass == 0) Prog_SelectRow(&state, 0, 0);
            if (pass == 2) {
                state.preview.shown = false;
                Prog_DropUnseen(&state);
                Check(state.preview.unseen);
                state.preview.unseen -= Prog_UnseenMicroseconds;
                Prog_DropUnseen(&state);
                Check(state.preview.dropped && !state.preview.texture.u64[0]);
                state.preview.shown = true;
            }
            for (u64 start = PlatformNowMicroseconds(); !state.preview.draft && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) {
                TestWindowFrame(&state, NULL, 0, now++);
                Prog_Tick(&state);
            }
            Check(state.preview.draft && state.preview.image && state.preview.texture.u64[0] && state.preview.textureWidth < width && state.preview.imageWidth == width && state.preview.imageHeight == height);
            Check(state.preview.job && !Prog_PreviewComing(&state));
            if (pass == 0) {
                Prog_SelectRow(&state, 1, 0);
                TestWindowFrame(&state, NULL, 0, now++);
                Check(state.preview.job && !state.preview.draft && state.preview.image && Prog_PreviewComing(&state));
                continue;
            }
            state.preview.imageScaleMode = Prog_ImageScale_Custom;
            state.preview.imageScale = 2;
            state.preview.imagePan = (UI_Vec2){ 100, -50 };
            TestWindowFrame(&state, NULL, 0, now++);
            for (u64 start = PlatformNowMicroseconds(); state.preview.job && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) {
                TestWindowFrame(&state, NULL, 0, now++);
                Prog_Tick(&state);
            }
            TestWindowFrame(&state, NULL, 0, now++);
            Check(!state.preview.job && !state.preview.draft && !state.preview.dropped && state.preview.image && state.preview.textureWidth == width && state.preview.textureHeight == height);
            Check(state.preview.imageScaleMode == Prog_ImageScale_Custom && state.preview.imageScale == 2 && state.preview.imagePan.x == 100 && state.preview.imagePan.y == -50 && TestEndsWith(state.preview.path, S("b.jpg")));
        }
        // One read nearly at once shows whole from the start.
        Prog_SelectRow(&state, 2, 0);
        for (u64 start = PlatformNowMicroseconds(); (!TestEndsWith(state.preview.path, S("c.jpg")) || state.preview.job) && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) {
            TestWindowFrame(&state, NULL, 0, now++);
            Prog_Tick(&state);
            Check(!state.preview.draft);
        }
        Check(state.preview.image && state.preview.textureWidth == 640);
    }
    Prog_Release(&state);
#if !defined(_WIN32)
    if (saved.length) setenv("XDG_CACHE_HOME", P__FilePathCString(&arena, saved), 1);
    else unsetenv("XDG_CACHE_HOME");
    TestRemoveTree(&arena, fixture, S("Thumbnails"));
#endif
    TestRemoveTree(&arena, fixture, S("Photos"));
    ArenaRelease(&arena);
}

// A large picture goes a while after its inspector closes, or its tab is left, and is read again in its place as it shows; what is known of it
// and how it was zoomed and moved stay. A small one stays, and so do thumbnails until none of their size shows.
function void TestUnseen(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Unseen"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Unseen"));
    // An uncompressed bitmap, whose bytes say how large it is.
    i32 width = 1400, height = 1000;
    u64 row = ((u64)width * 3 + 3) / 4 * 4, size = 54 + row * (u64)height;
    u8 *bitmap = ArenaPushArray(&arena, size, u8);
    bitmap[0] = 'B', bitmap[1] = 'M', bitmap[10] = 54, bitmap[14] = 40, bitmap[26] = 1, bitmap[28] = 24;
    MemCopy(bitmap + 2, &(u32){ (u32)size }, 4);
    MemCopy(bitmap + 18, &width, 4);
    MemCopy(bitmap + 22, &height, 4);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, folder, S("large.bmp")), StrMake((const char *)bitmap, size)).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state) && state.tab.directory.count == 1) {
        Prog_SelectRow(&state, 0, 0);
        state.preview.shown = true;
        u64 now = 1;
        // Loaded, let go of with the inspector closed, and loaded again; then the same with another tab over it.
        for (u32 pass = 0; pass < 3; ++pass) {
            for (u64 start = PlatformNowMicroseconds(); !state.preview.texture.u64[0] && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
                TestWindowFrame(&state, NULL, 0, now++);
                Check(!pass || (state.preview.image && state.preview.imageWidth == width));
                Prog_Tick(&state);
            }
            Check(state.preview.texture.u64[0] && !state.preview.dropped && !state.preview.job && state.preview.held == (u64)width * (u64)height * 4);
            if (pass) Check(state.preview.imageScaleMode == Prog_ImageScale_Custom && state.preview.imageScale == 3 && state.preview.imagePan.x == 5);
            state.preview.imageScaleMode = Prog_ImageScale_Custom, state.preview.imageScale = 3, state.preview.imagePan.x = 5;
            Prog_DropUnseen(&state);
            Check(!state.preview.unseen);
            u64 *since = &state.preview.unseen;
            const R_TextureHandle *texture = &state.preview.texture;
            const b32 *dropped = &state.preview.dropped;
            if (pass == 0) {
                state.preview.shown = false;
            } else if (pass == 1) {
                TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
                Check(state.panel.tabCount == 2 && state.panel.activeTab == 1);
                since = &state.panel.tabs[0].preview.unseen, texture = &state.panel.tabs[0].preview.texture, dropped = &state.panel.tabs[0].preview.dropped;
            } else {
                break;
            }
            Prog_DropUnseen(&state);
            Check(*since && texture->u64[0] && state.wakeAt);
            *since -= Prog_UnseenMicroseconds;
            Prog_DropUnseen(&state);
            Check(!*since && !texture->u64[0] && *dropped);
            if (pass == 0) state.preview.shown = true;
            else TestBrowsingCommand(&state, Prog_CommandKind_TabSelectPrev, 0);
        }
        // Small, it stays.
        state.preview.held = 4096, state.preview.shown = false;
        Prog_DropUnseen(&state);
        Check(!state.preview.unseen && state.preview.texture.u64[0]);

        Prog_ThumbnailSlot *slot = Prog__ThumbnailSlot(&state, 256);
        Prog_DropUnseenThumbnails(&state);
        Check(slot->atlas.size == 256 && !slot->unseen);
        state.ui.frameIndex += 2;
        Prog_DropUnseenThumbnails(&state);
        Check(slot->atlas.size == 256 && slot->unseen);
        slot->unseen -= Prog_UnseenMicroseconds;
        Prog_DropUnseenThumbnails(&state);
        Check(!slot->atlas.size && !slot->unseen);
    }
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Unseen"));
    ArenaRelease(&arena);
}

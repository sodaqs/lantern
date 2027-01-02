// Program/Core/: the commands' queue, the keys that edit text, the saved lists, and icons and thumbnails.

function void TestProgramCommands(void)
{
    Prog_State state = {0};
    Prog_Entry entries[8] = {0};
    state.tab.directory.entries = entries;
    state.tab.directory.count = CArrayCount(entries);
    Prog_ApplyFilter(&state, false);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, 7, 1, 0);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, 3, 1, 1);
    Check(state.tab.hasFocus && state.tab.focusedRow == 0 && !entries[7].selected);
    Check(state.commandFirst->row == 7 && state.commandLast->row == 3);
    Check(Prog_ProcessCommands(&state));
    Check(state.tab.hasFocus && state.tab.focusedRow == 3 && entries[3].selected && !entries[7].selected);
    Check(state.commandFirst == NULL && state.commandLast == NULL && !Prog_ProcessCommands(&state));
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, 100, 1, 0);
    Check(Prog_ProcessCommands(&state));
    Check(state.tab.hasFocus && state.tab.focusedRow == 3 && entries[3].selected);
    Check(state.commandFirst == NULL && state.commandLast == NULL);
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, 2, 1, 3);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, 7, 1, 1);
    Check(state.commandFirst->row == 7 && state.commandLast->row == 2);
    Check(Prog_ProcessCommands(&state) && state.tab.focusedRow == 2 && entries[2].selected && !entries[7].selected);
    ArenaClear(&state.frameArena);
    state.panel.pageRows = 4;
    Prog_QueueCommand(&state, Prog_CommandKind_ScrollScrollSelectDown, 0, 0, 0);
    Check(Prog_ProcessCommands(&state) && state.tab.focusedRow == 5 && entries[5].selected && !entries[2].selected);
    Prog_QueueCommand(&state, Prog_CommandKind_ScrollScrollSelectDown, 0, 0, 0);
    Check(Prog_ProcessCommands(&state) && state.tab.focusedRow == 7);
    Prog_QueueCommand(&state, Prog_CommandKind_ScrollScrollSelectUp, 0, 0, 0);
    Check(Prog_ProcessCommands(&state) && state.tab.focusedRow == 4);
    ArenaRelease(&state.frameArena);
    ArenaRelease(&state.tab.viewArena);
}

// Ctrl+Backspace and Ctrl+Delete delete a word, Ctrl+Left and Ctrl+Right step over one, and Shift extends the selection.
// Undo takes back a run of typing at once, Redo brings it again, and Uppercase keeps the selection.
function void TestTextEditWords(void)
{
    local_persist Prog_State state;
    Prog_TextEdit edit = {0};
    String text = S("open some/folder now");
    Prog_EditReplace(&edit, (const u8 *)text.value, (u32)text.length);
    PlatformEvent key = { .kind = PlatformEventKind_KeyDown, .key = Key_Backspace, .mods = KeyMod_Control };
    Check(Prog_EditKey(&state, &edit, &key) && StrIsEqual(Prog_EditText(&edit), S("open some/folder ")));
    Check(Prog_EditKey(&state, &edit, &key) && StrIsEqual(Prog_EditText(&edit), S("open some/")));
    key.key = Key_Left;
    Check(Prog_EditKey(&state, &edit, &key) && edit.cursor == 5 && edit.anchor == 5);
    key.mods = KeyMod_Control | KeyMod_Shift;
    key.key = Key_Right;
    Check(Prog_EditKey(&state, &edit, &key) && edit.cursor == 9 && edit.anchor == 5);
    key.mods = 0;
    key.key = Key_Home;
    Check(Prog_EditKey(&state, &edit, &key) && edit.cursor == 0);
    key.mods = KeyMod_Control;
    key.key = Key_Delete;
    Check(Prog_EditKey(&state, &edit, &key) && StrIsEqual(Prog_EditText(&edit), S(" some/")));

    Prog_TextEdit typed = {0};
    Prog_EditInsert(&typed, 'a');
    Prog_EditInsert(&typed, 'b');
    PlatformEvent undo = { .kind = PlatformEventKind_KeyDown, .key = Key_Z, .mods = KeyMod_Control };
    PlatformEvent redo = { .kind = PlatformEventKind_KeyDown, .key = Key_Z, .mods = KeyMod_Control | KeyMod_Shift };
    Check(Prog_EditKey(&state, &typed, &undo) && !typed.length);
    Check(Prog_EditKey(&state, &typed, &redo) && StrIsEqual(Prog_EditText(&typed), S("ab")) && typed.cursor == 2);
    PlatformEvent back = { .kind = PlatformEventKind_KeyDown, .key = Key_Backspace };
    Check(Prog_EditKey(&state, &typed, &back) && StrIsEqual(Prog_EditText(&typed), S("a")));
    Check(Prog_EditKey(&state, &typed, &undo) && StrIsEqual(Prog_EditText(&typed), S("ab")));
    typed.anchor = 0;
    Check(Prog_EditCommand(&typed, Prog_CommandKind_TextUppercase) && StrIsEqual(Prog_EditText(&typed), S("AB")) && typed.anchor == 0 && typed.cursor == 2);
    // Ctrl+W takes a path's last part, then the separator and the part before it, as fish's does.
    Prog_TextEdit path = {0};
    Prog_EditReplace(&path, (const u8 *)"C:/images/exec-ce7b.png", 23);
    Check(Prog_EditCommand(&path, Prog_CommandKind_TextDeleteLeftToSpace) && StrIsEqual(Prog_EditText(&path), S("C:/images/exec-ce7b.")));
    Check(Prog_EditCommand(&path, Prog_CommandKind_TextDeleteLeftToSpace) && StrIsEqual(Prog_EditText(&path), S("C:/images/")));
    Check(Prog_EditCommand(&path, Prog_CommandKind_TextDeleteLeftToSpace) && StrIsEqual(Prog_EditText(&path), S("C:/")));
    // Keys the boxes do not take go on to the browser.
    PlatformEvent letter = { .kind = PlatformEventKind_KeyDown, .key = Key_J };
    Check(!Prog_EditKey(&state, &typed, &letter));

    // The terminal's editing commands, from the caret in "copy of report.txt" after "of"; they have no keys of their own.
    Prog_TextEdit line = {0};
    Prog_EditReplace(&line, (const u8 *)"copy of report.txt", 18);
    line.cursor = line.anchor = 7;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextDeleteLeftToSpace) && StrIsEqual(Prog_EditText(&line), S("copy  report.txt")) && line.cursor == 5);
    line.cursor = line.anchor = line.length;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextMoveLeft) && line.cursor == line.length - 1);
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextSwapCharacters) && StrIsEqual(Prog_EditText(&line), S("copy  report.ttx")) && line.cursor == line.length);
    line.cursor = line.anchor = 6;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextDeleteToEnd) && StrIsEqual(Prog_EditText(&line), S("copy  ")) && line.cursor == 6);
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextDeleteToStart) && !line.length && line.cursor == 0);
    Prog_EditReplace(&line, (const u8 *)"big red ball", 12);
    line.cursor = line.anchor = 4;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextSwapWords) && StrIsEqual(Prog_EditText(&line), S("red big ball")) && line.cursor == 7);
    // At a word's end, the case commands change the next one.
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextCapitalizeWord) && StrIsEqual(Prog_EditText(&line), S("red big Ball")) && line.cursor == 12);
    line.cursor = line.anchor = 4;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextUppercaseWord) && StrIsEqual(Prog_EditText(&line), S("red BIG Ball")) && line.cursor == 7);
    line.cursor = line.anchor = 0;
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextDeleteRightWord) && StrIsEqual(Prog_EditText(&line), S(" BIG Ball")));
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextMoveRightWord) && line.cursor == 4);
    Check(Prog_EditCommand(&line, Prog_CommandKind_TextLowercaseWord) && StrIsEqual(Prog_EditText(&line), S(" BIG ball")));
    // Ctrl+A selects all, and the Emacs keys go on to the browser, as Ctrl+B to the sidebar and Alt+F to its filter.
    PlatformEvent selectAll = { .kind = PlatformEventKind_KeyDown, .key = Key_A, .mods = KeyMod_Control };
    Check(Prog_EditKey(&state, &line, &selectAll) && line.anchor == 0 && line.cursor == line.length);
    PlatformEvent emacs[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_B, .mods = KeyMod_Control }, { .kind = PlatformEventKind_KeyDown, .key = Key_F, .mods = KeyMod_Alt },
                              { .kind = PlatformEventKind_KeyDown, .key = Key_T, .mods = KeyMod_Control }, { .kind = PlatformEventKind_KeyDown, .key = Key_E, .mods = KeyMod_Control } };
    for (u32 i = 0; i < CArrayCount(emacs); ++i) Check(!Prog_EditKey(&state, &line, &emacs[i]));
}

// A language file translates by the English text, keeps a translation's conversions only where they match, and a custom file of a
// built-in language's name adds to it; English again takes them all away.
function void TestLanguages(void)
{
    Prog_State state = {0};
    Check(Prog__SameConversions(S("%u of %S"), S("%S? no %u")) == false && Prog__SameConversions(S("%u files, 100%%"), S("%u fichiers")));
    Prog_UseLanguage(&state, S("English"));
    Prog_AddLanguageText(S("# comment\nOpen\n= Ouvrir\n\n%u muted\n= %S muet\nEmpty\n= \nDone\n= Fini\n"));
    Check(StrIsEqual(Tr("Open"), S("Ouvrir")) && StrIsEqual(Tr("Done"), S("Fini")) && StrIsEqual(Tr("Empty"), S("Empty")));
    Check(!strcmp(TrF("%u muted"), "%u muted"));
    // Counted texts take the form for their count, English's without a translation, and a line break is written as one.
    Check(!strcmp(TrN(1, "%u file", "%u files"), "%u file") && !strcmp(TrN(2, "%u file", "%u files"), "%u files"));
    Prog_AddLanguageText(S("%u files\n= %u f1 | %u f2 | %u f5\n%u rows\n= %u r1 | %S r2\nTwo\\nlines\n= Deux\\nlignes\n"));
    Check(!strcmp(TrN(1, "%u file", "%u files"), "%u f1") && !strcmp(TrN(22, "%u file", "%u files"), "%u f2") && !strcmp(TrN(12, "%u file", "%u files"), "%u f5"));
    Check(!strcmp(TrN(21, "%u file", "%u files"), "%u f1") && !strcmp(TrN(3, "%u row", "%u rows"), "%u rows"));
    Check(StrIsEqual(Tr("Two\nlines"), S("Deux\nlignes")));
    // A language's rule picks the form: one for every count, 0 counted as one, or Polish's three, where 21 takes the many form.
    Prog_AddLanguageText(S("%u files\n= %u f\n"));
    Check(!strcmp(TrN(1, "%u file", "%u files"), "%u f") && !strcmp(TrN(7, "%u file", "%u files"), "%u f"));
    Prog_AddLanguageText(S("# plural: french\n%u files\n= %u f1 | %u fn\n"));
    Check(!strcmp(TrN(0, "%u file", "%u files"), "%u f1") && !strcmp(TrN(2, "%u file", "%u files"), "%u fn"));
    Prog_AddLanguageText(S("# plural: polish\n%u files\n= %u p1 | %u p2 | %u p5\n"));
    Check(!strcmp(TrN(1, "%u file", "%u files"), "%u p1") && !strcmp(TrN(22, "%u file", "%u files"), "%u p2") && !strcmp(TrN(21, "%u file", "%u files"), "%u p5"));
    Check(!strcmp(TrN(12, "%u file", "%u files"), "%u p5") && !strcmp(TrN(0, "%u file", "%u files"), "%u p5"));
    Prog_UseLanguage(&state, (String){0});
    Check(Prog_LanguagePlural == Prog_Plural_Forms);
    Check(StrIsEqual(Tr("Open"), S("Open")));
    // The menu items kept by their text follow the language shown, and are saved in English.
    {
        String pins[] = { S("Open"), S("Unknown Shell Item") };
        Prog_SetList(&state.menu.pinArena, &state.menu.pins, pins, CArrayCount(pins));
        Prog_ShowLanguage(&state, S("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"));
        Check(StrIsEqual(state.menu.pins.v[0], Tr("Open")) && !StrIsEqual(state.menu.pins.v[0], S("Open")) && StrIsEqual(state.menu.pins.v[1], S("Unknown Shell Item")));
        Check(StrIsEqual(Prog_Untr(state.menu.pins.v[0]), S("Open")));
        // Sizes take the language's units and decimal mark.
        Check(StrIsEqual(Prog_FormatSize(&state.frameArena, 1536), S("1,5 \u041A\u0411")));
        Prog_ShowLanguage(&state, (String){0});
        Check(StrIsEqual(state.menu.pins.v[0], S("Open")) && StrIsEqual(Prog_FormatSize(&state.frameArena, 1536), S("1.5 kB")));
        Prog_SetList(&state.menu.pinArena, &state.menu.pins, NULL, 0);
    }
    Check(Prog_LanguageIsCustom(S("Mine")) && !Prog_LanguageIsCustom(S("english")) && !Prog_LanguageIsCustom((String){0}) && !Prog_LanguageIsCustom(S("Русский")));
    Prog_UseLanguage(&state, S("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"));
    Check(StrIsEqual(Tr("Done"), S("\u0413\u043E\u0442\u043E\u0432\u043E")) && !StrIsEqual(Tr("Language"), S("Language")));
    String made = Prog_LanguageTemplate(&state.frameArena, S("Mine"));
    Check(TestEndsWith(StrFromTo(made, 0, (i64)StrIndexChar(made, '\n', SSF_None).value), S("Mine")) && Prog_ContainsFolded(made, S("Done\n= \u0413\u043E\u0442\u043E\u0432\u043E\n")));
    Prog_UseLanguage(&state, (String){0});
    ArenaRelease(&state.menu.pinArena);
    ArenaRelease(&state.frameArena);
}

// Panels zoomed to different tiers keep each tier's thumbnails, frame after frame, rather than taking one slot from each other.
function void TestThumbnailSlots(void)
{
    Prog_State state = {0};
    state.icons.size = 16;
    for (u64 frame = 1; frame < 4; ++frame) {
        state.ui.frameIndex = frame;
        Prog_ThumbnailSlot *lower = Prog__ThumbnailSlot(&state, 192), *large = Prog__ThumbnailSlot(&state, 384);
        Check(lower != large && lower->atlas.size == 192 && large->atlas.size == 384);
        if (frame == 1) MapsPut(&lower->arena, lower->map, S("kept"), ((Prog_Icon){ .state = Prog_IconState_Loaded }));
        Check(MapsGetPtrNull(lower->map, S("kept")) != NULL);
    }
    // A third tier, as while a panel zooms, takes the free slot, and a fourth the one drawn from longest ago, whose picture shows meanwhile.
    state.ui.frameIndex = 4;
    Prog__ThumbnailSlot(&state, 384);
    Prog_ThumbnailSlot *third = Prog__ThumbnailSlot(&state, 512);
    Check(Prog__ThumbnailElsewhere(&state, third, S("kept")) != NULL);
    state.ui.frameIndex = 5;
    Prog__ThumbnailSlot(&state, 512);
    Prog__ThumbnailSlot(&state, 384);
    Check(Prog__ThumbnailSlot(&state, 768)->atlas.size == 768 && !Prog__ThumbnailElsewhere(&state, NULL, S("kept")));
    // Four panels at four tiers: the fourth takes a slot once, and the tier it took it from borrows the nearest from then on, so that none starts over every frame.
    for (u64 frame = 6; frame < 10; ++frame) {
        state.ui.frameIndex = frame;
        Prog_ThumbnailSlot *slots[4] = { Prog__ThumbnailSlot(&state, 384), Prog__ThumbnailSlot(&state, 512), Prog__ThumbnailSlot(&state, 768), Prog__ThumbnailSlot(&state, 192) };
        u32 own = (slots[0]->atlas.size == 384) + (slots[1]->atlas.size == 512) + (slots[2]->atlas.size == 768);
        if (frame == 7) MapsPut(&slots[3]->arena, slots[3]->map, S("fourth"), ((Prog_Icon){ .state = Prog_IconState_Loaded }));
        if (frame > 6) Check(slots[3]->atlas.size == 192 && own == 2);
        if (frame > 7) Check(MapsGetPtrNull(slots[3]->map, S("fourth")) != NULL);
    }
    // Three panels, one of which zooms to a new tier: within a few frames each has its own again.
    for (u64 frame = 10; frame < 16; ++frame) {
        state.ui.frameIndex = frame;
        Prog_ThumbnailSlot *a = Prog__ThumbnailSlot(&state, 128), *b = Prog__ThumbnailSlot(&state, 256), *c = Prog__ThumbnailSlot(&state, frame < 12 ? 512 : 1024);
        if (frame > 13) Check(a->atlas.size == 128 && b->atlas.size == 256 && c->atlas.size == 1024);
    }
    // A tier that borrowed long ago, coming back, takes a slot of its own rather than borrowing again.
    state.ui.frameIndex = 16;
    Prog__ThumbnailSlot(&state, 128), Prog__ThumbnailSlot(&state, 256), Prog__ThumbnailSlot(&state, 1024);
    Check(Prog__ThumbnailSlot(&state, 192)->atlas.size == 192);
    // The list icons' size is not a tier of its own.
    state.ui.frameIndex = 20;
    state.icons.size = 64;
    Check(Prog__ThumbnailSlot(&state, 64)->atlas.size == 96);
    for (u32 i = 0; i < Prog_ThumbnailSlots; ++i) ArenaRelease(&state.icons.thumbnailSlots[i].arena);
    // A picture fitted to its cell's width is measured by the rows it covers; an icon short of the sides, or a picture filling the
    // cell, is drawn square.
    u32 pixels[8 * 8] = {0};
    for (u32 y = 2; y < 6; ++y) for (u32 x = 0; x < 8; ++x) pixels[y * 8 + x] = 0xFF000000u;
    Prog_Icon icon = { .uv = { 0, 0, 0.5f, 0.5f } };
    Prog__MeasurePicture(&icon, pixels, 8);
    Check(icon.aspect == 2 && icon.pictureUv.y0 == 0.125f && icon.pictureUv.y1 == 0.375f && icon.pictureUv.x1 == 0.5f);
    pixels[3 * 8] = pixels[3 * 8 + 7] = pixels[4 * 8] = pixels[4 * 8 + 7] = 0;
    Prog__MeasurePicture(&icon, pixels, 8);
    Check(icon.aspect == 0 && icon.pictureUv.y1 == 0.5f);
    for (u32 i = 0; i < 8 * 8; ++i) pixels[i] = 0xFF000000u;
    Prog__MeasurePicture(&icon, pixels, 8);
    Check(icon.aspect == 0);
    // A full atlas of four cells gives a new picture the cell of the one drawn longest ago, and none of one drawn since the frame given.
    {
        Arena arena = {0};
        Prog_IconMap map = {0};
        Prog_IconAtlas atlas = {0};
        Prog__ResetAtlas(&atlas, 8, 16, 1);
        String keys[6] = { S("a"), S("b"), S("c"), S("d"), S("e"), S("f") };
        u64 wanted[6] = { 3, 1, 2, 2, 4, 4 };
        for (u32 i = 0; i < 6; ++i) MapsPut(&arena, map, keys[i], ((Prog_Icon){ .state = Prog_IconState_Pending, .wanted = wanted[i] }));
        for (u32 i = 0; i < 4; ++i) Check(Prog__PlaceOrEvict(&atlas, &map, MapsGetPtrNull(map, keys[i]), pixels, 3));
        R_Rect cell = MapsGetPtrNull(map, S("b"))->uv;
        Check(Prog__PlaceOrEvict(&atlas, &map, MapsGetPtrNull(map, S("e")), pixels, 3) && !MapsGetPtrNull(map, S("b")));
        const Prog_Icon *taken = MapsGetPtrNull(map, S("e"));
        Check(taken->state == Prog_IconState_Loaded && taken->uv.x0 == cell.x0 && taken->uv.y0 == cell.y0 && cell.x0 == 0.5f);
        Check(!Prog__PlaceOrEvict(&atlas, &map, MapsGetPtrNull(map, S("f")), pixels, 2) && MapsGetPtrNull(map, S("f"))->state == Prog_IconState_Pending);
        ArenaRelease(&arena);
    }
    // More pictures in sight than a slot's pages hold get another page rather than starting it over; one out of sight is dropped, and once
    // others are, the next takes the place of one of them.
    {
        Prog_ThumbnailSlot slot = {0};
        Prog__ResetThumbnails(&slot, 1024);
        u32 *large = ArenaPushArray(&slot.arena, 1024 * 1024, u32), limit = slot.atlas.pageLimit, room = limit * 4;
        slot.drawn = 5;
        for (u32 i = 0; i < room + 6; ++i) {
            String key = StrFormat(&slot.arena, "%u", i);
            MapsPut(&slot.arena, slot.map, key, ((Prog_Icon){ .state = Prog_IconState_Pending, .wanted = i == room ? 4 : 5 }));
            Prog__PlaceThumbnail(&slot, key, MapsGetPtrNull(slot.map, key), large);
            const Prog_Icon *icon = MapsGetPtrNull(slot.map, key);
            Check(i == room ? !icon : icon && icon->state == Prog_IconState_Loaded);
        }
        Check(slot.atlas.pageLimit == limit + 2 && slot.map.header.count == room + 5);
        slot.drawn = 6;
        for (u32 i = 0; i < 4; ++i) {
            String key = StrFormat(&slot.arena, "next %u", i);
            MapsPut(&slot.arena, slot.map, key, ((Prog_Icon){ .state = Prog_IconState_Pending, .wanted = 6 }));
            Prog__PlaceThumbnail(&slot, key, MapsGetPtrNull(slot.map, key), large);
            Check(MapsGetPtrNull(slot.map, key)->state == Prog_IconState_Loaded);
        }
        Check(slot.atlas.pageLimit == limit + 2);
        // Larger than half a page, two to a side still.
        Prog__ResetThumbnails(&slot, 1280);
        Check(slot.atlas.pageSize == 2560 && slot.atlas.pageLimit == 2);
        ArenaRelease(&slot.arena);
    }
}

// A list that changes while it is being saved is saved again as it is then, each of them into its own file.
function void TestSaveAgain(TestFileFixture *fixture)
{
    Arena arena = {0};
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    state.configDirectory = fixture->path;
    const String files[] = { Prog_BookmarksFile, Prog_FolderViewsFile, Prog_QuickCommandsFile, Prog_MutedNoticesFile, Prog_TorrentsFile, Prog_PlacesHiddenFile, Prog_PlacesOrderFile, Prog_UserGroupsFile };
    String marks[] = { S("/bookmark") };
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, marks, 1);
    for (u32 change = 1; change <= 3; ++change) {
        for (u32 i = 0; i < CArrayCount(files); ++i) {
            ArrayStr list = {0};
            ArrayPush(&arena, list, StrFormat(&arena, "%S %u", files[i], change));
            Prog_SaveList(&state, files[i], list);
        }
    }
    for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
        b32 saving = false;
        for (u32 i = 0; i < CArrayCount(state.saves.saving); ++i) saving |= state.saves.saving[i] || state.saves.next[i];
        if (!saving) break;
    }
    for (u32 i = 0; i < CArrayCount(files); ++i) {
        String path = Prog_JoinPath(&arena, fixture->path, files[i]), text = {0};
        Check(P_ReadFile(&arena, path, &text) && StrIsEqual(text, StrFormat(&arena, "%S 3\n", files[i])));
        Check(!P_DeleteItems(&arena, &path, 1, false, NULL).code);
    }
    // What the end of the program saves by itself is not for the fixture's folder.
    state.configDirectory = (String){0};
    Prog_Release(&state);
    ArenaRelease(&arena);
}

function void TestFileIcons(TestFileFixture *fixture)
{
    Arena arena = {0};
    Check(StrIsEqual(P_FileIconKey(&arena, S("/a/b/Readme.TXT"), P_FileKind_File), S(".txt")));
    Check(StrIsEqual(P_FileIconKey(&arena, S("/a/b/LICENSE"), P_FileKind_File), S("/file")));
    Check(StrIsEqual(P_FileIconKey(&arena, S("/a/b/dir.d"), P_FileKind_Directory), S("/folder")));
#if defined(_WIN32)
    Check(StrIsEqual(P_FileIconKey(&arena, S("C:/a/.gitignore"), P_FileKind_File), S(".gitignore")));
    Check(StrIsEqual(P_FileIconKey(&arena, S("C:/a/Tool.EXE"), P_FileKind_File), S("C:/a/Tool.EXE")));
    Check(StrIsEqual(P_FileTypeKey(&arena, S("C:/a/Tool.EXE"), P_FileKind_File), S(".exe")));
#else
    Check(StrIsEqual(P_FileIconKey(&arena, S("/a/.profile"), P_FileKind_File), S("/file")));
#endif

    // 2x2 to 1x1: alpha-weighted color, mean alpha.
    u32 quad[4] = { 0xFF0000FFu, 0xFF0000FFu, 0x00FF0000u, 0x00FF0000u };
    u32 *one = Prog_ResizeIcon(&arena, (P_Image){ quad, 2, 2 }, 1);
    Check(one[0] == 0x800000FFu);
    // 2x1 into 4x4: fitted and centered, transparent around it.
    u32 wide[2] = { 0xFF00FF00u, 0xFF00FF00u };
    u32 *fit = Prog_ResizeIcon(&arena, (P_Image){ wide, 2, 1 }, 4);
    Check(fit[0] == 0 && fit[4] == 0xFF00FF00u && fit[11] == 0xFF00FF00u && fit[12] == 0);
    // 3x1 into 2 wide: each takes a pixel and a half, so the one half over the clear pixel is two thirds covered.
    u32 three[3] = { 0xFFFFFFFFu, 0x00000000u, 0x00000000u };
    u32 *halves = Prog_ResizeIcon(&arena, (P_Image){ three, 3, 1 }, 2);
    Check(halves[0] >> 24 == 170 && (halves[0] & 0xFFFFFF) == 0xFFFFFF && halves[1] == 0);

    // System-language names, so only their presence is checked.
    Check(P_FileTypeName(&arena, S("plain.txt"), P_FileKind_File).length);
    Check(P_FileTypeName(&arena, S("Folder2"), P_FileKind_Directory).length);
    Check(P_FileTypeName(&arena, S("LICENSE"), P_FileKind_File).length);
#if defined(__linux__)
    // Types the MIME database does not name take the words the program gives, in its language.
    P_SetTypeWords(S("fr"), S("Dossier"), S("Fichier"), S("Fichier %S"));
    Check(StrIsEqual(P_FileTypeName(&arena, S("Folder2"), P_FileKind_Directory), S("Dossier")));
    Check(StrIsEqual(P_FileTypeName(&arena, S("odd.zzqq"), P_FileKind_File), S("Fichier zzqq")));
    P_SetTypeWords(S(""), S("Folder"), S("File"), S("%S file"));
#endif

    P_Image image = {0};
    String file = Prog_JoinPath(&arena, fixture->path, S("plain.txt"));
    b32 loaded = P_LoadFileIcon(&arena, file, P_FileKind_File, 16, 1, false, &image);
#if defined(_WIN32)
    Check(loaded);
#endif
    Check(!loaded || (image.width > 0 && image.height > 0 && image.pixels != NULL));
    loaded = P_LoadFileIcon(&arena, fixture->path, P_FileKind_Directory, 16, 1, true, &image);
    Check(!loaded || (image.width > 0 && image.height > 0));
    // A bare name, as a file only in the cloud is asked by, gets its type's icon though no such file is there to read.
    loaded = P_LoadFileIcon(&arena, S("nowhere.exe"), P_FileKind_File, 16, 1, false, &image);
#if defined(_WIN32)
    Check(loaded && image.width > 0);
#endif
    // A picture is its own thumbnail.
    local_persist const char pixel[] = "\x89\x50\x4e\x47\x0d\x0a\x1a\x0a\x00\x00\x00\x0d\x49\x48\x44\x52\x00\x00\x00\x01\x00\x00\x00\x01\x08\x06\x00\x00\x00\x1f\x15\xc4\x89\x00\x00\x00\x0d\x49\x44\x41\x54\x78\xda\x63\xfc\xcf\xc0\x50\x0f\x00\x04\x85\x01\x80\x84\xa9\x8c\x21\x00\x00\x00\x00\x49\x45\x4e\x44\xae\x42\x60\x82";
    String picture = Prog_JoinPath(&arena, fixture->path, S("pixel.png"));
    Check(!P_WriteFile(&arena, picture, StrMake(pixel, sizeof(pixel) - 1)).code);
    image = (P_Image){0};
    Check(P_LoadFileThumbnail(&arena, picture, P_FileKind_File, 64, false, NULL, &image) && image.pixels != NULL);
#if defined(__linux__)
    Check(image.width == 1 && image.height == 1 && StrIsEqual(P_FileThumbnailKey(&arena, picture, P_FileKind_File), picture));
    // A 16 at 125% is looked up as a 16 at scale 2: the theme's 16@2 directory, then by pixels, where a scalable 32 and up beats a 22.
    P__IconDir doubled = { .size = 16, .scale = 2, .type = P__IconDirType_Fixed }, small = { .size = 16, .scale = 1, .type = P__IconDirType_Fixed };
    P__IconDir mono = { .size = 22, .scale = 1, .type = P__IconDirType_Fixed };
    P__IconDir scalable = { .size = 64, .minSize = 32, .maxSize = 512, .scale = 1, .type = P__IconDirType_Scalable };
    Check(P__IconDirDistance(&doubled, 16, 2) == 0 && P__IconDirDistance(&small, 16, 1) == 0 && P__IconDirDistance(&small, 16, 2) == 16);
    Check(P__IconDirDistance(&scalable, 16, 2) < P__IconDirDistance(&mono, 16, 2) && P__IconDirDistance(&mono, 22, 1) == 0);
    // An SVG that only wraps a PNG draws the PNG, split over lines as Inkscape writes it; one that draws nothing fails.
    String wrapped = Prog_JoinPath(&arena, fixture->path, S("wrapped.svg"));
    Check(!P_WriteFile(&arena, wrapped, S("<svg width=\"16\" height=\"16\" xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\">"
                                         "<path d=\"M30 2h4v4h-4z\"/><image width=\"16\" height=\"16\" xlink:href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAAB\n"
                                         "CAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg==\"/></svg>")).code);
    image = (P_Image){0};
    Check(P__DecodeIcon(&arena, wrapped, 16, &image) && image.width == 16 && image.height == 16 && (image.pixels[0] >> 24) != 0);
    Check(!P_WriteFile(&arena, wrapped, S("<svg width=\"16\" height=\"16\" xmlns=\"http://www.w3.org/2000/svg\"><path d=\"M30 2h4v4h-4z\"/></svg>")).code);
    Check(!P__DecodeIcon(&arena, wrapped, 16, &(P_Image){0}));
    Check(P__TestRemovePath(fixture, S("wrapped.svg"), false));
    // The computer and the user's folders have their own icons, as GTK names them; the home and other folders are plain folders.
    ArrayStr placeIcons = {0};
    P__PlaceIconNames(&arena, P_ComputerIconPath(), &placeIcons);
    Check(placeIcons.header.count == 1 && StrIsEqual(placeIcons.v[0], S("computer")));
    placeIcons = (ArrayStr){0};
    P__PlaceIconNames(&arena, StrFromCStr(getenv("HOME")), &placeIcons);
    P__PlaceIconNames(&arena, fixture->path, &placeIcons);
    Check(placeIcons.header.count == 0);
    // A drive with Windows on it is marked with Windows' logo in the corner, and each drive keeps its own icon so that only it is.
    {
        u32 pixels[20 * 20] = {0};
        P__BadgeWindows(&(P_Image){ pixels, 20, 20 });
        Check(pixels[0] == 0xFFD47800u && pixels[19 * 20 + 19] == 0 && pixels[10 * 20 + 10] == 0);
        // The root drive's penguin covers the top left corner and leaves the rest.
        u32 root[20 * 20] = {0};
        P__BadgeTux(&arena, &(P_Image){ root, 20, 20 });
        Check((root[6 * 20 + 6] >> 24) != 0 && root[19 * 20 + 19] == 0);
        Check(!StrIsEqual(P_FileIconKey(&arena, S("/"), P_FileKind_Drive), P_FileIconKey(&arena, S("/mnt/c"), P_FileKind_Drive)));
    }
    // A gray symbol gives way to color for a place; a little tint is still gray.
    u32 grays[2] = { 0xFF808080u, 0x80848080u }, tinted[2] = { 0xFF808080u, 0xFFD07020u };
    Check(P__IsGray(&(P_Image){ grays, 2, 1 }) && !P__IsGray(&(P_Image){ tinted, 2, 1 }));
    String computer = P_ComputerIconPath();
    Check(!P_ContextMenuOpen(&arena, (String){0}, &computer, 1, &(P_ContextMenu){0}));
#endif
    // Without a thumbnail of its own, a file gets none rather than its icon when only a thumbnail will do.
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.bin"));
    Check(!P_WriteFile(&arena, plain, S("\x01\x02")).code);
    image = (P_Image){0};
    Check(!P_LoadFileThumbnail(&arena, plain, P_FileKind_File, 64, true, NULL, &image));
    Check(P__TestRemovePath(fixture, S("pixel.png"), false));
    Check(P__TestRemovePath(fixture, S("plain.bin"), false));

    ArenaRelease(&arena);
}

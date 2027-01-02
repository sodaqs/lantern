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
    // A torrent's download takes it whole when its selection chooses every file but the padding.
    String torrent = Prog_JoinPath(&arena, fixture->path, S("set.torrent"));
    Check(!P_WriteFile(&arena, torrent, S("d4:infod5:filesld6:lengthi40e4:pathl6:Season5:a.mkveed4:attr1:p6:lengthi24e4:pathl4:.pad2:24eed6:lengthi50e4:pathl5:b.txteee4:name3:Setee")).code);
    Check(Prog_TorrentWhole(torrent, (String){0}) && Prog_TorrentWhole(torrent, S("1,3")) && !Prog_TorrentWhole(torrent, S("3")) && !Prog_TorrentWhole(S("nowhere.torrent"), (String){0}));
    // One stopped from its card takes its files, what is kept of it and their emptied folders with it, leaving what else is there; finished, with
    // nothing kept, or with files that were there before it began, it keeps them.
    {
        String set = Prog_JoinPath(&arena, fixture->path, S("Set")), season = Prog_JoinPath(&arena, set, S("Season")), created = {0}, cache = fixture->path;
        Check(!P_CreateItem(&arena, fixture->path, S("Set"), true, &created).code && !P_CreateItem(&arena, set, S("Season"), true, &created).code);
        String video = Prog_JoinPath(&arena, season, S("a.mkv")), text = Prog_JoinPath(&arena, set, S("b.txt")), mine = Prog_JoinPath(&arena, set, S("mine.txt"));
        Check(!P_WriteFile(&arena, video, S("v")).code && !P_WriteFile(&arena, text, S("t")).code && !P_WriteFile(&arena, mine, S("m")).code);
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(P_PathExists(video) && P_PathExists(text));
        String kept = Prog__MakeTorrentState(&arena, cache, torrent), all = Prog_ParentPath(kept);
        Check(kept.length && StrIsEqual(kept, Prog_TorrentState(&arena, cache, torrent)) && P_IsDirectory(kept) && StrIsEqual(Prog__MakeTorrentState(&arena, cache, torrent), kept));
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(!P_PathExists(kept) && P_PathExists(video) && P_PathExists(text));
        // With what is kept goes the file of the pieces that left out files share, named by the info hash.
        String resume = Prog_TorrentResume(&arena, cache, torrent), parts = Prog_JoinPath(&arena, fixture->path, S(".4141414141414141414141414141414141414141.parts"));
        Check(Prog__MakeTorrentState(&arena, cache, torrent).length && !P_CreateItem(&arena, kept, S("bittorrent"), true, &created).code &&
              !P_CreateItem(&arena, Prog_JoinPath(&arena, kept, S("bittorrent")), S("torrents"), true, &created).code);
        Check(!P_WriteFile(&arena, resume, S("d9:info-hash20:AAAAAAAAAAAAAAAAAAAA10:info-hash232:\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0e")).code && !P_WriteFile(&arena, parts, S("p")).code);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, kept, S(Prog__TorrentMark)), torrent).code);
        // Kept for a month, or while its .torrent is among those to be downloaded.
        Prog_TidyTorrents(&arena, cache, NULL, 0);
        Check(P_PathExists(kept));
        Prog_DiscardTorrent(&arena, cache, torrent, fixture->path);
        Check(!P_PathExists(kept) && !P_PathExists(parts) && !P_PathExists(video) && !P_PathExists(season) && !P_PathExists(text) && P_PathExists(mine));
        Check(!P_DeleteItems(&arena, &all, 1, false, NULL).code);
        Check(P__TestRemovePath(fixture, S("Set/mine.txt"), false) && P__TestRemovePath(fixture, S("Set"), true));
    }
    Check(!P_DeleteItems(&arena, &torrent, 1, false, NULL).code);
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
    // A magnet link's .torrent takes the torrent's name, or gives way to the same one already there; another of its name gets a number.
    {
        String fetched = Prog_JoinPath(&arena, fixture->path, S("Fetched")), created = {0};
        String bytes = S("d4:infod6:lengthi7e4:name7:a?b.isoee"), other = S("d4:infod6:lengthi8e4:name7:a?b.isoee");
        Check(!P_CreateItem(&arena, fixture->path, S("Fetched"), true, &created).code);
        String saved = Prog__SaveMagnetTorrent(&arena, fetched, bytes), there = {0};
        Check(StrIsEqual(saved, Prog_JoinPath(&arena, fetched, S("a_b.iso.torrent"))) && P_ReadFile(&arena, saved, &there) && StrIsEqual(there, bytes));
        Check(StrIsEqual(Prog__SaveMagnetTorrent(&arena, fetched, bytes), saved) && !Prog__SaveMagnetTorrent(&arena, fetched, (String){0}).length);
        String second = Prog__SaveMagnetTorrent(&arena, fetched, other);
        Check(second.length && !StrIsEqual(second, saved) && P_ReadFile(&arena, second, &there) && StrIsEqual(there, other));
        Check(!P_DeleteItems(&arena, &second, 1, false, NULL).code && P__TestRemovePath(fixture, S("Fetched/a_b.iso.torrent"), false) && P__TestRemovePath(fixture, S("Fetched"), true));
    }
    // Without a thumbnail of its own, a file gets none rather than its icon when only a thumbnail will do.
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.bin"));
    Check(!P_WriteFile(&arena, plain, S("\x01\x02")).code);
    image = (P_Image){0};
    Check(!P_LoadFileThumbnail(&arena, plain, P_FileKind_File, 64, true, NULL, &image));
    // Its bytes then show as hex rows: offset, hex in two groups of eight, characters; fewer to a row where the view is narrow.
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
    // A code file's lines are colored by what each byte is, and a comment left open goes on into the next line.
    u8 tokens[64];
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("int x = 0x1F; // done"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[4] == Prog_Token_Plain && tokens[8] == Prog_Token_Number && tokens[14] == Prog_Token_Comment && tokens[20] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("a /* b"), 0, NULL) != 0);
    Check(Prog_SyntaxLine(Prog_Syntax_C, S("c */ \"s\" 'x'"), Prog_SyntaxLine(Prog_Syntax_C, S("a /* b"), 0, NULL), tokens) == 0);
    Check(tokens[0] == Prog_Token_Comment && tokens[3] == Prog_Token_Comment && tokens[4] == Prog_Token_Plain && tokens[5] == Prog_Token_String && tokens[9] == Prog_Token_String);
    Check(Prog_SyntaxLine(Prog_Syntax_Rust, S("fn f<'a>(x: &'a str)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Keyword && tokens[6] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Json, S("{ \"key\": \"value\", \"n\": 12 }"), 0, tokens) == 0 && tokens[2] == Prog_Token_Keyword && tokens[10] == Prog_Token_String);
    Check(Prog_SyntaxLine(Prog_Syntax_Python, S("x = '''doc"), 0, NULL) != 0 && Prog_SyntaxLine(Prog_Syntax_Markdown, S("# Title"), 0, tokens) == 0 && tokens[2] == Prog_Token_Heading);
    Check(Prog_SyntaxForPath(S("C:/x/Thing.CPP")) == Prog_Syntax_C && Prog_SyntaxForPath(S("/a/b.py")) == Prog_Syntax_Python && Prog_SyntaxForPath(S("/a/notes.txt")) == Prog_Syntax_None);
    // Markup: tags as headings, attributes as keywords, values as strings, entities as numbers, and comments and tags that go on over lines.
    u8 inside = Prog_SyntaxLine(Prog_Syntax_Markup, S("<a href=\"x\">&amp; <!-- c"), 0, tokens);
    Check(inside && tokens[0] == Prog_Token_Heading && tokens[1] == Prog_Token_Heading && tokens[3] == Prog_Token_Keyword && tokens[8] == Prog_Token_String && tokens[11] == Prog_Token_Heading);
    Check(tokens[12] == Prog_Token_Number && tokens[16] == Prog_Token_Number && tokens[17] == Prog_Token_Plain && tokens[18] == Prog_Token_Comment && tokens[23] == Prog_Token_Comment);
    u8 tag = Prog_SyntaxLine(Prog_Syntax_Markup, S("--> <b"), inside, tokens);
    Check(tag && tag != inside && tokens[0] == Prog_Token_Comment && tokens[3] == Prog_Token_Plain && tokens[4] == Prog_Token_Heading);
    Check(Prog_SyntaxLine(Prog_Syntax_Markup, S(" id=\"y\" />"), tag, tokens) == 0 && tokens[1] == Prog_Token_Keyword && tokens[4] == Prog_Token_String && tokens[9] == Prog_Token_Heading);
    // CMake's commands and arguments, its variables and comments; a Makefile's targets, variables and directives.
    Check(Prog_SyntaxLine(Prog_Syntax_CMake, S("target_link_libraries(app PUBLIC ${LIBS}) # c"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[20] == Prog_Token_Keyword && tokens[22] == Prog_Token_Plain && tokens[26] == Prog_Token_Keyword && tokens[33] == Prog_Token_Number && tokens[42] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("all: main.o $(OBJ)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Heading && tokens[2] == Prog_Token_Heading && tokens[5] == Prog_Token_Plain);
    Check(tokens[12] == Prog_Token_Number && tokens[17] == Prog_Token_Number);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("CC := gcc"), 0, tokens) == 0 && tokens[0] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Make, S("ifeq ($(A),1)"), 0, tokens) == 0 && tokens[0] == Prog_Token_Keyword && tokens[6] == Prog_Token_Number);
    Check(Prog_SyntaxForPath(S("/a/CMakeLists.txt")) == Prog_Syntax_CMake && Prog_SyntaxForPath(S("/a/Makefile")) == Prog_Syntax_Make && Prog_SyntaxForPath(S("C:/a/App.vcxproj")) == Prog_Syntax_Markup);
    // Batch files: keywords in any case, variables and arguments, quoted strings, and REM, :: and label lines.
    Check(Prog_SyntaxForPath(S("C:/x/Build.BAT")) == Prog_Syntax_Batch && Prog_SyntaxForPath(S("C:/x/run.cmd")) == Prog_Syntax_Batch && Prog_SyntaxForPath(S("/a/b.sh")) == Prog_Syntax_Shell);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("IF exist \"%ROOT%\" set X=%~dp0 & echo %%a 50%"), 0, tokens) == 0);
    Check(tokens[0] == Prog_Token_Keyword && tokens[3] == Prog_Token_Keyword && tokens[9] == Prog_Token_String && tokens[16] == Prog_Token_String && tokens[18] == Prog_Token_Keyword);
    Check(tokens[23] == Prog_Token_Plain && tokens[24] == Prog_Token_Number && tokens[28] == Prog_Token_Number && tokens[29] == Prog_Token_Plain && tokens[32] == Prog_Token_Keyword);
    Check(tokens[37] == Prog_Token_Number && tokens[39] == Prog_Token_Number && tokens[40] == Prog_Token_Plain && tokens[43] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("@rem off"), 0, tokens) == 0 && tokens[5] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S(":: note"), 0, tokens) == 0 && tokens[3] == Prog_Token_Comment);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S(":loop"), 0, tokens) == 0 && tokens[1] == Prog_Token_Heading);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("for %%A in (%*) do"), 0, tokens) == 0 && tokens[12] == Prog_Token_Number && tokens[13] == Prog_Token_Number && tokens[14] == Prog_Token_Plain);
    Check(Prog_SyntaxLine(Prog_Syntax_Batch, S("remove.exe"), 0, tokens) == 0 && tokens[0] == Prog_Token_Plain);
    // A repository's branch comes from its HEAD file; the counts from git, here a repository without an upstream.
    Check(StrIsEqual(Prog_GitBranch(S("ref: refs/heads/main\n")), S("main")) && StrIsEqual(Prog_GitBranch(S("0123456789abcdef\n")), S("0123456")));
    String made = {0};
    Check(!P_CreateItem(&arena, fixture->path, S(".git"), true, &made).code);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, Prog_JoinPath(&arena, fixture->path, S(".git")), S("HEAD")), S("ref: refs/heads/topic\n")).code);
    Prog_GitStatus git = Prog_FindGitStatus(&arena, Prog_JoinPath(&arena, fixture->path, S("Folder2")));
    Check(StrIsEqual(git.branch, S("topic")) && git.ahead == -1 && git.behind == -1 && StrIsEqual(git.root, fixture->path));
    // A command's own environment reaches it, over the program's, as git's quieting does; git var prints the editor it was given.
    {
        String editor[] = { S("GIT_EDITOR=lantern-test-editor") }, asked[] = { S("git"), S("var"), S("GIT_EDITOR") }, said = {0};
        Check(P_RunCommandWith(&arena, fixture->path, asked, CArrayCount(asked), editor, CArrayCount(editor), 10000, &said, false, NULL));
        Check(StrIndexStr(said, S("lantern-test-editor"), SSF_None).exists);
        // Git runs without asking: ssh in BatchMode, unless a program of the user's own takes no ssh options.
        String quiet[Prog_GitQuietCount], batch = S(" -o BatchMode=yes");
        Check(Prog_GitQuiet(&arena, fixture->path, false, quiet) == 3 && StrIsEqual(quiet[2], S("GIT_ASKPASS=")));
        u32 quietCount = Prog_GitQuiet(&arena, fixture->path, true, quiet);
        Check(quietCount >= 3 && StrIsEqual(quiet[0], S("GIT_TERMINAL_PROMPT=0")));
        Check(quietCount == 3 || (quiet[3].length > batch.length && StrIsEqual(StrFrom(quiet[3], quiet[3].length - batch.length), batch)));
        Check(P_EnvironmentValue(&arena, S("PATH")).length && !P_EnvironmentValue(&arena, S("LANTERN_TEST_UNSET_VARIABLE")).length);
    }
    Check(P__TestRemovePath(fixture, S(".git/HEAD"), false) && P__TestRemovePath(fixture, S(".git"), true));
    String part = {0};
    Check(P_ReadFileAt(&arena, plain, 1, 8, &part) && StrIsEqual(part, S("\x02")));
    u64 plainSize = 0;
    Check(P_FileSize(plain, &plainSize) && plainSize == 2 && !P_FileSize(fixture->path, &plainSize) && !P_FileSize(Prog_JoinPath(&arena, fixture->path, S("missing.bin")), &plainSize));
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
        // An audio file's tags go in and read back, an emptied one goes, and a picture becomes its cover, which is drawn and saved beside it.
        if (P_ProgramFound(S("ffmpeg")) && P_ProgramFound(S("ffprobe"))) {
            String song = Prog_JoinPath(&arena, fixture->path, S("song.mp3")), picture = Prog_JoinPath(&arena, fixture->path, S("front.png")), said = {0};
            String makeSong[] = { S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("sine=d=1"), song };
            String makePicture[] = { S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("color=red:s=32x32:d=1"), S("-frames:v"), S("1"), picture };
            Check(P_RunCommand(&arena, fixture->path, makeSong, CArrayCount(makeSong), 30000, &said, true));
            Check(P_RunCommand(&arena, fixture->path, makePicture, CArrayCount(makePicture), 30000, &said, true));
            String title = S("A \"quoted\" title | with = signs");
            Check(!Prog_WriteAudioTags(&arena, song, StrFormat(&arena, "title\t%S\nartist\tSomeone", title), (String){0}, NULL).code);
            Prog_AudioTags tags = {0};
            Check(Prog_ReadAudioTags(&arena, song, NULL, &tags) && StrIsEqual(tags.values[0], title) && StrIsEqual(tags.values[1], S("Someone")) && !tags.cover.length);
            Check(!Prog_WriteAudioTags(&arena, song, S("artist\t"), picture, NULL).code);
            Check(Prog_ReadAudioTags(&arena, song, NULL, &tags) && StrIsEqual(tags.values[0], title) && !tags.values[1].length && StrIsEqual(tags.cover, S("png")));
            P_Image cover = {0};
            i32 coverWidth = 0, coverHeight = 0;
            Check(Prog_AudioCover(&arena, song, NULL, 64, &cover, &coverWidth, &coverHeight) && coverWidth == 32 && coverHeight == 32);
            String saved = {0};
            Check(!Prog_ExtractCover(&arena, song, NULL, &saved).code && TestEndsWith(saved, S("/song cover.png")) && P_PathExists(saved));
            Check(!P_PathExists(Prog_JoinPath(&arena, fixture->path, S(".song.lantern-tags.mp3"))));
            // Two files share what they have alike, and differ in the rest; a tag written into both is shared then.
            String other = Prog_JoinPath(&arena, fixture->path, S("other.mp3")), both[2] = { song, other };
            Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-f"), S("lavfi"), S("-i"), S("sine=d=1"), S("-metadata"), S("title=Other"), other }, 11, 30000, &said, true));
            Prog_BulkTags bulk = {0};
            Prog_ReadBulkTags(&arena, both, 2, NULL, 64, &bulk);
            Check(bulk.count == 2 && (bulk.mixed & 1) && !bulk.values[0].length && !(bulk.mixed & 4) && bulk.covered == 1 && bulk.coverable == 2 && bulk.coverWidth == 32);
            Check(!Prog_WriteAudioTags(&arena, other, S("artist\tShared"), (String){0}, NULL).code && !Prog_WriteAudioTags(&arena, song, S("artist\tShared"), (String){0}, NULL).code);
            Prog_ReadBulkTags(&arena, both, 2, NULL, 64, &bulk);
            Check(!(bulk.mixed & 2) && StrIsEqual(bulk.values[1], S("Shared")));
            // Never into the format the files are all in already: MP3s go on past both MP3s to AAC, and FLAC round to MP3.
            Check(Prog_ConvertFormat(0, (String[]){ S("a.mp3"), S("b.MP3") }, 2) == 2 && Prog_ConvertFormat(0, (String[]){ S("a.mp3"), S("b.flac") }, 2) == 0);
            Check(Prog_ConvertFormat(4, (String[]){ S("a.flac") }, 1) == 0);
            // A seek goes five seconds either way, not before the start nor into the last half second; a length not known has no end.
            Check(Prog_SeekTarget(12000, 60000, true) == 7000 && Prog_SeekTarget(3000, 60000, true) == 0 && Prog_SeekTarget(12000, 60000, false) == 17000);
            Check(Prog_SeekTarget(58000, 60000, false) == 59500 && Prog_SeekTarget(100, 300, false) == 0 && Prog_SeekTarget(58000, 0, false) == 63000);
            // Text cut short is cut where a character starts.
            Check(Prog_CutUtf8(S("aéb"), 2).length == 1 && Prog_CutUtf8(S("aéb"), 3).length == 3 && Prog_CutUtf8(S("ab"), 9).length == 2);
            // A video's frame kept is given back by its key, and the one used longest ago goes once the frames pass their budget.
            {
                Arena frames = {0};
                u32 *pixels = ArenaPushArray(&frames, 2048 * 2048, u32);
                pixels[5] = 0xFF00FF00u;
                P_Image big = { pixels, 2048, 2048 }, back = {0};
                i32 sourceWidth = 0, sourceHeight = 0;
                for (u64 k = 1; k <= 5; ++k) Prog__FrameCachePut(UINT64_C(0xF00D0000) + k, &big, 3840, 2160);
                Check(Prog__frameCache.bytes <= Prog_FrameCacheBytes && Prog__frameCache.bytes == UINT64_C(4) * 2048 * 2048 * 4);
                Check(!Prog__FrameCacheGet(&frames, UINT64_C(0xF00D0001), &back, &sourceWidth, &sourceHeight));
                Check(Prog__FrameCacheGet(&frames, UINT64_C(0xF00D0005), &back, &sourceWidth, &sourceHeight) && back.width == 2048 && back.pixels[5] == 0xFF00FF00u && sourceWidth == 3840);
                ArenaRelease(&frames);
            }
            // Covers the same as one saved already are told apart from new ones, which are kept.
            u64 seen[3] = {0}, seenCount = 0;
            Check(!Prog_NoteHash(seen, &seenCount, 7) && Prog_NoteHash(seen, &seenCount, 7) && !Prog_NoteHash(seen, &seenCount, 9) && seenCount == 2 && Prog_NoteHash(seen, &seenCount, 9));
            // Converted into a folder beside it, made as it is missing, with its tags, and its cover where the format takes one.
            String converted = {0};
            Check(!Prog_ConvertAudio(&arena, song, 0, S("MP3"), 0, NULL, NULL, &converted).code && TestEndsWith(converted, S("/MP3/song.mp3")));
            Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[0], title) && StrIsEqual(tags.cover, S("png")));
            Check(!Prog_ConvertAudio(&arena, song, 3, S("Opus"), 0, NULL, NULL, &converted).code && TestEndsWith(converted, S("/Opus/song.opus")));
            Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[0], title) && !tags.cover.length);
            // Opus keeps its tags with its audio, where they are written and where a conversion from it takes them.
            Check(!Prog_WriteAudioTags(&arena, converted, S("album\tOn Opus"), (String){0}, NULL).code);
            Check(Prog_ReadAudioTags(&arena, converted, NULL, &tags) && StrIsEqual(tags.values[2], S("On Opus")) && StrIsEqual(tags.values[0], title));
            String fromOpus = {0};
            Check(!Prog_ConvertAudio(&arena, converted, 0, S("Again"), 0, NULL, NULL, &fromOpus).code && Prog_ReadAudioTags(&arena, fromOpus, NULL, &tags) && StrIsEqual(tags.values[2], S("On Opus")));
            Check(P__TestRemovePath(fixture, S("Opus/Again/song.mp3"), false) && P__TestRemovePath(fixture, S("Opus/Again"), true));
            // A value of more than one line shows its first, and is not edited, which would keep only that.
            String lined = Prog_JoinPath(&arena, fixture->path, S("lined.mp3"));
            Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-i"), other, S("-c"), S("copy"), S("-metadata"), S("comment=first\n[Chorus] x=1"), lined }, 11, 30000, &said, true));
            Check(Prog_ReadAudioTags(&arena, lined, NULL, &tags) && StrIsEqual(tags.values[7], S("first")) && (tags.cut & (1u << 7)) && !(tags.cut & 1));
            Check(P__TestRemovePath(fixture, S("lined.mp3"), false));
            // A % in the name stays as it is, which the picture's writer would otherwise number.
            String percent = Prog_JoinPath(&arena, fixture->path, S("per %02d.mp3")), percentCover = {0};
            Check(P_RunCommand(&arena, fixture->path, (String[]){ S("ffmpeg"), S("-v"), S("error"), S("-y"), S("-i"), song, S("-map"), S("0"), S("-c"), S("copy"), percent }, 11, 30000, &said, true));
            u64 coverBytes = 0;
            Check(!Prog_ExtractCover(&arena, percent, NULL, &percentCover).code && TestEndsWith(percentCover, S("/per %02d cover.png")) && P_FileSize(percentCover, &coverBytes) && coverBytes > 0);
            Check(P__TestRemovePath(fixture, S("per %02d cover.png"), false) && P__TestRemovePath(fixture, S("per %02d.mp3"), false));
            Check(P__TestRemovePath(fixture, S("MP3/song.mp3"), false) && P__TestRemovePath(fixture, S("MP3"), true));
            Check(P__TestRemovePath(fixture, S("Opus/song.opus"), false) && P__TestRemovePath(fixture, S("Opus"), true) && P__TestRemovePath(fixture, S("other.mp3"), false));
            Check(P__TestRemovePath(fixture, S("song cover.png"), false) && P__TestRemovePath(fixture, S("song.mp3"), false) && P__TestRemovePath(fixture, S("front.png"), false));
        }
#if defined(_WIN32)
        // A device's path keeps its form, has no Win32 one for the file APIs, and one of no device is not there.
        {
            Check(StrIsEqual(P_AbsolutePath(&arena, S("This PC/Phone/Internal storage/")), S("This PC/Phone/Internal storage")));
            Check(!P__FilePathWide(&arena, S("This PC/Phone/DCIM")) && !P_PathExists(S("This PC/No Such Device ")) && P_PathDriveKind(S("This PC/Phone")) == P_DriveKind_Network);
        }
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
    // A zip whose entry is encrypted lists as locked, and only its password opens it; once given, the entry comes out with it. Written
    // with AES, whose check a wrong password passes once in 65536 tries, where the old zip encryption's passes once in 256.
    {
        P__LoadArchive();
        P__Archive *a = &P__archive;
        i32 (*setPassphrase)(void *, const char *) = NULL;
        *(void **)&setPassphrase = P__ArchiveSymbol("archive_write_set_passphrase");
        String locked = Prog_JoinPath(&arena, fixture->path, S("locked.zip")), content = S("behind a password");
        const void *native = P__ArchiveNativePath(&arena, locked);
        void *writer = setPassphrase && a->writable ? a->writeNew() : NULL, *entry = NULL;
        b32 written = writer && a->writeFormat(writer, P__ArchiveZip) == 0 && a->writeOptions(writer, "zip:encryption=aes256") == 0 &&
                      setPassphrase(writer, "secret") == 0 && a->writeOpen(writer, native) == 0 && (entry = a->entryNew()) != NULL;
        if (written) {
            a->entrySetPath(entry, "inside.txt");
            a->entrySetFiletype(entry, 0100000);
            a->entrySetPerm(entry, 0644);
            a->entrySetSize(entry, (i64)content.length);
            written = a->writeHeader(writer, entry) == 0 && a->writeData(writer, content.value, content.length) == (i64)content.length;
            a->entryFree(entry);
        }
        if (writer) {
            written = a->writeClose(writer) == 0 && written;
            a->writeFree(writer);
        }
        // Only where libarchive was built with the means to encrypt, as Windows' is.
#if defined(_WIN32)
        Check(written);
#endif
        if (written) {
            P_DirectoryResult listed = P_EnumerateArchive(&arena, locked, (String){0}, NULL);
            Check(listed.locked && listed.files.header.count == 1 && !P_ArchiveHasPassword(locked));
            Check(!P_ArchiveCheckPassword(locked, S("wrong"), NULL) && P_ArchiveCheckPassword(locked, S("secret"), NULL));
            String name = S("inside.txt"), out = Prog_JoinPath(&arena, fixture->path, name), read = {0};
            P_FileError failed = P_ExtractArchive(&arena, locked, (String){0}, &name, 1, fixture->path, NULL, NULL);
            Check(failed.code && StrIndexStr(failed.message, S("password"), 0).exists && !P_PathExists(out));
            P_ArchiveSetPassword(locked, S("secret"));
            Check(P_ArchiveHasPassword(locked) && !P_ExtractArchive(&arena, locked, (String){0}, &name, 1, fixture->path, NULL, NULL).code);
            Check(P_ReadFile(&arena, out, &read) && StrIsEqual(read, content));
            Check(P__TestRemovePath(fixture, name, false));
        }
        if (P_PathExists(locked)) Check(P__TestRemovePath(fixture, S("locked.zip"), false));
    }
    Check(P__TestRemovePath(fixture, S("pixel.png"), false));
    Check(P__TestRemovePath(fixture, S("plain.bin"), false));

    // Menus are built and read here; only New > Folder is invoked, in the test's own folder.
    String names[] = { S("plain.txt") };
    P_ContextMenu menu = {0};
    b32 opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
    Check(opened && menu.rootCount && menu.rootCount <= menu.count);
    b32 hasOpen = false;
    for (u32 i = 0; opened && i < menu.count; ++i) {
        const P_MenuItem *item = &menu.items[i];
        Check(!item->childCount || item->firstChild + item->childCount <= menu.count);
        hasOpen |= StrIsEqual(item->verb, S("open"));
    }
    Check(hasOpen);
    P_ContextMenuClose(&menu);
    Check(menu.items == NULL && menu.native == NULL);
#if defined(_WIN32)
    // A menu prepared is built on the menu thread a moment later, and the open with the same arguments takes it, its items copied out of the menu thread's arena.
    P_ContextMenuPrepare(fixture->path, names, 1);
    u64 start = PlatformNowMicroseconds();
    b32 ready = false;
    while (!ready && PlatformNowMicroseconds() - start < Millions(10)) {
        AcquireSRWLockExclusive(&P__menus.lock);
        ready = P__menus.readySerial && P__menus.readySerial == P__menus.wantSerial;
        ReleaseSRWLockExclusive(&P__menus.lock);
        if (!ready) Sleep(10);
    }
    Check(ready);
    opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
    Check(opened && menu.rootCount && !P__menus.readySerial && !P__menus.ready.native);
    P_ContextMenuClose(&menu);
    // Taken, the same arguments are wanted again.
    u64 wanted = P__menus.wantSerial;
    P_ContextMenuPrepare(fixture->path, names, 1);
    Check(P__menus.wantSerial == wanted + 1);
    opened = P_ContextMenuOpen(&arena, fixture->path, NULL, 0, &menu);
    Check(opened && menu.rootCount);
    // Its New > Folder, run on the menu thread, makes a folder here, which is taken away again.
    u32 newFolder = 0;
    for (u32 i = 0; opened && i < menu.count; ++i) if (StrIsEqual(menu.items[i].verb, S("newfolder"))) newFolder = menu.items[i].id;
    P_FileArray before = P_EnumerateDirectory(&arena, fixture->path, NULL).files, after = before;
    Check(newFolder && !P_ContextMenuInvoke(&arena, &menu, newFolder).code);
    for (u64 start = PlatformNowMicroseconds(); after.header.count == before.header.count && PlatformNowMicroseconds() - start < Millions(5); Sleep(10)) {
        after = P_EnumerateDirectory(&arena, fixture->path, NULL).files;
    }
    Check(after.header.count == before.header.count + 1);
    for (u64 i = 0; i < after.header.count; ++i) {
        b32 seen = false;
        for (u64 j = 0; j < before.header.count && !seen; ++j) seen = StrIsEqual(after.v[i].name, before.v[j].name);
        if (!seen) Check(after.v[i].kind == P_FileKind_Directory && P__TestRemovePath(fixture, after.v[i].name, true));
    }
    P_ContextMenuClose(&menu);
    // The handler that leaves a thread behind each time it is made is not made again while no menu holds it.
    for (u32 i = 0; i < 6; ++i) {
        opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
        Check(opened && menu.rootCount);
        P_ContextMenuClose(&menu);
    }
    Check(!P__handlers.kept[2]);
    // A drive named by its path gets its own menu, with Properties, instead of its root's background.
    String drive = P_TrashFolder(&arena);
    drive.length = 3;
    opened = P_ContextMenuOpen(&arena, (String){0}, &drive, 1, &menu);
    b32 hasProperties = false;
    for (u32 i = 0; opened && i < menu.count; ++i) hasProperties |= StrIsEqual(menu.items[i].verb, S("properties"));
    Check(opened && hasProperties);
    P_ContextMenuClose(&menu);
#else
    // The trash's own menu only opens it, as the Recycle Bin's does; the program adds emptying it.
    String trash = P_TrashFolder(&arena);
    opened = P_ContextMenuOpen(&arena, (String){0}, &trash, 1, &menu);
    Check(opened && menu.count == 1 && StrIsEqual(menu.items[0].verb, S("open")));
    P_ContextMenuClose(&menu);
    // What is in it is only deleted for good, and its background offers nothing to paste or make; the program adds putting things back.
    opened = P_ContextMenuOpen(&arena, StrFormat(&arena, "%S/files", trash), names, 1, &menu);
    Check(opened && menu.count == 1 && menu.items[0].action == P_MenuAction_Delete);
    P_ContextMenuClose(&menu);
    opened = P_ContextMenuOpen(&arena, trash, NULL, 0, &menu);
    Check(opened && menu.count == 0);
    P_ContextMenuClose(&menu);
#endif
    ArenaRelease(&arena);
}

// Program/Sidebar/: places, drives, groups and the folder tree.

// Drives keep the order they were first listed in, and one connected later comes last whatever its place in the system's list.
function void TestDriveOrder(void)
{
    Prog_State state = {0};
    Arena arena = {0};
    P_ArrayPlace drives = {0};
    ArrayPush(&arena, drives, ((P_Place){ .path = S("/") }));
    ArrayPush(&arena, drives, ((P_Place){ .path = S("/run/media/disk") }));
    Prog__OrderDrives(&state, &drives);
    P_ArrayPlace later = {0};
    ArrayPush(&arena, later, ((P_Place){ .path = S("/") }));
    ArrayPush(&arena, later, ((P_Place){ .path = S("/run/media/stick") }));
    ArrayPush(&arena, later, ((P_Place){ .path = S("/run/media/disk") }));
    Prog__OrderDrives(&state, &later);
    Check(StrIsEqual(later.v[0].path, S("/")) && StrIsEqual(later.v[1].path, S("/run/media/disk")) && StrIsEqual(later.v[2].path, S("/run/media/stick")));
    // This PC's listing sorts by the same order without adding to it, one not seen yet after the rest.
    P_ArrayPlace listed = {0};
    ArrayPush(&arena, listed, ((P_Place){ .path = S("/dev/sdc1") }));
    ArrayPush(&arena, listed, ((P_Place){ .path = S("/run/media/stick") }));
    ArrayPush(&arena, listed, ((P_Place){ .path = S("/") }));
    Prog_SortDrives(&arena, state.sidebar.drivesSeen, &listed);
    Check(StrIsEqual(listed.v[0].path, S("/")) && StrIsEqual(listed.v[1].path, S("/run/media/stick")) && StrIsEqual(listed.v[2].path, S("/dev/sdc1")));
    Check(state.sidebar.drivesSeen.header.count == 3);
    ArenaRelease(&state.sidebar.drivesSeenArena);
    ArenaRelease(&state.frameArena);
    ArenaRelease(&arena);
}

// Sidebar locations, and bookmarks and recents kept in a config folder inside the fixture.
function void TestSidebar(TestFileFixture *fixture)
{
    Arena arena = {0};
    P_ArrayPlace places = P_UserPlaces(&arena);
    Check(places.header.count >= 1 && places.v[0].home && StrIsEqual(places.v[0].name, Prog_FolderName(places.v[0].path)) && places.v[0].path.length);
    // The devices a full listing finds are kept for the next run's window to open with, and written again only once they change.
    {
        String kept = Prog_JoinPath(&arena, fixture->path, S("Devices.conf")), text = {0};
        Prog__PlacesInput listing = { .devices = kept }, opening = { .devices = kept, .opening = true };
        Prog__PlacesFound found = {0}, shown = {0}, gone = {0};
        ArrayPush(&arena, found.drives, ((P_Place){ .name = S("Disk"), .path = S("D:/") }));
        ArrayPush(&arena, found.drives, ((P_Place){ .name = S("My Phone"), .path = S("This PC/My Phone"), .type = S("Mobile Phone"), .device = true }));
        Prog__RememberDevices(&arena, &listing, &found);
        Check(P_ReadFile(&arena, kept, &text) && StrIsEqual(text, S("My Phone\tMobile Phone\n")));
        Prog__RememberDevices(&arena, &opening, &shown);
        Check(shown.drives.header.count == 1 && shown.drives.v[0].device && StrIsEqual(shown.drives.v[0].name, S("My Phone")));
        Check(StrIsEqual(shown.drives.v[0].path, S("This PC/My Phone")) && StrIsEqual(shown.drives.v[0].type, S("Mobile Phone")) && shown.devicesHash == found.devicesHash);
        P_DeleteItems(&arena, &kept, 1, false, NULL);
        listing.devicesHash = found.devicesHash;
        Prog__RememberDevices(&arena, &listing, &found);
        Check(!P_PathExists(kept));
        Prog__RememberDevices(&arena, &listing, &gone);
        Check(P_ReadFile(&arena, kept, &text) && !text.length && gone.devicesHash != found.devicesHash);
        P_DeleteItems(&arena, &kept, 1, false, NULL);
    }
    P_ArrayPlace drives = P_Drives(&arena, false);
    Check(drives.header.count >= 1);
    b32 sized = false;
    for (u64 i = 0; i < drives.header.count; ++i) sized |= drives.v[i].totalBytes > 0 && drives.v[i].freeBytes <= drives.v[i].totalBytes;
    Check(sized);
#if defined(__linux__)
    // A drive mounted under its UUID is named by its disk's size where the disk has no model; neither is made up for what is not a disk.
    Check(StrIsEqual(P__ShortSize(&arena, UINT64_C(3960000000000)), S("3.6 TB")) && StrIsEqual(P__ShortSize(&arena, 512), S("512.0 B")));
    Check(!P__NamedByUuid(&arena, S("not-a-uuid"), S("/dev/sda1")) && !P__DiskModel(&arena, S("/dev/not-a-disk")).length);
    // Options of Windows alone are not offered: files are never marked as the system's own here.
    Prog_State none = {0};
    Check(!Prog_OptionApplies(&none, Prog_Option_ShowSystemFiles) && Prog_OptionApplies(&none, Prog_Option_FontSize));
    // Nor the palette's command for them, and the bin is named as here: the Trash.
    Check(!Prog_CommandApplies(Prog_CommandKind_ToggleSystemFiles) && Prog_CommandApplies(Prog_CommandKind_EmptyTrash));
    Check(StrIsEqual(Prog_CommandLabel(Prog_CommandKind_EmptyTrash), S("Empty Trash")) && TestEndsWith(Prog_CommandTooltip(Prog_CommandKind_EmptyTrash), S("in the Trash.")));
    Check(StrIsEqual(Prog_CommandLabel(Prog_CommandKind_Undo), S("Undo")));
    // Only a drive on a local device is looked into for Windows; /proc's source is no device.
    Check(StrIsEqual(P__MountPoint(&arena, S("/mnt/My\\040Disk")), S("/mnt/My Disk")) && !P__LocalMount(&arena, S("/proc")));
#endif

    // Bookmarks and recents at or inside a renamed folder follow it; a name that only starts the same stays.
    {
        Prog_State moved = {0};
        String marks[] = { S("/a/Downloads"), S("/a/Other"), S("/a/DownloadsX") }, recent[] = { S("/a/Downloads/file.txt"), S("/a/Downloadsy") };
        Prog_RecentRank ranks[2] = { { .score = 2, .ordinal = 2 }, { .score = 1, .ordinal = 1 } };
        Prog_SetList(&moved.sidebar.bookmarkArena, &moved.sidebar.bookmarks, marks, 3);
        Prog_SetRecents(&moved, recent, ranks, 2);
        String from = S("/a/Downloads"), to = S("/a/Downloads1");
        Prog_FollowMoved(&moved, &from, &to, 1);
        Check(StrIsEqual(moved.sidebar.bookmarks.v[0], S("/a/Downloads1")) && StrIsEqual(moved.sidebar.bookmarks.v[1], S("/a/Other")) && StrIsEqual(moved.sidebar.bookmarks.v[2], S("/a/DownloadsX")));
        Check(StrIsEqual(moved.browser.recents.v[0], S("/a/Downloads1/file.txt")) && StrIsEqual(moved.browser.recents.v[1], S("/a/Downloadsy")));
        ArenaRelease(&moved.sidebar.bookmarkArena);
        ArenaRelease(&moved.browser.recentArena);
    }

    String file = Prog_JoinPath(&arena, fixture->path, S("settings.txt"));
    String text = {0};
    Check(!P_ReadFile(&arena, file, &text));
    Check(!P_WriteFile(&arena, file, S("first\nsecond\n")).code);
    Check(!P_WriteFile(&arena, file, S("replaced\n")).code);
    Check(P_ReadFile(&arena, file, &text) && StrIsEqual(text, S("replaced\n")));
    Check(P__TestRemovePath(fixture, S("settings.txt"), false));

    Check(P__TestMakeDirectory(fixture, S("Config")));
    String config = Prog_JoinPath(&arena, fixture->path, S("Config"));
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized) {
        Prog_LoadSettings(&state, config, config);
        // No asking GitHub for releases from a test.
        state.options.checkUpdates = false;
        Check(TestWaitDirectory(&state));
        // A first run starts with the user's folders bookmarked.
        u64 seeded = state.sidebar.bookmarks.header.count;
        // The folder it starts on is not counted as opened.
        Check(seeded <= 4 && state.browser.recents.header.count == 0);
        TestBrowsingCommand(&state, Prog_CommandKind_BookmarksToggle, 0);
        Check(state.sidebar.bookmarks.header.count == seeded + 1 && Prog_IsBookmarked(&state, fixture->path));
        u64 empty = TestEntryIndex(&state, S("Empty"));
        Check(empty != UINT64_MAX);
        Prog_OpenRow(&state, empty);
        Check(TestWaitDirectory(&state));
        Check(state.browser.recents.header.count == 1 && TestEndsWith(state.browser.recents.v[0], S("/Empty")) && !state.browser.recentRanks[0].file);
        ArenaClear(&state.frameArena);
        Prog_Command *open = Prog_QueueCommand(&state, Prog_CommandKind_SidebarOpen, Prog_Group_Bookmarks, 1, 0);
        open->target = seeded;
        Prog_ProcessCommands(&state);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
        // Saves run in jobs; releasing the state waits for them.
        Prog_Release(&state);
        state = (Prog_State){0};
        Check(Prog_Init(&state, fixture->path, NULL, NULL));
        Prog_LoadSettings(&state, config, config);
        state.options.checkUpdates = false;
        Check(state.sidebar.bookmarks.header.count == seeded + 1 && Prog_IsBookmarked(&state, fixture->path));
        // Opened as often, the later ranks first.
        Check(state.browser.recents.header.count == 2 && StrIsEqual(state.browser.recents.v[0], fixture->path) && TestEndsWith(state.browser.recents.v[1], S("/Empty")));
        TestBrowsingCommand(&state, Prog_CommandKind_RemoveBookmark, seeded);
        Check(state.sidebar.bookmarks.header.count == seeded && !Prog_IsBookmarked(&state, fixture->path));
        // Dropped folders are pinned where the drop points; one already pinned moves there.
        String pins[2] = { S("/pinned/first"), fixture->path };
        ArrayStr dropped = { .header = { .count = 2 }, .v = pins };
        Prog_PinBookmarks(&state, &dropped, 0);
        Check(state.sidebar.bookmarks.header.count == seeded + 2 && StrIsEqual(state.sidebar.bookmarks.v[0], pins[0]) && StrIsEqual(state.sidebar.bookmarks.v[1], pins[1]));
        dropped.header.count = 1;
        Prog_PinBookmarks(&state, &dropped, state.sidebar.bookmarks.header.count);
        Check(state.sidebar.bookmarks.header.count == seeded + 2 && StrIsEqual(state.sidebar.bookmarks.v[seeded + 1], pins[0]) && StrIsEqual(state.sidebar.bookmarks.v[0], pins[1]));
        Check(TestWaitDirectory(&state));
        // Up passes through the folder it goes to, which does not count as opening it.
        Prog_OpenRow(&state, TestEntryIndex(&state, S("Empty")));
        Check(TestWaitDirectory(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_Up, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
        Check(TestEndsWith(state.browser.recents.v[0], S("/Empty")) && StrIsEqual(state.browser.recents.v[1], fixture->path) && state.browser.recentRanks[1].score == Prog_RecentScoreNew);
        // A recent folder that is gone is dropped by the next check, and the others stay.
        Prog_AddRecent(&state, Prog_JoinPath(&arena, fixture->path, S("Gone")), false, false);
        u64 before = state.browser.recents.header.count;
        Prog_CheckRecents(&state);
        for (u64 start = PlatformNowMicroseconds(); state.browser.recentsCheckJob && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
        Check(!state.browser.recentsCheckJob && state.browser.recents.header.count == before - 1 && TestEndsWith(state.browser.recents.v[0], S("/Empty")));
        Prog_Release(&state);
    }
    Check(P__TestRemovePath(fixture, S("Config/Bookmarks.conf"), false));
    Check(P__TestRemovePath(fixture, S("Config/Recents.conf"), false));
    Check(P__TestRemovePath(fixture, S("Config/Session.conf"), false));
    Check(P__TestRemovePath(fixture, S("Config"), true));
    ArenaRelease(&arena);
}

// Places hidden and moved keep to it, by path, and on Linux the folders GTK's bookmarks name are places too.
function void TestPlaces(TestFileFixture *fixture)
{
    Arena arena = {0};
    Prog_State state = {0};
    String paths[] = { S("This PC"), S("/a"), S("/b"), S("/c") };
    for (u32 i = 0; i < CArrayCount(paths); ++i) ArrayPush(&state.sidebar.placesArena, state.sidebar.places, ((P_Place){ .name = paths[i], .path = paths[i] }));
    Prog_MovePlace(&state, 3, 1);
    Check(StrIsEqual(state.sidebar.places.v[1].path, S("/c")) && StrIsEqual(state.sidebar.places.v[3].path, S("/b")) && state.sidebar.placesOrder.header.count == 4);
    Prog_MovePlace(&state, 1, 4);
    Check(StrIsEqual(state.sidebar.places.v[3].path, S("/c")) && StrIsEqual(state.sidebar.places.v[1].path, S("/a")));
    // A new listing comes in the default order, which the kept one sorts, a folder it does not name after the others.
    state.sidebar.places = (P_ArrayPlace){0};
    String listed[] = { S("This PC"), S("/new"), S("/a"), S("/b"), S("/c") };
    for (u32 i = 0; i < CArrayCount(listed); ++i) ArrayPush(&state.sidebar.placesArena, state.sidebar.places, ((P_Place){ .name = listed[i], .path = listed[i] }));
    Prog__OrderPlaces(&state);
    Check(StrIsEqual(state.sidebar.places.v[3].path, S("/c")) && StrIsEqual(state.sidebar.places.v[4].path, S("/new")));
    Prog_TogglePlaceHidden(&state, 1);
    Check(Prog_PlaceHidden(&state, state.sidebar.places.v[1].path) && state.sidebar.placesHidden.header.count == 1);
    Prog_TogglePlaceHidden(&state, 1);
    Check(!state.sidebar.placesHidden.header.count);
    // A group moves before another, and back in their own order the groups are not kept.
    Prog_MoveGroup(&state, Prog_Group_Places, 2);
    Check(state.sidebar.groupsOrdered && Prog_SidebarGroupAt(&state, 2) == Prog_Group_Places && Prog_SidebarGroupAt(&state, 3) == Prog_Group_Storage);
    Prog_MoveGroup(&state, Prog_Group_Places, 4);
    Check(!state.sidebar.groupsOrdered && Prog_SidebarGroupAt(&state, 3) == Prog_Group_Places);
    Prog_MoveGroup(&state, Prog_Group_Recents, 0);
    Check(!state.sidebar.groupsOrdered);
    ArenaRelease(&state.sidebar.placesArena);
    ArenaRelease(&state.sidebar.placesOrderArena);
    ArenaRelease(&state.sidebar.placesHiddenArena);
    // A program or a script takes the files dropped on it on Windows, whatever its name's case; a folder named so, or a document, does not.
    Prog_Entry program = { .file = { .name = S("Setup.EXE"), .kind = P_FileKind_File } }, notes = { .file = { .name = S("notes.txt"), .kind = P_FileKind_File } };
    Prog_Entry named = { .file = { .name = S("tools.cmd"), .kind = P_FileKind_Directory } };
#if defined(_WIN32)
    Check(Prog_RunsDropped(&program) && !Prog_RunsDropped(&notes) && !Prog_RunsDropped(&named));
#else
    Check(!Prog_RunsDropped(&program) && !Prog_RunsDropped(&notes) && !Prog_RunsDropped(&named));
#endif
#if defined(__linux__)
    {
        String config = Prog_JoinPath(&arena, fixture->path, S("gtk-config")), created = {0};
        Check(!P_CreateItem(&arena, fixture->path, S("gtk-config"), true, &created).code && !P_CreateItem(&arena, config, S("gtk-3.0"), true, &created).code);
        String folder = Prog_JoinPath(&arena, fixture->path, S("Folder2"));
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("gtk-3.0/bookmarks")), StrFormat(&arena, "file://%S Second\nfile:///nowhere/gone\nsftp://host/x\n", folder)).code);
        const char *previous = getenv("XDG_CONFIG_HOME");
        String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
        setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, config), 1);
        P_ArrayPlace places = P_UserPlaces(&arena);
        b32 found = false;
        for (u64 i = 0; i < places.header.count; ++i) found |= StrIsEqual(places.v[i].path, folder) && StrIsEqual(places.v[i].name, S("Second"));
        Check(found);
        if (saved.length) setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, saved), 1);
        else unsetenv("XDG_CONFIG_HOME");
        TestRemoveTree(&arena, fixture, S("gtk-config"));
    }
#endif
    (void)fixture;
    ArenaRelease(&arena);
}

// The Quick Access filter: its hotkey gives its box the keyboard, typing finds sidebar items by their names' letters in order, Enter keeps the
// filter and hands the keyboard back, Escape takes back what was typed since the box got the keyboard, and the clear button clears it.
function void TestQuickAccessFilter(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Check(TestWaitDirectory(&state));
    state.sidebar.hidden = true;
    TestRenameKey(&state, Key_F, KeyMod_Alt);
    Check(state.sidebar.filtering && !state.sidebar.hidden);
    // Each character comes after its key, as typing sends them.
    TestRenameKey(&state, Key_D, 0);
    TestRenameType(&state, S("d"));
    TestRenameKey(&state, Key_L, 0);
    TestRenameType(&state, S("l"));
    Check(StrIsEqual(Prog_EditText(&state.sidebar.filter), S("dl")) && !state.panel.filtering && !state.tab.filter.length);
    Check(Prog__SidebarFinds(&state, S("Downloads")) && !Prog__SidebarFinds(&state, S("Desktop")));
    u64 focused = state.tab.focusedRow;
    // With nothing laid out found, Enter only keeps the filter.
    TestRenameKey(&state, Key_Enter, 0);
    Prog__SidebarSettlePending(&state);
    Prog_ProcessCommands(&state);
    Check(!state.sidebar.filtering && state.sidebar.filter.length == 2 && StrIsEqual(state.tab.directory.path, fixture->path));
    TestRenameKey(&state, Key_Down, 0);
    Check(state.tab.focusedRow != focused || state.tab.directory.count < 2);
    TestBrowsingCommand(&state, Prog_CommandKind_StartQuickAccessFilter, 0);
    TestRenameKey(&state, Key_O, 0);
    TestRenameType(&state, S("o"));
    Check(StrIsEqual(Prog_EditText(&state.sidebar.filter), S("dlo")));
    // A group folded while the filter shows every group stays folded until it is cleared, leaving how it was left alone.
    b32 left = Prog_GroupOpen(&state, Prog_Group_Places);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleGroup, Prog_Group_Places);
    Check(!Prog_GroupShown(&state, Prog_Group_Places) && Prog_GroupShown(&state, Prog_Group_Recents) && Prog_GroupOpen(&state, Prog_Group_Places) == left);
    // Escape clears it.
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.sidebar.filtering && !state.sidebar.filter.length && Prog__SidebarFinds(&state, S("Desktop")) && Prog_GroupShown(&state, Prog_Group_Places) == left);
    // Enter opens the first folder it found, as the last build laid the sidebar out, and clears it.
    Arena arena = {0};
    String folder = Prog_JoinPath(&arena, fixture->path, S("Folder2"));
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, &folder, 1);
    Prog_SidebarStop stops[] = { { .group = Prog_Group_Bookmarks, .title = true, .node = UINT32_MAX }, { .group = Prog_Group_Bookmarks, .index = 0, .node = UINT32_MAX, .depth = 1 } };
    state.sidebar.stops = stops;
    state.sidebar.stopCount = CArrayCount(stops);
    // The list's Ctrl+J and Ctrl+K move through the sidebar as the arrows do.
    state.sidebar.keys = true;
    Prog_SidebarGo(&state, 0);
    TestRenameKey(&state, Key_J, KeyMod_Control);
    Check(Prog__SidebarAt(&state) == 1);
    TestRenameKey(&state, Key_K, KeyMod_Control);
    Check(Prog__SidebarAt(&state) == 0 && state.sidebar.keys);
    // Filtering takes the keyboard from the sidebar's rows to its box, and from the box Ctrl+J goes back into the sidebar, as Down does.
    TestBrowsingCommand(&state, Prog_CommandKind_StartQuickAccessFilter, 0);
    Check(!state.sidebar.keys && state.sidebar.filtering);
    TestRenameKey(&state, Key_J, KeyMod_Control);
    Prog__SidebarSettlePending(&state);
    Prog_ProcessCommands(&state);
    Check(state.sidebar.keys && !state.sidebar.filtering);
    // Ctrl+F from the sidebar's rows types into the list's filter, which takes the keyboard from them.
    state.sidebar.keys = true;
    TestRenameKey(&state, Key_F, KeyMod_Control);
    TestRenameKey(&state, Key_Q, 0);
    TestRenameType(&state, S("q"));
    Check(state.panel.filtering && StrIsEqual(Prog_EditText(&state.tab.filter), S("q")) && !state.sidebar.keys && !state.sidebar.filter.length);
    TestBrowsingCommand(&state, Prog_CommandKind_RemoveFilter, 0);
    state.sidebar.keys = true;
    // Escape from a folder found hands the keyboard back and clears the filter.
    state.sidebar.filter = (Prog_TextEdit){0};
    Prog_EditInsert(&state.sidebar.filter, 'f');
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.sidebar.keys && !state.sidebar.filter.length);
    TestBrowsingCommand(&state, Prog_CommandKind_StartQuickAccessFilter, 0);
    TestRenameKey(&state, Key_F, 0);
    TestRenameType(&state, S("f"));
    TestRenameKey(&state, Key_Enter, 0);
    // What it found is known once the build lays it out.
    Check(state.sidebar.pending == 1);
    Prog__SidebarSettlePending(&state);
    Prog_ProcessCommands(&state);
    Check(TestWaitDirectory(&state) && Prog_PathsEqual(state.tab.directory.path, folder) && !state.sidebar.filtering && !state.sidebar.filter.length);
    state.sidebar.stops = NULL;
    state.sidebar.stopCount = 0;
    ArenaRelease(&arena);
    Prog_Release(&state);
}

// The user's own groups: made, named, their folders added, moved and taken out, folded and deleted, the groups' order keeping up, and read
// back from Groups.conf.
function void TestUserGroups(TestFileFixture *fixture)
{
    Arena arena = {0};
    Prog_State state = {0};
    Prog_UserGroupNew(&state, S("Work"));
    Prog_UserGroupNew(&state, S("Games"));
    Check(state.sidebar.userGroupCount == 2 && Prog_SidebarGroupCount(&state) == Prog_Group_Count + 2 && StrIsEqual(state.sidebar.userGroups[1].name, S("Games")));
    ArrayStr folders = {0};
    ArrayPush(&arena, folders, S("/a"));
    ArrayPush(&arena, folders, S("/b"));
    Prog_UserGroupAdd(&state, 0, &folders, UINT64_MAX);
    ArrayStr more = {0};
    ArrayPush(&arena, more, S("/c"));
    ArrayPush(&arena, more, S("/a"));
    Prog_UserGroupAdd(&state, 0, &more, 0);
    const ArrayStr *work = &state.sidebar.userGroups[0].folders;
    Check(work->header.count == 3 && StrIsEqual(work->v[0], S("/c")) && StrIsEqual(work->v[1], S("/a")) && StrIsEqual(work->v[2], S("/b")));
    Prog_UserGroupMove(&state, 0, 0, 3);
    Check(StrIsEqual(state.sidebar.userGroups[0].folders.v[2], S("/c")) && StrIsEqual(state.sidebar.userGroups[0].folders.v[0], S("/a")));
    Prog_UserGroupRemove(&state, 0, 1);
    Check(state.sidebar.userGroups[0].folders.header.count == 2 && StrIsEqual(state.sidebar.userGroups[0].folders.v[1], S("/c")));
    Prog_UserGroupRename(&state, 1, S("Play"));
    Prog_UserGroupFold(&state, 1);
    Check(StrIsEqual(state.sidebar.userGroups[1].name, S("Play")) && state.sidebar.userGroups[1].closed && !Prog_GroupOpen(&state, (Prog_Group)(Prog_Group_Count + 1)) && Prog_GroupOpen(&state, (Prog_Group)Prog_Group_Count));
    Check(StrIsEqual(Prog_SidebarPath(&state, (Prog_Group)Prog_Group_Count, 1), S("/c")));
    // A group moved up keeps its place when another is deleted, and the numbers after the deleted one move down.
    Prog_MoveGroup(&state, Prog_Group_Count + 1, Prog_Group_Count);
    Check(state.sidebar.groupsOrdered && Prog_SidebarGroupAt(&state, Prog_Group_Count) == Prog_Group_Count + 1);
    // Go To's fold of the group after it moves down with it.
    state.goTo.groupsFolded = 2;
    Prog_UserGroupDelete(&state, 0);
    Check(state.sidebar.userGroupCount == 1 && StrIsEqual(state.sidebar.userGroups[0].name, S("Play")) && Prog_SidebarGroupAt(&state, Prog_Group_Count) == Prog_Group_Count);
    Check(state.goTo.groupsFolded == 1);
    state.goTo.groupsFolded = 0;
    // Read back as written, a line each: folded, its name and its folders, a tab apart; a line without a name is left out.
    String file = Prog_JoinPath(&arena, fixture->path, S("Groups.conf"));
    Check(!P_WriteFile(&arena, file, S("0\tWork\t/a\t/b\n1\tEmpty\nLonely\n")).code);
    state.configDirectory = fixture->path;
    Prog_LoadUserGroups(&state);
    Check(state.sidebar.userGroupCount == 2 && StrIsEqual(state.sidebar.userGroups[0].name, S("Work")) && state.sidebar.userGroups[0].folders.header.count == 2 && state.sidebar.userGroups[1].closed);
    // The order kept from before has each group once, the one more read in last.
    Check(Prog_SidebarGroupAt(&state, Prog_Group_Count) == Prog_Group_Count && Prog_SidebarGroupAt(&state, Prog_Group_Count + 1) == Prog_Group_Count + 1);
    Check(!state.sidebar.userGroups[1].folders.header.count && StrIsEqual(state.sidebar.userGroups[1].name, S("Empty")));
    // Go To lists a group's folders as a section of its own, which folds as the others do, and searches them.
    u32 offered = 0;
    String folder = {0};
    Prog_GoToItem *found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered == 2 && found[0].section == Prog_GoToSection_Count && StrIsEqual(found[1].path, S("/b")));
    state.goTo.groupsFolded = 1;
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered == 0 && Prog_GoToFolded(&state, Prog_GoToSection_Count));
    Prog_EditReplace(&state.palette.text, (const u8 *)"b", 1);
    found = Prog_GoToMatches(&state, &offered, &folder);
    Check(offered >= 1 && StrIsEqual(found[0].path, S("/b")));
    P__TestRemovePath(fixture, S("Groups.conf"), false);
    ArenaRelease(&state.sidebar.userGroupsArena);
    ArenaRelease(&arena);
}

// A key in the sidebar, with the keyboard there; returns whether it was used.
function b32 TestSidebarKey(Prog_State *state, Key key, KeyMods mods)
{
    PlatformEvent event = { .kind = PlatformEventKind_KeyDown, .key = key, .mods = mods };
    return Prog_SidebarKey(state, &event, 0);
}

// The keyboard in the sidebar goes through the rows the build laid out, and Alt with Up or Down moves a bookmark past the next one shown.
function void TestSidebarKeys(void)
{
    Prog_State state = {0};
    String marks[] = { S("/a"), S("/b"), S("/c") };
    Prog_SetList(&state.sidebar.bookmarkArena, &state.sidebar.bookmarks, marks, 3);
    Prog_SidebarStop stops[] = {
        { .group = Prog_Group_Bookmarks, .title = true, .node = UINT32_MAX, .depth = 0 },
        { .group = Prog_Group_Bookmarks, .index = 0, .node = UINT32_MAX, .depth = 1, .path = S("/a") },
        { .group = Prog_Group_Bookmarks, .index = 1, .node = UINT32_MAX, .depth = 1, .path = S("/b") },
        { .group = Prog_Group_Bookmarks, .index = 2, .node = UINT32_MAX, .depth = 1, .path = S("/c") },
        { .group = Prog_Group_Storage, .title = true, .node = UINT32_MAX, .depth = 0 },
    };
    state.sidebar.stops = stops;
    state.sidebar.stopCount = CArrayCount(stops);
    state.sidebar.keys = true;
    state.sidebar.atGroup = UINT32_MAX;
    // It starts on the first item, and stops at the ends.
    Check(Prog__SidebarAt(&state) == 1);
    Prog_SidebarGo(&state, 1);
    Check(TestSidebarKey(&state, Key_Down, 0) && TestSidebarKey(&state, Key_Down, 0) && Prog__SidebarAt(&state) == 3 && StrIsEqual(state.sidebar.atPath, S("/c")));
    Check(TestSidebarKey(&state, Key_End, 0) && Prog__SidebarAt(&state) == 4 && TestSidebarKey(&state, Key_Down, 0) && Prog__SidebarAt(&state) == 4);
    Check(TestSidebarKey(&state, Key_Home, 0) && Prog__SidebarAt(&state) == 0);
    // Left from an item goes up to its group's title.
    Prog_SidebarGo(&state, 2);
    Check(TestSidebarKey(&state, Key_Left, 0) && Prog__SidebarAt(&state) == 0);
    // The last bookmark goes up past the one before it, and the keyboard goes with it; the first goes no higher, nor the last lower.
    Prog_SidebarGo(&state, 3);
    state.commandFirst = NULL;
    Check(TestSidebarKey(&state, Key_Up, KeyMod_Alt) && state.commandFirst && state.commandFirst->kind == Prog_CommandKind_BookmarkMove);
    Check(state.commandFirst->row == 2 && state.commandFirst->target == 1 && StrIsEqual(state.sidebar.atPath, S("/c")));
    ArrayStr one = {0};
    ArrayPush(&state.frameArena, one, S("/c"));
    Prog_PinBookmarks(&state, &one, state.commandFirst->target);
    Check(StrIsEqual(state.sidebar.bookmarks.v[1], S("/c")) && StrIsEqual(state.sidebar.bookmarks.v[2], S("/b")));
    state.commandFirst = NULL;
    Prog_SidebarGo(&state, 1);
    Check(TestSidebarKey(&state, Key_Up, KeyMod_Alt) && !state.commandFirst);
    Prog_SidebarGo(&state, 3);
    Check(TestSidebarKey(&state, Key_Down, KeyMod_Alt) && !state.commandFirst);
    // The last bookmark gone, the keyboard stays in its group, on the one before it, rather than going on to the next group's title.
    Prog_SidebarGo(&state, 3);
    state.sidebar.stopCount = 4;
    stops[3] = stops[4];
    Check(Prog__SidebarAt(&state) == 2);
    // With no rows, as when the filter finds nothing, Enter is kept from the list.
    state.sidebar.stopCount = 0;
    Check(TestSidebarKey(&state, Key_Enter, 0) && TestSidebarKey(&state, Key_Down, 0) && !state.commandFirst);
    // Escape hands the keyboard back.
    Check(TestSidebarKey(&state, Key_Escape, 0) && !state.sidebar.keys);
    ArenaRelease(&state.frameArena);
    ArenaRelease(&state.sidebar.bookmarkArena);
}

// Names edited in their sidebar rows: a new group made at once as "New group", numbered past one taken, with its name selected to be typed
// over, which Escape keeps; a folder of a group renamed on disk, the group following it; and a place, which is not renamed from there.
function void TestSidebarNames(TestFileFixture *fixture)
{
    Arena arena = {0};
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Check(TestWaitDirectory(&state));
    TestBrowsingCommand(&state, Prog_CommandKind_GroupNew, 0);
    Check(state.sidebar.userGroupCount == 1 && StrIsEqual(state.sidebar.userGroups[0].name, S("New group")) && state.browser.layoutSaving && state.sidebar.nameFor == 1 && state.sidebar.nameGroup == 0);
    Check(StrIsEqual(Prog_EditText(&state.browser.layoutName), S("New group")) && state.browser.layoutName.anchor == 0 && state.browser.layoutName.cursor == state.browser.layoutName.length);
    TestBrowsingCommand(&state, Prog_CommandKind_LayoutSaveButton, 2);
    Check(!state.browser.layoutSaving && !state.sidebar.nameFor && StrIsEqual(state.sidebar.userGroups[0].name, S("New group")));
    TestBrowsingCommand(&state, Prog_CommandKind_GroupNew, 0);
    Check(state.sidebar.userGroupCount == 2 && StrIsEqual(state.sidebar.userGroups[1].name, S("New group (2)")) && state.sidebar.nameGroup == 1);
    Prog_EditReplace(&state.browser.layoutName, (const u8 *)"Work", 4);
    TestBrowsingCommand(&state, Prog_CommandKind_LayoutSaveButton, 0);
    Check(!state.browser.layoutSaving && StrIsEqual(state.sidebar.userGroups[1].name, S("Work")));
    // Its title's Rename edits it again, and an empty name leaves it as it was.
    TestBrowsingCommand(&state, Prog_CommandKind_GroupRename, Prog_Group_Count + 1);
    Check(state.browser.layoutSaving && state.sidebar.nameFor == 1 && StrIsEqual(Prog_EditText(&state.browser.layoutName), S("Work")));
    Prog_EditReplace(&state.browser.layoutName, (const u8 *)"", 0);
    TestBrowsingCommand(&state, Prog_CommandKind_LayoutSaveButton, 0);
    Check(StrIsEqual(state.sidebar.userGroups[1].name, S("Work")));
    String made = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Renamable"), true, &made).code && StrIsEqual(made, S("Renamable")));
    ArrayStr folders = {0};
    ArrayPush(&arena, folders, Prog_JoinPath(&arena, fixture->path, made));
    Prog_UserGroupAdd(&state, 1, &folders, UINT64_MAX);
    TestBrowsingCommand(&state, Prog_CommandKind_SidebarRename, Prog_Group_Count + 1);
    Check(state.browser.layoutSaving && state.sidebar.nameFor == 2 && StrIsEqual(Prog_EditText(&state.browser.layoutName), S("Renamable")) && state.browser.layoutName.cursor == 9 && !state.browser.layoutName.anchor);
    Prog_EditReplace(&state.browser.layoutName, (const u8 *)"Renamed", 7);
    TestBrowsingCommand(&state, Prog_CommandKind_LayoutSaveButton, 0);
    String renamed = Prog_JoinPath(&arena, fixture->path, S("Renamed"));
    b32 followed = false;
    for (u64 start = PlatformNowMicroseconds(); !followed && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
        followed = state.sidebar.userGroups[1].folders.header.count == 1 && StrIsEqual(state.sidebar.userGroups[1].folders.v[0], renamed);
    }
    Check(followed && P_IsDirectory(renamed) && !P_PathExists(Prog_JoinPath(&arena, fixture->path, S("Renamable"))));
    Check(P__TestRemovePath(fixture, S("Renamed"), true));
    // A place is not renamed from the sidebar.
    if (state.sidebar.places.header.count) {
        TestBrowsingCommand(&state, Prog_CommandKind_SidebarRename, Prog_Group_Places);
        Check(!state.browser.layoutSaving);
    }
    Prog_Release(&state);
    ArenaRelease(&arena);
}

// Takes completions until the sidebar tree's folder `path` is listed, with no listing of it under way.
function b32 TestWaitTree(Prog_State *state, String path)
{
    for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(state);
        u32 node = Prog_TreeNodeOf(state, path, false);
        if (node != UINT32_MAX && state->sidebar.treeNodes.v[node].listed && !state->sidebar.treeNodes.v[node].listing) return true;
        P__TestPause();
    }
    return false;
}

// The sidebar's tree unfolds down to the folder shown from the drive holding it, lists a folder's subfolders sorted by name with their hidden marks, lists them again when they change, and folds; its rows open their folders as the sidebar's others do, and are not renamed from it.
function void TestSidebarTree(TestFileFixture *fixture)
{
    Arena arena = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Tree"), true, &created).code);
    String root = Prog_JoinPath(&arena, fixture->path, S("Tree"));
    Check(!P_CreateItem(&arena, root, S("b10"), true, &created).code);
    Check(!P_CreateItem(&arena, root, S("b9"), true, &created).code);
    Check(!P_CreateItem(&arena, root, S(".dot"), true, &created).code);
    Check(!P_CreateItem(&arena, root, S("file.txt"), false, &created).code);
    String shown = Prog_JoinPath(&arena, root, S("b9")), outer = Prog_JoinPath(&arena, root, S("b10"));
    Check(!P_CreateItem(&arena, outer, S("deep"), true, &created).code);
    Prog_State state = {0};
    Check(Prog_Init(&state, shown, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) goto finish;
    Check(TestWaitDirectory(&state));
    state.options.sidebarTree = true;
    state.sidebar.drives = (P_ArrayPlace){0};
    ArrayPush(&arena, state.sidebar.drives, ((P_Place){ .path = root }));
    Check(TestWaitTree(&state, root));
    u32 node = Prog_TreeNodeOf(&state, root, false);
    const Prog_TreeNode *folder = &state.sidebar.treeNodes.v[node];
    Check(folder->open && state.sidebar.treeReveal && StrIsEqual(state.sidebar.treeFollowed, shown) && folder->childCount == 3);
    Check(StrIsEqual(state.sidebar.treeNodes.v[folder->children[0]].path, Prog_JoinPath(&arena, root, S(".dot"))) && state.sidebar.treeNodes.v[folder->children[0]].hidden);
    Check(StrIsEqual(state.sidebar.treeNodes.v[folder->children[1]].path, shown) && StrIsEqual(state.sidebar.treeNodes.v[folder->children[2]].path, Prog_JoinPath(&arena, root, S("b10"))));
    // The folder shown, without subfolders, is listed by its own listing, and its row opens it.
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    u32 inner = Prog_TreeNodeOf(&state, shown, false);
    Check(inner != UINT32_MAX && state.sidebar.treeNodes.v[inner].listed && !state.sidebar.treeNodes.v[inner].childCount);
    Check(StrIsEqual(Prog_SidebarPath(&state, Prog_Group_Tree, inner | ((u64)2 << 32)), shown) && !Prog_SidebarRenamable(Prog_Group_Tree, shown));
    // A folder made in it is there once the tree hears of the change.
    Check(!P_CreateItem(&arena, root, S("a1"), true, &created).code);
    Prog_TreeChanged(&state, root);
    Check(TestWaitTree(&state, root));
    folder = &state.sidebar.treeNodes.v[node];
    Check(folder->childCount == 4 && StrIsEqual(state.sidebar.treeNodes.v[folder->children[1]].path, Prog_JoinPath(&arena, root, S("a1"))));
    // Where paths ignore case, one typed in other case is the same folder.
    if (P_PathsIgnoreCase()) {
        u8 *loud = ArenaPushArray(&arena, root.length, u8);
        for (u64 i = 0; i < root.length; ++i) loud[i] = (u8)(root.value[i] >= 'a' && root.value[i] <= 'z' ? root.value[i] - 32 : root.value[i]);
        Check(Prog_TreeNodeOf(&state, StrMake((const char *)loud, root.length), false) == node);
    }
    // Copied down to what it shows, it keeps the unfolded folder's subfolders, and a folded one's known to be none, and lets the other folded ones' go.
    u32 middle = Prog_TreeNodeOf(&state, outer, false);
    Prog_SidebarTreeToggle(&state, middle);
    Check(TestWaitTree(&state, outer) && state.sidebar.treeNodes.v[middle].childCount == 1);
    Prog_SidebarTreeToggle(&state, middle);
    Prog__TreeCompact(&state);
    node = Prog_TreeNodeOf(&state, root, false);
    inner = Prog_TreeNodeOf(&state, shown, false);
    middle = Prog_TreeNodeOf(&state, outer, false);
    Check(node != UINT32_MAX && state.sidebar.treeNodes.v[node].open && state.sidebar.treeNodes.v[node].listed && state.sidebar.treeNodes.v[node].childCount == 4);
    Check(inner != UINT32_MAX && state.sidebar.treeNodes.v[inner].listed && middle != UINT32_MAX && !state.sidebar.treeNodes.v[middle].listed && state.sidebar.treeKept == state.sidebar.treeNodes.header.count);
    // The drive folded and then shown stays folded, and its listing, which leaves the hidden folder out, has the tree list it whole.
    Prog_SidebarTreeToggle(&state, node);
    Check(!state.sidebar.treeNodes.v[node].open);
    Prog_RequestDirectory(&state, root, true, 0);
    Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, root) && TestWaitTree(&state, root));
    folder = &state.sidebar.treeNodes.v[node];
    Check(!folder->open && folder->childCount == 4 && StrIsEqual(state.sidebar.treeNodes.v[folder->children[0]].path, Prog_JoinPath(&arena, root, S(".dot"))));
finish:
    Prog_Release(&state);
    TestRemoveTree(&arena, fixture, S("Tree"));
    ArenaRelease(&arena);
}

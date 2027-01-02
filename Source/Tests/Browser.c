// Program/Browser/: the open folder, its tabs and its panels.

// One box selection over view positions [from, to) of a one-item-per-line list with 10-pixel rows; an empty range draws no box.
function void TestMarquee(Prog_State *state, KeyMods mods, u64 from, u64 to, u32 down)
{
    ArenaClear(&state->frameArena);
    state->panel.gridColumns = 1;
    state->panel.gridPitch = (UI_Vec2){ 100, 10 };
    state->panel.gridItem = (R_Rect){ 0, 0, 100, 10 };
    state->panel.marqueeBox = from < to ? (R_Rect){ 40, (f32)from * 10 + 1, 60, (f32)to * 10 - 1 } : (R_Rect){0};
    Prog_QueueCommand(state, Prog_CommandKind_MarqueeStart, 0, 0, 0)->mods = mods;
    Prog_QueueCommand(state, Prog_CommandKind_MarqueeSelect, 0, down, 0);
    Prog_ProcessCommands(state);
}

typedef struct TestStaleJobInput {
    Prog_ListInput listing;
    _Atomic u32 *started;
    atomic_bool *gate;
} TestStaleJobInput;

function void TestStaleJobCallback(P_Job *job)
{
    TestStaleJobInput *input = job->input;
    atomic_fetch_add(input->started, 1);
    u64 start = PlatformNowMicroseconds();
    while (!atomic_load(input->gate) && !P_IsCancelled(&job->cancelToken) && PlatformNowMicroseconds() - start < Millions(5)) P__TestPause();
    Prog_Directory *result = ArenaPushStruct(&job->arena, Prog_Directory);
    result->path = StrCopy(&job->arena, S("stale directory"));
    job->result = result;
}

function void TestStaleCompletion(Prog_State *state, TestFileFixture *fixture)
{
    _Atomic u32 started = 0;
    atomic_bool gate = false;
    const Prog_JobType type = { .name = "Stale", .queue = Prog_Queue_Quick, .run = TestStaleJobCallback, .done = Prog__ListingDone };
    P_Job *stale = Prog_JobCreate(state, &type, Prog_JobOwner_Window);
    TestStaleJobInput *input = ArenaPushStruct(&stale->arena, TestStaleJobInput);
    input->listing.generation = state->panel.generation;
    input->started = &started;
    input->gate = &gate;
    stale->input = input;
    P_JobSubmit(stale);
    Check(TestWaitStarted(&started, 1));
    String empty = Prog_JoinPath(&state->frameArena, fixture->path, S("Empty"));
    Prog_RequestDirectory(state, empty, true, 0);
    Check(TestWaitDirectory(state));
    Check(StrIsEqual(state->tab.directory.path, empty) && !state->tab.directory.count && !state->panel.error.length);
    atomic_store(&gate, true);
    u64 start = PlatformNowMicroseconds();
    b32 ready = false;
    while (!ready && PlatformNowMicroseconds() - start < Millions(5)) {
        P__MutexLock(&state->queues[Prog_Queue_Quick].mutex);
        ready = state->queues[Prog_Queue_Quick].completedFirst != NULL;
        P__MutexUnlock(&state->queues[Prog_Queue_Quick].mutex);
        if (!ready) P__TestPause();
    }
    Check(ready);
    Prog_Tick(state);
    Check(StrIsEqual(state->tab.directory.path, empty) && !state->tab.directory.count && !state->panel.error.length);
    if (!ready) P_JobsShutdown(&state->queues[Prog_Queue_Quick]);
}

// The keyed sort orders random names, with digits, case, punctuation, labels and ties, as the entries' comparison does, and keeps ties in place;
// enough of them for the sort to run on several lanes.
function void TestSortKeys(void)
{
    Arena arena = {0};
    u64 count = 70000;
    Prog_Entry *entries = ArenaPushArray(&arena, count, Prog_Entry), *buffer = ArenaPushArray(&arena, count, Prog_Entry);
    const char alphabet[] = "aAbB0129 _.-z\xC3\xA9";
    const char *types[] = { "Text", "text", "PNG File", "PNG", "" };
    u64 seed = 7;
    for (u64 i = 0; i < count; ++i) {
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        u32 r = (u32)(seed >> 33);
        u64 length = r % 11;
        char *name = ArenaPushArray(&arena, length + 1, char);
        for (u64 k = 0; k < length; ++k) {
            seed = seed * 6364136223846793005ull + 1442695040888963407ull;
            name[k] = alphabet[(seed >> 40) % (sizeof(alphabet) - 1)];
        }
        Prog_Entry *entry = &entries[i];
        entry->file.name = StrMake(name, length);
        if (r % 17 == 0) entry->label = S("label");
        entry->file.kind = r % 5 == 0 ? P_FileKind_Directory : P_FileKind_File;
        entry->file.size = r % 4;
        entry->file.modifiedTimeUnix = (i64)(r % 7) - 3;
        // Items saved within one second go by the ticks inside it.
        entry->file.modifiedTicks = (u32)((r * UINT64_C(7919)) % 10000000);
        entry->type = StrFromCStr(types[r % 5]);
        entry->recentFirst = r % 23 == 0;
        entry->shownFrame = i;
    }
    Prog_Sort sorts[] = { Prog_Sort_Name, Prog_Sort_Type, Prog_Sort_Size, Prog_Sort_Modified };
    for (u32 s = 0; s < CArrayCount(sorts); ++s) {
        for (u32 d = 0; d < 2; ++d) {
            Prog_FolderSort folders = d ? Prog_FolderSort_Mixed : Prog_FolderSort_First;
            Prog_Entry *sorted = Prog_SortEntries(entries, buffer, count, sorts[s], d != 0, folders, NULL);
            Check(sorted != NULL);
            b32 ordered = true;
            for (u64 i = 1; sorted && i < count; ++i) {
                i32 order = Prog__CompareEntries(&sorted[i - 1], &sorted[i], sorts[s], d != 0, folders);
                ordered &= order < 0 || (order == 0 && sorted[i - 1].shownFrame < sorted[i].shownFrame);
            }
            Check(ordered);
        }
    }
    ArenaRelease(&arena);
}

// The types a listing shows: none picked shows every type, and picking one again takes it out.
function void TestTypeFilter(void)
{
    Prog_TypeFilter types = {0};
    Check(Prog_TypeShown(&types, S("PNG File")));
    Check(Prog_ToggleType(&types, S("PNG File")) && Prog_TypeShown(&types, S("PNG File")) && !Prog_TypeShown(&types, S("File folder")));
    Check(Prog_ToggleType(&types, S("File folder")) && Prog_ToggleType(&types, S("PNG File")));
    Check(!Prog_TypeShown(&types, S("PNG File")) && Prog_TypeShown(&types, S("File folder")) && types.length == S("File folder").length + 1);
    Check(Prog_ToggleType(&types, S("File folder")) && !types.length && Prog_TypeShown(&types, S("ZIP File")));
}

// The sidebar shows the best recents with the three opened last always among them, and every tenth open lowers all the others.
function void TestRecentsRanking(void)
{
    Arena arena = {0};
    Prog_State state = { .options.storeRecents = Prog_StoreRecents_Session };
    String paths[12];
    Prog_RecentRank ranks[12];
    // Eleven folders opened often, and one opened last, once.
    for (u32 i = 0; i < 12; ++i) {
        paths[i] = StrFormat(&arena, "/r/%u", i);
        ranks[i] = (Prog_RecentRank){ .ordinal = i + 1, .score = i == 11 ? Prog_RecentScoreNew : Prog_RecentScoreMax };
    }
    Prog_SetRecents(&state, paths, ranks, 12);
    u64 shown[Prog_ShownRecentCount];
    u32 count = Prog_ShownRecents(&state, shown);
    Check(count == Prog_ShownRecentCount && StrIsEqual(state.browser.recents.v[shown[count - 1]], S("/r/11")));
    b32 dropped = true;
    for (u32 n = 0; n < count; ++n) dropped &= !StrIsEqual(state.browser.recents.v[shown[n]], S("/r/1")) && !StrIsEqual(state.browser.recents.v[shown[n]], S("/r/0"));
    Check(dropped);
    // A hidden one is left out while hidden items are, and its slot goes to the next best.
    for (u64 i = 0; i < state.browser.recents.header.count; ++i) state.browser.recentRanks[i].hidden = (b8)StrIsEqual(state.browser.recents.v[i], S("/r/11"));
    count = Prog_ShownRecents(&state, shown);
    Check(count == Prog_ShownRecentCount && StrIsEqual(state.browser.recents.v[shown[count - 1]], S("/r/1")));
    state.tab.showHidden = true;
    count = Prog_ShownRecents(&state, shown);
    Check(StrIsEqual(state.browser.recents.v[shown[count - 1]], S("/r/11")));
    state.browser.recentRanks[state.browser.recents.header.count - 1].hidden = false;
    // The twentieth open.
    state.browser.recentOrdinal = 19;
    Prog_AddRecent(&state, S("/r/0"), false, false);
    for (u64 i = 0; i < state.browser.recents.header.count; ++i) {
        u8 expected = StrIsEqual(state.browser.recents.v[i], S("/r/0")) ? Prog_RecentScoreMax : StrIsEqual(state.browser.recents.v[i], S("/r/11")) ? Prog_RecentScoreNew - 1 : Prog_RecentScoreMax - 1;
        Check(state.browser.recentRanks[i].score == expected);
    }
    ArenaRelease(&state.browser.recentArena);
    ArenaRelease(&arena);
}

function void TestProgramVirtualRows(void)
{
    Prog_State state = {0};
    state.tab.directory.path = S("/fixture");
    state.tab.directory.count = 1000;
    state.tab.directory.entries = ArenaPushArray(&state.tab.directoryArena, state.tab.directory.count, Prog_Entry);
    for (u64 i = 0; i < state.tab.directory.count; ++i) {
        state.tab.directory.entries[i].file.name = StrFormat(&state.tab.directoryArena, "item-%u.txt", (u32)i);
        state.tab.directory.entries[i].type = S("txt file");
    }
    Prog_ApplyFilter(&state, false);
    // The panel's blocks are keyed from its seed.
    Prog_EnsureTab(&state);
    UI_Key listKey = UI_KeyFromStr(Prog_PanelKeySeed(state.panels[0].id), S("Files"));
    UI_Key directoryKey = UI_KeyFromStr(listKey, state.tab.directory.path);
    for (u32 frame = 0; frame < 2; ++frame) {
        if (frame) {
            state.tab.hasFocus = true;
            state.tab.focusedRow = state.tab.directory.count - 1;
            state.panel.revealFocus = true;
        }
        TestUIBegin(&state.ui, &state.frameArena, (PlatformEventList){0}, frame);
        Prog_BuildUI(&state, &TestUIFont, &TestUIFont, 1);
        UI_EndFrame();
        UI_Block *list = UI_Find(listKey);
        // The rows, and past them the overscroll's room, which once laid out is half the view.
        f32 tall = (f32)state.tab.directory.count * Prog_RowHeight(&TestUIFont, 1), view = list ? list->rect.y1 - list->rect.y0 : 0;
        Check(list && (list->contentSize.y == tall || (frame && list->contentSize.y == tall + floorf(view * 0.5f))));
        if (!list) break;
        u64 rows = 0, retained = 0;
        for (UI_Block *child = list->first; child; child = child->next) {
            if (FlagIntersects(child->flags, UI_Flag_LeftMouseClickable)) {
                ++rows;
                Check(child->clipRect.x0 >= list->clipRect.x0 && child->clipRect.x1 <= list->clipRect.x1);
                if (child->clipRect.y1 > child->clipRect.y0) Check(child->clipRect.y0 >= list->clipRect.y0 && child->clipRect.y1 <= list->clipRect.y1);
            }
        }
        for (u64 slot = 0; slot < UI_HashSlotCount; ++slot) {
            for (UI_Block *block = state.ui.hashSlots[slot]; block; block = block->hashNext) {
                if (block->parent == list && FlagIntersects(block->flags, UI_Flag_LeftMouseClickable)) ++retained;
            }
        }
        Check(rows > 0 && rows < 20 && retained == rows);
        u64 row = frame ? state.tab.directory.count - 1 : 0;
        UI_Block *visible = UI_Find(UI_KeyFromStr(directoryKey, state.tab.directory.entries[row].file.name));
        Check(visible && visible->clipRect.y1 > visible->clipRect.y0);
        if (frame) {
            Check(list->scrollOffset.y > 0 && !state.panel.revealFocus);
            Check(visible && visible->first && FlagIntersects(visible->first->flags, UI_Flag_DrawBorder));
            Check(!UI_Find(UI_KeyFromStr(directoryKey, state.tab.directory.entries[0].file.name)));
        }
    }
    Prog_Release(&state);
}

function void TestProgramBrowsing(TestFileFixture *fixture)
{
    TestSortKeys();
    Check(StrIsEqual(Prog_ParentPath(S("/")), S("/")));
    Check(StrIsEqual(Prog_ParentPath(S("/alpha/beta/")), S("/alpha")));
    Check(StrIsEqual(Prog_ParentPath(S("C:/")), S("C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("C:/alpha")), S("C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("//host/share/")), S("//host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//host/share/folder")), S("//host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/C:/")), S("//?/C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/UNC/host/share/folder")), S("//?/UNC/host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/uNc/host/share/folder")), S("//?/uNc/host/share/")));
    Check(!Prog_ParentPath((String){0}).length);
    Check(Prog_CompareNames(S("file2.txt"), S("file10.txt")) < 0);
    Check(Prog_CompareNames(S("file10.txt"), S("file2.txt")) > 0);
    Check(Prog_CompareNames(S("file9"), S("file1844674407370955161600")) < 0);
    Check(Prog_CompareNames(S("file1000000000000000000001"), S("file1000000000000000000002")) < 0);
    Check(Prog_CompareNames(S("same"), S("same")) == 0);
    Check(Prog_CompareNames(S("Item2"), S("item10")) < 0);
    // A path on a drive that is not there now is offline; a share, or one before any drive is listed, never is.
    {
        Arena arena = {0};
        Prog_State offline = {0};
        Check(Prog_PathOnline(&offline, S("D:/Media")));
        ArrayPush(&arena, offline.sidebar.drives, ((P_Place){ .path = S("C:/") }));
        ArrayPush(&arena, offline.sidebar.drives, ((P_Place){ .path = S("/run/media/me/Stick") }));
        Check(Prog_PathOnline(&offline, S("c:/Work")) && Prog_PathOnline(&offline, S("C:")) && !Prog_PathOnline(&offline, S("D:/Media")) && !Prog_PathOnline(&offline, S("D:/")));
        Check(Prog_PathOnline(&offline, S("//server/share")) && Prog_PathOnline(&offline, S("/home/me")) && Prog_PathOnline(&offline, S("/run/media/me/Stick/a")));
        Check(!Prog_PathOnline(&offline, S("/run/media/me/Other")) && !Prog_PathOnline(&offline, S("/run/media/me/StickTwo")));
        ArenaRelease(&arena);
    }
    // The same notice again counts up and comes to the front; a sixth pushes the oldest out; an error stays, an info fades.
    {
        Prog_State noticed = {0};
        Prog_Notify(&noticed, Prog_NoticeKind_Error, S("copy.failed"), S("Copy failed"), S("Access is denied."));
        Prog_Notify(&noticed, Prog_NoticeKind_Info, S("undo.nothing"), S("Nothing to undo"), (String){0});
        Prog_Notify(&noticed, Prog_NoticeKind_Error, S("copy.failed"), S("Copy failed"), S("Access is denied."));
        Check(noticed.notices.count == 2 && noticed.notices.v[1].count == 2 && noticed.notices.v[1].kind == Prog_NoticeKind_Error && noticed.notices.v[0].count == 1);
        for (u32 i = 0; i < 5; ++i) Prog_Notify(&noticed, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), StrFormat(&noticed.frameArena, "%u", i));
        Check(noticed.notices.count == Prog_MaxNotices && noticed.notices.v[0].kind == Prog_NoticeKind_Warning);
        Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Error, .since = 0 }, UINT64_C(1) << 40) == UINT64_MAX);
        Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Info, .since = 0 }, UINT64_C(1) << 40) == 0);
        Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Info, .stays = true, .since = 0 }, UINT64_C(1) << 40) == UINT64_MAX);
        // Set to errors only, a warning does not show; set to none, nothing does.
        Prog_State quiet = {0};
        Prog_ApplySettings(&quiet, S("notices = errors\n"));
        Prog_Notify(&quiet, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), (String){0});
        Prog_Notify(&quiet, Prog_NoticeKind_Error, S("test.failed"), S("Failed"), (String){0});
        Check(quiet.notices.count == 1 && quiet.notices.v[0].kind == Prog_NoticeKind_Error && Prog_OptionValue(&quiet, Prog_Option_Notices) == Prog_NoticeKind_Error);
        Check(quiet.options.noticesInSidebar);
        Prog_ApplySettings(&quiet, S("notices = off\nnotices.sidebar = false\n"));
        Check(!quiet.options.noticesInSidebar && Prog_OptionValue(&quiet, Prog_Option_NoticesInSidebar) == 0);
        Prog_Notify(&quiet, Prog_NoticeKind_Error, S("test.failed"), S("Failed again"), (String){0});
        Check(quiet.notices.count == 1);
        // Without a settings file, every option is at its default; one set away from it goes back with a restore.
        Prog_State fresh = {0};
        Prog_ApplySettings(&fresh, (String){0});
        for (u32 o = 0; o < Prog_Option_Count; ++o) Check(Prog_OptionIsDefault(&fresh, (Prog_Option)o));
        Check(!Prog_OptionIsDefault(&quiet, Prog_Option_Notices));
        Prog_RestoreOption(&quiet, Prog_Option_Notices);
        Check(Prog_OptionIsDefault(&quiet, Prog_Option_Notices) && quiet.options.noticeLevel == Prog_NoticeKind_Info);
        Prog_ApplySettings(&quiet, S("font = Consolas\n"));
        Check(!Prog_OptionIsDefault(&quiet, Prog_Option_Font));
        Prog_RestoreOption(&quiet, Prog_Option_Font);
        Check(Prog_OptionIsDefault(&quiet, Prog_Option_Font));
        // ffprobe's compact lines read by field, and its numbers, ratios too; media files by their extensions.
        {
            String line = S("codec_name=h264|codec_type=video|width=640|avg_frame_rate=30000/1001");
            Check(StrIsEqual(Prog__MediaField(line, S("codec_type")), S("video")) && !Prog__MediaField(line, S("codec")).length);
            f64 fps = Prog_MediaNumber(Prog__MediaField(line, S("avg_frame_rate")));
            Check(fps > 29.96 && fps < 29.98 && Prog_MediaNumber(S("5.250000")) == 5.25 && Prog_MediaNumber(S("0/0")) == 0);
            Check(Prog_IsAudio(S("a/Song.FLAC")) && Prog_IsVideo(S("clip.mkv")) && !Prog_IsAudio(S("clip.mkv")) && !Prog_IsVideo(S("notes")));
            Check(!Prog_IsVideo(S("src/index.ts")) && Prog_IsVideo(S("00001.MTS")) && !Prog_IsAudio(S("board.dts")));
            // ffmpeg's -progress lines, however they are cut, move a compression's milliseconds on after those of the videos before, and
            // a line of its own is its message.
            P_Progress progress = {0};
            atomic_store(&progress.totalBytes, 10000);
            Prog__Encoding encoding = { .progress = &progress, .base = 4000, .name = S("clip.mkv") };
            Prog__EncodingOutput(&encoding, S("frame=10\nout_time_us=15"));
            Prog__EncodingOutput(&encoding, S("00000\r\nspeed= 2.5x\nNo such filter\n"));
            Check(atomic_load(&progress.doneBytes) == 5500 && StrIsEqual(Prog_TransferName(&quiet.frameArena, &progress), S("clip.mkv \u00B7 2.5x")));
            Check(StrIsEqual(StrMake(encoding.message, encoding.messageLength), S("No such filter")));
            // yt-dlp's marked lines: a playlist's count, the title, how far a part is with its name holding spaces, the finished files and
            // errors; only web addresses are downloaded.
            P_Progress fetched = {0};
            Arena fetchArena = {0};
            ArrayStr fetchedFiles = {0};
            Prog__Fetch fetch = { .progress = &fetched, .arena = &fetchArena, .placed = &fetchedFiles };
            Prog__FetchOutput(&fetch, S("LANTERNITEM 3\nLANTERNTITLE Me at the zoo\nLANTERN 1024 NA 4096 2048.5 3 Me at the zoo.f1.mp4.part\n[info] noise\nERROR: Gone\n"));
            Check(atomic_load(&fetched.totalBytes) == 4096 && atomic_load(&fetched.doneBytes) == 1024 && StrIsEqual(StrMake(fetch.part, fetch.partLength), S("Me at the zoo.f1.mp4.part")));
            Check(atomic_load(&fetched.totalItems) == 3 && StrIsEqual(StrMake(fetch.message, fetch.messageLength), S("Gone")));
            Prog__FetchOutput(&fetch, S("LANTERNDONE C:/v/Me.mp4\nLANTERNITEM NA\nLANTERNDONE C:/v/Next.mp4\n"));
            Check(fetchedFiles.header.count == 2 && StrIsEqual(fetchedFiles.v[0], S("C:/v/Me.mp4")) && StrIsEqual(fetchedFiles.v[1], S("C:/v/Next.mp4")));
            Check(atomic_load(&fetched.doneItems) == 2 && atomic_load(&fetched.totalItems) == 3 && !fetch.partLength);
            ArenaRelease(&fetchArena);
            // Aria2 Next's readout, a line at a time, its finished path and why a download failed or never began; torrents by link or name.
            P_Progress seeded = {0};
            Prog__Torrent torrent = { .progress = &seeded, .name = S("bbb") };
            Prog__TorrentOutput(&torrent, S("[#9cb939 30.0MiB/263.0MiB(11%) CN:31 DL:22.0MiB ETA:1m10s]\r\n10/23 10:00:01 [notice] Download complete: C:/t/Big Buck Bunny.torrent\n"
                                            "10/23 10:00:02 [error] Worse\n10/23 10:00:03 [notice] Download 9cb9390000000001 failed: Bad\n"));
            Check(atomic_load(&seeded.totalBytes) == (UINT64_C(263) << 20) && atomic_load(&seeded.doneBytes) == (UINT64_C(30) << 20));
            Check(StrIsEqual(Prog_TransferName(&quiet.frameArena, &seeded), S("bbb \u00B7 22 MB/s \u00B7 1:10 \u00B7 31 peers")));
            Check(StrIsEqual(StrMake(torrent.done, torrent.doneLength), S("C:/t/Big Buck Bunny.torrent")) && StrIsEqual(StrMake(torrent.message, torrent.messageLength), S("Bad")));
            Check(Prog__TorrentBytes(S("1.5KiB")) == 1536 && !Prog__TorrentBytes(S("0B")) && !Prog__TorrentBytes(S("99999999999999999999999MiB")));
            Prog__TorrentOutput(&torrent, S("Exception caught: Unknown option\n"));
            Check(StrIsEqual(StrMake(torrent.message, torrent.messageLength), S("Unknown option")));
            Check(Prog_IsTorrent(S("magnet:?xt=urn:btih:dd82")) && Prog_IsTorrent(S("C:/a/b.TORRENT")) && !Prog_IsTorrent(S("b.torrent.txt")));
            Check(Prog_IsMagnet(S("Magnet:?xt=urn:btih:dd82")) && !Prog_IsMagnet(S("movie.torrent")) && !Prog_IsMagnet(S("magnet")));
            // A .torrent's files in Aria2 Next's order, a padding one among them, by their UTF-8 names; one of a single file is its name, and bytes
            // cut short are none.
            Prog_TorrentInfo info = {0};
            Check(Prog_ReadTorrent(&quiet.frameArena, S("d4:infod5:filesld6:lengthi40e4:pathl6:Season5:a.mkveed4:attr1:p6:lengthi24e4:pathl4:.pad2:24eed6:lengthi50e4:pathl5:b.txteee"
                                                        "4:name3:old10:name.utf-83:Newee"), &info));
            Check(StrIsEqual(info.name, S("New")) && info.fileCount == 3 && info.size == 114 && StrIsEqual(info.files[0].path, S("Season/a.mkv")) && info.files[0].size == 40);
            Check(info.files[1].pad && !info.files[0].pad && StrIsEqual(info.files[2].path, S("b.txt")) && info.files[2].size == 50);
            // The files chosen, as --select-file takes them, never the padding; empty chooses all of them.
            b8 skip[5] = {0};
            Prog_TorrentSkip((String){0}, &info, skip);
            Check(!skip[0] && skip[1] && !skip[2] && StrIsEqual(Prog_TorrentSelection(&quiet.frameArena, &info, skip), S("1,3")));
            Prog_TorrentSkip(S("3"), &info, skip);
            Check(skip[0] && skip[1] && !skip[2] && StrIsEqual(Prog_TorrentSelection(&quiet.frameArena, &info, skip), S("3")));
            Prog_TorrentInfo single = {0};
            Check(Prog_ReadTorrent(&quiet.frameArena, S("d4:infod6:lengthi7e4:name5:a.isoee"), &single) && single.fileCount == 1 && StrIsEqual(single.files[0].path, S("a.iso")));
            Check(!Prog_ReadTorrent(&quiet.frameArena, S("d4:infod6:lengthi7e4:name5:a.is"), &single) && !Prog_ReadTorrent(&quiet.frameArena, S("i3e"), &single));
            // Names that would step out of the download's folder make no torrent.
            Check(!Prog_ReadTorrent(&quiet.frameArena, S("d4:infod6:lengthi7e4:name2:..ee"), &single));
            Check(!Prog_ReadTorrent(&quiet.frameArena, S("d4:infod5:filesld6:lengthi1e4:pathl2:..1:xeee4:name1:aee"), &single));
            // A name of nothing but a character's trailing bytes is cut to none, not below.
            u8 trailing[201];
            for (u32 i = 0; i < CArrayCount(trailing); ++i) trailing[i] = 0x80;
            Check(StrIsEqual(Prog__TorrentFileName(&quiet.frameArena, StrMake((const char *)trailing, sizeof(trailing))), S("Torrent")));
            Prog_TorrentFile five[5] = {0};
            Prog_TorrentInfo ranges = { .files = five, .fileCount = 5 };
            b8 picked[5] = { 0, 0, 1, 0, 0 };
            Check(StrIsEqual(Prog_TorrentSelection(&quiet.frameArena, &ranges, picked), S("1-2,4-5")));
            Prog_TorrentSkip(S("2-3,5"), &ranges, picked);
            Check(picked[0] && !picked[1] && !picked[2] && picked[3] && !picked[4]);
            picked[0] = picked[3] = 0;
            Check(!Prog_TorrentSelection(&quiet.frameArena, &ranges, picked).length);
            // Each file's bytes done by the pieces Aria2 Next keeps as there, 16 KiB pieces of which the first three are; none while it keeps
            // none, and what is of another torrent's files, or cut short, says nothing.
#define ResumeInfo "4:infod5:filesld6:lengthi40000e4:pathl1:aeed6:lengthi24000e4:pathl1:beed6:lengthi50000e4:pathl1:ceee4:name1:t12:piece lengthi16384e6:pieces0:e"
            String resume = S("d" ResumeInfo "6:pieces1:\xE0" "8:trackersll3:udpel3:tcpee8:url-listl4:httpee");
            u64 sizes[3] = { 40000, 24000, 50000 }, done[3] = {0}, wrong[3] = { 1, 2, 3 };
            Check(Prog_TorrentResumeDone(resume, sizes, 3, done) && done[0] == 40000 && done[1] == 49152 - 40000 && done[2] == 0);
            Check(!Prog_TorrentResumeDone(resume, wrong, 3, done) && !Prog_TorrentResumeDone(resume, sizes, 2, done) && !Prog_TorrentResumeDone(StrFromTo(resume, 0, 90), sizes, 3, done));
            Check(Prog_TorrentResumeDone(S("d" ResumeInfo "e"), sizes, 3, done) && !done[0] && !done[1] && !done[2]);
            // A magnet link's .torrent, made of the metadata and the addresses kept of its download; none before the metadata came.
            Check(StrIsEqual(Prog__MagnetTorrent(&quiet.frameArena, resume), S("d8:announce3:udp13:announce-listll3:udpel3:tcpee" ResumeInfo "8:url-listl4:httpee")));
            Check(StrIsEqual(Prog__MagnetTorrent(&quiet.frameArena, S("d" ResumeInfo "8:trackersle8:url-listlee")), S("d" ResumeInfo "e")));
            Check(!Prog__MagnetTorrent(&quiet.frameArena, S("d8:trackersll3:udpeee")).length && !Prog__MagnetTorrent(&quiet.frameArena, StrFromTo(resume, 0, 90)).length);
#undef ResumeInfo
            // A torrent's files where Aria2 Next writes them, by its names: characters that show nothing are left out, a name never leads out of
            // its folder, and a long one is cut but for its extension.
            Prog_TorrentInfo named = {0};
            Check(Prog_ReadTorrent(&quiet.frameArena, S("d4:infod5:filesld6:lengthi1e4:pathl3:a\x01" "b5:.\xE2\x80\x8B" ".eed6:lengthi1e4:pathl6:x\xE2\x80\xAEy.eee4:name1:tee"), &named));
            Check(StrIsEqual(Prog_TorrentFilePath(&quiet.frameArena, &named, S("C:/d"), 0), S("C:/d/t/a_b/_")));
            char lengthy[300];
            for (u32 i = 0; i < CArrayCount(lengthy); ++i) lengthy[i] = 'n';
            MemCopy(lengthy + 296, ".mkv", 4);
            String cutName = Prog__TorrentPartName(&quiet.frameArena, StrMake(lengthy, sizeof(lengthy)));
            Check(cutName.length == 244 && StrIsEqual(StrFrom(cutName, 240), S(".mkv")));
            Check(StrIsEqual(Prog__TorrentPartName(&quiet.frameArena, S("caf\xE9.txt")), S("caf_xt")) && StrIsEqual(Prog__TorrentPartName(&quiet.frameArena, S("b\xE9")), S("b_")));
#if defined(_WIN32)
            Check(StrIsEqual(Prog_TorrentFilePath(&quiet.frameArena, &named, S("C:/d"), 1), S("C:/d/t/xy")) && StrIsEqual(Prog__TorrentPartName(&quiet.frameArena, S("a:b?. ")), S("a_b_")));
#else
            Check(StrIsEqual(Prog_TorrentFilePath(&quiet.frameArena, &named, S("/d"), 1), S("/d/t/xy.")) && StrIsEqual(Prog__TorrentPartName(&quiet.frameArena, S("a:b?. ")), S("a:b?. ")));
#endif
            // What a download keeps is found by its .torrent's path, the same each time.
            String kept = Prog_TorrentState(&quiet.frameArena, S("C:/cache"), S("C:/t/a.torrent"));
            Check(StrIsEqual(kept, Prog_TorrentState(&quiet.frameArena, S("C:/cache"), S("C:/t/a.torrent"))) && !StrIsEqual(kept, Prog_TorrentState(&quiet.frameArena, S("C:/cache"), S("C:/t/b.torrent"))));
            Check(StrIsEqual(Prog_ParentPath(kept), S("C:/cache/Torrents")) && !Prog_TorrentState(&quiet.frameArena, (String){0}, S("C:/t/a.torrent")).length);
            // A torrent's name as a file's.
            Check(StrIsEqual(Prog__TorrentFileName(&quiet.frameArena, S("a:b?. ")), S("a_b_")) && StrIsEqual(Prog__TorrentFileName(&quiet.frameArena, S(" .")), S("Torrent")));
#if defined(_WIN32)
            // A device's name is none for a file on Windows.
            Check(StrIsEqual(Prog__TorrentFileName(&quiet.frameArena, S("con")), S("Torrent")));
#endif
            // The downloads noted to be started again, a line each with the files they chose, replaced when noted again and dropped once over.
            Prog_State notes = {0};
            Prog_NoteTorrent(&notes, S("C:/t/a.torrent"), S("1,3"), true);
            Prog_NoteTorrent(&notes, S("C:/t/b.torrent"), (String){0}, true);
            Prog_NoteTorrent(&notes, S("C:/t/a.torrent"), S("2"), true);
            Check(notes.torrents.v.header.count == 2 && StrIsEqual(Prog_SavedSelection(&notes, S("C:/t/a.torrent")), S("2")));
            Prog_NoteTorrent(&notes, S("C:/t/b.torrent"), (String){0}, false);
            Check(notes.torrents.v.header.count == 1 && !Prog_SavedSelection(&notes, S("C:/t/b.torrent")).length);
            // A torrent downloads in one of the torrents' own slots, after the others', and one noted without a slot waits at its place in the list.
            String a = S("C:/t/a.torrent"), c = S("C:/t/c.torrent");
            Prog_NoteTorrent(&notes, c, S("2"), true);
            notes.files.transfers[Prog_MaxTransfers + 1] = (Prog_Transfer){ .job = (P_Job *)&notes, .sourceHash = MapHashBytes(a.value, a.length) };
            notes.files.transfers[0] = (Prog_Transfer){ .job = (P_Job *)&notes, .sourceHash = MapHashBytes(c.value, c.length) };
            Check(Prog_TorrentSlot(&notes, a) == Prog_MaxTransfers + 1 && Prog_TorrentWaiting(&notes, a) == UINT64_MAX);
            Check(Prog_TorrentSlot(&notes, c) == UINT32_MAX && Prog_TorrentWaiting(&notes, c) == 1 && Prog_TorrentWaiting(&notes, S("C:/t/d.torrent")) == UINT64_MAX);
            ArenaRelease(&notes.torrents.arena);
            // The decoded sound comes in pieces that may cut a frame, which waits for the next, and plays at the volume set as it comes.
            {
                atomic_uint volume = 50;
                Prog__Player player = { .volume = &volume };
                i16 first[3] = { 1000, -1000, 400 }, second[3] = { -400, 2000, 2000 };
                u64 frames = 0;
                i16 *heard = Prog__PlayerFrames(&player, &notes.frameArena, StrMake((const char *)first, 6), &frames);
                Check(frames == 1 && heard[0] == 250 && heard[1] == -250 && player.carried == 2);
                atomic_store(&volume, 100u);
                heard = Prog__PlayerFrames(&player, &notes.frameArena, StrMake((const char *)second, 6), &frames);
                Check(frames == 2 && heard[0] == 400 && heard[1] == -400 && heard[2] == 2000 && heard[3] == 2000 && player.carried == 0);
                heard = Prog__PlayerFrames(&player, &notes.frameArena, StrMake((const char *)first, 2), &frames);
                Check(frames == 0 && player.carried == 2);
            }
            Check(Prog_IsWebUrl(S("https://youtu.be/x")) && Prog_IsWebUrl(S("HTTP://a.b")) && !Prog_IsWebUrl(S("ftp://a")) && !Prog_IsWebUrl(S("https://a b")));
        }
        // A language file translates by the English text, keeps a translation's conversions only where they match, and a custom file of a
        // built-in language's name adds to it; English again takes them all away.
        {
            Check(Prog__SameConversions(S("%u of %S"), S("%S? no %u")) == false && Prog__SameConversions(S("%u files, 100%%"), S("%u fichiers")));
            Prog_UseLanguage(&quiet, S("English"));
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
            Prog_UseLanguage(&quiet, (String){0});
            Check(Prog_LanguagePlural == Prog_Plural_Forms);
            Check(StrIsEqual(Tr("Open"), S("Open")));
            // The menu items kept by their text follow the language shown, and are saved in English.
            {
                String pins[] = { S("Open"), S("Unknown Shell Item") };
                Prog_SetList(&quiet.menu.pinArena, &quiet.menu.pins, pins, CArrayCount(pins));
                Prog_ShowLanguage(&quiet, S("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"));
                Check(StrIsEqual(quiet.menu.pins.v[0], Tr("Open")) && !StrIsEqual(quiet.menu.pins.v[0], S("Open")) && StrIsEqual(quiet.menu.pins.v[1], S("Unknown Shell Item")));
                Check(StrIsEqual(Prog_Untr(quiet.menu.pins.v[0]), S("Open")));
                // Sizes take the language's units and decimal mark.
                Check(StrIsEqual(Prog_FormatSize(&quiet.frameArena, 1536), S("1,5 \u041A\u0411")));
                Prog_ShowLanguage(&quiet, (String){0});
                Check(StrIsEqual(quiet.menu.pins.v[0], S("Open")) && StrIsEqual(Prog_FormatSize(&quiet.frameArena, 1536), S("1.5 kB")));
                Prog_SetList(&quiet.menu.pinArena, &quiet.menu.pins, NULL, 0);
            }
#if !defined(_WIN32)
            // The system's language is the first of the variables gettext reads, by its two letters.
            {
                const char *was = getenv("LANGUAGE");
                setenv("LANGUAGE", "ru_RU:en", 1);
                Check(StrIsEqual(P_SystemLanguage(&quiet.frameArena), S("ru")));
                setenv("LANGUAGE", "C", 1);
                Check(P_SystemLanguage(&quiet.frameArena).length == 0);
                if (was) setenv("LANGUAGE", was, 1);
                else unsetenv("LANGUAGE");
            }
            // The inspector's font is the terminal's, from its settings: kitty's, quoted or not, and foot's before its size.
            {
                const char *was = getenv("XDG_CONFIG_HOME");
                Arena arena = {0};
                String config = Prog_JoinPath(&arena, fixture->path, S("TerminalConfig"));
                setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, config), 1);
                Check(StrIsEqual(P_FixedFont(&arena), S("monospace")));
                Check(mkdir(P__FilePathCString(&arena, config), 0700) == 0 && mkdir(P__FilePathCString(&arena, Prog_JoinPath(&arena, config, S("foot"))), 0700) == 0);
                Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("foot/foot.ini")), S("[main]\nfont=Iosevka Term:size=11, Noto Color Emoji\n")).code);
                Check(StrIsEqual(P_FixedFont(&arena), S("Iosevka Term")));
                // foot's without a font gives way to the next terminal's.
                Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("foot/foot.ini")), S("[main]\n")).code);
                Check(mkdir(P__FilePathCString(&arena, Prog_JoinPath(&arena, config, S("kitty"))), 0700) == 0);
                Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("kitty/kitty.conf")), S("# font_family Wrong\nfont_family   family=\"Fira Code\" style=Retina\n")).code);
                Check(StrIsEqual(P_FixedFont(&arena), S("Fira Code")));
                Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("kitty/kitty.conf")), S("font_family JetBrainsMono Nerd Font\n")).code);
                Check(StrIsEqual(P_FixedFont(&arena), S("JetBrainsMono Nerd Font")));
                if (was) setenv("XDG_CONFIG_HOME", was, 1);
                else unsetenv("XDG_CONFIG_HOME");
                Check(P__TestRemovePath(fixture, S("TerminalConfig/foot/foot.ini"), false) && P__TestRemovePath(fixture, S("TerminalConfig/kitty/kitty.conf"), false) &&
                      P__TestRemovePath(fixture, S("TerminalConfig/foot"), true) && P__TestRemovePath(fixture, S("TerminalConfig/kitty"), true) &&
                      P__TestRemovePath(fixture, S("TerminalConfig"), true));
                ArenaRelease(&arena);
            }
#endif
            Check(Prog_LanguageIsCustom(S("Mine")) && !Prog_LanguageIsCustom(S("english")) && !Prog_LanguageIsCustom((String){0}) && !Prog_LanguageIsCustom(S("Русский")));
            Prog_UseLanguage(&quiet, S("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"));
            Check(StrIsEqual(Tr("Done"), S("\u0413\u043E\u0442\u043E\u0432\u043E")) && !StrIsEqual(Tr("Language"), S("Language")));
            String made = Prog_LanguageTemplate(&quiet.frameArena, S("Mine"));
            Check(TestEndsWith(StrFromTo(made, 0, (i64)StrIndexChar(made, '\n', SSF_None).value), S("Mine")) && Prog_ContainsFolded(made, S("Done\n= \u0413\u043E\u0442\u043E\u0432\u043E\n")));
            Prog_UseLanguage(&quiet, (String){0});
        }
        // A slider takes arithmetic typed into it, worked out and rounded; what does not read keeps it typing.
        f64 worked = 0;
        Check(Prog_EvaluateExpression(S("2*2"), &worked) && worked == 4);
        Check(Prog_EvaluateExpression(S(" 1 + 2 * (3 - 1) / 4 "), &worked) && worked == 2);
        Check(Prog_EvaluateExpression(S("-(2.5+0,5)"), &worked) && worked == -3);
        Check(Prog_EvaluateExpression(S("--3"), &worked) && worked == 3);
        Check(!Prog_EvaluateExpression(S(""), &worked) && !Prog_EvaluateExpression(S("1/0"), &worked) && !Prog_EvaluateExpression(S("2*"), &worked));
        Check(!Prog_EvaluateExpression(S("(1+2"), &worked) && !Prog_EvaluateExpression(S("abc"), &worked) && !Prog_EvaluateExpression(S("."), &worked));
        Prog_BeginSliderEdit(&quiet, Prog_Option_Spacing);
        Check(quiet.settings.sliderOption == Prog_Option_Spacing + 1 && StrIsEqual(Prog_EditText(&quiet.settings.sliderEdit), S("4")));
        quiet.settings.sliderEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&quiet.settings.sliderEdit, (const u8 *)"oops", 4);
        Check(!Prog_EndSliderEdit(&quiet, true) && quiet.settings.sliderInvalid && quiet.settings.sliderOption);
        quiet.settings.sliderEdit = (Prog_TextEdit){0};
        Prog_EditReplace(&quiet.settings.sliderEdit, (const u8 *)"3*2.4", 5);
        Check(Prog_EndSliderEdit(&quiet, true) && !quiet.settings.sliderOption && Prog_OptionValue(&quiet, Prog_Option_Spacing) == 7);
        // A muted kind does not show, whatever its text; an error too, once its kind is in the list by hand.
        Prog_State muted = {0};
        String names[] = { S("undo.nothing"), S("copy.failed") };
        Prog_SetList(&muted.muted.arena, &muted.muted.kinds, names, CArrayCount(names));
        Prog_Notify(&muted, Prog_NoticeKind_Info, S("undo.nothing"), S("Nothing to redo"), (String){0});
        Prog_Notify(&muted, Prog_NoticeKind_Error, S("copy.failed"), S("Copy failed"), S("Access is denied."));
        Prog_Notify(&muted, Prog_NoticeKind_Error, S("move.failed"), S("Move failed"), S("Access is denied."));
        Check(muted.notices.count == 1 && StrIsEqual(StrMake((const char *)muted.notices.v[0].key, muted.notices.v[0].keyLength), S("move.failed")));
        Check(StrIsEqual(Prog_NoticeKindName(&muted.frameArena, S("rename.failed")), S("Rename failed")) && StrIsEqual(Prog_NoticeKindName(&muted.frameArena, S("undo.nothing")), S("Nothing to undo or redo")));
        Check(StrIsEqual(Prog_NoticeKindName(&muted.frameArena, S("custom")), S("custom")));
        ArenaRelease(&muted.frameArena);
        ArenaRelease(&muted.muted.arena);
        ArenaRelease(&noticed.frameArena);
    }
    // git status, read for a folder inside the repository and for its top: each item's mark, and its folders' the most telling inside.
    {
        Arena arena = {0};
        String text = S(" M sub/b.txt\0A  sub/c.txt\0?? sub/deep/\0 M a.txt\0R  sub/n.txt\0sub/o.txt\0 D sub/deep2/gone.txt\0UU sub/x\0");
        Prog_GitStatus inside = {0}, top = {0};
        Prog_ReadGitChanges(&arena, S("C:/r"), S("C:/r/sub"), text, &inside);
        Check(inside.counts[Prog_GitMark_Modified] == 3 && inside.counts[Prog_GitMark_Added] == 2 && inside.counts[Prog_GitMark_Conflict] == 1);
        Check(inside.changes == 7 && MapsGet(inside.marks, u8, S("b.txt")) == Prog_GitMark_Modified && MapsGet(inside.marks, u8, S("c.txt")) == Prog_GitMark_Added);
        Check(MapsGet(inside.marks, u8, S("deep")) == Prog_GitMark_Untracked && MapsGet(inside.marks, u8, S("n.txt")) == Prog_GitMark_Added);
        Check(MapsGet(inside.marks, u8, S("deep2")) == Prog_GitMark_Modified && MapsGet(inside.marks, u8, S("x")) == Prog_GitMark_Conflict);
        Check(!MapsGet(inside.marks, u8, S("a.txt")) && !MapsGet(inside.marks, u8, S("o.txt")));
        Prog_ReadGitChanges(&arena, S("C:/r"), S("C:/r"), text, &top);
        Check(MapsGet(top.marks, u8, S("sub")) == Prog_GitMark_Conflict && MapsGet(top.marks, u8, S("a.txt")) == Prog_GitMark_Modified);
        Check(MapsGet(top.marks, u8, S("sub/deep")) == Prog_GitMark_Untracked);
        ArenaRelease(&arena);
    }
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Check(StrIsEqual(state.tab.directory.path, fixture->path) && !state.panel.error.length);
    Check(state.tab.history.header.count == 1 && state.tab.historyAt == 0);
    Check(TestEntryIndex(&state, S(".hidden")) == UINT64_MAX);
    Check(state.tab.directory.count >= 7);
    if (state.tab.directory.count < 7) goto finish;
    Check(StrIsEqual(state.tab.directory.entries[0].file.name, S("Empty")));
    Check(StrIsEqual(state.tab.directory.entries[1].file.name, S("Folder2")));
    Check(StrIsEqual(state.tab.directory.entries[2].file.name, S("Folder10")));
    Check(TestEntryIndex(&state, S("file2.txt")) < TestEntryIndex(&state, S("file10.txt")));
    Prog_SelectRow(&state, 0, 0);
    Prog_SelectRow(&state, 2, KeyMod_Shift);
    Check(TestSelectionCount(&state) == 3 && state.tab.anchorRow == 0 && state.tab.focusedRow == 2);
    u64 last = state.tab.directory.count - 1;
    Prog_SelectRow(&state, last, KeyMod_Control);
    Check(TestSelectionCount(&state) == 4 && state.tab.directory.entries[last].selected);
    Prog_SelectRow(&state, 0, KeyMod_Control);
    Check(TestSelectionCount(&state) == 3 && !state.tab.directory.entries[0].selected);
    Prog_SelectRow(&state, 1, KeyMod_Control | KeyMod_Shift);
    Check(TestSelectionCount(&state) == 4 && state.tab.directory.entries[0].selected && state.tab.anchorRow == 0 && state.tab.focusedRow == 1);
    Prog_SelectRow(&state, 0, KeyMod_Control);
    Prog_SelectRow(&state, UINT64_MAX, 0);
    Check(TestSelectionCount(&state) == 3 && state.tab.focusedRow == 0);
    // A box replaces the selection with the rows it covers; with Ctrl it toggles them against the earlier selection, with Shift it adds them.
    TestMarquee(&state, 0, 1, 3, true);
    Check(TestSelectionCount(&state) == 2 && state.tab.directory.entries[state.tab.view[1]].selected && state.tab.directory.entries[state.tab.view[2]].selected);
    Check(state.tab.focusedRow == state.tab.view[2] && state.tab.anchorRow == state.tab.view[1]);
    TestMarquee(&state, KeyMod_Control, 0, 2, false);
    Check(TestSelectionCount(&state) == 2 && state.tab.directory.entries[state.tab.view[0]].selected && state.tab.directory.entries[state.tab.view[2]].selected);
    Check(state.tab.focusedRow == state.tab.view[0] && state.tab.anchorRow == state.tab.view[1]);
    TestMarquee(&state, KeyMod_Shift, 3, 4, true);
    Check(TestSelectionCount(&state) == 3 && state.tab.directory.entries[state.tab.view[3]].selected);
    TestMarquee(&state, 0, 0, 0, true);
    Check(TestSelectionCount(&state) == 0);
    // In a grid only the items whose box the selection box touches: here the second and third of the first two lines of three.
    state.panel.gridColumns = 3;
    state.panel.gridPitch = (UI_Vec2){ 10, 10 };
    state.panel.gridItem = (R_Rect){ 2, 0, 8, 8 };
    state.panel.marqueeBox = (R_Rect){ 15, 5, 25, 12 };
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_MarqueeStart, 0, 0, 0);
    Prog_QueueCommand(&state, Prog_CommandKind_MarqueeSelect, 0, 1, 0);
    Prog_ProcessCommands(&state);
    Check(TestSelectionCount(&state) == 4 && state.tab.directory.entries[state.tab.view[1]].selected && state.tab.directory.entries[state.tab.view[2]].selected);
    Check(state.tab.directory.entries[state.tab.view[4]].selected && state.tab.directory.entries[state.tab.view[5]].selected && !state.tab.directory.entries[state.tab.view[3]].selected);
    state.panel.gridColumns = 1;
    Prog_SelectRow(&state, TestEntryIndex(&state, S("file2.txt")), 0);
    Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), KeyMod_Control);
    for (u64 sort = 0; sort < Prog_Sort_Count; ++sort) {
        for (u32 direction = 0; direction < 2; ++direction) {
            TestBrowsingCommand(&state, Prog_CommandKind_Sort, sort);
            Check(TestSelectionCount(&state) == 2);
            u64 file2 = TestEntryIndex(&state, S("file2.txt")), plain = TestEntryIndex(&state, S("plain.txt"));
            Check(file2 != UINT64_MAX && plain != UINT64_MAX);
            if (file2 != UINT64_MAX && plain != UINT64_MAX) {
                Check(state.tab.directory.entries[file2].selected && state.tab.directory.entries[plain].selected);
                Check(state.tab.hasFocus && state.tab.focusedRow == plain && state.tab.hasAnchor && state.tab.anchorRow == plain);
            }
            for (u64 i = 0; i < state.tab.directory.count; ++i) Check((state.tab.directory.entries[i].file.kind == P_FileKind_Directory) == (i < 3));
            if (sort == Prog_Sort_Name) Check((TestEntryIndex(&state, S("file2.txt")) < TestEntryIndex(&state, S("file10.txt"))) == !state.tab.descending);
            if (sort == Prog_Sort_Size) {
                u64 previous = 0;
                b32 hasPrevious = false;
                for (u64 i = 0; i < state.tab.directory.count; ++i) {
                    P_File file = state.tab.directory.entries[i].file;
                    if (file.kind != P_FileKind_File) continue;
                    if (hasPrevious) Check(state.tab.descending ? previous >= file.size : previous <= file.size);
                    previous = file.size;
                    hasPrevious = true;
                }
            }
        }
    }
    // The drives' and the bin's own orders: by free space, fullness, file system, original folder and when deleted.
    {
        Prog_Entry made[3] = {
            { .file = { .name = S("a"), .size = 100 }, .freeBytes = 10, .fileSystem = S("NTFS"), .original = S("C:/b"), .deletedTimeUnix = 30 },
            { .file = { .name = S("b"), .size = 100 }, .freeBytes = 90, .fileSystem = S("exFAT"), .original = S("C:/c"), .deletedTimeUnix = 10 },
            { .file = { .name = S("c"), .size = 1000 }, .freeBytes = 500, .fileSystem = S("FAT32"), .original = S("C:/a"), .deletedTimeUnix = 20 },
        };
        Prog_Entry buffer[3];
        struct { Prog_Sort sort; const char *order; } orders[] = {
            { Prog_Sort_FreeSpace, "abc" }, { Prog_Sort_PercentFull, "bca" }, { Prog_Sort_FileSystem, "bca" }, { Prog_Sort_Original, "cab" }, { Prog_Sort_Deleted, "bca" },
        };
        for (u32 o = 0; o < CArrayCount(orders); ++o) {
            Prog_Entry copy[3] = { made[0], made[1], made[2] };
            Prog_Entry *sorted = Prog_SortEntries(copy, buffer, 3, orders[o].sort, false, Prog_FolderSort_Mixed, NULL);
            Check(sorted && sorted[0].file.name.value[0] == orders[o].order[0] && sorted[1].file.name.value[0] == orders[o].order[1] && sorted[2].file.name.value[0] == orders[o].order[2]);
        }
    }
    // What follows goes by name, from A.
    state.tab.sort = Prog_Sort_Name;
    state.tab.descending = false;
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(TestWaitDirectory(&state));
    // The zoom popup sets a level, and leaves one out of range alone.
    {
        u32 before = state.tab.zoom;
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomSet, Prog_ZoomLarge);
        Check(state.tab.zoom == Prog_ZoomLarge);
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomSet, Prog_ZoomMax + 1);
        Check(state.tab.zoom == Prog_ZoomLarge);
        // Steps of 5.5% through the icon sizes, past XL Icons too, a view at a time below them, and old files' levels read as zoom.
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomOut, 0);
        Check(state.tab.zoom == 595 && Prog_ZoomStepped(1000, true) == 1055 && Prog_ZoomStepped(1980, true) == Prog_ZoomMax && Prog_ZoomStepped(330, false) == 300 && Prog_ZoomStepped(300, false) == 200);
        Check(Prog_ZoomStepped(200, true) == 300 && Prog_ZoomFromSaved(2) == 200 && Prog_ZoomFromSaved(10) == 685 && Prog_ZoomFromSaved(16) == 1000 && Prog_ZoomFromSaved(650) == 650 && Prog_ZoomFromSaved(1500) == 1500);
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomSet, before);
    }
    // A locked folder opens with its view, while a folder without one gets the panel's own back; what changes while it is shown is kept in
    // the lock at once.
    {
        Arena kept = {0};
        String here = StrCopy(&kept, state.tab.directory.path), empty = Prog_JoinPath(&kept, here, S("Empty"));
        u32 ownZoom = state.tab.zoom;
        Prog_Sort ownSort = state.tab.sort;
        b32 ownDescending = state.tab.descending;
        Prog_ViewSettings view = {0};
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewToggle, 0);
        Check(Prog_FolderView(&state, here, &view) && view.zoom == ownZoom && view.sort == ownSort && view.descending == ownDescending);
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomIn, 0);
        TestBrowsingCommand(&state, Prog_CommandKind_Sort, ownSort == Prog_Sort_Size ? Prog_Sort_Name : Prog_Sort_Size);
        Check(TestWaitDirectory(&state));
        Prog_Sort changed = state.tab.sort;
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Created);
        Check(Prog_FolderView(&state, here, &view) && view.zoom == Prog_ZoomStepped(ownZoom, true) && view.sort == changed && view.columns.count == 6);
        // Unlocked and locked again, it keeps what is shown.
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewToggle, 0);
        Check(!Prog_FolderView(&state, here, &view) && state.tab.zoom == Prog_ZoomStepped(ownZoom, true) && state.tab.sort == changed);
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewToggle, 0);
        Check(Prog_FolderView(&state, here, &view) && view.zoom == Prog_ZoomStepped(ownZoom, true) && view.sort == changed && view.columns.count == 6);
        Prog_RequestDirectory(&state, empty, true, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == ownZoom && state.tab.sort == ownSort && state.tab.descending == ownDescending && state.tab.columnSet.count == 0);
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, here) && state.tab.zoom == Prog_ZoomStepped(ownZoom, true) && state.tab.sort == changed && state.tab.columnSet.count == 6);
        // A change while locked outlasts leaving the folder.
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomIn, 0);
        u32 zoomed = state.tab.zoom;
        Prog_RequestDirectory(&state, empty, true, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == ownZoom);
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == zoomed);
        // And the grouping, which a folder without a lock leaves out.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupBySize, 0);
        Check(Prog_FolderView(&state, here, &view) && view.groupBy == Prog_GroupBy_Size);
        Prog_RequestDirectory(&state, empty, true, 0);
        Check(TestWaitDirectory(&state) && state.tab.groupBy == Prog_GroupBy_None && !state.tab.groupCount);
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && state.tab.groupBy == Prog_GroupBy_Size && state.tab.groupCount);
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewToggle, 0);
        Prog_RequestDirectory(&state, empty, true, 0);
        Check(TestWaitDirectory(&state) && !Prog_FolderView(&state, here, &view));
        Check(state.tab.zoom == ownZoom && state.tab.sort == ownSort && state.tab.descending == ownDescending && state.tab.columnSet.count == 0 && state.tab.groupBy == Prog_GroupBy_None);
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state));
        // Kept with its subfolders, the view goes into Empty too, and what changes there is kept for the whole tree. A drive's root keeps the folders below it.
        Check(StrIsEqual(Prog__FolderViewTree(S("C:/*")), S("C:/")) && StrIsEqual(Prog__FolderViewTree(S("/*")), S("/")) && StrIsEqual(Prog__FolderViewTree(S("/a/b/*")), S("/a/b")));
        Check(Prog_PathInside(S("C:/Games"), S("C:/")) && Prog_PathInside(S("/a/b/c"), S("/a/b")) && !Prog_PathInside(S("/a/bc"), S("/a/b")));
        // This PC, which joins a name as the name alone, kept with its subfolders keeps its name.
        String computer = Prog__FolderViewTreeKey(&kept, Prog_ThisPC);
        Check(!StrIsEqual(computer, S("*")) && StrIsEqual(Prog__FolderViewTree(computer), Prog_ThisPC) && StrIsEqual(Prog__FolderViewTreeKey(&kept, S("C:/")), S("C:/*")));
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomIn, 0);
        u32 treeZoom = state.tab.zoom;
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewScope, Prog_ViewScope_Tree);
        Check(Prog_FolderViewScope(&state, here, &view, NULL) == Prog_ViewScope_Tree && Prog_FolderViewScope(&state, empty, &view, NULL) == Prog_ViewScope_Inherited && view.zoom == treeZoom);
        Check(Prog_FolderViewScope(&state, Prog_ParentPath(here), &view, NULL) == Prog_ViewScope_None);
        Prog_RequestDirectory(&state, empty, true, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == treeZoom);
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomIn, 0);
        u32 deeper = state.tab.zoom;
        Check(deeper != treeZoom && Prog_FolderView(&state, here, &view) && view.zoom == deeper && Prog_FolderViewScope(&state, empty, &view, NULL) == Prog_ViewScope_Inherited);
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewScope, Prog_ViewScope_None);
        Check(!Prog_FolderView(&state, here, &view) && !Prog_FolderView(&state, empty, &view));
        // The columns read back as written; a line from before the columns keeps the defaults.
        Prog_ColumnSet written = { .count = 3, .kinds = { Prog_ColumnKind_Name, Prog_ColumnKind_Size, Prog_ColumnKind_Created }, .shares = { 0, 0.125f, 0 } }, read = {0};
        Check(Prog_ParseColumns(Prog_ColumnsText(&kept, written), &read) && read.count == 3 && read.kinds[2] == Prog_ColumnKind_Created && read.shares[1] == 0.125f);
        Check(!Prog_ParseColumns(S("size,type"), &read) && !Prog_ParseColumns(S("name,bogus"), &read));
        String old = S("2 3 1 C:/Old Folder");
        Prog_SetList(&state.browser.folderViewArena, &state.browser.folderViews, &old, 1);
        Check(Prog_FolderView(&state, S("C:/Old Folder"), &view) && view.zoom == Prog_ZoomColumns && view.columns.count == 0 && !view.groupBy);
        // A grouping is written before the columns only when there is one.
        String grouped = S("2 3 1 1 3 name C:/Grouped Folder"), plainLine = S("2 3 1 1 name C:/Plain Folder");
        Prog_SetList(&state.browser.folderViewArena, &state.browser.folderViews, &grouped, 1);
        Check(Prog_FolderView(&state, S("C:/Grouped Folder"), &view) && view.groupBy == Prog_GroupBy_Size && view.folders == Prog_FolderSort_Last && view.columns.count == 1);
        Prog_SetList(&state.browser.folderViewArena, &state.browser.folderViews, &plainLine, 1);
        Check(Prog_FolderView(&state, S("C:/Plain Folder"), &view) && !view.groupBy && view.columns.count == 1);
        Prog_SetList(&state.browser.folderViewArena, &state.browser.folderViews, NULL, 0);
        // A column added from the menu in a folder without a lock locks it with that column, and the panel's own view goes without it; one
        // taken away again stays away in the lock.
        Prog_ColumnSet ownColumns = state.tab.columnSet;
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Git);
        Check(Prog_FolderView(&state, here, &view) && view.columns.kinds[view.columns.count - 1] == Prog_ColumnKind_Git && Prog_ShowsGit(&state));
        Check(state.tab.ownView && state.tab.ownSettings.columns.count == ownColumns.count);
        // A column dragged to another place goes there, which the lock keeps.
        Prog_ColumnSet before = Prog_PanelColumns(&state);
        Prog_QueueCommand(&state, Prog_CommandKind_ColumnMove, before.count - 1, 0, 0)->target = 1;
        Prog_ProcessCommands(&state);
        Check(Prog_FolderView(&state, here, &view) && view.columns.count == before.count && view.columns.kinds[1] == Prog_ColumnKind_Git && view.columns.kinds[2] == before.kinds[1]);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Git);
        Check(Prog_FolderView(&state, here, &view) && !Prog_ShowsGit(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_FolderViewToggle, 0);
        Prog_SetList(&state.browser.folderViewArena, &state.browser.folderViews, NULL, 0);
        ArenaRelease(&kept);
        // Going away and back left nothing selected.
        Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), 0);
    }
    // This PC lists the drives with their own columns; Up from a drive's root leads there and goes no further.
    {
        Arena kept = {0};
        String here = StrCopy(&kept, state.tab.directory.path), trail = StrCopy(&kept, Prog_TrailText(&state));
        Prog_RequestDirectory(&state, Prog_ThisPC, true, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC) && state.tab.directory.count >= 1);
        Check(state.tab.directory.count && state.tab.directory.entries[0].drive && Prog_PanelColumns(&state).kinds[5] == Prog_ColumnKind_PercentFull);
        // A root among the drives, which on Linux need not be the first mount.
        b32 root = false;
        for (u64 i = 0; i < state.tab.directory.count; ++i) root |= StrIsEqual(Prog_UpPath(state.tab.directory.entries[i].file.name), Prog_ThisPC);
        Check(!Prog_UpPath(Prog_ThisPC).length && root);
        // Up from a share's root goes to its server, which lists its shares, and from the server to This PC.
        Check(StrIsEqual(Prog_PathServer(S("//nas/media/films")), S("//nas")) && StrIsEqual(Prog_PathServer(S("//nas")), S("//nas")));
        Check(!Prog_PathServer(S("//?/UNC/nas/media")).length && !Prog_PathServer(S("C:/nas")).length && !Prog_PathServer(S("/home")).length);
        Check(StrIsEqual(Prog_UpPath(S("//nas/media/films")), S("//nas/media/")) && StrIsEqual(Prog_UpPath(S("//nas/media/")), S("//nas")));
        Check(StrIsEqual(Prog_UpPath(S("//nas/media")), S("//nas")));
        // A server goes up to the Network where there is one, whose computers open as servers, and the Network to This PC.
        String network = P_NetworkFolder();
        Check(StrIsEqual(Prog_UpPath(S("//nas")), network.length ? network : Prog_ThisPC));
        if (network.length) Check(StrIsEqual(Prog_UpPath(network), Prog_ThisPC) && StrIsEqual(Prog_JoinPath(&state.frameArena, network, S("NAS")), S("//NAS")));
        // A server's shares leave out the hidden ones, as C$, whether or not this one answers.
        {
            P_ArrayPlace shares = P_ServerShares(&kept, S("//localhost"), NULL);
            P_DirectoryResult listed = P_EnumerateDirectory(&kept, S("//localhost"), NULL);
            b32 shown = true;
            for (u64 i = 0; i < shares.header.count; ++i) shown &= !TestEndsWith(shares.v[i].path, S("$")) && StrIsEqual(Prog_PathServer(shares.v[i].path), S("//localhost"));
            for (u64 i = 0; i < listed.files.header.count; ++i) shown &= !TestEndsWith(listed.files.v[i].name, S("$")) && listed.files.v[i].kind == P_FileKind_Directory;
            Check(shown);
        }
        Check(StrIsEqual(Prog_JoinPath(&kept, Prog_ThisPC, state.tab.directory.entries[0].file.name), state.tab.directory.entries[0].file.name));
        // The trail of visited folders stays through This PC and a parent, and goes on past the parent's crumbs.
        Check(StrIsEqual(Prog_TrailText(&state), trail));
        Prog_RequestDirectory(&state, Prog_UpPath(here), true, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(Prog_TrailText(&state), trail));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, here) && StrIsEqual(Prog_TrailText(&state), trail));
        Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), 0);
        ArenaRelease(&kept);
    }
    // A start set to the root shows This PC.
    {
        state.options.startup = Prog_Startup_Root;
        Prog_StartUp(&state);
        state.options.startup = Prog_Startup_LastSession;
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
    }
    // Back with no folder before goes up, and Forward comes back.
    {
        ArrayStr history = state.tab.history;
        u64 historyAt = state.tab.historyAt;
        state.tab.history = (ArrayStr){0};
        ArrayPush(&state.tab.historyArena, state.tab.history, StrCopy(&state.tab.historyArena, state.tab.directory.path));
        state.tab.historyAt = 0;
        String parent = StrCopy(&state.tab.historyArena, Prog_UpPath(state.tab.directory.path));
        Check(StrIsEqual(Prog_BackPath(&state), parent));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, parent) && state.tab.historyAt == 0 && state.tab.history.header.count == 2);
        TestBrowsingCommand(&state, Prog_CommandKind_Forward, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
        state.tab.history = history;
        state.tab.historyAt = historyAt;
    }
    // A recently visited folder is marked, and sorted before the rest when asked.
    {
        state.options.showRecents = state.options.sortRecents = true;
        Prog_RequestDirectory(&state, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2")), true, 0);
        Check(TestWaitDirectory(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path) && state.tab.directory.count);
        // Every recent before the rest.
        b32 ordered = true;
        for (u64 i = 1; i < state.tab.directory.count; ++i) ordered &= state.tab.directory.entries[i - 1].recent || !state.tab.directory.entries[i].recent;
        Check(ordered && state.tab.directory.entries[TestEntryIndex(&state, S("Folder2"))].recent && !state.tab.directory.entries[TestEntryIndex(&state, S("plain.txt"))].recent);
        state.options.showRecents = state.options.sortRecents = false;
        Prog_Reload(&state);
        Check(TestWaitDirectory(&state) && !state.tab.directory.entries[TestEntryIndex(&state, S("Folder2"))].recent);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), 0);
    }
    // Folders go first, then last, then in among the files, and first again.
    {
        TestBrowsingCommand(&state, Prog_CommandKind_CycleFolderSort, 0);
        Check(TestWaitDirectory(&state) && state.tab.folderSort == Prog_FolderSort_Last && state.tab.directory.entries[0].file.kind != P_FileKind_Directory);
        Check(state.tab.directory.entries[state.tab.directory.count - 1].file.kind == P_FileKind_Directory);
        TestBrowsingCommand(&state, Prog_CommandKind_CycleFolderSort, 0);
        Check(TestWaitDirectory(&state) && state.tab.folderSort == Prog_FolderSort_Mixed);
        TestBrowsingCommand(&state, Prog_CommandKind_CycleFolderSort, 0);
        Check(TestWaitDirectory(&state) && state.tab.folderSort == Prog_FolderSort_First && state.tab.directory.entries[0].file.kind == P_FileKind_Directory);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), 0);
    }
    // The header's menu shows and hides columns, moves them, resizes them and puts the defaults back; Name stays.
    {
        Prog_ColumnSet set = Prog_PanelColumns(&state);
        Check(set.count == 5 && set.kinds[0] == Prog_ColumnKind_Name && set.kinds[3] == Prog_ColumnKind_Items);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Created);
        set = Prog_PanelColumns(&state);
        Check(set.count == 6 && set.kinds[5] == Prog_ColumnKind_Created);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnShiftLeft, 5);
        set = Prog_PanelColumns(&state);
        Check(set.kinds[4] == Prog_ColumnKind_Created && set.kinds[5] == Prog_ColumnKind_Size);
        ArenaClear(&state.frameArena);
        Prog_QueueCommand(&state, Prog_CommandKind_ColumnResize, 4, 0, 0)->target = 250000;
        Prog_ProcessCommands(&state);
        Check(Prog_PanelColumns(&state).shares[4] == 0.25f);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnClose, 0);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnClose, 1);
        set = Prog_PanelColumns(&state);
        Check(set.count == 5 && set.kinds[0] == Prog_ColumnKind_Name && set.kinds[1] == Prog_ColumnKind_Modified);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Created);
        Check(Prog_PanelColumns(&state).count == 4);
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnsRestore, 0);
        Check(state.tab.columnSet.count == 0 && Prog_PanelColumns(&state).count == 5);
    }
    Check(P__TestWriteFile(fixture, S("refresh.txt"), 4, false));
    Check(P__TestRemovePath(fixture, S("file2.txt"), false));
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(TestEntryIndex(&state, S("refresh.txt")) != UINT64_MAX && TestEntryIndex(&state, S("file2.txt")) == UINT64_MAX);
    Check(TestSelectionCount(&state) == 1 && state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("plain.txt")));
    Check(P__TestWriteFile(fixture, S("file2.txt"), 2, false));
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleHidden, 0);
    Check(state.tab.showHidden && TestEntryIndex(&state, S(".hidden")) != UINT64_MAX && TestSelectionCount(&state) == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleHidden, 0);
    Check(!state.tab.showHidden && TestEntryIndex(&state, S(".hidden")) == UINT64_MAX);
    u64 folder = TestEntryIndex(&state, S("Folder2"));
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, folder, 2, 0);
    Check(Prog_ProcessCommands(&state) && state.panel.loading);
    Check(TestWaitDirectory(&state));
    Check(state.tab.directory.count == 1 && StrIsEqual(state.tab.directory.entries[0].file.name, S("inside.txt")));
    // A new folder has its cursor on the first item, which selects nothing.
    Check(state.tab.hasFocus && state.tab.focusedRow == 0 && !state.tab.hasAnchor && !TestSelectionCount(&state));
    Check(state.tab.history.header.count == 2 && state.tab.historyAt == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
    Check(StrIsEqual(state.tab.directory.path, fixture->path) && state.tab.historyAt == 0);
    TestBrowsingCommand(&state, Prog_CommandKind_Forward, 0);
    Check(state.tab.directory.count == 1 && state.tab.historyAt == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_Up, 0);
    Check(StrIsEqual(state.tab.directory.path, fixture->path) && state.tab.history.header.count == 3 && state.tab.historyAt == 2);
    // Going up selects the folder it came from.
    Check(state.tab.hasFocus && state.tab.focusedRow == folder && state.tab.directory.entries[folder].selected && TestSelectionCount(&state) == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
    String empty = Prog_JoinPath(&state.frameArena, fixture->path, S("Empty"));
    Prog_RequestDirectory(&state, empty, true, 0);
    Check(TestWaitDirectory(&state));
    Check(!state.tab.directory.count && StrIsEqual(state.tab.directory.path, empty) && state.tab.historyAt == 2 && state.tab.history.header.count == 3);
    u64 generation = state.panel.generation;
    TestBrowsingCommand(&state, Prog_CommandKind_Forward, 0);
    Check(state.panel.generation == generation && state.tab.historyAt == 2);
    String missing = Prog_JoinPath(&state.frameArena, fixture->path, S("missing"));
    Prog_RequestDirectory(&state, missing, true, 0);
    Check(TestWaitDirectory(&state));
    Check(state.panel.error.length && StrIsEqual(state.tab.directory.path, state.tab.history.v[2]) && state.tab.history.header.count == 3 && state.tab.historyAt == 2);
    Arena source = {0};
    String copiedPath = Prog_JoinPath(&source, fixture->path, S("Folder2"));
    Prog_RequestDirectory(&state, copiedPath, true, 0);
    MemZero((void *)copiedPath.value, copiedPath.length);
    ArenaRelease(&source);
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(!state.panel.error.length && state.tab.directory.count == 1 && StrIsEqual(state.tab.directory.entries[0].file.name, S("inside.txt")));
    Check(state.tab.history.header.count == 4 && state.tab.historyAt == 3 && StrIsEqual(state.tab.history.v[3], state.tab.directory.path));
    Prog_SelectRow(&state, 0, 0);
    missing = Prog_JoinPath(&state.frameArena, fixture->path, S("missing"));
    Prog_RequestDirectory(&state, missing, true, 0);
    Check(TestWaitDirectory(&state));
    Check(state.panel.error.length && state.tab.directory.count == 1 && state.tab.directory.entries[0].selected && state.tab.hasFocus && state.tab.hasAnchor);
    Check(state.tab.history.header.count == 4 && state.tab.historyAt == 3 && StrIsEqual(state.tab.history.v[3], state.tab.directory.path));
    // A crash report the last run left is offered once, with a button to report it, and marked as offered; the issue's text goes into its link
    // encoded.
    {
        Check(P__TestMakeDirectory(fixture, S("CrashCache")) && P__TestMakeDirectory(fixture, S("CrashCache/Crashes")) &&
              P__TestWriteFile(fixture, S("CrashCache/Crashes/Lantern-0.1.0-1.dmp"), 4, false));
        Prog_State crashed = { .cacheDirectory = Prog_JoinPath(&state.frameArena, fixture->path, S("CrashCache")) };
        Prog_CheckCrashes(&crashed);
        Check(crashed.notices.count == 1 && crashed.notices.v[0].action == (Prog_HasRepository ? Prog_CommandKind_CrashReport : 0) && StrIsEqual(crashed.updates.crashReport, S("Lantern-0.1.0-1.seen.dmp")));
        Check(P_PathExists(Prog_JoinPath(&state.frameArena, fixture->path, S("CrashCache/Crashes/Lantern-0.1.0-1.seen.dmp"))));
        Prog_CheckCrashes(&crashed);
        Check(crashed.notices.count == 1);
        Check(StrIsEqual(Prog_UrlEncode(&state.frameArena, S("a b/c\n~")), S("a%20b%2Fc%0A~")));
        Check(P__TestRemovePath(fixture, S("CrashCache/Crashes/Lantern-0.1.0-1.seen.dmp"), false) && P__TestRemovePath(fixture, S("CrashCache/Crashes"), true) &&
              P__TestRemovePath(fixture, S("CrashCache"), true));
    }
    // A folder shown that is then deleted lists the folder above it when listed again, as a stale tab does, in its place in the history.
    {
        Check(P__TestMakeDirectory(fixture, S("Doomed")));
        String doomed = Prog_JoinPath(&state.frameArena, fixture->path, S("Doomed"));
        Prog_RequestDirectory(&state, doomed, true, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, doomed));
        Check(P__TestRemovePath(fixture, S("Doomed"), true));
        TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
        Check(TestWaitDirectory(&state) && !state.panel.error.length && StrIsEqual(state.tab.directory.path, fixture->path));
        Check(StrIsEqual(state.tab.history.v[state.tab.historyAt], fixture->path));
        // The focused item deleted, the next one takes the focus where it was, rather than the first row.
        Check(P__TestWriteFile(fixture, S("zz1.txt"), 1, false) && P__TestWriteFile(fixture, S("zz2.txt"), 1, false));
        TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
        Check(TestWaitDirectory(&state));
        u64 doomedRow = TestEntryIndex(&state, S("zz1.txt"));
        Prog_SelectRow(&state, doomedRow, 0);
        Check(P__TestRemovePath(fixture, S("zz1.txt"), false));
        TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
        Check(TestWaitDirectory(&state) && state.tab.hasFocus && state.tab.focusedRow == doomedRow && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("zz2.txt")));
        Check(P__TestRemovePath(fixture, S("zz2.txt"), false));
        TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
        Check(TestWaitDirectory(&state));
    }
#if defined(_WIN32)
    // A tab on a drive that is gone, with nothing above its folder to show, goes where a new tab opens.
    {
        char letter = 0;
        for (char c = 'Z'; c >= 'G' && !letter; --c) if (!P_PathExists(StrFormat(&state.frameArena, "%c:/", c))) letter = c;
        if (letter) {
            Prog_RequestDirectory(&state, StrFormat(&state.frameArena, "%c:/Gone/Folder", letter), false, state.tab.historyAt);
            Check(TestWaitDirectory(&state) && TestWaitDirectory(&state) && !state.panel.error.length && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
        }
    }
#endif
    TestStaleCompletion(&state, fixture);
finish:
    Prog_Release(&state);
    Check(!state.queues[Prog_Queue_Quick].initialized && !state.tab.directory.path.length && ArenaPos(&state.tab.directoryArena) == 0);
}

// Every row the view shows matches the filter, and no hidden row stays selected.
function b32 TestFilterConsistent(Prog_State *state)
{
    b32 result = true;
    String filter = Prog_ShownFilter(state, &state->frameArena);
    u64 shown = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        b32 match = Prog_EntryScore(state->tab.directory.entries[i].file.name, filter, NULL) > 0;
        b32 inView = Prog_ViewPosition(state, i) != UINT64_MAX;
        result &= match == inView && (inView || !state->tab.directory.entries[i].selected);
        shown += inView != 0;
    }
    return result && shown == state->tab.viewCount && TestSelectionCount(state) <= state->tab.viewCount;
}

function void TestFilter(TestFileFixture *fixture)
{
    // Letters in order, Unicode case folded, accents kept.
    u8 marks[16];
    Check(Prog_FilterMatch(S("my_folder.txt"), S("mfd"), marks) && marks[0] && !marks[1] && marks[3] && marks[6] && !marks[7]);
    Check(Prog_FilterMatch(S("Élan.txt"), S("éLAN"), marks) && marks[0] && marks[1] && marks[4] && !marks[5]);
    Check(Prog_FilterMatch(S("ÄBC.txt"), S("äbc"), NULL) && Prog_FilterMatch(S("ŁÓDŹ"), S("łódź"), NULL) && Prog_FilterMatch(S("ПРИВЕТ"), S("привет"), NULL));
    Check(!Prog_FilterMatch(S("Élan.txt"), S("elan"), NULL) && !Prog_FilterMatch(S("elan2.txt"), S("élan"), NULL));
    Check(Prog_FilterMatch(S("plain.txt"), (String){0}, NULL) && !Prog_FilterMatch(S("plain.txt"), S("plainer"), NULL));

    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Check(state.tab.viewCount == state.tab.directory.count && state.tab.directory.count >= 7);

    // Typing filters and focuses the first match; hidden rows leave the selection.
    TestBrowsingCommand(&state, Prog_CommandKind_SelectAll, 0);
    TestRenameType(&state, S("FOLDER"));
    Check(state.panel.filtering && state.tab.viewCount == 2 && TestFilterConsistent(&state) && TestSelectionCount(&state) == 2 && !state.tab.filterSwapped);
    Check(state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("Folder2")));
    TestRenameKey(&state, Key_Down, 0);
    Check(StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("Folder10")) && TestSelectionCount(&state) == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_SelectAll, 0);
    Check(TestSelectionCount(&state) == 2);

    // Backspace edits the filter instead of going up, and applying it hands the keyboard back to the list.
    TestRenameKey(&state, Key_Backspace, 0);
    Check(StrIsEqual(Prog_EditText(&state.tab.filter), S("FOLDE")) && StrIsEqual(state.tab.directory.path, fixture->path));
    TestRenameType(&state, S("r1"));
    Check(state.tab.viewCount == 1 && TestFilterConsistent(&state));
    TestBrowsingCommand(&state, Prog_CommandKind_ApplyFilter, 0);
    Check(!state.panel.filtering && state.tab.filter.length == 7 && state.tab.viewCount == 1 && !state.panel.loading);

    // A refresh keeps the filter; Escape removes it.
    TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
    Check(state.tab.viewCount == 1 && TestFilterConsistent(&state));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.tab.filter.length && !state.panel.filtering && state.tab.viewCount == state.tab.directory.count);

    // Typed with the Russian layout on, the filter finds what the same keys spell in the US one, as Go To and the sidebar's filter do, whose words are found apart from case beyond ASCII too.
    TestRenameType(&state, S("ащдвук"));
    Check(state.panel.filtering && state.tab.viewCount == 2 && TestFilterConsistent(&state) && state.tab.filterSwapped && StrIsEqual(Prog_ShownFilter(&state, &state.frameArena), S("folder")));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.tab.filter.length && state.tab.viewCount == state.tab.directory.count);
    Check(Prog_FilterMatchEither(S("AppData"), S("фззвфеф"), NULL) && !Prog_FilterMatchEither(S("AppData"), S("ывф"), NULL));
    u64 found[4];
    Check(Prog_FindMatches(S("Abc abC aaa"), S("abc"), found) == 2 && found[0] == 0 && found[1] == 4 && Prog_FindMatches(S("aaaa"), S("aa"), NULL) == 2);
    Check(Prog_FindMatches(S("Мои Документы, документы"), S("ДОКУМЕНТЫ"), found) == 2 && Prog_FindMatches(S("abc"), S(""), NULL) == 0);
    Check(Prog_ContainsFolded(S("Мои Документы"), S("документы")) && !Prog_ContainsFolded(S("abc"), S("д")) && !Prog_ContainsFolded(S("appdata"), S("фзз")) && Prog_StartsFolded(S("AppData"), S("app")));

    // The counts toggles leave out folders or files; totals include hidden items.
    Check(state.tab.directory.totalFolders == 3 && state.tab.directory.totalFiles == state.tab.directory.count - 3 + 1);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFolders, 0);
    Check(state.tab.viewCount == state.tab.directory.count - 3 && !state.tab.viewFolders);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFolders, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFiles, 0);
    Check(state.tab.viewCount == 3 && state.tab.viewFolders == 3);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFiles, 0);
    Check(state.tab.viewCount == state.tab.directory.count);

    TestRenameType(&state, S("nothing matches this"));
    Check(!state.tab.viewCount && !state.tab.hasFocus && !TestSelectionCount(&state));
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameType(&state, S("folder2"));
    Check(state.tab.viewCount == 1 && state.tab.hasFocus);
    // Under a filter the view is in the order of the matches, and each row still finds its place in it, so that several can be selected and
    // a delete takes those and no others.
    {
        TestRenameKey(&state, Key_A, KeyMod_Control);
        TestRenameType(&state, S("txt"));
        Check(state.tab.viewCount >= 3);
        for (u64 p = 0; p < state.tab.viewCount; ++p) Check(Prog_ViewPosition(&state, state.tab.view[p]) == p);
        u64 first = state.tab.view[0], third = state.tab.view[2];
        ArenaClear(&state.frameArena);
        Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, first, 1, 0);
        Prog_QueueCommand(&state, Prog_CommandKind_SelectRow, third, 1, 0)->mods = KeyMod_Control;
        Prog_ProcessCommands(&state);
        String *paths = NULL;
        u64 picked = Prog_SelectedPaths(&state, &state.frameArena, &paths);
        Check(state.tab.selectedCount == 2 && picked == 2 && state.tab.directory.entries[first].selected && state.tab.directory.entries[third].selected);
        TestRenameKey(&state, Key_A, KeyMod_Control);
        TestRenameType(&state, S("folder2"));
        Check(state.tab.viewCount == 1 && state.tab.hasFocus);
    }

    // The clipboard and clicks in the box.
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameKey(&state, Key_X, KeyMod_Control);
    Check(StrIsEqual(TestClipboard, S("folder2")) && !state.tab.filter.length);
    PlatformClipboardSetText(S("fol\r\nder2"));
    TestRenameKey(&state, Key_V, KeyMod_Control);
    Check(StrIsEqual(Prog_EditText(&state.tab.filter), S("folder2")) && state.tab.viewCount == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_FilterCaret, 3);
    Check(state.panel.filtering && state.tab.filter.cursor == 3 && state.tab.filter.anchor == 3);
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_FilterCaret, 5, 1, 0)->mods = KeyMod_Shift;
    Prog_ProcessCommands(&state);
    Check(state.tab.filter.anchor == 3 && state.tab.filter.cursor == 5);
    TestRenameKey(&state, Key_C, KeyMod_Control);
    Check(StrIsEqual(TestClipboard, S("de")));
    ArenaClear(&state.frameArena);
    Prog_QueueCommand(&state, Prog_CommandKind_FilterCaret, 2, 2, 0);
    Prog_ProcessCommands(&state);
    Check(state.tab.filter.anchor == 0 && state.tab.filter.cursor == 7);

    // Another folder starts unfiltered unless the filter is pinned; Enter opens the focused match.
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFilterPin, 0);
    TestRenameKey(&state, Key_Enter, 0);
    Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.entries[0].file.name, S("inside.txt")));
    Check(state.tab.filter.length == 7 && !state.tab.viewCount);
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleFilterPin, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_Up, 0);
    Check(StrIsEqual(state.tab.directory.path, fixture->path) && !state.tab.filter.length && !state.panel.filtering && state.tab.viewCount == state.tab.directory.count);
    Prog_Release(&state);
}

// Waits until the folder dropdown has its listing.
function b32 TestWaitFilesPopup(Prog_State *state)
{
    for (u64 start = PlatformNowMicroseconds(); state->browser.filesOpen && !state->browser.filesListed && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(state);
    }
    return state->browser.filesOpen && state->browser.filesListed;
}

// The folder dropdown of the path bar's crumbs: its hotkey opens the shown folder's, the keys beside move it along the crumbs with the folder
// the path goes on into lit, typing finds in it, and Enter goes to what it lights.
function void TestFilesPopup(TestFileFixture *fixture)
{
    Check(P__TestMakeDirectory(fixture, S("Drop")) && P__TestMakeDirectory(fixture, S("Drop/Inner")) && P__TestMakeDirectory(fixture, S("Drop/Other")));
    Check(P__TestWriteFile(fixture, S("Drop/zeta.txt"), 1, false) && P__TestWriteFile(fixture, S("Drop/Inner/deep.txt"), 1, false));
    Arena arena = {0};
    String drop = Prog_JoinPath(&arena, fixture->path, S("Drop")), inner = Prog_JoinPath(&arena, drop, S("Inner"));
    Prog_State state = {0};
    Check(Prog_Init(&state, inner, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Check(TestWaitDirectory(&state));
    TestRenameKey(&state, Key_Down, KeyMod_Alt);
    Check(TestWaitFilesPopup(&state) && StrIsEqual(state.browser.filesFolder, inner) && state.browser.filesCount == 1 && !state.browser.filesLit && !state.browser.filesChild.length);
    TestRenameKey(&state, Key_Left, KeyMod_Alt);
    Check(TestWaitFilesPopup(&state) && StrIsEqual(state.browser.filesFolder, drop) && StrIsEqual(state.browser.filesChild, S("Inner")) && StrIsEqual(state.tab.directory.path, inner));
    Check(state.browser.filesCount == 3 && state.browser.filesLit && StrIsEqual(state.browser.filesItems[state.browser.filesHighlight].file.name, S("Inner")) && StrIsEqual(state.browser.filesItems[2].file.name, S("zeta.txt")));
    TestRenameKey(&state, Key_Right, KeyMod_Alt);
    Check(TestWaitFilesPopup(&state) && StrIsEqual(state.browser.filesFolder, inner));
    TestRenameKey(&state, Key_Escape, 0);
    Check(!state.browser.filesOpen);
    TestRenameKey(&state, Key_Down, KeyMod_Alt);
    TestRenameKey(&state, Key_Left, KeyMod_Alt);
    Check(TestWaitFilesPopup(&state));
    TestRenameType(&state, S("oth"));
    u32 rows[4];
    Check(Prog_FilesMatches(&state, rows) == 1 && state.browser.filesHighlight == 0 && state.browser.filesLit);
    TestRenameKey(&state, Key_Enter, 0);
    Check(TestWaitDirectory(&state) && !state.browser.filesOpen && StrIsEqual(state.tab.directory.path, Prog_JoinPath(&arena, drop, S("Other"))));
    Prog_Release(&state);
    ArenaRelease(&arena);
    Check(P__TestRemovePath(fixture, S("Drop/Inner/deep.txt"), false) && P__TestRemovePath(fixture, S("Drop/Inner"), true) && P__TestRemovePath(fixture, S("Drop/Other"), true));
    Check(P__TestRemovePath(fixture, S("Drop/zeta.txt"), false) && P__TestRemovePath(fixture, S("Drop"), true));
}

// An edge between the header's titles drags to resize the column before it, rather than taking the column along the header.
function void TestColumnEdgeDrag(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized || !TestWaitDirectory(&state)) return;
    u64 now = 1;
    // The edges sit where the last layout put the titles, a few frames on.
    for (u32 i = 0; i < 6; ++i) TestWindowFrame(&state, NULL, 0, now++);
    UI_Key seed = Prog_PanelKeySeed(state.panels[0].id);
    // The one after Name, and one between two others, each dragged both ways.
    for (u32 c = 0; c < 2; ++c) {
        for (i32 way = -1; way <= 1; way += 2) {
            UI_Block *edge = UI_Find(UI_KeyFromStr(seed, StrFormat(&state.frameArena, "HeaderEdge/%u", c)));
            Check(edge != NULL);
            if (!edge) continue;
            f32 x = (edge->rect.x0 + edge->rect.x1) * 0.5f, y = (edge->rect.y0 + edge->rect.y1) * 0.5f, to = x + 30.0f * (f32)way;
            PlatformEvent press[] = { { .kind = PlatformEventKind_MouseMove, .x = x, .y = y }, { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x, .y = y } };
            PlatformEvent drag[] = { { .kind = PlatformEventKind_MouseMove, .x = to, .y = y } };
            PlatformEvent release[] = { { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = to, .y = y } };
            TestWindowFrame(&state, press, 2, now++);
            Check(state.cursor == PlatformCursor_ResizeHorizontal);
            for (u32 i = 0; i < 3; ++i) TestWindowFrame(&state, drag, 1, now++);
            TestWindowFrame(&state, release, 1, now++);
            TestWindowFrame(&state, NULL, 0, now++);
            TestWindowFrame(&state, NULL, 0, now++);
            edge = UI_Find(UI_KeyFromStr(seed, StrFormat(&state.frameArena, "HeaderEdge/%u", c)));
            f32 at = edge ? (edge->rect.x0 + edge->rect.x1) * 0.5f : 0;
            Check(!state.panel.columnDrag && at > to - 2 && at < to + 2);
        }
    }
    // Held far past where the column beside it stops, frame after frame, the others keep their widths, in a window wide enough that
    // the least share is wider than the least width.
    TestWindowWidth = 2400;
    for (u32 i = 0; i < 4; ++i) TestWindowFrame(&state, NULL, 0, now++);
    {
        UI_Block *edge = UI_Find(UI_KeyFromStr(seed, S("HeaderEdge/1")));
        Check(edge != NULL);
        if (edge) {
            f32 x = (edge->rect.x0 + edge->rect.x1) * 0.5f, y = (edge->rect.y0 + edge->rect.y1) * 0.5f;
            UI_Block *nameEdge = UI_Find(UI_KeyFromStr(seed, S("HeaderEdge/0")));
            f32 name = nameEdge ? nameEdge->rect.x0 : 0;
            PlatformEvent press[] = { { .kind = PlatformEventKind_MouseMove, .x = x, .y = y }, { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x, .y = y } };
            PlatformEvent past[] = { { .kind = PlatformEventKind_MouseMove, .x = x + 2000, .y = y } };
            PlatformEvent release[] = { { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x + 2000, .y = y } };
            TestWindowFrame(&state, press, 2, now++);
            for (u32 i = 0; i < 20; ++i) TestWindowFrame(&state, past, 1, now++);
            TestWindowFrame(&state, release, 1, now++);
            TestWindowFrame(&state, NULL, 0, now++);
            nameEdge = UI_Find(UI_KeyFromStr(seed, S("HeaderEdge/0")));
            Check(name > 0 && nameEdge && nameEdge->rect.x0 == name);
        }
    }
    // With shares past nine tenths of the row, which shrink together, dragging the edge before the last column, which takes the pixels
    // left over, moves none of the edges before it.
    Prog_QueueCommand(&state, Prog_CommandKind_ColumnResize, 2, 0, 0)->target = 205272;
    Prog_QueueCommand(&state, Prog_CommandKind_ColumnResize, 3, 0, 0)->target = 455412;
    Prog_QueueCommand(&state, Prog_CommandKind_ColumnResize, 4, 0, 0)->target = 38698;
    for (u32 i = 0; i < 4; ++i) TestWindowFrame(&state, NULL, 0, now++);
    {
        f32 kept[3] = {0};
        for (u32 c = 0; c < 3; ++c) {
            UI_Block *e = UI_Find(UI_KeyFromStr(seed, StrFormat(&state.frameArena, "HeaderEdge/%u", c)));
            kept[c] = e ? e->rect.x0 : -1;
        }
        UI_Block *edge = NULL;
        // The last edge, before the last column.
        for (i32 c = 7; c >= 3 && !edge; --c) edge = UI_Find(UI_KeyFromStr(seed, StrFormat(&state.frameArena, "HeaderEdge/%d", c)));
        Check(edge != NULL);
        f32 x = edge ? (edge->rect.x0 + edge->rect.x1) * 0.5f : 0, y = edge ? (edge->rect.y0 + edge->rect.y1) * 0.5f : 0;
        PlatformEvent press[] = { { .kind = PlatformEventKind_MouseMove, .x = x, .y = y }, { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x, .y = y } };
        TestWindowFrame(&state, press, 2, now++);
        for (i32 i = 1; i < 24; ++i) {
            PlatformEvent move[] = { { .kind = PlatformEventKind_MouseMove, .x = x - 40.0f * (f32)(i < 12 ? i : 24 - i), .y = y } };
            TestWindowFrame(&state, move, 1, now++);
        }
        PlatformEvent release[] = { { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x, .y = y } };
        TestWindowFrame(&state, release, 1, now++);
        b32 still = true;
        for (u32 c = 0; c < 3; ++c) {
            UI_Block *e = UI_Find(UI_KeyFromStr(seed, StrFormat(&state.frameArena, "HeaderEdge/%u", c)));
            still &= e && e->rect.x0 == kept[c];
        }
        Check(still);
    }
    TestWindowWidth = 1200;
    Prog_Release(&state);
}

// Open Containing Path: an item's real location, where a link points; a file's is its own path, and a missing one has none.
function void TestContainingPath(TestFileFixture *fixture)
{
    Arena arena = {0};
    String real = {0}, file = Prog_JoinPath(&arena, fixture->path, S("Folder2/inside.txt"));
    Check(P_RealPath(&arena, file, &real) && TestEndsWith(real, S("/Folder2/inside.txt")));
    Check(!P_RealPath(&arena, Prog_JoinPath(&arena, fixture->path, S("missing.txt")), &real));
#if defined(__linux__)
    String link = Prog_JoinPath(&arena, fixture->path, S("inside-link"));
    Check(symlink(P__FilePathCString(&arena, file), P__FilePathCString(&arena, link)) == 0);
    Check(P_RealPath(&arena, link, &real) && TestEndsWith(real, S("/Folder2/inside.txt")));
    // A link whose target is gone is listed as broken, and faded; one that leads somewhere is not.
    String gone = Prog_JoinPath(&arena, fixture->path, S("gone-link"));
    Check(symlink(P__FilePathCString(&arena, Prog_JoinPath(&arena, fixture->path, S("missing.txt"))), P__FilePathCString(&arena, gone)) == 0);
    {
        Prog_State listed = {0};
        Check(Prog_Init(&listed, fixture->path, NULL, NULL) && TestWaitDirectory(&listed));
        u64 broken = TestEntryIndex(&listed, S("gone-link")), working = TestEntryIndex(&listed, S("inside-link"));
        Check(broken != UINT64_MAX && Prog_EntryBrokenLink(&listed.tab.directory.entries[broken]) && StrIsEqual(listed.tab.directory.entries[broken].type, S("Broken link")));
        Check(Prog__EntryFaded(&listed.tab.directory.entries[broken]));
        Check(working != UINT64_MAX && !Prog_EntryBrokenLink(&listed.tab.directory.entries[working]) && StrIsEqual(listed.tab.directory.entries[working].type, S("Link")));
        Prog_Release(&listed);
    }
    // A file written through a link, its target made when it is not there yet, keeps the link.
    {
        String made = {0}, contents = {0};
        Check(!P_CreateItem(&arena, fixture->path, S("LinkWrite"), true, &made).code);
        String written = Prog_JoinPath(&arena, fixture->path, S("LinkWrite/a.conf")), target = Prog_JoinPath(&arena, fixture->path, S("LinkWrite/target.conf"));
        Check(symlink("target.conf", P__FilePathCString(&arena, written)) == 0);
        Check(!P_WriteFile(&arena, written, S("x")).code && P_ReadFile(&arena, target, &contents) && StrIsEqual(contents, S("x")));
        Check(!P_WriteFile(&arena, written, S("y")).code && P_ReadFile(&arena, target, &contents) && StrIsEqual(contents, S("y")));
        struct stat still;
        Check(lstat(P__FilePathCString(&arena, written), &still) == 0 && S_ISLNK(still.st_mode));
        Check(P__TestRemovePath(fixture, S("LinkWrite/a.conf"), false) && P__TestRemovePath(fixture, S("LinkWrite/target.conf"), false) && P__TestRemovePath(fixture, S("LinkWrite"), true));
    }
    // A link that loops is broken too; one into a folder it may not read is not, its target being there.
    String loop = Prog_JoinPath(&arena, fixture->path, S("loop-link")), closed = Prog_JoinPath(&arena, fixture->path, S("closed")), made = {0};
    String shut = Prog_JoinPath(&arena, fixture->path, S("shut-link"));
    Check(symlink("loop-link", P__FilePathCString(&arena, loop)) == 0 && !P_CreateItem(&arena, fixture->path, S("closed"), true, &made).code);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, closed, S("x.txt")), S("x")).code && !P_SetMode(&arena, closed, 0).code);
    Check(symlink(P__FilePathCString(&arena, Prog_JoinPath(&arena, closed, S("x.txt"))), P__FilePathCString(&arena, shut)) == 0);
    P_DirectoryResult links = P_EnumerateDirectory(&arena, fixture->path, NULL);
    P_File *looped = TestFindFile(links.files, S("loop-link")), *kept = TestFindFile(links.files, S("shut-link"));
    Check(looped && looped->linkBroken && kept && !kept->linkBroken && (getuid() == 0 || !kept->metadataValid));
    Check(!P_SetMode(&arena, closed, 0755).code && P__TestRemovePath(fixture, S("closed/x.txt"), false) && P__TestRemovePath(fixture, S("closed"), true));
    Check(P__TestRemovePath(fixture, S("loop-link"), false) && P__TestRemovePath(fixture, S("shut-link"), false));
    // A file written through a link, as dotfiles kept elsewhere are, keeps the link, and the file it points to keeps its permissions.
    String kept644 = Prog_JoinPath(&arena, fixture->path, S("shared.conf")), keptLink = Prog_JoinPath(&arena, fixture->path, S("shared-link.conf"));
    Check(!P_WriteFile(&arena, kept644, S("a")).code && !P_SetMode(&arena, kept644, 0644).code);
    Check(symlink("shared.conf", P__FilePathCString(&arena, keptLink)) == 0 && !P_WriteFile(&arena, keptLink, S("b")).code);
    struct stat sharedInfo, linkInfo;
    Check(stat(P__FilePathCString(&arena, kept644), &sharedInfo) == 0 && (sharedInfo.st_mode & 0777) == 0644 && lstat(P__FilePathCString(&arena, keptLink), &linkInfo) == 0 && S_ISLNK(linkInfo.st_mode));
    Check(P_ReadFile(&arena, kept644, &made) && StrIsEqual(made, S("b")));
    Check(P__TestRemovePath(fixture, S("shared-link.conf"), false) && P__TestRemovePath(fixture, S("shared.conf"), false));
    Check(P__TestRemovePath(fixture, S("gone-link"), false));
    Check(P__TestRemovePath(fixture, S("inside-link"), false));
#endif
    // The command shows the focused item of an expanded listing selected in the folder it really is in.
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Check(TestWaitDirectory(&state));
    TestBrowsingCommand(&state, Prog_CommandKind_StartExpandedSearch, 0);
    TestRenameType(&state, S("inside"));
    Check(state.tab.directory.expanded && state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("Folder2/inside.txt")));
    // Run while the filter is up: Enter would open the file in its program.
    TestBrowsingCommand(&state, Prog_CommandKind_OpenContainingPath, 0);
    b32 shown = false;
    for (u64 start = PlatformNowMicroseconds(); !shown && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        Prog_Tick(&state);
        TestWaitDirectory(&state);
        shown = TestEndsWith(state.tab.directory.path, S("/Folder2")) && state.tab.hasFocus && state.tab.focusedRow < state.tab.directory.count &&
                StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("inside.txt"));
    }
    Check(shown);
    Prog_Release(&state);
    ArenaRelease(&arena);
}

function void TestExpand(TestFileFixture *fixture)
{
    Check(StrIsEqual(Prog_EntryLeaf(S("a/b/c.txt")), S("c.txt")) && StrIsEqual(Prog_EntryParent(S("a/b/c.txt")), S("a/b")));
    Check(StrIsEqual(Prog_EntryLeaf(S("c.txt")), S("c.txt")) && !Prog_EntryParent(S("c.txt")).length);

    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    Check(TestEntryIndex(&state, S("Folder2/inside.txt")) == UINT64_MAX);

    // Expanded Search lists subfolders' items and starts the filter; folders get totals from the walk.
    TestBrowsingCommand(&state, Prog_CommandKind_StartExpandedSearch, 0);
    Check(state.tab.expanded && state.panel.filtering && state.tab.directory.expanded);
    u64 inside = TestEntryIndex(&state, S("Folder2/inside.txt")), folder = TestEntryIndex(&state, S("Folder2"));
    Check(inside != UINT64_MAX && folder != UINT64_MAX && !state.panel.measureJob);
    if (inside == UINT64_MAX || folder == UINT64_MAX) goto finish;
    Check(state.tab.directory.entries[folder].measured && state.tab.directory.entries[folder].files == 1 && state.tab.directory.entries[folder].bytes == 5);

    // The filter matches names, and the folders they are in for less.
    TestRenameType(&state, S("inside"));
    Check(state.tab.viewCount == 1 && state.tab.view[0] == inside && state.tab.focusedRow == inside);
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameType(&state, S("folder2"));
    Check(state.tab.viewCount == 2 && state.tab.view[0] == folder && state.tab.view[1] == inside);
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameType(&state, S("inside"));

    // Renaming a nested item edits its name and renames it in its own folder; the filter gives way to the new name.
    Prog_BeginRename(&state, inside);
    Check(state.files.renaming && StrIsEqual(Prog_EditText(&state.files.rename), S("inside.txt")));
    TestRenameKey(&state, Key_A, KeyMod_Control);
    TestRenameType(&state, S("moved.txt"));
    TestRenameKey(&state, Key_Enter, 0);
    for (u64 start = PlatformNowMicroseconds(); !state.panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(&state);
        if (!state.panel.directoryJob) P__TestPause();
    }
    Check(TestWaitDirectory(&state) && !state.panel.error.length);
    u64 moved = TestEntryIndex(&state, S("Folder2/moved.txt"));
    Check(moved != UINT64_MAX && state.tab.directory.entries[moved].selected && state.tab.focusedRow == moved && !state.tab.filter.length);
    Check(!P_RenamePath(&state.frameArena, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2")), S("moved.txt"), S("inside.txt")).code);

    // Turning it off lists the folder flat again.
    TestBrowsingCommand(&state, Prog_CommandKind_ToggleExpandFolder, 0);
    Check(!state.tab.expanded && TestEntryIndex(&state, S("Folder2/inside.txt")) == UINT64_MAX && TestEntryIndex(&state, S("Folder2")) != UINT64_MAX);
finish:
    Prog_Release(&state);
}

function void TestWatch(TestFileFixture *fixture)
{
    P_DirectoryWatch watch = {0};
    Check(P_DirectoryWatchStart(&watch, fixture->path, NULL, NULL));
    Check(!P_DirectoryWatchTakeChanged(&watch));
    Check(P__TestWriteFile(fixture, S("watched.txt"), 1, false));
    b32 changed = false;
    for (u64 start = PlatformNowMicroseconds(); !changed && PlatformNowMicroseconds() - start < Millions(5);) {
        changed = P_DirectoryWatchTakeChanged(&watch);
        if (!changed) P__TestPause();
    }
    Check(changed);
    P_DirectoryWatchStop(&watch);
    Check(!watch.native && !P_DirectoryWatchTakeChanged(&watch));
    Arena arena = {0};
    Check(!P_DirectoryWatchStart(&watch, Prog_JoinPath(&arena, fixture->path, S("missing")), NULL, NULL) && !watch.native);
    ArenaRelease(&arena);

    // The shown folder follows changes by itself and stays usable while it refreshes.
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (state.queues[Prog_Queue_Quick].initialized) {
        Check(TestWaitDirectory(&state) && state.panel.watch.native);
        Check(TestEntryIndex(&state, S("watched.txt")) != UINT64_MAX);
        Check(P__TestRemovePath(fixture, S("watched.txt"), false));
        b32 gone = false, usable = true;
        for (u64 start = PlatformNowMicroseconds(); !gone && PlatformNowMicroseconds() - start < Millions(5);) {
            Prog_Tick(&state);
            usable &= !state.panel.loading;
            gone = TestEntryIndex(&state, S("watched.txt")) == UINT64_MAX;
            if (!gone) P__TestPause();
        }
        Check(gone && usable);
    }
    Prog_Release(&state);
    Check(!state.panel.watch.native);
    P__TestRemovePath(fixture, S("watched.txt"), false);
}

function void TestMeasure(TestFileFixture *fixture)
{
    Arena arena = {0};
    Check(StrIsEqual(Prog_FormatCount(&arena, 999), S("999")) && StrIsEqual(Prog_FormatCount(&arena, 1599), S("1.5K")));
    Check(StrIsEqual(Prog_FormatCount(&arena, 250000), S("250K")) && StrIsEqual(Prog_FormatCount(&arena, 3210000), S("3.2M")));
#if defined(__linux__)
    // A walk of the root counts /proc as a folder but stays out of it, a file system of its own; a plain folder it goes into.
    {
        P_DirectoryTotals counted = {0};
        ArrayStr below = {0};
        Check(P_CountFolder(&arena, S("/"), &counted, &below, &arena, &(P_LinkedFiles){0}) && counted.folders > 0);
        b32 proc = false, usr = false;
        for (u64 i = 0; i < below.header.count; ++i) proc |= StrIsEqual(below.v[i], S("/proc")), usr |= StrIsEqual(below.v[i], S("/usr"));
        Check(!proc && usr);
        // /proc's own walk counts its files, kcore among them, but none of their sizes, which are not data.
        P_DirectoryTotals kernel = {0};
        ArrayStr inside = {0};
        Check(P_CountFolder(&arena, S("/proc"), &kernel, &inside, &arena, &(P_LinkedFiles){0}) && kernel.files > 0 && kernel.bytes == 0);
    }
#endif
    // An image file is read at its own size or shrunk to fit, and a text file is not taken for a picture.
    {
        local_persist const u8 picture[] = "\x89\x50\x4E\x47\x0D\x0A\x1A\x0A\x00\x00\x00\x0D\x49\x48\x44\x52\x00\x00\x00\x03\x00\x00\x00\x02\x08\x06\x00\x00\x00\x9D\x74\x66\x1A\x00\x00\x00\x11\x49\x44\x41\x54\x78\x9C\x63\xF8\xCF\xC0\xF0\x1F\x86\x19\x90\x39\x00\x9B\x7E\x0B\xF5\x72\xB0\xB9\x3C\x00\x00\x00\x00\x49\x45\x4E\x44\xAE\x42\x60\x82";
        String path = Prog_JoinPath(&arena, fixture->path, S("red.png"));
        Check(!P_WriteFile(&arena, path, StrMake((const char *)picture, sizeof(picture) - 1)).code);
        P_Image image = {0};
        i32 width = 0, height = 0;
        Check(P_LoadImageFile(&arena, path, 4096, &image, &width, &height) && width == 3 && height == 2 && image.width == 3 && image.pixels[0] == 0xFF0000FFu);
        Check(P_LoadImageFile(&arena, path, 2, &image, &width, &height) && width == 3 && image.width == 2);
        Check(!P_LoadImageFile(&arena, Prog_JoinPath(&arena, fixture->path, S("plain.txt")), 4096, &image, &width, &height));
        Check(P__TestRemovePath(fixture, S("red.png"), false));
        // An SVG is drawn to the side asked whatever its own size, which is kept; one that draws nothing fails.
        String svg = Prog_JoinPath(&arena, fixture->path, S("Drawing.SVG"));
        Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"10\"><rect width=\"20\" height=\"10\" fill=\"#f00\"/></svg>")).code);
        Check(P_LoadImageFile(&arena, svg, 400, &image, &width, &height) && width == 20 && height == 10 && image.width == 400 && image.height == 200);
        Check(image.pixels[100 * 400 + 200] == 0xFF0000FFu);
        Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"10\"/>")).code);
        Check(!P_LoadImageFile(&arena, svg, 400, &image, &width, &height));
        Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1e12\" height=\"1e999\"><rect width=\"20\" height=\"10\"/></svg>")).code);
        Check(!P_LoadImageFile(&arena, svg, 400, &image, &width, &height));
        Check(P__TestRemovePath(fixture, S("Drawing.SVG"), false));
        // Dashes along a line of 1e10 pixels, or too short to be seen, end, with those in the drawing drawn wherever the line starts.
        Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M0 5H1e10\" stroke=\"#f00\" stroke-width=\"4\" stroke-dasharray=\"8 2\"/></svg>"), 20, NULL, &image, &width, &height));
        Check(image.pixels[5 * 20 + 4] == 0xFF0000FFu && !(image.pixels[5 * 20 + 9] >> 24) && image.pixels[5 * 20 + 14] == 0xFF0000FFu);
        Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M-10000 5H1e10\" stroke=\"#f00\" stroke-width=\"4\" stroke-dasharray=\"8 2\"/></svg>"), 20, NULL, &image, &width, &height));
        u32 dashed = 0;
        for (u32 x = 0; x < 20; ++x) dashed += image.pixels[5 * 20 + x] >> 24;
        Check(dashed > 15 * 255 && dashed < 17 * 255);
        P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M0 5H1e6\" stroke=\"#f00\" stroke-dasharray=\"1e-3 1e-3\"/></svg>"), 20, NULL, &image, &width, &height);
        // Numbers past what the drawing's fixed point holds are drawn as far as it does, or not at all.
        String huge[] = {
            S("<svg width=\"20\" height=\"10\"><path d=\"M0 5L9 1L5 9z\" stroke=\"#f00\" stroke-width=\"1e30\" stroke-linejoin=\"round\" stroke-linecap=\"round\"/></svg>"),
            S("<svg width=\"20\" height=\"10\"><path d=\"M0 0A1e30 1e30 0 0 1 9 9A1e-30 1e30 40 1 0 1e30 3\" stroke=\"#f00\"/></svg>"),
            S("<svg width=\"20\" height=\"10\"><path d=\"M-1e30 -1e30L1e30 9L3 1e30z\" fill=\"#f00\"/></svg>"),
        };
        for (u32 i = 0; i < CArrayCount(huge); ++i) P__DecodeSvg(&arena, huge[i], 20, NULL, &image, &width, &height);
        Check(!P__DecodeSvg(&arena, S("<svg width=\"1e-38\" height=\"1e-38\"><rect width=\"20\" height=\"10\"/></svg>"), 4096, NULL, &image, &width, &height));
        // What a clip path leaves: by the drawing's units, by the box of a group, and by a clip path of the clip path's own.
        String clipped[] = {
            S("<svg width=\"20\" height=\"10\"><clipPath id=\"c\"><rect width=\"10\" height=\"10\"/></clipPath><rect width=\"20\" height=\"10\" fill=\"#f00\" clip-path=\"url(#c)\"/></svg>"),
            S("<svg width=\"20\" height=\"10\"><clipPath id=\"c\" clipPathUnits=\"objectBoundingBox\"><rect width=\".5\" height=\"1\"/></clipPath><g clip-path=\"url('#c')\"><rect width=\"12\" height=\"10\" fill=\"#f00\"/><rect x=\"12\" width=\"8\" height=\"10\"/></g></svg>"),
            S("<svg width=\"20\" height=\"10\"><clipPath id=\"d\"><path d=\"M0 0h10v10h-10z\"/></clipPath><clipPath id=\"c\" clip-path=\"url(#d)\"><path d=\"M0 0h4v10h-4zM4 0h16v10h-16z\"/></clipPath><path d=\"M0 0h20v10h-20z\" fill=\"#f00\" clip-path=\"url(#c)\"/></svg>"),
        };
        for (u32 i = 0; i < CArrayCount(clipped); ++i) {
            Check(P__DecodeSvg(&arena, clipped[i], 20, NULL, &image, &width, &height) && image.width == 20 && image.height == 10);
            Check(image.pixels[5 * 20 + 2] == 0xFF0000FFu && image.pixels[5 * 20 + 9] == 0xFF0000FFu && !(image.pixels[5 * 20 + 10] >> 24) && !(image.pixels[5 * 20 + 18] >> 24));
        }
        // A style element's rules win over a shape's own attributes, the closer ones over the wider, and its style attribute over them all but what is marked important;
        // those of a medium or of kinds not read are passed over, and so are the instructions programs leave ahead of the drawing.
        Check(P__DecodeSvg(&arena, S("<?xml version=\"1.0\"?><?xml-stylesheet href=\"a.css\"?><svg width=\"20\" height=\"10\"><style><![CDATA[/* { */ rect, .none { fill: #00f } .a{-x-y:1;fill:#f00}"
                                     "@media print { .a { fill: #0f0 } } g > rect { fill: #0f0 } #b { fill: #0f0 } #c { fill: #0f0 !important }]]></style><rect class=\"z a\" width=\"5\" height=\"10\" fill=\"#0f0\"/>"
                                     "<rect x=\"5\" width=\"5\" height=\"10\" fill=\"#0f0\"/><rect id=\"b\" class=\"a\" x=\"10\" width=\"5\" height=\"10\"/><rect class=\"a\" style=\"fill:#fff\" fill=\"#0f0\" x=\"15\" width=\"3\" height=\"10\"/><rect id=\"c\" style=\"fill:#fff\" x=\"18\" width=\"2\" height=\"10\"/></svg>"),
                           20, NULL, &image, &width, &height));
        Check(image.pixels[2] == 0xFF0000FFu && image.pixels[7] == 0xFFFF0000u && image.pixels[12] == 0xFF00FF00u && image.pixels[17] == 0xFFFFFFFFu && image.pixels[19] == 0xFF00FF00u);
        // Two stops of a gradient at one place change its color at once.
        Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><linearGradient id=\"g\"><stop stop-color=\"#f00\"/><stop offset=\".5\" stop-color=\"#f00\"/><stop offset=\".5\" stop-color=\"#00f\"/>"
                                     "<stop offset=\"1\" stop-color=\"#00f\"/></linearGradient><rect width=\"20\" height=\"10\" fill=\"url(#g)\"/></svg>"), 20, NULL, &image, &width, &height));
        Check(image.pixels[8] == 0xFF0000FFu && image.pixels[11] == 0xFFFF0000u);
        // A picture within a drawing is drawn when it carries its bytes, and no other.
        Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><image width=\"10\" height=\"10\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmM"
                                     "IQAAAABJRU5ErkJggg==\"/></svg>"), 20, NULL, &image, &width, &height));
        Check(image.pixels[5 * 20 + 5] == 0x7F0000FFu && !(image.pixels[5 * 20 + 15] >> 24));
        Check(!P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><image width=\"10\" height=\"10\" href=\"red.png\"/></svg>"), 20, NULL, &image, &width, &height));
        // Uses within what they use, and groups too deep to be drawn, end.
        Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><g id=\"a\"><rect width=\"5\" height=\"10\"/><use href=\"#b\"/></g><g id=\"b\"><use href=\"#a\" x=\"5\"/></g></svg>"), 20, NULL, &image, &width, &height));
        Check((image.pixels[2] >> 24) == 255 && (image.pixels[7] >> 24) == 255 && !(image.pixels[12] >> 24));
        {
            String start = S("<svg width=\"20\" height=\"10\"><rect width=\"5\" height=\"10\"/>"), group = S("<g transform=\"translate(0)\">");
            u32 groups = 20000;
            char *deep = ArenaPushArrayNoZero(&arena, start.length + groups * group.length, char);
            MemCopy(deep, start.value, start.length);
            for (u32 i = 0; i < groups; ++i) MemCopy(deep + start.length + i * group.length, group.value, group.length);
            P__DecodeSvg(&arena, StrMake(deep, start.length + groups * group.length), 20, NULL, &image, &width, &height);
        }
        // A file has one name until a hard link gives it another, which both then count.
        String named = Prog_JoinPath(&arena, fixture->path, S("named.txt")), second = Prog_JoinPath(&arena, fixture->path, S("second.txt"));
        Check(!P_WriteFile(&arena, named, S("x")).code && P_FileLinkCount(named) == 1);
#if defined(_WIN32)
        Check(CreateHardLinkW(P__FilePathWide(&arena, second), P__FilePathWide(&arena, named), NULL));
#else
        Check(link(P__FilePathCString(&arena, named), P__FilePathCString(&arena, second)) == 0);
#endif
        Check(P_FileLinkCount(named) == 2 && P_FileLinkCount(second) == 2);
        Check(P__TestRemovePath(fixture, S("second.txt"), false) && P_FileLinkCount(named) == 1);
        Check(P__TestRemovePath(fixture, S("named.txt"), false) && P_FileLinkCount(named) == 0);
#if defined(_WIN32)
        // A PDF is its first page, the longer side fitted: a 200 x 100 point page with a red square, on white.
        String pdf = Prog_JoinPath(&arena, fixture->path, S("square.pdf"));
        Check(!P_WriteFile(&arena, pdf, S("%PDF-1.4\n1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n"
                                          "3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 200 100] /Contents 4 0 R >>\nendobj\n"
                                          "4 0 obj\n<< /Length 25 >>\nstream\n1 0 0 rg 20 20 60 60 re f\nendstream\nendobj\n"
                                          "xref\n0 5\n0000000000 65535 f \n0000000009 00000 n \n0000000058 00000 n \n0000000115 00000 n \n0000000202 00000 n \n"
                                          "trailer\n<< /Size 5 /Root 1 0 R >>\nstartxref\n277\n%%EOF\n")).code);
        Check(P_LoadImageFile(&arena, pdf, 400, &image, &width, &height) && image.width == 400 && image.height == 200);
        Check(image.width == 400 && image.pixels[0] == 0xFFFFFFFFu && image.pixels[100 * 400 + 100] == 0xFF0000FFu);
        Check(P__TestRemovePath(fixture, S("square.pdf"), false));
#endif
    }
    Check(StrIsEqual(Prog_FormatSize(&arena, 0), S("0 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1010), S("1010 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1024), S("1 kB")));
    // A size counting up keeps its tenths, so that it holds its width.
    Check(StrIsEqual(Prog_FormatSizeTenths(&arena, 1024, true), S("1.0 kB")) && StrIsEqual(Prog_FormatSizeTenths(&arena, 1010, true), S("1010 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1200), S("1.1 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1842), S("1.8 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 2047), S("1.9 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 9420), S("9.2 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 2097151), S("1.9 MB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 150000), S("146.4 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1048575), S("1023.9 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 3200000), S("3 MB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, UINT64_C(12268339)), S("11.7 MB")));

    P_CancelToken token = {0};
    // Several trees measured at once each get their own totals; hidden items count, and a subfolder's files count toward its tree.
    {
        String paths[] = { Prog_JoinPath(&arena, fixture->path, S("Folder2")), fixture->path, Prog_JoinPath(&arena, fixture->path, S("missing")) };
        Prog_TreeTotals trees[CArrayCount(paths)] = {0};
        Check(Prog_MeasureTrees(paths, CArrayCount(paths), trees, &token));
        P_DirectoryTotals folder = Prog_TreeTotalsTaken(&trees[0], true), root = Prog_TreeTotalsTaken(&trees[1], true), missing = Prog_TreeTotalsTaken(&trees[2], true);
        Check(folder.complete && folder.folders == 0 && folder.files == 1 && folder.bytes == 5);
        Check(root.complete && root.folders == 3 && root.files >= 7 && root.bytes >= 22);
        Check(!missing.complete && !missing.files);
        for (u32 i = 0; i < CArrayCount(paths); ++i) Check(atomic_load(&trees[i].pending) == 0);
    }
    // A file with two names, one in a subfolder, counts both names but its bytes once, in the measure and in a disk usage scan.
    {
        String made = Prog_JoinPath(&arena, fixture->path, S("Linked"));
        Check(!P_CreateItem(&arena, fixture->path, S("Linked"), true, &(String){0}).code);
        Check(!P_CreateItem(&arena, made, S("Inner"), true, &(String){0}).code);
        String first = Prog_JoinPath(&arena, made, S("a.txt")), second = Prog_JoinPath(&arena, made, S("Inner/b.txt"));
        Check(!P_WriteFile(&arena, first, S("abcd")).code);
#if defined(_WIN32)
        Check(CreateHardLinkW(P__FilePathWide(&arena, second), P__FilePathWide(&arena, first), NULL));
#else
        Check(link(P__FilePathCString(&arena, first), P__FilePathCString(&arena, second)) == 0);
#endif
        Prog_TreeTotals tree = {0};
        Check(Prog_MeasureTrees(&made, 1, &tree, &token));
        P_DirectoryTotals totals = Prog_TreeTotalsTaken(&tree, true);
        Check(totals.files == 2 && totals.bytes == 4);
        // The listing with IDs is the plain one with them, the same for both names.
        P_DirectoryResult plain = P_EnumerateDirectory(&arena, made, &token), named = P_EnumerateDirectoryWithIds(&arena, made, &token);
        P_DirectoryResult inner = P_EnumerateDirectoryWithIds(&arena, Prog_JoinPath(&arena, made, S("Inner")), &token);
        Check(plain.files.header.count == 2 && named.files.header.count == 2 && inner.files.header.count == 1);
        for (u64 i = 0; i < named.files.header.count; ++i) {
            const P_File *a = &plain.files.v[i], *b = &named.files.v[i];
            Check(StrIsEqual(a->name, b->name) && a->kind == b->kind && a->size == b->size && a->modifiedTimeUnix == b->modifiedTimeUnix && a->hidden == b->hidden);
            if (StrIsEqual(b->name, S("a.txt"))) Check(b->id.inode && b->id.inode == inner.files.v[0].id.inode && b->id.device == inner.files.v[0].id.device);
        }
        Arena kept = {0};
        Prog_UsageProgress progress = {0};
        Prog_Usage usage = {0};
        Check(Prog_ScanUsage(&kept, made, &progress, &token, &usage) && usage.folders[0].files == 2 && usage.folders[0].bytes == 4);
        ArenaRelease(&kept);
        Check(P__TestRemovePath(fixture, S("Linked/Inner/b.txt"), false) && P__TestRemovePath(fixture, S("Linked/Inner"), true));
        Check(P__TestRemovePath(fixture, S("Linked/a.txt"), false) && P__TestRemovePath(fixture, S("Linked"), true));
    }
    // A disk usage scan comes to what the measure does, its folders largest first, its types adding up to the whole, and a treemap inside its rectangle that starts with the root's frame.
    {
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
    P_RequestCancel(&token);
    {
        Prog_TreeTotals tree = {0};
        Check(!Prog_MeasureTrees(&fixture->path, 1, &tree, &token));
        Arena kept = {0};
        Prog_UsageProgress progress = {0};
        Prog_Usage usage = {0};
        Check(!Prog_ScanUsage(&kept, fixture->path, &progress, &token, &usage) && !usage.folderCount);
        ArenaRelease(&kept);
    }

    // Grouped by their counts before they are measured, folders leave Unknown once they are.
    {
        Prog_State grouped = {0};
        Check(Prog_Init(&grouped, fixture->path, NULL, NULL));
        grouped.options.folderSizesSpinning = true;
        grouped.tab.groupBy = Prog_GroupBy_Items;
        if (grouped.queues[Prog_Queue_Quick].initialized) {
            Check(TestWaitDirectory(&grouped));
            for (u64 start = PlatformNowMicroseconds(); grouped.panel.measureJob && PlatformNowMicroseconds() - start < Millions(5);) {
                Prog_Tick(&grouped);
                if (grouped.panel.measureJob) P__TestPause();
            }
            u64 folder = TestEntryIndex(&grouped, S("Folder2"));
            Check(folder != UINT64_MAX && grouped.tab.directory.entries[folder].measured && grouped.tab.groupCount);
            if (folder != UINT64_MAX && grouped.tab.groupCount) Check(!StrIsEqual(grouped.tab.groups[Prog_GroupAt(&grouped, Prog_ViewPosition(&grouped, folder))].label, Tr("Unknown")));
        }
        Prog_Release(&grouped);
    }
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    // A build machine's disk can report as spinning, where folders go unmeasured by default.
    state.options.folderSizesSpinning = true;
    if (state.queues[Prog_Queue_Quick].initialized) {
        Check(TestWaitDirectory(&state));
        for (u64 start = PlatformNowMicroseconds(); state.panel.measureJob && PlatformNowMicroseconds() - start < Millions(5);) {
            Prog_Tick(&state);
            if (state.panel.measureJob) P__TestPause();
        }
        u64 folder = TestEntryIndex(&state, S("Folder2")), empty = TestEntryIndex(&state, S("Empty"));
        Check(folder != UINT64_MAX && empty != UINT64_MAX);
        if (folder != UINT64_MAX && empty != UINT64_MAX) {
            Prog_Entry *entry = &state.tab.directory.entries[folder];
            Check(entry->measured && entry->folders == 0 && entry->files == 1 && entry->bytes == 5);
            entry = &state.tab.directory.entries[empty];
            Check(entry->measured && !entry->folders && !entry->files && !entry->bytes);
            // A refresh keeps the totals of unchanged folders without walking them again.
            TestBrowsingCommand(&state, Prog_CommandKind_Refresh, 0);
            folder = TestEntryIndex(&state, S("Folder2"));
            Check(folder != UINT64_MAX && state.tab.directory.entries[folder].measured && !state.panel.measureJob);
            // Size, Files and Folders sort folders by their totals, keeping the focus on the same item.
            Prog_SelectRow(&state, folder, 0);
            // A new sort by size starts with the biggest.
            TestBrowsingCommand(&state, Prog_CommandKind_Sort, Prog_Sort_Size);
            Check(state.tab.descending && TestEntryIndex(&state, S("Folder2")) == 0 && state.tab.focusedRow == 0 && state.tab.directory.entries[0].selected);
            TestBrowsingCommand(&state, Prog_CommandKind_Sort, Prog_Sort_Size);
            Check(!state.tab.descending && TestEntryIndex(&state, S("Folder2")) == 2 && TestEntryIndex(&state, S("Empty")) == 0);
            Check(state.tab.hasFocus && state.tab.focusedRow == 2 && state.tab.directory.entries[2].selected);
            TestBrowsingCommand(&state, Prog_CommandKind_SortByItemCount, 0);
            Check(state.tab.sort == Prog_Sort_Items && state.tab.descending && TestEntryIndex(&state, S("Folder2")) == 0);
            TestBrowsingCommand(&state, Prog_CommandKind_Sort, Prog_Sort_Files);
            TestBrowsingCommand(&state, Prog_CommandKind_Sort, Prog_Sort_Files);
            Check(!state.tab.descending && TestEntryIndex(&state, S("Folder2")) == 2);
            // A folder measured after the listing moves into place.
            state.tab.directory.entries[0].measured = true;
            state.tab.directory.entries[0].files = 9;
            Prog_SortByTotals(&state);
            Check(state.tab.directory.entries[2].files == 9 && state.tab.directory.entries[state.tab.focusedRow].selected);
        }
    }
    Prog_Release(&state);
    ArenaRelease(&arena);
}

// Tabs keep their own listing and selection, and closing, reopening and moving them keeps the shown one in place.
function void TestTabs(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    u64 plain = TestEntryIndex(&state, S("plain.txt")), empty = TestEntryIndex(&state, S("Empty"));
    Check(plain != UINT64_MAX && empty != UINT64_MAX && state.panel.tabCount == 1);
    Prog_SelectRow(&state, plain, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_OpenRowInTab, empty);
    Check(state.panel.tabCount == 2 && state.panel.activeTab == 0 && TestEndsWith(Prog_TabPath(&state, 1), S("/Empty")));
    TestBrowsingCommand(&state, Prog_CommandKind_SelectTab, 1);
    Check(state.panel.activeTab == 1 && TestEndsWith(state.tab.directory.path, S("/Empty")) && state.tab.directory.count == 0 && state.tab.historyAt == 0);
    TestBrowsingCommand(&state, Prog_CommandKind_TabSelectNext, 0);
    Check(state.panel.activeTab == 0 && StrIsEqual(state.tab.directory.path, fixture->path));
    plain = TestEntryIndex(&state, S("plain.txt"));
    Check(plain != UINT64_MAX && state.tab.directory.entries[plain].selected && TestSelectionCount(&state) == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_CloseTabAt, 1);
    Check(state.panel.tabCount == 1 && state.browser.closedTabs.header.count == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_TabReopen, 0);
    Check(state.panel.tabCount == 2 && state.panel.activeTab == 1 && TestEndsWith(state.tab.directory.path, S("/Empty")) && !state.browser.closedTabs.header.count);
    TestBrowsingCommand(&state, Prog_CommandKind_TabShiftLeft, 0);
    Check(state.panel.activeTab == 0 && TestEndsWith(state.tab.directory.path, S("/Empty")) && StrIsEqual(Prog_TabPath(&state, 1), fixture->path));
    // Search Tabs finds tabs by their folder's name first and shows the one picked.
    TestBrowsingCommand(&state, Prog_CommandKind_TabList, 0);
    u32 tabMatches[Prog_MaxTabs];
    Check(state.palette.open && state.palette.mode == Prog_PaletteMode_Tabs && Prog_TabMatches(&state, tabMatches) == 2);
    Prog_EditInsert(&state.palette.text, 'm');
    Prog_EditInsert(&state.palette.text, 'p');
    Check(Prog_TabMatches(&state, tabMatches) >= 1 && tabMatches[0] == 0);
    TestBrowsingCommand(&state, Prog_CommandKind_TabSelectNext, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PaletteRun, UINT64_MAX);
    Check(!state.palette.open && state.panel.activeTab == 0 && TestEndsWith(state.tab.directory.path, S("/Empty")));
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panel.tabCount == 1 && state.panel.activeTab == 0 && StrIsEqual(state.tab.directory.path, fixture->path));
    // The last tab closes the window.
    u32 closes = TestWindowCalls[2];
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panel.tabCount == 1 && TestWindowCalls[2] == closes + 1);
    // A new tab shows This PC by default, or the current folder when the settings say so.
    TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
    Check(state.panel.tabCount == 2 && state.panel.activeTab == 1 && TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    // It starts in the settings' view by name, Details unless they say otherwise, whatever the shown tab's zoom and sort.
    {
        u32 zoom = state.tab.zoom;
        Prog_Sort sort = state.tab.sort;
        state.tab.zoom = Prog_ZoomIcons, state.tab.sort = Prog_Sort_Size, state.tab.descending = true;
        TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == 0 && state.tab.sort == Prog_Sort_Name && !state.tab.descending);
        TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
        // The folder's hidden one stays out of the groups counted below, as hidden files show by default.
        Prog_ApplySettings(&state, S("newtab.view = list\nfiles.hidden = false\n"));
        Check(Prog_OptionValue(&state, Prog_Option_NewTabView) == Prog_NewTabView_List);
        TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
        Check(TestWaitDirectory(&state) && state.tab.zoom == Prog_ZoomList && state.tab.sort == Prog_Sort_Name);
        TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
        state.options.newTabView = Prog_NewTabView_Details;
        state.tab.zoom = zoom, state.tab.sort = (u8)sort, state.tab.descending = false;
    }
    // In the same folder too, the order, the folders' place and the grouping start over.
    {
        Prog_Sort sort = state.tab.sort;
        u8 folderSort = state.tab.folderSort, groupBy = state.tab.groupBy;
        state.tab.sort = Prog_Sort_Size, state.tab.descending = true, state.tab.folderSort = Prog_FolderSort_Mixed, state.tab.groupBy = Prog_GroupBy_Type;
        state.options.newTab = Prog_NewTab_Current;
        TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
        Check(TestWaitDirectory(&state) && state.tab.sort == Prog_Sort_Name && !state.tab.descending && state.tab.folderSort == Prog_FolderSort_First && state.tab.groupBy == Prog_GroupBy_None);
        TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
        state.tab.sort = (u8)sort, state.tab.descending = false, state.tab.folderSort = folderSort, state.tab.groupBy = groupBy;
    }
    state.options.newTab = Prog_NewTab_Current;
    TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
    state.options.newTab = Prog_NewTab_Root;
    Check(state.panel.tabCount == 2 && state.panel.activeTab == 1 && StrIsEqual(state.tab.directory.path, fixture->path));
    // Each tab keeps its own zoom.
    {
        Check(TestWaitDirectory(&state));
        u32 shared = state.tab.zoom;
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomIn, 0);
        u32 zoomed = state.tab.zoom;
        Prog_SelectTab(&state, 0);
        Check(zoomed != shared && state.tab.zoom == shared);
        Prog_SelectTab(&state, 1);
        Check(state.tab.zoom == zoomed);
        TestBrowsingCommand(&state, Prog_CommandKind_ZoomSet, shared);
    }
    // Tabs on a drive whose medium went away, such as an ejected disc, go where a new tab would, the hidden one in its slot.
    {
        P_Place lost = { .path = fixture->path, .totalBytes = 1 }, empty = { .path = fixture->path };
        Prog__LeaveLostDrives(&state, (P_ArrayPlace){ .header.count = 1, .v = &lost }, (P_ArrayPlace){0});
        Check(StrIsEqual(state.tab.directory.path, fixture->path));
        Prog__LeaveLostDrives(&state, (P_ArrayPlace){ .header.count = 1, .v = &lost }, (P_ArrayPlace){ .header.count = 1, .v = &empty });
        Check(state.panel.tabCount == 2 && state.panel.activeTab == 1 && TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
        Check(StrIsEqual(Prog_TabPath(&state, 0), Prog_ThisPC));
        Prog_RequestDirectory(&state, fixture->path, true, 0);
        Check(TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
    }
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
    // A tree unfolds a folder in place, its items right after it, named by their path from the folder shown; folded, they go again, and
    // another folder starts folded.
    {
        TestBrowsingCommand(&state, Prog_CommandKind_ToggleTreeView, 0);
        Check(TestWaitDirectory(&state) && state.tab.tree && state.tab.directory.tree);
        u64 before = state.tab.directory.count;
        Prog_TreeToggle(&state, S("Folder2"));
        Check(TestWaitDirectory(&state) && Prog_TreeIsOpen(&state, S("Folder2")) && state.tab.directory.count > before);
        u64 at = TestEntryIndex(&state, S("Folder2"));
        Check(at + 1 < state.tab.directory.count && StrIsEqual(Prog_EntryParent(state.tab.directory.entries[at + 1].file.name), S("Folder2")));
        Prog_TreeToggle(&state, S("Folder2"));
        Check(TestWaitDirectory(&state) && !Prog_TreeIsOpen(&state, S("Folder2")) && state.tab.directory.count == before);
        Prog_TreeToggle(&state, S("Folder2"));
        Check(TestWaitDirectory(&state) && state.tab.treeOpen.header.count == 1);
        Prog_RequestDirectory(&state, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2")), true, 0);
        Check(TestWaitDirectory(&state) && !state.tab.treeOpen.header.count);
        TestBrowsingCommand(&state, Prog_CommandKind_ToggleTreeView, 0);
        Prog_RequestDirectory(&state, fixture->path, true, 0);
        Check(TestWaitDirectory(&state) && !state.tab.tree && !state.tab.directory.tree);
    }
    // Open All In Tree unfolds a folder with every folder inside it, Close In Tree folds it keeping those unfolded for when it is unfolded again, and Close All In Tree folds them too.
    {
        Arena nestArena = {0};
        String made = {0};
        Check(!P_CreateItem(&nestArena, fixture->path, S("Nest"), true, &made).code);
        String nest = Prog_JoinPath(&nestArena, fixture->path, made);
        Check(!P_CreateItem(&nestArena, nest, S("Inner"), true, &made).code);
        String inner = Prog_JoinPath(&nestArena, nest, made);
        Check(!P_CreateItem(&nestArena, inner, S("Deep"), true, &made).code && !P_CreateItem(&nestArena, inner, S("leaf.txt"), false, &made).code);
        Prog_Reload(&state);
        Check(TestWaitDirectory(&state));
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_OpenAllInTree, 0);
        // The folders found inside are unfolded as the listing comes, and listed again with them.
        Prog_Reload(&state);
        Check(TestWaitDirectory(&state) && state.tab.tree && Prog_TreeIsOpen(&state, S("Nest")) && Prog_TreeIsOpen(&state, S("Nest/Inner")));
        Check(TestEntryIndex(&state, S("Nest/Inner/Deep")) != UINT64_MAX);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_CloseInTree, 0);
        Check(!Prog_TreeIsOpen(&state, S("Nest")) && Prog_TreeIsOpen(&state, S("Nest/Inner")) && TestEntryIndex(&state, S("Nest/Inner")) == UINT64_MAX);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_OpenInTree, 0);
        Check(TestEntryIndex(&state, S("Nest/Inner/Deep")) != UINT64_MAX);
        // Unfolding all again lists a folder unfolded already once.
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_CloseInTree, 0);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_OpenAllInTree, 0);
        Check(TestWaitDirectory(&state));
        u64 deep = 0;
        for (u64 i = 0; i < state.tab.directory.count; ++i) if (StrIsEqual(state.tab.directory.entries[i].file.name, S("Nest/Inner/Deep"))) ++deep;
        Check(deep == 1 && !state.tab.treeAll.header.count);
        // A file folds the folder it is in, and with everything, the folders inside that.
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest/Inner/leaf.txt")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_CloseInTree, 0);
        Check(!Prog_TreeIsOpen(&state, S("Nest/Inner")) && Prog_TreeIsOpen(&state, S("Nest")));
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Nest/Inner")), 0);
        TestBrowsingCommand(&state, Prog_CommandKind_CloseAllInTree, 0);
        Check(!state.tab.treeOpen.header.count);
        TestBrowsingCommand(&state, Prog_CommandKind_ToggleTreeView, 0);
        Check(!P_DeleteItems(&nestArena, &nest, 1, false, NULL).code);
        Prog_Reload(&state);
        Check(TestWaitDirectory(&state) && !state.tab.tree && TestEntryIndex(&state, S("Nest")) == UINT64_MAX);
        ArenaRelease(&nestArena);
    }
    // Grouped by type, the view runs group after group, each holding the items of its type; a folded group keeps its heading and count and
    // leaves its items out until it is shown again.
    {
        u64 all = state.tab.viewCount;
        TestBrowsingCommand(&state, Prog_CommandKind_GroupByType, 0);
        Check(state.tab.groupBy == Prog_GroupBy_Type && state.tab.groupCount >= 2 && state.tab.viewCount == all);
        u64 next = 0;
        b32 runs = true;
        for (u32 g = 0; g < state.tab.groupCount; ++g) {
            const Prog_ListGroup *group = &state.tab.groups[g];
            runs &= group->start == next && group->count == group->total && group->count;
            for (u64 p = group->start; p < group->start + group->count; ++p) runs &= StrIsEqual(state.tab.directory.entries[state.tab.view[p]].type, group->label);
            next += group->count;
        }
        Check(runs && next == all && state.tab.directory.entries[state.tab.view[0]].file.kind == P_FileKind_Directory);
        u64 folded = state.tab.groups[0].total;
        TestBrowsingCommand(&state, Prog_CommandKind_GroupToggle, 0);
        Check(!state.tab.groups[0].count && state.tab.groups[0].total == folded && state.tab.viewCount == all - folded && state.tab.groups[1].start == 0);
        Check(Prog_GroupAt(&state, 0) == 1);
        TestBrowsingCommand(&state, Prog_CommandKind_GroupToggle, 0);
        Check(state.tab.viewCount == all && state.tab.groups[0].count == folded);
        // By size the folders stand apart, first as they are in the list, and the small files are tiny.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupBySize, 0);
        u64 plain = TestEntryIndex(&state, S("plain.txt"));
        Check(state.tab.groupCount >= 2 && StrIsEqual(state.tab.groups[0].label, S("Folders")) && state.tab.groups[0].count == state.tab.viewFolders);
        Check(StrIsEqual(state.tab.groups[Prog_GroupAt(&state, Prog_ViewPosition(&state, plain))].label, S("Tiny (under 16 kB)")));
        // By date, what was made just now is today's, which comes first.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupByDateModified, 0);
        Check(Prog_GroupAt(&state, Prog_ViewPosition(&state, plain)) == 0 && StrIsEqual(state.tab.groups[0].label, S("Today")));
        // By name, by the first letter, the others last; by count the files stand apart from the folders, unknown until they are measured.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupByName, 0);
        Check(StrIsEqual(state.tab.groups[Prog_GroupAt(&state, Prog_ViewPosition(&state, plain))].label, S("I - P")));
        Check(StrIsEqual(state.tab.groups[Prog_GroupAt(&state, Prog_ViewPosition(&state, TestEntryIndex(&state, S("Folder2"))))].label, S("A - H")) && StrIsEqual(state.tab.groups[0].label, S("A - H")));
        TestBrowsingCommand(&state, Prog_CommandKind_GroupByItemCount, 0);
        Check(StrIsEqual(state.tab.groups[Prog_GroupAt(&state, Prog_ViewPosition(&state, plain))].label, S("Files")) && state.tab.viewCount == all);
        // Collapse All folds every group to its heading, and Expand All shows them again.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupCollapseAll, 0);
        Check(state.tab.groupCount >= 2 && !state.tab.viewCount && !state.tab.groups[state.tab.groupCount - 1].count && state.tab.groups[0].total);
        TestBrowsingCommand(&state, Prog_CommandKind_GroupExpandAll, 0);
        Check(state.tab.viewCount == all && !state.tab.groupsFolded.header.count);
        // In a grid two across, a line down from a group's last line goes to the next group's first, and up from there to the last item above
        // when that line is short.
        TestBrowsingCommand(&state, Prog_CommandKind_GroupBySize, 0);
        Check(state.tab.groups[0].count == 3 && state.tab.groups[1].count >= 2);
        Check(Prog_GroupedLineStep(&state, 1, 2, true) == 2 && Prog_GroupedLineStep(&state, 2, 2, true) == 3 && Prog_GroupedLineStep(&state, 4, 2, false) == 2);
        // The grouping and the sort shown are checked, and only they.
        Check(Prog_CommandChecked(&state, Prog_CommandKind_GroupBySize) && !Prog_CommandChecked(&state, Prog_CommandKind_GroupByType));
        Check(Prog_CommandChecked(&state, Prog_CommandKind_SortByName) == (state.tab.sort == Prog_Sort_Name) && !Prog_CommandChecked(&state, Prog_CommandKind_Refresh));
        TestBrowsingCommand(&state, Prog_CommandKind_GroupByNone, 0);
        Check(!state.tab.groupCount && state.tab.viewCount == all && Prog_CommandChecked(&state, Prog_CommandKind_GroupByNone));
    }
    // Go To opens in a window of its own where the platform has one, unless the settings keep it inside; its key opens and closes it alike.
    {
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
    }
    // The drive index walks everything below the drives, writing itself to the cache folder as it goes, and Go To finds folders and files by name.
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
    // The options write their lines into Settings.conf, over the commented-out defaults, and apply at once; each keeps the others.
    {
        Prog_SetOption(&state, Prog_Option_FontSize, 16);
        Prog_SetOption(&state, Prog_Option_Animations, 0);
        Prog_SetOption(&state, Prog_Option_InspectorLayout, Prog_InspectorLayout_Below);
        Prog_SetOption(&state, Prog_Option_PopupBlur, 500);
        // A slider being dragged shows its value without saving it, until it is let go.
        Prog_PreviewOption(&state, Prog_Option_FontSize, 18);
        Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 18);
        Prog_ReloadSettingsFile(&state);
        Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 16);
        Check(Prog_OptionValue(&state, Prog_Option_FontSize) == 16 && state.options.uiScale > 1.1f && state.options.animationsOff);
        Check(state.inspector.layout == Prog_InspectorLayout_Below && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 100);
        String settings = {0};
        Check(P_ReadFile(&driveArena, Prog_JoinPath(&driveArena, cache, S("Settings.conf")), &settings));
        ArrayStr lines = StrSplit(&driveArena, settings, '\n');
        u32 animations = 0, layouts = 0;
        for (u64 i = 0; i < lines.header.count; ++i) {
            animations += StrIsEqual(lines.v[i], S("animations = false")) ? 1 : 0;
            layouts += StrIsEqual(lines.v[i], S("inspector.layout = below")) ? 1 : 0;
        }
        Check(animations == 1 && layouts == 1);
        // The inspector's own layout buttons hold until the file changes the layout again.
        state.inspector.layout = Prog_InspectorLayout_Right;
        Prog_SetOption(&state, Prog_Option_Animations, 1);
        Check(state.inspector.layout == Prog_InspectorLayout_Right && !state.options.animationsOff && state.options.uiScale > 1.1f);
        // Without a config folder they hold for the run, each keeping the others too.
        {
            String folder = state.configDirectory;
            state.configDirectory = (String){0};
            Prog_SetOption(&state, Prog_Option_Animations, 0);
            Prog_SetOption(&state, Prog_Option_PopupBlur, 40);
            Check(state.options.animationsOff && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 40);
            // A reload, as the system's light and dark mode changing brings, keeps them.
            Prog_ReloadSettingsFile(&state);
            Check(state.options.animationsOff && Prog_OptionValue(&state, Prog_Option_PopupBlur) == 40);
            state.configDirectory = folder;
            Prog_ReloadSettingsFile(&state);
        }
        // The Settings screen, in place of the panels, finds options by their words and goes to them: their tab shows, scrolled to them,
        // which are lit for a moment.
        TestBrowsingCommand(&state, Prog_CommandKind_OpenOptions, 0);
        Check(state.settings.open && !state.palette.open);
        Prog_EditReplace(&state.settings.search, (const u8 *)"anim", 4);
        u32 found[6];
        Check(Prog_SettingsFind(&state, found, CArrayCount(found)) >= 1 && found[0] == Prog_Option_Animations);
        TestBrowsingCommand(&state, Prog_CommandKind_SettingsGo, found[0]);
        Check(state.settings.tab == Prog_SettingsTab_Appearance && state.settings.jump == Prog_Option_Animations + 1 && state.settings.marked == Prog_Option_Animations + 1);
        // Commands are found too, on Shortcuts, after the settings.
        state.settings.search = (Prog_TextEdit){0};
        Prog_EditReplace(&state.settings.search, (const u8 *)"Command Palette", 15);
        u32 shown = Prog_SettingsFind(&state, found, CArrayCount(found));
        b32 command = false;
        for (u32 i = 0; i < shown; ++i) command |= found[i] == Prog_SettingsRow_Command + Prog_CommandKind_CommandPalette;
        Check(command && Prog_SettingsRowTab(Prog_SettingsRow_Command + Prog_CommandKind_CommandPalette, NULL) == Prog_SettingsTab_Shortcuts);
        // In another language they are found by their English words too, and by what was typed with the other keyboard layout on.
        Prog_SetOptionText(&state, Prog_Option_Language, S("Русский"));
        Check(StrIsEqual(Prog_Tr(Prog_Options[Prog_Option_SidebarTree].label), S("Дерево папок на боковой панели")));
        const char *typings[] = { "Sidebar Folder Tree", "Lhtdj gfgjr yf ,jrjdjq gfytkb", "дерево" };
        for (u32 t = 0; t < CArrayCount(typings); ++t) {
            state.settings.search = (Prog_TextEdit){0};
            Prog_EditReplace(&state.settings.search, (const u8 *)typings[t], (u32)StrFromCStr(typings[t]).length);
            u32 count = Prog_SettingsFind(&state, found, CArrayCount(found));
            b32 hit = false;
            for (u32 i = 0; i < count; ++i) hit |= found[i] == Prog_Option_SidebarTree;
            Check(hit);
        }
        Check(StrIsEqual(Prog_OtherLayout(&state.frameArena, S("Ыфму")), S("Save")) && !Prog_OtherLayout(&state.frameArena, S("1 2")).length);
        Prog_SetOptionText(&state, Prog_Option_Language, S("English"));
        // The System card follows the system's light and dark mode, which is having no theme line; a theme's card keeps that theme, and
        // System again leaves it. While following, theme.dark is the dark one.
        Prog_SetOption(&state, Prog_Option_ColorScheme, 3);
        Check(!state.options.systemScheme && Prog_ShownScheme(&state, NULL) == 3);
        Prog_SetOption(&state, Prog_Option_SystemScheme, 1);
        Check(state.options.systemScheme);
        Prog_SetOptionText(&state, Prog_Option_DarkScheme, S("nord"));
        Check(state.options.systemScheme && Prog_OptionValue(&state, Prog_Option_DarkScheme) == 3);
        Prog_SetOption(&state, Prog_Option_SystemScheme, 0);
        Check(!state.options.systemScheme);
        Prog_SetOption(&state, Prog_Option_SystemScheme, 1);
        Check(state.options.systemScheme);
        // Typing goes into the search box, and Escape clears it, then leaves it, then closes the screen.
        state.settings.search = (Prog_TextEdit){0};
        PlatformEvent typing[] = { { .kind = PlatformEventKind_Text, .codepoint = 'x' } };
        TestRenameInput(&state, typing, CArrayCount(typing));
        Check(state.settings.typing && state.settings.search.length == 1);
        for (u32 i = 0; i < 3; ++i) {
            PlatformEvent escape[] = { { .kind = PlatformEventKind_KeyDown, .key = Key_Escape } };
            TestRenameInput(&state, escape, CArrayCount(escape));
            Check(i == 0 ? state.settings.typing && !state.settings.search.length : i == 1 ? state.settings.open && !state.settings.typing : !state.settings.open);
        }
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
        Prog_ApplySettings(&state, S(""));
    }
    state.configDirectory = state.cacheDirectory = (String){0};
    state.sidebar.drives = (P_ArrayPlace){0};
    Prog_Release(&state);
    Check(!P_DeleteItems(&driveArena, &cache, 1, false, NULL).code);
    ArenaRelease(&driveArena);
}

// Splitting makes a second panel with its own listing; a command from a panel's UI makes it active, and closing a panel's only tab closes the panel.
function void TestPanels(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    // A build machine's disk can report as spinning, where folders go unmeasured by default.
    state.options.folderSizesSpinning = true;
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    Check(TestWaitDirectory(&state));
    // A split opens where a new tab would: This PC by default, and here the folder shown.
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    Check(state.panelCount == 2 && TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, Prog_ThisPC));
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panelCount == 1 && TestWaitDirectory(&state) && StrIsEqual(state.tab.directory.path, fixture->path));
    state.options.newTab = Prog_NewTab_Current;
    u64 first = state.panels[0].id;
    // It starts in Details by name, as a new tab does, whatever the panel it splits shows.
    u32 splitZoom = state.tab.zoom;
    state.tab.zoom = Prog_ZoomIcons, state.tab.sort = Prog_Sort_Size;
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    Check(state.panelCount == 2 && state.activePanel == 1 && state.currentPanel == 1 && StrIsEqual(state.tab.directory.path, fixture->path));
    Check(TestWaitDirectory(&state) && state.tab.zoom == 0 && state.tab.sort == Prog_Sort_Name && state.panels[0].tab.zoom == Prog_ZoomIcons);
    state.panels[0].tab.zoom = splitZoom, state.panels[0].tab.sort = Prog_Sort_Name;
    Check(state.splits[0].kind == Prog_SplitKind_Horizontal && Prog__FirstPanelOf(&state, 0) == first);
    u64 empty = TestEntryIndex(&state, S("Empty"));
    Check(empty != UINT64_MAX);
    Prog_OpenRow(&state, empty);
    Check(TestWaitDirectory(&state) && TestEndsWith(state.tab.directory.path, S("/Empty")));
    // The first panel kept its folder.
    ArenaClear(&state.frameArena);
    Prog_Command *select = Prog_QueueCommand(&state, Prog_CommandKind_ScrollSelectFirst, 0, 0, 0);
    select->panel = first;
    Prog_ProcessCommands(&state);
    Check(state.activePanel == 0 && StrIsEqual(state.tab.directory.path, fixture->path) && state.tab.hasFocus);
    // With hover.focus on, the panel the pointer moves over takes the keyboard; one Tab switched to keeps it while the pointer rests, until it moves again.
    Prog_ApplySettings(&state, S("hover.focus = on"));
    TestPanelsFrame(&state, true, 1100, 400, 1);
    Check(state.activePanel == 1);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectNext, 0);
    Check(state.activePanel == 0);
    TestPanelsFrame(&state, false, 0, 0, 2);
    TestPanelsFrame(&state, true, 1100, 400, 3);
    Check(state.activePanel == 0);
    TestPanelsFrame(&state, true, 1101, 400, 4);
    Check(state.activePanel == 1);
    // By default only clicks switch panels.
    Prog_ApplySettings(&state, S(""));
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectNext, 0);
    TestPanelsFrame(&state, true, 1102, 400, 5);
    Check(state.activePanel == 0 && state.options.clickToFocus);
    // Each panel's tabs have inspectors of their own: the first panel's stays open as the keyboard goes to the second, which opens its own.
    TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectNext, 0);
    Check(state.activePanel == 1 && !state.preview.shown && state.panels[0].preview.shown);
    TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
    Check(state.preview.shown && state.panels[0].preview.shown);
    // A press in the first panel's inspector gives it the keyboard.
    {
        state.panels[0].inspectorRect = (R_Rect){ 500, 100, 900, 700 };
        PlatformEvent press[] = { { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = 600, .y = 300 } };
        ArenaClear(&state.frameArena);
        Prog_HandleInput(&state, TestUIEvents(press, CArrayCount(press)));
        Prog_ProcessCommands(&state);
        state.panels[0].inspectorRect = (R_Rect){0};
        Check(state.activePanel == 0);
        TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectNext, 0);
        Check(state.activePanel == 1);
    }
    TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectNext, 0);
    Check(state.activePanel == 0 && state.preview.shown);
    // A new tab opens with its inspector closed, which leaves the other tab's open.
    TestBrowsingCommand(&state, Prog_CommandKind_TabNew, 0);
    Check(state.panel.activeTab == 1 && !state.preview.shown);
    Prog_SelectTab(&state, 0);
    Check(state.preview.shown && !state.panel.tabs[1].preview.shown);
    Prog_CloseTab(&state, 1);
    TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
    Check(!state.preview.shown && state.panel.tabCount == 1);
    // The inspector lists the folder in focus in a panel of its own, which no split holds and the session leaves out.
    // A click in it gives it the keyboard; hiding the inspector closes it and gives the keyboard back.
    {
        state.preview.shown = true;
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Folder2")), 0);
        Prog_ProcessCommands(&state);
        u64 owner = state.panels[state.activePanel].id;
        u32 inner = Prog_InspectorPanel(&state, owner, false);
        Check(inner != UINT32_MAX && state.preview.folder);
        u64 start = PlatformNowMicroseconds();
        while (inner != UINT32_MAX && state.panels[inner].panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
            P__TestPause();
            Prog_Tick(&state);
        }
        Check(inner != UINT32_MAX && state.panels[inner].tab.directory.count == 1 && TestEndsWith(state.panels[inner].tab.directory.path, S("/Folder2")));
        if (inner != UINT32_MAX) {
            // Its contents size is its zoom.
            TestBrowsingCommand(&state, Prog_CommandKind_InspectorIncreaseContentsSize, 0);
            Check(state.panels[inner].tab.zoom == Prog_ZoomList && state.tab.zoom == 0);
            TestBrowsingCommand(&state, Prog_CommandKind_InspectorDecreaseContentsSize, 0);
            Check(state.panels[inner].tab.zoom == 0);
            ArenaClear(&state.frameArena);
            Prog_QueueCommand(&state, Prog_CommandKind_ScrollSelectFirst, 0, 0, 0)->panel = state.panels[inner].id;
            Prog_ProcessCommands(&state);
            // The inspector is still its owner's tab's.
            const Prog_Panel *owning = &state.panels[Prog_PanelIndex(&state, owner)];
            Check(state.activePanel == inner && state.tab.hasFocus && StrIsEqual(owning->preview.path, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2"))));
            String session = Prog_SessionText(&state.frameArena, &state);
            u32 panels = 0;
            for (u64 i = 0; i + 6 <= session.length; ++i) panels += StrIsEqual(StrFromTo(session, i, (i64)i + 6), S("panel ")) ? 1 : 0;
            Check(panels == state.panelCount - 1);
        }
        // Hidden from inside its list, it is its owner's that closes.
        TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
        Prog_ProcessCommands(&state);
        Check(Prog_InspectorPanel(&state, owner, false) == UINT32_MAX && state.panels[state.activePanel].id == owner && !state.preview.shown);
        // Shown again on the same folder, it lists it again.
        TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
        Prog_ProcessCommands(&state);
        inner = Prog_InspectorPanel(&state, owner, false);
        start = PlatformNowMicroseconds();
        while (inner != UINT32_MAX && state.panels[inner].panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
            P__TestPause();
            Prog_Tick(&state);
        }
        Check(state.preview.shown && inner != UINT32_MAX && TestEndsWith(state.panels[inner].tab.directory.path, S("/Folder2")));
    }
    // A name to select waits for its own panel's next listing, which an inspector's folder list listed first leaves alone.
    {
        state.preview.shown = true;
        Prog_SelectRow(&state, TestEntryIndex(&state, S("plain.txt")), 0);
        Prog_ProcessCommands(&state);
        Prog_SelectRow(&state, TestEntryIndex(&state, S("Folder2")), 0);
        Prog_ProcessCommands(&state);
        u32 inner = Prog_InspectorPanel(&state, state.panels[state.activePanel].id, false);
        Check(Prog_SelectNext(&state, S("plain.txt")) && inner != UINT32_MAX);
        u64 start = PlatformNowMicroseconds();
        while (inner != UINT32_MAX && state.panels[inner].panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
            P__TestPause();
            Prog_Tick(&state);
        }
        Check(state.browser.selectLength == 9);
        Prog_Reload(&state);
        start = PlatformNowMicroseconds();
        while (state.panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
            P__TestPause();
            Prog_Tick(&state);
        }
        Check(!state.browser.selectLength && state.tab.hasFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("plain.txt")));
        TestBrowsingCommand(&state, Prog_CommandKind_TogglePreview, 0);
        Prog_ProcessCommands(&state);
        // An item shown in its folder scrolls into sight, though the tab would start scrolled where a session left it.
        state.panel.pickScrollSet = true;
        state.panel.revealFocus = false;
        Prog_ShowInFolder(&state, Prog_JoinPath(&state.frameArena, fixture->path, S("Folder2")), false);
        Check(TestWaitDirectory(&state) && state.panel.revealFocus && StrIsEqual(state.tab.directory.entries[state.tab.focusedRow].file.name, S("Folder2")));
        // With no room for another tab, showing an item in one says so and leaves the shown tab as it was.
        Arena full = {0};
        u32 tabs = state.panel.tabCount, active = state.panel.activeTab;
        while (state.panel.tabCount < Prog_MaxTabs) Check(Prog_OpenTab(&state, fixture->path, state.panel.tabCount, false));
        String shown = StrCopy(&full, state.tab.directory.path);
        u32 notices = state.notices.count;
        Check(!Prog_ShowInFolder(&state, Prog_JoinPath(&full, fixture->path, S("Folder2/inside.txt")), true));
        Check(state.panel.tabCount == Prog_MaxTabs && StrIsEqual(state.tab.directory.path, shown) && !state.browser.selectLength && state.notices.count == notices + 1);
        Check(StrIsEqual(StrMake((const char *)state.notices.v[state.notices.count - 1].title, state.notices.v[state.notices.count - 1].titleLength), S("No room for another tab")));
        while (state.panel.tabCount > tabs) {
            Prog_SelectTab(&state, state.panel.tabCount - 1);
            TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
        }
        Prog_SelectTab(&state, active);
        Check(TestWaitDirectory(&state) && state.panel.tabCount == tabs);
        ArenaRelease(&full);
    }
    // The palette lists its groups, opens one from its title, finds commands across them by their label and description, and runs the highlighted one.
    {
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
    }
    // Folders measured once have their totals at once when shown again, while they are measured anew.
    {
        u64 start = PlatformNowMicroseconds();
        while ((state.panel.measureJob || !state.browser.sizes.header.count) && PlatformNowMicroseconds() - start < Millions(5)) {
            Prog_Tick(&state);
            P__TestPause();
        }
        Check(state.browser.sizes.header.count > 0);
        u64 empty = TestEntryIndex(&state, S("Empty"));
        Prog_OpenRow(&state, empty);
        Check(TestWaitDirectory(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_Back, 0);
        u64 folder = TestEntryIndex(&state, S("Folder2"));
        Check(folder != UINT64_MAX && state.tab.directory.entries[folder].measured);
        start = PlatformNowMicroseconds();
        while (state.panel.measureJob && PlatformNowMicroseconds() - start < Millions(5)) {
            Prog_Tick(&state);
            P__TestPause();
        }
        Check(!state.tab.directory.entries[TestEntryIndex(&state, S("Folder2"))].remeasure);
    }
    // The keyboard moves to the panel beside the active one in the last layout.
    state.panel.rect = (R_Rect){ 0, 0, 500, 800 };
    state.panels[1].panel.rect = (R_Rect){ 501, 0, 1000, 800 };
    TestBrowsingCommand(&state, Prog_CommandKind_PanelRight, 0);
    Check(state.activePanel == 1 && TestEndsWith(state.tab.directory.path, S("/Empty")));
    TestBrowsingCommand(&state, Prog_CommandKind_PanelUp, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelLeft, 0);
    Check(state.activePanel == 0 && StrIsEqual(state.tab.directory.path, fixture->path));
    TestBrowsingCommand(&state, Prog_CommandKind_SplitBottom, 0);
    Check(state.panelCount == 3 && state.activePanel == 2 && state.splits[0].kind == Prog_SplitKind_Horizontal);
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panelCount == 2 && state.splits[0].kind == Prog_SplitKind_Horizontal && StrIsEqual(state.tab.directory.path, fixture->path));
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panelCount == 1 && state.splits[0].kind == Prog_SplitKind_Panel && TestEndsWith(state.tab.directory.path, S("/Empty")));
    // The last panel's last tab closes the window.
    u32 closes = TestWindowCalls[2];
    TestBrowsingCommand(&state, Prog_CommandKind_TabClose, 0);
    Check(state.panelCount == 1 && state.panel.tabCount == 1 && TestWindowCalls[2] == closes + 1);
    // Folders a later run hands over open in new tabs after the shown one, the last of them shown; none only brings the window forward.
    {
        String handed = StrFormat(&state.frameArena, "%S\n%S/Empty\n", fixture->path, fixture->path);
        Prog_OpenPaths(&state, handed);
        Check(state.panel.tabCount == 3 && state.panel.activeTab == 2 && TestEndsWith(Prog_TabPath(&state, 2), S("/Empty")) && StrIsEqual(Prog_TabPath(&state, 1), fixture->path));
        Prog_OpenPaths(&state, S(""));
        Check(state.panel.tabCount == 3);
        Prog_SelectTab(&state, 0);
        TestBrowsingCommand(&state, Prog_CommandKind_TabCloseOthers, 0);
        Check(state.panel.tabCount == 1 && TestWaitDirectory(&state));
    }
    // Dragged tabs: within their strip they change place, into another panel they move there, and beside a panel they make a new one; Ctrl copies.
    u64 alone = state.panels[0].id;
    Prog_OpenTab(&state, fixture->path, 1, false);
    Check(state.panel.tabCount == 2);
    Prog_DropTab(&state, (Prog_TabDropTarget){ .kind = Prog_TabDrop_Strip, .panel = alone, .slot = 2, .fromPanel = alone, .fromSlot = 0 });
    Check(state.panel.tabCount == 2 && StrIsEqual(Prog_TabPath(&state, 0), fixture->path) && TestEndsWith(Prog_TabPath(&state, 1), S("/Empty")));
    // The moved tab keeps its zoom, from its own fields or the panel's while it is shown.
    if (state.panel.activeTab == 1) state.tab.zoom = Prog_ZoomIcons;
    else state.panel.tabs[1].tab.zoom = Prog_ZoomIcons;
    Prog_DropTab(&state, (Prog_TabDropTarget){ .kind = Prog_TabDrop_Right, .panel = alone, .fromPanel = alone, .fromSlot = 1 });
    Check(TestWaitDirectory(&state) && state.panelCount == 2 && state.activePanel == 1 && TestEndsWith(state.tab.directory.path, S("/Empty")));
    Check(state.tab.zoom == Prog_ZoomIcons);
    state.tab.zoom = 0;
    Check(state.panels[0].panel.tabCount == 1);
    // The moved tab keeps its history, so Back still leads where it came from.
    Check(state.tab.history.header.count == 2 && state.tab.historyAt == 1 && StrIsEqual(state.tab.history.v[0], fixture->path));
    u64 right = state.panels[1].id;
    Prog_DropTab(&state, (Prog_TabDropTarget){ .kind = Prog_TabDrop_Into, .panel = right, .fromPanel = alone, .fromSlot = 0, .copy = true });
    Check(TestWaitDirectory(&state) && state.panelCount == 2 && state.activePanel == 1 && state.panel.tabCount == 2 && state.panels[0].panel.tabCount == 1);
    // The session records the layout and tabs, and a fresh state rebuilds them; broken text changes nothing.
    {
        Arena sessionArena = {0};
        // With a panel's columns, its folders after its files and its inspector's own view, which come back too.
        state.tab.columnSet = Prog_PanelColumns(&state);
        state.tab.columnSet.kinds[state.tab.columnSet.count++] = Prog_ColumnKind_Created;
        state.tab.folderSort = Prog_FolderSort_Last;
        state.panel.inspectorView = (Prog_ViewSettings){ .zoom = Prog_ZoomColumns, .sort = Prog_Sort_Size, .descending = true, .columns = { .count = 2, .kinds = { Prog_ColumnKind_Name, Prog_ColumnKind_Size } } };
        // And its tabs' filters, which their first listings keep.
        MemCopy(state.tab.filter.text, "al pha", 6);
        state.tab.filter.length = 6;
        state.tab.hideFiles = true;
        // And the sidebar's width, dragged past its widest, which it is held to.
        Prog_QueueCommand(&state, Prog_CommandKind_ResizeSidebar, 0, 0, 0)->target = 900000;
        // And its Miller columns.
        Prog_QueueCommand(&state, Prog_CommandKind_ToggleMillerColumns, 0, 0, 0);
        Prog_ProcessCommands(&state);
        Check(state.sidebar.width == Prog_SidebarMax && state.panel.miller);
        // And a tab's tree, with its unfolded folders.
        state.tab.tree = true;
        state.tab.groupBy = Prog_GroupBy_Size;
        String unfolded[] = { S("Folder2"), S("Folder2/a b") };
        Prog_SetList(&state.tab.treeArena, &state.tab.treeOpen, unfolded, CArrayCount(unfolded));
        // And the inspector, open in the shown tab and not in the other.
        state.preview.shown = true;
        // A last tab closed above would have taken the window, which a test goes on past.
        state.browser.closedLastTab = false;
        String text = Prog_SessionText(&sessionArena, &state);
        Prog_State restored = {0};
        Check(Prog_Init(&restored, fixture->path, NULL, NULL));
        Check(!Prog_RestoreSession(&restored, S("session 1\nsplit 0 2 5 6 0 0\n")) && restored.panelCount == 1);
        Check(Prog_RestoreSession(&restored, text) && TestWaitDirectory(&restored));
        Check(restored.panelCount == state.panelCount && restored.activePanel == state.activePanel && restored.splits[0].kind == state.splits[0].kind);
        Check(restored.sidebar.width == Prog_SidebarMax);
        Check(StrIsEqual(Prog_SessionText(&sessionArena, &restored), text));
        Check(StrIsEqual(Prog_EditText(&restored.tab.filter), S("al pha")) && restored.tab.hideFiles && !restored.tab.filterSticky);
        Check(restored.tab.columnSet.count == 6 && restored.tab.folderSort == Prog_FolderSort_Last && restored.panel.inspectorView.zoom == Prog_ZoomColumns && restored.panel.inspectorView.columns.count == 2);
        Check(restored.panel.miller && restored.tab.tree && restored.tab.treeOpen.header.count == 2 && StrIsEqual(restored.tab.treeOpen.v[1], S("Folder2/a b")));
        Check(restored.tab.groupBy == Prog_GroupBy_Size);
        Check(restored.preview.shown && !restored.panel.tabs[restored.panel.activeTab ? 0 : 1].preview.shown);
        // A layout keeps the same, and puts a window that has other tabs back the way it was; a deleted one no longer applies.
        Prog_SetLayout(&restored, S("Two"), Prog_LayoutText(&sessionArena, &state), false);
        Prog_OpenTab(&restored, fixture->path, restored.panel.tabCount, true);
        // What is selected in the shown tab goes with its rows.
        Check(TestWaitDirectory(&restored) && restored.tab.directory.count);
        Prog_SelectRow(&restored, 0, 0);
        Check(restored.tab.hasFocus && restored.tab.selectedCount == 1);
        Check(restored.browser.layoutNames.header.count == 1 && Prog_ApplyLayout(&restored, S("two")) && TestWaitDirectory(&restored) && restored.panelCount == state.panelCount);
        Check(StrIsEqual(Prog_SessionText(&sessionArena, &restored), text));
        Prog_SetLayout(&restored, S("TWO"), (String){0}, true);
        Check(!restored.browser.layoutNames.header.count && !Prog_ApplyLayout(&restored, S("Two")));
        Prog_Release(&restored);
        ArenaRelease(&sessionArena);
        state.panel.miller = false;
    }
    // Moving a panel's only tab away closes that panel.
    Prog_DropTab(&state, (Prog_TabDropTarget){ .kind = Prog_TabDrop_Strip, .panel = right, .slot = 0, .fromPanel = alone, .fromSlot = 0 });
    Check(TestWaitDirectory(&state) && state.panelCount == 1 && state.panel.tabCount == 3 && StrIsEqual(Prog_TabPath(&state, 0), fixture->path));
    Prog_Release(&state);
}

// Evening panels: three split off one after another to the right share the row evenly, and a column split inside one keeps its own share
// until all panels are evened. Swapping trades the active panel's split's sides at their sizes, and resetting the layout leaves the
// active panel alone, the others' tabs reopenable.
function void TestEvenPanels(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Check(TestWaitDirectory(&state));
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_SplitBottom, 0);
    Check(state.panelCount == 4 && state.splits[0].kind == Prog_SplitKind_Horizontal);
    state.splits[0].ratio = 0.7f;
    TestBrowsingCommand(&state, Prog_CommandKind_PanelEvenSiblings, 0);
    // The active panel is in the column, which is evened alone.
    u32 row = state.splits[0].second, column = Prog_SplitParent(&state, Prog_SplitOf(&state, state.panels[state.activePanel].id));
    Check(state.splits[0].ratio == 0.7f && state.splits[column].kind == Prog_SplitKind_Vertical && state.splits[column].ratio == 0.5f);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectPrev, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSelectPrev, 0);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelEvenSiblings, 0);
    Check(fabsf(state.splits[0].ratio - 1.0f / 3.0f) < 1e-5f && state.splits[row].kind == Prog_SplitKind_Horizontal && state.splits[row].ratio == 0.5f);
    state.splits[0].ratio = state.splits[column].ratio = 0.8f;
    TestBrowsingCommand(&state, Prog_CommandKind_PanelEvenAll, 0);
    Check(fabsf(state.splits[0].ratio - 1.0f / 3.0f) < 1e-5f && state.splits[column].ratio == 0.5f);
    // The current panel's share of its split grows a step and shrinks back, and the sidebar widens a step.
    u32 leaf = Prog_SplitOf(&state, state.panels[state.activePanel].id), parent = Prog_SplitParent(&state, leaf);
    f32 share = state.splits[parent].ratio > 0 ? state.splits[parent].ratio : 0.5f;
    TestBrowsingCommand(&state, Prog_CommandKind_PanelIncreaseViewport, 0);
    Check(fabsf((state.splits[parent].first == leaf ? state.splits[parent].ratio - share : share - state.splits[parent].ratio) - 0.05f) < 1e-5f);
    TestBrowsingCommand(&state, Prog_CommandKind_PanelDecreaseViewport, 0);
    Check(fabsf(state.splits[parent].ratio - share) < 1e-5f);
    TestBrowsingCommand(&state, Prog_CommandKind_QuickAccessIncreaseViewport, 0);
    Check(fabsf(state.sidebar.width - (Prog_SidebarDefault + 24)) < 1e-4f);
    // The second panel is active, first in the row it shares with the column.
    u64 active = state.panels[state.activePanel].id;
    Check(state.splits[state.splits[row].first].panel == active && state.splits[row].second == column);
    state.splits[row].ratio = 0.3f;
    TestBrowsingCommand(&state, Prog_CommandKind_PanelSwap, 0);
    Check(state.splits[row].first == column && state.splits[state.splits[row].second].panel == active && fabsf(state.splits[row].ratio - 0.7f) < 1e-5f);
    Check(state.panels[state.activePanel].id == active && fabsf(state.splits[0].ratio - 1.0f / 3.0f) < 1e-5f);
    u64 closed = state.browser.closedTabs.header.count;
    TestBrowsingCommand(&state, Prog_CommandKind_PanelResetLayout, 0);
    Check(state.panelCount == 1 && state.panels[0].id == active && state.splits[0].kind == Prog_SplitKind_Panel && state.browser.closedTabs.header.count == closed + 3);
    Check(!Prog_CommandAvailable(&state, Prog_CommandKind_PanelResetLayout) && !Prog_CommandAvailable(&state, Prog_CommandKind_PanelSwap));
    Prog_Release(&state);
}

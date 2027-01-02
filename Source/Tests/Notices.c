// Program/Notices/ and Program/Core/Notify.c: the notices at the window's foot.

function b32 TestNoticeIs(const Prog_Notice *notice, String title) { return StrIsEqual(StrMake((const char *)notice->title, notice->titleLength), title); }

// The same notice again counts up and comes to the front; a sixth pushes out the oldest that would go by itself, and the oldest where they all stay.
function void TestNotices(void)
{
    Prog_State noticed = {0};
    Prog_Notify(&noticed, Prog_NoticeKind_Error, S("copy.failed"), S("Copy failed"), S("Access is denied."));
    Prog_Notify(&noticed, Prog_NoticeKind_Info, S("undo.nothing"), S("Nothing to undo"), (String){0});
    Prog_Notify(&noticed, Prog_NoticeKind_Error, S("copy.failed"), S("Copy failed"), S("Access is denied."));
    Check(noticed.notices.count == 2 && noticed.notices.v[1].count == 2 && noticed.notices.v[1].kind == Prog_NoticeKind_Error && noticed.notices.v[0].count == 1);
    for (u32 i = 0; i < 4; ++i) Prog_Notify(&noticed, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), StrFormat(&noticed.frameArena, "%u", i));
    Check(noticed.notices.count == Prog_MaxNotices && TestNoticeIs(&noticed.notices.v[0], S("Copy failed")) && noticed.notices.v[1].kind == Prog_NoticeKind_Warning);
    for (u32 i = 0; i < 4; ++i) Prog_Notify(&noticed, Prog_NoticeKind_Error, S("test.failed"), S("Failed"), StrFormat(&noticed.frameArena, "%u", i));
    Check(noticed.notices.count == Prog_MaxNotices && TestNoticeIs(&noticed.notices.v[0], S("Copy failed")));
    Prog_Notify(&noticed, Prog_NoticeKind_Error, S("test.failed"), S("Failed"), S("4"));
    Check(noticed.notices.count == Prog_MaxNotices && TestNoticeIs(&noticed.notices.v[0], S("Failed")));
    // The one that stays until it is used or closed: an error, one with a button and one made to.
    Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Error, .read = UINT64_C(1) << 40 }) == UINT64_MAX);
    Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Info, .stays = true, .read = UINT64_C(1) << 40 }) == UINT64_MAX);
    Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Info, .action = Prog_CommandKind_UpdateInstall, .read = UINT64_C(1) << 40 }) == UINT64_MAX);
    Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Done }) == Millions(6) && Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Warning }) == Millions(10));
    Check(Prog_NoticeLeft(&(Prog_Notice){ .kind = Prog_NoticeKind_Info, .read = UINT64_C(1) << 40 }) == 0);
    // Set to errors only, a warning does not show; set to none, nothing does.
    Prog_State quiet = {0};
    Prog_ApplySettings(&quiet, S("notices = errors\n"));
    Prog_Notify(&quiet, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), (String){0});
    Prog_Notify(&quiet, Prog_NoticeKind_Error, S("test.failed"), S("Failed"), (String){0});
    Check(quiet.notices.count == 1 && quiet.notices.v[0].kind == Prog_NoticeKind_Error && Prog_OptionValue(&quiet, Prog_Option_Notices) == Prog_NoticeLevel_Errors);
    Check(quiet.options.noticesInSidebar && Prog_OptionValue(&quiet, Prog_Option_NoticesPlace) == Prog_NoticePlace_Center);
    Prog_ApplySettings(&quiet, S("notices = warnings\nnotices.place = right\n"));
    Prog_Notify(&quiet, Prog_NoticeKind_Done, S("test.done"), S("Done"), (String){0});
    Prog_Notify(&quiet, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), (String){0});
    Check(quiet.notices.count == 2 && quiet.notices.v[1].kind == Prog_NoticeKind_Warning && quiet.options.noticePlace == Prog_NoticePlace_Right);
    Prog_ApplySettings(&quiet, S("notices = off\nnotices.sidebar = false\n"));
    Check(!quiet.options.noticesInSidebar && Prog_OptionValue(&quiet, Prog_Option_NoticesInSidebar) == 0);
    Prog_Notify(&quiet, Prog_NoticeKind_Error, S("test.failed"), S("Failed again"), (String){0});
    Check(quiet.notices.count == 2);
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

// The time a notice has left runs while it can be read: not under the pointer, which opens the stack once it moves, nor while another program has the
// keyboard. Between what changes, no frame is asked for before the next one's time is up. The world's clock is the test's.
function void TestNoticeTime(void)
{
    b32 world = TestWorldOn;
    u64 clock = atomic_load(&TestWorldClock);
    TestWorldOn = true;
    atomic_store(&TestWorldClock, Millions(50));
    Prog_State state = {0};
    Prog_NoticesState *notices = &state.notices;
    Prog_Notify(&state, Prog_NoticeKind_Info, S("test.info"), S("Read"), (String){0});
    Prog_Notify(&state, Prog_NoticeKind_Warning, S("test.warned"), S("Warned"), (String){0});
    atomic_fetch_add(&TestWorldClock, Millions(4));
    Check(!Prog_NoticesSettle(&state) && Prog_NoticeLeft(&notices->v[0]) == Millions(2) && Prog_NoticeLeft(&notices->v[1]) == Millions(6));
    Prog_NoticesFocus(&state, false);
    atomic_fetch_add(&TestWorldClock, Millions(100));
    Check(!Prog_NoticesSettle(&state) && Prog_NoticeLeft(&notices->v[0]) == Millions(2));
    Prog_NoticesFocus(&state, true);
    notices->pointed = true;
    atomic_fetch_add(&TestWorldClock, Millions(100));
    Check(!Prog_NoticesSettle(&state) && Prog_NoticeLeft(&notices->v[0]) == Millions(2));
    notices->pointed = false;
    atomic_fetch_add(&TestWorldClock, Millions(2));
    Check(Prog_NoticesSettle(&state) && notices->count == 1 && notices->v[0].kind == Prog_NoticeKind_Warning && !notices->goingCount);
    // Animated, one that goes shows a moment longer, where it was.
    state.ui.animate = true;
    Prog_OnNoticeDismiss(&state, &(Prog_Command){0});
    Check(!notices->count && notices->goingCount == 1);
    atomic_fetch_add(&TestWorldClock, Prog_Microseconds(Prog_Motion_NoticeGo) - 1);
    Check(!Prog_NoticesSettle(&state) && notices->goingCount == 1);
    atomic_fetch_add(&TestWorldClock, 1);
    Check(Prog_NoticesSettle(&state) && !notices->goingCount);
    ArenaRelease(&state.frameArena);
    atomic_store(&TestWorldClock, clock);
    TestWorldOn = world;
}

// A block of the window by its name, or NULL.
function UI_Block *TestNoticeBlock(Prog_State *state, String name) { return UI_Find(UI_KeyFromStr(0, name)); }

// A notice's copy button puts its title and message on the clipboard, one with a button of its own, as the update's, too.
function void TestNoticeCopy(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized || !TestWaitDirectory(&state)) return;
    u64 now = 1;
    f32 middle = 0;
    for (u32 withAction = 0; withAction < 2; ++withAction) {
        state.notices.count = 0;
        TestWindowFrame(&state, NULL, 0, now++);
        Check(!state.notices.pointed);
        if (withAction) Prog_NotifyAction(&state, Prog_NoticeKind_Info, S("test.action"), S("Lantern 9.9.9 is out"), S("Whats new"), Prog_CommandKind_UpdateInstall, S("Update"));
        else Prog_Notify(&state, Prog_NoticeKind_Error, S("test.copy"), S("Couldn't do it"), S("The reason why"));
        for (u32 i = 0; i < 4; ++i) TestWindowFrame(&state, NULL, 0, now++);
        Check(state.notices.count == 1);
        if (!state.notices.count) continue;
        // At the window's foot, in the middle of the panels, with no frame wanted for one that stays.
        const UI_Block *card = TestNoticeBlock(&state, StrFormat(&state.frameArena, "Toast/%" PRIu64, state.notices.v[0].id)), *stack = TestNoticeBlock(&state, S("Toasts"));
        Check(card && stack && card->rect.y1 == stack->rect.y1 && card->rect.y1 == 800 - 16 && !state.ui.wakeAt);
        if (!card) continue;
        middle = (card->rect.x0 + card->rect.x1) * 0.5f;
        // Copying and muting show once the pointer is on it.
        String name = StrFormat(&state.frameArena, "ToastCopy/%" PRIu64, state.notices.v[0].id);
        Check(!TestNoticeBlock(&state, name));
        f32 foot = (card->rect.y0 + card->rect.y1) * 0.5f;
        PlatformEvent over[] = { { .kind = PlatformEventKind_MouseMove, .x = middle - 1, .y = foot }, { .kind = PlatformEventKind_MouseMove, .x = middle, .y = foot } };
        for (u32 i = 0; i < 4; ++i) TestWindowFrame(&state, &over[i & 1], 1, now++);
        name = StrFormat(&state.frameArena, "ToastCopy/%" PRIu64, state.notices.v[0].id);
        const UI_Block *copy = TestNoticeBlock(&state, name);
        Check(copy != NULL && state.notices.pointed);
        if (!copy) continue;
        f32 x = (copy->rect.x0 + copy->rect.x1) * 0.5f, y = (copy->rect.y0 + copy->rect.y1) * 0.5f;
        PlatformEvent click[] = { { .kind = PlatformEventKind_MouseMove, .x = x, .y = y }, { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x, .y = y },
                                  { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x, .y = y } };
        PlatformClipboardSetText(S("before"));
        TestWindowFrame(&state, click, 1, now++);
        TestWindowFrame(&state, click + 1, 2, now++);
        TestWindowFrame(&state, NULL, 0, now++);
        Check(StrIsEqual(TestClipboard, withAction ? S("Lantern 9.9.9 is out: Whats new") : S("Couldn't do it: The reason why")));
    }
    // Shift+Escape closes the newest; at the right, they go to the other side.
    PlatformEvent escape = { .kind = PlatformEventKind_KeyDown, .key = Key_Escape, .mods = KeyMod_Shift };
    TestWindowFrame(&state, &escape, 1, now++);
    Check(!state.notices.count && !state.notices.goingCount);
    // So it does on the Settings screen, which Escape closes.
    Prog_Notify(&state, Prog_NoticeKind_Info, S("test.info"), S("Read"), (String){0});
    Prog_QueueCommand(&state, Prog_CommandKind_OpenOptions, 0, 0, 0);
    TestWindowFrame(&state, NULL, 0, now++);
    TestWindowFrame(&state, &escape, 1, now++);
    Check(!state.notices.count && state.browser.settingsTab.shown);
    TestWindowFrame(&state, &escape, 1, now++);
    Check(!state.browser.settingsTab.shown);
    state.options.noticePlace = Prog_NoticePlace_Right;
    Prog_Notify(&state, Prog_NoticeKind_Info, S("test.info"), S("Read"), (String){0});
    PlatformEvent away = { .kind = PlatformEventKind_MouseMove, .x = 5, .y = 5 };
    for (u32 i = 0; i < 3; ++i) TestWindowFrame(&state, &away, 1, now++);
    const UI_Block *card = TestNoticeBlock(&state, StrFormat(&state.frameArena, "Toast/%" PRIu64, state.notices.count ? state.notices.v[0].id : 0));
    Check(card && card->rect.x1 == TestWindowWidth - 16 && (card->rect.x0 + card->rect.x1) * 0.5f > middle && state.ui.wakeAt);
    Prog_Release(&state);
}

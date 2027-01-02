// Program/Notices/: the cards in the corner.

// The same notice again counts up and comes to the front; a sixth pushes the oldest out; an error stays, an info fades.
function void TestNotices(void)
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

// A notice's copy button puts its title and message on the clipboard, one with a button of its own, as the update's, too.
function void TestNoticeCopy(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, fixture->path, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized || !TestWaitDirectory(&state)) return;
    u64 now = 1;
    for (u32 withAction = 0; withAction < 2; ++withAction) {
        state.notices.count = 0;
        if (withAction) Prog_NotifyAction(&state, Prog_NoticeKind_Info, S("test.action"), S("Lantern 9.9.9 is out"), S("Whats new"), Prog_CommandKind_UpdateInstall, S("Update"));
        else Prog_Notify(&state, Prog_NoticeKind_Error, S("test.copy"), S("Couldn't do it"), S("The reason why"));
        for (u32 i = 0; i < 4; ++i) TestWindowFrame(&state, NULL, 0, now++);
        Check(state.notices.count == 1);
        if (!state.notices.count) continue;
        UI_Block *copy = NULL;
        String name = StrFormat(&state.frameArena, "NoticeCopy/%" PRIu64, state.notices.v[0].id);
        for (u32 slot = 0; slot < UI_HashSlotCount && !copy; ++slot) {
            for (UI_Block *block = state.ui.hashSlots[slot]; block && !copy; block = block->hashNext) {
                for (u32 p = 0; p <= state.panelCount && !copy; ++p) {
                    UI_Key seed = p < state.panelCount ? Prog_PanelKeySeed(state.panels[p].id) : 0;
                    if (block->key == UI_KeyFromStr(seed, name)) copy = block;
                }
            }
        }
        Check(copy != NULL);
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
    Prog_Release(&state);
}

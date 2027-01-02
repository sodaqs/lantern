// The list of the notices, which every feature tells the user things with; the Notices feature shows them.

// Shows a notice, or counts up the same one shown, which then comes back to the front.
function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    // Those below the kinds the settings show are not shown, nor a kind muted.
    if (kind < state->options.noticeLevel) return;
    for (u64 i = 0; i < state->muted.kinds.header.count; ++i) if (StrIsEqual(state->muted.kinds.v[i], key)) return;
    // A message from a job is in English.
    message = Prog_Tr(message);
    key = StrFromTo(key, 0, (i64)Min(key.length, sizeof(state->notices[0].key)));
    title = Prog_CutUtf8(title, sizeof(state->notices[0].title));
    message = Prog_CutUtf8(message, sizeof(state->notices[0].message));
    Prog_Notice notice = { .kind = (u8)kind, .count = 1, .since = PlatformNowMicroseconds() };
    for (u32 i = 0; i < state->noticeCount; ++i) {
        Prog_Notice *same = &state->notices[i];
        if (same->kind != kind || !StrIsEqual(StrMake((const char *)same->title, same->titleLength), title) ||
            !StrIsEqual(StrMake((const char *)same->message, same->messageLength), message)) continue;
        notice = *same;
        notice.count += 1;
        notice.since = PlatformNowMicroseconds();
        MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
        --state->noticeCount;
        break;
    }
    if (notice.count == 1) {
        notice.id = ++state->noticeIds;
        notice.keyLength = (u32)key.length;
        MemCopy(notice.key, key.value, key.length);
        notice.titleLength = (u32)title.length;
        notice.messageLength = (u32)message.length;
        MemCopy(notice.title, title.value, title.length);
        MemCopy(notice.message, message.value, message.length);
    }
    // The oldest gives way to a sixth.
    if (state->noticeCount == Prog_MaxNotices) {
        MemMove(&state->notices[0], &state->notices[1], (Prog_MaxNotices - 1) * sizeof(Prog_Notice));
        --state->noticeCount;
    }
    state->notices[state->noticeCount++] = notice;
}

// A notice with a button that runs `action` on it, which stays until the button is used or it is closed.
function void Prog_NotifyAction(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message, Prog_CommandKind action, String label)
{
    u32 before = state->noticeCount;
    u64 id = state->noticeIds;
    Prog_Notify(state, kind, key, title, message);
    if (state->noticeCount < before || state->noticeIds == id || !state->noticeCount) return;
    Prog_Notice *notice = &state->notices[state->noticeCount - 1];
    notice->action = (u16)action;
    notice->actionLength = (u32)Min(label.length, sizeof(notice->actionLabel));
    MemCopy(notice->actionLabel, label.value, notice->actionLength);
}

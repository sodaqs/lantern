// The list of the notices, which every feature tells the user things with; the Notices feature shows them.

// Shows a notice, or counts up the same one shown, which then comes back to the front.
function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    // Those below the kinds the settings show are not shown, nor a kind muted.
    if (kind < state->options.noticeLevel) return;
    for (u64 i = 0; i < state->muted.kinds.header.count; ++i) if (StrIsEqual(state->muted.kinds.v[i], key)) return;
    // A message from a job is in English.
    message = Prog_Tr(message);
    key = StrFromTo(key, 0, (i64)Min(key.length, sizeof(state->notices.v[0].key)));
    title = Prog_CutUtf8(title, sizeof(state->notices.v[0].title));
    message = Prog_CutUtf8(message, sizeof(state->notices.v[0].message));
    Prog_Notice notice = { .kind = (u8)kind, .count = 1, .since = PlatformNowMicroseconds() };
    for (u32 i = 0; i < state->notices.count; ++i) {
        Prog_Notice *same = &state->notices.v[i];
        if (same->kind != kind || !StrIsEqual(StrMake((const char *)same->title, same->titleLength), title) ||
            !StrIsEqual(StrMake((const char *)same->message, same->messageLength), message)) continue;
        notice = *same;
        notice.count += 1;
        notice.since = PlatformNowMicroseconds();
        MemMove(&state->notices.v[i], &state->notices.v[i + 1], (state->notices.count - i - 1) * sizeof(Prog_Notice));
        --state->notices.count;
        break;
    }
    if (notice.count == 1) {
        notice.id = ++state->notices.ids;
        notice.keyLength = (u32)key.length;
        MemCopy(notice.key, key.value, key.length);
        notice.titleLength = (u32)title.length;
        notice.messageLength = (u32)message.length;
        MemCopy(notice.title, title.value, title.length);
        MemCopy(notice.message, message.value, message.length);
    }
    // The oldest gives way to a sixth.
    if (state->notices.count == Prog_MaxNotices) {
        MemMove(&state->notices.v[0], &state->notices.v[1], (Prog_MaxNotices - 1) * sizeof(Prog_Notice));
        --state->notices.count;
    }
    state->notices.v[state->notices.count++] = notice;
}

// Shows a notice as Prog_Notify does; returns it, or NULL when it is not shown or is one shown before, counted up.
function Prog_Notice *Prog__NotifyNew(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    u32 before = state->notices.count;
    u64 id = state->notices.ids;
    Prog_Notify(state, kind, key, title, message);
    if (state->notices.count < before || state->notices.ids == id || !state->notices.count) return NULL;
    return &state->notices.v[state->notices.count - 1];
}

// A notice that stays until it is closed, whatever its kind.
function void Prog_NotifyStays(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    Prog_Notice *notice = Prog__NotifyNew(state, kind, key, title, message);
    if (notice) notice->stays = true;
}

// Takes the notice `id` away.
function void Prog_DropNotice(Prog_State *state, u64 id)
{
    for (u32 i = 0; i < state->notices.count; ++i) {
        if (state->notices.v[i].id != id) continue;
        MemMove(&state->notices.v[i], &state->notices.v[i + 1], (state->notices.count - i - 1) * sizeof(Prog_Notice));
        --state->notices.count;
        return;
    }
}

// A notice with a button that runs `action` on it, which stays until the button is used or it is closed.
function void Prog_NotifyAction(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message, Prog_CommandKind action, String label)
{
    Prog_Notice *notice = Prog__NotifyNew(state, kind, key, title, message);
    if (!notice) return;
    notice->action = (u16)action;
    notice->actionLength = (u32)Min(label.length, sizeof(notice->actionLabel));
    MemCopy(notice->actionLabel, label.value, notice->actionLength);
}

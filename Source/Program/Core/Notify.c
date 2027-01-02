// The list of the notices, which every feature tells the user things with; the Notices feature shows them.

// How long `notice` still shows while it is read, or UINT64_MAX for one that stays until closed: an error, one with a button and one made to stay.
function u64 Prog_NoticeLeft(const Prog_Notice *notice)
{
    if (notice->kind == Prog_NoticeKind_Error || notice->action || notice->stays) return UINT64_MAX;
    u64 lasts = Prog_Microseconds(notice->kind == Prog_NoticeKind_Warning ? Prog_Wait_NoticeWarning : Prog_Wait_Notice);
    return lasts - Min(notice->read, lasts);
}

// Takes the notice at `at` off the list.
function void Prog__ForgetNotice(Prog_State *state, u32 at)
{
    MemMove(&state->notices.v[at], &state->notices.v[at + 1], (state->notices.count - at - 1) * sizeof(Prog_Notice));
    --state->notices.count;
}

// Takes the notice `id` away, which shows a moment longer as it goes.
function void Prog_DropNotice(Prog_State *state, u64 id)
{
    Prog_NoticesState *notices = &state->notices;
    for (u32 i = 0; i < notices->count; ++i) {
        if (notices->v[i].id != id) continue;
        if (state->ui.animate) {
            if (notices->goingCount == Prog_MaxNotices) MemMove(&notices->going[0], &notices->going[1], --notices->goingCount * sizeof(Prog_Notice));
            // They are kept in their order, which is that of their places in the stack.
            u32 at = notices->goingCount++;
            for (; at && notices->going[at - 1].order > notices->v[i].order; --at) notices->going[at] = notices->going[at - 1];
            notices->going[at] = notices->v[i];
            notices->going[at].counted = PlatformNowMicroseconds();
        }
        Prog__ForgetNotice(state, i);
        return;
    }
}

// Shows a notice, or counts up the same one shown, which then comes back to the front.
function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    // Those that matter less than the settings show are not shown, nor a kind muted.
    Prog_NoticesState *notices = &state->notices;
    Prog_NoticeLevel level = kind == Prog_NoticeKind_Error ? Prog_NoticeLevel_Errors : kind == Prog_NoticeKind_Warning ? Prog_NoticeLevel_Warnings : Prog_NoticeLevel_All;
    if ((u32)level < state->options.noticeLevel) return;
    for (u64 i = 0; i < state->muted.kinds.header.count; ++i) if (StrIsEqual(state->muted.kinds.v[i], key)) return;
    // A message from a job is in English.
    message = Prog_Tr(message);
    key = StrFromTo(key, 0, (i64)Min(key.length, sizeof(notices->v[0].key)));
    title = Prog_CutUtf8(title, sizeof(notices->v[0].title));
    message = Prog_CutUtf8(message, sizeof(notices->v[0].message));
    Prog_Notice notice = { .kind = (u8)kind };
    for (u32 i = 0; i < notices->count; ++i) {
        Prog_Notice *same = &notices->v[i];
        if (same->kind != kind || !StrIsEqual(StrMake((const char *)same->title, same->titleLength), title) ||
            !StrIsEqual(StrMake((const char *)same->message, same->messageLength), message)) continue;
        notice = *same;
        Prog__ForgetNotice(state, i);
        break;
    }
    notice.count += 1;
    notice.read = 0;
    notice.counted = PlatformNowMicroseconds();
    notice.order = ++notices->orders;
    if (notice.count == 1) {
        notice.id = ++notices->ids;
        notice.keyLength = (u32)key.length;
        MemCopy(notice.key, key.value, key.length);
        notice.titleLength = (u32)title.length;
        notice.messageLength = (u32)message.length;
        MemCopy(notice.title, title.value, title.length);
        MemCopy(notice.message, message.value, message.length);
    }
    // The oldest that would go by itself gives way to a sixth, or the oldest where they all stay.
    if (notices->count == Prog_MaxNotices) {
        u32 oldest = 0;
        while (oldest < notices->count && Prog_NoticeLeft(&notices->v[oldest]) == UINT64_MAX) ++oldest;
        Prog_DropNotice(state, notices->v[oldest < notices->count ? oldest : 0].id);
    }
    if (!notices->pointed) notices->mouse = state->ui.mouse, notices->moved = false;
    notices->v[notices->count++] = notice;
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

// A notice with a button that runs `action` on it, which stays until the button is used or it is closed.
function void Prog_NotifyAction(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message, Prog_CommandKind action, String label)
{
    Prog_Notice *notice = Prog__NotifyNew(state, kind, key, title, message);
    if (!notice) return;
    notice->action = (u16)action;
    notice->actionLength = (u32)Min(label.length, sizeof(notice->actionLabel));
    MemCopy(notice->actionLabel, label.value, notice->actionLength);
}

// Counts the time since the last call as read, for each notice, unless the pointer was on them or another program had the keyboard.
function void Prog__CountNotices(Prog_State *state)
{
    u64 now = PlatformNowMicroseconds();
    b32 read = !state->notices.pointed && !state->notices.away;
    for (u32 i = 0; i < state->notices.count; ++i) {
        Prog_Notice *notice = &state->notices.v[i];
        if (read) notice->read += now - Min(notice->counted, now);
        notice->counted = now;
    }
}

// While another program has the keyboard the user may not be looking, so the notices wait.
function void Prog_NoticesFocus(Prog_State *state, b32 focused)
{
    Prog__CountNotices(state);
    state->notices.away = !focused;
}

// Notes whether the pointer is on the notices, which wait while it is.
function void Prog_NoticesPointed(Prog_State *state, b32 pointed)
{
    Prog__CountNotices(state);
    state->notices.pointed = pointed;
}

// Whether the pointer has moved since the last notice came, so that it may open them.
function b32 Prog_NoticesMayOpen(Prog_State *state)
{
    Prog_NoticesState *notices = &state->notices;
    notices->moved |= UI->mouse.x != notices->mouse.x || UI->mouse.y != notices->mouse.y;
    return notices->moved;
}

// The notices whose time is up go, and those on their way out are forgotten once they are out of sight. True when one was.
function b32 Prog_NoticesSettle(Prog_State *state)
{
    Prog_NoticesState *notices = &state->notices;
    b32 result = false;
    Prog__CountNotices(state);
    for (u32 i = 0; i < notices->count;) {
        if (Prog_NoticeLeft(&notices->v[i])) {
            ++i;
            continue;
        }
        Prog_DropNotice(state, notices->v[i].id);
        result = true;
    }
    u64 now = PlatformNowMicroseconds();
    u32 kept = 0;
    for (u32 i = 0; i < notices->goingCount; ++i) {
        if (now - Min(notices->going[i].counted, now) < Prog_Microseconds(Prog_Motion_NoticeGo)) notices->going[kept++] = notices->going[i];
        else result = true;
    }
    notices->goingCount = kept;
    return result;
}

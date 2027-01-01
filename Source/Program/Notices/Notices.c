// The notices in the window's corner: made, muted and timed.

// Shows a notice, or counts up the same one shown, which then comes back to the front.
// The kind of the notice of an operation that failed, from its verb: "Paste shortcut" gives "pasteshortcut.failed".
function String Prog__NoticeKey(Arena *arena, String verb)
{
    StrBuilder key = {0};
    for (u64 i = 0; i < verb.length; ++i) {
        u8 c = (u8)verb.value[i];
        if (c != ' ') StrBuildChar(arena, &key, (char)(c >= 'A' && c <= 'Z' ? c + 32 : c));
    }
    StrBuildStr(arena, &key, S(".failed"));
    return key.buffer;
}

// A kind of notice as the Settings screen lists it: "rename.failed" as "Rename failed", the rest by their own names.
function String Prog_NoticeKindName(Arena *arena, String key)
{
    if (StrIsEqual(key, S("pull.failed"))) return Tr("Couldn't pull");
    if (StrIsEqual(key, S("undo.nothing"))) return Tr("Nothing to undo or redo");
    if (StrIsEqual(key, S("pasteshortcut.failed"))) return Tr("Paste shortcut failed");
    if (StrIsEqual(key, S("transfer.busy"))) return Tr("Too many transfers at once");
    Index dot = StrIndexChar(key, '.', SSF_None);
    if (!dot.exists || !StrIsEqual(StrFrom(key, dot.value), S(".failed")) || !dot.value) return key;
    String name = StrFormat(arena, "%S failed", StrFromTo(key, 0, (i64)dot.value));
    if (name.value[0] >= 'a' && name.value[0] <= 'z') ((char *)name.value)[0] = (char)(name.value[0] - 32);
    return Prog_Tr(name);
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

// Win+E, which newer Windows' Explorer keeps for itself, comes to Lantern once Explorer starts again; until the user signs out the notice stays.
function void Prog_NotifyWinEKey(Prog_State *state)
{
    u32 before = state->noticeCount;
    u64 id = state->noticeIds;
    Prog_Notify(state, Prog_NoticeKind_Warning, S("default.winE"), Tr("Sign out or restart once to use Win+E"),
                Tr("Win+E opens Lantern from the next sign-in or restart. Windows now starts Explorer ahead of time, which keeps the key until then."));
    if (state->noticeCount < before || state->noticeIds == id || !state->noticeCount) return;
    state->notices[state->noticeCount - 1].stays = true;
}

// At most `most` bytes of `text`, cut where a character starts rather than inside one.
function String Prog_CutUtf8(String text, u64 most)
{
    u64 kept = Min(text.length, most);
    while (kept < text.length && kept && ((u8)text.value[kept] & 0xC0) == 0x80) --kept;
    return StrFromTo(text, 0, (i64)kept);
}

function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message)
{
    // Those below the kinds the settings show are not shown, nor a kind muted.
    if (kind < state->noticeLevel) return;
    for (u64 i = 0; i < state->mutedNotices.header.count; ++i) if (StrIsEqual(state->mutedNotices.v[i], key)) return;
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

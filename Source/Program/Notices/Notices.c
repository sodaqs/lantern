// The notices in the window's corner: made, muted and timed.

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

// Win+E, which newer Windows' Explorer keeps for itself, comes to Lantern once Explorer starts again; until the user signs out the notice stays.
function void Prog_NotifyWinEKey(Prog_State *state)
{
    u32 before = state->notices.count;
    u64 id = state->notices.ids;
    Prog_Notify(state, Prog_NoticeKind_Warning, S("default.winE"), Tr("Sign out or restart once to use Win+E"),
                Tr("Win+E opens Lantern from the next sign-in or restart. Windows now starts Explorer ahead of time, which keeps the key until then."));
    if (state->notices.count < before || state->notices.ids == id || !state->notices.count) return;
    state->notices.v[state->notices.count - 1].stays = true;
}

// The notices whose time is up go. True when one did.
function b32 Prog_NoticesSettle(Prog_State *state)
{
    b32 result = false;
    for (u32 i = 0; i < state->notices.count;) {
        if (Prog_NoticeLeft(&state->notices.v[i], PlatformNowMicroseconds())) {
            ++i;
            continue;
        }
        MemMove(&state->notices.v[i], &state->notices.v[i + 1], (state->notices.count - i - 1) * sizeof(Prog_Notice));
        --state->notices.count;
        result = true;
    }
    return result;
}

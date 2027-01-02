// The notices at the window's foot: made, muted and timed.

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
    Prog_NotifyStays(state, Prog_NoticeKind_Warning, S("default.winE"), Tr("Sign out or restart once to use Win+E"),
                     Tr("Win+E opens Lantern from the next sign-in or restart. Windows now starts Explorer ahead of time, which keeps the key until then."));
}

function void Prog_CloseMuted(Prog_State *state) { state->muted.open = false; }

// Shift+Escape closes the newest notice whatever is open under it, which Escape with or without Shift closes otherwise. The Setup page shows none.
function b32 Prog_NoticeInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->notices.count || state->setup.open || event->kind != PlatformEventKind_KeyDown || event->key != Key_Escape) return false;
    const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
    if (!own || own->command != Prog_CommandKind_NoticeDismiss) return false;
    if (!event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_NoticeDismiss, 0, 0, order);
    return true;
}

// The muted notices' dropdown closes with Escape, and keeps the rest of the keyboard from Options while open.
function b32 Prog_MutedInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->muted.open || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->muted.open = false;
    return true;
}

// The keys that go to the questions about servers and the files opened from them.

// The questions about files opened from servers take the keyboard, Escape leaving them as they are, and only their buttons go ahead.
function b32 Prog_OpenedInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!(Prog_QuitShows(state) || Prog_OpenedAsked(state)) || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape && !event->isRepeat) {
        Prog_QueueCommand(state, Prog_QuitShows(state) ? Prog_CommandKind_QuitAnswer : Prog_CommandKind_OpenedAnswer, 0, 0, order);
    }
    return true;
}

// The dialog about a server takes the keyboard: typing goes into its box, Tab to the next one, Up and Down choose one of the hosts it
// offers, Enter goes ahead and Escape does not. A server whose key changed is only trusted with its button.
function b32 Prog_ServerInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->servers.ask || !Prog_IsKeyboard(event)) return false;
    u32 fields[Prog_ServerField_Count], hosts[Prog_ShownSshHosts], offered = 0;
    b32 typed = Prog_ServerFields(state, fields) != 0, secret = state->servers.field == Prog_ServerField_Password;
    b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
    if (state->servers.ask == Prog_ServerAsk_Connect) offered = Min(Prog_SshMatches(state, hosts, Prog_ShownSshHosts), (u32)Prog_ShownSshHosts);
    state->servers.pick = Min(state->servers.pick, offered);
    Prog_TextEdit *field = &state->servers.fields[Min(state->servers.field, (u32)Prog_ServerField_Count - 1)];
    u32 version = field->version;
    if (event->kind == PlatformEventKind_Text) {
        // A port has digits only.
        b32 fits = event->codepoint != '\t' && (state->servers.field != Prog_ServerField_Port || (event->codepoint >= '0' && event->codepoint <= '9'));
        if (typed && fits) Prog_EditInsert(field, event->codepoint);
    } else if (event->key == Key_Escape) {
        Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 0, 0, order);
    } else if (event->key == Key_Enter) {
        if (event->isRepeat) return true;
        if (state->servers.pick) Prog_QueueCommand(state, Prog_CommandKind_ServerHost, hosts[state->servers.pick - 1], 0, order);
        else Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, state->servers.ask != Prog_ServerAsk_NewKey, 0, order);
    } else if (event->key == Key_Tab) {
        Prog_ServerFieldStep(state, (event->mods & KeyMod_Shift) ? -1 : 1);
    } else if (offered && (event->key == Key_Down || event->key == Key_Up)) {
        state->servers.pick = (state->servers.pick + (event->key == Key_Down ? 1 : offered)) % (offered + 1);
    } else if (typed && !(secret && copies)) {
        Prog_EditKey(state, field, event);
        // An address pasted whole goes into the boxes it has the parts for.
        const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
        if (hotkey && hotkey->command == Prog_CommandKind_TextPaste && state->servers.field == Prog_ServerField_Address) Prog_ServerSpread(state);
    }
    if (typed && field->version != version) state->servers.wrong = 0, state->servers.pick = 0;
    return true;
}

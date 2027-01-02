// What the commands of the servers do.

function void Prog_OnConnectToServer(Prog_State *state, const Prog_Command *command) { Prog_AskServer(state); }
function void Prog_OnServerHost(Prog_State *state, const Prog_Command *command) { Prog_ConnectSshHost(state, command->row); }

function void Prog_OnServerRow(Prog_State *state, const Prog_Command *command)
{
    Prog_Server *server = Prog_SavedServer(state, command->row);
    if (!server) return;
    String path = StrCopy(&state->frameArena, Prog_ServerPath(state, server));
    if (command->kind == Prog_CommandKind_ServerOpen) Prog_RequestDirectory(state, path, true, 0);
    else if (command->kind == Prog_CommandKind_ServerOpenInTab) Prog_OpenTab(state, path, state->panel.activeTab + 1, true);
    else if (command->kind == Prog_CommandKind_ServerEdit) Prog_EditServer(state, server);
    else if (command->kind == Prog_CommandKind_ServerDisconnect) Prog_DisconnectServer(state, server);
    else if (command->kind == Prog_CommandKind_ServerRemove) Prog_RemoveServer(state, server);
    else PlatformClipboardSetText(Prog_PercentEncoded(&state->frameArena, StrFormat(&state->frameArena, "%S%S", server->root, server->folder)));
}

function void Prog_OnServerConnectNow(Prog_State *state, const Prog_Command *command)
{
    Prog_Server *server = Prog_ServerOf(state, state->tab.directory.path);
    if (!server) return;
    // What it wants to know is asked now, rather than first found out again.
    server->asks = true;
    if (server->waiting && server->reply.need != P_ServerNeed_None) Prog_ServerAskUser(state, server);
    else Prog_ServerConnect(state, server, true);
}

function void Prog_OnServerAnswer(Prog_State *state, const Prog_Command *command) { Prog_ServerAnswer(state, (u32)command->row); }

function void Prog_OnServerField(Prog_State *state, const Prog_Command *command)
{
    if (!command->target || command->target > CArrayCount(state->servers.fields)) return;
    if (state->servers.field == Prog_ServerField_Address && command->target - 1 != Prog_ServerField_Address) Prog_ServerSpread(state);
    state->servers.field = (u32)command->target - 1;
    Prog_TextEdit *field = &state->servers.fields[state->servers.field];
    b32 secret = state->servers.field == Prog_ServerField_Password;
    u32 at = (u32)command->row;
    // The dots of a password stand three bytes each for a character of it.
    if (secret) {
        u32 characters = at / 3;
        for (at = 0; at < field->length && (characters || (field->text[at] & 0xC0) == 0x80); ++at) if ((field->text[at] & 0xC0) != 0x80) --characters;
    }
    Prog_EditClick(field, at, command->mods, secret && command->pressCount == 2 ? 3 : command->pressCount);
}

function void Prog_OnServerRemember(Prog_State *state, const Prog_Command *command) { state->servers.remember = !state->servers.remember; }
function void Prog_OnServerPickKey(Prog_State *state, const Prog_Command *command) { Prog_PickServerKey(state); }
function void Prog_OnOpenedAnswer(Prog_State *state, const Prog_Command *command) { Prog_AnswerOpened(state, (u32)command->row); }
function void Prog_OnQuitAnswer(Prog_State *state, const Prog_Command *command) { Prog_AnswerQuit(state, command->row != 0); }

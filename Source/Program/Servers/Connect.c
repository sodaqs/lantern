// The connections made in jobs, and the dialogs' state: what is typed, asked and answered.

// The dialogs.

function void Prog__ServerCloseAsk(Prog_State *state)
{
    for (u32 i = 0; i < CArrayCount(state->servers.fields); ++i) MemZero(&state->servers.fields[i], sizeof(state->servers.fields[i]));
    ArenaRelease(&state->servers.askArena);
    state->servers.ask = Prog_ServerAsk_None;
    state->servers.asked = state->servers.error = (String){0};
    state->servers.field = state->servers.pick = 0;
    state->servers.remember = false;
    state->servers.wrong = 0;
}

function void Prog__SelectAll(Prog_TextEdit *edit)
{
    edit->anchor = 0;
    edit->cursor = edit->length;
}

function void Prog__SetEdit(Prog_TextEdit *edit, String text)
{
    u32 version = edit->version;
    *edit = (Prog_TextEdit){ .version = version + 1 };
    text.length = Min(text.length, (u64)sizeof(edit->text) - 1);
    MemCopy(edit->text, text.value, text.length);
    edit->length = edit->cursor = edit->anchor = (u32)text.length;
}

// The boxes the dialog about a server shows, in the order Tab takes them; the result counts them.
function u32 Prog_ServerFields(const Prog_State *state, u32 *fields)
{
    b32 edit = state->servers.ask == Prog_ServerAsk_Edit, connect = state->servers.ask == Prog_ServerAsk_Connect;
    // Connecting, a key is the exception, whose box comes once one is chosen.
    b32 key = P_ServerTakesKeys() && (edit || (connect && (state->servers.fields[Prog_ServerField_Key].length || state->servers.field == Prog_ServerField_Key)));
    b32 shown[Prog_ServerField_Count] = {
        [Prog_ServerField_Name] = edit, [Prog_ServerField_Address] = edit || connect, [Prog_ServerField_Port] = edit || connect, [Prog_ServerField_User] = edit || connect,
        [Prog_ServerField_Password] = connect || state->servers.ask == Prog_ServerAsk_Password, [Prog_ServerField_Key] = key,
    };
    u32 count = 0;
    for (u32 i = 0; i < Prog_ServerField_Count; ++i) if (shown[i]) fields[count++] = i;
    return count;
}

// Takes the keyboard to the next box of the dialog, or the one before, its text selected to type over.
function void Prog_ServerFieldStep(Prog_State *state, i32 step)
{
    u32 fields[Prog_ServerField_Count], count = Prog_ServerFields(state, fields), at = 0;
    if (!count) return;
    while (at + 1 < count && fields[at] != state->servers.field) ++at;
    if (state->servers.field == Prog_ServerField_Address) Prog_ServerSpread(state);
    state->servers.field = fields[(at + (step < 0 ? count - 1 : 1)) % count];
    Prog__SelectAll(&state->servers.fields[state->servers.field]);
}

// The host of ~/.ssh/config called `name`, or NULL.
function const Prog_SshHost *Prog__SshHostOf(const Prog_State *state, String name)
{
    for (u32 i = 0; i < state->servers.sshHosts.count; ++i) if (StrIsEqual(state->servers.sshHosts.v[i].name, name)) return &state->servers.sshHosts.v[i];
    return NULL;
}

// Hands what the address box holds past the server's name and its folder, as an address pasted whole does, to the boxes for it, and fills in
// what ~/.ssh/config says of a server it names. What is no address stays as it is, to be typed on.
function void Prog_ServerSpread(Prog_State *state)
{
    Arena *frame = &state->frameArena;
    Prog_TextEdit *address = &state->servers.fields[Prog_ServerField_Address], *port = &state->servers.fields[Prog_ServerField_Port], *user = &state->servers.fields[Prog_ServerField_User];
    Prog_ServerAddress parts = {0};
    if (!Prog_ParseServer(frame, Prog_EditText(address), &parts)) return;
    String rest = StrFormat(frame, "%S%S", parts.host, parts.folder);
    if (!StrIsEqual(rest, Prog_EditText(address))) Prog__SetEdit(address, rest);
    if (parts.portNamed) Prog__SetEdit(port, StrFormat(frame, "%u", parts.port ? parts.port : 22));
    if (parts.user.length) Prog__SetEdit(user, parts.user);
    if (parts.keyFile.length) Prog__SetEdit(&state->servers.fields[Prog_ServerField_Key], parts.keyFile);
    const Prog_SshHost *known = Prog__SshHostOf(state, parts.host);
    if (known && known->port && (!port->length || StrIsEqual(Prog_EditText(port), S("22")))) Prog__SetEdit(port, StrFormat(frame, "%u", known->port));
    if (known && !user->length) Prog__SetEdit(user, known->user);
}

// The server's address the boxes hold together; false with the box marked that is wrong.
function b32 Prog__ServerTyped(Prog_State *state, Prog_ServerAddress *address)
{
    Prog_ServerSpread(state);
    Arena *frame = &state->frameArena;
    const Prog_TextEdit *fields = state->servers.fields;
    String typed = Prog_TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Address]));
    // An address of another scheme, as "smb://nas/share", goes to the system as it is, which knows it on Linux and says so on Windows.
    b32 other = state->servers.ask == Prog_ServerAsk_Connect && Prog_IsServerAddress(typed) && !Prog_StartsFolded(typed, S("sftp:")) && !Prog_StartsFolded(typed, S("ssh:"));
    String port = Prog_TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Port])), user = Prog_TrimSpaces(Prog_EditText(&fields[Prog_ServerField_User]));
    u32 number = 22, wrong = 0;
    if (!Prog_ParseServer(frame, typed, address) && !other) wrong = Prog_ServerField_Address;
    else if (port.length && !Prog__ServerPort(port, &number)) wrong = Prog_ServerField_Port;
    else if (user.length && !Prog__ServerNameValid(user, false)) wrong = Prog_ServerField_User;
    if (wrong) {
        state->servers.wrong = (u8)wrong;
        state->servers.field = wrong;
        return false;
    }
    if (other) {
        String root = Prog_ServerRoot(typed);
        u64 scheme = Prog_SchemeLength(root);
        b32 names = user.length && !StrIndexChar(root, '@', SSF_None).exists;
        *address = (Prog_ServerAddress){ .folder = StrCopy(frame, StrFrom(typed, root.length)) };
        address->root = StrFormat(frame, "%S%S%s%S", StrFromTo(root, 0, (i64)scheme), names ? user : (String){0}, names ? "@" : "", StrFrom(root, scheme));
        return true;
    }
    address->user = StrCopy(frame, user);
    address->port = number == 22 ? 0 : number;
    address->keyFile = Prog__Slashes(frame, Prog_TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Key])));
    Prog__ServerNameRoot(frame, address);
    // What ~/.ssh/config says is left to it, so that a server it names goes by that name alone, unless the list has it in full.
    const Prog_SshHost *known = Prog__SshHostOf(state, address->host);
    if (known && !Prog_ServerOf(state, address->root)) {
        if (StrIsEqual(user, known->user)) address->user = (String){0};
        if (known->port == number) address->port = 0;
        Prog__ServerNameRoot(frame, address);
    }
    return true;
}

// Fills the boxes in for the server at `address`.
function void Prog__ServerFill(Prog_State *state, String address, String keyFile)
{
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_Port], S("22"));
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_Address], Prog_ServerShown(address));
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_Key], P_NativePath(&state->frameArena, keyFile));
    Prog_ServerSpread(state);
}

// Opens the dialog that connects to a server, filled in with `address` when there is one.
function void Prog__ServerForm(Prog_State *state, String address, String keyFile)
{
    Prog_CloseMenu(state);
    Prog_CloseGoTo(state);
    Prog__ServerCloseAsk(state);
    state->servers.ask = Prog_ServerAsk_Connect;
    state->servers.field = Prog_ServerField_Address;
    Prog__ServerFill(state, address, keyFile);
    Prog__SelectAll(&state->servers.fields[Prog_ServerField_Address]);
}

function void Prog_AskServer(Prog_State *state)
{
    Prog_RefreshSshHosts(state);
    Prog__ServerForm(state, (String){0}, (String){0});
}

// Connects to the server the dialog's boxes name; false with the box marked that is wrong.
function b32 Prog__ServerFormTaken(Prog_State *state)
{
    Prog_ServerAddress parts = {0};
    if (!Prog__ServerTyped(state, &parts)) return false;
    Prog_LeaveSettings(state);
    Prog_OpenServer(state, StrFormat(&state->frameArena, "%S%S", parts.root, parts.folder), parts.keyFile, false);
    Prog_Server *server = Prog_ServerOf(state, parts.root);
    if (server) {
        server->password = StrCopy(&server->loginArena, Prog_EditText(&state->servers.fields[Prog_ServerField_Password]));
        server->remember = state->servers.remember;
        server->typed = true;
    }
    return true;
}

// Connects to the host `index` of ~/.ssh/config, which knows the rest itself.
function void Prog_ConnectSshHost(Prog_State *state, u64 index)
{
    if (state->servers.ask != Prog_ServerAsk_Connect || index >= state->servers.sshHosts.count) return;
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_User], (String){0});
    Prog__ServerFill(state, state->servers.sshHosts.v[index].name, (String){0});
    Prog_ServerAnswer(state, 1);
}

// Asks the user what `server` last wanted to know.
function void Prog_ServerAskUser(Prog_State *state, Prog_Server *server)
{
    const P_ServerReply *reply = &server->reply;
    if (reply->need == P_ServerNeed_None) return;
    // The box stays as it is for a password that was wrong, which is selected to type over.
    b32 again = state->servers.ask == Prog_ServerAsk_Password && StrIsEqual(state->servers.asked, server->root) && reply->need == P_ServerNeed_Answer;
    if (!again) {
        Prog__ServerCloseAsk(state);
        state->servers.asked = StrCopy(&state->servers.askArena, server->root);
        state->servers.ask = reply->need == P_ServerNeed_Trust ? Prog_ServerAsk_Trust : reply->need == P_ServerNeed_NewKey ? Prog_ServerAsk_NewKey
                         : reply->need == P_ServerNeed_Key ? Prog_ServerAsk_Key : Prog_ServerAsk_Password;
        state->servers.field = Prog_ServerField_Password;
        state->servers.remember = server->remember;
        // Nothing else is open behind it.
        Prog_CloseMenu(state);
        Prog_CloseGoTo(state);
        PlatformWindowFlash();
    }
    state->servers.wrong = reply->refused ? Prog_ServerField_Password : 0;
    Prog__SelectAll(&state->servers.fields[Prog_ServerField_Password]);
}

// Keeps `answer` for the question `server` last asked, in place of a wrong one given before; false when there is no room for more.
function b32 Prog__ServerKeepAnswer(Prog_Server *server, String answer)
{
    u32 at = 0;
    while (at < server->answerCount && !StrIsEqual(server->answers[at].question, server->reply.question)) ++at;
    if (at == Prog_MaxServerAnswers) return false;
    server->answers[at] = (P_ServerAnswer){ StrCopy(&server->loginArena, server->reply.question), StrCopy(&server->loginArena, answer) };
    server->answerCount = Max(server->answerCount, at + 1);
    return true;
}

// The user's answer to the dialog about a server: `answer` 0 for no, 1 for going ahead.
function void Prog_ServerAnswer(Prog_State *state, u32 answer)
{
    Prog_Server *server = state->servers.ask ? Prog_ServerOf(state, state->servers.asked) : NULL;
    u32 ask = state->servers.ask;
    if (ask == Prog_ServerAsk_Connect) {
        if (!answer || Prog__ServerFormTaken(state)) Prog__ServerCloseAsk(state);
        return;
    }
    if (!server || (server->job && ask != Prog_ServerAsk_Edit)) {
        // Escape gives up an attempt under way with the password just typed.
        if (server && !answer) P_RequestCancel(&server->job->cancelToken);
        if (!server || !answer) Prog__ServerCloseAsk(state);
        return;
    }
    if (ask == Prog_ServerAsk_Edit) {
        if (answer && !Prog__ServerEdited(state, server)) return;
        Prog__ServerCloseAsk(state);
        return;
    }
    if (!answer || ask == Prog_ServerAsk_Key) {
        Prog__ServerCloseAsk(state);
        Prog__ServerForgetPassword(server);
        server->opens = server->asks = false;
        return;
    }
    if (ask == Prog_ServerAsk_Trust || ask == Prog_ServerAsk_NewKey) {
        server->trusted = StrCopy(&server->loginArena, server->reply.fingerprint);
        Prog__ServerCloseAsk(state);
    } else {
        String typed = Prog_EditText(&state->servers.fields[Prog_ServerField_Password]);
        if (!typed.length || !Prog__ServerKeepAnswer(server, typed)) return;
        server->remember = state->servers.remember;
        state->servers.wrong = 0;
    }
    server->waiting = false;
    Prog_ServerConnect(state, server, true);
}

// Asks for what the list keeps of `server`.
function void Prog_EditServer(Prog_State *state, const Prog_Server *server)
{
    Prog_CloseMenu(state);
    Prog_ClosePalette(state);
    Prog__ServerCloseAsk(state);
    state->servers.ask = Prog_ServerAsk_Edit;
    state->servers.asked = StrCopy(&state->servers.askArena, server->root);
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_Name], server->name);
    Prog__SelectAll(&state->servers.fields[Prog_ServerField_Name]);
    Prog__ServerFill(state, StrFormat(&state->frameArena, "%S%S", server->root, server->folder), server->keyFile);
}

// Takes what the dialog changed of `server`; false, the box marked, when that is no server's or another one's of the list.
function b32 Prog__ServerEdited(Prog_State *state, Prog_Server *server)
{
    Arena *frame = &state->frameArena;
    Prog_ServerAddress parts = {0};
    if (!Prog__ServerTyped(state, &parts)) return false;
    const Prog_Server *other = Prog_ServerOf(state, parts.root);
    if (other && other != server && other->saved) {
        state->servers.wrong = state->servers.field = Prog_ServerField_Address;
        return false;
    }
    String name = Prog_TrimSpaces(Prog_EditText(&state->servers.fields[Prog_ServerField_Name]));
    if (!name.length) name = parts.host;
    String root = StrCopy(frame, server->root);
    if (!StrIsEqual(root, parts.root)) {
        // Another server takes the place of this one in the list, in no way connected yet.
        if (server->job) P_RequestCancel(&server->job->cancelToken);
        server->job = NULL;
        Prog__ServerSettle(server);
        P_ServerDisconnect(root);
        server->home = (String){0};
        server->lost = server->wasOn = server->opens = server->asks = false;
        server->retryAt = server->tries = 0;
        for (u32 i = 0; i < state->servers.count; ++i) if (&state->servers.v[i] == other) { Prog__ServerDrop(state, i); break; }
        server = Prog_ServerOf(state, root);
        if (!server) return true;
    }
    if (!StrIsEqual(server->folder, parts.folder)) server->home = (String){0};
    Prog__ServerSet(server, parts.root, parts.folder, name, parts.keyFile);
    Prog_SaveServers(state);
    return true;
}

// A key's file was chosen: it goes into the box for it, or the server that wants one is connected to with it.
function void Prog__KeyPicked(Prog_State *state, String path)
{
    if (state->servers.ask == Prog_ServerAsk_Edit || state->servers.ask == Prog_ServerAsk_Connect) {
        Prog__SetEdit(&state->servers.fields[Prog_ServerField_Key], P_NativePath(&state->frameArena, path));
        return;
    }
    Prog_Server *server = state->servers.ask ? Prog_ServerOf(state, state->servers.asked) : NULL;
    if (!server || server->job) return;
    Prog__ServerSet(server, server->root, server->folder, server->name, path);
    if (server->saved) Prog_SaveServers(state);
    Prog__ServerCloseAsk(state);
    server->waiting = false;
    Prog_ServerConnect(state, server, true);
}

typedef struct Prog__PickKeyInput {
    String title, files;  // the system's dialog's, and what it calls the files to choose from
} Prog__PickKeyInput;

function void Prog__PickKeyRun(P_Job *job)
{
    const Prog__PickKeyInput *input = job->input;
    String *picked = job->result = ArenaPushStruct(&job->arena, String);
    *picked = P_PickFile(&job->arena, input->title, input->files, S("*"));
}

function b32 Prog__PickKeyDone(Prog_State *state, P_Job *job)
{
    if (state->servers.keyJob == job) state->servers.keyJob = NULL;
    const String *picked = job->result;
    if (picked && picked->length) Prog__KeyPicked(state, *picked);
    return true;
}

global const Prog_JobType Prog_PickKeyJob = { .name = "PickKey", .queue = Prog_Queue_Quick, .run = Prog__PickKeyRun, .done = Prog__PickKeyDone };

// Asks for a key's file with the system's dialog, for the dialog about a server.
function void Prog_PickServerKey(Prog_State *state)
{
    if (state->servers.keyJob) return;
    P_Job *job = Prog_JobCreate(state, &Prog_PickKeyJob, Prog_JobOwner_Window);
    Prog__PickKeyInput *input = job->input = ArenaPushStruct(&job->arena, Prog__PickKeyInput);
    input->title = StrCopy(&job->arena, Tr("Choose the private key"));
    input->files = StrCopy(&job->arena, Tr("Keys"));
    state->servers.keyJob = job;
    P_JobSubmit(job);
}

// Ends the connection to `server`; its folders shown say so, and connect again only when asked to.
function void Prog_DisconnectServer(Prog_State *state, Prog_Server *server)
{
    if (server->job) P_RequestCancel(&server->job->cancelToken);
    server->job = NULL;
    Prog__ServerSettle(server);
    server->parted = true;
    server->lost = server->wasOn = server->opens = server->asks = false;
    server->retryAt = server->tries = 0;
    P_ServerDisconnect(server->root);
    Prog__ServerReload(state, server);
    Prog_LookAtDrives(state);
}

// Takes `server` off the list, with the password kept for it; nothing on the server changes.
function void Prog_RemoveServer(Prog_State *state, Prog_Server *server)
{
    P_ServerForget(server->root);
    server->saved = false;
    Prog_SaveServers(state);
    if (Prog_ServerStateOf(state, server) != P_ServerState_Off) Prog_DisconnectServer(state, server);
}

// The seconds before each new attempt to connect to a server again.
function u64 Prog__ServerRetrySeconds(u32 tries)
{
    local_persist const u8 seconds[] = { 2, 5, 10, 20, 30 };
    return seconds[Min(tries, (u32)CArrayCount(seconds) - 1)];
}

// Whether `question` is the one for a password that every server asks, as "me@host's password: " or, where the server's own login program
// does the asking, "(me@host) Password: ", and in `who` whom it names; another is said as it came.
function b32 Prog_AsksPassword(String question, String *who)
{
    String text = Prog_TrimSpaces(question);
    *who = (String){0};
    Index owner = StrIndexStr(text, S("'s password:"), SSF_None);
    if (owner.exists) {
        *who = StrFromTo(text, 0, (i64)owner.value);
        return true;
    }
    Index end = text.length && text.value[0] == '(' ? StrIndexStr(text, S(") "), SSF_None) : (Index){0};
    if (end.exists) *who = StrFromTo(text, 1, (i64)end.value), text = StrFrom(text, end.value + 2);
    return Prog_EqualFolded(text, S("password:")) || Prog_StartsFolded(text, S("password for "));
}

// What a server is connected to with: its root, and how.
typedef struct Prog__ConnectInput {
    String root;
    P_ServerLogin login;
} Prog__ConnectInput;

function void Prog__ConnectRun(P_Job *job)
{
    const Prog__ConnectInput *input = job->input;
    P_ServerReply *result = job->result = ArenaPushStruct(&job->arena, P_ServerReply);
    *result = P_ServerConnect(&job->arena, &input->login, &job->cancelToken);
}

// Takes the end of an attempt to connect in.
function b32 Prog__ConnectDone(Prog_State *state, P_Job *job)
{
    const Prog__ConnectInput *input = job->input;
    Prog_Server *server = Prog_ServerOf(state, input->root);
    // One given up, as its server was removed or changed meanwhile.
    if (!server || server->job != job) return true;
    server->job = NULL;
    Arena *frame = &state->frameArena;
    const P_ServerReply *reply = job->result;
    b32 asked = state->servers.ask && StrIsEqual(state->servers.asked, server->root) && state->servers.ask != Prog_ServerAsk_Edit;
    if (!reply || P_IsCancelled(&job->cancelToken)) {
        if (asked) Prog__ServerCloseAsk(state);
        Prog__ServerSettle(server);
        server->opens = server->asks = false;
        server->parted = !server->lost;
        return true;
    }
    if (!reply->error.code && reply->need == P_ServerNeed_None) {
        b32 again = server->lost, opens = server->opens, inTab = server->openInTab;
        u64 openPanel = server->openPanel;
        if (asked) Prog__ServerCloseAsk(state);
        Prog__ServerSettle(server);
        server->retryAt = server->tries = 0;
        server->lost = server->opens = server->asks = false;
        server->wasOn = true;
        // The folder it opens in when its address names none is the one the server started in.
        b32 own = !opens || StrIsEqual(StrFrom(server->openFolder, Prog_ServerRoot(server->openFolder).length), server->folder);
        if (own) server->home = StrCopy(&server->arena, reply->folder);
        ArenaClear(&server->openArena);
        server->openFolder = (String){0};
        // A server is kept once it let the user in, but for the partitions and shares that come the same way.
        if (opens && !server->saved && Prog_StartsFolded(server->root, S("sftp://"))) {
            server->saved = true;
            Prog_SaveServers(state);
        }
        if (again && !opens) Prog_Notify(state, Prog_NoticeKind_Done, S("server.back"), StrFormat(frame, TrF("Connected to %S again"), server->name), (String){0});
        Prog_LookAtDrives(state);
        // Its folders already shown come back, and the one asked for opens where it was asked.
        Prog__ServerReload(state, server);
        u32 panel = opens ? Prog_PanelIndex(state, openPanel) : UINT32_MAX;
        if (opens) {
            u32 current = state->currentPanel;
            b32 settings = state->browser.settingsTab.shown;
            Prog_UsePanel(state, panel == UINT32_MAX ? state->activePanel : panel);
            if (inTab) Prog_OpenTab(state, reply->folder, state->panel.activeTab + 1, true);
            else Prog_ShowFolder(state, reply->folder);
            // In place of the Settings screen it has the keyboard too.
            if (settings && !state->browser.settingsTab.shown) Prog_ActivatePanel(state, state->currentPanel);
            Prog_UsePanel(state, current);
        }
        return true;
    }
    ArenaClear(&server->replyArena);
    server->reply = (P_ServerReply){
        .error = { reply->error.code, StrCopy(&server->replyArena, reply->error.message) }, .need = reply->need, .question = StrCopy(&server->replyArena, reply->question),
        .fingerprint = StrCopy(&server->replyArena, reply->fingerprint), .known = StrCopy(&server->replyArena, reply->known), .refused = reply->refused,
    };
    if (reply->need != P_ServerNeed_None) {
        // Nothing but the user's answer lets it in, so that no more is tried without one.
        server->waiting = true;
        server->retryAt = 0;
        // The password typed before it was asked for is tried first, once.
        String who = {0};
        if (reply->need == P_ServerNeed_Answer && !reply->refused && server->password.length && Prog_AsksPassword(reply->question, &who) &&
            Prog__ServerKeepAnswer(server, server->password)) {
            Prog__ServerForgetPassword(server);
            server->waiting = false;
            Prog_ServerConnect(state, server, true);
        } else if (server->asks) {
            Prog_ServerAskUser(state, server);
        }
        return true;
    }
    if (asked) Prog__ServerCloseAsk(state);
    // Asked for, its failure is told of, in the dialog that asked for it, where what was typed can be put right; else it is told where the
    // folder would show, which has it tried again a while later.
    b32 device = StrIsEqual(StrFromTo(server->root, 0, 5), S("/dev/"));
    if (server->asks && server->typed && !state->servers.ask) {
        Prog__ServerForm(state, server->openFolder, server->keyFile);
        Prog__SetEdit(&state->servers.fields[Prog_ServerField_Password], server->password);
        Prog__ServerForgetPassword(server);
        state->servers.remember = server->remember;
        state->servers.error = StrCopy(&state->servers.askArena, reply->error.message);
        PlatformWindowFlash();
    } else if (server->asks) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("mount.failed"), StrFormat(frame, device ? TrF("Couldn't mount %S") : TrF("Couldn't connect to %S"), server->name),
                    Prog_Tr(reply->error.message));
    }
    server->opens = server->asks = false;
    if (Prog__ServerShows(state, server)) server->retryAt = PlatformNowMicroseconds() + Prog__ServerRetrySeconds(++server->tries) * 1000000;
    return true;
}

// The program that connects can wait for an answer for long, so it has the tools' threads.
global const Prog_JobType Prog_ConnectJob = { .name = "Connect", .queue = Prog_Queue_Tools, .run = Prog__ConnectRun, .done = Prog__ConnectDone };

// Starts connecting to `server`. An attempt the user did not ask for opens no dialog: what it wants is told where the folder would show.
function void Prog_ServerConnect(Prog_State *state, Prog_Server *server, b32 asks)
{
    server->asks |= (b8)asks;
    server->parted = false;
    if (server->job) return;
    P_Job *job = Prog_JobCreate(state, &Prog_ConnectJob, Prog_JobOwner_Window);
    Prog__ConnectInput *input = job->input = ArenaPushStruct(&job->arena, Prog__ConnectInput);
    P_ServerAnswer *answers = ArenaPushArray(&job->arena, Prog_MaxServerAnswers, P_ServerAnswer);
    for (u32 i = 0; i < server->answerCount; ++i) {
        answers[i] = (P_ServerAnswer){ StrCopy(&job->arena, server->answers[i].question), StrCopy(&job->arena, server->answers[i].answer) };
    }
    String folder = server->opens ? StrFrom(server->openFolder, Prog_ServerRoot(server->openFolder).length) : server->folder;
    input->login = (P_ServerLogin){
        .address = StrFormat(&job->arena, "%S%S", server->root, folder), .keyFile = StrCopy(&job->arena, server->keyFile), .answers = answers,
        .answerCount = server->answerCount, .trusted = StrCopy(&job->arena, server->trusted), .remember = server->remember, .again = server->lost,
    };
    input->root = StrCopy(&job->arena, server->root);
    server->job = job;
    server->startedAt = PlatformNowMicroseconds();
    P_JobSubmit(job);
}

// Each frame: sees connections go, and makes them again while a panel shows one of their folders, a while apart that grows.
function b32 Prog__ConnectionsTick(Prog_State *state, u64 now)
{
    b32 changed = false;
    for (u32 i = 0; i < state->servers.count; ++i) {
        Prog_Server *server = &state->servers.v[i];
        P_ServerState connection = Prog_ServerStateOf(state, server);
        if (connection != server->shown) server->shown = (u8)connection, changed = true;
        if (connection == P_ServerState_Lost && !server->lost && server->wasOn) {
            server->lost = true;
            server->wasOn = false;
            server->tries = 0;
            server->retryAt = now + Prog__ServerRetrySeconds(0) * 1000000;
            // What is shown stays, dimmed.
            Prog__ServerReload(state, server);
            changed = true;
        }
        if (!server->retryAt || server->job) continue;
        if (!Prog__ServerShows(state, server)) continue;
        if (now < server->retryAt) {
            // The banner counts the seconds.
            Prog_WakeAt(state, server->retryAt - (server->retryAt - now - 1) / 1000000 * 1000000);
            continue;
        }
        Prog_ServerConnect(state, server, false);
        changed = true;
    }
    return changed;
}

// The hosts of ~/.ssh/config the dialog that connects offers, by their places in sshHosts: those not in the list yet whose name or address
// has what is typed as the address in it, `most` of them at the most; the result counts all there are.
function u32 Prog_SshMatches(Prog_State *state, u32 *found, u32 most)
{
    String text = Prog_TrimSpaces(Prog_EditText(&state->servers.fields[Prog_ServerField_Address]));
    u32 count = 0;
    for (u32 i = 0; i < state->servers.sshHosts.count; ++i) {
        const Prog_SshHost *host = &state->servers.sshHosts.v[i];
        const Prog_Server *known = Prog_ServerOf(state, StrFormat(&state->frameArena, "sftp://%S", host->name));
        if ((known && known->saved) || (text.length && !Prog_ContainsFolded(host->name, text) && !Prog_ContainsFolded(host->host, text))) continue;
        if (count < most) found[count] = i;
        ++count;
    }
    return count;
}

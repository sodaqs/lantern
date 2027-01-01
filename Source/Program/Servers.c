// The servers the user connects to over SFTP: their addresses as typed and as ~/.ssh/config has them, the list Servers.conf keeps, and the
// connections, which are made in jobs, asked about in a dialog when a server wants to know something, and made again once they are lost.

// Whether the shown folder's items are out of other programs' reach: inside an archive, or on a server.
function b32 Prog_Distant(const Prog_State *state) { return state->directory.archive || P_IsServerPath(state->directory.path); }

// The scheme's length with its "://", or 0 for a path or anything else without one.
function u64 Prog__SchemeLength(String text)
{
    Index scheme = StrIndexStr(text, S("://"), SSF_None);
    if (!scheme.exists || scheme.value < 2) return 0;
    for (u64 i = 0; i < scheme.value; ++i) {
        u8 c = Prog__FoldAscii((u8)text.value[i]);
        if (!((c >= 'a' && c <= 'z') || (i && ((c >= '0' && c <= '9') || c == '+' || c == '-' || c == '.')))) return 0;
    }
    return scheme.value + 3;
}

// Whether `path` is an address to connect to rather than a folder: one with a scheme, as "sftp://host/folder".
function b32 Prog_IsServerAddress(String path)
{
    u64 scheme = Prog__SchemeLength(path);
    return scheme && path.length > scheme && !Prog__StartsFolded(path, S("file:"));
}

// The part of a server's address, or of a path on it, that names the server; the whole of any other path.
function String Prog_ServerRoot(String address)
{
    u64 scheme = Prog__SchemeLength(address);
    if (!scheme) return address;
    return StrFromTo(address, 0, (i64)(scheme + StrIndexChar(StrFrom(address, scheme), '/', SSF_CountOnFail).value));
}

// Whether a user's name or a host's holds only what one can. A host that starts with a dash is refused, though ssh is told not to take one for
// an option either.
function b32 Prog__ServerNameValid(String name, b32 host)
{
    if (!name.length || name.length > 255 || name.value[0] == '-') return false;
    for (u64 i = 0; i < name.length; ++i) {
        u8 c = (u8)name.value[i], folded = Prog__FoldAscii(c);
        b32 plain = (folded >= 'a' && folded <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_';
        // Users come with a domain too, as DOMAIN\user and user@domain.
        if (!plain && (host || !(c == '\\' || c == '@' || c == '+' || c == '$' || c == '='))) return false;
    }
    return true;
}

// Reads a port, a number from 1 to 65535 and nothing else.
function b32 Prog__ServerPort(String text, u32 *port)
{
    u32 number = 0;
    for (u64 i = 0; i < text.length; ++i) {
        if (text.value[i] < '0' || text.value[i] > '9' || number > 65535) return false;
        number = number * 10 + (u32)(text.value[i] - '0');
    }
    *port = number;
    return number && number <= 65535;
}

// `text` with the bytes written as "%20" put back; a zero byte or a line's end, which is in no name, stays as written.
function String Prog_PercentDecoded(Arena *arena, String text)
{
    StrBuilder out = {0};
    for (u64 i = 0; i < text.length; ++i) {
        u32 value = 0;
        b32 coded = text.value[i] == '%' && i + 2 < text.length;
        for (u32 d = 1; coded && d <= 2; ++d) {
            u8 c = Prog__FoldAscii((u8)text.value[i + d]);
            u32 digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10u : 16;
            coded = digit < 16;
            value = value * 16 + digit;
        }
        if (coded && value >= 32) StrBuildChar(arena, &out, (char)value), i += 2;
        else StrBuildChar(arena, &out, text.value[i]);
    }
    return out.buffer;
}

// A path on a server as an address other programs take, with what an address cannot hold written as "%20".
function String Prog_PercentEncoded(Arena *arena, String path)
{
    u64 root = Prog_ServerRoot(path).length;
    StrBuilder out = {0};
    StrBuildStr(arena, &out, StrFromTo(path, 0, (i64)root));
    for (u64 i = root; i < path.length; ++i) {
        u8 c = (u8)path.value[i], folded = Prog__FoldAscii(c);
        b32 plain = (folded >= 'a' && folded <= 'z') || (c >= '0' && c <= '9') || (c && StrIndexChar(S("/-._~!$&'()*+,;=:@"), (char)c, SSF_None).exists);
        if (plain) StrBuildChar(arena, &out, (char)c);
        else StrBuildF(arena, &out, "%%%02X", (u32)c);
    }
    return out.buffer;
}

// The address of the server alone, which names it, of its user, host and port.
function void Prog__ServerNameRoot(Arena *arena, Prog_ServerAddress *address)
{
    address->root = StrFormat(arena, "sftp://%S%s%S", address->user, address->user.length ? "@" : "", address->host);
    if (address->port) address->root = StrFormat(arena, "%S:%u", address->root, address->port);
}

// Takes "sftp://user@host:port/folder", "user@host:port/folder", "user@host:/folder", as scp writes it, or an ssh command such as
// "ssh -p 2222 -i key user@host" apart; false for what is no server's address. Only a server over SSH is one: another scheme is refused.
function b32 Prog_ParseServer(Arena *arena, String typed, Prog_ServerAddress *address)
{
    *address = (Prog_ServerAddress){0};
    String text = Prog__TrimSpaces(typed), user = {0}, folder = {0}, port = {0};
    u64 scheme = Prog__SchemeLength(text);
    if (scheme) {
        if (!Prog__StartsFolded(text, S("sftp://")) && !Prog__StartsFolded(text, S("ssh://"))) return false;
        text = StrFrom(text, scheme);
    } else if (Prog__StartsFolded(text, S("ssh ")) || Prog__StartsFolded(text, S("sftp "))) {
        ArrayStr words = StrSplit(arena, StrFrom(text, StrIndexChar(text, ' ', SSF_None).value), ' ');
        text = (String){0};
        for (u64 i = 0; i < words.header.count; ++i) {
            String word = words.v[i];
            if (!word.length) continue;
            if (word.value[0] != '-') {
                // What follows the host is a command to run there, which no folder shows.
                if (text.length) return false;
                text = word;
                continue;
            }
            // An option's value stands after it, or right behind its letter.
            if (word.length < 2) return false;
            u8 option = (u8)word.value[1];
            if (!StrIndexChar(S("pPliobcDEeFIJLmOQRSWwB"), (char)option, SSF_None).exists) continue;
            String value = StrFrom(word, 2);
            while (!value.length && i + 1 < words.header.count) value = words.v[++i];
            if (option == 'p' || option == 'P') port = value;
            else if (option == 'l') user = value;
            else if (option == 'i') address->keyFile = value;
        }
    }
    Index slash = StrIndexChar(text, '/', SSF_None);
    if (slash.exists) folder = StrFrom(text, slash.value), text = StrFromTo(text, 0, (i64)slash.value);
    Index at = StrIndexChar(text, '@', SSF_SearchBackwards);
    if (at.exists) user = StrFromTo(text, 0, (i64)at.value), text = StrFrom(text, at.value + 1);
    // An IPv6 address stands in brackets, so that its colons are not a port's.
    b32 bracketed = text.length && text.value[0] == '[';
    Index end = bracketed ? StrIndexChar(text, ']', SSF_None) : (Index){0}, colon = StrIndexChar(text, ':', SSF_SearchBackwards);
    if (bracketed && !end.exists) return false;
    if (colon.exists && (!bracketed || colon.value > end.value)) {
        // scp's colon before a folder is no port's.
        if (colon.value + 1 < text.length) port = StrFrom(text, colon.value + 1);
        else if (!folder.length) return false;
        text = StrFromTo(text, 0, (i64)colon.value);
    }
    if (bracketed) {
        if (end.value + 1 != text.length || end.value < 3) return false;
        for (u64 i = 1; i < end.value; ++i) {
            u8 c = Prog__FoldAscii((u8)text.value[i]);
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || c == ':' || c == '.')) return false;
        }
    } else if (!Prog__ServerNameValid(text, true)) {
        return false;
    }
    if ((user.length || at.exists) && !Prog__ServerNameValid(user, false)) return false;
    u32 number = 0;
    if (port.length && !Prog__ServerPort(port, &number)) return false;
    address->host = StrCopy(arena, text);
    address->user = StrCopy(arena, user);
    address->port = number == 22 ? 0 : number;
    address->portNamed = number != 0;
    address->keyFile = StrCopy(arena, address->keyFile);
    address->folder = scheme ? Prog_PercentDecoded(arena, folder) : StrCopy(arena, folder);
    while (address->folder.length > 1 && address->folder.value[address->folder.length - 1] == '/') --address->folder.length;
    Prog__ServerNameRoot(arena, address);
    return true;
}

// The server's address without its scheme, as a person writes it: "deploy@web.example.org:2222".
function String Prog_ServerShown(String root)
{
    return Prog__StartsFolded(root, S("sftp://")) ? StrFrom(root, 7) : root;
}

// ~/.ssh/config.

// The next word of a line of ssh's settings, which quotes may hold together, or an empty one at the line's end or a comment.
function String Prog__SshWord(String *line)
{
    while (line->length && (line->value[0] == ' ' || line->value[0] == '\t' || line->value[0] == '=')) *line = StrFrom(*line, 1);
    if (!line->length || line->value[0] == '#') return (String){0};
    b32 quoted = line->value[0] == '"';
    if (quoted) *line = StrFrom(*line, 1);
    u64 end = 0;
    while (end < line->length && (quoted ? line->value[end] != '"' : line->value[end] != ' ' && line->value[end] != '\t' && line->value[end] != '=')) ++end;
    String word = StrFromTo(*line, 0, (i64)end);
    *line = StrFrom(*line, Min(end + 1, line->length));
    return word;
}

// Reads the hosts the ssh settings `text` name into `hosts`, those without a pattern, each with the first name, user and port its block gives; the
// files it includes are in `includes`.
function void Prog_ParseSshHosts(Arena *arena, String text, Prog_SshHosts *hosts, ArrayStr *includes)
{
    ArrayStr lines = StrSplit(arena, text, '\n');
    u32 first = hosts->count, count = hosts->count;
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        String key = Prog__SshWord(&line);
        if (Prog__EqualFolded(key, S("Host")) || Prog__EqualFolded(key, S("Match"))) {
            first = count = hosts->count;
            if (Prog__EqualFolded(key, S("Match"))) continue;
            for (String name = Prog__SshWord(&line); name.length && hosts->count < Prog_MaxSshHosts; name = Prog__SshWord(&line)) {
                // A pattern is no server's name, nor is what ssh would take only from a command line.
                if (!Prog__ServerNameValid(name, true)) continue;
                b32 known = false;
                for (u32 h = 0; h < hosts->count && !known; ++h) known = StrIsEqual(hosts->v[h].name, name);
                if (known) continue;
                hosts->v[hosts->count++] = (Prog_SshHost){ .name = StrCopy(arena, name) };
            }
            count = hosts->count;
            continue;
        }
        if (Prog__EqualFolded(key, S("Include"))) {
            for (String path = Prog__SshWord(&line); path.length; path = Prog__SshWord(&line)) ArrayPush(arena, *includes, StrCopy(arena, path));
            continue;
        }
        b32 host = Prog__EqualFolded(key, S("HostName")), user = Prog__EqualFolded(key, S("User")), port = Prog__EqualFolded(key, S("Port"));
        if (!host && !user && !port) continue;
        String value = Prog__SshWord(&line);
        u32 number = 0;
        port = port && Prog__ServerPort(value, &number);
        for (u32 h = first; h < count && value.length; ++h) {
            Prog_SshHost *at = &hosts->v[h];
            // The first value counts, as for ssh. "%h" is the name itself.
            if (host && !at->host.length) at->host = StrIsEqual(value, S("%h")) ? at->name : StrCopy(arena, value);
            if (user && !at->user.length) at->user = StrCopy(arena, value);
            if (port && !at->port) at->port = number;
        }
    }
}

// A path typed or written with the system's separators, with Lantern's.
function String Prog__Slashes(Arena *arena, String path)
{
    String result = StrCopy(arena, path);
    b32 back = P_NativePath(arena, S("/")).value[0] != '/';
    for (u64 i = 0; back && i < result.length; ++i) if (result.value[i] == '\\') ((char *)result.value)[i] = '/';
    return result;
}

// Reads the hosts of the ssh settings in the folder `folder`, usually ~/.ssh, with those of the files they include.
function void Prog_ReadSshHosts(Arena *arena, String folder, Prog_SshHosts *hosts)
{
    hosts->v = ArenaPushArray(arena, Prog_MaxSshHosts, Prog_SshHost);
    hosts->count = 0;
    ArrayStr files = {0};
    ArrayPush(arena, files, Prog_JoinPath(arena, folder, S("config")));
    for (u64 f = 0; f < files.header.count && f < 32; ++f) {
        String text = {0};
        if (!P_ReadFile(arena, files.v[f], &text)) continue;
        ArrayStr includes = {0};
        Prog_ParseSshHosts(arena, text, hosts, &includes);
        for (u64 i = 0; i < includes.header.count; ++i) {
            // In the user's settings a path that names no root is taken from ~/.ssh.
            String path = Prog__Slashes(arena, includes.v[i]);
            if (path.length > 1 && path.value[0] == '~' && path.value[1] == '/') path = Prog_JoinPath(arena, Prog_ParentPath(folder), StrFrom(path, 2));
            b32 rooted = (path.length && path.value[0] == '/') || (path.length > 1 && path.value[1] == ':');
            if (!rooted) path = Prog_JoinPath(arena, folder, path);
            String name = Prog_EntryLeaf(path), parent = Prog_ParentPath(path);
            Index star = StrIndexChar(name, '*', SSF_None);
            if (!star.exists) {
                ArrayPush(arena, files, path);
                continue;
            }
            // A folder's files, as "config.d/*" names them.
            String before = StrFromTo(name, 0, (i64)star.value), after = StrFrom(name, star.value + 1);
            P_DirectoryResult listed = P_EnumerateDirectory(arena, parent, NULL);
            for (u64 n = 0; n < listed.files.header.count; ++n) {
                String file = listed.files.v[n].name;
                if (listed.files.v[n].kind == P_FileKind_Directory || file.length < before.length + after.length || (file.length && file.value[0] == '.' && !before.length)) continue;
                if (!StrIsEqual(StrFromTo(file, 0, (i64)before.length), before) || !StrIsEqual(StrFrom(file, file.length - after.length), after)) continue;
                ArrayPush(arena, files, Prog_JoinPath(arena, parent, file));
            }
        }
    }
}

// Reads the hosts of ~/.ssh/config in a job, for the dialog that connects to a server and Go To to offer.
function void Prog_RefreshSshHosts(Prog_State *state)
{
    if (state->sshJob) return;
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_SshHosts;
    input->path = StrCopy(&job->arena, state->sshFolder);
    job->input = input;
    state->sshJob = job;
    P_JobSubmit(job);
}

// The job's part: from the folder given or LANTERN_SSH_DIR names, as in tests, or from .ssh in the user's home.
function void Prog__SshHostsJob(P_Job *job)
{
    const Prog_JobInput *input = job->input;
    Prog_SshHosts *result = ArenaPushStruct(&job->arena, Prog_SshHosts);
    String folder = input->path.length ? input->path : Prog__Slashes(&job->arena, P_EnvironmentValue(&job->arena, S("LANTERN_SSH_DIR")));
    if (!folder.length) {
        String home = Prog_HomePath(&job->arena);
        if (home.length) folder = Prog_JoinPath(&job->arena, home, S(".ssh"));
    }
    if (folder.length) Prog_ReadSshHosts(&job->arena, folder, result);
    job->result = result;
}

// The list of servers.

// The server whose root is `address`'s, or NULL for one not known.
function Prog_Server *Prog_ServerOf(Prog_State *state, String address)
{
    String root = Prog_ServerRoot(address);
    for (u32 i = 0; i < state->serverCount; ++i) if (StrIsEqual(state->servers[i].root, root)) return &state->servers[i];
    return NULL;
}

// The drive GVFS mounted `server` as, whose path its folders are under, on Linux; NULL on Windows, where a server's paths are its address.
function const P_Place *Prog_ServerMount(const Prog_State *state, const Prog_Server *server)
{
    for (u64 i = 0; i < state->drives.header.count; ++i) {
        if (state->drives.v[i].remote.length > 7 && StrIsEqual(state->drives.v[i].remote, server->root)) return &state->drives.v[i];
    }
    return NULL;
}

// Whether the drive at `index` is a server the sidebar shows by its own row.
function b32 Prog_DriveIsServer(const Prog_State *state, u64 index)
{
    String remote = index < state->drives.header.count ? state->drives.v[index].remote : (String){0};
    if (!Prog__StartsFolded(remote, S("sftp://"))) return false;
    for (u32 i = 0; i < state->serverCount; ++i) if (state->servers[i].saved && StrIsEqual(state->servers[i].root, remote)) return true;
    return false;
}

// How the connection to `server` is.
function P_ServerState Prog_ServerStateOf(const Prog_State *state, const Prog_Server *server)
{
    if (server->job) return P_ServerState_Connecting;
    P_ServerState result = P_ServerStateOf(server->root);
    return result == P_ServerState_Off && Prog_ServerMount(state, server) ? P_ServerState_On : result;
}

// Whether `server`, which is not in the list, is being connected to and will be.
function b32 Prog__ServerArriving(const Prog_Server *server) { return server->opens && Prog__StartsFolded(server->root, S("sftp://")); }

// The path the row of `server` opens: its folder, or the address to connect to while that is not known.
function String Prog_ServerPath(Prog_State *state, const Prog_Server *server)
{
    if (server->home.length && Prog_ServerStateOf(state, server) == P_ServerState_On) return server->home;
    return server->folder.length ? StrFormat(&state->frameArena, "%S%S", server->root, server->folder) : server->root;
}

// The server `index` of those the sidebar shows, the saved ones and one being connected to, or NULL past the last.
function Prog_Server *Prog_SavedServer(Prog_State *state, u64 index)
{
    for (u32 i = 0; i < state->serverCount; ++i) if ((state->servers[i].saved || Prog__ServerArriving(&state->servers[i])) && !index--) return &state->servers[i];
    return NULL;
}

// Writes the texts of `server` anew, in an arena of their own.
function void Prog__ServerSet(Prog_Server *server, String root, String folder, String name, String keyFile)
{
    Arena fresh = {0};
    server->root = StrCopy(&fresh, root);
    server->folder = StrCopy(&fresh, folder);
    server->name = StrCopy(&fresh, name);
    server->keyFile = StrCopy(&fresh, keyFile);
    server->home = StrCopy(&fresh, server->home);
    ArenaRelease(&server->arena);
    server->arena = fresh;
}

function void Prog__ServerForgetPassword(Prog_Server *server)
{
    MemZero((char *)server->password.value, server->password.length);
    server->password = (String){0};
}

// Lets go of what the attempts to connect to `server` kept: what the user answered, and what the server last wanted.
function void Prog__ServerSettle(Prog_Server *server)
{
    for (u32 i = 0; i < server->answerCount; ++i) MemZero((char *)server->answers[i].answer.value, server->answers[i].answer.length);
    Prog__ServerForgetPassword(server);
    ArenaRelease(&server->loginArena);
    ArenaRelease(&server->replyArena);
    server->answerCount = 0;
    server->trusted = (String){0};
    server->remember = server->typed = false;
    server->reply = (P_ServerReply){0};
    server->waiting = false;
}

function void Prog__ServerDrop(Prog_State *state, u32 index)
{
    Prog_Server *server = &state->servers[index];
    if (server->job) P_RequestCancel(&server->job->cancelToken);
    Prog__ServerSettle(server);
    ArenaRelease(&server->arena);
    ArenaRelease(&server->openArena);
    --state->serverCount;
    MemMove(server, server + 1, (state->serverCount - index) * sizeof(*server));
    state->servers[state->serverCount] = (Prog_Server){0};
}

// The server of `address`, made known when it is not: one neither saved nor in use makes room. NULL when all are in use.
function Prog_Server *Prog__ServerMake(Prog_State *state, String address)
{
    Prog_Server *server = Prog_ServerOf(state, address);
    if (server) return server;
    for (u32 i = 0; i < state->serverCount && state->serverCount >= Prog_MaxServers; ++i) {
        if (!state->servers[i].saved && Prog_ServerStateOf(state, &state->servers[i]) == P_ServerState_Off) Prog__ServerDrop(state, i--);
    }
    if (state->serverCount >= Prog_MaxServers) return NULL;
    server = &state->servers[state->serverCount++];
    *server = (Prog_Server){0};
    String root = Prog_ServerRoot(address), name = Prog_ServerShown(root);
    // By its host's name, which is the one ~/.ssh/config gives it, or with its user when another server goes by that.
    Prog_ServerAddress parts = {0};
    if (Prog_ParseServer(&state->frameArena, root, &parts)) {
        name = parts.host;
        for (u32 i = 0; i + 1 < state->serverCount; ++i) if (StrIsEqual(state->servers[i].name, parts.host)) name = Prog_ServerShown(root);
    }
    Prog__ServerSet(server, root, (String){0}, name, (String){0});
    return server;
}

// Writes the saved servers to Servers.conf, a line each: the name, the address and the key's file, a tab apart.
function void Prog_SaveServers(Prog_State *state)
{
    ArrayStr lines = {0};
    for (u32 i = 0; i < state->serverCount; ++i) {
        const Prog_Server *server = &state->servers[i];
        if (server->saved) ArrayPush(&state->frameArena, lines, StrFormat(&state->frameArena, "%S\t%S%S\t%S", server->name, server->root, server->folder, server->keyFile));
    }
    Prog__SaveList(state, Prog_ServersFile, lines);
}

function void Prog__LoadServers(Prog_State *state)
{
    Arena arena = {0};
    ArrayStr lines = {0};
    b32 found = false;
    Prog__LoadList(state, Prog_ServersFile, &arena, &lines, &found);
    for (u64 l = 0; l < lines.header.count && state->serverCount < Prog_MaxServers; ++l) {
        ArrayStr fields = StrSplit(&arena, lines.v[l], '\t');
        String address = fields.header.count > 1 ? fields.v[1] : fields.v[0];
        // Written by hand, a line can be the address alone.
        Prog_ServerAddress parts = {0};
        if (!Prog_ParseServer(&arena, Prog_ServerRoot(address), &parts) || Prog_ServerOf(state, parts.root)) continue;
        String folder = StrFrom(address, Prog_ServerRoot(address).length);
        if (!Prog__SchemeLength(address)) Prog_ParseServer(&arena, address, &parts), folder = parts.folder;
        Prog_Server *server = Prog__ServerMake(state, parts.root);
        if (!server) break;
        server->saved = true;
        Prog__ServerSet(server, parts.root, folder, fields.header.count > 1 && fields.v[0].length ? fields.v[0] : server->name, fields.header.count > 2 ? fields.v[2] : (String){0});
    }
    ArenaRelease(&arena);
}

function void Prog_ReleaseServers(Prog_State *state)
{
    while (state->serverCount) Prog__ServerDrop(state, state->serverCount - 1);
    for (u32 i = 0; i < CArrayCount(state->serverFields); ++i) MemZero(&state->serverFields[i], sizeof(state->serverFields[i]));
    ArenaRelease(&state->serverAskArena);
    ArenaRelease(&state->sshArena);
}

// Connecting.

// Starts connecting to `server`. An attempt the user did not ask for opens no dialog: what it wants is told where the folder would show.
function void Prog__ServerConnect(Prog_State *state, Prog_Server *server, b32 asks)
{
    server->asks |= (b8)asks;
    server->parted = false;
    if (server->job) return;
    P_Job *job = P_JobCreate(&state->toolJobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    P_ServerLogin *login = ArenaPushStruct(&job->arena, P_ServerLogin);
    P_ServerAnswer *answers = ArenaPushArray(&job->arena, Prog_MaxServerAnswers, P_ServerAnswer);
    for (u32 i = 0; i < server->answerCount; ++i) {
        answers[i] = (P_ServerAnswer){ StrCopy(&job->arena, server->answers[i].question), StrCopy(&job->arena, server->answers[i].answer) };
    }
    String folder = server->opens ? StrFrom(server->openFolder, Prog_ServerRoot(server->openFolder).length) : server->folder;
    *login = (P_ServerLogin){
        .address = StrFormat(&job->arena, "%S%S", server->root, folder), .keyFile = StrCopy(&job->arena, server->keyFile), .answers = answers,
        .answerCount = server->answerCount, .trusted = StrCopy(&job->arena, server->trusted), .remember = server->remember, .again = server->lost,
    };
    input->kind = Prog_JobKind_Mount;
    input->login = login;
    input->name = StrCopy(&job->arena, server->root);
    job->input = input;
    server->job = job;
    server->startedAt = PlatformNowMicroseconds();
    P_JobSubmit(job);
}

// Connects to the server of `address`, asking what it wants to know, and then shows its folder in the current panel, or in a tab of its own.
function void Prog_OpenServer(Prog_State *state, String address, String keyFile, b32 inTab)
{
    Prog_Server *server = Prog__ServerMake(state, address);
    if (!server) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("servers.full"), Tr("No room for another server"), Tr("Remove a server from the list to connect to one more."));
        return;
    }
    if (keyFile.length && !StrIsEqual(keyFile, server->keyFile)) Prog__ServerSet(server, server->root, server->folder, server->name, keyFile);
    ArenaClear(&server->openArena);
    server->openFolder = StrCopy(&server->openArena, address);
    server->openPanel = Prog__PanelId(state);
    server->openInTab = (b8)inTab;
    server->opens = true;
    // An attempt under way goes to where it was asked to; one that waits for an answer asks again.
    if (!server->job) Prog__ServerSettle(server);
    Prog__ServerConnect(state, server, true);
    // The sidebar's row shows it, when there is one to see.
    if (state->sidebarHidden) Prog_Notify(state, Prog_NoticeKind_Info, S("server.connecting"), StrFormat(&state->frameArena, TrF("Connecting to %S"), server->name), (String){0});
}

// Whether a panel shows a folder on `server`, or something saved in one of its files waits to be sent there.
function b32 Prog__ServerShows(Prog_State *state, const Prog_Server *server)
{
    b32 result = Prog__OpenedWaits(state, server->root);
    u32 panel = state->currentPanel;
    for (u32 p = 0; p < state->panelCount && !result; ++p) {
        Prog__UsePanel(state, p);
        result = P_IsServerPath(state->directory.path) && StrIsEqual(Prog_ServerRoot(state->directory.path), server->root);
    }
    Prog__UsePanel(state, panel);
    return result;
}

// Lists the folders of `server` the panels show again.
function void Prog__ServerReload(Prog_State *state, const Prog_Server *server)
{
    String root = server->root;
    u32 panel = state->currentPanel;
    for (u32 p = 0; p < state->panelCount; ++p) {
        Prog__UsePanel(state, p);
        if (P_IsServerPath(state->directory.path) && StrIsEqual(Prog_ServerRoot(state->directory.path), root)) Prog_Reload(state);
    }
    Prog__UsePanel(state, panel);
}

// A listing found its server not connected: it is connected to without asking, unless the user ended the connection or it waits for an answer.
function void Prog__ServerWanted(Prog_State *state, String path)
{
    Prog_Server *server = Prog__ServerMake(state, path);
    if (!server || server->job || server->parted || server->waiting || server->retryAt) return;
    Prog__ServerConnect(state, server, false);
}

// Whether the user ended the connection to the server `path` is on.
function b32 Prog_ServerParted(Prog_State *state, String path)
{
    const Prog_Server *server = Prog_ServerOf(state, path);
    return server && server->parted;
}

// The dialogs.

function void Prog__ServerCloseAsk(Prog_State *state)
{
    for (u32 i = 0; i < CArrayCount(state->serverFields); ++i) MemZero(&state->serverFields[i], sizeof(state->serverFields[i]));
    ArenaRelease(&state->serverAskArena);
    state->serverAsk = Prog_ServerAsk_None;
    state->serverAsked = state->serverError = (String){0};
    state->serverField = state->serverPick = 0;
    state->serverRemember = false;
    state->serverWrong = 0;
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
    b32 edit = state->serverAsk == Prog_ServerAsk_Edit, connect = state->serverAsk == Prog_ServerAsk_Connect;
    // Connecting, a key is the exception, whose box comes once one is chosen.
    b32 key = P_ServerTakesKeys() && (edit || (connect && (state->serverFields[Prog_ServerField_Key].length || state->serverField == Prog_ServerField_Key)));
    b32 shown[Prog_ServerField_Count] = {
        [Prog_ServerField_Name] = edit, [Prog_ServerField_Address] = edit || connect, [Prog_ServerField_Port] = edit || connect, [Prog_ServerField_User] = edit || connect,
        [Prog_ServerField_Password] = connect || state->serverAsk == Prog_ServerAsk_Password, [Prog_ServerField_Key] = key,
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
    while (at + 1 < count && fields[at] != state->serverField) ++at;
    if (state->serverField == Prog_ServerField_Address) Prog__ServerSpread(state);
    state->serverField = fields[(at + (step < 0 ? count - 1 : 1)) % count];
    Prog__SelectAll(&state->serverFields[state->serverField]);
}

// The host of ~/.ssh/config called `name`, or NULL.
function const Prog_SshHost *Prog__SshHostOf(const Prog_State *state, String name)
{
    for (u32 i = 0; i < state->sshHosts.count; ++i) if (StrIsEqual(state->sshHosts.v[i].name, name)) return &state->sshHosts.v[i];
    return NULL;
}

// Hands what the address box holds past the server's name and its folder, as an address pasted whole does, to the boxes for it, and fills in
// what ~/.ssh/config says of a server it names. What is no address stays as it is, to be typed on.
function void Prog__ServerSpread(Prog_State *state)
{
    Arena *frame = &state->frameArena;
    Prog_TextEdit *address = &state->serverFields[Prog_ServerField_Address], *port = &state->serverFields[Prog_ServerField_Port], *user = &state->serverFields[Prog_ServerField_User];
    Prog_ServerAddress parts = {0};
    if (!Prog_ParseServer(frame, Prog_EditText(address), &parts)) return;
    String rest = StrFormat(frame, "%S%S", parts.host, parts.folder);
    if (!StrIsEqual(rest, Prog_EditText(address))) Prog__SetEdit(address, rest);
    if (parts.portNamed) Prog__SetEdit(port, StrFormat(frame, "%u", parts.port ? parts.port : 22));
    if (parts.user.length) Prog__SetEdit(user, parts.user);
    if (parts.keyFile.length) Prog__SetEdit(&state->serverFields[Prog_ServerField_Key], parts.keyFile);
    const Prog_SshHost *known = Prog__SshHostOf(state, parts.host);
    if (known && known->port && (!port->length || StrIsEqual(Prog_EditText(port), S("22")))) Prog__SetEdit(port, StrFormat(frame, "%u", known->port));
    if (known && !user->length) Prog__SetEdit(user, known->user);
}

// The server's address the boxes hold together; false with the box marked that is wrong.
function b32 Prog__ServerTyped(Prog_State *state, Prog_ServerAddress *address)
{
    Prog__ServerSpread(state);
    Arena *frame = &state->frameArena;
    const Prog_TextEdit *fields = state->serverFields;
    String typed = Prog__TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Address]));
    // An address of another scheme, as "smb://nas/share", goes to the system as it is, which knows it on Linux and says so on Windows.
    b32 other = state->serverAsk == Prog_ServerAsk_Connect && Prog_IsServerAddress(typed) && !Prog__StartsFolded(typed, S("sftp:")) && !Prog__StartsFolded(typed, S("ssh:"));
    String port = Prog__TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Port])), user = Prog__TrimSpaces(Prog_EditText(&fields[Prog_ServerField_User]));
    u32 number = 22, wrong = 0;
    if (!Prog_ParseServer(frame, typed, address) && !other) wrong = Prog_ServerField_Address;
    else if (port.length && !Prog__ServerPort(port, &number)) wrong = Prog_ServerField_Port;
    else if (user.length && !Prog__ServerNameValid(user, false)) wrong = Prog_ServerField_User;
    if (wrong) {
        state->serverWrong = (u8)wrong;
        state->serverField = wrong;
        return false;
    }
    if (other) {
        String root = Prog_ServerRoot(typed);
        u64 scheme = Prog__SchemeLength(root);
        b32 names = user.length && !StrIndexChar(root, '@', SSF_None).exists;
        *address = (Prog_ServerAddress){ .folder = StrCopy(frame, StrFrom(typed, root.length)) };
        address->root = StrFormat(frame, "%S%S%s%S", StrFromTo(root, 0, (i64)scheme), names ? user : (String){0}, names ? "@" : "", StrFrom(root, scheme));
        return true;
    }
    address->user = StrCopy(frame, user);
    address->port = number == 22 ? 0 : number;
    address->keyFile = Prog__Slashes(frame, Prog__TrimSpaces(Prog_EditText(&fields[Prog_ServerField_Key])));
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
    Prog__SetEdit(&state->serverFields[Prog_ServerField_Port], S("22"));
    Prog__SetEdit(&state->serverFields[Prog_ServerField_Address], Prog_ServerShown(address));
    Prog__SetEdit(&state->serverFields[Prog_ServerField_Key], P_NativePath(&state->frameArena, keyFile));
    Prog__ServerSpread(state);
}

// Opens the dialog that connects to a server, filled in with `address` when there is one.
function void Prog__ServerForm(Prog_State *state, String address, String keyFile)
{
    Prog_CloseMenu(state);
    state->paletteOpen = state->gotoApart = false;
    Prog__ServerCloseAsk(state);
    state->serverAsk = Prog_ServerAsk_Connect;
    state->serverField = Prog_ServerField_Address;
    Prog__ServerFill(state, address, keyFile);
    Prog__SelectAll(&state->serverFields[Prog_ServerField_Address]);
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
    state->settingsOpen = false;
    Prog_OpenServer(state, StrFormat(&state->frameArena, "%S%S", parts.root, parts.folder), parts.keyFile, false);
    Prog_Server *server = Prog_ServerOf(state, parts.root);
    if (server) {
        server->password = StrCopy(&server->loginArena, Prog_EditText(&state->serverFields[Prog_ServerField_Password]));
        server->remember = state->serverRemember;
        server->typed = true;
    }
    return true;
}

// Connects to the host `index` of ~/.ssh/config, which knows the rest itself.
function void Prog_ConnectSshHost(Prog_State *state, u64 index)
{
    if (state->serverAsk != Prog_ServerAsk_Connect || index >= state->sshHosts.count) return;
    Prog__SetEdit(&state->serverFields[Prog_ServerField_User], (String){0});
    Prog__ServerFill(state, state->sshHosts.v[index].name, (String){0});
    Prog__ServerAnswer(state, 1);
}

// Asks the user what `server` last wanted to know.
function void Prog__ServerAskUser(Prog_State *state, Prog_Server *server)
{
    const P_ServerReply *reply = &server->reply;
    if (reply->need == P_ServerNeed_None) return;
    // The box stays as it is for a password that was wrong, which is selected to type over.
    b32 again = state->serverAsk == Prog_ServerAsk_Password && StrIsEqual(state->serverAsked, server->root) && reply->need == P_ServerNeed_Answer;
    if (!again) {
        Prog__ServerCloseAsk(state);
        state->serverAsked = StrCopy(&state->serverAskArena, server->root);
        state->serverAsk = reply->need == P_ServerNeed_Trust ? Prog_ServerAsk_Trust : reply->need == P_ServerNeed_NewKey ? Prog_ServerAsk_NewKey
                         : reply->need == P_ServerNeed_Key ? Prog_ServerAsk_Key : Prog_ServerAsk_Password;
        state->serverField = Prog_ServerField_Password;
        state->serverRemember = server->remember;
        // Nothing else is open behind it.
        Prog_CloseMenu(state);
        state->paletteOpen = state->gotoApart = false;
        PlatformWindowFlash();
    }
    state->serverWrong = reply->refused ? Prog_ServerField_Password : 0;
    Prog__SelectAll(&state->serverFields[Prog_ServerField_Password]);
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
function void Prog__ServerAnswer(Prog_State *state, u32 answer)
{
    Prog_Server *server = state->serverAsk ? Prog_ServerOf(state, state->serverAsked) : NULL;
    u32 ask = state->serverAsk;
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
        String typed = Prog_EditText(&state->serverFields[Prog_ServerField_Password]);
        if (!typed.length || !Prog__ServerKeepAnswer(server, typed)) return;
        server->remember = state->serverRemember;
        state->serverWrong = 0;
    }
    server->waiting = false;
    Prog__ServerConnect(state, server, true);
}

// Asks for what the list keeps of `server`.
function void Prog_EditServer(Prog_State *state, const Prog_Server *server)
{
    Prog_CloseMenu(state);
    state->paletteOpen = false;
    Prog__ServerCloseAsk(state);
    state->serverAsk = Prog_ServerAsk_Edit;
    state->serverAsked = StrCopy(&state->serverAskArena, server->root);
    Prog__SetEdit(&state->serverFields[Prog_ServerField_Name], server->name);
    Prog__SelectAll(&state->serverFields[Prog_ServerField_Name]);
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
        state->serverWrong = state->serverField = Prog_ServerField_Address;
        return false;
    }
    String name = Prog__TrimSpaces(Prog_EditText(&state->serverFields[Prog_ServerField_Name]));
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
        for (u32 i = 0; i < state->serverCount; ++i) if (&state->servers[i] == other) { Prog__ServerDrop(state, i); break; }
        server = Prog_ServerOf(state, root);
        if (!server) return true;
    }
    if (!StrIsEqual(server->folder, parts.folder)) server->home = (String){0};
    Prog__ServerSet(server, parts.root, parts.folder, name, parts.keyFile);
    Prog_SaveServers(state);
    return true;
}

// Asks for a key's file with the system's dialog, for the dialog about a server.
function void Prog_PickServerKey(Prog_State *state)
{
    if (state->serverKeyJob) return;
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_PickKey;
    input->name = StrCopy(&job->arena, Tr("Choose the private key"));
    input->path = StrCopy(&job->arena, Tr("Keys"));
    job->input = input;
    state->serverKeyJob = job;
    P_JobSubmit(job);
}

// A key's file was chosen: it goes into the box for it, or the server that wants one is connected to with it.
function void Prog__ServerKeyPicked(Prog_State *state, String path)
{
    if (state->serverAsk == Prog_ServerAsk_Edit || state->serverAsk == Prog_ServerAsk_Connect) {
        Prog__SetEdit(&state->serverFields[Prog_ServerField_Key], P_NativePath(&state->frameArena, path));
        return;
    }
    Prog_Server *server = state->serverAsk ? Prog_ServerOf(state, state->serverAsked) : NULL;
    if (!server || server->job) return;
    Prog__ServerSet(server, server->root, server->folder, server->name, path);
    if (server->saved) Prog_SaveServers(state);
    Prog__ServerCloseAsk(state);
    server->waiting = false;
    Prog__ServerConnect(state, server, true);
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
    state->drivesChanged = true;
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
    String text = Prog__TrimSpaces(question);
    *who = (String){0};
    Index owner = StrIndexStr(text, S("'s password:"), SSF_None);
    if (owner.exists) {
        *who = StrFromTo(text, 0, (i64)owner.value);
        return true;
    }
    Index end = text.length && text.value[0] == '(' ? StrIndexStr(text, S(") "), SSF_None) : (Index){0};
    if (end.exists) *who = StrFromTo(text, 1, (i64)end.value), text = StrFrom(text, end.value + 2);
    return Prog__EqualFolded(text, S("password:")) || Prog__StartsFolded(text, S("password for "));
}

// Takes the end of an attempt to connect in.
function void Prog__ServerReplied(Prog_State *state, P_Job *job)
{
    const Prog_JobInput *input = job->input;
    Prog_Server *server = Prog_ServerOf(state, input->name);
    // One given up, as its server was removed or changed meanwhile.
    if (!server || server->job != job) return;
    server->job = NULL;
    Arena *frame = &state->frameArena;
    const P_ServerReply *reply = job->result;
    b32 asked = state->serverAsk && StrIsEqual(state->serverAsked, server->root) && state->serverAsk != Prog_ServerAsk_Edit;
    if (!reply || P_IsCancelled(&job->cancelToken)) {
        if (asked) Prog__ServerCloseAsk(state);
        Prog__ServerSettle(server);
        server->opens = server->asks = false;
        server->parted = !server->lost;
        return;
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
        if (opens && !server->saved && Prog__StartsFolded(server->root, S("sftp://"))) {
            server->saved = true;
            Prog_SaveServers(state);
        }
        if (again && !opens) Prog_Notify(state, Prog_NoticeKind_Info, S("server.back"), StrFormat(frame, TrF("Connected to %S again"), server->name), (String){0});
        state->drivesChanged = true;
        // Its folders already shown come back, and the one asked for opens where it was asked.
        Prog__ServerReload(state, server);
        u32 panel = opens ? Prog_PanelIndex(state, openPanel) : UINT32_MAX;
        if (opens) {
            u32 current = state->currentPanel;
            Prog__UsePanel(state, panel == UINT32_MAX ? state->activePanel : panel);
            state->settingsOpen = false;
            if (inTab) Prog_OpenTab(state, reply->folder, state->activeTab + 1, true);
            else if (!StrIsEqual(state->directory.path, reply->folder)) Prog_RequestDirectory(state, reply->folder, true, 0);
            Prog__UsePanel(state, current);
        }
        return;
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
            Prog__ServerConnect(state, server, true);
        } else if (server->asks) {
            Prog__ServerAskUser(state, server);
        }
        return;
    }
    if (asked) Prog__ServerCloseAsk(state);
    // Asked for, its failure is told of, in the dialog that asked for it, where what was typed can be put right; else it is told where the
    // folder would show, which has it tried again a while later.
    b32 device = StrIsEqual(StrFromTo(server->root, 0, 5), S("/dev/"));
    if (server->asks && server->typed && !state->serverAsk) {
        Prog__ServerForm(state, server->openFolder, server->keyFile);
        Prog__SetEdit(&state->serverFields[Prog_ServerField_Password], server->password);
        Prog__ServerForgetPassword(server);
        state->serverRemember = server->remember;
        state->serverError = StrCopy(&state->serverAskArena, reply->error.message);
        PlatformWindowFlash();
    } else if (server->asks) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("mount.failed"), StrFormat(frame, device ? TrF("Couldn't mount %S") : TrF("Couldn't connect to %S"), server->name),
                    Prog_Tr(reply->error.message));
    }
    server->opens = server->asks = false;
    if (Prog__ServerShows(state, server)) server->retryAt = PlatformNowMicroseconds() + Prog__ServerRetrySeconds(++server->tries) * 1000000;
}

// Each frame: sees connections go, and makes them again while a panel shows one of their folders, a while apart that grows.
function b32 Prog_ServersTick(Prog_State *state, u64 now)
{
    b32 changed = false;
    for (u32 i = 0; i < state->serverCount; ++i) {
        Prog_Server *server = &state->servers[i];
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
        Prog__ServerConnect(state, server, false);
        changed = true;
    }
    return changed;
}

// The hosts of ~/.ssh/config the dialog that connects offers, by their places in sshHosts: those not in the list yet whose name or address
// has what is typed as the address in it, `most` of them at the most; the result counts all there are.
function u32 Prog_SshMatches(Prog_State *state, u32 *found, u32 most)
{
    String text = Prog__TrimSpaces(Prog_EditText(&state->serverFields[Prog_ServerField_Address]));
    u32 count = 0;
    for (u32 i = 0; i < state->sshHosts.count; ++i) {
        const Prog_SshHost *host = &state->sshHosts.v[i];
        const Prog_Server *known = Prog_ServerOf(state, StrFormat(&state->frameArena, "sftp://%S", host->name));
        if ((known && known->saved) || (text.length && !Prog__ContainsFolded(host->name, text) && !Prog__ContainsFolded(host->host, text))) continue;
        if (count < most) found[count] = i;
        ++count;
    }
    return count;
}

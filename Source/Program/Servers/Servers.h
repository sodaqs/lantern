#pragma once

// Folders on servers, over SFTP.

#define Prog_MaxServers 32
#define Prog_MaxServerAnswers 8
#define Prog_MaxSshHosts 256
#define Prog_ShownSshHosts 5  // the hosts of ~/.ssh/config the dialog that connects shows at once

// A server's address taken apart, as "sftp://user@host:port/folder". The root is the address without its folder, which names the server.
typedef struct Prog_ServerAddress {
    String root, folder, user, host, keyFile;
    u32 port;       // 0 when it names none, or the usual 22
    b32 portNamed;  // it names one, 22 too
} Prog_ServerAddress;

// A server ~/.ssh/config names: the name it gives it, and the host, the user and the port it stands for, empty and 0 where it gives none.
typedef struct Prog_SshHost {
    String name, host, user;
    u32 port;
} Prog_SshHost;

typedef struct Prog_SshHosts { Prog_SshHost *v; u32 count; } Prog_SshHosts;

// What the dialog about a server is for.
typedef enum Prog_ServerAsk {
    Prog_ServerAsk_None,
    Prog_ServerAsk_Trust,     // whether a server seen for the first time is the right one, by its key's fingerprint
    Prog_ServerAsk_NewKey,    // likewise for one whose key is not the one known
    Prog_ServerAsk_Password,  // what the server asks, such as a password
    Prog_ServerAsk_Key,       // it lets in only with a key, and knows none of the user's
    Prog_ServerAsk_Edit,      // the server's name, address, port, user and key's file
    Prog_ServerAsk_Connect,   // which server to connect to: likewise, with the password, for one not known yet
    Prog_ServerAsk_Count,
} Prog_ServerAsk;

// The boxes of the dialog about a server, of which it shows those it needs, in this order.
typedef enum Prog_ServerField {
    Prog_ServerField_Name,
    Prog_ServerField_Address,  // the server's name or number, with the folder to open after it
    Prog_ServerField_Port,
    Prog_ServerField_User,
    Prog_ServerField_Password,
    Prog_ServerField_Key,
    Prog_ServerField_Count,
} Prog_ServerField;

// A server Lantern connects to: one of the list in Servers.conf, which the sidebar's Storage shows, or one a folder shown is on.
typedef struct Prog_Server {
    Arena arena;
    String root;       // "sftp://user@host:port", which names it
    String folder;     // the folder it opens in, "/var/www"; empty for the one the server starts in
    String name;
    String keyFile;    // a private key to log in with, over those ssh finds itself
    String home;       // the folder it opens in, as the last connection found it
    b8 saved;          // in the list
    b8 asks;           // the user asked for the attempt under way, whose questions show at once
    b8 waiting;        // the last attempt wants an answer nobody gave yet
    b8 parted;         // the user ended the connection, which is not made again on its own
    b8 wasOn, lost;    // it was connected in this run; and lost the connection since
    b8 remember;
    enum8(P_ServerState) shown;  // as the last frame drew it
    u32 tries;         // how often connecting again failed since it was lost
    u64 retryAt;       // when the next attempt is made, 0 for none
    u64 startedAt;     // when the attempt under way began
    P_Job *job;        // the attempt under way
    // Where to go once connected: the folder, for the panel `openPanel`, in a tab of its own when so.
    Arena openArena;
    String openFolder;
    u64 openPanel;
    b8 opens, openInTab;
    // What the user answered for the attempts, let go once one ends well or is given up: `password` before it was asked for, in the dialog
    // that connects, which comes back as it was filled in when the server cannot be reached.
    Arena loginArena;
    String trusted, password;
    b8 typed;
    P_ServerAnswer answers[Prog_MaxServerAnswers];
    u32 answerCount;
    // What the last attempt that failed came back with.
    Arena replyArena;
    P_ServerReply reply;
} Prog_Server;

// What saving a server's file does where it is not as it was when it was opened: asks, goes over it, or makes another beside it.
typedef enum Prog_ServerSave { Prog_ServerSave_Check, Prog_ServerSave_Replace, Prog_ServerSave_Beside, Prog_ServerSave_Count } Prog_ServerSave;

// What opening a server's file, or saving one, came to: the copy and the server's file, and the two as they were when they were last the same;
// `changed` when the server's, `base` then, is another than was opened, and nothing was done.
typedef struct Prog_ServerFile {
    P_FileError error;
    String path, copy;
    P_FileStamp base, local;
    b8 fetched, changed, begun;
} Prog_ServerFile;

// A server's file opened in another program, from a copy on disk, which is watched: what is saved in it goes back to the server.
typedef struct Prog_OpenedFile {
    String path, folder, copy;
    P_FileStamp base, local;  // the server's and the copy as they were when they were last the same
    P_FileStamp seen, tried;  // the copy as it is, and as it was when `declined`
    P_FileStamp theirs;       // the server's, that `asks` is about
    P_Job *job;               // the opening or the upload under way
    b8 unsent;    // the copy holds what is not on the server yet
    b8 waits;     // for the connection, which `told` says the user knows
    b8 told;
    b8 asks;      // the user is asked what to do, as the server's changed too
    b8 declined;  // the server would not take it, or the user would not, until it is saved again
    b8 begun;     // an upload that failed may have left half a file there
} Prog_OpenedFile;

typedef struct Prog_OpenedFiles { ArrayHeader header; Prog_OpenedFile *v; } Prog_OpenedFiles;

// The servers Lantern knows, and the dialog that connects to one.
typedef struct Prog_ServersState {
    Prog_Server v[Prog_MaxServers];  // those of the list in its order
    u32 count;
    // The dialog about one: by its root (asked), the texts typed in it and which one the keyboard is in, whether it keeps the password, the box
    // what was typed in is wrong, 0 for none, as a name never is, why the server could not be reached, and which of the hosts it offers Up and
    // Down chose, counted from 1.
    enum8(Prog_ServerAsk) ask;
    b8 remember;
    enum8(Prog_ServerField) wrong;
    u32 field, pick;
    Arena askArena;
    String asked, error;
    Prog_TextEdit fields[Prog_ServerField_Count];
    P_Job *keyJob;  // the system's dialog for a key's file
    // The hosts of ~/.ssh/config, read from sshFolder when it is set, as in tests.
    String sshFolder;
    Arena sshArena;
    Prog_SshHosts sshHosts;
    P_Job *sshJob;
} Prog_ServersState;

// The files of servers opened in other programs, from copies in this run's folder.
typedef struct Prog_OpenedState {
    Arena arena;
    Prog_OpenedFiles files;
    P_DirectoryWatch watch;
    u64 look;       // when their changes are looked at, 0 for none seen
    u32 ordinal;
    // When the window was asked to close while something saved in them was not on its server, which it waits for.
    u64 quitAsked;
    b8 quitAnyway;
} Prog_OpenedState;

// Servers.c
function b32 Prog_IsServerAddress(String path);
function String Prog_ServerShown(String root);
function b32 Prog_ServerParted(Prog_State *state, String path);
function b32 Prog_ParseServer(Arena *arena, String typed, Prog_ServerAddress *address);
function Prog_Server *Prog_ServerOf(Prog_State *state, String address);
function Prog_Server *Prog_SavedServer(Prog_State *state, u64 index);
function P_ServerState Prog_ServerStateOf(const Prog_State *state, const Prog_Server *server);
function String Prog_ServerPath(Prog_State *state, const Prog_Server *server);
function b32 Prog_DriveIsServer(const Prog_State *state, u64 index);
function void Prog_OpenServer(Prog_State *state, String address, String keyFile, b32 inTab);
function void Prog_SaveServers(Prog_State *state);
function const P_Place *Prog_ServerMount(const Prog_State *state, const Prog_Server *server);
function String Prog_PercentEncoded(Arena *arena, String path);
function void Prog_ServerConnect(Prog_State *state, Prog_Server *server, b32 asks);
function void Prog_LoadServers(Prog_State *state);
function void Prog_ReleaseServers(Prog_State *state);
function void Prog_RefreshSshHosts(Prog_State *state);
function void Prog_ServerWanted(Prog_State *state, String path);
function Prog_Server *Prog__ServerMake(Prog_State *state, String address);
function b32 Prog__ServerNameValid(String name, b32 host);
function b32 Prog__ServerPort(String text, u32 *port);
function void Prog__ServerNameRoot(Arena *arena, Prog_ServerAddress *address);
function String Prog__Slashes(Arena *arena, String path);
function void Prog__ServerSet(Prog_Server *server, String root, String folder, String name, String keyFile);
function void Prog__ServerForgetPassword(Prog_Server *server);
function void Prog__ServerSettle(Prog_Server *server);
function void Prog__ServerDrop(Prog_State *state, u32 index);
function b32 Prog__ServerShows(Prog_State *state, const Prog_Server *server);
function void Prog__ServerReload(Prog_State *state, const Prog_Server *server);

// Connect.c
function b32 Prog_AsksPassword(String question, String *who);
function u32 Prog_SshMatches(Prog_State *state, u32 *found, u32 most);
function u32 Prog_ServerFields(const Prog_State *state, u32 *fields);
function void Prog_ServerFieldStep(Prog_State *state, i32 step);
function void Prog_ServerSpread(Prog_State *state);
function void Prog_AskServer(Prog_State *state);
function void Prog_ConnectSshHost(Prog_State *state, u64 index);
function void Prog_EditServer(Prog_State *state, const Prog_Server *server);
function void Prog_DisconnectServer(Prog_State *state, Prog_Server *server);
function void Prog_RemoveServer(Prog_State *state, Prog_Server *server);
function void Prog_PickServerKey(Prog_State *state);
function void Prog_ServerAskUser(Prog_State *state, Prog_Server *server);
function void Prog_ServerAnswer(Prog_State *state, u32 answer);
function b32 Prog__ConnectionsTick(Prog_State *state, u64 now);
function b32 Prog__ServerEdited(Prog_State *state, Prog_Server *server);

// ServerFiles.c
function String Prog_ServerCopy(Arena *arena, String path, b32 fetch, P_Progress *progress, const P_CancelToken *cancel);
function void Prog_OpenServerFile(Prog_State *state, String path);
function void Prog_AnswerOpened(Prog_State *state, u32 answer);
function void Prog_AnswerQuit(Prog_State *state, b32 quits);
function u32 Prog_OpenedMark(Prog_State *state, const Prog_Entry *entry);
function Prog_OpenedFile *Prog_OpenedAsked(Prog_State *state);
function b32 Prog_QuitShows(const Prog_State *state);
function b32 Prog_MayClose(Prog_State *state);
function u32 Prog_OpenedUnsent(const Prog_State *state, const Prog_OpenedFile **first);
function b32 Prog__OpenedWaits(const Prog_State *state, String root);
function b32 Prog_ServersTick(Prog_State *state, u64 now);
function void Prog_OpenedMoved(Prog_State *state, const String *from, const String *to, u64 count);

// ServerViews.c
function void Prog_ServerBanner(Prog_State *state, const Prog_Metrics *m);
function void Prog_OpenedQuestion(Prog_State *state, const Prog_Metrics *m);
function void Prog_ServerDialog(Prog_State *state, const Prog_Metrics *m);

// ServerInput.c
function b32 Prog_OpenedInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_ServerInput(Prog_State *state, const PlatformEvent *event, u64 order);

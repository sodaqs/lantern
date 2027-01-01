#pragma once

// What git says of the shown folder, and the commands on its repository.

// What git says of an item that is not as last committed, the folders by the most telling of what is inside them.
typedef enum Prog_GitMark {
    Prog_GitMark_None,
    Prog_GitMark_Untracked,
    Prog_GitMark_Added,
    Prog_GitMark_Modified,
    Prog_GitMark_Conflict,
    Prog_GitMark_Count,
} Prog_GitMark;

// The shown folder's items git marks, by their names in the listing, the folders on the way to an expanded listing's items included.
typedef struct Prog_GitMarks {
    MapHeader header;
    struct { String key; u8 value; } *v;
} Prog_GitMarks;

// A repository among the shown folder's subfolders: its branch, and how many tracked files it has changed, -1 until known.
typedef struct Prog_Repo {
    String branch;
    i32 changes;
    i32 ahead, behind;  // the commits to push and to pull, -1 while not known or without an upstream
    b32 again;          // fetched or pulled since its status, which is asked again while the counts it had still show
} Prog_Repo;

typedef struct Prog_Repos {
    MapHeader header;
    struct { String key; Prog_Repo value; } *v;
} Prog_Repos;

// The git repository around a folder: its branch, or a detached HEAD's short hash, how many commits it is ahead of its upstream and behind
// it, -1 for each when that is not known, and the changes not yet committed, in all and in the folder.
typedef struct Prog_GitStatus {
    String branch;
    String root;     // the repository's folder
    String folder;   // the folder it was found for, which a panel's tabs share it between
    i32 ahead, behind;
    b32 pullable;    // behind its upstream and not ahead of it, with no change of its own in a file the pull brings: one git pulls forward as it is
    u32 changes;
    u32 counts[Prog_GitMark_Count];  // the changes by kind, a deletion counted as a change
    Prog_GitMarks marks;
} Prog_GitStatus;

// What git is run with in `folder`, into `environment`, so that a command that needs a sign-in fails at once rather than asking where no one can answer.
// Git, its credential manager and an askpass program, which an empty GIT_ASKPASS stands in for, are told not to ask.
// For a `remote` command ssh gets BatchMode too, added to the ssh command git would run.
// That is GIT_SSH_COMMAND, else core.sshCommand, else GIT_SSH's program, else ssh.
// Only ssh itself takes its options; another program, as PuTTY's plink or a wrapper, is left as it is.
#define Prog_GitQuietCount 4
#define Prog_GitDistrustMost 64
#define Prog_GitStatusMost (Prog_GitDistrustMost + 8)

// Git.c
function void Prog_GitPull(Prog_State *state);
function void Prog_ToggleBranches(Prog_State *state);
function void Prog_SwitchBranch(Prog_State *state, String branch);
function String Prog_GitBranch(String head);
function void Prog_ReadGitChanges(Arena *arena, String root, String folder, String text, Prog_GitStatus *status);
function b32 Prog__ReadGitHead(Arena *arena, String at, String *head);
function u32 Prog__GitQuiet(Arena *arena, String folder, b32 remote, String *environment);
function u32 Prog__GitDistrust(Arena *arena, String folder, b32 fetching, String *arguments);
function u32 Prog__GitStatusCommand(Arena *arena, String folder, String untracked, String *arguments);
function Prog_GitStatus Prog_FindGitStatus(Arena *arena, String folder);
function void Prog_RequestGitStatus(Prog_State *state, String folder);
function b32 Prog__FetchGit(Prog_State *state, String root);
function b32 Prog_ShowsGit(const Prog_State *state);
function void Prog_RequestRepos(Prog_State *state);
function void Prog__NextRepoStatus(Prog_State *state);
function void Prog__NextRepoFetch(Prog_State *state);
function b32 Prog_CanPull(const Prog_State *state);

// GitViews.c
function u32 Prog_BranchMatches(const Prog_State *state, u32 *found);
function void Prog__BranchesDropdown(Prog_State *state, const Prog_Metrics *m);

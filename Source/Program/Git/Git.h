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

// The most lines of the environment git is run with so that it asks nothing (Prog_GitQuiet), and the most words of its command that let it read
// repositories of other owners (Prog_GitDistrust), and of `git status` with them.
#define Prog_GitQuietCount 4
#define Prog_GitDistrustMost 64
#define Prog_GitStatusMost (Prog_GitDistrustMost + 8)

// What git does for the window: the repositories fetched and pulled, and the dropdown of branches.
typedef struct Prog_GitState {
    // The repositories last fetched, by the hash of their folder, and when, so that each is fetched at most every few minutes.
    // ponytail: the last 1024 repositories only, the Git columns' included; one pushed out of them is fetched again on its next visit.
    struct { u64 hash, time; } fetched[1024];
    b32 fetchWas;     // git.fetch as the last completions saw it, so that turning it on starts the Git columns' fetches
    P_Job *fetchJob;
    u64 fetchHash;    // the hash of the folder of the repository being fetched
    P_Job *pullJob;
    u64 pullHash;     // and of the one being pulled
    // The dropdown of git branches under a panel's branch in the path bar: the repository's local branches once listed, and what is
    // typed to find one.
    b32 branchesOpen;
    u64 branchesPanel;
    Arena branchesArena;
    ArrayStr branches;
    P_Job *branchesJob;
    Prog_TextEdit branchesSearch;
    u32 branchesHighlight, branchesScroll;
    UI_Key branchesAnchor;    // the branch's button, which the dropdown hangs under
} Prog_GitState;

// What each panel knows of its folder's repository, and of the repositories its Git columns list.
typedef struct Prog_GitPanel {
    Arena arena;
    Prog_GitStatus status;
    P_Job *job;
    b32 again;
    u64 time;
    P_DirectoryWatch watch;
    P_DirectoryWatch dirWatch;
    u64 watched;
    b32 dirty;
    Arena repoArena;
    Prog_Repos repos;
    String reposPath;
    P_Job *reposJob;
    u64 reposNext;
    u64 reposFetchNext;
    u64 reposTime;
} Prog_GitPanel;

// Git.c
function String Prog_GitBranch(String head);
function void Prog_ReadGitChanges(Arena *arena, String root, String folder, String text, Prog_GitStatus *status);
function b32 Prog_ReadGitHead(Arena *arena, String at, String *head);
function u32 Prog_GitQuiet(Arena *arena, String folder, b32 remote, String *environment);
function u32 Prog_GitDistrust(Arena *arena, String folder, b32 fetching, String *arguments);
function u32 Prog_GitStatusCommand(Arena *arena, String folder, String untracked, String *arguments);
function Prog_GitStatus Prog_FindGitStatus(Arena *arena, String folder);

// GitJobs.c
function void Prog_GitPull(Prog_State *state);
function void Prog_ToggleBranches(Prog_State *state);
function void Prog_HangBranches(Prog_State *state, UI_Key key);
function void Prog_ForgetGitStatus(Prog_State *state);
function void Prog_ReleaseGitPanel(Prog_GitPanel *git);
function void Prog_SwitchBranch(Prog_State *state, String branch);
function void Prog_RequestGitStatus(Prog_State *state, String folder);
function b32 Prog_FetchGit(Prog_State *state, String root);
function b32 Prog_ShowsGit(const Prog_State *state);
function void Prog_RequestRepos(Prog_State *state);
function void Prog_NextRepoStatus(Prog_State *state);
function void Prog_NextRepoFetch(Prog_State *state);
function b32 Prog_CanPull(const Prog_State *state, Prog_CommandKind kind);
function void Prog_GitTick(Prog_State *state, u64 now);

// GitViews.c
function u32 Prog_BranchMatches(const Prog_State *state, u32 *found);
function void Prog_BranchesDropdown(Prog_State *state, const Prog_Metrics *m);
function b32 Prog_BranchesInput(Prog_State *state, const PlatformEvent *event, u64 order);

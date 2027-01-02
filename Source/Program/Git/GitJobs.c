// Git in the background: a folder's status, the repositories among its subfolders, and fetching, pulling and switching branches.

typedef struct Prog__GitInput {
    String folder;
    String root;    // a pull: the repository's own folder
    String branch;  // a switch: what to switch to
    String *names;  // the folder's subfolders to look for repositories among
    u64 count;
    b32 status;     // and whether to count what each has changed
} Prog__GitInput;

function void Prog__GitStatusRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    Prog_GitStatus *result = job->result = ArenaPushStruct(&job->arena, Prog_GitStatus);
    *result = Prog_FindGitStatus(&job->arena, input->folder);
}

// Fetched or not, as one that failed would only fail again soon; nothing comes of it but the status asked again.
// Quitting stops it, unlike a pull or a switch, as the closed program would otherwise go on while the network stalls and save its lists over a later run's.
// A fetch holds the repository's locks only in the moment it writes the refs it got.
// The upkeep git may run after a fetch, which takes locks of its own, is left to the user's own git commands.
function void Prog__GitFetchRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    String quiet[Prog_GitQuietCount], fetching[Prog_GitDistrustMost + 6], said = {0};
    u32 count = 0;
    fetching[count++] = S("git");
    count += Prog_GitDistrust(&job->arena, input->folder, true, fetching + count);
    fetching[count++] = S("fetch");
    fetching[count++] = S("--quiet");
    fetching[count++] = S("--no-auto-gc");
    fetching[count++] = S("--upload-pack=git-upload-pack");
    u32 quietCount = Prog_GitQuiet(&job->arena, input->folder, true, quiet);
    P_RunCommandWith(&job->arena, input->folder, fetching, count, quiet, quietCount, 120000, &said, true, &job->cancelToken);
}

// The repositories among `names`, with their branches, or with `status` set how many tracked files each has changed: untracked ones
// are left out, which keeps a status of a big repository quick.
function void Prog__ReposRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    Prog_Repos *result = job->result = ArenaPushStruct(&job->arena, Prog_Repos);
    for (u64 i = 0; i < input->count && !P_IsCancelled(&job->cancelToken); ++i) {
        String folder = Prog_JoinPath(&job->arena, input->folder, input->names[i]), head = {0};
        if (!Prog_ReadGitHead(&job->arena, folder, &head)) continue;
        Prog_Repo repo = { .branch = Prog_GitBranch(head), .changes = -1, .ahead = -1, .behind = -1 };
        String status[Prog_GitStatusMost], changes = {0};
        u32 statusCount = input->status ? Prog_GitStatusCommand(&job->arena, folder, S("--untracked-files=no"), status) : 0;
        if (input->status && P_RunCommand(&job->arena, folder, status, statusCount, 4000, &changes, false)) {
            Prog_GitStatus counted = {0};
            Prog_ReadGitChanges(&job->arena, folder, folder, changes, &counted);
            repo.changes = (i32)counted.changes;
        }
        String commits[] = { S("git"), S("rev-list"), S("--left-right"), S("--count"), S("HEAD...@{upstream}") }, counts = {0};
        u64 ahead = 0, behind = 0;
        if (input->status && P_RunCommand(&job->arena, folder, commits, CArrayCount(commits), 3000, &counts, false) && Prog_TakeNumber(&counts, &ahead) &&
            Prog_TakeNumber(&counts, &behind)) {
            repo.ahead = (i32)Min(ahead, (u64)INT32_MAX);
            repo.behind = (i32)Min(behind, (u64)INT32_MAX);
        }
        MapsPut(&job->arena, *result, input->names[i], repo);
    }
}

// The local branches of the repository `folder` is in, a line each, sorted by git.
function void Prog__GitBranchesRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    ArrayStr *result = job->result = ArenaPushStruct(&job->arena, ArrayStr);
    String arguments[] = { S("git"), S("for-each-ref"), S("--format=%(refname:short)"), S("refs/heads/") }, listed = {0};
    if (P_RunCommand(&job->arena, input->folder, arguments, CArrayCount(arguments), 5000, &listed, false)) {
        ArrayStr lines = StrSplit(&job->arena, listed, '\n');
        for (u64 i = 0; i < lines.header.count; ++i) {
            String line = lines.v[i];
            while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
            if (line.length) ArrayPush(&job->arena, *result, line);
        }
    }
}

// What git said of why it failed, its lines and their tabs as one line, without its hints on what to do instead.
function String Prog__GitReason(Arena *arena, String said)
{
    StrBuilder kept = {0};
    for (u64 at = 0; at < said.length;) {
        Index end = StrIndexChar(StrFrom(said, at), '\n', SSF_CountOnFail);
        String line = StrFromTo(said, at, (i64)Min(at + end.value + 1, said.length));
        at += end.value + 1;
        if (!(line.length >= 5 && StrIsEqual(StrFromTo(line, 0, 5), S("hint:")))) StrBuildStr(arena, &kept, line);
    }
    said = kept.buffer;
    StrBuilder message = {0};
    for (u64 i = 0; i < said.length; ++i) {
        char c = said.value[i] == '\n' || said.value[i] == '\r' || said.value[i] == '\t' ? ' ' : said.value[i];
        if (c == ' ' && (!message.buffer.length || message.buffer.value[message.buffer.length - 1] == ' ')) continue;
        StrBuildChar(arena, &message, c);
    }
    String result = message.buffer;
    while (result.length && result.value[result.length - 1] == ' ') --result.length;
    return result;
}

// Switching branch never forces it: git carries changes not committed along, and refuses, changing nothing, where they would be overwritten, which
// its message then says. Quitting waits for it, as for a pull, rather than stopping it halfway, which could leave the repository locked or its files
// half changed.
function void Prog__GitSwitchRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    String arguments[] = { S("git"), S("switch"), input->branch }, quiet[Prog_GitQuietCount], said = {0};
    u32 quietCount = Prog_GitQuiet(&job->arena, input->folder, false, quiet);
    if (P_RunCommandWith(&job->arena, input->folder, arguments, CArrayCount(arguments), quiet, quietCount, 15000, &said, true, NULL)) return;
    String reason = Prog__GitReason(&job->arena, said);
    *error = (P_FileError){ 1, reason.length ? reason : S("git could not switch") };
}

// A pull only ever moves the branch forward, never merging or rebasing; git refuses, changing nothing, where it cannot.
function void Prog__GitPullRun(P_Job *job)
{
    const Prog__GitInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    String arguments[] = { S("git"), S("pull"), S("--ff-only"), S("--quiet") }, quiet[Prog_GitQuietCount], said = {0};
    u32 quietCount = Prog_GitQuiet(&job->arena, input->folder, true, quiet);
    if (P_RunCommandWith(&job->arena, input->folder, arguments, CArrayCount(arguments), quiet, quietCount, 120000, &said, true, NULL)) return;
    String reason = Prog__GitReason(&job->arena, said);
    *error = (P_FileError){ 1, reason.length ? reason : TrMark("git could not pull") };
}

function b32 Prog__GitStatusDone(Prog_State *state, P_Job *job)
{
    const Prog__GitInput *input = job->input;
    const Prog_GitStatus *status = job->result;
    if (state->gitPanel.job == job) state->gitPanel.job = NULL;
    b32 result = status && StrIsEqual(input->folder, state->tab.directory.path);
    if (result) {
        ArenaClear(&state->gitPanel.arena);
        state->gitPanel.status = (Prog_GitStatus){ .branch = StrCopy(&state->gitPanel.arena, status->branch), .root = StrCopy(&state->gitPanel.arena, status->root),
                                       .folder = StrCopy(&state->gitPanel.arena, input->folder), .ahead = status->ahead, .behind = status->behind, .pullable = status->pullable,
                                       .changes = status->changes };
        MemCopy(state->gitPanel.status.counts, status->counts, sizeof(state->gitPanel.status.counts));
        for (u64 i = 0; i < status->marks.header.count; ++i) {
            MapsPut(&state->gitPanel.arena, state->gitPanel.status.marks, StrCopy(&state->gitPanel.arena, status->marks.v[i].key), status->marks.v[i].value);
        }
        // A branch without an upstream has no commits to pull to count.
        if (status->behind >= 0) Prog_FetchGit(state, status->root);
        // The repository is watched, its whole tree where the system can and its .git folder, so that a change anywhere in it, a
        // commit or a checkout asks for its status again.
        u64 watched = status->root.length ? MapHashBytes(status->root.value, status->root.length) : 0;
        if (watched != state->gitPanel.watched) {
            P_DirectoryWatchStop(&state->gitPanel.watch);
            P_DirectoryWatchStop(&state->gitPanel.dirWatch);
            state->gitPanel.watched = watched;
            if (watched) {
                P_DirectoryWatchStartTree(&state->gitPanel.watch, status->root, state->wake, state->wakeUser);
                P_DirectoryWatchStart(&state->gitPanel.dirWatch, Prog_JoinPath(&state->frameArena, status->root, S(".git")), state->wake, state->wakeUser);
            }
        }
    }
    if (state->gitPanel.again) Prog_RequestGitStatus(state, state->tab.directory.path);
    return result;
}

// Once a fetch or a pull of the repository at `root` is done, whether the panel it was for is still open or not, the panels in it ask their status
// again, to show what came, and another panel's repository is fetched in turn, as none was while it went on.
function void Prog__RepoRenewed(Prog_State *state, String root)
{
    u32 current = state->currentPanel;
    String leaf = Prog_EntryLeaf(root);
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        // In a Git column that shows it, its status is asked again.
        if (Prog_ShowsGit(state)) {
            b32 listed = leaf.length && StrIsEqual(Prog_JoinPath(&state->frameArena, state->gitPanel.reposPath, leaf), root);
            for (u64 i = 0; listed && i < state->gitPanel.repos.header.count; ++i) {
                if (!StrIsEqual(state->gitPanel.repos.v[i].key, leaf)) continue;
                state->gitPanel.repos.v[i].value.again = true;
                state->gitPanel.reposNext = Min(state->gitPanel.reposNext, i);
            }
            Prog_NextRepoStatus(state);
        }
        if (!state->gitPanel.status.branch.length) continue;
        if (StrIsEqual(state->gitPanel.status.root, root)) Prog_RequestGitStatus(state, state->tab.directory.path);
        else if (state->gitPanel.status.behind >= 0) Prog_FetchGit(state, state->gitPanel.status.root);
    }
    // The shown folders' own repositories went first; the Git columns' go after.
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        Prog_NextRepoFetch(state);
    }
    Prog_UsePanel(state, current);
}

function void Prog__GitFetchGone(Prog_State *state, P_Job *job)
{
    const Prog__GitInput *input = job->input;
    state->git.fetchJob = NULL;
    Prog__RepoRenewed(state, input->folder);
}

function b32 Prog__GitFetchDone(Prog_State *state, P_Job *job)
{
    Prog__GitFetchGone(state, job);
    return false;
}

function b32 Prog__ReposDone(Prog_State *state, P_Job *job)
{
    const Prog__GitInput *input = job->input;
    const Prog_Repos *found = job->result;
    if (state->gitPanel.reposJob != job) return false;
    b32 result = false;
    state->gitPanel.reposJob = NULL;
    for (u64 i = 0; found && StrIsEqual(input->folder, state->tab.directory.path) && i < found->header.count; ++i) {
        Prog_Repo repo = found->v[i].value, *known = MapsGetPtrNull(state->gitPanel.repos, found->v[i].key);
        if (known) {
            // A status asked again that failed or timed out keeps the counts it had.
            b32 kept = input->status && repo.behind < 0 && known->behind >= 0;
            known->changes = input->status && repo.changes < 0 ? Max(known->changes, 0) : repo.changes;
            known->ahead = kept ? known->ahead : repo.ahead;
            known->behind = kept ? known->behind : repo.behind;
        } else {
            MapsPut(&state->gitPanel.repoArena, state->gitPanel.repos, StrCopy(&state->gitPanel.repoArena, found->v[i].key), ((Prog_Repo){ .branch = StrCopy(&state->gitPanel.repoArena, repo.branch), .changes = -1, .ahead = -1, .behind = -1 }));
        }
        result = true;
    }
    // A status that failed or timed out counts as nothing to show, and the next one goes on.
    // The repository it asked about by name, as a fetch done meanwhile can have sent reposNext back to another.
    Prog_Repo *asked = input->status && input->count && StrIsEqual(input->folder, state->tab.directory.path) ? MapsGetPtrNull(state->gitPanel.repos, input->names[0]) : NULL;
    if (asked && asked->changes < 0) asked->changes = 0;
    Prog_NextRepoStatus(state);
    Prog_NextRepoFetch(state);
    return result;
}

function b32 Prog__GitBranchesDone(Prog_State *state, P_Job *job)
{
    if (state->git.branchesJob != job) return false;
    state->git.branchesJob = NULL;
    const ArrayStr *found = job->result;
    ArenaClear(&state->git.branchesArena);
    state->git.branches = (ArrayStr){0};
    for (u64 i = 0; found && i < found->header.count; ++i) ArrayPush(&state->git.branchesArena, state->git.branches, StrCopy(&state->git.branchesArena, found->v[i]));
    // The highlight starts on the branch checked out.
    for (u64 i = 0; i < state->git.branches.header.count; ++i) if (StrIsEqual(state->git.branches.v[i], state->gitPanel.status.branch)) state->git.branchesHighlight = (u32)i;
    return true;
}

function void Prog__GitBranchesGone(Prog_State *state, P_Job *job)
{
    if (state->git.branchesJob == job) state->git.branchesJob = NULL;
}

function void Prog__GitPullGone(Prog_State *state, P_Job *job)
{
    const Prog__GitInput *input = job->input;
    state->git.pullJob = NULL;
    Prog__RepoRenewed(state, input->root);
}

function b32 Prog__GitPullDone(Prog_State *state, P_Job *job)
{
    const P_FileError *error = job->result;
    if (error && error->code) Prog_Notify(state, Prog_NoticeKind_Error, S("pull.failed"), Tr("Couldn't pull"), error->message);
    if (!error || !error->code) Prog_Reload(state);
    Prog__GitPullGone(state, job);
    return true;
}

function b32 Prog__GitSwitchDone(Prog_State *state, P_Job *job)
{
    const Prog__GitInput *input = job->input;
    const P_FileError *error = job->result;
    // Refused, nothing changed, and its message stays in the status bar, which a listing would clear; else the files change with
    // the branch, and the branch and its changes are asked again.
    if (error && error->code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("switch.failed"), StrFormat(&state->frameArena, TrF("Couldn't switch to \"%S\""), input->branch), error->message);
    } else {
        Prog_RequestGitStatus(state, state->tab.directory.path);
        Prog_Reload(state);
    }
    return true;
}

global const Prog_JobType Prog_GitStatusJob = { .name = "GitStatus", .queue = Prog_Queue_Long, .run = Prog__GitStatusRun, .done = Prog__GitStatusDone };
global const Prog_JobType Prog_GitFetchJob = { .name = "GitFetch", .queue = Prog_Queue_Tools, .run = Prog__GitFetchRun, .done = Prog__GitFetchDone, .gone = Prog__GitFetchGone };
global const Prog_JobType Prog_ReposJob = { .name = "Repos", .queue = Prog_Queue_Long, .run = Prog__ReposRun, .done = Prog__ReposDone };
global const Prog_JobType Prog_GitBranchesJob = { .name = "GitBranches", .queue = Prog_Queue_Quick, .run = Prog__GitBranchesRun, .done = Prog__GitBranchesDone, .gone = Prog__GitBranchesGone };
global const Prog_JobType Prog_GitPullJob = { .name = "GitPull", .queue = Prog_Queue_Tools, .run = Prog__GitPullRun, .done = Prog__GitPullDone, .gone = Prog__GitPullGone };
global const Prog_JobType Prog_GitSwitchJob = { .name = "GitSwitch", .queue = Prog_Queue_Quick, .run = Prog__GitSwitchRun, .done = Prog__GitSwitchDone };

// Finds out `folder`'s git status in a job, at most one at a time; a request while one runs asks again, for the folder shown then, once it is done.
function void Prog_RequestGitStatus(Prog_State *state, String folder)
{
    if (state->gitPanel.job || state->opening) {
        state->gitPanel.again = true;
        return;
    }
    state->gitPanel.again = false;
    state->gitPanel.time = PlatformNowMicroseconds();
    P_Job *job = Prog_JobCreate(state, &Prog_GitStatusJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, folder);
    state->gitPanel.job = job;
    P_JobSubmit(job);
}

// Notes the repository `hash` as fetched now, in its place among those fetched last or in that of the one fetched longest ago.
// False when it was fetched in the last five minutes, which leaves it as it was.
function b32 Prog__MarkFetched(Prog_State *state, u64 hash)
{
    u32 slot = 0;
    for (u32 i = 0; i < CArrayCount(state->git.fetched); ++i) {
        if (state->git.fetched[i].hash == hash) {
            slot = i;
            break;
        }
        if (state->git.fetched[i].time < state->git.fetched[slot].time) slot = i;
    }
    u64 now = PlatformNowMicroseconds();
    if (state->git.fetched[slot].hash == hash && now - state->git.fetched[slot].time < UINT64_C(300000000)) return false;
    state->git.fetched[slot].hash = hash, state->git.fetched[slot].time = now;
    return true;
}

// Fetches the repository at `root` from its remote in a job, at most every five minutes, after its status shows; one fetch at a time, and none
// while the same repository is pulled, which would lock the same refs.
function b32 Prog_FetchGit(Prog_State *state, String root)
{
    if (!state->options.gitFetch || state->git.fetchJob || !root.length) return false;
    u64 hash = MapHashBytes(root.value, root.length);
    if ((state->git.pullJob && state->git.pullHash == hash) || !Prog__MarkFetched(state, hash)) return false;
    state->git.fetchHash = hash;
    P_Job *job = Prog_JobCreate(state, &Prog_GitFetchJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, root);
    state->git.fetchJob = job;
    P_JobSubmit(job);
    return true;
}

// Whether the panel's columns have Git, which the repositories among its subfolders are looked for only for.
function b32 Prog_ShowsGit(const Prog_State *state)
{
    Prog_ColumnSet set = Prog_PanelColumns(state);
    for (u32 i = 0; i < set.count; ++i) if (set.kinds[i] == Prog_ColumnKind_Git) return true;
    return false;
}

// Finds out the shown folder's repositories among its subfolders `names`, or with `status` how changed one of them is, one job at a time.
function void Prog__RepoJob(Prog_State *state, const String *names, u64 count, b32 status)
{
    P_Job *job = Prog_JobCreate(state, &Prog_ReposJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->status = status;
    input->names = ArenaPushArray(&job->arena, Max(count, (u64)1), String);
    for (u64 i = 0; i < count; ++i) input->names[i] = StrCopy(&job->arena, names[i]);
    input->count = count;
    state->gitPanel.reposJob = job;
    P_JobSubmit(job);
}

// Looks for repositories among the shown folder's subfolders while the Git column shows, their branches first; then, but for a network
// drive's, how changed each is, one after another.
function void Prog_RequestRepos(Prog_State *state)
{
    if (state->gitPanel.reposJob) P_RequestCancel(&state->gitPanel.reposJob->cancelToken);
    state->gitPanel.reposJob = NULL;
    ArenaClear(&state->gitPanel.repoArena);
    state->gitPanel.repos = (Prog_Repos){0};
    state->gitPanel.reposPath = StrCopy(&state->gitPanel.repoArena, state->tab.directory.path);
    state->gitPanel.reposNext = state->gitPanel.reposFetchNext = 0;
    state->gitPanel.reposTime = PlatformNowMicroseconds();
    if (!Prog_ShowsGit(state) || StrIsEqual(state->tab.directory.path, Prog_ThisPC) || P_IsTrashFolder(state->tab.directory.path) || Prog_Distant(state) || state->tab.directory.expanded) return;
    Scratch scratch = GetScratch();
    String *names = ArenaPushArray(scratch.arena, Max(state->tab.directory.count, (u64)1), String);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        if (state->tab.directory.entries[i].file.kind == P_FileKind_Directory) names[count++] = state->tab.directory.entries[i].file.name;
    }
    if (count) Prog__RepoJob(state, names, count, false);
    ReleaseScratch(scratch);
}

// Starts on the next repository whose changes are not known yet.
function void Prog_NextRepoStatus(Prog_State *state)
{
    if (state->gitPanel.reposJob || P_IsServerPath(state->tab.directory.path) || state->tab.directory.driveKind == P_DriveKind_Network) return;
    for (; state->gitPanel.reposNext < state->gitPanel.repos.header.count; ++state->gitPanel.reposNext) {
        if (state->gitPanel.repos.v[state->gitPanel.reposNext].value.changes >= 0 && !state->gitPanel.repos.v[state->gitPanel.reposNext].value.again) continue;
        // Asked from now, so that a fetch done while it runs asks again.
        state->gitPanel.repos.v[state->gitPanel.reposNext].value.again = false;
        Prog__RepoJob(state, &state->gitPanel.repos.v[state->gitPanel.reposNext].key, 1, true);
        return;
    }
}

// With the settings' git.fetch, the Git column's repositories that have an upstream are fetched too, one at a time once every status is
// known, each at most every five minutes as the shown folder's own is; the status of each is asked again after.
function void Prog_NextRepoFetch(Prog_State *state)
{
    if (!state->options.gitFetch || state->git.fetchJob || state->gitPanel.reposJob || !Prog_ShowsGit(state) || state->tab.directory.driveKind == P_DriveKind_Network) return;
    if (state->gitPanel.reposNext < state->gitPanel.repos.header.count) return;
    for (; state->gitPanel.reposFetchNext < state->gitPanel.repos.header.count; ++state->gitPanel.reposFetchNext) {
        if (state->gitPanel.repos.v[state->gitPanel.reposFetchNext].value.behind < 0) continue;
        String root = Prog_JoinPath(&state->frameArena, state->gitPanel.reposPath, state->gitPanel.repos.v[state->gitPanel.reposFetchNext].key);
        if (Prog_FetchGit(state, root)) {
            ++state->gitPanel.reposFetchNext;
            return;
        }
    }
}

// The dropdown of the branches of the repository the panel shows, or closed again.
function void Prog_ToggleBranches(Prog_State *state)
{
    if (state->git.branchesOpen && state->git.branchesPanel == Prog_PanelId(state)) {
        state->git.branchesOpen = false;
        return;
    }
    state->git.branchesOpen = true;
    state->git.branchesPanel = Prog_PanelId(state);
    state->git.branchesSearch = (Prog_TextEdit){0};
    state->git.branchesHighlight = state->git.branchesScroll = 0;
    ArenaClear(&state->git.branchesArena);
    state->git.branches = (ArrayStr){0};
    if (state->git.branchesJob) P_RequestCancel(&state->git.branchesJob->cancelToken);
    P_Job *job = Prog_JobCreate(state, &Prog_GitBranchesJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    state->git.branchesJob = job;
    P_JobSubmit(job);
}

// The branches' dropdown hangs under the button `key`, as the panel whose branches it lists builds it.
function void Prog_HangBranches(Prog_State *state, UI_Key key) { state->git.branchesAnchor = key; }

// Another folder shows, of whose repository nothing is known yet.
function void Prog_ForgetGitStatus(Prog_State *state) { state->gitPanel.status = (Prog_GitStatus){ .ahead = -1, .behind = -1 }; }

// A panel closes: its repositories are not watched any more.
function void Prog_ReleaseGitPanel(Prog_GitPanel *git)
{
    P_DirectoryWatchStop(&git->watch);
    P_DirectoryWatchStop(&git->dirWatch);
}

// Whether the shown folder's repository can be pulled: no pull is under way, nor a fetch of the same repository.
function b32 Prog_CanPull(const Prog_State *state, Prog_CommandKind kind)
{
    u64 root = MapHashBytes(state->gitPanel.status.root.value, state->gitPanel.status.root.length);
    return state->gitPanel.status.branch.length && state->gitPanel.status.pullable && !state->git.pullJob && !(state->git.fetchJob && state->git.fetchHash == root);
}

// Pulls the shown folder's repository's new commits in a job, one at a time; a pull fetches too, which counts as the repository's fetch.
function void Prog_GitPull(Prog_State *state)
{
    if (!Prog_CanPull(state, Prog_CommandKind_GitPull)) return;
    state->git.pullHash = MapHashBytes(state->gitPanel.status.root.value, state->gitPanel.status.root.length);
    Prog__MarkFetched(state, state->git.pullHash);
    P_Job *job = Prog_JobCreate(state, &Prog_GitPullJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->root = StrCopy(&job->arena, state->gitPanel.status.root);
    state->git.pullJob = job;
    P_JobSubmit(job);
}

// Switches the shown folder's repository to `branch` in a job.
function void Prog_SwitchBranch(Prog_State *state, String branch)
{
    P_Job *job = Prog_JobCreate(state, &Prog_GitSwitchJob, Prog_PanelId(state));
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->branch = StrCopy(&job->arena, branch);
    P_JobSubmit(job);
}

// A change in a shown folder's repository asks for its status again, at most every second and a half, as a build writes into it for a while; and
// git.fetch turned on fetches what it has not.
function void Prog_GitTick(Prog_State *state, u64 now)
{
    b32 turnedOn = state->options.gitFetch && !state->git.fetchWas;
    state->git.fetchWas = state->options.gitFetch;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        if (P_DirectoryWatchTakeChanged(&state->gitPanel.watch) | P_DirectoryWatchTakeChanged(&state->gitPanel.dirWatch)) state->gitPanel.dirty = true;
        if (state->gitPanel.dirty && !state->gitPanel.job && state->gitPanel.status.root.length) {
            if (now - state->gitPanel.time >= 1500000) {
                state->gitPanel.dirty = false;
                Prog_RequestGitStatus(state, state->tab.directory.path);
            } else {
                Prog_WakeAt(state, state->gitPanel.time + 1500000);
            }
        }
        if (!turnedOn) continue;
        if (state->gitPanel.status.branch.length && state->gitPanel.status.behind >= 0) Prog_FetchGit(state, state->gitPanel.status.root);
        state->gitPanel.reposFetchNext = 0;
    }
    for (u32 panel = 0; turnedOn && panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        Prog_NextRepoFetch(state);
    }
    Prog_UsePanel(state, state->activePanel);
}

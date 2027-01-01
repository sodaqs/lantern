// Git: a folder's branch and changes, fetching, pulling and switching, all through the git program.

// The branch of a HEAD file's `head`, "ref: refs/heads/main", or the first seven digits of a detached one's hash.
function String Prog_GitBranch(String head)
{
    while (head.length && (head.value[head.length - 1] == '\n' || head.value[head.length - 1] == '\r' || head.value[head.length - 1] == ' ')) --head.length;
    if (Prog_StartsAt(head, 0, S("ref: refs/heads/"))) return StrFrom(head, 16);
    if (Prog_StartsAt(head, 0, S("ref: "))) return StrFrom(head, 5);
    return StrFromTo(head, 0, (i64)Min(head.length, (u64)7));
}

// Marks `name` and the folders on its way, each keeping the most telling of the marks it gets.
function void Prog__GitMark(Arena *arena, Prog_GitMarks *marks, String name, Prog_GitMark mark)
{
    for (u64 at = 0; at <= name.length; ++at) {
        if (at < name.length && name.value[at] != '/') continue;
        String part = StrFromTo(name, 0, (i64)at);
        if (part.length && mark > (Prog_GitMark)MapsGet(*marks, u8, part)) MapsPut(arena, *marks, StrCopy(arena, part), (u8)mark);
    }
}

// Reads `git status --porcelain=v1 -z` of `folder`, whose paths start at the repository's top, `root`: what it counts and marks inside `folder`.
function void Prog_ReadGitChanges(Arena *arena, String root, String folder, String text, Prog_GitStatus *status)
{
    String inside = folder.length > root.length ? StrFrom(folder, root.length + (root.value[root.length - 1] == '/' ? 0 : 1)) : (String){0};
    ArrayStr records = StrSplit(arena, text, '\0');
    for (u64 i = 0; i < records.header.count; ++i) {
        String record = records.v[i];
        if (record.length < 4) continue;
        u8 x = (u8)record.value[0], y = (u8)record.value[1];
        String path = StrFrom(record, 3);
        // A rename or copy names where it came from next.
        if (x == 'R' || x == 'C') ++i;
        b32 conflict = x == 'U' || y == 'U' || (x == 'A' && y == 'A') || (x == 'D' && y == 'D');
        Prog_GitMark mark = conflict ? Prog_GitMark_Conflict : x == '?' ? Prog_GitMark_Untracked : x == 'A' || x == 'R' || x == 'C' ? Prog_GitMark_Added : Prog_GitMark_Modified;
        ++status->changes;
        ++status->counts[mark];
        while (path.length && path.value[path.length - 1] == '/') --path.length;
        if (inside.length) {
            if (path.length <= inside.length || !Prog_StartsAt(path, 0, inside) || path.value[inside.length] != '/') continue;
            path = StrFrom(path, inside.length + 1);
        }
        // A deleted file is no longer listed; the folders it was in are.
        if (x == 'D' || y == 'D') {
            Index slash = StrIndexChar(path, '/', SSF_SearchBackwards);
            if (!slash.exists) continue;
            path = StrFromTo(path, 0, (i64)slash.value);
            mark = Prog_GitMark_Modified;
        }
        Prog__GitMark(arena, &status->marks, path, mark);
    }
}

// The repository around `folder`: the nearest folder, it or one above it, holding .git, a folder or, for a worktree, a file naming one.
// The counts and changes come from git itself, which may be missing; the branch is read from HEAD either way.
// Reads the HEAD of a repository whose top is `at`, holding .git, a folder or, for a worktree, a file naming one.
function b32 Prog_ReadGitHead(Arena *arena, String at, String *head)
{
    String dotGit = Prog_JoinPath(arena, at, S(".git")), link = {0};
    b32 found = P_ReadFileStart(arena, Prog_JoinPath(arena, dotGit, S("HEAD")), 512, head);
    if (!found && P_ReadFileStart(arena, dotGit, 1024, &link) && Prog_StartsAt(link, 0, S("gitdir: "))) {
        String gitDir = StrFrom(link, 8);
        while (gitDir.length && (gitDir.value[gitDir.length - 1] == '\n' || gitDir.value[gitDir.length - 1] == '\r')) --gitDir.length;
        b32 absolute = (gitDir.length && gitDir.value[0] == '/') || (gitDir.length > 1 && gitDir.value[1] == ':');
        found = P_ReadFileStart(arena, Prog_JoinPath(arena, absolute ? gitDir : Prog_JoinPath(arena, at, gitDir), S("HEAD")), 512, head);
    }
    return found;
}

// What git is run with in `folder`, into `environment`, so that a command that needs a sign-in fails at once rather than asking where no one can answer.
// Git, its credential manager and an askpass program, which an empty GIT_ASKPASS stands in for, are told not to ask.
// For a `remote` command ssh gets BatchMode too, added to the ssh command git would run.
// That is GIT_SSH_COMMAND, else core.sshCommand, else GIT_SSH's program, else ssh.
// Only ssh itself takes its options; another program, as PuTTY's plink or a wrapper, is left as it is.
function u32 Prog_GitQuiet(Arena *arena, String folder, b32 remote, String *environment)
{
    u32 count = 0;
    environment[count++] = S("GIT_TERMINAL_PROMPT=0");
    environment[count++] = S("GCM_INTERACTIVE=never");
    environment[count++] = S("GIT_ASKPASS=");
    if (!remote) return count;
    String ssh = P_EnvironmentValue(arena, S("GIT_SSH_COMMAND")), asked[] = { S("git"), S("config"), S("--get"), S("core.sshCommand") };
    if (!ssh.length && !P_RunCommand(arena, folder, asked, CArrayCount(asked), 3000, &ssh, false)) ssh = (String){0};
    while (ssh.length && (ssh.value[ssh.length - 1] == '\n' || ssh.value[ssh.length - 1] == '\r')) --ssh.length;
    // The program is a command's first word, quoted or not.
    // GIT_SSH names a program alone, which the command quotes for the shell git runs it with, a Windows path's backslashes kept.
    String program = {0};
    if (!ssh.length) {
        program = P_EnvironmentValue(arena, S("GIT_SSH"));
        StrBuilder quoted = {0};
        StrBuildChar(arena, &quoted, '\'');
        for (u64 i = 0; i < program.length; ++i) {
            if (program.value[i] == '\'') StrBuildStr(arena, &quoted, S("'\\''"));
            else StrBuildChar(arena, &quoted, program.value[i]);
        }
        StrBuildChar(arena, &quoted, '\'');
        ssh = program.length ? quoted.buffer : S("ssh");
    } else if (ssh.value[0] == '"' || ssh.value[0] == '\'') {
        program = StrFromTo(ssh, 1, (i64)(1 + StrIndexChar(StrFrom(ssh, 1), ssh.value[0], SSF_CountOnFail).value));
    } else {
        program = StrFromTo(ssh, 0, (i64)StrIndexChar(ssh, ' ', SSF_CountOnFail).value);
    }
    Index slash = StrIndexChar(program, '/', SSF_SearchBackwards), backslash = StrIndexChar(program, '\\', SSF_SearchBackwards);
    String leaf = StrFrom(program, Max(slash.exists ? slash.value + 1 : 0, backslash.exists ? backslash.value + 1 : 0));
    if (program.length && !Prog_EqualFolded(leaf, S("ssh")) && !Prog_EqualFolded(leaf, S("ssh.exe"))) return count;
    environment[count++] = StrFormat(arena, "GIT_SSH_COMMAND=%S -o BatchMode=yes", ssh);
    return count;
}

// A repository's own config, and a worktree's, can name commands git runs on its own: an fsmonitor hook and clean filters on a status, and on
// a fetch an ssh command, an upload-pack program and hooks. An unpacked or copied repository could bring those along, and Lantern runs status
// and fetch in folders only shown, so `-c` options in `arguments` turn those set there off; the user's own, as Git LFS's filter, stay. The
// upload-pack program, which several lines can name, is given to the fetch itself.
// An ssh command of the repository's own is kept only when it runs ssh, as one choosing a key does.
function u32 Prog_GitDistrust(Arena *arena, String folder, b32 fetching, String *arguments)
{
    u32 count = 0;
    arguments[count++] = S("-c");
    arguments[count++] = S("core.fsmonitor=false");
    if (fetching) {
        arguments[count++] = S("-c");
        arguments[count++] = S("core.hooksPath=/dev/null");
    }
    String asked[] = { S("git"), S("config"), S("--show-scope"), S("--includes"), S("-z"), S("--get-regexp"),
                       fetching ? S("^core\\.sshcommand$") : S("^filter\\..*\\.(clean|process)$") }, set = {0};
    if (!P_RunCommand(arena, folder, asked, CArrayCount(asked), 3000, &set, false)) return count;
    // Each is its scope, then its key and value a line apart.
    for (String rest = set; rest.length && count + 4 <= Prog_GitDistrustMost;) {
        Index scopeEnd = StrIndexChar(rest, '\0', SSF_CountOnFail);
        String scope = StrFromTo(rest, 0, (i64)scopeEnd.value);
        rest = StrFrom(rest, Min(scopeEnd.value + 1, rest.length));
        Index end = StrIndexChar(rest, '\0', SSF_CountOnFail);
        String entry = StrFromTo(rest, 0, (i64)end.value);
        rest = StrFrom(rest, Min(end.value + 1, rest.length));
        Index line = StrIndexChar(entry, '\n', SSF_CountOnFail);
        String key = StrFromTo(entry, 0, (i64)line.value), value = StrFrom(entry, Min(line.value + 1, entry.length));
        if (!key.length || !(StrIsEqual(scope, S("local")) || StrIsEqual(scope, S("worktree")))) continue;
        if (StrIsEqual(key, S("core.sshcommand"))) {
            String program = StrFromTo(value, 0, (i64)StrIndexChar(value, ' ', SSF_CountOnFail).value);
            Index slash = StrIndexChar(program, '/', SSF_SearchBackwards);
            String leaf = slash.exists ? StrFrom(program, slash.value + 1) : program;
            if (Prog_EqualFolded(leaf, S("ssh")) || Prog_EqualFolded(leaf, S("ssh.exe"))) continue;
            arguments[count++] = S("-c");
            arguments[count++] = S("core.sshCommand=ssh");
        } else {
            // A filter marked required fails the status without its command, so it is no longer.
            String name = StrFromTo(key, 0, (i64)StrIndexChar(key, '.', SSF_SearchBackwards).value);
            arguments[count++] = S("-c");
            arguments[count++] = StrFormat(arena, "%S=", key);
            arguments[count++] = S("-c");
            arguments[count++] = StrFormat(arena, "%S.required=false", name);
        }
    }
    return count;
}

// The status command for the repository `folder` is in, which runs whenever its folder is shown, trusting none of the commands its own
// config names; a submodule's work tree, whose config is its own, is left out.
function u32 Prog_GitStatusCommand(Arena *arena, String folder, String untracked, String *arguments)
{
    u32 count = 0;
    arguments[count++] = S("git");
    count += Prog_GitDistrust(arena, folder, false, arguments + count);
    arguments[count++] = S("--no-optional-locks");
    arguments[count++] = S("status");
    arguments[count++] = S("--porcelain=v1");
    arguments[count++] = S("-z");
    arguments[count++] = S("--ignore-submodules=dirty");
    arguments[count++] = untracked;
    return count;
}

// Whether a change not committed, in `changes` as status gives them, is in a file the commits to pull change, which would stop a pull;
// true too when that cannot be told.
function b32 Prog__PullClashes(Arena *arena, String folder, String changes)
{
    String asked[] = { S("git"), S("diff"), S("--no-relative"), S("--no-ext-diff"), S("--name-only"), S("-z"), S("HEAD"), S("@{upstream}") }, pulled = {0};
    if (!P_RunCommand(arena, folder, asked, CArrayCount(asked), 5000, &pulled, false)) return true;
    struct { MapHeader header; struct { String key; b32 value; } *v; } incoming = {0};
    for (String rest = pulled; rest.length;) {
        Index end = StrIndexChar(rest, '\0', SSF_CountOnFail);
        if (end.value) MapsPut(arena, incoming, StrFromTo(rest, 0, (i64)end.value), true);
        rest = StrFrom(rest, Min(end.value + 1, rest.length));
    }
    // Each entry is two letters, a space and its path; a rename or copy has its old path after it as another entry.
    for (String rest = changes; rest.length > 3;) {
        Index end = StrIndexChar(rest, '\0', SSF_CountOnFail);
        String entry = StrFromTo(rest, 0, (i64)end.value);
        b32 moved = entry.value[0] == 'R' || entry.value[0] == 'C' || entry.value[1] == 'R' || entry.value[1] == 'C';
        rest = StrFrom(rest, Min(end.value + 1, rest.length));
        String path = entry.length > 3 ? StrFrom(entry, 3) : (String){0};
        if (path.length && MapsGet(incoming, b32, path)) return true;
        // An untracked folder comes whole, as "dir/"; when the pull brings files into it, its own files are asked for, which clash where
        // the same.
        b32 into = false;
        for (u64 i = 0; path.length && path.value[path.length - 1] == '/' && i < incoming.header.count && !into; ++i) {
            into = incoming.v[i].key.length > path.length && StrIsEqual(StrFromTo(incoming.v[i].key, 0, (i64)path.length), path);
        }
        if (into) {
            String root = {0}, top[] = { S("git"), S("rev-parse"), S("--show-toplevel") };
            if (!P_RunCommand(arena, folder, top, CArrayCount(top), 3000, &root, false)) return true;
            while (root.length && (root.value[root.length - 1] == '\n' || root.value[root.length - 1] == '\r')) --root.length;
            String listed[] = { S("git"), S("ls-files"), S("--others"), S("--exclude-standard"), S("--full-name"), S("-z"), S("--"), path }, own = {0};
            if (!P_RunCommand(arena, root, listed, CArrayCount(listed), 5000, &own, false)) return true;
            for (String files = own; files.length;) {
                Index fileEnd = StrIndexChar(files, '\0', SSF_CountOnFail);
                if (MapsGet(incoming, b32, StrFromTo(files, 0, (i64)fileEnd.value))) return true;
                files = StrFrom(files, Min(fileEnd.value + 1, files.length));
            }
        }
        if (moved) {
            Index from = StrIndexChar(rest, '\0', SSF_CountOnFail);
            if (MapsGet(incoming, b32, StrFromTo(rest, 0, (i64)from.value))) return true;
            rest = StrFrom(rest, Min(from.value + 1, rest.length));
        }
    }
    return false;
}

// The git status of the repository `folder` is in.
function Prog_GitStatus Prog_FindGitStatus(Arena *arena, String folder)
{
    Prog_GitStatus result = { .ahead = -1, .behind = -1 };
    if (!folder.length || StrIsEqual(folder, Prog_ThisPC)) return result;
    for (String at = folder; at.length && !StrIsEqual(at, Prog_ThisPC); at = Prog_UpPath(at)) {
        String head = {0};
        if (!Prog_ReadGitHead(arena, at, &head)) continue;
        result.branch = Prog_GitBranch(head);
        result.root = at;
        String arguments[] = { S("git"), S("rev-list"), S("--left-right"), S("--count"), S("HEAD...@{upstream}") };
        String counts = {0};
        if (P_RunCommand(arena, folder, arguments, CArrayCount(arguments), 3000, &counts, false)) {
            u64 ahead = 0, behind = 0;
            String rest = counts;
            if (Prog_TakeNumber(&rest, &ahead) && Prog_TakeNumber(&rest, &behind)) {
                result.ahead = (i32)Min(ahead, (u64)INT32_MAX);
                result.behind = (i32)Min(behind, (u64)INT32_MAX);
            }
        }
        // Without the index's optional lock, which would get in the way of the user's own git commands.
        String status[Prog_GitStatusMost], changes = {0};
        u32 statusCount = Prog_GitStatusCommand(arena, folder, S("--untracked-files=normal"), status);
        b32 listed = P_RunCommand(arena, folder, status, statusCount, 5000, &changes, false);
        if (listed) Prog_ReadGitChanges(arena, at, folder, changes, &result);
        result.pullable = listed && result.behind > 0 && result.ahead == 0 && !Prog__PullClashes(arena, folder, changes);
        break;
    }
    return result;
}

// Finds out `folder`'s git status in a job, at most one at a time; a request while one runs asks again, for the folder shown then, once it is done.
function void Prog_RequestGitStatus(Prog_State *state, String folder)
{
    if (state->gitJob || state->opening) {
        state->gitAgain = true;
        return;
    }
    state->gitAgain = false;
    state->gitTime = PlatformNowMicroseconds();
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_Git;
    input->path = StrCopy(&job->arena, folder);
    job->input = input;
    state->gitJob = job;
    P_JobSubmit(job);
}

// Notes the repository `hash` as fetched now, in its place among those fetched last or in that of the one fetched longest ago.
// False when it was fetched in the last five minutes, which leaves it as it was.
function b32 Prog__MarkFetched(Prog_State *state, u64 hash)
{
    u32 slot = 0;
    for (u32 i = 0; i < CArrayCount(state->gitFetched); ++i) {
        if (state->gitFetched[i].hash == hash) {
            slot = i;
            break;
        }
        if (state->gitFetched[i].time < state->gitFetched[slot].time) slot = i;
    }
    u64 now = PlatformNowMicroseconds();
    if (state->gitFetched[slot].hash == hash && now - state->gitFetched[slot].time < UINT64_C(300000000)) return false;
    state->gitFetched[slot].hash = hash, state->gitFetched[slot].time = now;
    return true;
}

// Fetches the repository at `root` from its remote in a job, at most every five minutes, after its status shows; one fetch at a time, and none
// while the same repository is pulled, which would lock the same refs.
function b32 Prog_FetchGit(Prog_State *state, String root)
{
    if (!state->gitFetch || state->gitFetchJob || !root.length) return false;
    u64 hash = MapHashBytes(root.value, root.length);
    if ((state->gitPullJob && state->gitPullHash == hash) || !Prog__MarkFetched(state, hash)) return false;
    state->gitFetchHash = hash;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Tools], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_GitFetch;
    input->path = StrCopy(&job->arena, root);
    job->input = input;
    state->gitFetchJob = job;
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
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_Repos;
    input->path = StrCopy(&job->arena, state->directory.path);
    input->offset = status ? 1 : 0;
    input->names = ArenaPushArray(&job->arena, Max(count, (u64)1), String);
    for (u64 i = 0; i < count; ++i) input->names[i] = StrCopy(&job->arena, names[i]);
    input->rowCount = count;
    job->input = input;
    state->reposJob = job;
    P_JobSubmit(job);
}

// Looks for repositories among the shown folder's subfolders while the Git column shows, their branches first; then, but for a network
// drive's, how changed each is, one after another.
function void Prog_RequestRepos(Prog_State *state)
{
    if (state->reposJob) P_RequestCancel(&state->reposJob->cancelToken);
    state->reposJob = NULL;
    ArenaClear(&state->repoArena);
    state->repos = (Prog_Repos){0};
    state->reposPath = StrCopy(&state->repoArena, state->directory.path);
    state->reposNext = state->reposFetchNext = 0;
    state->reposTime = PlatformNowMicroseconds();
    if (!Prog_ShowsGit(state) || StrIsEqual(state->directory.path, Prog_ThisPC) || P_IsTrashFolder(state->directory.path) || Prog_Distant(state) || state->directory.expanded) return;
    Scratch scratch = GetScratch();
    String *names = ArenaPushArray(scratch.arena, Max(state->directory.count, (u64)1), String);
    u64 count = 0;
    for (u64 i = 0; i < state->directory.count; ++i) {
        if (state->directory.entries[i].file.kind == P_FileKind_Directory) names[count++] = state->directory.entries[i].file.name;
    }
    if (count) Prog__RepoJob(state, names, count, false);
    ReleaseScratch(scratch);
}

// Starts on the next repository whose changes are not known yet.
function void Prog_NextRepoStatus(Prog_State *state)
{
    if (state->reposJob || P_IsServerPath(state->directory.path) || state->directory.driveKind == P_DriveKind_Network) return;
    for (; state->reposNext < state->repos.header.count; ++state->reposNext) {
        if (state->repos.v[state->reposNext].value.changes >= 0 && !state->repos.v[state->reposNext].value.again) continue;
        // Asked from now, so that a fetch done while it runs asks again.
        state->repos.v[state->reposNext].value.again = false;
        Prog__RepoJob(state, &state->repos.v[state->reposNext].key, 1, true);
        return;
    }
}

// With the settings' git.fetch, the Git column's repositories that have an upstream are fetched too, one at a time once every status is
// known, each at most every five minutes as the shown folder's own is; the status of each is asked again after.
function void Prog_NextRepoFetch(Prog_State *state)
{
    if (!state->gitFetch || state->gitFetchJob || state->reposJob || !Prog_ShowsGit(state) || state->directory.driveKind == P_DriveKind_Network) return;
    if (state->reposNext < state->repos.header.count) return;
    for (; state->reposFetchNext < state->repos.header.count; ++state->reposFetchNext) {
        if (state->repos.v[state->reposFetchNext].value.behind < 0) continue;
        String root = Prog_JoinPath(&state->frameArena, state->reposPath, state->repos.v[state->reposFetchNext].key);
        if (Prog_FetchGit(state, root)) {
            ++state->reposFetchNext;
            return;
        }
    }
}

// The dropdown of the branches of the repository the panel shows, or closed again.
function void Prog_ToggleBranches(Prog_State *state)
{
    if (state->branchesOpen && state->branchesPanel == Prog_PanelId(state)) {
        state->branchesOpen = false;
        return;
    }
    state->branchesOpen = true;
    state->branchesPanel = Prog_PanelId(state);
    state->branchesSearch = (Prog_TextEdit){0};
    state->branchesHighlight = state->branchesScroll = 0;
    ArenaClear(&state->branchesArena);
    state->branches = (ArrayStr){0};
    if (state->branchesJob) P_RequestCancel(&state->branchesJob->cancelToken);
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_GitBranches;
    input->path = StrCopy(&job->arena, state->directory.path);
    job->input = input;
    state->branchesJob = job;
    P_JobSubmit(job);
}

// Whether the shown folder's repository can be pulled: no pull is under way, nor a fetch of the same repository.
function b32 Prog_CanPull(const Prog_State *state)
{
    u64 root = MapHashBytes(state->git.root.value, state->git.root.length);
    return state->git.branch.length && state->git.pullable && !state->gitPullJob && !(state->gitFetchJob && state->gitFetchHash == root);
}

// Pulls the shown folder's repository's new commits in a job, one at a time; a pull fetches too, which counts as the repository's fetch.
function void Prog_GitPull(Prog_State *state)
{
    if (!Prog_CanPull(state)) return;
    state->gitPullHash = MapHashBytes(state->git.root.value, state->git.root.length);
    Prog__MarkFetched(state, state->gitPullHash);
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Tools], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_GitPull;
    input->path = StrCopy(&job->arena, state->directory.path);
    input->name = StrCopy(&job->arena, state->git.root);
    job->input = input;
    state->gitPullJob = job;
    P_JobSubmit(job);
}

// Switches the shown folder's repository to `branch` in a job.
function void Prog_SwitchBranch(Prog_State *state, String branch)
{
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_GitSwitch;
    input->path = StrCopy(&job->arena, state->directory.path);
    input->name = StrCopy(&job->arena, branch);
    job->input = input;
    P_JobSubmit(job);
}

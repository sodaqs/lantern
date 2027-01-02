// Program/Git/: what the git program answers, and how often it is asked.

// git status, read for a folder inside the repository and for its top: each item's mark, and its folders' the most telling inside.
function void TestGitChanges(void)
{
    Arena arena = {0};
    String text = S(" M sub/b.txt\0A  sub/c.txt\0?? sub/deep/\0 M a.txt\0R  sub/n.txt\0sub/o.txt\0 D sub/deep2/gone.txt\0UU sub/x\0");
    Prog_GitStatus inside = {0}, top = {0};
    Prog_ReadGitChanges(&arena, S("C:/r"), S("C:/r/sub"), text, &inside);
    Check(inside.counts[Prog_GitMark_Modified] == 3 && inside.counts[Prog_GitMark_Added] == 2 && inside.counts[Prog_GitMark_Conflict] == 1);
    Check(inside.changes == 7 && MapsGet(inside.marks, u8, S("b.txt")) == Prog_GitMark_Modified && MapsGet(inside.marks, u8, S("c.txt")) == Prog_GitMark_Added);
    Check(MapsGet(inside.marks, u8, S("deep")) == Prog_GitMark_Untracked && MapsGet(inside.marks, u8, S("n.txt")) == Prog_GitMark_Added);
    Check(MapsGet(inside.marks, u8, S("deep2")) == Prog_GitMark_Modified && MapsGet(inside.marks, u8, S("x")) == Prog_GitMark_Conflict);
    Check(!MapsGet(inside.marks, u8, S("a.txt")) && !MapsGet(inside.marks, u8, S("o.txt")));
    Prog_ReadGitChanges(&arena, S("C:/r"), S("C:/r"), text, &top);
    Check(MapsGet(top.marks, u8, S("sub")) == Prog_GitMark_Conflict && MapsGet(top.marks, u8, S("a.txt")) == Prog_GitMark_Modified);
    Check(MapsGet(top.marks, u8, S("sub/deep")) == Prog_GitMark_Untracked);
    ArenaRelease(&arena);
}

// What the .git folder says without git, and what git is told as it runs.
function void TestGitBranch(TestFileFixture *fixture)
{
    Arena arena = {0};
    // A repository's branch comes from its HEAD file; the counts from git, here a repository without an upstream.
    Check(StrIsEqual(Prog_GitBranch(S("ref: refs/heads/main\n")), S("main")) && StrIsEqual(Prog_GitBranch(S("0123456789abcdef\n")), S("0123456")));
    String made = {0};
    Check(!P_CreateItem(&arena, fixture->path, S(".git"), true, &made).code);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, Prog_JoinPath(&arena, fixture->path, S(".git")), S("HEAD")), S("ref: refs/heads/topic\n")).code);
    Prog_GitStatus git = Prog_FindGitStatus(&arena, Prog_JoinPath(&arena, fixture->path, S("Folder2")));
    Check(StrIsEqual(git.branch, S("topic")) && git.ahead == -1 && git.behind == -1 && StrIsEqual(git.root, fixture->path));
    // A command's own environment reaches it, over the program's, as git's quieting does; git var prints the editor it was given.
    {
        String editor[] = { S("GIT_EDITOR=lantern-test-editor") }, asked[] = { S("git"), S("var"), S("GIT_EDITOR") }, said = {0};
        Check(P_RunCommandWith(&arena, fixture->path, asked, CArrayCount(asked), editor, CArrayCount(editor), 10000, &said, false, NULL));
        Check(StrIndexStr(said, S("lantern-test-editor"), SSF_None).exists);
        // Git runs without asking: ssh in BatchMode, unless a program of the user's own takes no ssh options.
        String quiet[Prog_GitQuietCount], batch = S(" -o BatchMode=yes");
        Check(Prog_GitQuiet(&arena, fixture->path, false, quiet) == 3 && StrIsEqual(quiet[2], S("GIT_ASKPASS=")));
        u32 quietCount = Prog_GitQuiet(&arena, fixture->path, true, quiet);
        Check(quietCount >= 3 && StrIsEqual(quiet[0], S("GIT_TERMINAL_PROMPT=0")));
        Check(quietCount == 3 || (quiet[3].length > batch.length && StrIsEqual(StrFrom(quiet[3], quiet[3].length - batch.length), batch)));
        Check(P_EnvironmentValue(&arena, S("PATH")).length && !P_EnvironmentValue(&arena, S("LANTERN_TEST_UNSET_VARIABLE")).length);
    }
    Check(P__TestRemovePath(fixture, S(".git/HEAD"), false) && P__TestRemovePath(fixture, S(".git"), true));
    ArenaRelease(&arena);
}

// git.fetch fetches a repository at most every few minutes and one at a time, in folders that are not there, where git cannot even start.
// The panel shows This PC, in no repository, so that no real one around the fixture is fetched after.
function void TestGitFetchLimit(TestFileFixture *fixture)
{
    Prog_State state = {0};
    Check(Prog_Init(&state, Prog_ThisPC, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized);
    Arena arena = {0};
    String first = Prog_JoinPath(&arena, fixture->path, S("No repository")), second = Prog_JoinPath(&arena, fixture->path, S("No other repository"));
    Prog_FetchGit(&state, first);
    Check(!state.git.fetchJob);
    state.options.gitFetch = true;
    Prog_FetchGit(&state, first);
    P_Job *fetching = state.git.fetchJob;
    Prog_FetchGit(&state, second);
    Check(fetching && state.git.fetchJob == fetching);
    for (u64 start = PlatformNowMicroseconds(); state.git.fetchJob && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    Check(!state.git.fetchJob);
    Prog_FetchGit(&state, first);
    Check(!state.git.fetchJob);
    Prog_FetchGit(&state, second);
    Check(state.git.fetchJob != NULL);
    for (u64 start = PlatformNowMicroseconds(); state.git.fetchJob && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
    ArenaRelease(&arena);
    Prog_Release(&state);
}

// The Git column's repositories show their commits to push and to pull: a clone one commit ahead of the repository it came from, both made
// here with git, which the tests need on the PATH.
function void TestRepoCommits(TestFileFixture *fixture)
{
    Arena arena = {0};
    String repos = Prog_JoinPath(&arena, fixture->path, S("Repos")), clone = Prog_JoinPath(&arena, repos, S("clone")), made = {0}, output = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Repos"), true, &made).code);
    String init[] = { S("git"), S("init"), S("-q"), S("--bare"), S("origin.git") }, copy[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("clone") };
    String commit[] = { S("git"), S("-c"), S("user.name=Test"), S("-c"), S("user.email=test@example.com"), S("-c"), S("commit.gpgsign=false"), S("commit"), S("-q"), S("--allow-empty"), S("-m"), S("one") };
    String push[] = { S("git"), S("push"), S("-q"), S("-u"), S("origin"), S("HEAD") };
    b32 ready = P_RunCommand(&arena, repos, init, CArrayCount(init), 10000, &output, false) && P_RunCommand(&arena, repos, copy, CArrayCount(copy), 10000, &output, false) &&
                P_RunCommand(&arena, clone, commit, CArrayCount(commit), 10000, &output, false) && P_RunCommand(&arena, clone, push, CArrayCount(push), 10000, &output, false) &&
                P_RunCommand(&arena, clone, commit, CArrayCount(commit), 10000, &output, false);
    Check(ready);
    if (ready) {
        Prog_State state = {0};
        Check(Prog_Init(&state, repos, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state));
        String name = S("clone");
        for (u32 pass = 0; pass < 2; ++pass) {
            Prog__RepoJob(&state, &name, 1, pass == 1);
            for (u64 start = PlatformNowMicroseconds(); state.gitPanel.reposJob && PlatformNowMicroseconds() - start < Millions(20); P__TestPause()) Prog_Tick(&state);
        }
        const Prog_Repo *repo = MapsGetPtrNull(state.gitPanel.repos, name);
        Check(repo && repo->branch.length && repo->changes == 0 && repo->ahead == 1 && repo->behind == 0);
        Prog_Release(&state);
    }
    Check(!P_DeleteItems(&arena, &repos, 1, false, NULL).code && !P_PathExists(repos));
    ArenaRelease(&arena);
}

// The pull button shows only where a pull can go through as it is: behind the upstream and not ahead of it, with no change not committed in a
// file the commits to pull change. Made here with git, which the tests need on the PATH.
function void TestPullable(TestFileFixture *fixture)
{
    Arena arena = {0};
    String repos = Prog_JoinPath(&arena, fixture->path, S("Pulls")), mine = Prog_JoinPath(&arena, repos, S("mine")), theirs = Prog_JoinPath(&arena, repos, S("theirs")), made = {0}, output = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Pulls"), true, &made).code);
    String init[] = { S("git"), S("init"), S("-q"), S("--bare"), S("origin.git") };
    String cloneMine[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("mine") }, cloneTheirs[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("theirs") };
    String add[] = { S("git"), S("add"), S("-A") }, fetch[] = { S("git"), S("fetch"), S("-q") }, push[] = { S("git"), S("push"), S("-q"), S("-u"), S("origin"), S("HEAD") };
    String commit[] = { S("git"), S("-c"), S("user.name=Test"), S("-c"), S("user.email=test@example.com"), S("-c"), S("commit.gpgsign=false"), S("commit"), S("-q"), S("-m"), S("c") };
    b32 ready = P_RunCommand(&arena, repos, init, CArrayCount(init), 10000, &output, false) && P_RunCommand(&arena, repos, cloneMine, CArrayCount(cloneMine), 10000, &output, false);
    ready = ready && !P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("a.txt")), S("a")).code && !P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("b.txt")), S("b")).code;
    ready = ready && P_RunCommand(&arena, mine, add, CArrayCount(add), 10000, &output, false) && P_RunCommand(&arena, mine, commit, CArrayCount(commit), 10000, &output, false) &&
            P_RunCommand(&arena, mine, push, CArrayCount(push), 10000, &output, false) && P_RunCommand(&arena, repos, cloneTheirs, CArrayCount(cloneTheirs), 10000, &output, false);
    // Another clone changes a.txt upstream, which this one then knows of.
    ready = ready && !P_WriteFile(&arena, Prog_JoinPath(&arena, theirs, S("a.txt")), S("theirs")).code && !P_CreateItem(&arena, theirs, S("build"), true, &made).code &&
            !P_WriteFile(&arena, Prog_JoinPath(&arena, theirs, S("build/config.h")), S("theirs")).code && P_RunCommand(&arena, theirs, add, CArrayCount(add), 10000, &output, false) &&
            P_RunCommand(&arena, theirs, commit, CArrayCount(commit), 10000, &output, false) && P_RunCommand(&arena, theirs, push, CArrayCount(push), 10000, &output, false) &&
            P_RunCommand(&arena, mine, fetch, CArrayCount(fetch), 10000, &output, false);
    Check(ready);
    if (ready) {
        Prog_GitStatus git = Prog_FindGitStatus(&arena, mine);
        Check(git.behind == 1 && git.ahead == 0 && git.pullable);
        // A change of its own to another file leaves it pullable; one to the file the pull changes does not.
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("b.txt")), S("mine")).code);
        Check(Prog_FindGitStatus(&arena, mine).pullable);
        // An untracked folder of its own where the pull brings a file, which status shows as one entry, stops it only with that file in it.
        String build = Prog_JoinPath(&arena, mine, S("build"));
        Check(!P_CreateItem(&arena, mine, S("build"), true, &made).code && !P_WriteFile(&arena, Prog_JoinPath(&arena, build, S("notes.txt")), S("mine")).code);
        Check(Prog_FindGitStatus(&arena, mine).pullable);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, build, S("config.h")), S("mine")).code && !Prog_FindGitStatus(&arena, mine).pullable);
        Check(!P_DeleteItems(&arena, &build, 1, false, NULL).code && Prog_FindGitStatus(&arena, mine).pullable);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("a.txt")), S("mine")).code);
        Check(!Prog_FindGitStatus(&arena, mine).pullable);
        // Ahead too, it could only merge.
        Check(P_RunCommand(&arena, mine, add, CArrayCount(add), 10000, &output, false) && P_RunCommand(&arena, mine, commit, CArrayCount(commit), 10000, &output, false));
        git = Prog_FindGitStatus(&arena, mine);
        Check(git.ahead == 1 && git.behind == 1 && !git.pullable);
    }
    Check(!P_DeleteItems(&arena, &repos, 1, false, NULL).code && !P_PathExists(repos));
    ArenaRelease(&arena);
}

// With git.fetch, the Git column fetches the repositories it shows, so that one behind its upstream says so without a fetch by hand.
function void TestRepoFetch(TestFileFixture *fixture)
{
    Arena arena = {0};
    String repos = Prog_JoinPath(&arena, fixture->path, S("Fetches")), theirs = Prog_JoinPath(&arena, repos, S("theirs")), made = {0}, output = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Fetches"), true, &made).code);
    String init[] = { S("git"), S("init"), S("-q"), S("--bare"), S("origin.git") }, cloneTheirs[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("theirs") };
    String cloneMine[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("mine") }, push[] = { S("git"), S("push"), S("-q"), S("-u"), S("origin"), S("HEAD") };
    String commit[] = { S("git"), S("-c"), S("user.name=Test"), S("-c"), S("user.email=test@example.com"), S("-c"), S("commit.gpgsign=false"), S("commit"), S("-q"), S("--allow-empty"), S("-m"), S("c") };
    b32 ready = P_RunCommand(&arena, repos, init, CArrayCount(init), 10000, &output, false) && P_RunCommand(&arena, repos, cloneTheirs, CArrayCount(cloneTheirs), 10000, &output, false) &&
                P_RunCommand(&arena, theirs, commit, CArrayCount(commit), 10000, &output, false) && P_RunCommand(&arena, theirs, push, CArrayCount(push), 10000, &output, false) &&
                P_RunCommand(&arena, repos, cloneMine, CArrayCount(cloneMine), 10000, &output, false) && P_RunCommand(&arena, theirs, commit, CArrayCount(commit), 10000, &output, false) &&
                P_RunCommand(&arena, theirs, push, CArrayCount(push), 10000, &output, false);
    Check(ready);
    if (ready) {
        Prog_State state = {0};
        Check(Prog_Init(&state, repos, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state));
        TestBrowsingCommand(&state, Prog_CommandKind_ColumnToggle, Prog_ColumnKind_Git);
        Check(Prog_ShowsGit(&state));
        Prog_RequestRepos(&state);
        // Every status known first, git.fetch turned on after starts the fetches all the same.
        for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(20) && (state.gitPanel.reposJob || state.gitPanel.reposNext < state.gitPanel.repos.header.count); P__TestPause()) {
            Prog_Tick(&state);
        }
        state.options.gitFetch = true;
        const Prog_Repo *mine = NULL;
        for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(30); P__TestPause()) {
            Prog_Tick(&state);
            mine = MapsGetPtrNull(state.gitPanel.repos, S("mine"));
            if (mine && mine->behind == 1 && !state.git.fetchJob && !state.gitPanel.reposJob) break;
        }
        Check(mine && mine->behind == 1 && mine->ahead == 0);
        Prog_Release(&state);
    }
    Check(!P_DeleteItems(&arena, &repos, 1, false, NULL).code && !P_PathExists(repos));
    ArenaRelease(&arena);
}

#if defined(__linux__)
// A repository's own config naming commands, as an unpacked one could, runs none of them when Lantern shows its status or fetches it: not its
// fsmonitor hook, a worktree's included, nor its clean filter, required or not, nor on a fetch its upload-pack program or hooks.
function void TestGitDistrust(TestFileFixture *fixture)
{
    Arena arena = {0};
    String repos = Prog_JoinPath(&arena, fixture->path, S("Distrust")), mine = Prog_JoinPath(&arena, repos, S("mine")), theirs = Prog_JoinPath(&arena, repos, S("theirs"));
    String mark = Prog_JoinPath(&arena, repos, S("ran")), made = {0}, output = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Distrust"), true, &made).code);
    String evil = StrFormat(&arena, "touch '%S'; false", mark), evilCat = StrFormat(&arena, "sh -c \"touch '%S'; cat\"", mark);
    String init[] = { S("git"), S("init"), S("-q"), S("--bare"), S("origin.git") }, cloneMine[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("mine") };
    String cloneTheirs[] = { S("git"), S("clone"), S("-q"), S("origin.git"), S("theirs") }, add[] = { S("git"), S("add"), S("-A") };
    String push[] = { S("git"), S("push"), S("-q"), S("-u"), S("origin"), S("HEAD") };
    String commit[] = { S("git"), S("-c"), S("user.name=Test"), S("-c"), S("user.email=test@example.com"), S("-c"), S("commit.gpgsign=false"), S("commit"), S("-q"), S("-m"), S("c") };
    String empty[] = { S("git"), S("-c"), S("user.name=Test"), S("-c"), S("user.email=test@example.com"), S("-c"), S("commit.gpgsign=false"), S("commit"), S("-q"), S("--allow-empty"), S("-m"), S("e") };
    b32 ready = P_RunCommand(&arena, repos, init, CArrayCount(init), 10000, &output, false) && P_RunCommand(&arena, repos, cloneMine, CArrayCount(cloneMine), 10000, &output, false) &&
                !P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S(".gitattributes")), S("*.txt filter=evil\n")).code &&
                !P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("a.txt")), S("a")).code && P_RunCommand(&arena, mine, add, CArrayCount(add), 10000, &output, false) &&
                P_RunCommand(&arena, mine, commit, CArrayCount(commit), 10000, &output, false) && P_RunCommand(&arena, mine, push, CArrayCount(push), 10000, &output, false) &&
                P_RunCommand(&arena, repos, cloneTheirs, CArrayCount(cloneTheirs), 10000, &output, false) &&
                P_RunCommand(&arena, theirs, empty, CArrayCount(empty), 10000, &output, false) && P_RunCommand(&arena, theirs, push, CArrayCount(push), 10000, &output, false);
    String settings[][2] = { { S("filter.evil.clean"), evilCat }, { S("filter.evil.required"), S("true") }, { S("extensions.worktreeConfig"), S("true") },
                             { S("remote.origin.uploadpack"), evil } };
    for (u32 i = 0; ready && i < CArrayCount(settings); ++i) {
        String set[] = { S("git"), S("config"), settings[i][0], settings[i][1] };
        ready = P_RunCommand(&arena, mine, set, CArrayCount(set), 10000, &output, false);
    }
    String worktree[] = { S("git"), S("config"), S("--worktree"), S("core.fsmonitor"), evil };
    ready = ready && P_RunCommand(&arena, mine, worktree, CArrayCount(worktree), 10000, &output, false) &&
            !P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S(".git/hooks/reference-transaction")), StrFormat(&arena, "#!/bin/sh\n%S\n", evil)).code &&
            !P_SetMode(&arena, Prog_JoinPath(&arena, mine, S(".git/hooks/reference-transaction")), 0755).code;
    Check(ready);
    if (ready) {
        // The file looks changed to git, which then cleans it to compare.
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, mine, S("a.txt")), S("a")).code);
        Prog_GitStatus git = Prog_FindGitStatus(&arena, mine);
        Check(git.branch.length && !P_PathExists(mark));
        Prog_State state = {0};
        Check(Prog_Init(&state, mine, NULL, NULL) && state.queues[Prog_Queue_Quick].initialized && TestWaitDirectory(&state));
        state.options.gitFetch = true;
        Prog_RequestGitStatus(&state, mine);
        for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(20) && state.gitPanel.status.behind != 1; P__TestPause()) Prog_Tick(&state);
        Check(state.gitPanel.status.behind == 1 && !P_PathExists(mark));
        Prog_Release(&state);
    }
    Check(!P_DeleteItems(&arena, &repos, 1, false, NULL).code && !P_PathExists(repos));
    ArenaRelease(&arena);
}
#endif

// Git: a folder's branch and changes, read through the git program.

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

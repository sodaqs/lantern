// A newer release looked for, downloaded and started, and the reports of crashes.

// The folder crash reports go to, in the cache folder.
function String Prog_CrashFolder(Arena *arena, const Prog_State *state)
{
    return state->cacheDirectory.length ? Prog_JoinPath(arena, state->cacheDirectory, NoTr("Crashes")) : (String){0};
}

// Offers the newest crash report no start has offered yet to be reported, after marking every new one offered (".seen" before its extension).
function void Prog_CheckCrashes(Prog_State *state)
{
    Scratch scratch = GetScratch();
    String folder = Prog_CrashFolder(scratch.arena, state), newest = {0};
    i64 newestTime = INT64_MIN;
    P_DirectoryResult listing = folder.length ? P_EnumerateDirectory(scratch.arena, folder, NULL) : (P_DirectoryResult){0};
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        const P_File *file = &listing.files.v[i];
        if (file->kind != P_FileKind_File || Prog_ContainsFolded(file->name, S(".seen."))) continue;
        Index dot = StrIndexChar(file->name, '.', SSF_SearchBackwards);
        String seen = dot.exists ? StrFormat(scratch.arena, "%S.seen%S", StrFromTo(file->name, 0, (i64)dot.value), StrFrom(file->name, dot.value)) : StrFormat(scratch.arena, "%S.seen.", file->name);
        if (P_RenamePath(scratch.arena, folder, file->name, seen).code) continue;
        if (file->modifiedTimeUnix >= newestTime) newestTime = file->modifiedTimeUnix, newest = seen;
    }
    if (newest.length) {
        state->updates.crashReport = StrCopy(&state->settingsArena, newest);
        // Without a repository to report it to, the report is only kept, in the cache folder's Crashes.
        if (!Prog_HasRepository) {
            Prog_Notify(state, Prog_NoticeKind_Warning, S("crash.report"), Tr("Lantern closed unexpectedly"), Tr("A crash report was saved in the Crashes folder of Lantern's cache."));
            ReleaseScratch(scratch);
            return;
        }
#if defined(_WIN32)
        String message = Tr("A crash report was saved. Report on GitHub opens a new issue and copies the report: paste it into the issue (Ctrl+V) before submitting.");
#else
        String message = Tr("A crash report was saved. Report on GitHub opens a new issue with the report filled in, to look over before submitting.");
#endif
        Prog_NotifyAction(state, Prog_NoticeKind_Warning, S("crash.report"), Tr("Lantern closed unexpectedly"), message, Prog_CommandKind_CrashReport, Tr("Report on GitHub"));
    }
    ReleaseScratch(scratch);
}

#define Prog_UpdateFile S("Update.conf")

#if defined(_WIN32)
#define Prog_ReleaseArchive S("-windows-x64.zip")
#else
#define Prog_ReleaseArchive S("-linux-x64.tar.gz")
#endif
// The first three numbers of a version, as of "v1.2.3", "1.2.3-4-gabc" or "0.1.0+abc", the ones it lacks left at 0.
function void Prog__VersionNumbers(String version, u64 numbers[3])
{
    u64 at = version.length && (version.value[0] == 'v' || version.value[0] == 'V') ? 1 : 0;
    for (u32 n = 0; n < 3 && at < version.length && version.value[at] >= '0' && version.value[at] <= '9'; ++n) {
        while (at < version.length && version.value[at] >= '0' && version.value[at] <= '9') numbers[n] = numbers[n] * 10 + (u64)(version.value[at++] - '0');
        if (at >= version.length || version.value[at] != '.') break;
        ++at;
    }
}

// Whether version `release` comes after `current`, as LANTERN_VERSION names this build; a build past a release's tag is that release's or later.
function b32 Prog_VersionNewer(String release, String current)
{
    u64 a[3] = {0}, b[3] = {0};
    Prog__VersionNumbers(release, a);
    Prog__VersionNumbers(current, b);
    for (u32 i = 0; i < 3; ++i) if (a[i] != b[i]) return a[i] > b[i];
    return false;
}

// The text of the next `"key": "..."` in `json` from `*at` on, which moves past it; empty when there is none. Its escapes but \u are undone.
function String Prog__ReleaseText(Arena *arena, String json, String key, u64 *at)
{
    String quoted = StrFormat(arena, "\"%S\"", key);
    while (*at < json.length) {
        Index found = StrIndexStr(StrFrom(json, *at), quoted, SSF_None);
        if (!found.exists) break;
        u64 i = *at + found.value + quoted.length;
        *at = i;
        while (i < json.length && (json.value[i] == ' ' || json.value[i] == '\t' || json.value[i] == '\r' || json.value[i] == '\n')) ++i;
        if (i >= json.length || json.value[i] != ':') continue;
        for (++i; i < json.length && (json.value[i] == ' ' || json.value[i] == '\t' || json.value[i] == '\r' || json.value[i] == '\n');) ++i;
        if (i >= json.length || json.value[i] != '"') continue;
        StrBuilder value = {0};
        for (++i; i < json.length && json.value[i] != '"'; ++i) {
            char c = json.value[i];
            if (c == '\\' && i + 1 < json.length) {
                c = json.value[++i];
                c = c == 'n' ? '\n' : c == 't' ? '\t' : c;
            }
            StrBuildChar(arena, &value, c);
        }
        *at = i;
        return value.buffer;
    }
    *at = json.length;
    return (String){0};
}

// The release GitHub's answer for the latest one describes, with this system's archive among its files.
function Prog_LatestRelease Prog_ParseRelease(Arena *arena, String json)
{
    Prog_LatestRelease result = {0};
    u64 at = 0;
    String tag = Prog__ReleaseText(arena, json, S("tag_name"), &at);
    if (!tag.length) return result;
    result.fetched = true;
    result.version = tag.value[0] == 'v' || tag.value[0] == 'V' ? StrFrom(tag, 1) : tag;
    result.page = StrFormat(arena, "%s/releases/tag/%S", Prog_RepositoryUrl, tag);
    at = 0;
    for (String url; (url = Prog__ReleaseText(arena, json, S("browser_download_url"), &at)).length;) {
        if (url.length > Prog_ReleaseArchive.length && StrIsEqual(StrFrom(url, url.length - Prog_ReleaseArchive.length), Prog_ReleaseArchive)) result.asset = url;
    }
    return result;
}

// Update.conf: when GitHub was last asked, the latest release it gave and the version offered last, a line each.
function String Prog_UpdateText(Arena *arena, i64 checked, const Prog_LatestRelease *release, String shown)
{
    return StrFormat(arena, "checked %" PRId64 "\nversion %S\npage %S\nasset %S\nshown %S\n", checked, release->version, release->page, release->asset, shown);
}

// What the last run learned of the latest release, kept only while it is newer than this build, as it is not once this build is that release.
function void Prog_ReadUpdate(Prog_State *state)
{
    ArenaClear(&state->updates.arena);
    state->updates.latest = (Prog_LatestRelease){0};
    state->updates.shown = (String){0};
    state->updates.checked = 0;
    // Without a repository nothing is offered, whatever an older build that asked another project left in the cache.
    if (!Prog_HasRepository) return;
    String text = {0};
    if (!state->cacheDirectory.length || !P_ReadFile(&state->updates.arena, Prog_JoinPath(&state->updates.arena, state->cacheDirectory, Prog_UpdateFile), &text)) return;
    ArrayStr lines = StrSplit(&state->updates.arena, text, '\n');
    for (u64 i = 0; i < lines.header.count; ++i) {
        String line = lines.v[i];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        Index space = StrIndexChar(line, ' ', SSF_None);
        String word = space.exists ? StrFromTo(line, 0, (i64)space.value) : line, value = space.exists ? StrFrom(line, space.value + 1) : (String){0};
        u64 number = 0;
        if (StrIsEqual(word, S("checked")) && Prog_TakeNumber(&value, &number)) state->updates.checked = (i64)number;
        else if (StrIsEqual(word, S("version"))) state->updates.latest.version = value;
        else if (StrIsEqual(word, S("page"))) state->updates.latest.page = value;
        else if (StrIsEqual(word, S("asset"))) state->updates.latest.asset = value;
        else if (StrIsEqual(word, S("shown"))) state->updates.shown = value;
    }
    if (!Prog_VersionNewer(state->updates.latest.version, S(LANTERN_VERSION))) state->updates.latest = (Prog_LatestRelease){0};
}

// GitHub's answer for the latest release, or LANTERN_UPDATE_URL's in its place, as a test gives a file's; none without a repository.
function String Prog__ReleasesUrl(Arena *arena)
{
    String url = P_EnvironmentValue(arena, S("LANTERN_UPDATE_URL"));
    if (url.length || !Prog_HasRepository) return url;
    return StrFormat(arena, "https://api.github.com/repos/%s/releases/latest", Prog_Repository);
}

typedef struct Prog__UpdateCheckInput {
    String file;   // Update.conf, which keeps what was found for the next runs
    String url;
    String shown;  // the version offered last
} Prog__UpdateCheckInput;

// With curl, which comes with Windows 10 and later and with Linux desktops.
function void Prog__UpdateCheckRun(P_Job *job)
{
    const Prog__UpdateCheckInput *input = job->input;
    Prog_LatestRelease *result = job->result = ArenaPushStruct(&job->arena, Prog_LatestRelease);
    String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("20"), S("-H"), S("Accept: application/vnd.github+json"), S("-H"), S("User-Agent: Lantern"), input->url };
    String answer = {0};
    if (P_RunCommand(&job->arena, Prog_ParentPath(input->file), arguments, CArrayCount(arguments), 30000, &answer, false)) *result = Prog_ParseRelease(&job->arena, answer);
    if (result->fetched) {
        result->notify = Prog_VersionNewer(result->version, S(LANTERN_VERSION)) && !StrIsEqual(result->version, input->shown);
        P_WriteFile(&job->arena, input->file, Prog_UpdateText(&job->arena, P_NowUnix(), result, result->notify ? result->version : input->shown));
    }
}

function b32 Prog__UpdateCheckDone(Prog_State *state, P_Job *job)
{
    if (state->updates.job == job) state->updates.job = NULL;
    Prog_LatestRelease *release = job->result;
    b32 manual = state->updates.manual;
    state->updates.manual = false;
    if (release && release->fetched) {
        // What the job kept, now here: the release while it is newer, and the version offered last.
        b32 newer = Prog_VersionNewer(release->version, S(LANTERN_VERSION));
        String shown = StrCopy(&state->frameArena, release->notify ? release->version : state->updates.shown);
        ArenaClear(&state->updates.arena);
        state->updates.shown = StrCopy(&state->updates.arena, shown);
        state->updates.latest = !newer ? (Prog_LatestRelease){0} : (Prog_LatestRelease){ StrCopy(&state->updates.arena, release->version), StrCopy(&state->updates.arena, release->page),
                                                                      StrCopy(&state->updates.arena, release->asset), true, false };
        if (newer && (release->notify || manual)) {
            b32 own = release->asset.length != 0;
            Prog_NotifyAction(state, Prog_NoticeKind_Info, S("update.available"), StrFormat(&state->frameArena, TrF("Lantern %S is out"), release->version),
                              own ? Tr("Update downloads it and starts Lantern again in it, with the panels and tabs as they are.") : Tr("Its page has the downloads."),
                              Prog_CommandKind_UpdateInstall, own ? Tr("Update") : Tr("Open Page"));
        } else if (manual && !newer) {
            Prog_Notify(state, Prog_NoticeKind_Info, S("update.none"), Tr("Lantern is up to date"), StrFormat(&state->frameArena, TrF("%S is the latest version."), S(LANTERN_VERSION)));
        }
    } else if (manual) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't check for updates"), Tr("GitHub did not answer, or curl is missing."));
    }
    return true;
}

global const Prog_JobType Prog_UpdateCheckJob = { .name = "UpdateCheck", .queue = Prog_Queue_Tools, .run = Prog__UpdateCheckRun, .done = Prog__UpdateCheckDone };

// Asks GitHub for the latest release in a job; `manual`, from Check For Updates, says so when there is nothing newer.
function void Prog_CheckForUpdates(Prog_State *state, b32 manual)
{
    state->updates.manual |= manual;
    if (state->updates.job || !state->cacheDirectory.length) return;
    // Not again for a day, whatever the answer.
    state->updates.checked = P_NowUnix();
    P_Job *job = Prog_JobCreate(state, &Prog_UpdateCheckJob, Prog_JobOwner_Window);
    Prog__UpdateCheckInput *input = job->input = ArenaPushStruct(&job->arena, Prog__UpdateCheckInput);
    input->file = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_UpdateFile);
    input->url = Prog__ReleasesUrl(&job->arena);
    if (!input->url.length) {
        P_JobRelease(job);
        return;
    }
    input->shown = StrCopy(&job->arena, state->updates.shown);
    state->updates.job = job;
    state->updates.installing = false;
    P_JobSubmit(job);
}

typedef struct Prog__UpdateInstallInput {
    String executable;      // the one running
    String asset, version;  // the release's archive, by its address
} Prog__UpdateInstallInput;

// The archive comes down into a folder in this run's own, and the executable in it takes the running one's place.
function void Prog__UpdateInstallRun(P_Job *job)
{
    const Prog__UpdateInstallInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    String run = P_RunFolder(&job->arena), created = {0};
    *error = run.length ? P_CreateItem(&job->arena, run, NoTr("Update"), true, &created) : (P_FileError){ 1, TrMark("There is no folder to download into.") };
    String folder = Prog_JoinPath(&job->arena, run, created), archive = Prog_JoinPath(&job->arena, folder, Prog_FolderName(input->asset)), output = {0};
    String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("600"), S("-o"), archive, input->asset };
    if (!error->code && !P_RunCommand(&job->arena, folder, arguments, CArrayCount(arguments), 660000, &output, true)) *error = (P_FileError){ 1, TrMark("The download failed.") };
#if defined(_WIN32)
    String inner = {0}, name = S("Lantern.exe");
#else
    String inner = StrFormat(&job->arena, "lantern-%S", input->version), name = S("lantern");
#endif
    if (!error->code) *error = P_ExtractArchive(&job->arena, archive, inner, &name, 1, folder, NULL, &job->cancelToken);
    String executable = Prog_JoinPath(&job->arena, folder, name);
    if (!error->code && !P_PathExists(executable)) *error = (P_FileError){ 1, TrMark("The download holds no Lantern for this system.") };
    if (!error->code) *error = P_ReplaceExecutable(&job->arena, input->executable, executable);
}

function b32 Prog__UpdateInstallDone(Prog_State *state, P_Job *job)
{
    const Prog__UpdateInstallInput *input = job->input;
    if (state->updates.job == job) state->updates.job = NULL;
    state->updates.installing = false;
    const P_FileError *error = job->result;
    if (error && !error->code) {
        state->updates.executable = StrCopy(&state->updates.arena, input->executable);
        state->updates.ready = true;
    } else {
        Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't update Lantern"), error ? Prog_Tr(error->message) : (String){0});
    }
    return true;
}

global const Prog_JobType Prog_UpdateInstallJob = { .name = "UpdateInstall", .queue = Prog_Queue_Tools, .run = Prog__UpdateInstallRun, .done = Prog__UpdateInstallDone };

// Downloads the newer release in a job and puts it in place of the running executable, which then starts again; without an archive for this
// system, the release's page opens instead.
function void Prog_InstallUpdate(Prog_State *state)
{
    if (!state->updates.latest.version.length || state->updates.job || state->updates.ready) return;
    if (!state->updates.latest.asset.length) {
        P_OpenUrl(&state->frameArena, state->updates.latest.page);
        return;
    }
    P_Job *job = Prog_JobCreate(state, &Prog_UpdateInstallJob, Prog_JobOwner_Window);
    Prog__UpdateInstallInput *input = job->input = ArenaPushStruct(&job->arena, Prog__UpdateInstallInput);
    input->executable = P_ExecutablePath(&job->arena);
    input->asset = StrCopy(&job->arena, state->updates.latest.asset);
    input->version = StrCopy(&job->arena, state->updates.latest.version);
    state->updates.job = job;
    state->updates.installing = true;
    P_JobSubmit(job);
    Prog_Notify(state, Prog_NoticeKind_Info, S("update.downloading"), StrFormat(&state->frameArena, TrF("Downloading Lantern %S..."), state->updates.latest.version), (String){0});
}

// Each frame: looks for a newer release, and starts one that was put in place.
function void Prog_UpdatesTick(Prog_State *state)
{
    // GitHub is asked for a newer release at most once a day, by the main window.
    if (state->options.checkUpdates && !state->opening && !state->window.separateWindow && !state->updates.job && state->cacheDirectory.length && P_NowUnix() - state->updates.checked >= 86400) {
        Prog_CheckForUpdates(state, false);
    }
    // A new version in place starts, as this one quits, once the copies and downloads under way are done.
    if (state->updates.ready) {
        b32 busy = false;
        for (u32 i = 0; i < Prog_TransferSlots; ++i) busy |= state->files.transfers[i].job != NULL;
        busy |= Prog_OpenedUnsent(state, NULL) != 0;
        if (!busy) {
            state->updates.ready = false;
            P_FileError error = P_Restart(&state->frameArena, state->updates.executable);
            if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't start the new Lantern"), error.message);
            else PlatformWindowClose();
        }
    }
}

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
        state->crashReport = StrCopy(&state->settingsArena, newest);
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
    ArenaClear(&state->updateArena);
    state->update = (Prog_LatestRelease){0};
    state->updateShown = (String){0};
    state->updateChecked = 0;
    // Without a repository nothing is offered, whatever an older build that asked another project left in the cache.
    if (!Prog_HasRepository) return;
    String text = {0};
    if (!state->cacheDirectory.length || !P_ReadFile(&state->updateArena, Prog_JoinPath(&state->updateArena, state->cacheDirectory, Prog_UpdateFile), &text)) return;
    ArrayStr lines = StrSplit(&state->updateArena, text, '\n');
    for (u64 i = 0; i < lines.header.count; ++i) {
        String line = lines.v[i];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        Index space = StrIndexChar(line, ' ', SSF_None);
        String word = space.exists ? StrFromTo(line, 0, (i64)space.value) : line, value = space.exists ? StrFrom(line, space.value + 1) : (String){0};
        u64 number = 0;
        if (StrIsEqual(word, S("checked")) && Prog_TakeNumber(&value, &number)) state->updateChecked = (i64)number;
        else if (StrIsEqual(word, S("version"))) state->update.version = value;
        else if (StrIsEqual(word, S("page"))) state->update.page = value;
        else if (StrIsEqual(word, S("asset"))) state->update.asset = value;
        else if (StrIsEqual(word, S("shown"))) state->updateShown = value;
    }
    if (!Prog_VersionNewer(state->update.version, S(LANTERN_VERSION))) state->update = (Prog_LatestRelease){0};
}

// GitHub's answer for the latest release, or LANTERN_UPDATE_URL's in its place, as a test gives a file's; none without a repository.
function String Prog__ReleasesUrl(Arena *arena)
{
    String url = P_EnvironmentValue(arena, S("LANTERN_UPDATE_URL"));
    if (url.length || !Prog_HasRepository) return url;
    return StrFormat(arena, "https://api.github.com/repos/%s/releases/latest", Prog_Repository);
}

// Asks GitHub for the latest release in a job; `manual`, from Check For Updates, says so when there is nothing newer.
function void Prog_CheckForUpdates(Prog_State *state, b32 manual)
{
    state->updateManual |= manual;
    if (state->updateJob || !state->cacheDirectory.length) return;
    // Not again for a day, whatever the answer.
    state->updateChecked = P_NowUnix();
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Tools], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_UpdateCheck;
    input->path = Prog_JoinPath(&job->arena, state->cacheDirectory, Prog_UpdateFile);
    input->name = Prog__ReleasesUrl(&job->arena);
    if (!input->name.length) {
        P_JobRelease(job);
        return;
    }
    input->newName = StrCopy(&job->arena, state->updateShown);
    job->input = input;
    state->updateJob = job;
    state->updateInstalling = false;
    P_JobSubmit(job);
}

// Downloads the newer release in a job and puts it in place of the running executable, which then starts again; without an archive for this
// system, the release's page opens instead.
function void Prog_InstallUpdate(Prog_State *state)
{
    if (!state->update.version.length || state->updateJob || state->updateReady) return;
    if (!state->update.asset.length) {
        P_OpenUrl(&state->frameArena, state->update.page);
        return;
    }
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Tools], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_UpdateInstall;
    input->path = P_ExecutablePath(&job->arena);
    input->name = StrCopy(&job->arena, state->update.asset);
    input->newName = StrCopy(&job->arena, state->update.version);
    job->input = input;
    state->updateJob = job;
    state->updateInstalling = true;
    P_JobSubmit(job);
    Prog_Notify(state, Prog_NoticeKind_Info, S("update.downloading"), StrFormat(&state->frameArena, TrF("Downloading Lantern %S..."), state->update.version), (String){0});
}

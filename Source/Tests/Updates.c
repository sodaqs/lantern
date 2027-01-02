// Program/Updates/: a newer release found and put in place.

// A newer release is told from this build's version, found in GitHub's answer with this system's archive, kept in Update.conf between runs, and
// put in place of an executable as the update does.
function void TestUpdates(TestFileFixture *fixture)
{
    Arena arena = {0};
    Check(Prog_VersionNewer(S("1.2.0"), S("1.1.9")) && Prog_VersionNewer(S("v1.10.0"), S("1.9.5")) && Prog_VersionNewer(S("0.2.0"), S("0.1.0+abc1234")));
    Check(!Prog_VersionNewer(S("1.2.0"), S("1.2.0")) && !Prog_VersionNewer(S("1.2.0"), S("1.2.0-3-gabc1234-dirty")) && !Prog_VersionNewer(S("1.2"), S("1.2.0")));
    Check(!Prog_VersionNewer((String){0}, S("0.1.0")) && !Prog_VersionNewer(S("1.1.9"), S("1.2.0")));
    String answer = S("{\"url\": \"x\", \"html_url\": \"https://example.com/releases/tag/v1.3.0\", \"tag_name\": \"v1.3.0\", \"assets\": ["
                      "{\"name\": \"Lantern-1.3.0-windows-x64.zip\", \"browser_download_url\": \"https:\\/\\/example.com/Lantern-1.3.0-windows-x64.zip\"},"
                      "{\"name\": \"lantern-1.3.0-linux-x64.tar.gz\", \"browser_download_url\" : \"https://example.com/lantern-1.3.0-linux-x64.tar.gz\"}]}");
    Prog_LatestRelease release = Prog_ParseRelease(&arena, answer);
    Check(release.fetched && StrIsEqual(release.version, S("1.3.0")) && StrIsEqual(release.page, S(Prog_RepositoryUrl "/releases/tag/v1.3.0")));
    Check(TestEndsWith(release.asset, P_ReleaseShapeOf(&arena, release.version).ending) && StrIsEqual(StrFromTo(release.asset, 0, 20), S("https://example.com/")));
    Check(!Prog_ParseRelease(&arena, S("{\"message\": \"Not Found\"}")).fetched);
    // Kept while it is newer than this build, and the version offered last either way.
    Prog_State state = {0};
    state.cacheDirectory = fixture->path;
    String file = Prog_JoinPath(&arena, fixture->path, Prog_UpdateFile);
    Prog_LatestRelease later = { S("999.0.0"), S("https://example.com/page"), S("https://example.com/a.zip"), true, false };
    Check(!P_WriteFile(&arena, file, Prog_UpdateText(&arena, 1234, &later, S("999.0.0"))).code);
    Prog_ReadUpdate(&state);
    // Without the project's repository, nothing is read back.
    if (!Prog_HasRepository) Check(!state.updates.checked && !state.updates.latest.version.length);
    else Check(state.updates.checked == 1234 && StrIsEqual(state.updates.latest.version, S("999.0.0")) && StrIsEqual(state.updates.latest.asset, S("https://example.com/a.zip")) && StrIsEqual(state.updates.shown, S("999.0.0")));
    Prog_LatestRelease old = { S("0.0.1"), S("p"), S("a"), true, false };
    Check(!P_WriteFile(&arena, file, Prog_UpdateText(&arena, 5, &old, S("0.0.1"))).code);
    Prog_ReadUpdate(&state);
    Check(!state.updates.latest.version.length && (!Prog_HasRepository || StrIsEqual(state.updates.shown, S("0.0.1"))));
    ArenaRelease(&state.updates.arena);
    P__TestRemovePath(fixture, Prog_UpdateFile, false);
    // The new file takes the old one's place; on Windows the old one moves aside, as the running one has to.
    String executable = Prog_JoinPath(&arena, fixture->path, S("app.exe")), replacement = Prog_JoinPath(&arena, fixture->path, S("new.bin")), contents = {0};
    Check(!P_WriteFile(&arena, executable, S("old")).code && !P_WriteFile(&arena, replacement, S("new")).code);
    Check(!P_ReplaceExecutable(&arena, executable, replacement).code && P_ReadFile(&arena, executable, &contents) && StrIsEqual(contents, S("new")) && !P_PathExists(replacement));
#if defined(_WIN32)
    Check(P_ReadFile(&arena, Prog_JoinPath(&arena, fixture->path, S("app.old.exe")), &contents) && StrIsEqual(contents, S("old")));
    // While an older copy still runs from that name, held open here as a running one is, the next one moved aside takes a name of its own;
    // both go once nothing holds them.
    {
        wchar *held = P__FilePathWide(&arena, P_NativePath(&arena, Prog_JoinPath(&arena, fixture->path, S("app.old.exe"))));
        HANDLE handle = CreateFileW(held, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        Check(handle != INVALID_HANDLE_VALUE && !P_WriteFile(&arena, replacement, S("newer")).code);
        Check(!P_ReplaceExecutable(&arena, executable, replacement).code && P_ReadFile(&arena, executable, &contents) && StrIsEqual(contents, S("newer")));
        String second = StrFormat(&arena, "app.old-%u.exe", (u32)GetCurrentProcessId());
        Check(P_ReadFile(&arena, Prog_JoinPath(&arena, fixture->path, second), &contents) && StrIsEqual(contents, S("new")));
        P_RemoveReplaced(executable);
        Check(P_PathExists(Prog_JoinPath(&arena, fixture->path, S("app.old.exe"))) && !P_PathExists(Prog_JoinPath(&arena, fixture->path, second)));
        if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle);
        P_RemoveReplaced(executable);
        Check(!P_PathExists(Prog_JoinPath(&arena, fixture->path, S("app.old.exe"))));
    }
#endif
    P__TestRemovePath(fixture, S("app.exe"), false);
    Check(P_ExecutablePath(&arena).length);
    ArenaRelease(&arena);
}

// A crash report the last run left is offered once, with a button to report it, and marked as offered; the issue's text goes into its link
// encoded.
function void TestCrashReport(TestFileFixture *fixture)
{
    Arena arena = {0};
    Check(P__TestMakeDirectory(fixture, S("CrashCache")) && P__TestMakeDirectory(fixture, S("CrashCache/Crashes")) &&
          P__TestWriteFile(fixture, S("CrashCache/Crashes/Lantern-0.1.0-1.dmp"), 4, false));
    Prog_State crashed = { .cacheDirectory = Prog_JoinPath(&arena, fixture->path, S("CrashCache")) };
    Prog_CheckCrashes(&crashed);
    Check(crashed.notices.count == 1 && crashed.notices.v[0].action == (Prog_HasRepository ? Prog_CommandKind_CrashReport : 0) && StrIsEqual(crashed.updates.crashReport, S("Lantern-0.1.0-1.seen.dmp")));
    Check(P_PathExists(Prog_JoinPath(&arena, fixture->path, S("CrashCache/Crashes/Lantern-0.1.0-1.seen.dmp"))));
    Prog_CheckCrashes(&crashed);
    Check(crashed.notices.count == 1);
    Check(StrIsEqual(Prog_UrlEncode(&arena, S("a b/c\n~")), S("a%20b%2Fc%0A~")));
    Check(P__TestRemovePath(fixture, S("CrashCache/Crashes/Lantern-0.1.0-1.seen.dmp"), false) && P__TestRemovePath(fixture, S("CrashCache/Crashes"), true) &&
          P__TestRemovePath(fixture, S("CrashCache"), true));
    ArenaRelease(&arena);
}

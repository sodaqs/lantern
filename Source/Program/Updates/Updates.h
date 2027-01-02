#pragma once

// Newer releases, and reports of crashes.

// The latest release GitHub gives: its version, the tag without the v, its page and the archive of this system's build. `fetched` once GitHub
// answered, and `notify` while it is newer than this build and was not offered before.
typedef struct Prog_LatestRelease {
    String version;
    String page;
    String asset;
    b32 fetched;
    b32 notify;
} Prog_LatestRelease;

// A newer release looked for and installed, and the crash report to send.
typedef struct Prog_UpdatesState {
    // A release newer than this build, in the arena, as GitHub gave it at most a day ago, which Update.conf in the cache folder keeps between runs with
    // when it was asked (checked) and the version offered last (shown). The job asks again or, with `installing`, downloads it and puts it in
    // place of `executable`, which starts again once `ready` and no copies are under way.
    Arena arena;
    Prog_LatestRelease latest;
    String shown;
    String executable;
    i64 checked;
    P_Job *job;
    b32 installing;
    b32 manual;         // Check For Updates asked, which says so when there is nothing newer
    b32 ready;
    String crashReport;       // the crash report the last start found, in settingsArena, which Report on GitHub offers
} Prog_UpdatesState;

// Updates.c
function String Prog_CrashFolder(Arena *arena, const Prog_State *state);
function b32 Prog_VersionNewer(String release, String current);
function Prog_LatestRelease Prog_ParseRelease(Arena *arena, String json);
function String Prog_UpdateText(Arena *arena, i64 checked, const Prog_LatestRelease *release, String shown);
function void Prog_ReadUpdate(Prog_State *state);
function void Prog_CheckForUpdates(Prog_State *state, b32 manual);
function void Prog_InstallUpdate(Prog_State *state);
function void Prog_UpdatesTick(Prog_State *state);

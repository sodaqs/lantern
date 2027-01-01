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

// Updates.c
function String Prog_CrashFolder(Arena *arena, const Prog_State *state);
function b32 Prog_VersionNewer(String release, String current);
function Prog_LatestRelease Prog_ParseRelease(Arena *arena, String json);
function String Prog_UpdateText(Arena *arena, i64 checked, const Prog_LatestRelease *release, String shown);
function void Prog_ReadUpdate(Prog_State *state);
function void Prog_CheckForUpdates(Prog_State *state, b32 manual);
function void Prog_InstallUpdate(Prog_State *state);
function void Prog_UpdatesTick(Prog_State *state);

#pragma once

// The window as a whole, which knows every feature.

// App.c
function b32 Prog_Init(Prog_State *state, String path, P_JobWakeCallback *wake, void *user);
function b32 Prog_Tick(Prog_State *state);
function void Prog_Release(Prog_State *state);
function void Prog_LoadSettings(Prog_State *state, String configDirectory, String cacheDirectory);
function b32 Prog_ReadyToShow(const Prog_State *state);
function void Prog_StartUp(Prog_State *state);

// Drops.c
function void Prog_AimDrop(Prog_State *state);
function b32 Prog_TakeDrops(Prog_State *state);

// RunCommands.c
function b32 Prog_ProcessCommands(Prog_State *state);

// Input.c
function void Prog_HandleInput(Prog_State *state, PlatformEventList events);

// Window.c
function void Prog_BuildUI(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale);

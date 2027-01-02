#pragma once

// The notices in the window's corner.

// The kinds of notice not shown.
typedef struct Prog_MutedState {
    Arena arena;
    ArrayStr kinds;  // as MutedNotices.conf has them
    b32 open;        // the dropdown of them under their option
} Prog_MutedState;

// Notices.c
function b32 Prog_NoticesSettle(Prog_State *state);
function void Prog_CloseMuted(Prog_State *state);
function b32 Prog_MutedInput(Prog_State *state, const PlatformEvent *event, u64 order);
function void Prog_NotifyWinEKey(Prog_State *state);
function String Prog_NoticeKindName(Arena *arena, String key);

// NoticeCards.c
function u64 Prog_NoticeLeft(const Prog_Notice *notice, u64 now);
function void Prog_MutedDropdown(Prog_State *state, const Prog_Metrics *m);
function b32 Prog_NarrowCard(f32 width, const Prog_Metrics *m);
function void Prog_Notices(Prog_State *state, Prog_CardStack stack, const Prog_Metrics *m);

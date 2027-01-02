#pragma once

// The notices at the window's foot.

// The kinds of notice not shown.
typedef struct Prog_MutedState {
    Arena arena;
    ArrayStr kinds;  // as MutedNotices.conf has them
    b32 open;        // the dropdown of them under their option
} Prog_MutedState;

// Notices.c
function void Prog_CloseMuted(Prog_State *state);
function b32 Prog_MutedInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_NoticeInput(Prog_State *state, const PlatformEvent *event, u64 order);
function void Prog_NotifyWinEKey(Prog_State *state);
function String Prog_NoticeKindName(Arena *arena, String key);

// NoticeCards.c
function void Prog_MutedDropdown(Prog_State *state, const Prog_Metrics *m);
function Prog_ToastsPlace Prog_NoticesPlace(Prog_State *state, R_Rect area, const Prog_Metrics *m);
function void Prog_Notices(Prog_State *state, Prog_ToastsPlace place, f32 cards, const Prog_Metrics *m);

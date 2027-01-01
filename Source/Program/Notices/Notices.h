#pragma once

// The notices in the window's corner.

// A copy or move's result: where each item went, for undoing it.
// A notice in the window's corner: an error stays until closed, a warning and an info fade after a while, and the same one again counts up.
typedef enum Prog_NoticeKind {
    Prog_NoticeKind_Info,
    Prog_NoticeKind_Warning,
    Prog_NoticeKind_Error,
    Prog_NoticeKind_Count,
} Prog_NoticeKind;

typedef struct Prog_Notice {
    u64 id;       // keys its card and its buttons' commands
    u64 since;    // when it came, or came again, or was last under the pointer, which its fading counts from
    enum8(Prog_NoticeKind) kind;
    b8 stays;     // stays until closed whatever its kind, for what holds until the user acts
    u32 count;
    u32 titleLength, messageLength, keyLength;
    u8 key[48];   // what kind of notice it is, as "rename.failed", which muting it keeps out from then on
    u8 title[160];
    u8 message[640];
    // A button under the message that runs `action` with the notice as its row; a notice with one stays until it is used or closed.
    u16 action;
    u32 actionLength;
    u8 actionLabel[32];
} Prog_Notice;

enum { Prog_MaxNotices = 5 };

// Notices.c
function String Prog_CutUtf8(String text, u64 most);
function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message);
function void Prog_NotifyWinEKey(Prog_State *state);
function String Prog__NoticeKey(Arena *arena, String verb);
function String Prog_NoticeKindName(Arena *arena, String key);
function void Prog_NotifyAction(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message, Prog_CommandKind action, String label);

// NoticeCards.c
function u64 Prog_NoticeLeft(const Prog_Notice *notice, u64 now);
function void Prog__MutedDropdown(Prog_State *state, const Prog_Metrics *m);
function b32 Prog__NarrowCard(f32 width, const Prog_Metrics *m);
function void Prog__Notices(Prog_State *state, Prog__CardStack stack, const Prog_Metrics *m);

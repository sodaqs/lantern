#pragma once

// Commands, hotkeys, saved lists, icons and jobs: what every feature uses.

// Prog_CommandKind is generated from Program/Commands.txt.
#include "Meta/Commands.meta.h"

typedef struct Prog_Command Prog_Command;
typedef struct Prog_State Prog_State;

// Where a command's hotkeys work: the browser, any text box, the rename box (before the text box's), Go To, the folder dropdown, or every program.
// A key may mean a command in each.
typedef enum Prog_HotkeyScope {
    Prog_HotkeyScope_Browser,
    Prog_HotkeyScope_Text,
    Prog_HotkeyScope_Rename,
    Prog_HotkeyScope_GoTo,
    Prog_HotkeyScope_Files,
    Prog_HotkeyScope_Global,
    Prog_HotkeyScope_Count,
} Prog_HotkeyScope;

typedef struct Prog_CommandDesc {
    String name;
    String label;    // empty for internal commands that never reach a palette or menu
    String aliases;  // comma-separated search words
    String tooltip;
    b32 noRepeat;    // ignore auto-repeat key events
    enum8(Prog_HotkeyScope) scope;
} Prog_CommandDesc;

// What a command does, a function of its feature that Commands.txt names, and whether it would do anything now, which is NULL for one that always would.
// App fills the table in (App/RunCommands.c), as App alone may name every feature.
typedef struct Prog_CommandHandler {
    void (*run)(Prog_State *state, const Prog_Command *command);
    b32 (*available)(const Prog_State *state, Prog_CommandKind kind);
} Prog_CommandHandler;
global const Prog_CommandHandler Prog_CommandHandlers[Prog_CommandKind_Count];

typedef struct Prog_Hotkey {
    Key key;
    KeyMods mods;  // matched exactly
    Key lead;      // for a sequence such as "G G", the key pressed before it, without modifiers
    enum16(Prog_CommandKind) command;
} Prog_Hotkey;

// A chip of a command's hotkeys as a row shows it.
typedef struct Prog_HotkeyChip {
    String text;
    u8 slot;       // which of the command's hotkeys, for a click to rebind; UINT8_MAX for a mouse button's, which stays
    b8 idle;       // a character key that types while Character Key Action is not Trigger Hotkey
    b8 conflict;   // another command has the same key where it works
    b8 recording;  // "Press A Key" in its place, waiting for the key to bind
    b8 adds;       // recording a new one, past the last
} Prog_HotkeyChip;

// The slot the palette's plus records into, past any command's last hotkey; UINT8_MAX is a mouse button's chip.
enum { Prog_NewHotkeySlot = UINT8_MAX - 1 };

// What a character key without modifiers but Shift does in the browser: types into the filter, runs its hotkey, or selects the first item whose name
// starts with what is typed. Space and '/' run their hotkeys in every case.
typedef enum Prog_CharacterKeys {
    Prog_CharacterKeys_TypeInFilter,
    Prog_CharacterKeys_TriggerHotkey,
    Prog_CharacterKeys_SelectTypedItem,
    Prog_CharacterKeys_Count,
} Prog_CharacterKeys;

struct Prog_Command {
    Prog_Command *next;
    enum16(Prog_CommandKind) kind;
    u64 panel;   // the panel whose UI queued it, which becomes the active one; 0 for the active one
    u64 row;
    u64 target;  // MoveTab: the slot the tab moves to
    u32 pressCount;
    u64 inputOrder;
    KeyMods mods;
    UI_Vec2 at;  // menus: where they open
    f32 above;   // menus from the keyboard: the top of the row they open under, which one opening up ends at; 0 for `at`
    f32 atRight;  // menus: when nonzero, the right edge they line up with instead of at.x
};

// The workers that run the jobs: each queue has its own, so that what takes long never holds up what is quick.
typedef enum Prog_Queue {
    Prog_Queue_Quick,       // listings, icons and previews
    Prog_Queue_Thumbnails,  // thumbnailers can take seconds a file; four, which decode large photos side by side, a spinning disk getting one of them at a time
    Prog_Queue_Tools,       // the programs run for minutes or hours: the audio player, downloads, video compression and git's fetches and pulls
    Prog_Queue_Tags,        // one worker, so that saves of audio tags come in the order they were made, each reading what the one before wrote
    Prog_Queue_Long,        // file operations, undoing them, and walks of folders and drives, which can take minutes
    Prog_Queue_Count,
} Prog_Queue;

// A kind of job, described where it is asked for: Core runs it without knowing what it is.
typedef struct Prog_JobType {
    const char *name;                               // in a profile
    enum8(Prog_Queue) queue;
    P_JobCallback *run;                             // on a worker: makes the job's `result` of its `input`, without the state
    b32 (*done)(Prog_State *state, P_Job *job);     // on the main thread, its panel the current one: takes the result, and says whether what is shown changed; NULL when nothing comes of it
    void (*gone)(Prog_State *state, P_Job *job);    // in place of `done` once that panel is closed: lets go of what the state keeps of the job; NULL when it keeps nothing
} Prog_JobType;

// The owner of a job for the whole window, whose `done` has the active panel current, in place of a panel's id.
#define Prog_JobOwner_Window UINT64_C(0)

typedef struct Prog_IconRequest {
    String path;
    String key;
    enum8(P_FileKind) kind;
    i32 size;          // square size to load at; above the list icon size it is a thumbnail for the icon views
    b8 exact;          // the item's own icon rather than its type's
    b8 plain;          // its type's icon at a thumbnail's size, which stands in while the thumbnail loads
    b8 cacheOnly;      // a thumbnail from the system's cache only, which a request to make it follows when there is none
    b8 slowDisk;       // on a spinning disk, which makes one thumbnail at a time rather than seek between several
    b8 warm;           // made for the system's cache only, for a file the list shows at its icon size, so that zooming in finds it there
} Prog_IconRequest;

typedef struct Prog_ArrayIconRequest { ArrayHeader header; Prog_IconRequest *v; } Prog_ArrayIconRequest;

typedef enum Prog_IconState {
    Prog_IconState_Pending,
    Prog_IconState_Loaded,
    Prog_IconState_Failed,
    Prog_IconState_Count,
} Prog_IconState;

#define Prog_SpinnerFrames 9

// Square icons of one size packed into RGBA pages; pages survive resets and are reused.
typedef struct Prog_IconAtlas {
    R_TextureHandle pages[8];
    i32 pageSides[8];  // each page's own size, made again once that is no longer the atlas's
    u32 pageLimit;
    u32 pageCount;
    u32 cell;
    i32 size;
    i32 pageSize;
    b32 smooth;  // its pictures are drawn at other sizes than its own, which it samples smoothly, each a half texel in from its cell's edge
} Prog_IconAtlas;

typedef struct Prog_Icon {
    enum8(Prog_IconState) state;
    b8 making;     // a thumbnail the system's cache lacked, waiting to be made, which the first frame does not wait for
    b8 reloading;  // loaded and asked for again, as the system's icons changed; it shows until the new one takes its cell
    b8 exact, plain;
    enum8(P_FileKind) kind;
    String path;   // what it was loaded from, kept in the icon arena, for loading it again
    R_TextureHandle texture;
    R_Rect uv;
    R_Rect pictureUv;  // a picture fitted to its cell's width: the rows it covers, and its width over its height; else `aspect` is 0
    f32 aspect;
    u64 wanted;    // the last frame that drew or waited for it, which orders the thumbnails still to be made and picks the cell a full atlas gives up
} Prog_Icon;

// How long what is out of sight is kept, so that going back and forth shows it at once.
#define Prog_UnseenMicroseconds Millions(15)

typedef struct Prog_IconMap { MapHeader header; struct { String key; Prog_Icon value; } *v; } Prog_IconMap;

// The thumbnails of one tier: their atlas's size is the tier, 0 for a slot not in use.
typedef struct Prog_ThumbnailSlot {
    Arena arena;
    Prog_IconMap map;
    Prog_IconAtlas atlas;
    u64 drawn;   // the frame it was last drawn in
    u64 unseen;  // when it was first found not drawn any more; 0 while it is
} Prog_ThumbnailSlot;

#define Prog_ThumbnailSlots 3

#define Prog_WalkLanes 8

// Bookmarks and recents, one path per line in the config folder.
#define Prog_BookmarksFile S("Bookmarks.conf")
// The window's panels and their tabs, and which sidebar groups are open, kept in the config folder between runs.
#define Prog_SessionFile S("Session.conf")
#define Prog_RecentsFile   S("Recents.conf")
#define Prog_FolderViewsFile S("FolderViews.conf")
#define Prog_MenuPinsFile S("MenuPins.conf")
#define Prog_QuickCommandsFile S("QuickCommands.conf")
#define Prog_MutedNoticesFile S("MutedNotices.conf")
#define Prog_MenuHiddenFile S("MenuHidden.conf")
#define Prog_MenuOrderFile S("MenuOrder.conf")
#define Prog_PlacesHiddenFile S("PlacesHidden.conf")
#define Prog_PlacesOrderFile S("PlacesOrder.conf")
#define Prog_UserGroupsFile S("Groups.conf")
#define Prog_ServersFile S("Servers.conf")
#define Prog_TorrentsFile S("Torrents.conf")

// A notice at the window's foot: an error stays until closed, the others go once there was time to read them, and the same one again counts up.
typedef enum Prog_NoticeKind {
    Prog_NoticeKind_Info,
    Prog_NoticeKind_Done,     // what was asked for is done
    Prog_NoticeKind_Warning,
    Prog_NoticeKind_Error,
    Prog_NoticeKind_Count,
} Prog_NoticeKind;

// The notices the settings show, by how much they matter.
typedef enum Prog_NoticeLevel {
    Prog_NoticeLevel_All,
    Prog_NoticeLevel_Warnings,
    Prog_NoticeLevel_Errors,
    Prog_NoticeLevel_None,
    Prog_NoticeLevel_Count,
} Prog_NoticeLevel;

typedef struct Prog_Notice {
    u64 id;       // keys its toast and its buttons' commands
    u64 order;    // its place among all that came, a new one each time it comes again
    u64 read;     // how long it has shown, in microseconds, without the time it was under the pointer or another program had the keyboard
    u64 counted;  // when that was last added to; for one on its way out, when it began to go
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

// An item of a listing.
typedef struct Prog_Entry {
    P_File file;
    String type;
    b32 selected;
    b32 marqueeBase;  // selected when the current box selection began
    // Recursive totals of a folder, filled in by measure jobs.
    b32 measured;
    b32 remeasure;    // the totals are a past visit's, shown until a measure job brings fresh ones
    u64 folders;
    u64 files;
    u64 bytes;
    u32 parent;       // in a listing of the subfolders, the folder it is in, by its place in `parents`
    // A drive in This PC, whose name is its root's path, or an item in the Recycle Bin, whose name is where the bin keeps it;
    // `label` is the name it shows.
    b32 drive;
    String label;
    String fileSystem;
    u64 freeBytes;
    String original;     // a binned item's folder before it was deleted
    i64 deletedTimeUnix;
    // Among the recents, and sorted before the rest for it.
    b8 recent;
    b8 recentFirst;
    // Where a grid view last drew it, in the list's content, and in which UI frame, so that it can glide to where a new layout puts it.
    f32 shownX, shownY;
    u64 shownFrame;
} Prog_Entry;

// Which folders' icon views show their files' thumbnails; those that do not show the files' type icons.
typedef enum Prog_Thumbnails {
    Prog_Thumbnails_LocalDisk,
    Prog_Thumbnails_Never,
    Prog_Thumbnails_Always,
    Prog_Thumbnails_Count,
} Prog_Thumbnails;

// ponytail: fixed panel count; 8 side by side are already narrow.
#define Prog_MaxPanels 8

// The icons and thumbnails drawn, for all the panels.
typedef struct Prog_IconsState {
    // File icons, keyed by P_FileIconKey.
    // The map and its keys live in the arena; atlas pages survive resets and are reused.
    Arena arena;
    Prog_IconMap map;
    Prog_ArrayIconRequest requests;  // queued while building UI, submitted by Prog_ProcessCommands
    // Thumbnails the system's cache did not have, waiting for a thumbnail job, and how many of those run, on any disk and on spinning ones.
    Arena thumbnailWaitArena;
    Prog_ArrayIconRequest thumbnailWaiting;
    u32 thumbnailsMaking, thumbnailsMakingSlow;
    // Files the lists showed at the icon size whose thumbnails are made for the system's cache while no other thumbnail waits, the last shown
    // first, and the ones asked for this run.
    Arena warmArena;
    Prog_ArrayIconRequest thumbnailWarming;
    Prog_PathSet warmed;
    i32 size;
    f32 scale;                       // the display scale `size` was reached at
    // A fixed page count (8192 icons at 16 px); once it is full, a new icon takes the cell of the one drawn longest ago.
    Prog_IconAtlas atlas;
    // Thumbnails for the icon views, keyed by P_FileThumbnailKey, loaded at the tier of sizes at or above what the zoom draws and scaled down to it, so that most zoom steps load nothing.
    // Each tier in use has a slot of its own, so that panels zoomed apart keep theirs; a new tier takes the slot drawn from longest ago, and until its thumbnails come another slot's are drawn.
    // A full atlas gives a new thumbnail the cell of the one drawn longest ago, and drops its slot's thumbnails only when every one was drawn in the last frame.
    Prog_ThumbnailSlot thumbnailSlots[Prog_ThumbnailSlots];
    // The tiers whose slots were taken while they showed, which borrow the nearest while every slot is drawn, and the frame each was last asked for in; one not asked for since the frame before is forgotten.
    i32 thumbnailDisplaced[Prog_MaxPanels];
    u64 thumbnailDisplacedAt[Prog_MaxPanels];
    // The tab list's folder pictures, at their one size.
    Arena folderPictureArena;
    Prog_IconMap folderPictures;
    Prog_IconAtlas folderPictureAtlas;
    // The busy spinner's frames in the icon atlas; its eight rays repeat every eighth of a turn, so the frames cover that much.
    Prog_Icon spinner[Prog_SpinnerFrames];
    i32 spinnerSize;          // the `size` the frames were drawn at; 0 before they are
    u32 pending;         // file icons and cached thumbnails this build drew without, still loading; the first frame waits for them
} Prog_IconsState;

// The tip of what is under the pointer.
typedef struct Prog_TooltipState {
    // The button under the pointer this frame, whose tip shows once the pointer rests on it.
    UI_Key key;
    b32 above;         // it is a button's inside a menu or the palette, whose tips show over them
    R_Rect rect;
    enum16(Prog_CommandKind) kind;
    String label;      // the command's label when empty
    String detail;     // a line under the command, such as the folder a history button goes to
    String path;       // a sidebar folder, whose tip shows what it holds instead
} Prog_TooltipState;

// The hotkeys held, pressed and set.
typedef struct Prog_HotkeysState {
    // The global keys held, by a hash of them, and those another program has, a bit each by their place among Go To From Any Program's hotkeys.
    u64 globalKeys;
    u32 globalKeysTaken;
    Key lead;           // the last key, when it starts a sequence such as "G G"
    Prog_Hotkey user[256];  // the settings' ones
    u32 userCount;
    b8 overridden[Prog_CommandKind_Count];  // the command's default hotkeys give way to the settings' ones
} Prog_HotkeysState;

// The notices shown.
typedef struct Prog_NoticesState {
    Prog_Notice v[Prog_MaxNotices];      // oldest first
    u32 count;
    u32 goingCount;
    Prog_Notice going[Prog_MaxNotices];  // those closed or read, for as long as they take to go
    u64 ids, orders;                     // the last one's
    b32 pointed;                         // the pointer is on them, as of the last frame
    b32 away;                            // another program has the keyboard
    // Where the pointer was as the last one came, which opens them only once it has moved: one that comes under a resting pointer goes in its time.
    UI_Vec2 mouse;
    b32 moved;
} Prog_NoticesState;

// The saves of the lists: one of each list at a time, since two writing one file at once collide; what one saves next, for a change during its save,
// waits in `next`.
typedef struct Prog_SavesState {
    b32 saving[13];           // bookmarks, recents, folder views, menu pins, quick commands, muted notices, hidden menu items, menu order, torrents, hidden places, places' order, groups, servers
    P_Job *next[13];
} Prog_SavesState;

// Whether ffmpeg and Aria2 Next are on the PATH, looked for once a run in a job, as the first that needs one asks.
typedef struct Prog_ProgramsState {
    b8 asked, ffmpeg, aria2Next;
} Prog_ProgramsState;

// The custom languages in the settings folder (<name>.lang).
typedef struct Prog_LanguagesState {
    Arena arena;
    ArrayStr names;
} Prog_LanguagesState;

// What the views ask to be dragged, and where what is dragged over the window would go. What is being dragged is the files' (Prog_FilesState).
typedef struct Prog_DropState {
    // The system's drag loop is modal, so a drag is asked for during a frame and run between frames by Prog_DragSelection: of the folder `from`, as
    // the sidebar's, or of the selection when it is empty.
    b32 asked;
    // The folder of the sidebar or of a list the last build found a drag over would go into, and the one to be dragged, both in placeArena.
    Arena placeArena;
    String place;
    String from;
    u64 panel;                // the panel whose own folder a drag over the window would drop into, which its list shows; 0 for none
    b32 ontoItem;             // the item under the pointer would take it instead, which shows on it
    // The folder a drag has been held over since springSince, in springArena, which opens once it is held there for Prog_Wait_DragOpen.
    Arena springArena;
    String springPath;
    u64 springSince;
    b32 springFired;          // springPath has been opened; it opens again only once the drag has left it
} Prog_DropState;

// Commands.c
function Prog_Command *Prog_QueueCommand(Prog_State *state, Prog_CommandKind kind, u64 row, u32 pressCount, u64 inputOrder);
function u64 Prog_PanelId(const Prog_State *state);
function String Prog_CommandLabel(Prog_CommandKind kind);
function String Prog_CommandTooltip(Prog_CommandKind kind);
function b32 Prog_CommandApplies(Prog_CommandKind kind);
function b32 Prog_CommandAvailable(const Prog_State *state, Prog_CommandKind kind);

// Hotkeys.c
function String Prog_HotkeyText(Arena *arena, const Prog_State *state, Prog_CommandKind kind);
function const Prog_Hotkey *Prog_FindHotkey(const Prog_State *state, Prog_HotkeyScope scope, Key lead, Key key, KeyMods mods);
function b32 Prog_ParseHotkey(String text, Prog_Hotkey *hotkey);
function b32 Prog_IsCharacterKey(Key key, KeyMods mods);
function b32 Prog_HotkeyLeads(const Prog_State *state, Prog_HotkeyScope scope, Key key);
function u32 Prog_CommandHotkeys(const Prog_State *state, Prog_CommandKind kind, const Prog_Hotkey **out, u32 max);
function u32 Prog_HotkeyTexts(Arena *arena, const Prog_State *state, Prog_CommandKind kind, String *out, b8 *idle, u32 max);
function String Prog_HotkeyListSetting(Arena *arena, const Prog_Hotkey *hotkeys, u32 count);
function String Prog_HotkeysSetting(Arena *arena, const Prog_State *state, Prog_CommandKind kind);
function u32 Prog_DefaultHotkeysOf(Prog_CommandKind kind, Prog_Hotkey *out, u32 max);
function b32 Prog_HotkeysChanged(const Prog_State *state, Prog_CommandKind kind);
function b32 Prog_KeyBinds(Prog_CommandKind kind, KeyMods mods);
function b32 Prog_HotkeyTaken(const Prog_State *state, Prog_CommandKind kind, u32 slot);
function void Prog_HoldGlobalKeys(Prog_State *state);
function void Prog_ForgetHotkeys(Prog_State *state);
function void Prog_ReplaceHotkeys(Prog_State *state, Prog_CommandKind kind);
function void Prog_AddHotkey(Prog_State *state, Prog_Hotkey hotkey);
function void Prog_PressHotkey(Prog_State *state, const PlatformEvent *event, u64 order);
function u32 Prog_HotkeyChips(Arena *arena, const Prog_State *state, Prog_CommandKind kind, Prog_HotkeyChip *out, u32 max);
function b32 Prog_SettingsHotkey(Prog_CommandKind kind);

// EditKeys.c
function b32 Prog_EditCommand(Prog_TextEdit *edit, Prog_CommandKind kind);
function b32 Prog_EditKeyOver(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event, b32 overList);
function b32 Prog_EditKey(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event);
function b32 Prog_IsKeyboard(const PlatformEvent *event);
function i32 Prog_ListCursorKey(const Prog_State *state, const PlatformEvent *event);

// CommandWidgets.c
function void Prog_NoteTooltip(Prog_State *state, Prog_CommandKind kind, String label);
function void Prog_DescribeTooltipOf(Prog_State *state, const UI_Block *block, Prog_CommandKind kind, String words);
function void Prog_DescribeTooltip(Prog_State *state, Prog_CommandKind kind, String words);
function void Prog_TooltipAbove(Prog_State *state);
function void Prog_PopupTooltip(Prog_State *state, String words);
function void Prog_DetailTooltip(Prog_State *state, String detail);
function void Prog_PathTooltip(Prog_State *state, const UI_Block *block, String path);
function void Prog_TooltipFrameBegin(Prog_State *state);
function void Prog_ToolbarButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, const Prog_Metrics *m);
function void Prog_PillButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 on, const Prog_Metrics *m);
function Prog_Command *Prog_EditMouse(Prog_State *state, UI_Block *block, const Prog_TextEdit *edit, f32 x, Prog_CommandKind kind, const Prog_Metrics *m);
function Prog_Command *Prog_CloseOutside(Prog_State *state, String identity, Prog_CommandKind kind, u64 value);

// Dragging.c
function void Prog_AskDrag(Prog_State *state, String path);
function String Prog_TakeDrag(Prog_State *state, Arena *arena);
function void Prog_DropInto(Prog_State *state, String path);
function void Prog_DropOverPanel(Prog_State *state, u64 panel, b32 ontoItem);
function b32 Prog_DropSpring(Prog_State *state, String folder);
function void Prog_DragFrameBegin(Prog_State *state);

// Look.c
function Prog_Metrics Prog_FrameMetrics(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale);

// Storage.c
function void Prog_SetList(Arena *arena, ArrayStr *list, const String *items, u64 count);
function String Prog_ListText(Arena *arena, ArrayStr list);
function void Prog_SaveText(Prog_State *state, String file, String text);
function void Prog_SaveList(Prog_State *state, String file, ArrayStr list);
function String Prog_SavedSelection(const Prog_State *state, String path);
function void Prog_LoadList(Prog_State *state, String file, Arena *arena, ArrayStr *list, b32 *found);

// Language.c
function void Prog_UseLanguage(Prog_State *state, String name);
function b32 Prog_LanguageIsCustom(String name);
function void Prog_ListLanguages(Prog_State *state);
function String Prog_LanguageTemplate(Arena *arena, String name);
function String Prog_SystemLanguage(void);

// Programs.c
function void Prog_LookUpPrograms(Prog_State *state);

// FileIcons.c

// A 3D model's picture for the icon views, `size` squared, in straight RGBA; NULL when `path` is no model the readers know or has nothing to draw.
function u32 *Prog_ModelThumbnail(Arena *arena, String path, i32 size, const P_CancelToken *cancel);
function b32 Prog_IsSvg(String path);
function const Prog_Icon *Prog_FileIcon(Prog_State *state, String directory, const Prog_Entry *entry);
function const Prog_Icon *Prog_PathIcon(Prog_State *state, String path, P_FileKind kind);
function const Prog_Icon *Prog_FolderIcon(Prog_State *state, String path);
function void Prog_ReloadFolderIcon(Prog_State *state, String path);
function void Prog_WarmThumbnail(Prog_State *state, String directory, const Prog_Entry *entry);
function const Prog_Icon *Prog_ThumbnailIcon(Prog_State *state, String directory, const Prog_Entry *entry, i32 size);
function const Prog_Icon *Prog_ThumbnailStandIn(Prog_State *state, String directory, const Prog_Entry *entry, i32 size);
function const Prog_Icon *Prog_FolderPicture(Prog_State *state, String path, i32 size);
function void Prog_SubmitIconRequests(Prog_State *state);
function b32 Prog_ShowsThumbnails(const Prog_State *state);
function u32 *Prog_ResizeIcon(Arena *arena, P_Image source, i32 size);
function const Prog_Icon *Prog_ImageIcon(Prog_State *state, P_Image image);
function const Prog_Icon *Prog_SpinnerIcon(Prog_State *state, u64 nowMicroseconds);
function i32 Prog_ThumbnailTier(i32 size);
function void Prog_IconsFrameBegin(Prog_State *state, f32 scale);
function void Prog_DropUnseenThumbnails(Prog_State *state);

// Jobs.c
function P_Job *Prog_JobCreate(Prog_State *state, const Prog_JobType *type, u64 owner);
function void Prog_WakeAt(Prog_State *state, u64 at);

// Notify.c
function void Prog_Notify(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message);
function void Prog_NotifyStays(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message);
function u64 Prog_NoticeLeft(const Prog_Notice *notice);
function void Prog_DropNotice(Prog_State *state, u64 id);
function void Prog_NoticesFocus(Prog_State *state, b32 focused);
function void Prog_NoticesPointed(Prog_State *state, b32 pointed);
function b32 Prog_NoticesMayOpen(Prog_State *state);
function b32 Prog_NoticesSettle(Prog_State *state);
function void Prog_NotifyAction(Prog_State *state, Prog_NoticeKind kind, String key, String title, String message, Prog_CommandKind action, String label);

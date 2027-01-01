#pragma once

// Commands, hotkeys, saved lists, icons and jobs: what every feature uses.

// Prog_CommandKind is generated from Program/Commands.txt.
#include "Meta/Commands.meta.h"

typedef struct Prog_Command Prog_Command;
typedef struct Prog_Entry Prog_Entry;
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

typedef enum Prog_JobKind {
    Prog_JobKind_Open,
    Prog_JobKind_Icons,
    Prog_JobKind_Rename,
    Prog_JobKind_LongPaths,        // sets the system's long path support, `confirm` saying on or off
    Prog_JobKind_ArchivePassword,  // whether the password `name` opens the archive `path`
    Prog_JobKind_Measure,
    Prog_JobKind_GoTo,
    Prog_JobKind_Index,
    Prog_JobKind_IndexLoad,
    Prog_JobKind_IndexFinish,
    Prog_JobKind_IndexRefresh,     // lists `path` whole, to bring its items in the finished drive index up to date
    Prog_JobKind_Transfer,
    Prog_JobKind_Trash,
    Prog_JobKind_Delete,
    Prog_JobKind_EmptyTrash,
    Prog_JobKind_Restore,
    Prog_JobKind_BinWait,      // waits until the bin's items at `paths` have left it, after a command of its menu      // `paths` from the bin `path` back where they came from, or all of it without any
    Prog_JobKind_Create,
    Prog_JobKind_Link,
    Prog_JobKind_Places,
    Prog_JobKind_Shares,
    Prog_JobKind_SidebarTree,  // the subfolders of `path` for the sidebar's tree, in `names`, with their hidden (1) and system (2) marks in `rows`
    Prog_JobKind_UpdateCheck,
    Prog_JobKind_UpdateInstall,
    Prog_JobKind_Save,
    Prog_JobKind_Undo,
    Prog_JobKind_Git,
    Prog_JobKind_Repos,
    Prog_JobKind_RecentsCheck,
    Prog_JobKind_GitBranches,  // the local branches of the repository at `path`
    Prog_JobKind_GitSwitch,    // `git switch name` in `path`
    Prog_JobKind_GitPull,      // `git pull --ff-only` in `path`
    Prog_JobKind_GitFetch,     // `git fetch` in the repository `path`
    Prog_JobKind_FilesList,
    Prog_JobKind_Reveal,
    Prog_JobKind_Fonts,
    Prog_JobKind_Mount,        // connects to the server `name` as `login` says
    Prog_JobKind_SshHosts,     // reads the hosts of the ssh settings in the folder `path`, or in the user's own when it is empty
    Prog_JobKind_PickKey,      // asks for a key's file with the system's dialog, titled `name` for files it calls `path`
    Prog_JobKind_ServerOpen,   // opens the file `path` of a server from its copy `name`, brought down into the folder `newName` when it is not as at `stamp`
    Prog_JobKind_ServerSave,   // sends the copy `name` back to the server's file `path`, as `saving` says where that is not as at `stamp`
    Prog_JobKind_TorrentProgress,  // how far the torrent's files `paths`, `sizes` long, are, by what Aria2 Next keeps of its download, the file `path`, for the inspector showing `name`
    Prog_JobKind_Programs,     // whether ffmpeg and Aria2 Next are on the PATH, a b8 each
    Prog_JobKind_Count,
} Prog_JobKind;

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

// How long a frame waits for the next while only the progress of work under way changes, as often as a number can be read.
#define Prog_ProgressMicroseconds UINT64_C(50000)

#if defined(_WIN32)
#define Prog_SuperKeyName "Win+"
#else
#define Prog_SuperKeyName "Super+"
#endif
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

// Commands.c
function Prog_Command *Prog_QueueCommand(Prog_State *state, Prog_CommandKind kind, u64 row, u32 pressCount, u64 inputOrder);
function b32 Prog_ProcessCommands(Prog_State *state);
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
function u32 Prog_HotkeyChips(Arena *arena, const Prog_State *state, Prog_CommandKind kind, Prog_HotkeyChip *out, u32 max);
function b32 Prog_SettingsHotkey(Prog_CommandKind kind);

// EditKeys.c
function b32 Prog_EditCommand(Prog_TextEdit *edit, Prog_CommandKind kind);
function b32 Prog_EditKeyOver(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event, b32 overList);
function b32 Prog_EditKey(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event);
function i32 Prog_ListCursorKey(const Prog_State *state, const PlatformEvent *event);

// CommandWidgets.c
function void Prog_NoteTooltip(Prog_State *state, Prog_CommandKind kind, String label);
function void Prog_DescribeTooltipOf(Prog_State *state, const UI_Block *block, Prog_CommandKind kind, String words);
function void Prog_DescribeTooltip(Prog_State *state, Prog_CommandKind kind, String words);
function void Prog_PopupTooltip(Prog_State *state, String words);
function void Prog_ToolbarButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, const Prog_Metrics *m);
function void Prog_PillButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 on, const Prog_Metrics *m);
function Prog_Command *Prog_EditMouse(Prog_State *state, UI_Block *block, const Prog_TextEdit *edit, f32 x, Prog_CommandKind kind, const Prog_Metrics *m);
function Prog_Command *Prog_CloseOutside(Prog_State *state, String identity, Prog_CommandKind kind, u64 value);

// Look.c
function Prog_Metrics Prog_FrameMetrics(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale);

// Storage.c
function void Prog_SetList(Arena *arena, ArrayStr *list, const String *items, u64 count);
function u32 Prog__SaveSlot(String file);
function String Prog_ListText(Arena *arena, ArrayStr list);
function void Prog_SaveList(Prog_State *state, String file, ArrayStr list);
function String Prog_SavedSelection(const Prog_State *state, String path);
function void Prog_LoadList(Prog_State *state, String file, Arena *arena, ArrayStr *list, b32 *found);
function void Prog_DefaultQuick(Prog_State *state);
function u64 Prog_SettingsHash(Prog_State *state, String *settings, Arena *arena);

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
function void Prog_ReloadIcons(Prog_State *state);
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
function void Prog_ResetIcons(Prog_State *state, i32 size);
function void Prog__TakeIcons(Prog_State *state, P_Job *job);

// Jobs.c
function P_Job *Prog_JobCreate(Prog_State *state, const Prog_JobType *type, u64 owner);
function b32 Prog_TakeCompletions(Prog_State *state);
function void Prog_DirectoryJob(P_Job *job);
function void Prog_WakeAt(Prog_State *state, u64 at);

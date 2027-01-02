#pragma once

// Go To and the command palette.

typedef enum Prog_PaletteMode {
    Prog_PaletteMode_Commands,
    Prog_PaletteMode_Tabs,
    Prog_PaletteMode_GoTo,
    Prog_PaletteMode_Layouts,
    Prog_PaletteMode_Fonts,
    Prog_PaletteMode_Count,
} Prog_PaletteMode;

// The groups the command palette files its commands under.
typedef enum Prog_CommandGroup {
    Prog_CommandGroup_Quick,
    Prog_CommandGroup_Folder,
    Prog_CommandGroup_View,
    Prog_CommandGroup_Sort,
    Prog_CommandGroup_Inspector,
    Prog_CommandGroup_Panels,
    Prog_CommandGroup_Tabs,
    Prog_CommandGroup_GoTo,
    Prog_CommandGroup_Misc,
    Prog_CommandGroup_Options,
    Prog_CommandGroup_Rename,
    Prog_CommandGroup_Text,
    Prog_CommandGroup_Scroll,
    Prog_CommandGroup_Count,
} Prog_CommandGroup;

// A palette row: a group's title when `kind` is None, else one of the group's commands.
typedef struct Prog_PaletteRow {
    enum8(Prog_CommandGroup) group;
    enum16(Prog_CommandKind) kind;
} Prog_PaletteRow;

enum { Prog_MaxPaletteRows = (u32)Prog_CommandKind_Count + (u32)Prog_CommandGroup_Count };

// Go To's rows come from the sidebar's groups, each section under a title that folds it, or from the folder typed. A group of the user's
// own, g, is listed as the section Prog_GoToSection_Count + g.
typedef enum Prog_GoToSection {
    Prog_GoToSection_Recents,
    Prog_GoToSection_Bookmarks,
    Prog_GoToSection_Storage,
    Prog_GoToSection_Places,
    Prog_GoToSection_Folder,
    Prog_GoToSection_Found,
    Prog_GoToSection_Count,
} Prog_GoToSection;

typedef struct Prog_GoToItem {
    String path;
    enum8(Prog_GoToSection) section;
    b8 file;
    b8 hidden;  // hidden by the system or named with a leading dot, which dims it as the list does
    String name;           // shown instead of the folder's own name when set, as a drive's or a place's
    const P_Place *drive;  // the drive whose fill shows under the name, valid for the frame
    b8 server;             // a server, whose folder opens once it is connected to
    b8 connects;           // the address typed, which the row connects to, with the key's file `keyFile` when the text names one
    String keyFile;
} Prog_GoToItem;

// Listed: a folder whose items the index has already, read with its whole drive from the file system's table, which the walk does not list.
// Gone: an item no longer there when its folder was listed again, which search leaves out with what was inside it.
enum { Prog_IndexFlag_Hidden = 1, Prog_IndexFlag_File = 2, Prog_IndexFlag_Listed = 4, Prog_IndexFlag_Gone = 8 };

// Every folder and file on the drives, each as its name inside the entry of its parent, so that a few million fit; a root's name is its whole path.
// Each name is packed as its length in two bytes and then its bytes, in `arena` or in the saved index file read into it.
typedef struct Prog_Index {
    Arena arena;
    Arena tables;           // names, parents and flags, made for Prog_MaxIndexed entries at once so that they never move and leave copies behind
    const u8 **names;
    u32 *parents;           // UINT32_MAX for a root
    u8 *flags;              // Prog_IndexFlag_
    u64 count;
    // Once it is whole: each entry's first item and the next item in its folder, UINT32_MAX for none, so that a folder listed again
    // brings its items up to date.
    u32 *firstChild, *nextSibling;
} Prog_Index;

// The drive index read from its file.
typedef struct Prog_Indexed {
    b32 fresh;          // the file is whole and was written less than Prog_IndexFreshSeconds ago
    Prog_Index whole;   // then the index made of it, linked, to serve as it is, its names in the file read, in the job's arena
    const u8 **packed;  // else the entries as far as the file goes: the names, in the file read
    u32 *parents;
    b8 *flags;
    u64 count;
} Prog_Indexed;

// A folder's folders, then its files, each by its whole path, whose name starts at `name`.
typedef struct Prog_GoToFile {
    String path;
    u32 name;
    b8 file;
    b8 hidden;
} Prog_GoToFile;
typedef struct Prog_GoToListed {
    Prog_GoToFile *files;
    u64 count;
} Prog_GoToListed;

#define Prog_MaxGoToFound 500
// ponytail: the index stops growing here, at about 300 MB, mostly names and their String headers; packing the names into one buffer would let it cover more.
#define Prog_MaxIndexed 4000000
// The index is kept between runs in the settings folder: the magic, then for every entry its parent's entry (u32), its flags (u8), its name's
// length (u16) and the name.
#define Prog_IndexFile      S("Index.bin")
// How long an index saved by a finished walk serves as it is before another walk of the drives starts, as one an administrator's run
// read from the drives' file tables is worth keeping.
#define Prog_IndexFreshSeconds (24 * 60 * 60)
#define Prog_IndexFileMagic S("Lantern index 1\n")
// How long after Go To's last search of the drives the index stays in memory, about 50 bytes an item, and how many of the folders
// brought up to date in it are remembered, past which the older half is forgotten.
#define Prog_IndexIdleMicroseconds Millions(60)
#define Prog_MaxIndexTouched 256

// Go To's search ranks matches by score; ranks of Prog_GoToRanks and above tie, which only long texts of several words reach.
// The drive index's matches rank after all of the short list's, by their own scores.
enum { Prog_GoToShortRanks = 8192, Prog_GoToRanks = 2 * Prog_GoToShortRanks, Prog_GoToPool = 2048 };

typedef struct Prog_GoToFound {
    u32 entry;
    i32 score;
} Prog_GoToFound;

enum { Prog_GoToBlock = 2048 };

// A frame's look through the drive index: the lanes take blocks of its entries in turn until the time is up, so that a block costly to
// look through holds up no other lane, and the blocks taken are the first ones.
typedef struct Prog_GoToLook {
    const Prog_State *state;
    const Prog_Index *index;
    String text, other;  // the text typed with the other keyboard layout on, empty when that is the same
    u64 first, count, until;
    u32 floor;
    atomic_uint_fast64_t next;  // the next block to take
    Prog_GoToFound *found;     // per block, from its first entry's place on
    u32 *foundCount;            // per block
} Prog_GoToLook;

// The command palette, which takes the keyboard while open; the highlight indexes Prog_PaletteMatches. Its text and highlight serve Go To in a
// window of its own too, as only one of them is open.
typedef struct Prog_PaletteState {
    b32 open;
    b32 shown;         // it was open last frame, so that a close starts its fade
    u64 closedAt;      // when it closed, while it fades out
    f32 fade;          // its opacity as it fades out, 1 while open
    Prog_TextEdit text;
    u32 highlight;     // UINT32_MAX for none, which Go To starts with from Edit Path
    u32 scroll;        // the first command row shown
    b32 keyed;         // a key was pressed since Options opened, which shows its highlight only from then on
    b32 wheeled;       // the wheel scrolled the list last, which keeps its place rather than following the highlight until a key is pressed
    f32 wheelRows;     // the wheel's turn not yet a whole row, as a fine wheel or a touchpad gives it in small steps
    f32 scrollGrab;    // how far down the thumb of its or Go To's scroll bar the pointer took it
    u16 folded;        // bits by Prog_CommandGroup, the groups shown closed; all open at first
    // A group easing open or shut, as a list's group does, since when; its rows stay listed while it shuts.
    u64 easeStart;
    u8 easeGroup;
    b32 easeFolding;
    b32 compact;       // its rows are only the commands' names, without their descriptions
    // In its tab mode it finds the active panel's tabs, in a box under that panel's tab list button; the highlight indexes Prog_TabMatches.
    // In its Go To mode it finds folders to open, recent ones or those inside the folder typed; the highlight indexes Prog_GoToMatches.
    enum8(Prog_PaletteMode) mode;
    // The Quick group: the starred commands by name, in the order they were starred.
    Arena quickArena;
    ArrayStr quickCommands;
    b8 quick;          // the commands mode shows only the Quick commands, as Quick Commands opens it
} Prog_PaletteState;

// Go To, which finds folders to open.
typedef struct Prog_GoToState {
    b32 apart;            // open in a window of its own rather than as the palette over this one, which the app draws
    b32 outside;          // and another program was in front
    // The folder typed so far, whose subfolders the job puts in the arena; listed once they are there.
    u8 folder[1024];
    u32 folderLength;
    P_Job *job;
    Arena arena;
    Prog_GoToListed listing;
    b32 listed;
    // What of it matches rowsLeaf, typed after the folder, kept until that or the listing changes; NULL for nothing worked out.
    Arena rowsArena;
    Prog_GoToItem *rows;
    u32 rowCount;
    String rowsLeaf;
    u64 unseen;           // when Go To was first found closed with a folder listed, which goes a while after (Prog_DropUnseenGoTo)
    b32 folded[Prog_GoToSection_Folder];  // sections shown by their title alone
    u32 groupsFolded;     // and the user's own groups folded there, a bit each
    // The folder a shell location typed names, as shell:Downloads, resolved once for the text shellText, in shellArena.
    Arena shellArena;
    String shellText;
    String shellPath;
    u32 scroll;           // the first row shown
    // The texts the back and forward buttons go through, which every expansion adds to.
    Arena historyArena;
    ArrayStr history;
    u32 historyAt;
    // Every folder listed since the start, and the folders in it, which are searched with the recent folders and the bookmarks.
    Arena knownArena;
    ArrayStr knownFolders;
    Prog_PathSet knownSet;
    // The search, which goes through the folders close at hand and then the index a few milliseconds at every look, so that typing never waits
    // for it; what it found is kept while the text, the folders close at hand and the index searched stay the same.
    Arena foundArena;
    Prog_GoToItem *pool;  // what matched so far
    u16 *ranks;
    u32 pooled;
    u32 floor;            // the rank a match must beat, once the pool has been full
    u64 nearby;
    b32 showHidden;       // what the shown tab showed of the hidden items when the pool was filled
    b32 drives;           // Alt+E searches the drive index too, after the short list, until Go To closes
    u64 scanAt;           // the index's next entry to look at
    u64 scanFrame;        // the UI frame that looked last
    const Prog_Index *index;
    b32 searching;        // the look through the index has not reached its end yet
    Prog_PathSet seen;
    u8 foundText[1024];
    u32 foundTextLength;
    // A section folding or unfolding eases, while the list does not scroll: the section, when it began, and whether it folds.
    u32 easeSection;
    u64 easeStart;
    b32 easeFolding;
} Prog_GoToState;

// The index of the drives' folders and files, which Go To searches.
typedef struct Prog_IndexState {
    Prog_Index drives;  // which the job walks breadth first a slice at a time, the folders from `at` on still to be listed
    Prog_Index last;    // the last run's, when there is one, which Go To searches until the walk is done
    u64 at;
    P_Job *job;
    P_Job *loadJob;
    b32 started;
    b32 done;
    // A whole index that is also in its file goes once Go To has not searched it for a while, since `idle`, and is read again as it next does
    // (Prog_RestIndex); the folders brought up to date in it since it was walked, `touched`, are then listed again, as the file has them as
    // they were. `known`: it has been whole in this run.
    b32 saved, known;
    u64 idle;
    Arena touchedArena;
    ArrayStr touched;
} Prog_IndexState;

// Index.c

// The searched index's entry `entry` as a whole path, in `arena`.
function String Prog_IndexPath(Arena *arena, const Prog_Index *index, u32 entry);
function String Prog_IndexName(const Prog_Index *index, u64 entry);
function void Prog_IndexAddPacked(Prog_Index *index, const u8 *packed, u32 parent, u8 flags);
function void Prog_IndexAdd(Prog_Index *index, String name, u32 parent, u8 flags);
function void Prog_IndexLink(Prog_Index *index);
function b32 Prog_IndexGone(const Prog_Index *index, u32 entry);
function u32 Prog_IndexFind(const Prog_Index *index, String path);
function void Prog_IndexApply(Prog_Index *index, u32 folder, const P_File *files, u64 count);
function void Prog_IndexRelease(Prog_Index *index);
function String Prog__IndexPathTo(char *text, u64 room, const Prog_Index *index, u32 entry);
function b32 Prog_GoToShows(const Prog_State *state);

// IndexJobs.c
function void Prog_IndexRefresh(Prog_State *state, String path);
function void Prog_GoToTick(Prog_State *state, u64 now);

// Search.c
function void Prog_NoteFolders(Prog_State *state, String path, const Prog_Entry *entries, u64 count);
function Prog_GoToItem *Prog_GoToMatches(Prog_State *state, u32 *count, String *folder);
function String Prog_GoToResolved(Prog_State *state, String path);
function String Prog_GoToPath(Prog_State *state, String typed);
function i32 Prog_GoToScore(const Prog_State *state, String name, String path, String typed, String other);
function void Prog_GoToLane(void *user, u32 lane);
function u32 Prog_GoToSectionAt(const Prog_State *state, u32 n);
function b32 Prog_GoToFolded(const Prog_State *state, u32 section);
function void Prog_GoToGroupGone(Prog_State *state, u32 group);
function void Prog_DropUnseenGoTo(Prog_State *state);
function u32 Prog__GoToFirstRow(const Prog_State *state);
function void Prog__GoToExpandVariables(Prog_State *state);
function void Prog_GoToSetText(Prog_State *state, String text, b32 remember);
function void Prog_GoToExpand(Prog_State *state, String path);
function void Prog_GoToOpen(Prog_State *state, Prog_GoToItem item);

// Palette.c
function void Prog_HandleGoToInput(Prog_State *state, PlatformEventList events);
function u32 Prog_PaletteMatches(const Prog_State *state, Prog_PaletteRow *out);
function void Prog_PaletteFold(Prog_State *state, u32 group, b32 open);
function void Prog_OpenPalette(Prog_State *state, Prog_PaletteMode mode);
function void Prog_ClosePalette(Prog_State *state);
function void Prog_CloseGoTo(Prog_State *state);
function void Prog_LightRow(Prog_State *state, u32 row, u32 count);
function void Prog_RevealLit(Prog_State *state, u32 count, u32 visible);
function Prog_CommandKind Prog_CommandNamed(String name);
function b32 Prog_IsQuick(const Prog_State *state, Prog_CommandKind kind);
function void Prog_DefaultQuick(Prog_State *state);
function void Prog_PaletteInput(Prog_State *state, PlatformEvent *event, u64 order);

// PaletteView.c
function f32 Prog_PaletteWidth(f32 view, f32 margin, f32 s);
function void Prog_PaletteHints(const char *const *keys, const String *words, u32 count, f32 width, f32 height, R_Color background, f32 radius, const Prog_Metrics *m);
function void Prog_Palette(Prog_State *state, const Prog_Metrics *m);

// GoToView.c
function void Prog_BuildGoTo(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale);
function void Prog_GoToWindowSize(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale, i32 roomWidth, i32 roomHeight, i32 *width, i32 *height);
function void Prog__GoTo(Prog_State *state, const Prog_Metrics *m);

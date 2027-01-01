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

// What was found inside the first `listed` of an index job's folders, in order, each with the entry of the folder it is in.
// IndexLoad hands back a whole index the same way, `count` entries in its own arena.
typedef struct Prog_Indexed {
    String *names;
    const u8 **packed;  // IndexLoad: the names, in the file read
    b32 fresh;          // IndexLoad: the file is whole and was written less than Prog_IndexFreshSeconds ago
    Prog_Index whole;   // IndexLoad: then the index made of it, linked, to serve as it is, its names in the file read, in the job's arena
    u32 *parents;
    b8 *flags;
    u64 count;
    u64 listed;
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

// A slice of the drive index's walk: the lanes take the slice's folders in turn until its time is up, each listing into its own arena,
// so that every folder taken is listed and the ones listed are the first ones, in the order the index takes what they hold.
typedef struct Prog__IndexSlice {
    const Prog_JobInput *input;
    const P_CancelToken *cancel;
    u64 until;
    atomic_uint_fast64_t next;
    P_DirectoryResult *listings;
    Arena lanes[Prog_WalkLanes];
} Prog__IndexSlice;

// Go To's search ranks matches by score; ranks of Prog_GoToRanks and above tie, which only long texts of several words reach.
// The drive index's matches rank after all of the short list's, by their own scores.
enum { Prog_GoToShortRanks = 8192, Prog_GoToRanks = 2 * Prog_GoToShortRanks, Prog_GoToPool = 2048 };

typedef struct Prog__GoToFound {
    u32 entry;
    i32 score;
} Prog__GoToFound;

enum { Prog_GoToBlock = 2048 };

// A frame's look through the drive index: the lanes take blocks of its entries in turn until the time is up, so that a block costly to
// look through holds up no other lane, and the blocks taken are the first ones.
typedef struct Prog__GoToLook {
    const Prog_State *state;
    const Prog_Index *index;
    String text, other;  // the text typed with the other keyboard layout on, empty when that is the same
    u64 first, count, until;
    u32 floor;
    atomic_uint_fast64_t next;  // the next block to take
    Prog__GoToFound *found;     // per block, from its first entry's place on
    u32 *foundCount;            // per block
} Prog__GoToLook;

// Index.c

// The searched index's entry `entry` as a whole path, in `arena`.
function String Prog_IndexPath(Arena *arena, const Prog_Index *index, u32 entry);
function String Prog_IndexName(const Prog_Index *index, u64 entry);
function void Prog__IndexAddPacked(Prog_Index *index, const u8 *packed, u32 parent, u8 flags);
function void Prog_IndexAdd(Prog_Index *index, String name, u32 parent, u8 flags);
function void Prog_IndexLink(Prog_Index *index);
function b32 Prog_IndexGone(const Prog_Index *index, u32 entry);
function u32 Prog__IndexFind(const Prog_Index *index, String path);
function void Prog_IndexApply(Prog_Index *index, u32 folder, const P_File *files, u64 count);
function void Prog_IndexRelease(Prog_Index *index);
function String Prog__IndexPathTo(char *text, u64 room, const Prog_Index *index, u32 entry);
function void Prog__IndexLane(void *user, u32 lane);
function void Prog_IndexRefresh(Prog_State *state, String path);
function b32 Prog__GoToShows(const Prog_State *state);
function void Prog__RestIndex(Prog_State *state, u64 now);

// Search.c
function Prog_GoToItem *Prog_GoToMatches(Prog_State *state, u32 *count, String *folder);
function String Prog__GoToResolved(Prog_State *state, String path);
function String Prog__GoToPath(Prog_State *state, String typed);
function i32 Prog__GoToScore(const Prog_State *state, String name, String path, String typed, String other);
function void Prog__GoToLane(void *user, u32 lane);
function u32 Prog_GoToSectionAt(const Prog_State *state, u32 n);
function b32 Prog_GoToFolded(const Prog_State *state, u32 section);
function u32 Prog__GoToFirstRow(const Prog_State *state);
function void Prog__GoToExpandVariables(Prog_State *state);
function void Prog__GoToSetText(Prog_State *state, String text, b32 remember);
function void Prog__GoToExpand(Prog_State *state, String path);
function void Prog__GoToOpen(Prog_State *state, Prog_GoToItem item);

// Palette.c
function void Prog_HandleGoToInput(Prog_State *state, PlatformEventList events);
function u32 Prog_PaletteMatches(const Prog_State *state, Prog_PaletteRow *out);
function void Prog__PaletteFold(Prog_State *state, u32 group, b32 open);
function Prog_CommandKind Prog__CommandNamed(String name);
function b32 Prog_IsQuick(const Prog_State *state, Prog_CommandKind kind);
function void Prog__PaletteInput(Prog_State *state, PlatformEvent *event, u64 order);

// PaletteView.c
function f32 Prog__PaletteWidth(f32 view, f32 margin, f32 s);
function void Prog__PaletteHints(const char *const *keys, const String *words, u32 count, f32 height, R_Color background, f32 radius, const Prog_Metrics *m);
function void Prog__Palette(Prog_State *state, const Prog_Metrics *m);

// GoToView.c
function void Prog_BuildGoTo(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale);
function void Prog_GoToWindowSize(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale, i32 roomWidth, i32 roomHeight, i32 *width, i32 *height);
function void Prog__GoTo(Prog_State *state, const Prog_Metrics *m);

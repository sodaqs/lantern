#pragma once

// The open folder: its listing, its tabs and panels, and how they are shown.

typedef struct Prog_Partial Prog_Partial;
typedef struct Prog_RecentRank Prog_RecentRank;
typedef struct Prog_Tab Prog_Tab;
typedef struct Prog_ViewSettings Prog_ViewSettings;

// The first values match P_FileOrderKey, which carries them to the platform.
// The platform does not know folder totals, so files open in name order under the rest.
typedef enum Prog_Sort {
    Prog_Sort_Name,
    Prog_Sort_Type,
    Prog_Sort_Modified,
    Prog_Sort_Size,
    Prog_Sort_Folders,
    Prog_Sort_Files,
    Prog_Sort_Created,
    Prog_Sort_Accessed,
    Prog_Sort_Items,     // folders and files inside, together
    // The Recycle Bin's and This PC's own columns.
    Prog_Sort_Deleted,
    Prog_Sort_Original,
    Prog_Sort_FreeSpace,
    Prog_Sort_PercentFull,
    Prog_Sort_FileSystem,
    Prog_Sort_Count,
} Prog_Sort;

// Sorts by a text rather than a number: from A first, the rest from the most.
#define Prog_SortByText(sort) ((sort) == Prog_Sort_Name || (sort) == Prog_Sort_Type || (sort) == Prog_Sort_Original || (sort) == Prog_Sort_FileSystem)

static_assert((i32)Prog_Sort_Size == (i32)P_FileOrderKey_Size && (i32)Prog_Sort_Folders == (i32)P_FileOrderKey_Count);

// Where folders go among the files, whatever the sort: before them, after them, or mixed in.
typedef enum Prog_FolderSort {
    Prog_FolderSort_First,
    Prog_FolderSort_Last,
    Prog_FolderSort_Mixed,
    Prog_FolderSort_Count,
} Prog_FolderSort;

// The view new tabs start in, the settings' newtab.view.
typedef enum Prog_NewTabView {
    Prog_NewTabView_Details,
    Prog_NewTabView_List,
    Prog_NewTabView_Columns,
    Prog_NewTabView_Icons,
    Prog_NewTabView_LargeIcons,
    Prog_NewTabView_ExtraLargeIcons,
    Prog_NewTabView_Count,
} Prog_NewTabView;

// How a folder's view is kept: not at all, by its own line, by its own with its subfolders', or as a folder's above it is with its subfolders'.
typedef enum Prog_ViewScope {
    Prog_ViewScope_None,
    Prog_ViewScope_Folder,
    Prog_ViewScope_Tree,
    Prog_ViewScope_Inherited,
    Prog_ViewScope_Count,
} Prog_ViewScope;

// What a details column shows, one value of an entry each.
typedef enum Prog_ColumnId {
    Prog_ColumnId_Name,
    Prog_ColumnId_Type,
    Prog_ColumnId_Modified,
    Prog_ColumnId_Folders,
    Prog_ColumnId_Files,
    Prog_ColumnId_Size,
    Prog_ColumnId_Created,
    Prog_ColumnId_Accessed,
    Prog_ColumnId_FolderUsage,
    Prog_ColumnId_VolumeUsage,
    Prog_ColumnId_FileSystem,
    Prog_ColumnId_FreeSpace,
    Prog_ColumnId_PercentFull,
    Prog_ColumnId_OriginalLocation,
    Prog_ColumnId_DateDeleted,
    Prog_ColumnId_Git,
    Prog_ColumnId_Count,
} Prog_ColumnId;

// The columns a details list can have, in the order the header's menu lists them; Items is the Folders and Files pair.
typedef enum Prog_ColumnKind {
    Prog_ColumnKind_Name,
    Prog_ColumnKind_Type,
    Prog_ColumnKind_Size,
    Prog_ColumnKind_Items,
    Prog_ColumnKind_Created,
    Prog_ColumnKind_Modified,
    Prog_ColumnKind_Accessed,
    Prog_ColumnKind_VolumeUsage,
    Prog_ColumnKind_FolderUsage,
    Prog_ColumnKind_Git,
    // This PC's, for its drives.
    Prog_ColumnKind_FileSystem,
    Prog_ColumnKind_FreeSpace,
    Prog_ColumnKind_PercentFull,
    // The Recycle Bin's.
    Prog_ColumnKind_OriginalLocation,
    Prog_ColumnKind_DateDeleted,
    Prog_ColumnKind_Count,
} Prog_ColumnKind;

// The kinds a folder's columns can be, which the header's menu offers.
#define Prog_FolderColumnKinds (Prog_ColumnKind_Git + 1)

// The least and the most of the row a resized column takes.
#define Prog_ColumnShareMin 0.02f
#define Prog_ColumnShareMax 0.8f

// A panel's columns in their order, each with its share of the row; a share of 0 is the kind's own, and no columns at all are the defaults.
typedef struct Prog_ColumnSet {
    u32 count;
    u8 kinds[Prog_ColumnKind_Count];
    f32 shares[Prog_ColumnKind_Count];
} Prog_ColumnSet;

struct Prog_ViewSettings {
    u32 zoom;
    enum8(Prog_Sort) sort;
    b32 descending;
    enum8(Prog_FolderSort) folders;
    Prog_ColumnSet columns;
    enum8(Prog_GroupBy) groupBy;
};

// What a list groups its items under headings by.
typedef enum Prog_GroupBy {
    Prog_GroupBy_None,
    Prog_GroupBy_Type,
    Prog_GroupBy_Modified,
    Prog_GroupBy_Size,
    Prog_GroupBy_Name,
    Prog_GroupBy_Created,
    Prog_GroupBy_Accessed,
    Prog_GroupBy_Items,
    Prog_GroupBy_Deleted,
    Prog_GroupBy_Original,
    Prog_GroupBy_FreeSpace,
    Prog_GroupBy_FileSystem,
    Prog_GroupBy_PercentFull,
    Prog_GroupBy_VolumeUsage,
    Prog_GroupBy_FolderUsage,
    Prog_GroupBy_Count,
} Prog_GroupBy;

// A heading of a grouped list and its items, view positions [start, start + count): none while it is folded, of the `total` it has.
// `top` is where the last layout put the heading in the list's content.
typedef struct Prog_ListGroup {
    String label;
    u64 start;
    u64 count;
    u64 total;
    f32 top;
} Prog_ListGroup;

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

// Zoom levels, smallest first: Details, List, Columns, then icon grids that grow a step at a time.
// Zoom in tenths of a percent: Details at 0, List at 100 and Columns at 200, then the icon views from M Icons at 300 through L Icons from 650 to
// XL Icons at 1000, and on past it to 2000 for the pictures of a high-resolution display, which a zoom step moves through 55 at a time.
#define Prog_ZoomList    100
#define Prog_ZoomColumns 200
#define Prog_ZoomIcons   300
#define Prog_ZoomLarge   650
#define Prog_ZoomXL      1000
#define Prog_ZoomMax     2000
#define Prog_ZoomStep    55

typedef enum Prog_View {
    Prog_View_Details,
    Prog_View_List,
    Prog_View_Columns,
    Prog_View_Icons,
    Prog_View_Count,
} Prog_View;

// What a measure of a folder's tree has counted so far, readable while it runs; `pending` is the folders of it left to list, 0 once it is done.
// The files with more than one name a walk has counted, so that it counts each once, with the most bytes any of their names listed: NTFS keeps
// a size for each name, brought up to date only for the name a file was last written through. In an arena and under a lock of their own,
// apart from the walk's, as on Windows every file goes in.
typedef struct Prog_SeenFiles { MapHeader header; struct { P_FileId key; u64 value; } *v; } Prog_SeenFiles;
typedef struct Prog_Seen { P_Mutex mutex; Arena arena; Prog_SeenFiles *trees; } Prog_Seen;

// How long a drag is held over a folder before the folder opens under it, the drag going on.
#define Prog_SpringMicroseconds 700000
// How long a closed split's panel takes to slide out.
#define Prog_ClosingMicroseconds 160000
// How often the folders pinned to Explorer's Quick access are read again while the bookmarks show them.
#define Prog_PinnedMicroseconds 30000000

typedef struct Prog_TreeTotals {
    atomic_uint_fast64_t folders, files, bytes;
    atomic_uint_fast64_t pending;
    atomic_bool failed;  // its folder could not be read
} Prog_TreeTotals;

// How many of the recents the sidebar and Go To show.
#define Prog_ShownRecentCount 10

// The folder dropdown command's target for This PC's crumb, which comes before a drive's.
#define Prog_ThisPCCrumb UINT64_MAX
#define Prog_NetworkCrumb (UINT64_MAX - 1)

// What the layouts ask before they go on: overwriting a saved layout, or deleting one.
typedef enum Prog_LayoutAsk {
    Prog_LayoutAsk_None,
    Prog_LayoutAsk_Overwrite,
    Prog_LayoutAsk_Delete,
    Prog_LayoutAsk_DeleteScheme,
    Prog_LayoutAsk_SwitchBranch,  // switching branch with changes not committed, which go along
    Prog_LayoutAsk_Count,
} Prog_LayoutAsk;

#define Prog_MaxLayouts 64

// A folder listed for its dropdown or for a Miller column: folders, then files, each by name.
typedef struct Prog__FilesInput {
    String folder;
    b32 showHidden, showSystem;
} Prog__FilesInput;

typedef struct Prog__FilesListed {
    Prog_Entry *items;
    u64 count;
} Prog__FilesListed;

// A folder a Miller column lists beside the panel's own list: one of the shown folder's parents, or the folder the focus is on.
typedef struct Prog_MillerColumn {
    Arena arena;        // its items', the job's taken over
    Arena pathArena;
    String path;
    P_Job *job;         // its listing on its way
    Prog_Entry *items;
    u64 count;
    b32 listed;
    b32 revealed;       // its lit row was scrolled into sight since it came into view
    b32 hidden;         // it was listed with hidden items shown
    u64 listedAt;       // when its listing arrived; one shown again after a while is listed again
    u64 usedFrame;      // the frame it was last shown in; the one unused longest is listed over
    P_DirectoryWatch watch;  // its folder's, from its first listing, which lists it again when it changes
    b32 stale;
} Prog_MillerColumn;

#define Prog_MillerSlots 8
typedef struct Prog_MillerColumns {
    Prog_MillerColumn v[Prog_MillerSlots];
} Prog_MillerColumns;

// Folder totals measured before, by path, so that a folder shown again has its sizes at once.
typedef struct Prog_SizeMap { MapHeader header; struct { String key; P_DirectoryTotals value; } *v; } Prog_SizeMap;

// ponytail: the cache starts over past this many folders; evict the oldest if big trees make that common.
#define Prog_MaxCachedSizes 50000

// Measures the folders `names` inside `folder`: the entries `rows` of its listing `listing`.
typedef struct Prog__MeasureInput {
    String folder;
    u64 listing;
    String *names;
    u64 *rows;
    u64 count;
    Prog_TreeTotals *trees;  // each one's totals so far, which its row shows meanwhile
} Prog__MeasureInput;

// The deepest folder a tab has visited below the one it shows, whose crumbs go on past the shown folder's.
typedef struct Prog_Trail {
    u32 length;
    char text[1024];
} Prog_Trail;

// The file types a listing shows, by the names its Type column gives them, each ended by '\n'; empty shows every type.
// ponytail: names up to a kilobyte in all, far more than a folder's types; grow it if one runs out.
typedef struct Prog_TypeFilter {
    u8 names[1024];
    u32 length;
} Prog_TypeFilter;

typedef struct Prog_Directory {
    String path;
    Prog_Entry *entries;
    u64 count;
    u64 folderCount;
    // Everything the folder holds, hidden items included.
    u64 totalFolders;
    u64 totalFiles;
    P_FileError error;
    b32 cancelled;
    b32 gone;  // the folder and every one above it are gone, as on a drive taken away
    b32 offline;  // its server is not connected: the entries are those it had while it was
    enum8(Prog_Sort) sort;
    b32 descending;
    enum8(Prog_FolderSort) folderSort;
    b32 showHidden;
    enum8(P_DriveKind) driveKind;
    u64 recentCount;  // entries among the recents
    b32 hidden;       // the folder itself, as P_DirectoryResult says
    // Every subfolder's items are listed too, named by their path below `path` with '/' separators.
    b32 expanded;
    // A tree: the unfolded folders' items too, named so, each right after its folder.
    b32 tree;
    ArrayStr treeAdded;  // the folders unfolded with all inside one, which the tree keeps unfolded
    b32 archive;      // a folder inside an archive, listed from it
    b32 locked;       // and the archive has encrypted entries
    // The folders their entries are in, each once, for what is worked out per folder rather than per entry.
    String *parents;
    u32 parentCount;
    // Its audio files whose tags can be written, by their places in `entries`, found the first time several items are selected (Prog__AudioRows).
    u32 *audioRows;
    u64 audioCount;
    b32 audioFound;
} Prog_Directory;

// The rows of an expanded listing found so far: the latest ones its job has handed over and the window not yet taken, in their own arena.
struct Prog_Partial {
    P_Mutex mutex;
    b32 ready;
    Arena arena;
    Prog_Directory directory;
};

// What a folder is listed with.
typedef struct Prog_ListInput {
    String path;
    u64 generation;         // the listing's number in its panel, which shows only the latest
    enum8(Prog_Sort) sort;
    b32 descending;
    enum8(Prog_FolderSort) folderSort;
    b32 showHidden;
    b32 showSystem;
    b32 expanded;
    b32 tree;               // a tree: the folders `treeOpen` names, by their paths from `path`, are listed too
    String *treeOpen;
    u64 treeOpenCount;
    String *treeAll;        // and of those, the ones whose subfolders are all unfolded too
    u64 treeAllCount;
    Prog_Partial *partial;  // an expanded listing's rows found so far, handed over while its walk goes on
    b32 addHistory;
    u64 historyAt;
    b32 passing;            // gone to by Up or a crumb, passing through the folder rather than opening it, which the recents do not count
    ArrayStr drivesSeen;    // This PC's: the drives' paths in the order they first came, which it lists them in
    String driveRoot;       // the root of the drive `path` is on, which a gone folder is not left for; empty for the system's root
    // The names of the recents inside `path`, which are marked, and sorted first with sortRecents.
    String *recentNames;
    u32 recentCount;
    b32 sortRecents;
    // What it has found so far, which the status bar shows while it walks a big tree; the totals count hidden items too.
    atomic_uint_fast64_t foundFolders, foundFiles, shownFolders, shownFiles;
} Prog_ListInput;

// The panel layout: a tree of splits whose leaves are panels, kept in Prog_State.splits with the root first.
typedef enum Prog_SplitKind {
    Prog_SplitKind_None,        // a free node
    Prog_SplitKind_Panel,
    Prog_SplitKind_Horizontal,  // `first` left of `second`
    Prog_SplitKind_Vertical,    // `first` above `second`
    Prog_SplitKind_Count,
} Prog_SplitKind;

typedef struct Prog_Split {
    enum8(Prog_SplitKind) kind;
    u8 first, second;  // child nodes of a split
    u64 panel;         // a leaf's panel id
    f32 ratio;         // the first child's share; 0 halves
} Prog_Split;

#define Prog_MaxSplits (2 * Prog_MaxPanels)

// Where a dragged tab goes: a slot of a panel's strip, into a panel, a new panel on one of a panel's sides, or a new window.
typedef enum Prog_TabDrop {
    Prog_TabDrop_None,
    Prog_TabDrop_Strip,
    Prog_TabDrop_Into,
    Prog_TabDrop_Left,
    Prog_TabDrop_Right,
    Prog_TabDrop_Top,
    Prog_TabDrop_Bottom,
    Prog_TabDrop_Window,
    Prog_TabDrop_Count,
} Prog_TabDrop;

typedef struct Prog_TabDropTarget {
    enum8(Prog_TabDrop) kind;
    u64 panel;        // the panel it goes into or beside
    u32 slot;         // the strip slot it goes before
    u64 fromPanel;    // where the tab is
    u32 fromSlot;
    b32 copy;         // Ctrl leaves the tab where it was
} Prog_TabDropTarget;

// A walk through a whole tree: the folders still to list, by their path below the listed one, and what each lane has found.
typedef struct Prog__Walk {
    Prog_ListInput *input;
    const P_CancelToken *cancel;
    P_Mutex mutex;
    P_Condition condition;
    Arena arena;  // `pending`, which only grows; the names in it live in the lanes' arenas
    ArrayStr pending;
    u32 busy;     // lanes listing a folder, which can still add to `pending`
    struct { Arena arena; P_FileArray found; } lanes[Prog_WalkLanes];  // `found` grows under the mutex, so that the first lane can read it
    // The listing so far is handed over now and then: its own folder's items, the result it fills in, and when it is next due.
    P_FileArray top;
    const Prog_Directory *base;
    u64 nextPartial;
} Prog__Walk;

typedef enum Prog_WindowButton {
    Prog_WindowButton_Minimize,
    Prog_WindowButton_Maximize,
    Prog_WindowButton_Restore,
    Prog_WindowButton_Close,
} Prog_WindowButton;

// A column as the header and the rows lay it out: what it shows, how wide it is (0 takes the room left) and where its values sit.
typedef struct Prog_Column {
    String title;
    f32 width;
    f32 alignX;
    enum8(Prog_ColumnId) id;
    u8 place;      // its place among the panel's columns, which the Folders and Files of Items share
    b8 lineAfter;  // a line parts it from the next; Folders and Files share their slot, and the last has none
} Prog_Column;

typedef struct Prog_Columns {
    u32 count;
    f32 room;      // the rows' width the shares are of
    f32 shrink;    // what the shares were scaled by, where they add up to more than Name leaves room for
    b32 narrowed;  // some columns are left out for room, as none wide, which are then neither dragged nor resized
    Prog_Column v[Prog_ColumnKind_Count + 1];
} Prog_Columns;

// How an item's box shows: filled with the selection color when selected and the keyboard's item or pointed at, washed with it when selected otherwise or under the pointer,
// outlined under the pointer, and outlined as the keyboard's item.
// `wash` takes the line under the item toward the selection color with the list, as under a drag into its folder.
typedef struct Prog_ItemLook { R_Color fill, border; UI_Flags flags; f32 wash; } Prog_ItemLook;

// How many lines a name takes in the icon views at most.
#define Prog_IconNameLines 2

// Listing.c
function void Prog__FilesRun(P_Job *job);
function b32 Prog_BrowserTick(Prog_State *state, u64 now);
function b32 Prog_AnyWalking(const Prog_State *state);
function void Prog_RequestDirectory(Prog_State *state, String path, b32 addHistory, u64 historyAt);
// A link whose target is gone, or that loops; Windows' listing reads the link itself, so there it never is.
function b32 Prog_EntryBrokenLink(const Prog_Entry *entry);
// When the entry was last changed as the list shows it, in `arena`; made only for the rows shown, since a big tree has millions.
function String Prog_EntryModified(Arena *arena, const Prog_Entry *entry);
function void Prog_ListFolder(Arena *arena, Arena *drafts, Prog_ListInput *input, Prog_Directory *result, const P_CancelToken *cancel);
function void Prog__FillListing(Arena *arena, Arena *drafts, const Prog_ListInput *input, P_FileArray files, Prog_Directory *result, const P_CancelToken *cancel);

// TakeListing.c
function void Prog_TakePartial(Prog_State *state, Prog_Directory *listed, Arena arena);
function b32 Prog__ListingDone(Prog_State *state, P_Job *job);
function void Prog__ListingGone(Prog_State *state, P_Job *job);

// Sort.c
function Prog_Entry *Prog_SortEntries(Prog_Entry *entries, Prog_Entry *buffer, u64 count, Prog_Sort sort, b32 descending, Prog_FolderSort folders,
                                      const P_CancelToken *cancel);
function void Prog_RegroupByTotals(Prog_State *state);
function b32 Prog_SortByTotals(Prog_State *state);

// Filter.c
function i32 Prog_EntryScore(String name, String filter, u8 *marks);
function void Prog_ApplyFilter(Prog_State *state, b32 edited);
function void Prog_ClearFilter(Prog_State *state);
function void Prog_GatherTypes(Prog_State *state);
function String Prog_ShownFilter(const Prog_State *state, Arena *arena);
function b32 Prog_TypeShown(const Prog_TypeFilter *filter, String type);
function b32 Prog_ToggleType(Prog_TypeFilter *filter, String type);
function u32 Prog_TypeMatches(const Prog_State *state, u32 *out);
function b32 Prog_TypesInBox(Key key, KeyMods mods);

// Grouping.c
function u32 Prog_GroupAt(const Prog_State *state, u64 position);
function void Prog_GroupToggle(Prog_State *state, u32 index);
function b32 Prog_GroupingApplies(String path, Prog_GroupBy by);
function b32 Prog__GroupFolded(const Prog_State *state, String label);
function b32 Prog_PathsEqual(String a, String b);
function b32 Prog_UnderRoot(String path, String root);
function const P_Place *Prog_PlaceHolding(const P_ArrayPlace *places, String path);
function u64 Prog_ListBytes(const Prog_State *state);
function u64 Prog_VolumeBytes(const Prog_State *state);
function void Prog__GroupView(Prog_State *state, Arena *scratch);

// Measure.c
function b32 Prog_MeasuresFolders(const Prog_State *state);
function void Prog__WalkLane(void *user, u32 index);
function u64 Prog_SeenBytes(Arena *arena, Prog_SeenFiles *seen, P_FileId id, u64 bytes);
function b32 Prog_MeasureTrees(const String *paths, u64 count, Prog_TreeTotals *trees, const P_CancelToken *cancel);
function P_DirectoryTotals Prog_TreeTotalsTaken(Prog_TreeTotals *tree, b32 finished);
function void Prog__CountFound(Prog_ListInput *input, const P_File *files, u64 count);
function void Prog_MeasureFolders(Prog_State *state);
function b32 Prog_AnyMeasuring(const Prog_State *state);

// Selection.c
function void Prog_SelectRow(Prog_State *state, u64 row, KeyMods mods);
function u64 Prog_SelectedPaths(Prog_State *state, Arena *arena, String **paths);
function void Prog_TypeToSelect(Prog_State *state, rune codepoint, u64 order);

// Navigation.c
function void Prog_Reload(Prog_State *state);
function u64 Prog_ViewPosition(const Prog_State *state, u64 row);
function String Prog_UpPath(String path);
function String Prog_BackPath(const Prog_State *state);
function void Prog_GoBack(Prog_State *state);
function String Prog_TrailText(const Prog_State *state);
function String Prog_FocusedPath(const Prog_State *state, Arena *arena);
function b32 Prog_WentOn(const Prog_State *state, Arena *arena, String focusedAtStart);
function String Prog_FolderName(String path);
function String Prog_PathServer(String path);
function void Prog__FollowTrail(Prog_State *state, String path);
function b32 Prog_SelectNext(Prog_State *state, String name);
function String Prog_ListedName(Arena *arena, const Prog_State *state, String folder, String leaf);
function void Prog_PassToDirectory(Prog_State *state, String path);

// Recents.c
function void Prog_CheckRecents(Prog_State *state);
function String Prog_RecentsText(Arena *arena, const Prog_State *state);
function void Prog_SetRecents(Prog_State *state, const String *paths, const Prog_RecentRank *ranks, u64 count);
function b32 Prog_RecentFaded(const Prog_State *state, u64 index);
function b32 Prog_RecentLeftOut(const Prog_State *state, u64 index);
function u32 Prog_ShownRecents(const Prog_State *state, u64 *indices);
function void Prog_LoadRecents(Prog_State *state);
function void Prog_AddRecent(Prog_State *state, String path, b32 file, b32 hidden);
function void Prog_DecayRecents(Prog_State *state, String folder, String from);

// Columns.c
function String Prog_ColumnsText(Arena *arena, Prog_ColumnSet set);
function b32 Prog_ParseColumns(String word, Prog_ColumnSet *set);
function Prog_ColumnSet Prog_PanelColumns(const Prog_State *state);
function f32 Prog_ColumnShare(Prog_ColumnKind kind);
function void Prog_EditColumns(Prog_State *state, Prog_CommandKind kind, u64 column, u64 value);
function f32 Prog__RecentGutter(f32 scale);
function b32 Prog__MarksRecents(const Prog_State *state);
function Prog_Columns Prog_ColumnsFor(const Prog_State *state, f32 scale, f32 room);
function f32 Prog__ColumnLeft(u32 column, const Prog_Metrics *m);
function f32 Prog__ColumnRight(u32 column, const Prog_Metrics *m);
function void Prog_Header(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m);

// FolderViews.c
function b32 Prog_FolderView(const Prog_State *state, String path, Prog_ViewSettings *view);
function Prog_ViewScope Prog_FolderViewScope(const Prog_State *state, String path, Prog_ViewSettings *view, String *key);
function Prog_ViewSettings Prog_DefaultView(const Prog_State *state);
function b32 Prog__SameView(Prog_ViewSettings a, Prog_ViewSettings b);
function void Prog_SetFolderViewScope(Prog_State *state, Prog_ViewScope scope);
function Prog_ViewSettings Prog_CurrentView(const Prog_State *state);
function void Prog_KeepLockedView(Prog_State *state);
function void Prog_ToggleFolderView(Prog_State *state);
function void Prog_ClearFolderViews(Prog_State *state);
function u32 Prog_ZoomStepped(u32 zoom, b32 up);
function u32 Prog_ZoomFromSaved(u64 value);
function void Prog__SetFolderView(Prog_State *state, String path, const Prog_ViewSettings *view);
function void Prog__ApplyFolderView(Prog_State *state, String path);

// Tabs.c
function void Prog_FinishClosingPanel(Prog_State *state);
function P_FileError Prog_OpenWindow(Prog_State *state, String path, String traits);
function void Prog_ApplyTabTraits(Prog_State *state, String traits);
function void Prog__ReleaseTab(Prog_Tab *tab);
function String Prog_TabPath(const Prog_State *state, u32 index);
// Whether the panel has room for another tab, a notice saying so when it has not.
function b32 Prog_RoomForTab(Prog_State *state);
// Opens a tab on `path` at `at`; false with no path or, saying so in a notice, no room for another.
function b32 Prog_OpenTab(Prog_State *state, String path, u32 at, b32 activate);
function b32 Prog_ShowInFolder(Prog_State *state, String path, b32 inTab);
function String Prog_NewTabPath(Prog_State *state, Arena *arena, String current);
function void Prog_SelectTab(Prog_State *state, u32 index);
function u32 Prog_LayoutPanels(const Prog_State *state);
function void Prog_CloseTab(Prog_State *state, u32 index);
function void Prog_MoveTab(Prog_State *state, u32 from, u32 to);
function u32 Prog_TabMatches(const Prog_State *state, u32 *out);
function String Prog_TabTraits(Prog_State *state, u32 slot);
function void Prog_OpenPaths(Prog_State *state, String text);

// Panels.c
function void Prog_ClosePanelSliding(Prog_State *state, u32 index);
function u32 Prog_PanelIndex(const Prog_State *state, u64 id);
function u32 Prog_SplitPanel(Prog_State *state, u32 index, Prog_SplitKind kind, b32 before, String path);
function u32 Prog_InspectorPanel(Prog_State *state, u64 owner, b32 make);
function void Prog_ListInInspector(Prog_State *state, String path);
function void Prog_DropInspectorPanel(Prog_State *state, u64 owner);
function void Prog_ClosePanel(Prog_State *state, u32 index);
function void Prog_DropTab(Prog_State *state, Prog_TabDropTarget drop);
function void Prog_FocusPanelToward(Prog_State *state, i32 dx, i32 dy);
function void Prog_EnsureTab(Prog_State *state);
function void Prog_EnsurePanel(Prog_State *state);
function void Prog_UsePanel(Prog_State *state, u32 index);
function void Prog_ActivatePanel(Prog_State *state, u32 index);
function void Prog_ReleaseCurrentPanel(Prog_State *state);
function u32 Prog_SplitOf(const Prog_State *state, u64 panel);
function u32 Prog_PanelsInOrder(const Prog_State *state, u32 node, u64 *out, u32 count);
function u32 Prog_SplitParent(const Prog_State *state, u32 node);
function void Prog_EvenPanels(Prog_State *state, b32 all);
function void Prog_SwapPanels(Prog_State *state);
function void Prog_KeepOnePanel(Prog_State *state, b32 remember);

// Layouts.c
function u32 Prog_LayoutMatches(const Prog_State *state, u32 *out);
function void Prog_AskLayout(Prog_State *state, Prog_LayoutAsk ask, String name);
function void Prog_LayoutSaveButton(Prog_State *state, u32 button);
function void Prog_LayoutAnswer(Prog_State *state, b32 yes);

// Session.c
function void Prog_LoadLayouts(Prog_State *state);
function String Prog_LayoutText(Arena *arena, Prog_State *state);
function void Prog_SetLayout(Prog_State *state, String name, String text, b32 remove);
function b32 Prog_ApplyLayout(Prog_State *state, String name);
function void Prog_SessionWindow(String configDirectory, PlatformWindowDesc *desc);
function String Prog_SessionText(Arena *arena, Prog_State *state);
function b32 Prog_RestoreSession(Prog_State *state, String text);
function void Prog_LoadSession(Prog_State *state);
function String Prog_ApplyWindowLine(String text);

// TreeView.c
function b32 Prog_TreeIsOpen(const Prog_State *state, String name);
function void Prog_TreeToggle(Prog_State *state, String name);
function void Prog_TreeCommand(Prog_State *state, Prog_CommandKind kind);
function b32 Prog_TreeShowsNested(const Prog_State *state);
function u64 Prog__TreeOrder(Prog_Entry *entries, u64 count);
function void Prog__StopTreeWatches(Prog_State *state);
function u64 Prog__TreeShownFolders(Arena *arena, const Prog_State *state, String *shown);
function void Prog_StartTreeWatches(Prog_State *state);

// Cells.c
function String Prog_EntryName(const Prog_State *state, const Prog_Entry *entry);
function void Prog__EntryValues(Prog_State *state, const Prog_Entry *entry, String *values);
function R_Color Prog_GitInk(Prog_GitMark mark);
function R_Color Prog__ItemInk(const Prog_State *state, const Prog_Entry *entry, b32 hot, b32 name);
function Prog_ItemLook Prog_ItemLookOf(b32 selected, b32 hot, b32 focused);
function void Prog__ItemBox(Prog_ItemLook look, UI_Size width, const Prog_Metrics *m);
function f32 Prog__PencilRoom(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m);
function void Prog__Pencil(Prog_State *state, const Prog_Entry *entry, f32 at, f32 height, const Prog_Metrics *m);
function void Prog__ItemIcon(Prog_State *state, const Prog_Entry *entry, f32 size, f32 width, f32 height, f32 alignX, f32 inset, b32 highlighted, const Prog_Metrics *m);
function b32 Prog__ItemInput(Prog_State *state, u64 index, UI_Block *block, UI_Key key, b32 onName, b32 renaming);
function b32 Prog__ItemRenaming(const Prog_State *state, const Prog_Entry *entry);
function void Prog_UsageBarCell(String value, f32 width, f32 height, f32 left, f32 right, R_Color color, const Prog_Metrics *m);
function void Prog_FullnessCell(String value, f32 width, f32 height, f32 left, const Prog_Metrics *m);
function b32 Prog__ItemCheckbox(Prog_State *state, u64 index, f32 width, f32 height, const Prog_Metrics *m);
function b32 Prog__Row(Prog_State *state, u64 index, u64 position, UI_Key key, const Prog_Columns *columns, b32 nameOnly, const Prog_Metrics *m);
function b32 Prog__ColumnCell(Prog_State *state, u64 index, u64 line, UI_Key key, f32 width, const Prog_Metrics *m);

// ListView.c
function void Prog_List(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m);

// IconView.c
function f32 Prog__DriveCellExtra(f32 iconSize, const Prog_Metrics *m);
function void Prog__IconCell(Prog_State *state, u64 index, UI_Key key, f32 width, f32 height, f32 iconSize, const Prog_Metrics *m);
function void Prog__Marquee(R_Rect box, const Prog_Metrics *m);

// MillerView.c
function void Prog_MillerSelect(Prog_State *state, u32 slot, u64 row, b32 open);
function void Prog__MillerView(Prog_State *state, f32 width, const Prog_Metrics *m);

// TabStrip.c
function f32 Prog_WindowButtonWidth(f32 scale);
function void Prog_CaptionButton(Prog_State *state, String identity, Prog_WindowButton kind, Prog_CommandKind command, f32 width, f32 height, f32 scale,
                                 const Prog_Metrics *m);
function UI_Key Prog__TabKey(Prog_State *state, u32 slot);
function void Prog_Caption(Prog_State *state, String identity, f32 width, f32 height, f32 y);
function void Prog_SidebarToggle(Prog_State *state, f32 button, const Prog_Metrics *m);
function void Prog_TabStrip(Prog_State *state, f32 width, b32 caption, f32 lead, b32 controls, f32 corner, f32 scale, const Prog_Metrics *m);
function void Prog_TabGhost(Prog_State *state, f32 scale, const Prog_Metrics *m);

// TabSearch.c
function void Prog_TabSearch(Prog_State *state, const Prog_Metrics *m);

// Toolbar.c
function void Prog__TypesFunnel(Prog_State *state, f32 width, const Prog_Metrics *m);
function void Prog_MenuButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, f32 height, const Prog_Metrics *m);
function void Prog__ExpandButton(Prog_State *state, b32 on, const Prog_Metrics *m);
function void Prog_CopyFlash(u64 start, R_Color color, f32 amount, UI_Vec2 offset, UI_Size width, UI_Size height, f32 radius);
function void Prog__Toolbar(Prog_State *state, const Prog_Metrics *m);

// Breadcrumbs.c

// The path the crumbs show, where the shown folder ends in it, and where each crumb ends, up to `max`; none in This PC.
function u32 Prog_CrumbEnds(Prog_State *state, Arena *arena, String *path, u64 *shownEnd, u64 **ends);
function String Prog_CrumbLabel(Prog_State *state, String path, u64 end, b32 drive, b32 first);
function u32 Prog_FilesMatches(const Prog_State *state, u32 *out);
function void Prog_CloseFilesPopup(Prog_State *state);
function String Prog_CrumbFolder(String path, u64 end);
function void Prog_OpenFilesFolder(Prog_State *state, String folder, String child);
function void Prog_OpenFilesPopup(Prog_State *state, String path, const u64 *ends, u32 count, u32 at);
function u64 Prog_CrumbStart(const Prog_State *state, String path, b32 *drive);
function String Prog_CrumbsPath(Prog_State *state, u64 *shownEnd);
function String Prog__CrumbPath(Prog_State *state, String path);
function String Prog_GoToWhere(Prog_State *state, String path);
function u64 Prog__Breadcrumbs(Prog_State *state, f32 room, b32 *fromStart, const Prog_Metrics *m);
function void Prog_FilesPopup(Prog_State *state, const Prog_Metrics *m);

// TypesPopup.c
function void Prog_TypesPopup(Prog_State *state, const Prog_Metrics *m);

// Zoom.c
function Prog_View Prog_ZoomView(u32 zoom);
function String Prog__ZoomName(u32 zoom);
function f32 Prog__ZoomIconSize(u32 zoom, f32 scale);
function void Prog_ZoomPopup(Prog_State *state, const Prog_Metrics *m);

// StatusBar.c
function void Prog_StatusBar(Prog_State *state, const Prog_Metrics *m);

// LayoutViews.c
function void Prog_LayoutsPicker(Prog_State *state, const Prog_Metrics *m);
function b32 Prog_LayoutButton(Prog_State *state, String key, String label, b32 able, const Prog_Metrics *m);
function void Prog_LayoutSaveBox(Prog_State *state, const Prog_Metrics *m);
function void Prog_LayoutQuestion(Prog_State *state, const Prog_Metrics *m);

// Tooltips.c
function void Prog_Tooltip(Prog_State *state, const Prog_Metrics *m);

// PanelView.c
function UI_Key Prog_PanelKeySeed(u64 id);
function void Prog_PanelUI(Prog_State *state, u32 index, R_Rect rect, R_Rect area, f32 scale, const Prog_Metrics *m);

// SelectionCommands.c
function b32 Prog_HasItems(const Prog_State *state, Prog_CommandKind kind);
function b32 Prog_HasFocusedItem(const Prog_State *state, Prog_CommandKind kind);

// TabCommands.c
function b32 Prog_HasPanels(const Prog_State *state, Prog_CommandKind kind);

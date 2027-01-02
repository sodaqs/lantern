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
    // Its audio files whose tags can be written, by their places in `entries`, found the first time several items are selected (Prog_FindAudioRows).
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
    u64 fromPanel;    // where the tab is, and its index there or Prog_SettingsIndex
    u32 fromTab;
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

// How an item's box shows: filled with the selection color while it is selected, a faint layer of the text's color under the pointer, outlined as
// the keyboard's item, and in the accent while it would take a drag.
typedef struct Prog_ItemLook { R_Color fill, border; UI_Flags flags; } Prog_ItemLook;

// How many lines a name takes in the icon views at most.
#define Prog_IconNameLines 2

// The Settings tab: whether there is one and it is shown, the panel whose strip it is in, how many of that panel's tabs are before it, and the
// panel that had the keyboard before it was shown, which going back from it gives it to again.
typedef struct Prog_SettingsPlace {
    b32 open, shown;
    u64 panel, back;
    u32 at;
} Prog_SettingsPlace;

// What it goes by where a tab is told by its index, which it has none of.
#define Prog_SettingsIndex UINT32_MAX

// What the open folders, their tabs and their panels share.
typedef struct Prog_BrowserState {
    Prog_SettingsPlace settingsTab;
    u64 hoverPanel;           // the panel of the row under the pointer, and the panel under the pointer, in the last build
    u64 pointerPanel;
    // A dragged tab, whose block is tabDragKey; the build finds tabDrop, where it would go, and the release drops it there.
    b32 tabDrag;
    b32 tabDragCancelled;  // Escape ended the drag; the held tab does not start another until it is let go
    UI_Key tabDragKey;
    Prog_TabDropTarget tabDrop;
    Prog_TabDropTarget tabDropped;  // the drop that TabDrop carries out
    b32 tabDropOther;         // it is over another of the program's windows, which letting go hands it to
    UI_Block *tabGhost;       // it, while the pointer is outside the window, for the frame to draw on its own and show at it
    UI_Vec2 tabGhostHot;      // where the pointer is in it
    // Another window's tab dragged over this one, at foreignPoint, and the strip slot it would go into, as the last build found it.
    b32 foreignDrag;
    UI_Vec2 foreignPoint;
    b32 foreignOver;
    u64 foreignPanel;
    u32 foreignSlot;
    Arena closedArena;        // paths of closed tabs, for Reopen Closed Tab
    ArrayStr closedTabs;
    b8 closedLastTab;         // the window closes with its last tab, which the session saves as a new tab, as the settings open one
    f32 listWash;             // how far the list being built is washed toward the accent, as under a drag into its folder
    b32 hasHoverRow;
    u64 hoverRow;             // row under the pointer in the last build
    u64 gridMoveTime;         // when the grid's layout last changed, which its items glide from for a moment
    // The views on a slider over the active panel's view button: shown while the pointer is over the button or the popup, and for a moment
    // after each Ctrl+wheel step.
    u64 zoomWheelTime;        // when Ctrl+wheel last zoomed the list, in microseconds
    b32 zoomShown;
    R_Rect zoomAnchor;        // the active panel's view button in the last layout
    R_Rect zoomBox;           // the popup in the last layout
    u64 hoverSpacePanel;      // the panel whose list's empty space is under the pointer in the last build, 0 for none
    String hoverMenuPath;     // the sidebar place or Miller column item under the pointer in the last build, in frameArena
    u8 selectText[1024];      // select this name in the next listing of panel selectPanel, which Prog_SelectNext sets
    u32 selectLength;
    u64 selectPanel;
    b32 selectRename;         // and rename it, for items Lantern just created
    b32 inspectorSliding;     // the inspector being drawn slides open or shut, at widths it does not keep
    b32 inspectorBelow;       // the last frame put the inspector under its list, which Toggle Inspector Layout turns around
    u32 fitColumn;            // the active panel's column, by its place + 1, that the next build sizes to its values; UINT32_MAX all of them
    u64 listBytes, volumeBytes;  // what the usage columns of the list being built are shares of: its items' bytes and its drive's
    R_Rect tabListRect;       // the tab list's button in the last layout
    Arena sizeArena;          // what folders were measured to hold
    Prog_SizeMap sizes;
    // Saved layouts, kept in Layouts.conf: their names, and their texts, a window line before a session's.
    Arena layoutsArena;
    ArrayStr layoutNames, layoutTexts;
    // The Save Layout box while open, with the name typed into it.
    b32 layoutSaving;
    Prog_TextEdit layoutName;
    // What the layouts ask first, about the layout named layoutAskName.
    enum8(Prog_LayoutAsk) layoutAsk;
    u8 layoutAskName[256];
    u32 layoutAskLength;
    UI_Vec2 hotkeyMenuAt;     // where a menu its hotkey opens opens, under the title bar at its right
    f32 hotkeyMenuRight;      // and the right edge it lines up with
    UI_Vec2 tabMenuAt;        // and the tab menu, under the active panel's shown tab
    UI_Vec2 pathMenuAt;       // and the path menu, under the active panel's path bar
    // Select Typed Item: what was typed so far, and when its last character came; a pause starts it over.
    Prog_TextEdit typed;
    u64 typedTime;
    // The Types popup over the active panel's listing: what is typed in its box, its highlighted row, and the header of the Type column it
    // hangs under. The listing's types, with how many items have each and the first of them for its icon, are gathered in typesArena
    // for each listing it shows, typesListing.
    b32 typesOpen;
    Prog_TextEdit typesSearch;
    u32 typesHighlight;
    R_Rect typesAnchor;
    Arena typesArena;
    u64 typesListing;
    String *typeNames;
    u64 *typeCounts;
    u64 *typeFirsts;
    u32 typeCount;
    // The folder dropdown under a crumb of the path bar: the crumb's folder and the one the path goes on into from it, which its listing marks;
    // a box that finds in the listing once a job brings it, and the highlighted row, unlit until the keyboard moves it or the marked one is lit.
    b32 filesOpen;
    Arena filesArena;            // filesFolder and filesChild
    String filesFolder, filesChild;
    Arena filesListArena;        // the job's, which holds filesItems
    Prog_Entry *filesItems;
    u64 filesCount;
    b32 filesListed;
    P_Job *filesJob;
    Prog_TextEdit filesSearch;
    u32 filesHighlight;          // among the rows the search finds
    b32 filesLit;
    b32 filesReveal;             // the highlight scrolls into sight at the next build
    R_Rect filesAnchor;          // the open crumb, as the last build laid it out
    f32 filesWidest;             // the widest name of the listing, measured once it arrives
    UI_Vec2 filesMouse;          // where the pointer was at the last build
    // A tree's folder unfolding or folding up eases open or shut: the panel and when it began, the folder's place in the view and how many
    // rows came or go; until an unfolded one's listing comes, the folder and how many rows the view had. One folding up keeps the listing,
    // its rows easing shut in it, and is listed again once they have.
    u64 treeEasePanel, treeEaseStart, treeEaseRow, treeEaseRows, treeEaseBefore;
    b32 treeEaseOpening, treeEasePending, treeEaseFolding, treeEaseRelisted;
    u8 treeEaseName[1024];
    u32 treeEaseNameLength;
    // A list group's heading clicked eases its items open or shut: the panel, when it began and the group; one folding up keeps its items
    // in the view until they are shut, and asks once for the view without them.
    u64 groupEasePanel, groupEaseStart;
    u32 groupEaseIndex;
    b32 groupEaseFolding, groupEaseSettling;
    // A slow second click on the name of the list's one selected item renames it, once the double-click time passes without another press: the
    // row pressed while it was so, and the rename asked for, with the press that asked for it, its panel and the listing it was in.
    u64 listSlowRow;
    u64 listRenameAt, listRenamePress, listRenamePanel, listRenameListing, listRenameRow;
    // The panel zoomed to fill the panels' area (an id, 0 for none), the one shown zoomed while it grows or shrinks back, and its place in
    // the layout, which it grows from.
    u64 zoomedPanel, zoomShownPanel;
    R_Rect zoomFrom;
    // A split's panel sliding out as it closes (an id, 0 for none), since closingSince, removed once it is out.
    u64 closingPanel;
    u64 closingSince;
    // The recents, best first: the more often one is opened the higher it ranks, and among equals the later; one listed without being opened
    // drops a step each listing after its tenth, and every tenth open all the others do.
    Arena recentArena;
    ArrayStr recents;
    Prog_RecentRank *recentRanks; // one for each of the recents
    u32 recentOrdinal;        // the last one's, counting up across runs
    P_Job *recentsCheckJob;   // looking for recents that are gone, at most one at a time; a request meanwhile checks again after it
    b32 recentsCheckAgain;
    u64 recentsCheckTime;
    b32 requestPassing;       // the next Prog_RequestDirectory passes through its folder, as Up does
    // The folders whose view is kept, a line each of their zoom, sort, whether it is descending and their path, saved as FolderViews.conf.
    Arena folderViewArena;
    ArrayStr folderViews;
} Prog_BrowserState;

// What each tab has of its own of the folder it shows. The shown tab's is in Prog_State, and switching swaps it with the tab's slot, so that a
// tab keeps its listing, selection, filter, scroll and view.
typedef struct Prog_BrowserTab {
    Arena directoryArena;
    Prog_Directory directory;
    Arena historyArena;
    ArrayStr history;
    u64 historyAt;
    u64 focusedRow, anchorRow, selectedCount;
    b32 hasFocus, hasAnchor;
    b32 showHidden;
    enum8(Prog_Sort) sort;
    b32 descending;
    enum8(Prog_FolderSort) folderSort;
    u32 zoom;                 // up to Prog_ZoomMax
    Prog_ColumnSet columnSet; // the details columns; see Prog_PanelColumns
    // While a locked folder's view applies, the tab's own, which the next folder without one gets back.
    b32 ownView;
    Prog_ViewSettings ownSettings;
    // The filter keeps the rows it lets through in `view`, best match first and in listing order within a score; rows it hides are never
    // selected, so commands cannot act on them.
    Prog_TextEdit filter;
    b32 filterSwapped, filterSticky, expanded;
    b32 tree;
    Arena treeArena;
    ArrayStr treeOpen;
    Arena treeAllArena;
    ArrayStr treeAll;         // the folders the next listing unfolds with everything inside them, which it takes
    b32 treeNested;
    // The view runs group after group, as `groups` says, and the groups folded away, by their labels in groupsFolded, leave their items out of it.
    enum8(Prog_GroupBy) groupBy;
    Arena groupArena;
    ArrayStr groupsFolded;
    b32 hideFolders, hideFiles;
    Prog_TypeFilter types;
    Arena viewArena;
    u64 *view;
    u64 *viewAt;
    u64 viewCount;
    u64 viewFolders;
    Prog_ListGroup *groups;
    u32 groupCount;
    UI_Vec2 scroll;
    Prog_Trail trail;
} Prog_BrowserTab;

// The watches of a tree's unfolded folders, each a thread of its own, so only the first few are watched.
#define Prog_TreeWatchMax 16
typedef struct Prog_TreeWatches {
    P_DirectoryWatch v[Prog_TreeWatchMax];
    u32 count;
} Prog_TreeWatches;

// What each panel has of its own, besides its tabs. The current panel's is in Prog_State, and Prog_UsePanel swaps it with the panel's slot, so
// that every panel keeps its own listing, jobs, watch and layout.
typedef struct Prog_BrowserPanel {
    Arena errorArena;
    String error;             // the last failure
    b32 errorListing;
    P_Job *directoryJob;      // the listing on its way
    u64 generation;
    b32 loading;
    b32 revealFocus, centerFocus, resetScroll, restoreScroll;  // scroll changes the next build makes
    f32 revealHeight;         // the list's height a reveal was made in, which reveals again while it changes
    u64 pageRows;             // lines visible in the last layout, for Page Up and Down
    // The panel's Prog_MaxTabs tab slots, in tabArena from the first use; the shown one's slot holds nothing while it is shown.
    Arena tabArena;
    struct Prog_Tab *tabs;
    u32 tabCount, activeTab;
    // The list's last layout, in its coordinates (x from its left edge, y from the top of its content): items per line (1 in Details and List),
    // the step from one cell to the next, and the first cell's item box; and how tall a group's heading was.
    u64 gridColumns;
    UI_Vec2 gridPitch;
    R_Rect gridItem;
    f32 groupHeading;
    // The box selection; the key is the block the drag began on, kept after it so that its release is not a click.
    b32 marquee;
    UI_Key marqueeKey;
    UI_Vec2 marqueeAnchor;
    R_Rect marqueeBox;
    KeyMods marqueeAdds;
    b32 filtering;            // the filter box has the keyboard
    R_Rect filterRect;        // its last layout
    // Folder totals; each adopted listing gets a new id, and totals that arrive while a menu or drag holds the rows still sort and group later.
    u64 listing;
    P_Job *measureJob;
    b32 sortPending;
    // The shown folder's watch, and a change it saw that waits for the listing under way; and its tree's unfolded folders'.
    P_DirectoryWatch watch;
    b32 watchDirty;
    Prog_TreeWatches treeWatches;
    R_Rect focusedRowRect;    // last layout of the focused row, to place a keyboard-opened menu
    // Until then, select the one item a listing of this folder adds, and rename it with createdRenames.
    u64 renameCreatedUntil;
    b32 createdRenames;
    R_Rect rect;              // the panel's last layout, for moving between panels with the keyboard
    u64 listStarted, listTook;  // when the last listing was asked for and, once it arrived, how long it took
    f32 statusRight;          // how wide the status bar's counts, view and zoom were in the last layout, which the filter box leaves room for
    b32 listScrolls;          // its items ran past the bottom in the last layout
    Prog_ViewSettings inspectorView;  // how its inspector lists folders, kept while the inspector's panel is closed
    // Miller columns are on, and the folders they list, made in millerArena once they first show.
    b32 miller;
    Arena millerArena;
    Prog_MillerColumns *millerColumns;
    // A moved tab's selection, and its scroll, which its first listing here takes.
    Arena pickArena;
    ArrayStr pickNames;
    f32 pickScroll;
    b32 pickScrollSet;
    u64 pathFlashTime, itemsFlashTime;
    u32 columnDrag;
    UI_Key columnDragKey;
    f32 columnGrab;
    u32 columnDropAt;
    u64 columnSlideUntil;
} Prog_BrowserPanel;

// Listing.c
function void Prog_FindAudioRows(Prog_State *state);
function void Prog_BrowserSettle(Prog_State *state);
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
function void Prog_TypeInFilter(Prog_State *state, b32 on);
function void Prog_GatherTypes(Prog_State *state);
function String Prog_ShownFilter(const Prog_State *state, Arena *arena);
function b32 Prog_TypeShown(const Prog_TypeFilter *filter, String type);
function b32 Prog_ToggleType(Prog_TypeFilter *filter, String type);
function u32 Prog_TypeMatches(const Prog_State *state, u32 *out);
function b32 Prog_TypesInBox(Key key, KeyMods mods);

// Grouping.c
function u32 Prog_GroupAt(const Prog_State *state, u64 position);
function void Prog_GroupToggle(Prog_State *state, u32 index);
function Prog_GroupBy Prog_GroupingOf(Prog_CommandKind kind);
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
function void Prog_SelectNone(Prog_State *state);
function void Prog_FocusRow(Prog_State *state, u64 row);
function u64 Prog_SelectNames(Prog_State *state, const String *names, u64 count);
function u64 Prog_SelectedPaths(Prog_State *state, Arena *arena, String **paths);
function void Prog_TypeToSelect(Prog_State *state, rune codepoint, u64 order);

// Navigation.c
function b32 Prog_Distant(const Prog_State *state);
function void Prog_Reload(Prog_State *state);
function void Prog_ReloadSoon(Prog_State *state);
function void Prog_FollowShown(Prog_State *state, String path);
function void Prog_ShowHidden(Prog_State *state, b32 shown);
function void Prog_ShowError(Prog_State *state, String error);
function u64 Prog_ViewPosition(const Prog_State *state, u64 row);
function String Prog_UpPath(String path);
function String Prog_BackPath(const Prog_State *state);
function void Prog_GoBack(Prog_State *state);
function String Prog_TrailText(const Prog_State *state);
function String Prog_FocusedPath(const Prog_State *state, Arena *arena);
function b32 Prog_WentOn(const Prog_State *state, Arena *arena, String focusedAtStart);
function String Prog_PathServer(String path);
function void Prog__FollowTrail(Prog_State *state, String path);
function b32 Prog_SelectNext(Prog_State *state, String name);
function b32 Prog_RenameNext(Prog_State *state, String name);
function void Prog_PickNone(Prog_State *state);
function void Prog_PickNext(Prog_State *state, String name);
function void Prog_AwaitCreated(Prog_State *state, b32 creates, b32 rename);
function String Prog_ListedName(Arena *arena, const Prog_State *state, String folder, String leaf);
function void Prog_PassToDirectory(Prog_State *state, String path);

// Recents.c
function void Prog_CheckRecents(Prog_State *state);
function void Prog_RecentsSettle(Prog_State *state);
function String Prog_RecentsText(Arena *arena, const Prog_State *state);
function void Prog_SaveRecents(Prog_State *state);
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
function void Prog_StayOpen(Prog_State *state);
function void Prog_MoveTab(Prog_State *state, u32 from, u32 to);
// The tabs the palette's text finds, the Settings tab as Prog_SettingsIndex; `out` has room for one more than Prog_MaxTabs.
function u32 Prog_TabMatches(const Prog_State *state, u32 *out);
function String Prog_TabTraits(Prog_State *state, u32 index);
function void Prog_OpenPaths(Prog_State *state, String text);

// SettingsTab.c
function u32 Prog_SettingsSlot(const Prog_State *state);
function u32 Prog_SlotCount(const Prog_State *state);
function u32 Prog_TabInSlot(const Prog_State *state, u32 slot);
function u32 Prog_SlotOfTab(const Prog_State *state, u32 index);
function u32 Prog_ShownSlot(const Prog_State *state);
function void Prog_ShowSettings(Prog_State *state);
function void Prog_LeaveSettings(Prog_State *state);
function void Prog_GoBackFromSettings(Prog_State *state);
function void Prog_CloseSettingsTab(Prog_State *state);
function void Prog_ShowTab(Prog_State *state, u32 index);
function void Prog_MoveToSlot(Prog_State *state, u32 index, u32 slot);
function b32 Prog_OpenTabInSlot(Prog_State *state, String path, u32 slot, b32 activate);
function void Prog_DropSettings(Prog_State *state, Prog_TabDropTarget drop);
function void Prog_ShowFolder(Prog_State *state, String path);
function void Prog_SettleSettingsTab(Prog_State *state);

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
function void Prog_PlacePanel(Prog_State *state, R_Rect rect);
function void Prog_HoverItem(Prog_State *state, String path);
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
function void Prog_TypeName(Prog_State *state, String text);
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
function Prog_ItemLook Prog_ItemLookOf(UI_Key key, b32 selected, b32 hot, b32 focused);
function Prog_ItemLook Prog_DropLook(void);
function Prog_ItemLook Prog__EntryLook(const Prog_State *state, const Prog_Entry *entry, UI_Key key, b32 hot, b32 focused);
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
function void Prog_TabStrip(Prog_State *state, f32 width, b32 caption, f32 lead, b32 atRight, f32 corner, f32 scale, const Prog_Metrics *m);
function void Prog_TabGhost(Prog_State *state, f32 scale, const Prog_Metrics *m);

// TabSearch.c
function void Prog_TabSearch(Prog_State *state, const Prog_Metrics *m);

// Toolbar.c
function void Prog__TypesFunnel(Prog_State *state, f32 width, const Prog_Metrics *m);
function void Prog_MenuButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, f32 height, const Prog_Metrics *m);
function void Prog__ExpandButton(Prog_State *state, b32 on, const Prog_Metrics *m);
function void Prog_CopyFlash(u64 start, R_Color color, f32 amount, UI_Vec2 offset, UI_Size width, UI_Size height, f32 radius);
function void Prog_FlashCopied(Prog_State *state, b32 items);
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
function void Prog_StepZoom(Prog_State *state, b32 up);
function void Prog_ShowZoom(Prog_State *state);
function String Prog__ZoomName(u32 zoom);
function f32 Prog__ZoomIconSize(u32 zoom, f32 scale);
function void Prog_ZoomPopup(Prog_State *state, const Prog_Metrics *m);

// StatusBar.c
function b32 Prog_StatusBarShown(const Prog_State *state);
function void Prog_StatusBar(Prog_State *state, const Prog_Metrics *m);

// LayoutViews.c
function void Prog_LayoutsPicker(Prog_State *state, const Prog_Metrics *m);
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

// DropZones.c
function void Prog_DropZones(Prog_State *state, R_Rect panel, f32 top, const Prog_Metrics *m);

// BrowserInput.c
function void Prog_TabHover(Prog_State *state, const PlatformEvent *event);
function b32 Prog_TabDragInput(Prog_State *state, const PlatformEvent *event);
function b32 Prog_LayoutAskInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_LayoutNameInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_TypesInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_FilesPopupInput(Prog_State *state, const PlatformEvent *event, u64 order);
function void Prog_FilterPress(Prog_State *state, const PlatformEvent *event);
function b32 Prog_TypedInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_FilterInput(Prog_State *state, const PlatformEvent *event, u64 order);

// SplitView.c
function void Prog_BrowserFrameBegin(Prog_State *state);
function void Prog_PanelsView(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m);
function void Prog_TabDragView(Prog_State *state, f32 scale, const Prog_Metrics *m);

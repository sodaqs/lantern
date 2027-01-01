#pragma once

// The state: the window's fields, and those each panel and each tab has its own of, put together from what every feature keeps.

typedef struct Prog_JobInput {
    enum8(Prog_JobKind) kind;
    enum8(Prog_TransferOp) transferOp;
    u8 archiveLevel;  // how hard what goes into an archive is compressed, 0 to 9
    u8 videoCodec, videoQuality;  // what a video is compressed to
    u8 audioFormat;               // what audio is converted to, a Prog_AudioFormats index
    b32 downloadAudio;            // a download is the sound alone
    b32 downloadPlaylist;         // a video's address in a playlist downloads the whole playlist
    const atomic_uint *volume;    // what audio plays at, 0 to 100, read as it plays
    const atomic_bool *held;      // set while a video's sound waits for its first frame, decoded meanwhile
    Prog_VideoFrames *video;      // Video: what it decodes into, in its own arena
    const Prog_VideoTiles *tiles; // VideoTiles: which to read
    u64 panel;  // the panel that asked, whose results these are; 0 for work of the whole window
    String path;
    String copy;  // HexFind, HexPage, PdfPage: where `path`, a server's file, is on disk
    String focusedAtStart;  // a transfer's: the item focused as it started, by its path, which it selects what it made in place of only if still focused
    const P_ServerLogin *login;  // Mount: how to connect
    P_FileStamp stamp;           // ServerOpen, ServerSave: the server's file as it was when the copy was last the same
    enum8(Prog_ServerSave) saving;
    b8 unsent;                   // ServerOpen: the copy holds what is not on the server yet
    b8 begun;                    // ServerSave: an upload that failed may have left half a file there
    b8 whole;                    // Preview: a server's file is brought down whatever its size
    u64 generation;
    enum8(Prog_Sort) sort;
    b32 descending;
    enum8(Prog_FolderSort) folderSort;
    b32 showHidden;
    b32 showSystem;
    b32 miller;            // FilesList: for a Miller column of `panel`, rather than the folder dropdown
    b32 explorer;          // Open: the folder `path` in the system's file manager
    b32 pinned;            // Places: the folders pinned to Explorer's Quick access are read too
    b32 clouds;            // Places: the cloud drives' folders are read too
    b32 opening;           // Places: for the window's first frame, with the last run's devices, as naming them is slow; they are listed right after
    u64 devicesHash;       // Places: of the devices' lines in the file `name` as last read or written, which is written again once they change
    b32 expanded;
    b32 tree;               // a tree: the folders `treeOpen` names, by their paths from `path`, are listed too
    String *treeOpen;
    u64 treeOpenCount;
    String *treeAll;        // and of those, the ones whose subfolders are all unfolded too
    u64 treeAllCount;
    Prog_Partial *partial;  // an expanded listing's rows found so far, handed over while its walk goes on
    b32 addHistory;
    u64 historyAt;
    ArrayStr drivesSeen;  // This PC's: the drives' paths in the order they first came, which it lists them in
    String driveRoot;  // the root of the drive `path` is on, which a gone folder is not left for; empty for the system's root
    b32 passing;  // gone to by Up or a crumb, passing through the folder rather than opening it, which the recents do not count
    // The names of the recents inside `path`, which are marked, and sorted first with sortRecents.
    String *recentNames;
    u32 recentCount;
    b32 sortRecents;
    // Rename `name` to `newName` inside `path`, which is `prefix` below the shown folder; WarmMenu uses `path` and `name`.
    String name;
    String newName;
    String prefix;
    // Measure the folders `names` inside `path`: the entries `rows` of listing `listing`. Shares asks the servers `paths` for theirs but the
    // shares `names`, rowCount of them, which network drives stand for.
    String *names;
    u64 *rows;
    u64 rowCount;
    u64 listing;
    // Transfer copies or moves `paths` into `path`, Trash trashes them, Delete deletes them for good, and Create makes `name` inside `path`, a folder when `folder` is set.
    // Save writes `name` to the file `path`.
    String *paths;
    u64 pathCount;
    u64 *sizes;            // TorrentProgress: each of `paths`' size
    u64 offset;            // HexPage: where its page starts in the file; PdfPage: the page; TextWindow: where it starts
    u64 line;              // TextWindow: the number of the line at `offset`, and what it starts inside of
    u8 open;
    b32 hex;               // Preview: the file's bytes, whatever it holds
    b32 again;             // Preview: the item shown already, which changed; the view stays where it is
    b32 draft;             // Preview: only a rough copy of a large picture, all of which is asked for once this is there
    u64 size;              // Preview: the file's size; PdfPage: the width to draw it at
    b32 inTab;             // Reveal: shown in a new tab
    b32 move;
    b32 folder;
    b32 archive;           // Preview: an archive the inspector's panel lists, which the job counts
    b32 confirm;           // EmptyTrash and Delete: the system asks first
    u64 indexBase;         // Index: how many entries the index had, which the first of those found follows
    P_Progress *progress;  // Transfer: its slot's, or NULL without one
    String cache;          // Transfer: a torrent's, the cache folder, where how far it is is kept; Tidy: that folder
    Prog_Undo undo;        // Undo: the step it reverses
    b32 redo;              // Undo: the step came from the redo stack
    // Index lists `paths`, the index entries `entries`, keeps at most `room` of what it finds and adds that to the file `name` when there is one,
    // emptied first with `paths` as its roots when `restart` is set. IndexLoad reads the index file `name`; IndexFinish moves `path` over `name`.
    u32 *entries;
    u64 room;
    b32 restart;
    // Measure: each of `names`' totals so far.
    Prog_TreeTotals *trees;
    // Directory: what it has found so far, which the status bar shows while it walks a big tree; the totals count hidden items too.
    atomic_uint_fast64_t foundFolders, foundFiles, shownFolders, shownFiles;
    // Usage: what the scan has found so far.
    Prog_UsageProgress usage;
    // Icons
    Prog_IconRequest *icons;
    u64 iconCount;
    i32 iconSize;
    f32 iconScale;
} Prog_JobInput;

// The Prog_State fields each tab has its own of.
// The shown tab's live in Prog_State; switching swaps them with the tab's slot, so a tab keeps its listing, selection, filter, scroll and view:
// zoom, up to Prog_ZoomMax, the details columns (columnSet, see Prog_PanelColumns), and while a locked folder's view applies, the tab's own
// (ownView, ownSettings), which the next folder without one gets back.
// The filter keeps the rows it lets through in `view`, best match first and in listing order within a score; rows it hides are never selected, so commands cannot act on them.
// With groupBy the view runs group after group, as `groups` says, and the groups folded away, by their labels in groupsFolded, leave their items out of it.
// treeAll names the folders the next listing unfolds with everything inside them, which it takes.
#define Prog_TabFields(X) \
    X(Arena, directoryArena) X(Prog_Directory, directory) X(Arena, historyArena) X(ArrayStr, history) X(u64, historyAt) \
    X(u64, focusedRow) X(u64, anchorRow) X(u64, selectedCount) X(b32, hasFocus) X(b32, hasAnchor) \
    X(b32, showHidden) X(enum8(Prog_Sort), sort) X(b32, descending) X(enum8(Prog_FolderSort), folderSort) X(u32, zoom) X(Prog_ColumnSet, columnSet) \
    X(b32, ownView) X(Prog_ViewSettings, ownSettings) \
    X(Prog_TextEdit, filter) X(b32, filterSwapped) X(b32, filterSticky) X(b32, expanded) X(b32, tree) X(Arena, treeArena) X(ArrayStr, treeOpen) X(Arena, treeAllArena) X(ArrayStr, treeAll) X(b32, treeNested) X(enum8(Prog_GroupBy), groupBy) X(Arena, groupArena) X(ArrayStr, groupsFolded) X(b32, hideFolders) X(b32, hideFiles) X(Prog_TypeFilter, types) \
    X(Arena, viewArena) X(u64 *, view) X(u64 *, viewAt) X(u64, viewCount) X(u64, viewFolders) X(Prog_ListGroup *, groups) X(u32, groupCount) X(UI_Vec2, scroll) X(Prog_Trail, trail) \
    Prog_PreviewFields(X)

#define Prog__TabField(type, name) type name;
typedef struct Prog_Tab {
    u64 id;  // keys the tab's blocks, so a drag follows it across slots
    Prog_TabFields(Prog__TabField)
} Prog_Tab;
#undef Prog__TabField

// ponytail: fixed tab count; grow the array if 32 tabs per panel falls short.
#define Prog_MaxTabs 32

// The watches of a tree's unfolded folders, each a thread of its own, so only the first few are watched.
#define Prog_TreeWatchMax 16
typedef struct Prog_TreeWatches {
    P_DirectoryWatch v[Prog_TreeWatchMax];
    u32 count;
} Prog_TreeWatches;

// The Prog_State fields each panel has its own of, besides its tabs' (Prog_TabFields).
// The current panel's live in Prog_State; Prog__UsePanel swaps them with the panel's slot, so every panel keeps its own listing, jobs, watch and layout.
//   error: the last failure, in errorArena; directoryJob, generation, loading: the listing on its way
//   revealFocus, centerFocus, resetScroll, restoreScroll: scroll changes the next build makes; revealHeight: the list's height a reveal was made in, which
//   reveals again while it changes; pageRows: lines visible in the last layout, for Page Up/Down
//   tabs, tabCount, activeTab: the panel's Prog_MaxTabs tab slots, in tabArena from the first use; the shown one's slot holds nothing while it is shown
//   gridColumns, gridPitch, gridItem: the list's last layout, in its coordinates (x from its left edge, y from the top of its content):
//     items per line (1 in Details and List), the step from one cell to the next, and the first cell's item box; groupHeading: how tall a group's heading was
//   marquee, marqueeKey, marqueeAnchor, marqueeBox, marqueeAdds: the box selection; the key is the block the drag began on, kept after it so that its release is not a click
//   filtering: the filter box has the keyboard; filterRect: its last layout
//   listing, measureJob, sortPending: folder totals; each adopted listing gets a new id, and totals that arrive while a menu or drag holds the rows still sort and group later
//   watch, watchDirty: the shown folder's watch, and a change it saw that waits for the listing under way; treeWatches: its tree's unfolded folders'
//   focusedRowRect: last layout of the focused row, to place a keyboard-opened menu
//   renameCreatedUntil: until then, select the one item a listing of this folder adds, and rename it with createdRenames
//   panelRect: the panel's last layout, for moving between panels with the keyboard
//   listStarted, listTook: when the last listing was asked for and, once it arrived, how long it took
//   statusRight: how wide the status bar's counts, view and zoom were in the last layout, which the filter box leaves room for
//   listScrolls: its items ran past the bottom in the last layout
//   inspectorView: how its inspector lists folders, kept while the inspector's panel is closed
//   miller, millerColumns: Miller columns are on, and the folders they list, made in millerArena once they first show
//   pickNames, pickScroll: a moved tab's selection, in pickArena, and its scroll, which its first listing here takes
#define Prog_PanelFields(X) \
    X(Arena, errorArena) X(String, error) X(b32, errorListing) X(P_Job *, directoryJob) X(u64, generation) X(b32, loading) \
    X(b32, revealFocus) X(b32, centerFocus) X(b32, resetScroll) X(b32, restoreScroll) X(f32, revealHeight) X(u64, pageRows) \
    X(Arena, tabArena) X(Prog_Tab *, tabs) X(u32, tabCount) X(u32, activeTab) \
    X(u64, gridColumns) X(UI_Vec2, gridPitch) X(R_Rect, gridItem) X(f32, groupHeading) \
    X(b32, marquee) X(UI_Key, marqueeKey) X(UI_Vec2, marqueeAnchor) X(R_Rect, marqueeBox) X(KeyMods, marqueeAdds) \
    X(b32, filtering) X(R_Rect, filterRect) X(u64, listing) X(P_Job *, measureJob) X(b32, sortPending) \
    X(P_DirectoryWatch, watch) X(b32, watchDirty) X(Prog_TreeWatches, treeWatches) X(R_Rect, focusedRowRect) X(u64, renameCreatedUntil) X(b32, createdRenames) X(R_Rect, panelRect)     X(u64, listStarted) X(u64, listTook) \
    X(f32, statusRight) X(b32, listScrolls) \
    X(Prog_ViewSettings, inspectorView) \
    X(Arena, gitArena) X(Prog_GitStatus, git) X(P_Job *, gitJob) X(b32, gitAgain) X(u64, gitTime) \
    X(P_DirectoryWatch, gitWatch) X(P_DirectoryWatch, gitDirWatch) X(u64, gitWatched) X(b32, gitDirty) \
    X(Arena, repoArena) X(Prog_Repos, repos) X(String, reposPath) X(P_Job *, reposJob) X(u64, reposNext) X(u64, reposFetchNext) X(u64, reposTime) \
    X(b32, miller) X(Arena, millerArena) X(Prog_MillerColumns *, millerColumns) \
    X(Arena, pickArena) X(ArrayStr, pickNames) X(f32, pickScroll) X(b32, pickScrollSet) \
    X(u64, pathFlashTime) X(u64, itemsFlashTime) X(u32, columnDrag) X(UI_Key, columnDragKey) X(f32, columnGrab) X(u32, columnDropAt) X(u64, columnSlideUntil)

#define Prog__PanelField(type, name) type name;
typedef struct Prog_Panel {
    u64 id;  // 0 for a free slot; keys the panel's blocks and tags its commands and jobs
    u64 splitMicroseconds;  // when a split made it, which it zooms in from; 0 for the panels the window starts with
    u64 focusMicroseconds;  // when it last became or stopped being the active panel, which its status bar slides and its dimming fades from; 0 while settled
    // The panel whose inspector lists a folder in this one, which no split holds; 0 for the layout's panels.
    u64 inspectorOf;
    R_Rect inspectorRect;  // its inspector's in the last layout; empty while it is hidden
    R_Rect listRect;       // its list's in the last layout, where a split's preview shows; empty while it shows none
    f32 listHeader;        // the height of the column titles over its list, which the preview covers too; 0 without them
    f32 convertShown, convertFrom;  // its inspector's convert line's height in the last frame, and where it was as it last began to open or shut
    b8 convertOpen;                 // whether that line is opening, rather than shutting
    b8 wasActive, drawn;
    Prog_TabFields(Prog__PanelField)
    Prog_PanelFields(Prog__PanelField)
} Prog_Panel;
#undef Prog__PanelField

// ponytail: fixed panel count; 8 side by side are already narrow.
#define Prog_MaxPanels 8

typedef struct Prog_State {
    Arena frameArena;
    Arena jobsArena;
    UI_Context ui;
    P_JobQueue jobs;
    // Thumbnails, which thumbnailers can take seconds a file to make, have workers of their own, so that listings, file operations and icons
    // never wait behind them.
    Arena thumbnailJobsArena;
    P_JobQueue thumbnailJobs;
    // File operations, undoing them, and walks of folders and drives can take minutes too, so they have workers of their own, away from the
    // listings, icons and previews of `jobs`: one for each transfer slot, and four for the rest.
    Arena longJobsArena;
    P_JobQueue longJobs;
    // The programs run for minutes or hours, the audio player, downloads, video compression and git's fetches and pulls, have workers of their own too:
    // one for each transfer slot, two players, as one stopped may still be ending, and a fetch and a pull of two repositories.
    Arena toolJobsArena;
    P_JobQueue toolJobs;
    // Audio files' tags are written on a worker of their own, one save at a time in the order they were made, so that each reads what the
    // one before wrote and the last one typed is the one kept.
    Arena tagJobsArena;
    P_JobQueue tagJobs;
    Prog_Command *commandFirst;
    Prog_Command *commandLast;
    // The current panel's fields; see Prog_TabFields and Prog_PanelFields.
#define Prog__StateField(type, name) type name;
    Prog_TabFields(Prog__StateField)
    Prog_PanelFields(Prog__StateField)
#undef Prog__StateField
    u64 nextTabId;
    // Panels. The current one's slot holds nothing while it is current; the active one has the keyboard and is current between frames.
    Prog_Panel panels[Prog_MaxPanels];
    u32 panelCount;
    u32 currentPanel;
    u32 activePanel;
    u64 nextPanelId;
    Prog_Split splits[Prog_MaxSplits];
    u64 hoverPanel;           // the panel of the row under the pointer, and the panel under the pointer, in the last build
    u64 pointerPanel;
    UI_Vec2 focusMouse;       // where the pointer was in the last build, whose moves hand the panel under it the keyboard
    // A dragged tab, whose block is `tabDragKey`; the build finds `tabDrop`, where it would go, and the release drops it there.
    b32 tabDrag;
    b32 tabDragCancelled;  // Escape ended the drag; the held tab does not start another until it is let go
    UI_Key tabDragKey;
    Prog_TabDropTarget tabDrop;
    Prog_TabDropTarget tabDropped;  // the drop that TabDrop carries out
    Arena closedArena;        // paths of closed tabs, for Reopen Closed Tab
    ArrayStr closedTabs;
    b8 closedLastTab;  // the window closes with its last tab, which the session saves as a new tab, as the settings open one
    // File icons, keyed by P_FileIconKey.
    // The map and keys live in iconArena; atlas pages survive resets and are reused.
    Arena iconArena;
    Prog_IconMap icons;
    Prog_ArrayIconRequest iconRequests;  // queued while building UI, submitted by Prog_ProcessCommands
    // Thumbnails the system's cache did not have, waiting for a thumbnail job, and how many of those run, on any disk and on spinning ones.
    Arena thumbnailWaitArena;
    Prog_ArrayIconRequest thumbnailWaiting;
    u32 thumbnailsMaking, thumbnailsMakingSlow;
    // Files the lists showed at the icon size whose thumbnails are made for the system's cache while no other thumbnail waits, the last shown
    // first, and the ones asked for this run.
    Arena warmArena;
    Prog_ArrayIconRequest thumbnailWarming;
    Prog_PathSet warmed;
    i32 iconSize;
    f32 iconScale;                       // the display scale iconSize was reached at
    // A fixed page count (8192 icons at 16 px); once it is full, a new icon takes the cell of the one drawn longest ago.
    Prog_IconAtlas iconAtlas;
    // Thumbnails for the icon views, keyed by P_FileThumbnailKey, loaded at the tier of sizes at or above what the zoom draws and scaled down to it, so that most zoom steps load nothing.
    // Each tier in use has a slot of its own, so that panels zoomed apart keep theirs; a new tier takes the slot drawn from longest ago, and until its thumbnails come another slot's are drawn.
    // A full atlas gives a new thumbnail the cell of the one drawn longest ago, and drops its slot's thumbnails only when every one was drawn in the last frame.
    Prog_ThumbnailSlot thumbnailSlots[Prog_ThumbnailSlots];
    // The long lines of text last drawn. Every text taken by an inspector counts textVersion up, as its memory may be where another's was.
    Prog_LongLine longLines[Prog_LongLines];
    u32 textVersion;
    // The picture's pixel last read out under the pointer: of which texture, as which preview filled it, where and what.
    struct { u64 texture, filled; i32 x, y; u32 color; } pixelRead;
    // The tiers whose slots were taken while they showed, which borrow the nearest while every slot is drawn, and the frame each was last asked for in; one not asked for since the frame before is forgotten.
    i32 thumbnailDisplaced[Prog_MaxPanels];
    u64 thumbnailDisplacedAt[Prog_MaxPanels];
    // The tab list's folder pictures, at their one size.
    Arena folderPictureArena;
    Prog_IconMap folderPictures;
    Prog_IconAtlas folderPictureAtlas;
    // The busy spinner's frames in the icon atlas; its eight rays repeat every eighth of a turn, so the frames cover that much.
    Prog_Icon spinner[Prog_SpinnerFrames];
    i32 spinnerSize;          // iconSize the frames were drawn at; 0 before they are
    // Context menu. Items and rows live in menuArena until the menu closes.
    Arena menuArena;
    P_ContextMenu menu;
    b32 menuOpen;
    UI_Vec2 menuAt;
    u64 *menuRows;            // directory entries the menu acts on
    u64 menuRowCount;
    String menuTarget;        // the folder a sidebar item's menu acts on instead, in menuArena
    b8 menuMiller;            // and it is a Miller column's item, whose Rename goes to its folder to rename it there
    u32 menuSidebar;          // or one more than the sidebar group of the item, menuSidebarIndex, whose Rename edits its row
    u64 menuSidebarIndex;
    u32 menuPath[8];          // the open submenu item at each level
    R_Rect menuRects[9];      // each open level's panel in the last build, empty past the last one
    b32 menuApart[9];         // each submenu that could not sit against its opener's panel in the last build, whose opener is then lit
    u32 menuSquare[9];        // each level's corners that the submenu joined to it squared off in the last build, as R_Shape flags
    b32 menuInline;           // submenus open inside their menu, under their item, rather than beside it
    b32 menuQuickActions;     // the menu of selected items starts with a row of buttons for cutting, copying, renaming and deleting them
    b32 menuQuick;            // the open menu shows that row
    // The quick actions the row shows, in its order, as Prog_QuickAction values; the rest are hidden. menus.quick.order keeps them.
    u8 quickOrder[Prog_QuickAction_Count];
    u8 quickCount;
    u32 quickDrag;            // with the menu editor open, the shown quick action dragged by its dots, plus one; 0 for none
    b32 noTooltips;           // no tips under the pointer's resting place
    u32 menuExpanded[32];     // with menuInline, the items whose submenus are open, in the order they were opened
    u32 menuExpandedCount;
    f32 menuTop;              // with menuInline, where the menu opened, which it keeps as it grows; set for menuSerial + 1 in menuTopSerial
    u32 menuTopSerial;
    u32 menuSerial;           // counts the menus opened, which keys their rows' scrolling afresh
    b32 menuReveal;           // the keyboard moved the highlight, which the list scrolls to
    // The system menu commands pinned to the top of every system menu, by label, saved as MenuPins.conf; menuBase is the open menu's items
    // before they were put in that order.
    Arena menuPinArena;
    ArrayStr menuPins;
    // What the menu editor did to the system menus' top level, by the items' labels: those hidden (MenuHidden.conf), and the order the editor
    // left them in (MenuOrder.conf), which they keep in the places they take between the items it never saw.
    Arena menuHiddenArena;
    ArrayStr menuHidden;
    Arena menuOrderArena;
    ArrayStr menuOrder;
    // The menu editor, open in the place of the menu it was opened from (menuEditAt): that menu's top level by label, in the order shown and
    // the system's own, whether each opens a submenu, and the row being dragged, plus one.
    b32 menuEditing;
    R_Rect menuEditAt;
    Arena menuEditArena;
    ArrayStr menuEditLabels;
    ArrayStr menuEditSystem;
    P_Image *menuEditIcons;  // the icon of each of menuEditSystem's items, as the menu had it
    b8 *menuEditSubs;
    u32 menuEditDrag;
    // The palette's Quick group: the starred commands by name, in the order they were starred.
    Arena quickArena;
    ArrayStr quickCommands;
    P_ContextMenu menuBase;
    UI_Vec2 menuPointer;      // where the pointer was in the last build, as only its moving decides the highlight
    b32 menuPointerMoved;
    String menuMoved;         // the label of the item last pinned or unpinned, in menuArena, which slides to its place lit
    u32 menuDepth;            // open submenu levels below the top one
    u32 menuHighlight;        // item index, or UINT32_MAX for none
    Prog_MenuCommand *menuCommands;  // per item of Lantern's own menus; NULL for the system's
    UI_Key menuHot;           // hot block when the menu was last built
    Prog_TextEdit menuSearch; // typed into a system menu, which then shows only its top items holding it
    enum16(Prog_CommandKind) menuOpener;  // the button whose menu is open, which stays lit; None for other menus
    // The button under the pointer this frame, whose tip shows once the pointer rests on it.
    UI_Key tooltipKey;
    b32 tooltipAbove;         // it is a button's inside a menu or the palette, whose tips show over them
    R_Rect tooltipRect;
    enum16(Prog_CommandKind) tooltipKind;
    String tooltipLabel;      // the command's label when empty
    // A sidebar item's tip: its folder, inspected by tipJob into tipArena.
    String tipPath;
    Arena tipArena;
    P_Job *tipJob;
    b32 tipKnown;
    Prog_Inspected tip;
    String tooltipDetail;     // a line over the command, such as the folder a history button goes to
    b32 tooltipDescribes;     // that line says what the button does, and the command's hotkeys stay
    String tooltipChip;       // a key that does the same, in a chip after a tip's last line of words
    String tooltipPath;       // a sidebar folder, whose tip shows what it holds instead
    f32 menuRight;            // when nonzero, the right edge the top level lines up with
    // A menu opened at the pointer or at a row turns to open up from it, or left of it, where it has no room below or to the right, as the
    // system's do, its bottom then at menuAbove: the pointer, or the top of the row.
    b32 menuFlips;
    f32 menuAbove;
    // Drag and drop.
    // The system's drag loop is modal, so a drag is requested during a frame and run between frames by Prog_DragSelection.
    b32 dragRequested;
    // The system's window move loop is modal too, and runs between frames for the same reason.
    b32 moveRequested;
    b32 dragging;
    f32 listWash;             // how far the list being built is washed toward the selection color, as under a drag into its folder
    // The paths of what Lantern's own drag carries, in draggedArena, which cannot be dropped into themselves wherever the drag goes.
    Arena draggedArena;
    String *draggedPaths;
    u64 draggedCount;
    u64 hoverRow;             // row under the pointer in the last build
    u64 gridMoveTime;         // when the grid's layout last changed, which its items glide from for a moment
    u32 iconsPending;         // file icons and cached thumbnails this build drew without, still loading; the first frame waits for them
    f32 zoomWheel;            // wheel travel with Ctrl held that has not made a whole step yet
    f32 sizeWheel;            // the same with Alt held, for the font size and spacing
    // The views on a slider over the active panel's view button: shown while the pointer is over the button or the popup, and for a moment
    // after each Ctrl+wheel step.
    u64 zoomWheelTime;        // when Ctrl+wheel last zoomed the list, in microseconds
    b32 zoomShown;
    R_Rect zoomAnchor;        // the active panel's view button in the last layout
    R_Rect zoomBox;           // the popup in the last layout
    b32 hasHoverRow;
    u64 hoverSpacePanel;      // the panel whose list's empty space is under the pointer in the last build, 0 for none
    String hoverMenuPath;     // the sidebar place or Miller column item under the pointer in the last build, in frameArena
    // Inline rename of the entry named renameFrom.
    b32 renaming;
    u8 renameFrom[1024];
    u32 renameFromLength;
    Prog_TextEdit rename;
    R_Rect renameRect;        // last layout of the edit box
    u8 selectText[1024];      // select this name in the next listing of panel `selectPanel`, which Prog_SelectNext sets
    u32 selectLength;
    u64 selectPanel;
    b32 selectRename;         // and rename it, for items Lantern just created
    // The command palette, which takes the keyboard while open; the highlight indexes Prog_PaletteMatches.
    b32 paletteOpen;
    b32 paletteShown;         // it was open last frame, so that a close starts its fade
    u64 paletteClosedAt;      // when it closed, while it fades out
    f32 paletteFade;          // its opacity as it fades out, 1 while open
    Prog_TextEdit palette;
    u32 paletteHighlight;     // UINT32_MAX for none, which Go To starts with from Edit Path
    u32 paletteScroll;        // the first command row shown
    b32 paletteKeyed;         // a key was pressed since Options opened, which shows its highlight only from then on
    // Go To open in a window of its own rather than as the palette over this one, which the app draws; it shares the palette's text and
    // highlight, as only one of them is open. `gotoOutside` says another program was in front, `gotoInside` is the option turned off.
    b32 gotoApart, gotoOutside, gotoInside;
    // The global keys held, by a hash of them, and those another program has, a bit each by their place among Go To From Any Program's hotkeys.
    u64 globalKeys;
    u32 globalKeysTaken;
    u16 hotToolbarCommand;    // the command of the toolbar button under the pointer, which a press during a rename leaves to its click
    String permissionsPath;   // the item whose permissions the inspector shows this frame, which its letters change
    String crashReport;       // the crash report the last start found, in settingsArena, which Report on GitHub offers
    // A release newer than this build, in updateArena, as GitHub gave it at most a day ago, which Update.conf in the cache folder keeps
    // between runs with when it was asked (updateChecked) and the version offered last (updateShown). updateJob asks again or, with
    // updateInstalling, downloads it and puts it in place of updateExecutable, which starts again once updateReady and no copies are under way.
    Arena updateArena;
    Prog_LatestRelease update;
    String updateShown;
    String updateExecutable;
    i64 updateChecked;
    P_Job *updateJob;
    b32 updateInstalling;
    b32 updateManual;         // Check For Updates asked, which says so when there is nothing newer
    b32 updateReady;
    b32 checkUpdates;         // updates.check
    u64 wakeAt;               // when the frame wants another without input, for what shows only after a while; 0 for no such time
    u8 optionHovered;         // the Settings screen's option under the pointer, plus one
    b32 paletteWheeled;       // the wheel scrolled the list last, which keeps its place rather than following the highlight until a key is pressed
    f32 paletteWheelRows;     // the wheel's turn not yet a whole row, as a fine wheel or a touchpad gives it in small steps
    f32 scrollGrab;           // how far down the thumb of the palette's or Go To's scroll bar the pointer took it
    u16 paletteFolded;        // bits by Prog_CommandGroup, the groups shown closed; all open at first
    // The palette's group easing open or shut, as a list's group does, since when; its rows stay listed while it shuts.
    u64 paletteEaseStart;
    u8 paletteEaseGroup;
    b32 paletteEaseFolding;
    b32 paletteCompact;       // its rows are only the commands' names, without their descriptions
    b32 inspectorSliding;     // the inspector being drawn slides open or shut, at widths it does not keep
    u32 fitColumn;            // the active panel's column, by its place + 1, that the next build sizes to its values; UINT32_MAX all of them
    u64 listBytes, volumeBytes;  // what the usage columns of the list being built are shares of: its items' bytes and its drive's
    // What Settings.conf last set the inspector's text size and layout to: they apply when the file changes them, and the inspector's own controls change them meanwhile.
    u32 settingInspectorFontSize;
    u8 settingInspectorLayout;  // its value + 1, 0 before any
    u8 scheme;                  // the settings' Theme, by its place among the built-in schemes and then the custom ones
    u8 lightScheme;             // the one the system's light mode brings, as `scheme`
    Prog_FontName schemeName, lightSchemeName;  // their names
    Prog_FontName darkSchemeName;               // theme.dark's, the one the system's dark mode brings while following it
    // Custom color schemes, a "<name>.scheme" file each in the settings folder: their names and their colors as "Group = #rrggbb" lines.
    Arena schemesArena;
    ArrayStr schemeNames, schemeTexts;
    u32 schemeGroups[Prog_ColorGroupCount];      // the shown scheme's colors as 0xRRGGBB, by Prog_Option_ColorClear's order
    b32 colorsExpanded;         // the Settings screen shows the custom theme's colors
    // The schemes' dropdown under a scheme option while open: that option + 1, and its highlighted row.
    u8 schemesOpen;
    u32 schemesHighlight;
    u64 settingsHash;           // Settings.conf and the scheme files as last applied
    // Whether ffmpeg and Aria2 Next are on the PATH, looked for once a run in a job, as the first that needs one asks.
    b8 programsAsked, hasFfmpeg, hasAria2Next;
    // The settings lines set this run without a config folder, which stand in for Settings.conf.
    Arena runSettingsArena;
    String runSettings;
    // The color picker while open: the option of the color it changes, and that color as hue, saturation and brightness from 0 to 1.
    b32 colorPicking;
    enum8(Prog_Option) colorOption;
    f32 pickerHue, pickerSaturation, pickerBrightness;
    u32 pickerOriginal;           // the color as it opened, which Cancel puts back
    UI_Vec2 pickerAt;             // where the pointer was then, the picker's top left
    u8 pickerField;               // the number box being typed in, 1 to 7 for H, S, B, R, G, B and the hex, or 0
    Prog_TextEdit pickerEdit;
    R_TextureHandle pickerSquare, pickerStrip;  // the saturations and brightnesses of pickerSquareHue, and the hues
    f32 pickerSquareHue;
    u8 hexOption;                 // the color group whose hex box is being typed in, or 0
    // The tag of the inspector's audio file being typed in, plus one, or 0, the file's path, and the value it had.
    u8 tagField;
    R_Rect tagFieldRect;  // where it was in the last build, which a press inside leaves it typing
    u8 tagPath[1024];
    u32 tagPathLength;
    Prog_TextEdit tagEdit, tagBefore;
    // The audio file whose cover a drag is over in the last build, which a drop there replaces, and the one the drop goes to as this frame
    // takes it.
    u8 detailCopy[8192];    // the value clicked in the inspector's details, for InspectorCopyDetail to put on the clipboard, a long path's too
    u32 detailCopyLength;
    u8 coverDropShown[1024], coverDrop[1024];
    u32 coverDropShownLength, coverDropLength;
    Prog_TextEdit hexEdit;
    u8 sliderOption;              // the option whose slider is being typed in, plus one, or 0
    b32 sliderInvalid;            // what was typed there does not read as a number
    b32 sliderDragged;            // the slider pressed has been dragged, so letting go sets it rather than starting to type
    Prog_TextEdit sliderEdit;
    b32 systemScheme;           // the system's light or dark choice picks the light scheme or that one
    b32 systemDark;             // the system's choice, as the settings last read it
    // How the lists look: the space between their items and how much inactive panels show, as offsets from the default 4 and 60 so that
    // {0} has them, square corners and every other row tinted.
    i32 spacingShift;
    u8 borderSize;            // the outlines' thickness, a Prog_OptionBorders index: 1 to 3 pixels in halves
    i32 inactiveShift;
    b32 squareCorners;
    b32 alternatingRows;
    // How the pointer works the lists; those on by default are kept the other way round, so that {0} has them.
    b32 actOnRelease;
    b32 singleClick, singleClickFoldersOnly;
    b32 hoverToSelect;
    b32 clickToFocus;         // a panel takes the keyboard on a click only, not under a moving pointer
    b32 underlineAlways;      // in single-click mode, every name is underlined, not only the pointed one
    b32 doubleClickToParent;
    b32 noClickRename;        // a slow second click on a name does not rename it
    b32 noOverscroll;
    b32 reverseScroll;
    // What the lists show: names without their extensions, and the system's own files; settingHidden is what Settings.conf last set the
    // hidden items to, + 1, which the shown tab then takes.
    b32 hideExtensions;
    b32 showSystem;
    u8 settingHidden;
    // The breadcrumbs: from the drive rather than from the first known folder, and without the trail of visited folders.
    b32 fullPaths;
    b32 noTrail;
    // Which folders get their files' thumbnails, and which have their subfolders measured, by the kind of drive they are on.
    enum8(Prog_Thumbnails) thumbnailMode;
    // While several items are selected, the rows show boxes that check them in place of their icons.
    b32 showCheckboxes;
    b32 noTrashConfirm;       // emptying the Recycle Bin or the Trash does not ask first
    // git.fetch: the shown folder's repository is fetched from its remote now and then, which keeps the commits to pull counted.
    // The last ones fetched, by the hash of their folder, and when, so that each is fetched at most every few minutes.
    b32 gitFetch;
    b32 mcp;         // the settings' mcp: agents reach the window through `lantern --mcp`, on the control channel
    b32 mcpWanted;   // and whether the channel listens, as it was asked to
    u64 mcpRetryAt;  // when a listen that failed, as another window held the channel, is tried again
    // ponytail: the last 1024 repositories only, the Git columns' included; one pushed out of them is fetched again on its next visit.
    struct { u64 hash, time; } gitFetched[1024];
    b32 gitFetchWas;  // git.fetch as the last completions saw it, so that turning it on starts the Git columns' fetches
    P_Job *gitFetchJob;
    u64 gitFetchHash;         // the hash of the folder of the repository being fetched
    P_Job *gitPullJob;
    u64 gitPullHash;          // and of the one being pulled
    b32 separateInstances;    // each run of the program opens a window of its own, rather than a tab in the one already open
    b32 separateWindow;       // started as a window of its own beside that one
    b32 leavesSession;        // the Setup window for uninstalling, which saves no session on exit
    b32 tabDropOther;         // a dragged tab is over another of the program's windows, which letting go hands it to
    UI_Block *tabGhost;       // the dragged tab, while the pointer is outside the window, for the frame to draw on its own and show at it
    UI_Vec2 tabGhostHot;      // where the pointer is in it
    // Another window's tab dragged over this one, at foreignPoint, and the strip slot it would go into, as the last build found it.
    b32 foreignDrag;
    UI_Vec2 foreignPoint;
    b32 foreignOver;
    u64 foreignPanel;
    u32 foreignSlot;
    // Where a start and a new tab go, how the recents are kept, whether the lists mark them and sort them first, and whether frames wait for the display.
    enum8(Prog_Startup) startup;
    enum8(Prog_NewTab) newTab;
    enum8(Prog_NewTabView) newTabView;  // the view new tabs and splits start in
    enum8(Prog_StoreRecents) storeRecents;
    enum8(Prog_TabStyle) tabStyle;  // tabs.style
    u8 archiveLevel;  // the compression level of the archives Lantern writes, 0 to 9
    u8 videoCodec;    // what Compress Video encodes to, a Prog_OptionVideoCodecs index
    u8 audioFormat;   // what Convert Audio converts to, a Prog_AudioFormats index
    u8 audioFolder[128];  // and the folder beside the files it goes into, the format's own when empty
    u32 audioFolderLength;
    // The tags the audio files the active panel's inspector is on share: those selected, or those of the folder it shows, from bulkJob, for
    // the set whose hash is bulkKey, in bulkArena, with their cover.
    P_Job *bulkJob;
    u64 bulkKey;
    b8 bulkStale;     // a write changed them, so they are read again
    Arena bulkArena;
    Prog_BulkTags bulk;
    R_TextureHandle bulkCover;
    b8 pickingCover;  // the system's dialog for a cover is open, which a job waits on, so that another click opens no second one
    b8 warmPdf;    // the app's, not the tests': the system's PDF renderer is to be started ahead, as the first folder with a PDF in it shows
    b8 coverDropBulkShown, coverDropBulk;  // the drag over the cover is over the shared one, as coverDrop is over a file's
    u8 videoQuality;  // its constant quality, 0 (best) to 51
    b32 downloadAudio;  // downloads by URL take the sound alone, as MP3
    b32 videoAutoplay;  // video.autoplay: a video the inspector shows plays at once, rather than waiting for Play
    b32 videoSound;     // video.muted = false: a video starts with its sound on
    b32 downloadPlaylist;  // the address of a video in a playlist downloads all of the playlist
    b32 deleteFinishedTorrents;  // a torrent downloaded whole sends its .torrent to the bin
    u8 audioVolume;     // how loud the inspector plays audio, 0 to 100
    u8 noticeLevel;  // the least Prog_NoticeKind shown, Prog_NoticeKind_Count for none
    b32 showTabList;       // tabs.list: the title bar's button for searching the tabs; off, Search Tabs (Ctrl+Shift+A) still opens there
    b32 showSidebarFilter; // sidebar.filter: the Quick Access filter's box over the sidebar; off, it shows only while it filters (Alt+F)
    b32 showStatusBar;     // statusbar: each panel's bottom bar, with the filter box, the counts and the view; off, the filter's box shows only while it filters
    b32 noticesInSidebar;  // the notices and the progress cards stack at the bottom of the sidebar while it shows
    f32 sidebarCards;      // how high the progress cards there were in the last build, which the sidebar's list stops over
    f32 sheetCorner;       // the radius of the panels' sheet where it meets the sidebar under the title bar, 0 where it is square
    b32 showRecents, sortRecents;
    b32 noVSync;
    enum8(Prog_WindowOpening) windowOpening;  // read as the window opens too, by Prog_StartupWindow
    b32 noHighlight;          // inspector.highlight = false: the inspector shows code in one color
    // The families of the UI's text and of the inspector's, by name.
    Prog_FontName font, inspectorFont;
    // The language Lantern shows its text in by its name, empty for English, and the custom ones in the settings folder (<name>.lang).
    Prog_FontName language;
    Arena languagesArena;
    ArrayStr languageNames;
    b32 noFolderSizes;
    b32 noFolderSizesSolidState, folderSizesSpinning, folderSizesNetwork;
    // In its tab mode it finds the active panel's tabs, in a box under that panel's tab list button; the highlight indexes Prog_TabMatches.
    // In its Go To mode it finds folders to open, recent ones or those inside the folder typed; the highlight indexes Prog_GoToMatches.
    enum8(Prog_PaletteMode) paletteMode;
    b8 paletteQuick;          // the commands mode shows only the Quick commands, as Quick Commands opens it
    R_Rect tabListRect;       // that button in the last layout
    // Go To lists the folder typed so far, gotoFolder, whose subfolders gotoJob puts in gotoArena; gotoListed once they are there.
    u8 gotoFolder[1024];
    u32 gotoFolderLength;
    P_Job *gotoJob;
    Arena gotoArena;
    Prog_GoToListed gotoListing;
    b32 gotoListed;
    // What of it matches gotoRowsLeaf, typed after the folder, kept until that or the listing changes; NULL for nothing worked out.
    Arena gotoRowsArena;
    Prog_GoToItem *gotoRows;
    u32 gotoRowCount;
    String gotoRowsLeaf;
    u64 gotoUnseen;           // when Go To was first found closed with a folder listed, which goes a while after (Prog__DropUnseen)
    b32 gotoFolded[Prog_GoToSection_Folder];
    // The folder a shell location typed in Go To names, as shell:Downloads, resolved once for the text gotoShellText, in gotoShellArena.
    Arena gotoShellArena;
    String gotoShellText;
    String gotoShellPath;  // sections shown by their title alone
    u32 gotoGroupsFolded;                     // and the user's own groups folded there, a bit each
    u32 gotoScroll;           // the first row shown
    // The texts the back and forward buttons go through, which every expansion adds to.
    Arena gotoHistoryArena;
    ArrayStr gotoHistory;
    u32 gotoHistoryAt;
    // Every folder listed since the start, and the folders in it, which Go To searches with the recent folders and the bookmarks.
    Arena knownArena;
    ArrayStr knownFolders;
    Prog_PathSet knownSet;
    // The drives, which indexJob walks breadth first a slice at a time, the folders from indexAt on still to be listed. Until it is done Go To
    // searches savedIndex, the last run's, when there is one.
    Prog_Index index;
    Prog_Index savedIndex;
    u64 indexAt;
    P_Job *indexJob;
    P_Job *indexLoadJob;
    b32 indexStarted;
    b32 indexDone;
    // A whole index that is also in its file goes once Go To has not searched it for a while, since indexIdle, and is read again as it next does
    // (Prog__RestIndex); the folders brought up to date in it since it was walked, indexTouched, are then listed again, as the file has them as
    // they were. indexKnown: it has been whole in this run.
    b32 indexSaved, indexKnown;
    u64 indexIdle;
    Arena indexTouchedArena;
    ArrayStr indexTouched;
    // Go To's search, which goes through the folders close at hand and then the index a few milliseconds at every look, so that typing never waits
    // for it; what it found is kept while the text, the folders close at hand and the index searched stay the same.
    Arena gotoFoundArena;
    Prog_GoToItem *gotoPool;  // what matched so far
    u16 *gotoRanks;
    u32 gotoPooled;
    u32 gotoFloor;            // the rank a match must beat, once the pool has been full
    u64 gotoNearby;
    b32 gotoShowHidden;       // what the shown tab showed of the hidden items when the pool was filled
    b32 gotoDrives;           // Alt+E searches the drive index too, after the short list, until Go To closes
    u64 gotoScanAt;           // the index's next entry to look at
    u64 gotoScanFrame;        // the UI frame that looked last
    const Prog_Index *gotoIndex;
    b32 gotoSearching;        // the look through the index has not reached its end yet
    Prog_PathSet gotoSeen;
    u8 gotoFoundText[1024];
    u32 gotoFoundTextLength;
    Prog_Transfer transfers[Prog_TransferSlots];
    // The audio file the inspector plays, by the hash of its path: its job, and the progress that counts the milliseconds played and pauses
    // it, two in turn, so that a job stopped for a seek does not write over the next one's.
    P_Job *playerJob;
    P_Progress playerProgress[2];
    u32 playerSlot;
    u64 playerHash;
    atomic_uint playerVolume;  // what it plays at, which the inspector's volume bar sets as it moves
    atomic_bool playerHeld;    // a video's sound waiting for its first frame, decoded ahead meanwhile
    // A video playing in the inspector, the player's file, its sound played by the player: the job decoding its frames into `video`, a ring
    // in the job's arena; the texture the frame shown is in, of the file `videoHash`; and its clock, the sound's as it plays, smoothed from
    // what it last said (`videoHeard` at `videoHeardAt`), or without sound, from `videoClockBase` milliseconds at `videoClockAt`.
    P_Job *videoJob;
    Prog_VideoFrames *video;
    R_TextureHandle videoTexture;
    i32 videoTextureWidth, videoTextureHeight;
    u64 videoHash;
    b32 videoPaused, videoWall, videoHeardMoved;
    // Waiting for the first frame where it starts or was sought to, with the sound and the clock held for it.
    b32 videoWaiting;
    Prog_VideoStrip strip;
    u64 videoHeard, videoHeardAt, videoClockBase, videoClockAt, videoClock;
    b32 audioMuted;      // the speaker button's, for the session
    b32 videoUnmuted;    // and the video's playing, which starts as video.muted says
    u64 autoplayedHash;  // the video the inspector shows that has started playing by itself, which it does once each time it is shown
    u64 videoPointerAt;  // when the pointer last moved over the video, whose controls show for a while after over it
    UI_Vec2 videoPointer;  // and where it was
    b32 volumeDragging;  // the volume follows the pointer along its bar until the press ends
    u8 volumeDragged;
    b32 scrubbing;  // the playhead follows the pointer over the waveform until the press ends
    u64 playheadHeard, playheadAt;  // the milliseconds last heard and when that came, which the playhead goes on from smoothly
    Arena sizeArena;
    Prog_SizeMap sizes;
    // File operations Undo can reverse, newest last, and the renames and moves it reversed, which Redo makes again until another operation.
    Arena undoArena;
    Prog_ArrayUndo undo;
    Arena redoArena;
    Prog_ArrayUndo redo;
    P_Job *undoJob;  // the step being reversed, until which Undo and Redo wait
    b32 undoJobRedo; // whether it is a Redo, kept here as the job's input is the worker's
    u32 undoMore;   // the presses that came meanwhile, of Redo when undoMoreRedo, which go on once it is done
    b32 undoMoreRedo;
    // A new step was made while undoJob ran, when the undo stack held undoOvertakenAt steps.
    b32 undoOvertaken;
    u64 undoOvertakenAt;
    // Saved layouts, kept in Layouts.conf: their names, and their texts, a window line before a session's.
    Arena layoutsArena;
    ArrayStr layoutNames, layoutTexts;
    // The Save Layout box while open, with the name typed into it.
    b32 layoutSaving;
    // Lantern Setup, a page in place of the panels while open, on Windows only: the install as it was found, its switches as set on the page,
    // the logo, and the page's text at its three sizes, which the frame makes while it is open.
    b32 setupOpen;
    // The Settings screen, in place of the panels while open: its tab, its search box, which has the keyboard while `settingsTyping`, and
    // the result highlighted under it; how far its page is scrolled and can be, in pixels; a row to bring into sight on the next build, and
    // the row lit after a search went to it, since when, each the row + 1.
    b32 settingsOpen;
    u8 settingsTab;
    b32 settingsTyping;
    Prog_TextEdit settingsSearch;
    u32 settingsHighlight;
    f32 settingsScroll, settingsScrollMax;
    u32 settingsJump;
    u32 settingsMarked;
    u64 settingsMarkedAt;
    R_Rect settingsSearchRect;  // the search box and its results as last built, outside which a press stops typing
    R_Rect settingsPageRect;    // the page's rows' room, which the wheel scrolls
    f32 settingsGrab;           // the scroll where the scroll bar's thumb was taken
    Arena setupArena;
    P_Install setup;
    b32 setupDesktop, setupOnPath, setupDefault, setupMenu;
    R_TextureHandle setupLogo;
    R_TextureHandle setupFade;  // white, its alpha easing to nothing at both ends, which Setup's lines are drawn with in their color
    i32 setupLogoSize;
    u64 setupOpenedAt;  // when Setup last opened, from which its logo comes in
    const R_Font *setupFonts[4];
    Prog_TextEdit layoutName;
    // What the layouts ask first, about the layout named `layoutAskName`.
    enum8(Prog_LayoutAsk) layoutAsk;
    u8 layoutAskName[256];
    u32 layoutAskLength;
    // The installed font families once listed, which the font picker offers for the option `fontOption`.
    Arena fontsArena;
    String *fontNames;
    u64 fontCount;
    // The font picker's rows in their own families, the fonts made as rows come into sight and let go once the picker closes.
    struct {
        Arena arena;
        R_Font font;
        u64 family;      // the place in fontNames plus one; zero for an empty slot
        u64 frame;       // the UI frame that last drew it
        f32 pixels;
        b32 made;
    } fontPreviews[48];
    b32 fontPreviewsShown;  // the picker drew this frame, so that its fonts are kept
    P_Job *fontsJob;
    enum8(Prog_Option) fontOption;
    // The families the defaults are drawn in, as the system matches them, which the Settings screen names.
    Prog_FontName fontUsed, inspectorFontUsed;
    R_Rect fontAnchor;        // where the font dropdown's button was last seen, which it stays under while the button is out of sight
    // The layout Load On Startup names, which takes the place of `startup` while there is one.
    u8 startupLayout[256];
    u32 startupLayoutLength;
    b32 inspectorHex;         // every file shows as hex
    // The inspector's image view: the checkered grid behind a picture and the minimap of where the view is while it does not fit.
    b32 imageHideGrid;
    b32 imageHideMinimap;
    // The inspector's text view: wrapped at its width, with line numbers unless hidden, its spaces and tabs as marks,
    // in inspectorFontSize points (0 for Prog_InspectorFontSize).
    b32 inspectorWrap;
    b32 documentUnwrapped;
    b32 inspectorHideNumbers;
    b32 inspectorWhitespace;
    u32 inspectorFontSize;
    enum8(Prog_InspectorLayout) inspectorLayout;
    b32 inspectorBelow;       // where the last frame put it, which Toggle Inspector Layout turns around
    b32 swallowText;          // the next character comes from a key that ran a command
    Key hotkeyLead;           // the last key, when it starts a sequence such as "G G"
    // A hotkey chip being rebound: the next key press replaces hotkey `hotkeySlot` of `hotkeyKind`, or adds one when the slot is past its last;
    // with hotkeyAsking its delete button asked whether to delete it instead, in a box at hotkeyAskAt.
    enum16(Prog_CommandKind) hotkeyKind;  // None while no chip is
    u8 hotkeySlot;
    b32 hotkeyAsking;
    UI_Vec2 hotkeyAskAt;
    b32 hotkeyChipShown;      // the build drew the chip, which stops recording once it is out of sight
    UI_Vec2 hotkeyMenuAt;     // where a menu its hotkey opens opens, under the title bar at its right
    f32 hotkeyMenuRight;      // and the right edge it lines up with
    UI_Vec2 tabMenuAt;        // and the tab menu, under the active panel's shown tab
    UI_Vec2 pathMenuAt;       // and the path menu, under the active panel's path bar
    enum8(Prog_CharacterKeys) characterKeys;
    // Select Typed Item: what was typed so far, and when its last character came; a pause starts it over.
    Prog_TextEdit typed;
    u64 typedTime;
    // The Types popup over the active panel's listing: what is typed in its box, its highlighted row, and the header of the Type column it
    // hangs under. The listing's types, with how many items have each and the first of them for its icon, are gathered in typesArena
    // for each listing it shows, `typesListing`.
    b32 typesOpen;
    Prog_TextEdit typesSearch;
    u32 typesHighlight;
    R_Rect typesAnchor;
    Arena typesArena;
    u64 typesListing;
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
    String *typeNames;
    u64 *typeCounts;
    u64 *typeFirsts;
    u32 typeCount;
    const R_Font *monoFont;   // the inspector's, at its size; NULL until made
    // Permanent delete waits for this confirmation; the paths live in confirmArena.
    b32 confirmingDelete;
    b32 confirmEmptyTrash;    // the confirmation is for emptying the Recycle Bin or the Trash rather than for confirmPaths
    Arena confirmArena;
    String *confirmPaths;
    u64 confirmCount;
    // Sidebar.
    b32 sidebarHidden;
    b32 uiHidden;  // Hide UI's focus mode: no sidebar, toolbars or status bars, but a status bar while its panel filters
    // The Quick Access filter: what its box holds, which leaves the sidebar the items whose names it finds, and whether the box has the keyboard.
    Prog_TextEdit sidebarFilter;
    Prog_TextEdit sidebarFilterBefore;  // what it was as this round of typing began, which Escape brings back
    b32 sidebarFiltering;
    R_Rect sidebarFilterRect;  // the box, as the last build laid it out
    // The keyboard in the sidebar, from Focus Sidebar: on a row of the group sidebarAtGroup, its title or its item by its folder sidebarAtPath, in sidebarAtArena, the row sidebarAtOrder, which it falls back to once that row is gone.
    // The item goes by its folder rather than its place in its list, which for the recents changes with every visit.
    // A group of UINT32_MAX stands for the first item; sidebarReveal scrolls the row into sight. The rows the last build laid out are sidebarStops, in sidebarStopArena.
    b32 sidebarKeys;
    u64 sidebarKeysTime;  // when the keyboard went into the sidebar, whose row it went to flashes
    b32 sidebarReveal;
    b32 sidebarAtTitle;
    u32 sidebarAtGroup;
    String sidebarAtPath;
    Arena sidebarAtArena;
    u8 sidebarPending;  // Enter in the filter's box, 1, opens the first folder found, and Down, 2, takes the keyboard to it, once the build laid out what the text typed by then finds
    u32 sidebarAtOrder;
    Arena sidebarStopArena;
    Prog_SidebarStop *sidebarStops;
    u32 sidebarStopCount;
    u32 sidebarStopRoom;
    R_Rect sidebarRect;
    f32 sidebarWidth;         // logical pixels its edge was dragged to; 0 for the default
    f32 sidebarGrab;          // how far right of its edge line the pointer took it
    PlatformCursor cursor;    // the pointer's shape the last build asked for, over an edge that drags
    u32 groupsFilterFolded;  // the groups folded, by their numbers' bits, while the Quick Access filter shows the others open, until it is cleared
    b32 groupToggled[Prog_Group_Count];  // differs from the group's default, which is open for bookmarks and storage
    // The sidebar's folder tree, sidebar.tree: the drives and shares unfold to their folders, by path in treeMap, each listed in a job as it unfolds, treeListings of them under way, and down to the folder shown, treeFollowed, as it changes, which then scrolls into sight once its row is laid out, while treeReveal.
    // Past twice the folders and the bytes it kept the last time it was copied down to what it shows, treeKept and treeKeptBytes, it is copied again.
    b32 sidebarTree;
    Arena sidebarTreeArena;
    Prog_TreeNodes treeNodes;
    Prog_TreeMap treeMap;
    String treeFollowed;
    b32 treeReveal;
    u32 treeListings;
    u64 treeKept, treeKeptBytes;
    // The sidebar's groups in the order they were moved to, while groupsOrdered, which Session.conf keeps; the user's own come after the
    // built-in ones by number.
    u8 groupOrder[Prog_SidebarGroupMax];
    b32 groupsOrdered;
    // The user's own groups, in userGroupsArena, saved as Groups.conf. userGroupDrop is one more than where folders dragged over the group
    // userGroupDropIn (one more than its number among them) would go; the Shown ones are what this frame's build found, as for the bookmarks.
    Arena userGroupsArena;
    Prog_UserGroup userGroups[Prog_MaxUserGroups];
    u32 userGroupCount;
    u64 userGroupDrop, userGroupDropShown;
    u32 userGroupDropIn, userGroupDropShownIn;
    // A name edited in its sidebar row, which the Save Layout box's state carries: nameFor is 1 for the group of the user's nameGroup, and
    // 2 for the folder namePath, row nameIndex of sidebar group nameGroup; the press before it began, and whether its box was built.
    f32 inspectorShare;       // the inspector's share of its panel, 0 for half
    b32 longPaths;            // the system lets programs use paths longer than 260 characters, as last read
    b32 longPathsSetting;     // and a job is asking it to change that
    u8 nameFor;
    u32 nameGroup;
    u64 nameIndex;
    Arena nameArena;
    String namePath;
    u64 nameSince;
    b32 nameShown;
    // A slow second click on the row of the sidebar folder shown renames it, once the double-click time passes without another press: when,
    // the press that asked for it, one more than its group, and its row.
    u64 sidebarRenameAt, sidebarRenamePress;
    // A slow click on the name of the list's one selected item renames it the same way: the row pressed while it was so, and the rename
    // asked for, with the press that asked for it, its panel and the listing it was in.
    u64 listSlowRow;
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
    // A Go To section folding or unfolding eases, while the list does not scroll: the section, when it began, and whether it folds.
    u32 gotoEaseSection;
    u64 gotoEaseStart;
    b32 gotoEaseFolding;
    u32 groupEaseIndex;
    b32 groupEaseFolding, groupEaseSettling;
    u64 listRenameAt, listRenamePress, listRenamePanel, listRenameListing, listRenameRow;
    u32 sidebarRenameGroup;
    u64 sidebarRenameIndex;
    // The box asking for an encrypted archive's password: the archive, the password typed and the dots shown for it, whether the last one
    // tried was wrong and one is being tried, and a hash of the archive the box was dismissed for last, which it does not ask for again.
    Arena passwordArena;
    String passwordArchive;
    Prog_TextEdit password, passwordShown;
    b8 passwordWrong, passwordTrying;
    u64 passwordDismissed;
    // The servers Lantern knows, those of the list in its order; the dialog about one, by its root, the texts typed in it and which one the
    // keyboard is in, whether it keeps the password, the box what was typed in is wrong, 0 for none, as a name never is, why the server could
    // not be reached, and which of the hosts it offers Up and Down chose, counted from 1; and the hosts of ~/.ssh/config, read from
    // `sshFolder` when it is set, as in tests.
    Prog_Server servers[Prog_MaxServers];
    u32 serverCount;
    enum8(Prog_ServerAsk) serverAsk;
    b8 serverRemember;
    enum8(Prog_ServerField) serverWrong;
    u32 serverField, serverPick;
    Arena serverAskArena;
    String serverAsked, serverError;
    Prog_TextEdit serverFields[Prog_ServerField_Count];
    P_Job *serverKeyJob;      // the system's dialog for a key's file
    String sshFolder;
    Arena sshArena;
    Prog_SshHosts sshHosts;
    P_Job *sshJob;
    // The files of servers opened in other programs, from copies in this run's folder, whose changes are looked at at openedLook, 0 for none
    // seen; and when the window was asked to close while something saved in them was not on its server, which it waits for.
    Arena openedArena;
    Prog_OpenedFiles opened;
    P_DirectoryWatch openedWatch;
    u64 openedLook, quitAsked;
    u32 openedOrdinal;
    b8 quitAnyway;
    // The places hidden from the sidebar and the order they were put in, by path, saved as PlacesHidden.conf and PlacesOrder.conf;
    // placesShowHidden shows the hidden ones too, faded, to show them again. sidebarDrag is one more than the row a drag moves among the places
    // or a group of the user's, sidebarDragGroup one more than that group, and sidebarGap one more than the row it would go before, one past
    // the last for after it.
    Arena placesHiddenArena;
    ArrayStr placesHidden;
    Arena placesOrderArena;
    ArrayStr placesOrder;
    b32 placesShowHidden;
    u64 sidebarDrag;
    u64 sidebarGap;
    u32 sidebarDragGroup;
    // A group's title dragged among the others: one more than the group, one more than the place in the order it would go before, and
    // each group's title's top in the last build.
    u32 groupDrag, groupGap;
    f32 groupTops[Prog_SidebarGroupMax];
    b32 placesWanted;         // the sidebar was built, so its places are kept current
    b32 devicesRemembered;    // the devices among the drives are the last run's, until the first full listing: they have no icons to ask for yet
    u64 devicesHash;
    // The bookmarks show the folders pinned to Explorer's Quick access after their own, read at most every Prog_PinnedMicroseconds into pinnedArena.
    b32 pinnedPlaces;
    Arena pinnedArena;
    P_ArrayPlace pinned;
    u64 pinnedTime;
    // The cloud drives' folders, which follow the home folder among the places, read once a run and as drives come and go, into cloudArena.
    Arena cloudArena;
    P_ArrayPlace clouds;
    b32 cloudsRead;
    b32 drivesChanged;        // the system told of a drive or medium coming or going, which the places are listed again for
    Arena placesArena;        // the latest places listing
    P_ArrayPlace places;
    P_ArrayPlace drives;      // in the order they were first listed in, so that a drive connected later comes last
    Arena drivesSeenArena;
    ArrayStr drivesSeen;      // every drive's path, in the order it was first listed in
    ArrayStr pathRoots;       // folders that breadcrumbs start from, for folders inside them
    ArrayStr searchPlaces;    // the folders Go To searches besides the places shown, from P_SearchPlaces
    ArrayStr missingBookmarks;  // bookmarks whose folders were gone at the last listing, which the sidebar fades
    P_Job *placesJob;
    u64 placesTime;
    // The folders the known servers share, which Storage lists after the drives: the servers of the network drives, the bookmarks, the
    // recents and the shown folder, by sharesKey, their names' hash, asked again when they change and every half minute.
    Arena sharesArena;
    P_ArrayPlace shares;
    P_Job *sharesJob;
    u64 sharesTime;
    u64 sharesKey;
    // Bookmarked and recently shown folders, saved in configDirectory when the app sets one.
    Arena settingsArena;
    String configDirectory;
    String cacheDirectory;  // the drive index's folder
    Arena bookmarkArena;
    ArrayStr bookmarks;
    // Where a drag over the bookmarks would pin its folders: one more than the position, or 0 when it is elsewhere.
    // The build shows it; the drop, which arrives before the next build, uses the one committed after the last.
    u64 bookmarkDropShown;
    u64 bookmarkDrop;
    // The sidebar folder the last build found a drag over would go into, and the bookmark being dragged, both in dropPlaceArena.
    Arena dropPlaceArena;
    String dropPlace;
    u64 dropPanel;            // the panel whose own folder a drag over the window would drop into, which its list shows; 0 for none
    String dragPlace;
    // The folder a drag has been held over since springSince, in springArena, which opens once it is held there for Prog_SpringMicroseconds.
    Arena springArena;
    String springPath;
    u64 springSince;
    b32 springFired;          // springPath has been opened; it opens again only once the drag has left it
    u64 bookmarkGap;
    // The panel zoomed to fill the panels' area (an id, 0 for none), the one shown zoomed while it grows or shrinks back, and its place in
    // the layout, which it grows from.
    u64 zoomedPanel;
    // A split's panel sliding out as it closes (an id, 0 for none), since closingSince, removed once it is out.
    u64 closingPanel;
    u64 closingSince;
    u64 zoomShownPanel;
    R_Rect zoomFrom;          // where the last build found a drag over the bookmarks would go, plus one, for the rows to open a gap
    // The recents, best first: the more often one is opened the higher it ranks, and among equals the later; one listed without being opened
    // drops a step each listing after its tenth, and every tenth open all the others do.
    Arena recentArena;
    ArrayStr recents;
    Prog_RecentRank *recentRanks;  // one for each of the recents
    u32 recentOrdinal;             // the last one's, counting up across runs
    // The files cut to the clipboard, by their paths, dimmed in the lists until the clipboard is set again or they are pasted.
    Arena cutArena;
    struct { MapHeader header; struct { String key; b32 value; } *v; } cutPaths;
    u32 cutSequence;
    // The dropdown of git branches under a panel's branch in the path bar: the repository's local branches once listed, and what is
    // typed to find one.
    b32 branchesOpen;
    u64 branchesPanel;
    Arena branchesArena;
    ArrayStr branches;
    P_Job *branchesJob;
    Prog_TextEdit branchesSearch;
    u32 branchesHighlight, branchesScroll;
    UI_Key branchesAnchor;    // the branch's button, which the dropdown hangs under
    Prog_Notice notices[Prog_MaxNotices];  // oldest first
    Arena mutedArena;
    ArrayStr mutedNotices;  // the kinds of notice not shown, from MutedNotices.conf
    // The torrent downloads under way, running or waiting for a slot, and those a quit left, which the next run starts again, in the order they
    // start: "<.torrent path>\t<files chosen>" a line, from Torrents.conf.
    Arena torrentArena;
    ArrayStr torrents;
    P_Job *torrentProgressJob;  // the read of how far the files of the torrent an inspector shows are, and when the last one started
    u64 torrentProgressAt;
    b32 mutedOpen;          // the dropdown of them under their option
    u32 noticeCount;
    u64 noticeIds;
    // The inspector's disk usage view, while inspectorUsage, of usage.path: its tree's open folders, the folder and the type chosen (UINT32_MAX for none) and the one pointed at, and its treemap's cells as last laid out for usageCellsFor.
    b32 inspectorUsage;
    Prog_Usage usage;
    P_Job *usageJob;
    b8 *usageOpen;
    u32 usageSelected, usageType, usageHover;
    b32 usageReveal;  // the chosen folder's row scrolls into sight
    // The file chosen in the treemap, in usage.files, UINT32_MAX while the folder is; and the press that chose it, which while it is the last press the keys that trash and delete files act on the chosen item rather than the list's.
    u32 usageFile;
    u64 usagePress;
    b32 usageMenu;  // its menu's Trash or Delete runs, which acts on the item chosen whatever was pressed last
    Arena usageCellsArena;
    Prog_UsageCell *usageCells;
    u32 usageCellCount;
    R_Rect usageCellsFor;
    P_Job *recentsCheckJob;        // looking for recents that are gone, at most one at a time; a request meanwhile checks again after it
    b32 recentsCheckAgain;
    u64 recentsCheckTime;
    b32 requestPassing;            // the next Prog_RequestDirectory passes through its folder, as Up does
    // One save of each list at a time, since two writing one file at once collide; a change during a save saves again after it.
    b32 saving[13];           // bookmarks, recents, folder views, menu pins, quick commands, muted notices, hidden menu items, menu order, torrents, hidden places, places' order, groups, servers
    b32 saveAgain[13];
    // The folders whose view is kept, a line each of their zoom, sort, whether it is descending and their path, saved as FolderViews.conf.
    Arena folderViewArena;
    ArrayStr folderViews;
    // See-through window with the glass theme, and what Windows draws behind it; the app applies both to the window.
    b32 transparent;
    enum8(PlatformBackdrop) glassBackdrop;
    // Settings.conf in the config folder: the UI scale and hotkeys here, colors in the custom theme; its folder's watch applies edits as they are saved.
    f32 uiScale;              // 0 is 1
    Prog_Hotkey userHotkeys[256];
    u32 userHotkeyCount;
    b8 hotkeyOverridden[Prog_CommandKind_Count];  // the command's default hotkeys give way to the settings' ones
    P_DirectoryWatch configWatch;
    // "animations = false" in the settings: menus, scrolling and the caret change at once.
    b32 animationsOff;
    // The details columns' font, Sonora's label size, a little under the main font's; the main font while unset.
    const R_Font *smallFont;
    const R_Font *sectionFont;  // the sidebar's section titles
    const R_Font *titleFont;    // the Settings screen's page titles, Sonora's title size
    const R_Font *smallIcons;  // the icons at about two thirds of their size
    const R_Font *mediumIcons; // and at four fifths, for an icon that fills more of its square than those beside it
    // Set by the app so that the first listing loads shell extensions in the background; the first context menu would otherwise stall on them.
    b32 warmMenus;
    // The app's, not the tests': the window is opening, and what its first frames do not show waits until Prog_Opened, as measuring folders,
    // git and warming up, so that the disk and the workers are the listing's and the icons'.
    b32 opening;
} Prog_State;

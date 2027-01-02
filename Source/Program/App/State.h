#pragma once

// The state: the window's fields, and those each panel and each tab has its own of, put together from what every feature keeps.

// The Prog_State fields each tab has its own of.
// The shown tab's live in Prog_State; switching swaps them with the tab's slot, so a tab keeps its listing, selection, filter, scroll and view:
// zoom, up to Prog_ZoomMax, the details columns (columnSet, see Prog_PanelColumns), and while a locked folder's view applies, the tab's own
// (ownView, ownSettings), which the next folder without one gets back.
// The filter keeps the rows it lets through in `view`, best match first and in listing order within a score; rows it hides are never selected, so commands cannot act on them.
// With groupBy the view runs group after group, as `groups` says, and the groups folded away, by their labels in groupsFolded, leave their items out of it.
// treeAll names the folders the next listing unfolds with everything inside them, which it takes.
#define Prog_TabFields(X) \
    X(Prog_TorrentTab, torrent) X(Prog_InspectorTab, preview) \
    X(Arena, directoryArena) X(Prog_Directory, directory) X(Arena, historyArena) X(ArrayStr, history) X(u64, historyAt) \
    X(u64, focusedRow) X(u64, anchorRow) X(u64, selectedCount) X(b32, hasFocus) X(b32, hasAnchor) \
    X(b32, showHidden) X(enum8(Prog_Sort), sort) X(b32, descending) X(enum8(Prog_FolderSort), folderSort) X(u32, zoom) X(Prog_ColumnSet, columnSet) \
    X(b32, ownView) X(Prog_ViewSettings, ownSettings) \
    X(Prog_TextEdit, filter) X(b32, filterSwapped) X(b32, filterSticky) X(b32, expanded) X(b32, tree) X(Arena, treeArena) X(ArrayStr, treeOpen) X(Arena, treeAllArena) X(ArrayStr, treeAll) X(b32, treeNested) X(enum8(Prog_GroupBy), groupBy) X(Arena, groupArena) X(ArrayStr, groupsFolded) X(b32, hideFolders) X(b32, hideFiles) X(Prog_TypeFilter, types) \
    X(Arena, viewArena) X(u64 *, view) X(u64 *, viewAt) X(u64, viewCount) X(u64, viewFolders) X(Prog_ListGroup *, groups) X(u32, groupCount) X(UI_Vec2, scroll) X(Prog_Trail, trail)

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
// The current panel's live in Prog_State; Prog_UsePanel swaps them with the panel's slot, so every panel keeps its own listing, jobs, watch and layout.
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
    X(Prog_GitPanel, gitPanel) \
    X(Arena, errorArena) X(String, error) X(b32, errorListing) X(P_Job *, directoryJob) X(u64, generation) X(b32, loading) \
    X(b32, revealFocus) X(b32, centerFocus) X(b32, resetScroll) X(b32, restoreScroll) X(f32, revealHeight) X(u64, pageRows) \
    X(Arena, tabArena) X(Prog_Tab *, tabs) X(u32, tabCount) X(u32, activeTab) \
    X(u64, gridColumns) X(UI_Vec2, gridPitch) X(R_Rect, gridItem) X(f32, groupHeading) \
    X(b32, marquee) X(UI_Key, marqueeKey) X(UI_Vec2, marqueeAnchor) X(R_Rect, marqueeBox) X(KeyMods, marqueeAdds) \
    X(b32, filtering) X(R_Rect, filterRect) X(u64, listing) X(P_Job *, measureJob) X(b32, sortPending) \
    X(P_DirectoryWatch, watch) X(b32, watchDirty) X(Prog_TreeWatches, treeWatches) X(R_Rect, focusedRowRect) X(u64, renameCreatedUntil) X(b32, createdRenames) X(R_Rect, panelRect)     X(u64, listStarted) X(u64, listTook) \
    X(f32, statusRight) X(b32, listScrolls) \
    X(Prog_ViewSettings, inspectorView) \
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
    UI_Context ui;
    Arena queueArenas[Prog_Queue_Count];
    P_JobQueue queues[Prog_Queue_Count];
    P_JobWakeCallback *wake;  // wakes the window from another thread, as the workers and the watches of folders do
    void *wakeUser;
    Prog_Command *commandFirst;
    Prog_Command *commandLast;
    // What the features keep for the window.
    Prog_GitState git;
    Prog_UpdatesState updates;
    Prog_MutedState muted;
    Prog_TorrentsState torrents;
    Prog_ServersState servers;
    Prog_OpenedState opened;
    Prog_PaletteState palette;
    Prog_GoToState goTo;
    Prog_IndexState index;
    Prog_SidebarState sidebar;
    Prog_MenuState menu;
    Prog_FilesState files;
    Prog_InspectorState inspector;
    Prog_PlayerState player;
    Prog_UsageState usage;
    Prog_OptionValues options;
    Prog_SettingsState settings;
    Prog_SetupState setup;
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
    // The button under the pointer this frame, whose tip shows once the pointer rests on it.
    UI_Key tooltipKey;
    b32 tooltipAbove;         // it is a button's inside a menu or the palette, whose tips show over them
    R_Rect tooltipRect;
    enum16(Prog_CommandKind) tooltipKind;
    String tooltipLabel;      // the command's label when empty
    String tooltipDetail;     // a line over the command, such as the folder a history button goes to
    b32 tooltipDescribes;     // that line says what the button does, and the command's hotkeys stay
    String tooltipPath;       // a sidebar folder, whose tip shows what it holds instead
    // The system's window move loop is modal too, and runs between frames for the same reason.
    b32 moveRequested;
    f32 listWash;             // how far the list being built is washed toward the selection color, as under a drag into its folder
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
    u8 selectText[1024];      // select this name in the next listing of panel `selectPanel`, which Prog_SelectNext sets
    u32 selectLength;
    u64 selectPanel;
    b32 selectRename;         // and rename it, for items Lantern just created
    // The global keys held, by a hash of them, and those another program has, a bit each by their place among Go To From Any Program's hotkeys.
    u64 globalKeys;
    u32 globalKeysTaken;
    u16 hotToolbarCommand;    // the command of the toolbar button under the pointer, which a press during a rename leaves to its click
    u64 wakeAt;               // when the frame wants another without input, for what shows only after a while; 0 for no such time
    b32 inspectorSliding;     // the inspector being drawn slides open or shut, at widths it does not keep
    u32 fitColumn;            // the active panel's column, by its place + 1, that the next build sizes to its values; UINT32_MAX all of them
    u64 listBytes, volumeBytes;  // what the usage columns of the list being built are shares of: its items' bytes and its drive's
    // Whether ffmpeg and Aria2 Next are on the PATH, looked for once a run in a job, as the first that needs one asks.
    b8 programsAsked, hasFfmpeg, hasAria2Next;
    b32 mcpWanted;   // and whether the channel listens, as it was asked to
    u64 mcpRetryAt;  // when a listen that failed, as another window held the channel, is tried again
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
    f32 sheetCorner;       // the radius of the panels' sheet where it meets the sidebar under the title bar, 0 where it is square
    Arena languagesArena;
    ArrayStr languageNames;
    R_Rect tabListRect;       // that button in the last layout
    Arena sizeArena;
    Prog_SizeMap sizes;
    // Saved layouts, kept in Layouts.conf: their names, and their texts, a window line before a session's.
    Arena layoutsArena;
    ArrayStr layoutNames, layoutTexts;
    // The Save Layout box while open, with the name typed into it.
    b32 layoutSaving;
    Prog_TextEdit layoutName;
    // What the layouts ask first, about the layout named `layoutAskName`.
    enum8(Prog_LayoutAsk) layoutAsk;
    u8 layoutAskName[256];
    u32 layoutAskLength;
    b32 inspectorBelow;       // where the last frame put it, which Toggle Inspector Layout turns around
    b32 swallowText;          // the next character comes from a key that ran a command
    Key hotkeyLead;           // the last key, when it starts a sequence such as "G G"
    UI_Vec2 hotkeyMenuAt;     // where a menu its hotkey opens opens, under the title bar at its right
    f32 hotkeyMenuRight;      // and the right edge it lines up with
    UI_Vec2 tabMenuAt;        // and the tab menu, under the active panel's shown tab
    UI_Vec2 pathMenuAt;       // and the path menu, under the active panel's path bar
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
    PlatformCursor cursor;    // the pointer's shape the last build asked for, over an edge that drags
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
    u32 groupEaseIndex;
    b32 groupEaseFolding, groupEaseSettling;
    u64 listRenameAt, listRenamePress, listRenamePanel, listRenameListing, listRenameRow;
    // Bookmarked and recently shown folders, saved in configDirectory when the app sets one.
    Arena settingsArena;
    String configDirectory;
    String cacheDirectory;  // the drive index's folder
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
    Prog_Notice notices[Prog_MaxNotices];  // oldest first
    u32 noticeCount;
    u64 noticeIds;
    P_Job *recentsCheckJob;        // looking for recents that are gone, at most one at a time; a request meanwhile checks again after it
    b32 recentsCheckAgain;
    u64 recentsCheckTime;
    b32 requestPassing;            // the next Prog_RequestDirectory passes through its folder, as Up does
    // One save of each list at a time, since two writing one file at once collide; what one saves next, for a change during its save, waits
    // in saveNext.
    b32 saving[13];           // bookmarks, recents, folder views, menu pins, quick commands, muted notices, hidden menu items, menu order, torrents, hidden places, places' order, groups, servers
    P_Job *saveNext[13];
    // The folders whose view is kept, a line each of their zoom, sort, whether it is descending and their path, saved as FolderViews.conf.
    Arena folderViewArena;
    ArrayStr folderViews;
    Prog_Hotkey userHotkeys[256];
    u32 userHotkeyCount;
    b8 hotkeyOverridden[Prog_CommandKind_Count];  // the command's default hotkeys give way to the settings' ones
    // The details columns' font, Sonora's label size, a little under the main font's; the main font while unset.
    const R_Font *smallFont;
    const R_Font *sectionFont;  // the sidebar's section titles
    const R_Font *titleFont;    // the Settings screen's page titles, Sonora's title size
    const R_Font *smallIcons;  // the icons at about two thirds of their size
    const R_Font *mediumIcons; // and at four fifths, for an icon that fills more of its square than those beside it
    // The app's, not the tests': the window is opening, and what its first frames do not show waits until Prog_Opened, as measuring folders,
    // git and warming up, so that the disk and the workers are the listing's and the icons'.
    b32 opening;
} Prog_State;

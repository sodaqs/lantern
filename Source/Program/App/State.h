#pragma once

// The state, put together from the parts that the features keep: each declares its own in its header, and writes them alone.
//   One for the window (Prog_GitState, `git`), of which there is one.
//   One for each panel (Prog_GitPanel, `gitPanel`): the current panel's is in Prog_State, and Prog_UsePanel swaps it with the panel's slot.
//   One for each tab (Prog_InspectorTab, `preview`): the shown tab's is in Prog_State, and switching tabs swaps it with the tab's slot.

#define Prog_TabFields(X) X(Prog_BrowserTab, tab) X(Prog_InspectorTab, preview) X(Prog_TorrentTab, torrent)

#define Prog__TabField(type, name) type name;
typedef struct Prog_Tab {
    u64 id;  // keys the tab's blocks, so a drag follows it across slots
    Prog_TabFields(Prog__TabField)
} Prog_Tab;
#undef Prog__TabField

// ponytail: fixed tab count; grow the array if 32 tabs per panel falls short.
#define Prog_MaxTabs 32

#define Prog_PanelFields(X) X(Prog_BrowserPanel, panel) X(Prog_GitPanel, gitPanel)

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
    Prog_BrowserState browser;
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
    UI_Vec2 focusMouse;       // where the pointer was in the last build, whose moves hand the panel under it the keyboard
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
    u32 iconsPending;         // file icons and cached thumbnails this build drew without, still loading; the first frame waits for them
    f32 zoomWheel;            // wheel travel with Ctrl held that has not made a whole step yet
    f32 sizeWheel;            // the same with Alt held, for the font size and spacing
    // The global keys held, by a hash of them, and those another program has, a bit each by their place among Go To From Any Program's hotkeys.
    u64 globalKeys;
    u32 globalKeysTaken;
    u16 hotToolbarCommand;    // the command of the toolbar button under the pointer, which a press during a rename leaves to its click
    u64 wakeAt;               // when the frame wants another without input, for what shows only after a while; 0 for no such time
    // Whether ffmpeg and Aria2 Next are on the PATH, looked for once a run in a job, as the first that needs one asks.
    b8 programsAsked, hasFfmpeg, hasAria2Next;
    b32 mcpWanted;   // and whether the channel listens, as it was asked to
    u64 mcpRetryAt;  // when a listen that failed, as another window held the channel, is tried again
    b32 separateWindow;       // started as a window of its own beside that one
    b32 leavesSession;        // the Setup window for uninstalling, which saves no session on exit
    f32 sheetCorner;       // the radius of the panels' sheet where it meets the sidebar under the title bar, 0 where it is square
    Arena languagesArena;
    ArrayStr languageNames;
    b32 swallowText;          // the next character comes from a key that ran a command
    Key hotkeyLead;           // the last key, when it starts a sequence such as "G G"
    const R_Font *monoFont;   // the inspector's, at its size; NULL until made
    PlatformCursor cursor;    // the pointer's shape the last build asked for, over an edge that drags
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
    Prog_Notice notices[Prog_MaxNotices];  // oldest first
    u32 noticeCount;
    u64 noticeIds;
    // One save of each list at a time, since two writing one file at once collide; what one saves next, for a change during its save, waits
    // in saveNext.
    b32 saving[13];           // bookmarks, recents, folder views, menu pins, quick commands, muted notices, hidden menu items, menu order, torrents, hidden places, places' order, groups, servers
    P_Job *saveNext[13];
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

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

// The window's own, which its frame and its input keep.
typedef struct Prog_WindowState {
    UI_Vec2 focusMouse;       // where the pointer was in the last build, whose moves hand the panel under it the keyboard
    // The system's window move loop is modal, so a move is requested during a frame and run between frames.
    b32 moveRequested;
    f32 zoomWheel;            // wheel travel with Ctrl held that has not made a whole step yet
    f32 sizeWheel;            // the same with Alt held, for the font size and spacing
    b32 mcpWanted;            // the channel agents reach the window on listens, as the settings' mcp asked
    u64 mcpRetryAt;           // when a listen that failed, as another window held the channel, is tried again
    b32 separateWindow;       // started as a window of its own beside the one already open
    b32 leavesSession;        // the Setup window for uninstalling, which saves no session on exit
    f32 sheetCorner;          // the radius of the panels' sheet where it meets the sidebar under the title bar, 0 where it is square
} Prog_WindowState;

typedef struct Prog_State {
    // What every part works with.
    Arena frameArena;
    UI_Context ui;
    Arena queueArenas[Prog_Queue_Count];
    P_JobQueue queues[Prog_Queue_Count];
    P_JobWakeCallback *wake;  // wakes the window from another thread, as the workers and the watches of folders do
    void *wakeUser;
    Prog_Command *commandFirst;
    Prog_Command *commandLast;
    u64 wakeAt;               // when the frame wants another without input, for what shows only after a while; 0 for no such time
    PlatformCursor cursor;    // the pointer's shape the last build asked for, over an edge that drags
    b32 swallowText;          // the next character comes from a key that ran a command
    u16 hotToolbarCommand;    // the command of the toolbar button under the pointer, which a press during a rename leaves to its click
    // The app's, not the tests': the window is opening, and what its first frames do not show waits until Prog_Opened, as measuring folders,
    // git and warming up, so that the disk and the workers are the listing's and the icons'.
    b32 opening;
    // The folders of the settings and of the cache, in settingsArena, when the app sets them.
    Arena settingsArena;
    String configDirectory, cacheDirectory;
    // The fonts besides the UI's own, which the app makes at the sizes wanted; that one while unset.
    const R_Font *monoFont;     // the inspector's
    const R_Font *smallFont;    // the details columns', Sonora's label size
    const R_Font *sectionFont;  // the sidebar's section titles
    const R_Font *titleFont;    // the Settings screen's page titles, Sonora's title size
    const R_Font *smallIcons;   // the icons at about two thirds of their size
    const R_Font *mediumIcons;  // and at four fifths, for an icon that fills more of its square than those beside it
    // The core's parts.
    Prog_HotkeysState hotkeys;
    Prog_TooltipState tooltip;
    Prog_DropState drop;
    Prog_NoticesState notices;
    Prog_SavesState saves;
    Prog_IconsState icons;
    Prog_ProgramsState programs;
    Prog_LanguagesState languages;
    // The features'.
    Prog_BrowserState browser;
    Prog_SidebarState sidebar;
    Prog_FilesState files;
    Prog_MenuState menu;
    Prog_InspectorState inspector;
    Prog_PlayerState player;
    Prog_UsageState usage;
    Prog_PaletteState palette;
    Prog_GoToState goTo;
    Prog_IndexState index;
    Prog_OptionValues options;
    Prog_SettingsState settings;
    Prog_SetupState setup;
    Prog_ServersState servers;
    Prog_OpenedState opened;
    Prog_GitState git;
    Prog_TorrentsState torrents;
    Prog_MutedState muted;
    Prog_UpdatesState updates;
    // The window's own.
    Prog_WindowState window;
    // The current panel's parts, and its shown tab's.
#define Prog__StateField(type, name) type name;
    Prog_PanelFields(Prog__StateField)
    Prog_TabFields(Prog__StateField)
#undef Prog__StateField
    // The panels. The current one's slot holds nothing while it is current; the active one has the keyboard and is current between frames.
    Prog_Panel panels[Prog_MaxPanels];
    u32 panelCount;
    u32 currentPanel;
    u32 activePanel;
    u64 nextPanelId;
    u64 nextTabId;
    Prog_Split splits[Prog_MaxSplits];
} Prog_State;

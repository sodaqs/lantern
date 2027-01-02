#pragma once

// The settings: the file, the Settings screen, the themes and fonts, and Lantern Setup.

// The options the Settings screen shows, each kept in Settings.conf.
typedef enum Prog_Option {
    Prog_Option_Language,
    Prog_Option_Font,
    Prog_Option_FontSize,
    Prog_Option_InspectorFont,
    Prog_Option_InspectorFontSize,
    Prog_Option_Borders,
    Prog_Option_Spacing,
    Prog_Option_Animations,
    Prog_Option_RoundCorners,
    Prog_Option_InlineSubmenus,
    Prog_Option_QuickActions,
    Prog_Option_Tooltips,
    Prog_Option_StatusBar,
    Prog_Option_SidebarFilter,
    Prog_Option_TabList,
    Prog_Option_TabStyle,
    Prog_Option_SystemScheme,
    Prog_Option_ColorScheme,
    Prog_Option_LightScheme,
    Prog_Option_DarkScheme,
    Prog_Option_ColorGroups,
    Prog_Option_ColorClear,
    Prog_Option_ColorCaption,
    Prog_Option_ColorBackground,
    Prog_Option_ColorSurface,
    Prog_Option_ColorForeground,
    Prog_Option_ColorInner,
    Prog_Option_ColorBorder,
    Prog_Option_ColorOutline,
    Prog_Option_ColorSeparator,
    Prog_Option_ColorAlternatingRow,
    Prog_Option_ColorIconTint,
    Prog_Option_ColorText,
    Prog_Option_ColorSecondary,
    Prog_Option_ColorGroup,
    Prog_Option_ColorFile,
    Prog_Option_ColorFolder,
    Prog_Option_ColorWarning,
    Prog_Option_ColorProgress,
    Prog_Option_ColorSelection,
    Prog_Option_ColorRectSelection,
    Prog_Option_ColorMatch,
    Prog_Option_ColorHidden,
    Prog_Option_ColorHover,
    Prog_Option_ColorDisabled,
    Prog_Option_ColorContentHover,
    Prog_Option_ColorContentSelection,
    Prog_Option_ColorContentDisabledSelection,
    Prog_Option_ColorOutlineHover,
    Prog_Option_ColorOutlineSelection,
    Prog_Option_ColorOutlineDisabledSelection,
    Prog_Option_ColorMatchHover,
    Prog_Option_ColorMatchSelection,
    Prog_Option_ColorMatchDisabledSelection,
    // The inspector's code, past the reference's groups.
    Prog_Option_ColorCodeKeyword,
    Prog_Option_ColorCodeString,
    Prog_Option_ColorCodeNumber,
    Prog_Option_ColorCodeHeading,
    Prog_Option_AlternatingRows,
    Prog_Option_InactiveOpacity,
    Prog_Option_ShowFileExtension,
    Prog_Option_ShowHiddenFiles,
    Prog_Option_ShowSystemFiles,
    Prog_Option_LongPaths,
    Prog_Option_ShortenedPaths,
    Prog_Option_Breadcrumbs,
    Prog_Option_SidebarTree,
    Prog_Option_PinnedPlaces,
    Prog_Option_ShowCheckboxes,
    Prog_Option_ConfirmEmptyTrash,
    Prog_Option_GitFetch,
    Prog_Option_CompressionLevel,
    Prog_Option_VideoCodec,
    Prog_Option_VideoQuality,
    Prog_Option_AudioFormat,
    Prog_Option_DownloadAudio,
    Prog_Option_DownloadPlaylist,
    Prog_Option_DeleteFinishedTorrents,
    Prog_Option_AudioVolume,
    Prog_Option_VideoAutoplay,
    Prog_Option_VideoMuted,
    Prog_Option_Notices,
    Prog_Option_NoticesPlace,
    Prog_Option_MutedNotices,
    Prog_Option_NoticesInSidebar,
    Prog_Option_CheckUpdates,
    Prog_Option_StoreRecents,
    Prog_Option_ShowRecents,
    Prog_Option_SortRecents,
    Prog_Option_LoadThumbnails,
    Prog_Option_CalcFolderSizes,
    Prog_Option_CalcFolderSizesSSD,
    Prog_Option_CalcFolderSizesHDD,
    Prog_Option_CalcFolderSizesNetwork,
    Prog_Option_ActOnPress,
    Prog_Option_SingleClick,
    Prog_Option_SingleClickFoldersOnly,
    Prog_Option_HoverToSelect,
    Prog_Option_HoverToFocus,
    Prog_Option_UnderlineOnHover,
    Prog_Option_DoubleClickToParent,
    Prog_Option_ClickToRename,
    Prog_Option_Overscroll,
    Prog_Option_ReverseScroll,
    Prog_Option_CharacterKeyAction,
    Prog_Option_InspectorLayout,
    Prog_Option_HighlightCode,
    Prog_Option_LoadOnStartup,
    Prog_Option_NewTabShow,
    Prog_Option_NewTabView,
    Prog_Option_SingleWindow,
    Prog_Option_GoToWindow,
    Prog_Option_Mcp,
    Prog_Option_VSync,
    Prog_Option_Transparency,
    Prog_Option_WindowOpacity,
    Prog_Option_PopupBlur,
    Prog_Option_PopupOpacity,
    Prog_Option_Backdrop,
    Prog_Option_WindowOpening,
    Prog_Option_Count,
} Prog_Option;

// The Settings screen's tabs, across its top under the search box.
typedef enum Prog_SettingsTab {
    Prog_SettingsTab_General,
    Prog_SettingsTab_Appearance,
    Prog_SettingsTab_Files,
    Prog_SettingsTab_Mouse,
    Prog_SettingsTab_Inspector,
    Prog_SettingsTab_Shortcuts,
    Prog_SettingsTab_Count,
} Prog_SettingsTab;

// The groups of the Settings screen's tabs, each named at the left of its rows; Shortcuts has the commands' groups instead.
typedef enum Prog_SettingsGroup {
    Prog_SettingsGroup_General,
    Prog_SettingsGroup_Notifications,
    Prog_SettingsGroup_System,
    Prog_SettingsGroup_About,
    Prog_SettingsGroup_Theme,
    Prog_SettingsGroup_Window,
    Prog_SettingsGroup_Interface,
    Prog_SettingsGroup_Layout,
    Prog_SettingsGroup_Showing,
    Prog_SettingsGroup_Paths,
    Prog_SettingsGroup_FolderSizes,
    Prog_SettingsGroup_Recents,
    Prog_SettingsGroup_Safety,
    Prog_SettingsGroup_Clicking,
    Prog_SettingsGroup_Pointing,
    Prog_SettingsGroup_Scrolling,
    Prog_SettingsGroup_Typing,
    Prog_SettingsGroup_Inspector,
    Prog_SettingsGroup_Media,
    Prog_SettingsGroup_Downloads,
    Prog_SettingsGroup_Archives,
    Prog_SettingsGroup_Count,
} Prog_SettingsGroup;

// A row of the Settings screen: an option, one of the rows past them that are not, or on Shortcuts a command, by its kind past
// Prog_SettingsRow_Command.
enum {
    Prog_SettingsRow_Themes = Prog_Option_Count,  // the themes' cards
    Prog_SettingsRow_About,                       // the logo, the name and the version
    Prog_SettingsRow_Update,                      // a newer version to update to
    Prog_SettingsRow_Setup,                       // Lantern Setup
    Prog_SettingsRow_Source,                      // the repository on GitHub
    Prog_SettingsRow_Command = 0x1000,
};

typedef enum Prog_OptionControl {
    Prog_OptionControl_Switch,
    Prog_OptionControl_Stepper,
    Prog_OptionControl_Slider,
    Prog_OptionControl_Choice,
    Prog_OptionControl_Font,  // a font family's name, chosen from the installed ones
    Prog_OptionControl_Expand,  // opens and closes the rows after it
    Prog_OptionControl_Color,   // one of the scheme's colors, which the color picker changes
    Prog_OptionControl_Muted,   // how many kinds of notice are muted, and a button that shows them again
    Prog_OptionControl_Count,
} Prog_OptionControl;

typedef struct Prog_OptionDesc {
    String label;
    String tooltip;
    enum8(Prog_OptionControl) control;
    i32 least, most;         // a stepper's or slider's values; a choice's are its names, from 0
    const String *choices;   // the names, as Settings.conf has them, of a choice's values
    u32 choiceCount;
    String setting;          // its name in Settings.conf
} Prog_OptionDesc;

// What a start without folders to open shows: the last run's panels and tabs, This PC or the home folder.
typedef enum Prog_Startup {
    Prog_Startup_LastSession,
    Prog_Startup_Root,
    Prog_Startup_Home,
    Prog_Startup_Count,
} Prog_Startup;

// What a new tab shows: This PC, the home folder or the folder the current tab shows.
typedef enum Prog_NewTab {
    Prog_NewTab_Root,
    Prog_NewTab_Home,
    Prog_NewTab_Current,
    Prog_NewTab_Count,
} Prog_NewTab;

typedef struct Prog_RecentRank {
    u32 ordinal;  // when it was last opened
    u8 score;     // 0 to 10, up one each time it is opened
    u8 decay;     // listings that showed it since it was last opened, up to 10
    b8 file;      // a file opened from a list, which only the listings mark
    b8 hidden;    // as the list marks it when it was last opened, which dims it as the list does
} Prog_RecentRank;

// How the window comes as it opens on Windows, which eases it in and draws no blur behind it until it is done: as Windows has it, so that a
// see-through one is clear until then; opaque until then, turning to glass from there, as it is restored too; or at once, without being eased in.
typedef enum Prog_WindowOpening {
    Prog_WindowOpening_Standard,
    Prog_WindowOpening_Smooth,
    Prog_WindowOpening_Instant,
    Prog_WindowOpening_Count,
} Prog_WindowOpening;

// How tabs are drawn: rounded rectangles apart from one another, as Brave's, or the shown one joined to the toolbar under it, its
// sides curving out into the strip's line, as Chrome's.
typedef enum Prog_TabStyle {
    Prog_TabStyle_Rounded,
    Prog_TabStyle_Classic,
    Prog_TabStyle_Count,
} Prog_TabStyle;

// Where along the window's foot the notices go.
typedef enum Prog_NoticePlace {
    Prog_NoticePlace_Center,
    Prog_NoticePlace_Right,
    Prog_NoticePlace_Count,
} Prog_NoticePlace;

// How long the recents are kept: across runs, until the app closes, or not at all.
typedef enum Prog_StoreRecents {
    Prog_StoreRecents_Persistent,
    Prog_StoreRecents_Session,
    Prog_StoreRecents_Never,
    Prog_StoreRecents_Count,
} Prog_StoreRecents;

// Where the inspector goes: to the right of the list or below it, by the panel's shape for Auto.
typedef enum Prog_InspectorLayout {
    Prog_InspectorLayout_Auto,
    Prog_InspectorLayout_Right,
    Prog_InspectorLayout_Below,
    Prog_InspectorLayout_Count,
} Prog_InspectorLayout;

// How many themes Lantern comes with, which the custom ones follow in the choices.
#define Prog_BuiltInSchemes 10
// The first built-in scheme, shown where the settings name none, and the light one that "light" names.
#define Prog_DefaultScheme "lantern-dark"
#define Prog_LightScheme 2
// A custom scheme's file in the settings folder ends so, after its name.
#define Prog_SchemeExtension S(".scheme")
// The colors a scheme is made of, its groups, as the Settings screen lists them from Prog_Option_ColorClear on.
#define Prog_ColorGroupCount 37

// A font family's name from the settings, empty for the default.
typedef struct Prog_FontName {
    u32 length;
    char text[64];
} Prog_FontName;

// The family the UI is drawn in without a font of the settings' own: Inter, as Sonora's is, which Lantern carries (Lib/Inter); the characters it
// lacks come from the system's sans-serif font, Segoe UI on Windows. The inspector's is then P_FixedFont.
#define Prog_DefaultFont S("Inter")
#define Prog_FallbackFont S("sans-serif")
// The UI's text size in logical pixels at a scale of 1, Sonora's.
#define Prog_FontPixels 14.0f

global const Prog_OptionDesc Prog_Options[Prog_Option_Count];

// The most rows a tab can show: the commands on Shortcuts, or the rows and the theme's colors.
#define Prog_SettingsMaxRows (CArrayCount(Prog_PaletteTree) + CArrayCount(Prog_SettingsRows) + Prog_ColorGroupCount)

// The options, as the settings have them, which every part reads and the settings alone set.
typedef struct Prog_OptionValues {
    b32 menuInline;           // submenus open inside their menu, under their item, rather than beside it
    b32 menuQuickActions;     // the menu of selected items starts with a row of buttons for cutting, copying, renaming and deleting them
    // The quick actions the row shows, in its order, as Prog_QuickAction values; the rest are hidden. menus.quick.order keeps them.
    u8 quickOrder[Prog_QuickAction_Count];
    u8 quickCount;
    b32 noTooltips;           // no tips under the pointer's resting place
    b32 gotoInside;           // goto.window = false: Go To opens over the window rather than in one of its own
    b32 checkUpdates;         // updates.check
    b32 systemScheme;           // the system's light or dark choice picks the light scheme or that one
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
    // What the lists show: names without their extensions, and the system's own files.
    b32 hideExtensions;
    b32 showSystem;
    // The breadcrumbs: from the drive rather than from the first known folder, and without the trail of visited folders.
    b32 fullPaths;
    b32 noTrail;
    // Which folders get their files' thumbnails, and which have their subfolders measured, by the kind of drive they are on.
    enum8(Prog_Thumbnails) thumbnailMode;
    // While several items are selected, the rows show boxes that check them in place of their icons.
    b32 showCheckboxes;
    b32 noTrashConfirm;       // emptying the Recycle Bin or the Trash does not ask first
    // git.fetch: the shown folder's repository is fetched from its remote now and then, which keeps the commits to pull counted.
    b32 gitFetch;
    b32 mcp;                  // agents reach the window through `lantern --mcp`, on the control channel
    b32 separateInstances;    // each run of the program opens a window of its own, rather than a tab in the one already open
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
    u8 videoQuality;  // its constant quality, 0 (best) to 51
    b32 downloadAudio;  // downloads by URL take the sound alone, as MP3
    b32 videoAutoplay;  // video.autoplay: a video the inspector shows plays at once, rather than waiting for Play
    b32 videoSound;     // video.muted = false: a video starts with its sound on
    b32 downloadPlaylist;  // the address of a video in a playlist downloads all of the playlist
    b32 deleteFinishedTorrents;  // a torrent downloaded whole sends its .torrent to the bin
    u8 audioVolume;     // how loud the inspector plays audio, 0 to 100
    enum8(Prog_NoticeLevel) noticeLevel;
    enum8(Prog_NoticePlace) noticePlace;
    b32 showTabList;       // tabs.list: the title bar's button for searching the tabs; off, Search Tabs (Ctrl+Shift+A) still opens there
    b32 showSidebarFilter; // sidebar.filter: the Quick Access filter's box over the sidebar; off, it shows only while it filters (Alt+F)
    b32 showStatusBar;     // statusbar: each panel's bottom bar, with the filter box, the counts and the view; off, the filter's box shows only while it filters
    b32 noticesInSidebar;  // notices.sidebar: the progress cards stack at the bottom of the sidebar while it shows
    b32 showRecents, sortRecents;
    b32 noVSync;
    enum8(Prog_WindowOpening) windowOpening;  // read as the window opens too, by Prog_StartupWindow
    b32 noHighlight;          // inspector.highlight = false: the inspector shows code in one color
    // The families of the UI's text and of the inspector's, by name.
    Prog_FontName font, inspectorFont;
    // The language Lantern shows its text in by its name, empty for English.
    Prog_FontName language;
    b32 noFolderSizes;
    b32 noFolderSizesSolidState, folderSizesSpinning, folderSizesNetwork;
    // The layout Load On Startup names, which takes the place of `startup` while there is one.
    u8 startupLayout[256];
    u32 startupLayoutLength;
    enum8(Prog_CharacterKeys) characterKeys;
    b32 sidebarTree;          // sidebar.tree: the sidebar's drives and shares unfold to their folders
    b32 pinnedPlaces;         // the bookmarks show the folders pinned to Explorer's Quick access after their own
    // See-through window with the glass theme, and what Windows draws behind it; the app applies both to the window.
    b32 transparent;
    enum8(PlatformBackdrop) glassBackdrop;
    f32 uiScale;              // 0 is 1
    b32 animationsOff;        // animations = false: menus, scrolling and the caret change at once
} Prog_OptionValues;

// The settings as they were read, the Settings screen, and what its options open.
typedef struct Prog_SettingsState {
    u64 hash;                   // Settings.conf and the scheme files as last applied
    P_DirectoryWatch watch;     // of the settings folder, which applies edits as they are saved
    // What Settings.conf last set the inspector's text size and layout to, and whether the lists show hidden items: they apply when the file changes
    // them, and the inspector's own controls and the shown tab's change them meanwhile.
    u32 fileFontSize;
    u8 fileLayout, fileHidden;  // their values + 1, 0 before any
    u8 scheme;                  // the settings' Theme, by its place among the built-in schemes and then the custom ones
    u8 lightScheme;             // the one the system's light mode brings, as scheme
    Prog_FontName schemeName, lightSchemeName;  // their names
    Prog_FontName darkSchemeName;               // theme.dark's, the one the system's dark mode brings while following it
    b32 systemDark;             // the system's choice of light or dark, as the settings last read it
    // Custom color schemes, a "<name>.scheme" file each in the settings folder: their names and their colors as "Group = #rrggbb" lines.
    Arena schemesArena;
    ArrayStr schemeNames, schemeTexts;
    u32 schemeGroups[Prog_ColorGroupCount];  // the shown scheme's colors as 0xRRGGBB, by Prog_Option_ColorClear's order
    b32 colorsExpanded;         // the Settings screen shows the custom theme's colors
    // The schemes' dropdown under a scheme option while open: that option + 1, and its highlighted row.
    u8 schemesOpen;
    u32 schemesHighlight;
    // The settings lines set this run without a config folder, which stand in for Settings.conf.
    Arena runArena;
    String runText;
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
    Prog_TextEdit hexEdit;
    u8 sliderOption;              // the option whose slider is being typed in, plus one, or 0
    b32 sliderInvalid;            // what was typed there does not read as a number
    b32 sliderDragged;            // the slider pressed has been dragged, so letting go sets it rather than starting to type
    Prog_TextEdit sliderEdit;
    u8 optionHovered;           // the option under the pointer, plus one
    // The Settings screen, in place of the panels while open: its tab, its search box, which has the keyboard while typing, and
    // the result highlighted under it; how far its page is scrolled and can be, in pixels; a row to bring into sight on the next build, and
    // the row lit after a search went to it, since when, each the row + 1.
    b32 open;
    u8 tab;
    b32 typing;
    Prog_TextEdit search;
    u32 highlight;
    f32 scroll, scrollMax;
    u32 jump;
    u32 marked;
    u64 markedAt;
    R_Rect searchRect;  // the search box and its results as last built, outside which a press stops typing
    R_Rect pageRect;    // the page's rows' room, which the wheel scrolls
    f32 grab;           // the scroll where the scroll bar's thumb was taken
    // The installed font families once listed, which the font picker offers for the option fontOption.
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
    // A hotkey chip being rebound: the next key press replaces hotkey hotkeySlot of hotkeyKind, or adds one when the slot is past its last;
    // with hotkeyAsking its delete button asked whether to delete it instead, in a box at hotkeyAskAt.
    enum16(Prog_CommandKind) hotkeyKind;  // None while no chip is
    u8 hotkeySlot;
    b32 hotkeyAsking;
    UI_Vec2 hotkeyAskAt;
    b32 hotkeyChipShown;      // the build drew the chip, which stops recording once it is out of sight
    b32 longPaths;            // the system lets programs use paths longer than 260 characters, as last read
    b32 longPathsSetting;     // and a job is asking it to change that
} Prog_SettingsState;

// Lantern Setup, a page in place of the panels while open, on Windows only.
typedef struct Prog_SetupState {
    b32 open;
    Arena arena;
    P_Install install;    // as it was found
    b32 desktop, onPath, asDefault, menu;  // its switches, as set on the page
    R_TextureHandle logo;
    R_TextureHandle fade; // white, its alpha easing to nothing at both ends, which Setup's lines are drawn with in their color
    i32 logoSize;
    u64 openedAt;         // when Setup last opened, from which its logo comes in
    const R_Font *fonts[4];  // the page's text at its sizes, which the frame makes while it is open
} Prog_SetupState;

// Themes.c
function void Prog_LoadSchemes(Prog_State *state);
function void Prog_SetScheme(Prog_State *state, String name, String text, b32 remove);
function b32 Prog_ForkScheme(Prog_State *state, u32 scheme, Prog_Option option);
function u8 Prog_ShownScheme(const Prog_State *state, String *name);
function u32 Prog_ChoiceAt(Prog_Option option, u32 place);
function R_Color Prog_HexColor(u32 hex);
function Prog_Theme Prog__ThemeFromScheme(const u32 *groups);
function b32 Prog_ParseColor(String text, R_Color *color);
function u32 Prog_BuiltInScheme(String name, u32 *groups);
function void Prog_ReadSchemeText(String text, u32 *groups);
function u8 Prog__UseScheme(const Prog_State *state, String name, u32 *groups);
function String Prog_SchemeText(Arena *arena, const u32 *groups);
function void Prog_SchemesDropdown(Prog_State *state, const Prog_Metrics *m);

// Settings.c
function void Prog_SettingsSettle(Prog_State *state);
function b32 Prog_SettingsTick(Prog_State *state);
function b32 Prog_OptionApplies(Prog_State *state, Prog_Option option);
function void Prog_ApplySettings(Prog_State *state, String text);
function void Prog_ShowLanguage(Prog_State *state, String name);
function void Prog_ReloadSettingsFile(Prog_State *state);
function String Prog_SettingsTemplate(Arena *arena, const Prog_State *state);
function void Prog_ToggleSettings(Prog_State *state);
function void Prog_CloseSettings(Prog_State *state);
function void Prog_CloseDropdowns(Prog_State *state);
function void Prog_SettingsFrameBegin(Prog_State *state);
function void Prog_SettingsFrameEnd(Prog_State *state);
function void Prog_OpenSchemes(Prog_State *state, Prog_Option option);
function b32 Prog_SettingOn(String value);
function String Prog_SettingFromFile(Arena *arena, String configDirectory, String name);

// Options.c
function void Prog_ReadLongPaths(Prog_State *state);
function void Prog_WriteSetting(Prog_State *state, String name, String value);
function void Prog_SetTransparent(Prog_State *state, b32 transparent);
function void Prog_SetOptionText(Prog_State *state, Prog_Option option, String text);
function void Prog_PickerTyped(Prog_State *state);
function void Prog_BeginSliderEdit(Prog_State *state, Prog_Option option);
function b32 Prog_EndSliderEdit(Prog_State *state, b32 keep);
function u32 Prog_SettingsFind(Prog_State *state, u32 *out, u32 max);
function u32 Prog_SettingsRowTab(u32 row, u32 *group);
function const String *Prog_OptionChoices(const Prog_State *state, Prog_Option option, Arena *arena, u32 *count);
function i32 Prog_OptionValue(const Prog_State *state, Prog_Option option);
function void Prog_SetOption(Prog_State *state, Prog_Option option, i32 value);
function b32 Prog_OptionIsDefault(const Prog_State *state, Prog_Option option);
function void Prog_RestoreOption(Prog_State *state, Prog_Option option);
function void Prog_SetHotkeys(Prog_State *state, Prog_CommandKind kind, const Prog_Hotkey *hotkeys, u32 count);
function void Prog_PreviewOption(Prog_State *state, Prog_Option option, i32 value);
function String Prog_CommandGroupIcon(u32 group);
function u32 Prog_SettingsTabRows(Prog_State *state, u32 tab, u32 *out, u8 *groups);
function void Prog_SettingsRowText(u32 row, b32 english, String *label, String *tooltip);
function void Prog__QueueOption(Prog_State *state, Prog_Option option, i32 value, u64 order, b32 preview);
function String Prog__OptionName(Arena *arena, Prog_Option option, String name);

// Fonts.c
function u32 Prog_FontMatches(const Prog_State *state, u32 *out);
function String Prog_FontDefault(const Prog_State *state, Prog_Option option);
function String Prog__FontChosen(const Prog_State *state, Prog_Option option);
function void Prog_OpenFontPicker(Prog_State *state, Prog_Option option);
function void Prog_OpenColorPicker(Prog_State *state, Prog_Option option);
function void Prog_ReleaseFontPreviews(Prog_State *state);
function void Prog_FontsDropdown(Prog_State *state, const Prog_Metrics *m);

// HotkeyChips.c
function f32 Prog_HotkeyChipWidth(const Prog_HotkeyChip *chip, const Prog_Metrics *m);
function void Prog_HotkeyChipButton(Prog_State *state, String identity, Prog_CommandKind kind, const Prog_HotkeyChip *chip, f32 slotHeight, b32 lit, const Prog_Metrics *m);
function void Prog_HotkeyQuestion(Prog_State *state, const Prog_Metrics *m);

// ColorPicker.c
function void Prog_PickColor(Prog_State *state, u32 channel, f32 value);
function void Prog_CloseColorPicker(Prog_State *state);
function void Prog_ReleasePickerPictures(Prog_State *state);
function void Prog_PickHex(Prog_State *state, u32 rgb);
function String Prog_PickerFieldText(Prog_State *state, Arena *arena, u32 field);
function void Prog_EndHexEdit(Prog_State *state, b32 keep);
function R_Color Prog_OptionColor(const Prog_State *state, Prog_Option option);
function void Prog_RgbToHsb(R_Color color, f32 *hue, f32 *saturation, f32 *brightness);
function R_Color Prog_HsbToRgb(f32 hue, f32 saturation, f32 brightness, f32 alpha);
function void Prog_ColorPicker(Prog_State *state, const Prog_Metrics *m);

// SettingsRows.c
function String Prog_SettingsTabIcon(u32 tab);
function String Prog_SettingsGroupName(u32 group);
function f32 Prog__SettingsRowHeight(const Prog_Metrics *m);
function f32 Prog__SettingsRowSize(Prog_State *state, u32 row, f32 width, const Prog_Metrics *m);
function void Prog__SettingsRow(Prog_State *state, u32 row, f32 x, f32 y, f32 width, f32 height, f32 lit, const Prog_Metrics *m);

// SettingsScreen.c
function void Prog_SettingsScreen(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m);

// Setup.c
function void Prog_ReadSetup(Prog_State *state);
function void Prog_OpenSetup(Prog_State *state);
function void Prog__LoadLogo(Prog_State *state);
function void Prog_SetupWindowButtons(Prog_State *state, f32 scale, const Prog_Metrics *m);
function void Prog_SetupPage(Prog_State *state, const Prog_Metrics *m);

// SettingsInput.c
function b32 Prog_RebindInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_SetupInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_SchemesInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_HexInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_SliderInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_ColorPickerInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_SettingsInput(Prog_State *state, const PlatformEvent *event, u64 order);

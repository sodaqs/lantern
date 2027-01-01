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

// How long the recents are kept: across runs, until the app closes, or not at all.
typedef enum Prog_StoreRecents {
    Prog_StoreRecents_Persistent,
    Prog_StoreRecents_Session,
    Prog_StoreRecents_Never,
    Prog_StoreRecents_Count,
} Prog_StoreRecents;

// Which folders' icon views show their files' thumbnails; those that do not show the files' type icons.
typedef enum Prog_Thumbnails {
    Prog_Thumbnails_LocalDisk,
    Prog_Thumbnails_Never,
    Prog_Thumbnails_Always,
    Prog_Thumbnails_Count,
} Prog_Thumbnails;

// Where the inspector goes: to the right of the list or below it, by the panel's shape for Auto.
typedef enum Prog_InspectorLayout {
    Prog_InspectorLayout_Auto,
    Prog_InspectorLayout_Right,
    Prog_InspectorLayout_Below,
    Prog_InspectorLayout_Count,
} Prog_InspectorLayout;

// Default and the reference's six, which the custom schemes follow.
#define Prog_BuiltInSchemes 8
// The first built-in scheme, shown where the settings name none, and the light one that "light" names.
#define Prog_DefaultScheme "lantern-dark"
#define Prog_LightScheme 2
// A custom scheme's file in the settings folder ends so, after its name.
#define Prog_SchemeExtension S(".scheme")
// The colors a scheme is made of, its groups, as the Settings screen lists them from Prog_Option_ColorClear on.
#define Prog_ColorGroupCount 37

// The installed font families, sorted by name and each once.
typedef struct Prog_FontsListed {
    String *names;
    u64 count;
} Prog_FontsListed;

// A font family's name from the settings, empty for the default.
typedef struct Prog_FontName {
    u32 length;
    char text[64];
} Prog_FontName;

// The families the UI and the inspector are drawn in without a font of the settings' own. The UI's is Inter, as Sonora's is, which Lantern
// carries (Lib/Inter); the characters it lacks come from the system's sans-serif font, Segoe UI on Windows.
#define Prog_DefaultFont S("Inter")
#define Prog_FallbackFont S("sans-serif")
// The UI's text size in logical pixels at a scale of 1, Sonora's.
#define Prog_FontPixels 14.0f

#if defined(_WIN32)
#define Prog_DefaultInspectorFont S("Consolas")
#else
#define Prog_DefaultInspectorFont S("monospace")
#endif
global const Prog_OptionDesc Prog_Options[Prog_Option_Count];

// The most rows a tab can show: the commands on Shortcuts, or the rows and the theme's colors.
#define Prog_SettingsMaxRows (CArrayCount(Prog_PaletteTree) + CArrayCount(Prog_SettingsRows) + Prog_ColorGroupCount)

// Themes.c
function void Prog_LoadSchemes(Prog_State *state);
function void Prog_SetScheme(Prog_State *state, String name, String text, b32 remove);
function b32 Prog_ForkScheme(Prog_State *state, u32 scheme, Prog_Option option);
function u8 Prog_ShownScheme(const Prog_State *state, String *name);
function u32 Prog_ChoiceAt(Prog_Option option, u32 place);
function R_Color Prog__HexColor(u32 hex);
function Prog_Theme Prog__ThemeFromScheme(const u32 *groups);
function b32 Prog__ParseColor(String text, R_Color *color);
function u32 Prog__BuiltInScheme(String name, u32 *groups);
function void Prog__ReadSchemeText(String text, u32 *groups);
function u8 Prog__UseScheme(const Prog_State *state, String name, u32 *groups);
function String Prog_SchemeText(Arena *arena, const u32 *groups);
function void Prog__SchemesDropdown(Prog_State *state, const Prog_Metrics *m);

// Settings.c
function b32 Prog_OptionApplies(Prog_State *state, Prog_Option option);
function void Prog_ApplySettings(Prog_State *state, String text);
function void Prog_ReloadSettingsFile(Prog_State *state);
function String Prog_SettingsTemplate(Arena *arena, const Prog_State *state);
function void Prog__ToggleSettings(Prog_State *state);
function void Prog__OpenSchemes(Prog_State *state, Prog_Option option);
function b32 Prog__SettingOn(String value);
function String Prog_SettingFromFile(Arena *arena, String configDirectory, String name);

// Options.c
function void Prog__WriteSetting(Prog_State *state, String name, String value);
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
function String Prog__FontDefault(const Prog_State *state, Prog_Option option);
function String Prog__FontChosen(const Prog_State *state, Prog_Option option);
function void Prog__OpenFontPicker(Prog_State *state, Prog_Option option);
function void Prog__CloseFontPicker(Prog_State *state);
function void Prog__OpenColorPicker(Prog_State *state, Prog_Option option);
function void Prog__ReleaseFontPreviews(Prog_State *state);
function void Prog__FontsDropdown(Prog_State *state, const Prog_Metrics *m);

// HotkeyChips.c
function f32 Prog__HotkeyChipWidth(const Prog_HotkeyChip *chip, const Prog_Metrics *m);
function void Prog__HotkeyChipButton(Prog_State *state, String identity, Prog_CommandKind kind, const Prog_HotkeyChip *chip, f32 slotHeight, b32 lit, const Prog_Metrics *m);
function void Prog__HotkeyQuestion(Prog_State *state, const Prog_Metrics *m);

// ColorPicker.c
function void Prog_PickColor(Prog_State *state, u32 channel, f32 value);
function void Prog_CloseColorPicker(Prog_State *state);
function void Prog_PickHex(Prog_State *state, u32 rgb);
function String Prog_PickerFieldText(Prog_State *state, Arena *arena, u32 field);
function void Prog_EndHexEdit(Prog_State *state, b32 keep);
function R_Color Prog_OptionColor(const Prog_State *state, Prog_Option option);
function void Prog_RgbToHsb(R_Color color, f32 *hue, f32 *saturation, f32 *brightness);
function R_Color Prog_HsbToRgb(f32 hue, f32 saturation, f32 brightness, f32 alpha);
function void Prog__ColorPicker(Prog_State *state, const Prog_Metrics *m);

// SettingsRows.c
function String Prog_SettingsTabIcon(u32 tab);
function String Prog_SettingsGroupName(u32 group);
function f32 Prog__SettingsRowHeight(const Prog_Metrics *m);
function f32 Prog__SettingsRowSize(Prog_State *state, u32 row, f32 width, const Prog_Metrics *m);
function void Prog__SettingsRow(Prog_State *state, u32 row, f32 x, f32 y, f32 width, f32 height, f32 lit, const Prog_Metrics *m);

// SettingsScreen.c
function void Prog__SettingsScreen(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m);

// Setup.c
function void Prog__ReadSetup(Prog_State *state);
function void Prog__OpenSetup(Prog_State *state);
function void Prog__LoadLogo(Prog_State *state);
function void Prog__SetupWindowButtons(Prog_State *state, f32 scale, const Prog_Metrics *m);
function void Prog__SetupPage(Prog_State *state, const Prog_Metrics *m);

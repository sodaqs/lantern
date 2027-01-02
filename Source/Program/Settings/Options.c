// The options of the Settings screen: what each is called, the values it takes, and setting one.

// Reads whether the system lets programs use long paths.
function void Prog_ReadLongPaths(Prog_State *state) { state->settings.longPaths = P_LongPathsEnabled(); }

function void Prog__LongPathsRun(P_Job *job)
{
    const b32 *on = job->input;
    P_SetLongPaths(*on);
}

// As the system has it now, whatever became of the question.
function b32 Prog__LongPathsDone(Prog_State *state, P_Job *job)
{
    (void)job;
    Prog_ReadLongPaths(state);
    state->settings.longPathsSetting = false;
    return true;
}

global const Prog_JobType Prog_LongPathsJob = { .name = "LongPaths", .queue = Prog_Queue_Quick, .run = Prog__LongPathsRun, .done = Prog__LongPathsDone };

// Asks the system, in a job as it waits for the administrator's consent, to let programs use long paths or not.
function void Prog_SetLongPaths(Prog_State *state, b32 on)
{
    if (state->settings.longPathsSetting || on == state->settings.longPaths) return;
    P_Job *job = Prog_JobCreate(state, &Prog_LongPathsJob, Prog_JobOwner_Window);
    b32 *input = job->input = ArenaPushStruct(&job->arena, b32);
    *input = on;
    state->settings.longPathsSetting = true;
    P_JobSubmit(job);
}

// The options the Settings screen shows, by Prog_Option; Prog_SettingsRows puts them on its tabs.
global const String Prog_OptionSwitch[] = { SInit("false"), SInit("true") };
// English, then the built-in languages; the custom ones follow.
global const String Prog_OptionLanguages[] = { NoTrInit("English"), NoTrInit("Deutsch"), SInit("Espa\u00F1ol"), SInit("Fran\u00E7ais"), NoTrInit("Polski"), SInit("Portugu\u00EAs"), SInit("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"), SInit("\u7B80\u4F53\u4E2D\u6587") };
global const String Prog_OptionCorners[] = { SInit("square"), SInit("round") };
global const String Prog_OptionLayouts[] = { SInit("auto"), SInit("right"), SInit("below") };
global const String Prog_OptionThumbnails[] = { SInit("never"), SInit("local"), SInit("always") };
global const String Prog_OptionBorders[] = { SInit("1"), SInit("1.5"), SInit("2"), SInit("2.5"), SInit("3") };
global const Prog_OptionDesc Prog_Options[Prog_Option_Count] = {
    [Prog_Option_Language] = { TrInit("Language"), TrInit("The language of Lantern's text. Create Custom Language starts a translation of your own, as a file to fill in."),
                               Prog_OptionControl_Choice, 0, 0, Prog_OptionLanguages, CArrayCount(Prog_OptionLanguages), SInit("language") },
    [Prog_Option_Font] = { TrInit("Font"), TrInit("The system-installed font name that is applied to the entire UI."), Prog_OptionControl_Font, 0, 0, NULL, 0, SInit("font") },
    [Prog_Option_InspectorFont] = { TrInit("Inspector Font"), TrInit("The system-installed font used when previewing text contents in the inspector."), Prog_OptionControl_Font, 0, 0,
                                    NULL, 0, SInit("inspector.font") },
    [Prog_Option_FontSize] = { TrInit("Font Size"), TrInit("Determines the scale of the whole UI."), Prog_OptionControl_Stepper, 9, 37, NULL, 0, SInit("scale") },
    [Prog_Option_InspectorFontSize] = { TrInit("Inspector Font Size"), TrInit("Specifies the font size used to display text contents in the inspector."), Prog_OptionControl_Stepper,
                                        Prog_InspectorFontMin, Prog_InspectorFontMax, NULL, 0, SInit("inspector.fontSize") },
    [Prog_Option_Borders] = { TrInit("Border Size"), TrInit("Thickness of the lines between areas and of the outlines of panels, tabs and popups."),
                              Prog_OptionControl_Choice, 0, 0, Prog_OptionBorders, CArrayCount(Prog_OptionBorders), SInit("borders") },
    [Prog_Option_Spacing] = { TrInit("Spacing"), TrInit("Defines the space between items in a list."), Prog_OptionControl_Slider, 0, 13, NULL, 0, SInit("spacing") },
    [Prog_Option_Animations] = { TrInit("Animations"), TrInit("Applies animations to new popups, view scrolling, text cursor, etc."), Prog_OptionControl_Switch, 0, 1,
                                 Prog_OptionSwitch, 2, SInit("animations") },
    [Prog_Option_RoundCorners] = { TrInit("Round Corners"), TrInit("Applies rounding to the corners of UI elements such as popups, buttons, and selections."), Prog_OptionControl_Switch,
                                   0, 1, Prog_OptionCorners, 2, SInit("corners") },
    [Prog_Option_InlineSubmenus] = { TrInit("Inline Submenus"), TrInit("Opens a menu's submenus inside it, under their item, rather than beside it."), Prog_OptionControl_Switch, 0, 1,
                                     Prog_OptionSwitch, 2, SInit("menus.inline") },
    [Prog_Option_QuickActions] = { TrInit("Quick Actions"), TrInit("Shows buttons for cut, copy, rename and delete at the top of the selection's menu."),
                                   Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("menus.quick") },
    [Prog_Option_Tooltips] = { TrInit("Tooltips"), TrInit("Shows tips when the pointer rests on files, folders and buttons."), Prog_OptionControl_Switch, 0, 1,
                               Prog_OptionSwitch, 2, SInit("tooltips") },
    [Prog_Option_StatusBar] = { TrInit("Status Bar"), TrInit("Shows the bar at the bottom of each panel, with the filter box, the item counts and the view. Without it, the filter's box shows only while typing in it."),
                                Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("statusbar") },
    [Prog_Option_SidebarFilter] = { TrInit("Sidebar Filter"), TrInit("Shows the filter box at the top of the sidebar. Without it, Filter Quick Access (Alt+F) still shows it while typing in it."),
                                    Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("sidebar.filter") },
    [Prog_Option_TabList] = { TrInit("Tab List Button"), TrInit("Shows the button for searching the tabs in the title bar. Without it, Search Tabs (Ctrl+Shift+A) still opens the list there."),
                              Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("tabs.list") },
    [Prog_Option_TabStyle] = { TrInit("Tab Style"), TrInit("Rounded tabs stand apart from one another; classic ones join the toolbar under the shown tab."),
                               Prog_OptionControl_Choice, 0, 0, Prog_OptionTabStyles, CArrayCount(Prog_OptionTabStyles), SInit("tabs.style") },
    [Prog_Option_SystemScheme] = { TrInit("Follow the System"), TrInit("Use the light theme while the system is in light mode, and the dark theme while it is in dark mode."),
                                   Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("theme") },
    [Prog_Option_ColorScheme] = { TrInit("Theme"), TrInit("The colors Lantern is drawn in."),
                                  Prog_OptionControl_Choice, 0, 0, Prog_OptionSchemes, CArrayCount(Prog_OptionSchemes), SInit("theme") },
    [Prog_Option_LightScheme] = { TrInit("Light Theme"), TrInit("The theme while the system is in light mode."), Prog_OptionControl_Choice, 0, 0,
                                  Prog_OptionSchemes, CArrayCount(Prog_OptionSchemes), SInit("theme.light") },
    [Prog_Option_DarkScheme] = { TrInit("Dark Theme"), TrInit("The theme while the system is in dark mode."), Prog_OptionControl_Choice, 0, 0,
                                 Prog_OptionSchemes, CArrayCount(Prog_OptionSchemes), SInit("theme.dark") },
    [Prog_Option_ColorGroups] = { TrInit("Theme Colors"), TrInit("The theme's colors, each for a part of the window; a built-in theme is copied first to change them."),
                                  Prog_OptionControl_Expand, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorClear] = { TrInit("Clear"), TrInit("Background color visible only between panel borders."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorCaption] = { TrInit("Caption"), TrInit("Background color for the caption bar and the sidebar, which the panels lie on."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorBackground] = { TrInit("Background"), TrInit("Background color for panels and windows."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorSurface] = { TrInit("Surface"), TrInit("Background color for popups and floating regions like the footer."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorForeground] = { TrInit("Foreground"), TrInit("Color of scroll bars and of the bars that show how far a file has played."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorInner] = { TrInit("Inner"), TrInit("Background color for text field."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorBorder] = { TrInit("Border"), TrInit("Border color for panels and windows."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutline] = { TrInit("Outline"), TrInit("Outline color for UI elements like buttons and toggles."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorSeparator] = { TrInit("Separator"), TrInit("Color of the lines between groups of settings."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorAlternatingRow] = { TrInit("Alternating Row"), TrInit("Background color for alternating rows in lists and columns."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorIconTint] = { TrInit("Icon"), TrInit("Color of all non-system icons in the UI."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorText] = { TrInit("Text"), TrInit("Color of primary UI text."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorSecondary] = { TrInit("Secondary"), TrInit("Color for secondary text."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorGroup] = { TrInit("Group"), TrInit("Color for sections that can be opened or closed."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorFile] = { TrInit("File"), TrInit("Text color for file items."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorFolder] = { TrInit("Folder"), TrInit("Text color for folder items."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorWarning] = { TrInit("Warning"), TrInit("Background color for buttons requiring extra attention."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorProgress] = { TrInit("Progress"), TrInit("Fill color for slider and toggle."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorSelection] = { TrInit("Selection"), TrInit("Background color of selected items."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorRectSelection] = { TrInit("Rect selection"), TrInit("Color of the rectangle when selecting multiple items in a panel."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorMatch] = { TrInit("Match"), TrInit("Color for matching letters in filtered text."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorHidden] = { TrInit("Hidden Opacity"), TrInit("Controls the opacity of hidden/system files using the brightness value."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorHover] = { TrInit("Hover Opacity"), TrInit("Controls how strongly items light up when hovered using the brightness value."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorDisabled] = { TrInit("Disabled Opacity"), TrInit("Controls the opacity of disabled items using the brightness value."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentHover] = { TrInit("Content Hover"), TrInit("Color of the content when items are hovered."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentSelection] = { TrInit("Content Selection"), TrInit("Color of the content when items are selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentDisabledSelection] = { TrInit("Content Disabled Selection"), TrInit("Color of the content when items are both disabled and selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutlineHover] = { TrInit("Outline Hover"), TrInit("Color of the outlines when items are hovered."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutlineSelection] = { TrInit("Outline Selection"), TrInit("Color of the outline of the box being typed in and of the chosen theme."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutlineDisabledSelection] = { TrInit("Outline Disabled Selection"), TrInit("Color of the outlines when items are both disabled and selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorMatchHover] = { TrInit("Match Hover"), TrInit("Color for matching letters in filtered text when items are hovered."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorMatchSelection] = { TrInit("Match Selection"), TrInit("Color for matching letters in filtered text when items are selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorMatchDisabledSelection] = { TrInit("Match Disabled Selection"), TrInit("Color for matching letters in filtered text when items are both disabled and selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorCodeKeyword] = { TrInit("Code Keyword"), TrInit("Color of keywords and keys in the inspector's code."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorCodeString] = { TrInit("Code String"), TrInit("Color of strings and quoted text in the inspector's code."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorCodeNumber] = { TrInit("Code Number"), TrInit("Color of numbers and variables in the inspector's code."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorCodeHeading] = { TrInit("Code Heading"), TrInit("Color of headings, sections and tags in the inspector's text."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_AlternatingRows] = { TrInit("Alternating Row Colors"), TrInit("Applies alternating row colors to improve readability and distinguish adjacent rows."),
                                      Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("rows.alternate") },
    [Prog_Option_InactiveOpacity] = { TrInit("Inactive Panel Contents Opacity"), TrInit("Applies dimming to inactive panel contents to make the active panel stand out."), Prog_OptionControl_Slider,
                                      0, 100, NULL, 0, SInit("inactive.opacity") },
    [Prog_Option_ShowFileExtension] = { TrInit("Show File Extension"), TrInit("Toggle the visibility of file extensions."), Prog_OptionControl_Switch, 0, 1,
                                        Prog_OptionSwitch, 2, SInit("files.extensions") },
    [Prog_Option_ShowHiddenFiles] = { TrInit("Show Hidden Files"), TrInit("Toggle the visibility of hidden and dot files (e.g., .gitignore, .config)."), Prog_OptionControl_Switch, 0, 1,
                                      Prog_OptionSwitch, 2, SInit("files.hidden") },
    [Prog_Option_ShowSystemFiles] = { TrInit("Show System Files"), TrInit("Toggle the visibility of system files."), Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("files.system") },
    [Prog_Option_LongPaths] = { TrInit("Long Paths Support"), TrInit("Enable support for paths longer than 260 characters in every program (admin access required to change)."),
                                Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, {0} },
    [Prog_Option_ShortenedPaths] = { TrInit("Display Compact Paths"), TrInit("Trim paths from the first recognized folder."), Prog_OptionControl_Switch, 0, 1,
                                     Prog_OptionSwitch, 2, SInit("paths.short") },
    [Prog_Option_Breadcrumbs] = { TrInit("Display Path Breadcrumbs"), TrInit("Show previously visited subfolders in the address bar."), Prog_OptionControl_Switch, 0, 1,
                                  Prog_OptionSwitch, 2, SInit("paths.trail") },
    [Prog_Option_SidebarTree] = { TrInit("Sidebar Folder Tree"), TrInit("Unfolds the sidebar's drives into the folders in them, as a tree."),
                                  Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("sidebar.tree") },
    [Prog_Option_PinnedPlaces] = { TrInit("Explorer's Pinned Folders"), TrInit("Lists the folders pinned to Explorer's Quick access after the sidebar's bookmarks."),
                                   Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("places.pinned") },
    [Prog_Option_ShowCheckboxes] = { TrInit("Show Selection Boxes"), TrInit("Toggle visibility of checkboxes when selecting multiple items in a panel."), Prog_OptionControl_Switch, 0, 1,
                                     Prog_OptionSwitch, 2, SInit("checkboxes") },
    [Prog_Option_ConfirmEmptyTrash] = { TrInit("Confirm Emptying Recycle Bin"), TrInit("Ask before permanently deleting everything in the Recycle Bin."),
                                        Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("trash.confirm") },
    [Prog_Option_GitFetch] = { TrInit("Fetch Repositories"),
                               TrInit("Fetch the shown folder's git repository now and then, at most every five minutes, to count its commits to pull, and those the Git column lists; one that needs a sign-in is left alone."),
                               Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("git.fetch") },
    [Prog_Option_CompressionLevel] = { TrInit("Compression Level"), TrInit("How hard archives Lantern makes or adds to are compressed: 0 stores, 9 is smallest and slowest."),
                                       Prog_OptionControl_Slider, 0, 9, NULL, 0, SInit("archive.level") },
    [Prog_Option_VideoCodec] = { TrInit("Video Codec"), TrInit("What Compress Video encodes to, on the graphics card when it has an encoder for it: NVENC, AMF or Quick Sync."),
                                 Prog_OptionControl_Choice, 0, 0, Prog_OptionVideoCodecs, CArrayCount(Prog_OptionVideoCodecs), SInit("video.codec") },
    [Prog_Option_VideoQuality] = { TrInit("Video Quality"), TrInit("The constant quality Compress Video keeps: lower is better and larger; 18 to 23 looks as the original does."),
                                   Prog_OptionControl_Slider, 0, 51, NULL, 0, SInit("video.quality") },
    [Prog_Option_AudioFormat] = { TrInit("Audio Format"), TrInit("What Convert Audio converts to, into a folder beside the files named after the format, which the inspector's details rename."),
                                  Prog_OptionControl_Choice, 0, 0, Prog_AudioFormats, CArrayCount(Prog_AudioFormats), SInit("audio.format") },
    [Prog_Option_DownloadAudio] = { TrInit("Download Audio Only"), TrInit("A web address pasted into a folder is downloaded with yt-dlp; this takes its sound alone, as MP3."),
                                    Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("download.audio") },
    [Prog_Option_DownloadPlaylist] = { TrInit("Download Playlists"), TrInit("The web address of a video in a playlist downloads every video of the playlist, rather than that one alone."),
                                       Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("download.playlist") },
    [Prog_Option_DeleteFinishedTorrents] = { TrInit("Delete Finished Torrents"), TrInit("Sends a .torrent file to the Recycle Bin once every file in it has downloaded."),
                                             Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("torrents.delete") },
    [Prog_Option_AudioVolume] = { TrInit("Audio Volume"), TrInit("How loud the inspector plays audio files."), Prog_OptionControl_Slider, 0, 100, NULL, 0, SInit("audio.volume") },
    [Prog_Option_VideoAutoplay] = { TrInit("Play Videos at Once"), TrInit("A video the inspector shows plays as soon as it shows, rather than waiting for Play."),
                                    Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("video.autoplay") },
    [Prog_Option_VideoMuted] = { TrInit("Start Videos Muted"), TrInit("A video starts with its sound off, which its speaker turns on."),
                                 Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("video.muted") },
    [Prog_Option_Notices] = { TrInit("Notifications"), TrInit("Which notices show at the window's foot: all, warnings and errors, errors only, or none."),
                              Prog_OptionControl_Choice, 0, 0, Prog_OptionNotices, CArrayCount(Prog_OptionNotices), SInit("notices") },
    [Prog_Option_NoticesPlace] = { TrInit("Notification Place"), TrInit("Where along the window's foot the notices show."),
                                   Prog_OptionControl_Choice, 0, 0, Prog_OptionNoticePlaces, CArrayCount(Prog_OptionNoticePlaces), SInit("notices.place") },
    [Prog_Option_MutedNotices] = { TrInit("Muted Notifications"), TrInit("Kinds of notice muted with their bell, kept in MutedNotices.conf; the list shows any of them again."),
                                   Prog_OptionControl_Muted, 0, 0, NULL, 0, {0} },
    [Prog_Option_NoticesInSidebar] = { TrInit("Progress In Sidebar"),
                                       TrInit("Shows the progress of copies, downloads and other work at the bottom of the sidebar, rather than in a panel's corner."),
                                       Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("notices.sidebar") },
    [Prog_Option_CheckUpdates] = { TrInit("Update Check"), TrInit("Asks GitHub once a day whether a newer Lantern is out, and offers to update to it."),
                                   Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("updates.check") },
    [Prog_Option_StoreRecents] = { TrInit("Store Recents"), TrInit("Determines how recently accessed files are stored."), Prog_OptionControl_Choice, 0, 0,
                                   Prog_OptionStoreRecents, CArrayCount(Prog_OptionStoreRecents), SInit("recents.store") },
    [Prog_Option_ShowRecents] = { TrInit("Highlight Recents"), TrInit("Mark recently accessed files and directories."), Prog_OptionControl_Switch, 0, 1,
                                  Prog_OptionSwitch, 2, SInit("recents.highlight") },
    [Prog_Option_SortRecents] = { TrInit("Sort Recents On Top"), TrInit("Sort recently accessed files and directories to the top."), Prog_OptionControl_Switch, 0, 1,
                                  Prog_OptionSwitch, 2, SInit("recents.sort") },
    [Prog_Option_LoadThumbnails] = { TrInit("Load Thumbnails"), TrInit("Criteria for loading thumbnails of listed directories."), Prog_OptionControl_Choice, 0, 0,
                                     Prog_OptionThumbnails, CArrayCount(Prog_OptionThumbnails), SInit("thumbnails") },
    [Prog_Option_CalcFolderSizes] = { TrInit("Calculate Folder Sizes"), TrInit("Calculates folder sizes by scanning their contents."), Prog_OptionControl_Switch, 0, 1,
                                      Prog_OptionSwitch, 2, SInit("folders.size") },
    [Prog_Option_CalcFolderSizesSSD] = { TrInit("SSDs"), TrInit("Calculate folder sizes on local SSD drives."), Prog_OptionControl_Switch, 0, 1,
                                         Prog_OptionSwitch, 2, SInit("folders.size.ssd") },
    [Prog_Option_CalcFolderSizesHDD] = { TrInit("HDDs"), TrInit("Calculate folder sizes on local HDD drives."), Prog_OptionControl_Switch, 0, 1,
                                         Prog_OptionSwitch, 2, SInit("folders.size.hdd") },
    [Prog_Option_CalcFolderSizesNetwork] = { TrInit("Network Locations"), TrInit("Calculate folder sizes on network drives and shared locations."), Prog_OptionControl_Switch,
                                             0, 1, Prog_OptionSwitch, 2, SInit("folders.size.network") },
    [Prog_Option_ActOnPress] = { TrInit("Act On Press"), TrInit("Whether interactions register on mouse press or release."), Prog_OptionControl_Switch, 0, 1,
                                 Prog_OptionSwitch, 2, SInit("click.onPress") },
    [Prog_Option_SingleClick] = { TrInit("Single-click To Open"), TrInit("Open items with a single click."), Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("click.single") },
    [Prog_Option_SingleClickFoldersOnly] = { TrInit("Folders Only"), TrInit("Single click applies to folders only."), Prog_OptionControl_Switch, 0, 1,
                                             Prog_OptionSwitch, 2, SInit("click.singleFoldersOnly") },
    [Prog_Option_HoverToSelect] = { TrInit("Point To Select"), TrInit("Select items by hovering over them."), Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("hover.select") },
    [Prog_Option_HoverToFocus] = { TrInit("Point To Focus Panel"), TrInit("Give the keyboard to the panel the pointer moves over."), Prog_OptionControl_Switch, 0, 1,
                                   Prog_OptionSwitch, 2, SInit("hover.focus") },
    [Prog_Option_UnderlineOnHover] = { TrInit("Underline On Point"), TrInit("Underlines items only when pointing at them."), Prog_OptionControl_Switch, 0, 1,
                                       Prog_OptionSwitch, 2, SInit("hover.underline") },
    [Prog_Option_DoubleClickToParent] = { TrInit("Double-click To Parent"), TrInit("Go to parent folder by double clicking background."), Prog_OptionControl_Switch, 0, 1,
                                          Prog_OptionSwitch, 2, SInit("click.doubleToParent") },
    [Prog_Option_ClickToRename] = { TrInit("Slow Click To Rename"), TrInit("Rename the selected item by clicking its name again after a pause."), Prog_OptionControl_Switch, 0, 1,
                                    Prog_OptionSwitch, 2, SInit("click.rename") },
    [Prog_Option_Overscroll] = { TrInit("Scroll Beyond Last Item"), TrInit("Allows scrolling past the last item for extra space."), Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("scroll.over") },
    [Prog_Option_ReverseScroll] = { TrInit("Reverse Scroll Direction"), TrInit("Reverses the scroll direction in scrollable views."), Prog_OptionControl_Switch, 0, 1,
                                    Prog_OptionSwitch, 2, SInit("scroll.reverse") },
    [Prog_Option_CharacterKeyAction] = { TrInit("Character Key Action"), TrInit("Determines the action when you press raw character keys without modifiers."),
                                         Prog_OptionControl_Choice, 0, 0, Prog_OptionCharacterKeys, Prog_CharacterKeys_Count, SInit("keys.character") },
    [Prog_Option_InspectorLayout] = { TrInit("Inspector Layout"), TrInit("Default layout for opening the new inspector."), Prog_OptionControl_Choice, 0, 0,
                                      Prog_OptionLayouts, CArrayCount(Prog_OptionLayouts), SInit("inspector.layout") },
    [Prog_Option_HighlightCode] = { TrInit("Highlight Code"), TrInit("Color keywords, strings, comments and numbers of code in the inspector."), Prog_OptionControl_Switch, 0, 1,
                                    Prog_OptionSwitch, 2, SInit("inspector.highlight") },
    [Prog_Option_LoadOnStartup] = { TrInit("Load On Startup"), TrInit("Previous session, location, or custom layout to load on startup."), Prog_OptionControl_Choice, 0, 0,
                                    Prog_OptionStartups, CArrayCount(Prog_OptionStartups), SInit("startup") },
    [Prog_Option_NewTabShow] = { TrInit("New Tab Show"), TrInit("Location to open in a new tab."), Prog_OptionControl_Choice, 0, 0,
                                 Prog_OptionNewTabs, CArrayCount(Prog_OptionNewTabs), SInit("newtab") },
    [Prog_Option_NewTabView] = { TrInit("New Tab View"), TrInit("View new tabs and splits start in."), Prog_OptionControl_Choice, 0, 0,
                                 Prog_OptionNewTabViews, CArrayCount(Prog_OptionNewTabViews), SInit("newtab.view") },
    [Prog_Option_SingleWindow] = { TrInit("Open In One Window"), TrInit("Starting Lantern or opening a folder from elsewhere uses the open window, in a new tab."),
                                   Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("instances.single") },
    [Prog_Option_GoToWindow] = { TrInit("Go To In Its Own Window"), TrInit("Go To opens in the middle of the screen, in a window of its own. The key that opens it from any program is under Shortcuts."),
                                 Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("goto.window") },
    [Prog_Option_Mcp] = { TrInit("Agent Access"), TrInit("Lets AI agents see what Lantern shows and act in it, through lantern --mcp, which an agent starts as an MCP server."),
                          Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("mcp") },
    [Prog_Option_VSync] = { TrInit("VSync"), TrInit("Reduces hardware demands during high activity, such as rapid mouse movements. This comes at the cost of slight input lag."),
                            Prog_OptionControl_Switch, 0, 1, Prog_OptionSwitch, 2, SInit("vsync") },
    [Prog_Option_Transparency] = { TrInit("Transparency"), TrInit("Shows what is behind the window through it, blurred."), Prog_OptionControl_Switch, 0, 1,
                                   Prog_OptionSwitch, 2, SInit("transparent") },
    [Prog_Option_WindowOpacity] = { TrInit("Window Opacity"), TrInit("How much the window's color covers what is behind it."),
                                    Prog_OptionControl_Slider, 0, 100, NULL, 0, SInit("glass.opacity") },
    [Prog_Option_PopupBlur] = { TrInit("Popup Blur"), TrInit("How far menus and popups blur what is under them."), Prog_OptionControl_Slider, 0, 100,
                                NULL, 0, SInit("glass.blur") },
    [Prog_Option_PopupOpacity] = { TrInit("Popup Opacity"), TrInit("How much the color of menus and popups covers the blur under them."),
                                   Prog_OptionControl_Slider, 0, 100, NULL, 0, SInit("glass.popupOpacity") },
    [Prog_Option_Backdrop] = { TrInit("Backdrop"), TrInit("What Windows draws behind the transparent window."), Prog_OptionControl_Choice, 0, 0,
                               Prog_OptionBackdrops, CArrayCount(Prog_OptionBackdrops), SInit("glass.backdrop") },
    [Prog_Option_WindowOpening] = { TrInit("Window Opening"), TrInit("Standard shows a transparent window clear for a moment, until Windows blurs it. Smooth keeps it solid until then, and Instant opens it without an animation."),
                                    Prog_OptionControl_Choice, 0, 0, Prog_OptionOpenings, CArrayCount(Prog_OptionOpenings), SInit("window.opening") },
};

function String Prog_CommandGroupIcon(u32 group)
{
    const String icons[] = { Icon_StarFilled, Icon_FolderFilled, Icon_Image, Icon_ArrowDownAZ, Icon_ScanEye, Icon_LayoutPanelLeft, Icon_AppWindow,
                             Icon_FolderSearch, Icon_Share2, Icon_SlidersHorizontal, Icon_TextCursorInput, Icon_TextAlignStart, Icon_ChevronsUpDown };
    static_assert(CArrayCount(icons) == Prog_CommandGroup_Count, "an icon for every group");
    return group < CArrayCount(icons) ? icons[group] : Icon_Settings;
}

global const struct { u8 tab; String name; } Prog_SettingsGroups[Prog_SettingsGroup_Count] = {
    [Prog_SettingsGroup_General] = { Prog_SettingsTab_General, TrInit("General") },
    [Prog_SettingsGroup_Notifications] = { Prog_SettingsTab_General, TrInit("Notifications") },
    [Prog_SettingsGroup_System] = { Prog_SettingsTab_General, TrInit("System") },
    [Prog_SettingsGroup_About] = { Prog_SettingsTab_General, TrInit("About") },
    [Prog_SettingsGroup_Theme] = { Prog_SettingsTab_Appearance, TrInit("Theme") },
    [Prog_SettingsGroup_Window] = { Prog_SettingsTab_Appearance, TrInit("Window") },
    [Prog_SettingsGroup_Interface] = { Prog_SettingsTab_Appearance, TrInit("Interface") },
    [Prog_SettingsGroup_Layout] = { Prog_SettingsTab_Appearance, TrInit("Layout") },
    [Prog_SettingsGroup_Showing] = { Prog_SettingsTab_Files, TrInit("Showing") },
    [Prog_SettingsGroup_Paths] = { Prog_SettingsTab_Files, TrInit("Paths and Sidebar") },
    [Prog_SettingsGroup_FolderSizes] = { Prog_SettingsTab_Files, TrInit("Folder Sizes") },
    [Prog_SettingsGroup_Recents] = { Prog_SettingsTab_Files, TrInit("Recents") },
    [Prog_SettingsGroup_Safety] = { Prog_SettingsTab_Files, TrInit("Safety and Git") },
    [Prog_SettingsGroup_Clicking] = { Prog_SettingsTab_Mouse, TrInit("Clicking") },
    [Prog_SettingsGroup_Pointing] = { Prog_SettingsTab_Mouse, TrInit("Pointing") },
    [Prog_SettingsGroup_Scrolling] = { Prog_SettingsTab_Mouse, TrInit("Scrolling") },
    [Prog_SettingsGroup_Typing] = { Prog_SettingsTab_Mouse, TrInit("Typing") },
    [Prog_SettingsGroup_Inspector] = { Prog_SettingsTab_Inspector, TrInit("Inspector") },
    [Prog_SettingsGroup_Media] = { Prog_SettingsTab_Inspector, TrInit("Audio and Video") },
    [Prog_SettingsGroup_Downloads] = { Prog_SettingsTab_Inspector, TrInit("Downloads") },
    [Prog_SettingsGroup_Archives] = { Prog_SettingsTab_Inspector, TrInit("Archives") },
};

// The screen's rows in their order, each in its group: the options and the rows that are not, past them. The theme's colors follow Theme
// Colors where it is open, and Follow the System and the theme itself are the themes' cards.
global const struct { u8 group; u16 row; } Prog_SettingsRows[] = {
    { Prog_SettingsGroup_General, Prog_Option_Language }, { Prog_SettingsGroup_General, Prog_Option_LoadOnStartup },
    { Prog_SettingsGroup_General, Prog_Option_NewTabShow }, { Prog_SettingsGroup_General, Prog_Option_NewTabView },
    { Prog_SettingsGroup_General, Prog_Option_SingleWindow }, { Prog_SettingsGroup_General, Prog_Option_GoToWindow }, { Prog_SettingsGroup_General, Prog_Option_CheckUpdates },
    { Prog_SettingsGroup_Notifications, Prog_Option_Notices }, { Prog_SettingsGroup_Notifications, Prog_Option_NoticesPlace },
    { Prog_SettingsGroup_Notifications, Prog_Option_NoticesInSidebar },
    { Prog_SettingsGroup_Notifications, Prog_Option_MutedNotices },
    { Prog_SettingsGroup_System, Prog_Option_Mcp }, { Prog_SettingsGroup_System, Prog_Option_LongPaths }, { Prog_SettingsGroup_System, Prog_Option_VSync },
    { Prog_SettingsGroup_About, Prog_SettingsRow_About }, { Prog_SettingsGroup_About, Prog_SettingsRow_Update },
    { Prog_SettingsGroup_About, Prog_SettingsRow_Setup }, { Prog_SettingsGroup_About, Prog_SettingsRow_Source },
    { Prog_SettingsGroup_Theme, Prog_SettingsRow_Themes }, { Prog_SettingsGroup_Theme, Prog_Option_LightScheme },
    { Prog_SettingsGroup_Theme, Prog_Option_DarkScheme }, { Prog_SettingsGroup_Theme, Prog_Option_ColorGroups },
    { Prog_SettingsGroup_Window, Prog_Option_Transparency }, { Prog_SettingsGroup_Window, Prog_Option_WindowOpacity },
    { Prog_SettingsGroup_Window, Prog_Option_PopupOpacity }, { Prog_SettingsGroup_Window, Prog_Option_PopupBlur }, { Prog_SettingsGroup_Window, Prog_Option_Backdrop },
    { Prog_SettingsGroup_Window, Prog_Option_WindowOpening },
    { Prog_SettingsGroup_Interface, Prog_Option_Font }, { Prog_SettingsGroup_Interface, Prog_Option_FontSize }, { Prog_SettingsGroup_Interface, Prog_Option_Borders },
    { Prog_SettingsGroup_Interface, Prog_Option_Spacing }, { Prog_SettingsGroup_Interface, Prog_Option_RoundCorners },
    { Prog_SettingsGroup_Interface, Prog_Option_Animations }, { Prog_SettingsGroup_Interface, Prog_Option_Tooltips },
    { Prog_SettingsGroup_Interface, Prog_Option_AlternatingRows }, { Prog_SettingsGroup_Interface, Prog_Option_InactiveOpacity },
    { Prog_SettingsGroup_Layout, Prog_Option_TabStyle }, { Prog_SettingsGroup_Layout, Prog_Option_TabList }, { Prog_SettingsGroup_Layout, Prog_Option_StatusBar },
    { Prog_SettingsGroup_Layout, Prog_Option_SidebarFilter }, { Prog_SettingsGroup_Layout, Prog_Option_InlineSubmenus },
    { Prog_SettingsGroup_Layout, Prog_Option_QuickActions },
    { Prog_SettingsGroup_Showing, Prog_Option_ShowFileExtension }, { Prog_SettingsGroup_Showing, Prog_Option_ShowHiddenFiles },
    { Prog_SettingsGroup_Showing, Prog_Option_ShowSystemFiles }, { Prog_SettingsGroup_Showing, Prog_Option_ShowCheckboxes },
    { Prog_SettingsGroup_Showing, Prog_Option_LoadThumbnails },
    { Prog_SettingsGroup_Paths, Prog_Option_ShortenedPaths }, { Prog_SettingsGroup_Paths, Prog_Option_Breadcrumbs },
    { Prog_SettingsGroup_Paths, Prog_Option_SidebarTree }, { Prog_SettingsGroup_Paths, Prog_Option_PinnedPlaces },
    { Prog_SettingsGroup_FolderSizes, Prog_Option_CalcFolderSizes }, { Prog_SettingsGroup_FolderSizes, Prog_Option_CalcFolderSizesSSD },
    { Prog_SettingsGroup_FolderSizes, Prog_Option_CalcFolderSizesHDD }, { Prog_SettingsGroup_FolderSizes, Prog_Option_CalcFolderSizesNetwork },
    { Prog_SettingsGroup_Recents, Prog_Option_StoreRecents }, { Prog_SettingsGroup_Recents, Prog_Option_ShowRecents },
    { Prog_SettingsGroup_Recents, Prog_Option_SortRecents },
    { Prog_SettingsGroup_Safety, Prog_Option_ConfirmEmptyTrash }, { Prog_SettingsGroup_Safety, Prog_Option_GitFetch },
    { Prog_SettingsGroup_Clicking, Prog_Option_ActOnPress }, { Prog_SettingsGroup_Clicking, Prog_Option_SingleClick },
    { Prog_SettingsGroup_Clicking, Prog_Option_SingleClickFoldersOnly }, { Prog_SettingsGroup_Clicking, Prog_Option_DoubleClickToParent },
    { Prog_SettingsGroup_Clicking, Prog_Option_ClickToRename },
    { Prog_SettingsGroup_Pointing, Prog_Option_HoverToSelect }, { Prog_SettingsGroup_Pointing, Prog_Option_HoverToFocus },
    { Prog_SettingsGroup_Pointing, Prog_Option_UnderlineOnHover },
    { Prog_SettingsGroup_Scrolling, Prog_Option_Overscroll }, { Prog_SettingsGroup_Scrolling, Prog_Option_ReverseScroll },
    { Prog_SettingsGroup_Typing, Prog_Option_CharacterKeyAction },
    { Prog_SettingsGroup_Inspector, Prog_Option_InspectorLayout }, { Prog_SettingsGroup_Inspector, Prog_Option_InspectorFont },
    { Prog_SettingsGroup_Inspector, Prog_Option_InspectorFontSize }, { Prog_SettingsGroup_Inspector, Prog_Option_HighlightCode },
    { Prog_SettingsGroup_Inspector, Prog_Option_AudioVolume }, { Prog_SettingsGroup_Inspector, Prog_Option_VideoAutoplay },
    { Prog_SettingsGroup_Inspector, Prog_Option_VideoMuted },
    { Prog_SettingsGroup_Media, Prog_Option_AudioFormat }, { Prog_SettingsGroup_Media, Prog_Option_VideoCodec }, { Prog_SettingsGroup_Media, Prog_Option_VideoQuality },
    { Prog_SettingsGroup_Downloads, Prog_Option_DownloadAudio }, { Prog_SettingsGroup_Downloads, Prog_Option_DownloadPlaylist },
    { Prog_SettingsGroup_Downloads, Prog_Option_DeleteFinishedTorrents },
    { Prog_SettingsGroup_Archives, Prog_Option_CompressionLevel },
};

// The group of Shortcuts' rows as Prog_CommandGroup counts them, past the screen's own groups.
#define Prog_SettingsCommandGroup(group) (Prog_SettingsGroup_Count + (group))

// Whether the screen shows `row` now: an option where it sets anything and while the one it narrows is on, and the rows that are not
// options where they have something to show.
function b32 Prog_SettingsRowShown(Prog_State *state, u32 row)
{
    if (row >= Prog_SettingsRow_Command) {
        Prog_CommandKind kind = (Prog_CommandKind)(row - Prog_SettingsRow_Command);
        return kind < Prog_CommandKind_Count && Prog_Commands[kind].label.length && Prog_CommandApplies(kind);
    }
    if (row == Prog_SettingsRow_Themes || row == Prog_SettingsRow_About) return true;
    if (row == Prog_SettingsRow_Update) return state->updates.latest.version.length != 0;
    if (row == Prog_SettingsRow_Setup) return P_CanInstall();
    if (row == Prog_SettingsRow_Source) return Prog_HasRepository;
    if (row >= Prog_Option_Count || !Prog_OptionApplies(state, (Prog_Option)row)) return false;
    // The see-through window's own, the drives whose folders are measured, and what a single click opens.
    if (row >= Prog_Option_WindowOpacity && row <= Prog_Option_Backdrop && !state->options.transparent) return false;
    if (row >= Prog_Option_CalcFolderSizesSSD && row <= Prog_Option_CalcFolderSizesNetwork && state->options.noFolderSizes) return false;
    if (row == Prog_Option_SingleClickFoldersOnly && !state->options.singleClick) return false;
    // The muted kinds of notice once there are any.
    if (row == Prog_Option_MutedNotices && !state->muted.kinds.header.count) return false;
    // The light and dark themes while the system's mode chooses between them.
    if (row == Prog_Option_LightScheme || row == Prog_Option_DarkScheme) return state->options.systemScheme;
    // A custom theme's colors, while they are open.
    if (Prog_Options[row].control == Prog_OptionControl_Color) return Prog_ShownScheme(state, NULL) >= Prog_BuiltInSchemes && state->settings.colorsExpanded;
    return true;
}

// The rows tab `tab` shows now, in their order, into `out` with each one's group into `groups`, which have room for Prog_SettingsMaxRows;
// returns how many. Shortcuts has the palette's commands in its groups but Quick.
function u32 Prog_SettingsTabRows(Prog_State *state, u32 tab, u32 *out, u8 *groups)
{
    u32 count = 0;
    if (tab == Prog_SettingsTab_Shortcuts) {
        u32 group = 0;
        for (u32 i = 0; i < CArrayCount(Prog_PaletteTree); ++i) {
            u32 item = Prog_PaletteTree[i];
            if (item >= Prog_CommandKind_Count) {
                group = item - Prog_CommandKind_Count;
                continue;
            }
            if (group == Prog_CommandGroup_Quick || !Prog_SettingsRowShown(state, Prog_SettingsRow_Command + item)) continue;
            out[count] = Prog_SettingsRow_Command + item;
            groups[count++] = (u8)Prog_SettingsCommandGroup(group);
        }
        return count;
    }
    for (u32 i = 0; i < CArrayCount(Prog_SettingsRows); ++i) {
        if (Prog_SettingsGroups[Prog_SettingsRows[i].group].tab != tab) continue;
        u32 row = Prog_SettingsRows[i].row;
        if (Prog_SettingsRowShown(state, row)) out[count] = row, groups[count++] = Prog_SettingsRows[i].group;
        // The theme's colors after Theme Colors.
        for (u32 c = Prog_Option_ColorClear; row == Prog_Option_ColorGroups && c <= Prog_Option_ColorCodeHeading; ++c) {
            if (Prog_SettingsRowShown(state, c)) out[count] = c, groups[count++] = Prog_SettingsRows[i].group;
        }
    }
    return count;
}

// The tab `row` is on, and its group.
function u32 Prog_SettingsRowTab(u32 row, u32 *group)
{
    u32 found = Prog_SettingsGroup_General;
    if (row >= Prog_SettingsRow_Command) {
        found = Prog_SettingsGroup_Count;
        for (u32 i = 0, g = 0; i < CArrayCount(Prog_PaletteTree); ++i) {
            if (Prog_PaletteTree[i] >= Prog_CommandKind_Count) g = Prog_PaletteTree[i] - Prog_CommandKind_Count;
            else if (Prog_PaletteTree[i] == row - Prog_SettingsRow_Command && g != Prog_CommandGroup_Quick) found = Prog_SettingsCommandGroup(g);
        }
        if (group) *group = found;
        return Prog_SettingsTab_Shortcuts;
    }
    // A color is in Theme Colors' group.
    u32 own = row >= Prog_Option_ColorClear && row <= Prog_Option_ColorCodeHeading ? Prog_Option_ColorGroups : row;
    for (u32 i = 0; i < CArrayCount(Prog_SettingsRows); ++i) if (Prog_SettingsRows[i].row == own) found = Prog_SettingsRows[i].group;
    if (group) *group = found;
    return Prog_SettingsGroups[found].tab;
}

// The name and the description of `row`, shown and found by: an option's, a command's, or the rows' that are not options; in English
// with `english`, where they are what the code has before translation.
function void Prog_SettingsRowText(u32 row, b32 english, String *label, String *tooltip)
{
    String name = {0}, about = {0};
    if (row >= Prog_SettingsRow_Command) {
        Prog_CommandKind kind = (Prog_CommandKind)(row - Prog_SettingsRow_Command);
        name = english ? Prog_Commands[kind].label : Prog_CommandLabel(kind);
        about = english ? Prog_Commands[kind].tooltip : Prog_CommandTooltip(kind);
    } else if (row < Prog_Option_Count) {
        name = Prog_Options[row].label;
        about = Prog_Options[row].tooltip;
    } else {
        local_persist const String names[] = { TrInit("Theme"), TrInit("Version"), TrInit("Update Lantern"), TrInit("Lantern Setup"), TrInit("Source Code") };
        local_persist const String abouts[] = {
            TrInit("The colors Lantern is drawn in: one of them, or the light and dark ones following the system."),
            TrInit("The version of Lantern this is, which a click copies, as for a bug report."),
            TrInit("Download the newer Lantern and start again in it, with the panels and tabs as they are."),
            TrInit("Install or uninstall Lantern, with options to create Desktop and Start menu shortcuts and add it to the PATH."),
            TrInit("Lantern's repository on GitHub, with its code, its releases and its issues."),
        };
        static_assert(CArrayCount(names) == Prog_SettingsRow_Source - Prog_SettingsRow_Themes + 1, "a name for every row past the options");
        name = names[row - Prog_SettingsRow_Themes];
        about = abouts[row - Prog_SettingsRow_Themes];
    }
    if (label) *label = english || row >= Prog_SettingsRow_Command ? name : Prog_Tr(name);
    if (tooltip) *tooltip = english || row >= Prog_SettingsRow_Command ? about : Prog_Tr(about);
}

// The rows the search box finds, best first, into `out`, with room for `max`; returns how many. As the palette finds commands: by their
// names and descriptions, the name counting more, in the shown language and in English, and by what was typed with the other keyboard
// layout on. The settings come before the commands of Shortcuts, which count half.
function u32 Prog_SettingsFind(Prog_State *state, u32 *out, u32 max)
{
    String typed = Prog_EditText(&state->settings.search);
    while (typed.length && typed.value[0] == ' ') typed = StrFrom(typed, 1);
    if (!typed.length) return 0;
    Scratch scratch = GetScratch();
    String other = Prog_OtherLayout(scratch.arena, typed);
    u32 *rows = ArenaPushArray(scratch.arena, Prog_SettingsMaxRows, u32);
    u8 *groups = ArenaPushArray(scratch.arena, Prog_SettingsMaxRows, u8);
    i32 *scores = ArenaPushArray(scratch.arena, max + 1, i32);
    u32 count = 0;
    for (u32 tab = 0; tab < Prog_SettingsTab_Count; ++tab) {
        u32 shown = Prog_SettingsTabRows(state, tab, rows, groups);
        for (u32 i = 0; i < shown; ++i) {
            String label, tooltip, english, englishTip;
            Prog_SettingsRowText(rows[i], false, &label, &tooltip);
            Prog_SettingsRowText(rows[i], true, &english, &englishTip);
            i32 score = Prog_PaletteScore(label, tooltip, typed, other, NULL, NULL);
            if (!StrIsEqual(label, english) || !StrIsEqual(tooltip, englishTip)) score = Max(score, Prog_PaletteScore(english, englishTip, typed, other, NULL, NULL));
            if (score <= 0) continue;
            if (rows[i] >= Prog_SettingsRow_Command) score = score / 2;
            u32 at = Min(count, max);
            for (; at && scores[at - 1] < score; --at) {
                if (at < max) out[at] = out[at - 1], scores[at] = scores[at - 1];
            }
            if (at < max) out[at] = rows[i], scores[at] = score;
            count = Min(count + 1, max);
        }
    }
    ReleaseScratch(scratch);
    return count;
}

// What `option` is set to: a switch's 0 or 1, a stepper's or slider's number, a choice's place among its names.
function i32 Prog_OptionValue(const Prog_State *state, Prog_Option option)
{
    switch (option) {
        case Prog_Option_FontSize: return (i32)floorf((state->options.uiScale > 0 ? state->options.uiScale : 1) * Prog_FontPixels + 0.5f);
        case Prog_Option_InspectorFontSize: return (i32)(state->inspector.fontSize ? state->inspector.fontSize : Prog_InspectorFontSize);
        case Prog_Option_InspectorLayout: return state->inspector.layout;
        case Prog_Option_Animations: return !state->options.animationsOff;
        case Prog_Option_ColorScheme: return Prog_ShownScheme(state, NULL);
        case Prog_Option_DarkScheme: return state->settings.scheme;
        case Prog_Option_LightScheme: return state->settings.lightScheme;
        case Prog_Option_Spacing: return 4 + state->options.spacingShift;
        case Prog_Option_Borders: return (i32)state->options.borderSize;
        case Prog_Option_RoundCorners: return !state->options.squareCorners;
        case Prog_Option_InlineSubmenus: return state->options.menuInline;
        case Prog_Option_QuickActions: return state->options.menuQuickActions;
        case Prog_Option_Tooltips: return !state->options.noTooltips;
        case Prog_Option_StatusBar: return state->options.showStatusBar;
        case Prog_Option_SidebarFilter: return state->options.showSidebarFilter;
        case Prog_Option_TabList: return state->options.showTabList;
        case Prog_Option_TabStyle: return state->options.tabStyle;
        case Prog_Option_SystemScheme: return state->options.systemScheme;
        case Prog_Option_AlternatingRows: return state->options.alternatingRows;
        case Prog_Option_InactiveOpacity: return 60 + state->options.inactiveShift;
        case Prog_Option_ShowFileExtension: return !state->options.hideExtensions;
        case Prog_Option_ShowHiddenFiles: return state->tab.showHidden;
        case Prog_Option_ShowSystemFiles: return state->options.showSystem;
        case Prog_Option_LongPaths: return state->settings.longPaths;
        case Prog_Option_ShortenedPaths: return !state->options.fullPaths;
        case Prog_Option_Breadcrumbs: return !state->options.noTrail;
        case Prog_Option_SidebarTree: return state->options.sidebarTree;
        case Prog_Option_PinnedPlaces: return state->options.pinnedPlaces;
        case Prog_Option_ShowCheckboxes: return state->options.showCheckboxes;
        case Prog_Option_ConfirmEmptyTrash: return !state->options.noTrashConfirm;
        case Prog_Option_GitFetch: return state->options.gitFetch;
        case Prog_Option_CompressionLevel: return state->options.archiveLevel;
        case Prog_Option_VideoCodec: return state->options.videoCodec;
        case Prog_Option_VideoQuality: return state->options.videoQuality;
        case Prog_Option_AudioFormat: return state->options.audioFormat;
        case Prog_Option_DownloadAudio: return state->options.downloadAudio;
        case Prog_Option_VideoAutoplay: return state->options.videoAutoplay;
        case Prog_Option_VideoMuted: return !state->options.videoSound;
        case Prog_Option_DownloadPlaylist: return state->options.downloadPlaylist;
        case Prog_Option_DeleteFinishedTorrents: return state->options.deleteFinishedTorrents;
        case Prog_Option_AudioVolume: return state->options.audioVolume;
        case Prog_Option_StoreRecents: return state->options.storeRecents;
        case Prog_Option_Notices: return state->options.noticeLevel;
        case Prog_Option_NoticesPlace: return state->options.noticePlace;
        case Prog_Option_NoticesInSidebar: return state->options.noticesInSidebar;
        case Prog_Option_CheckUpdates: return state->options.checkUpdates;
        case Prog_Option_Language: {
            String name = StrMake(state->options.language.text, state->options.language.length);
            for (u32 i = 1; name.length && i < CArrayCount(Prog_OptionLanguages); ++i) if (StrIsEqual(name, Prog_OptionLanguages[i])) return (i32)i;
            for (u64 i = 0; name.length && i < state->languages.names.header.count; ++i) if (StrIsEqual(name, state->languages.names.v[i])) return (i32)(CArrayCount(Prog_OptionLanguages) + i);
            return 0;
        }
        case Prog_Option_MutedNotices: return (i32)state->muted.kinds.header.count;
        case Prog_Option_ShowRecents: return state->options.showRecents;
        case Prog_Option_SortRecents: return state->options.sortRecents;
        case Prog_Option_LoadOnStartup: {
            String layout = StrMake((const char *)state->options.startupLayout, state->options.startupLayoutLength);
            for (u64 i = 0; layout.length && i < state->browser.layoutNames.header.count; ++i) if (Prog_EqualFolded(state->browser.layoutNames.v[i], layout)) return Prog_Startup_Count + (i32)i;
            return state->options.startup;
        }
        case Prog_Option_NewTabShow: return state->options.newTab;
        case Prog_Option_NewTabView: return state->options.newTabView;
        case Prog_Option_SingleWindow: return !state->options.separateInstances;
        case Prog_Option_GoToWindow: return !state->options.gotoInside;
        case Prog_Option_Mcp: return state->options.mcp;
        case Prog_Option_VSync: return !state->options.noVSync;
        case Prog_Option_WindowOpening: return state->options.windowOpening;
        case Prog_Option_HighlightCode: return !state->options.noHighlight;
        case Prog_Option_LoadThumbnails: return state->options.thumbnailMode == Prog_Thumbnails_Never ? 0 : state->options.thumbnailMode == Prog_Thumbnails_Always ? 2 : 1;
        case Prog_Option_CalcFolderSizes: return !state->options.noFolderSizes;
        case Prog_Option_CalcFolderSizesSSD: return !state->options.noFolderSizesSolidState;
        case Prog_Option_CalcFolderSizesHDD: return state->options.folderSizesSpinning;
        case Prog_Option_CalcFolderSizesNetwork: return state->options.folderSizesNetwork;
        case Prog_Option_ActOnPress: return !state->options.actOnRelease;
        case Prog_Option_SingleClick: return state->options.singleClick;
        case Prog_Option_SingleClickFoldersOnly: return state->options.singleClickFoldersOnly;
        case Prog_Option_HoverToSelect: return state->options.hoverToSelect;
        case Prog_Option_HoverToFocus: return !state->options.clickToFocus;
        case Prog_Option_UnderlineOnHover: return !state->options.underlineAlways;
        case Prog_Option_DoubleClickToParent: return state->options.doubleClickToParent;
        case Prog_Option_ClickToRename: return !state->options.noClickRename;
        case Prog_Option_Overscroll: return !state->options.noOverscroll;
        case Prog_Option_ReverseScroll: return state->options.reverseScroll;
        case Prog_Option_CharacterKeyAction: return state->options.characterKeys;
        case Prog_Option_Transparency: return state->options.transparent != 0;
        case Prog_Option_PopupBlur: return (i32)floorf(Prog_GlassBlur + 0.5f);
        case Prog_Option_PopupOpacity: return (i32)floorf(Prog_GlassPopup.a * 100 + 0.5f);
        case Prog_Option_WindowOpacity: return (i32)floorf(Prog_GlassWindow.a * 100 + 0.5f);
        case Prog_Option_Backdrop: return state->options.glassBackdrop;
        default: return 0;
    }
}

// Sets `name = value` in Settings.conf, over the line that sets it or that names it commented out, else at its end, and applies the file.
// Without a config folder the lines set this run stand in for the file, so that each keeps the ones before it.
function void Prog_WriteSetting(Prog_State *state, String name, String value)
{
    Scratch scratch = GetScratch();
    b32 file = state->configDirectory.length != 0;
    String path = file ? Prog_JoinPath(scratch.arena, state->configDirectory, S("Settings.conf")) : (String){0};
    String text = state->settings.runText;
    if (file && !P_ReadFile(scratch.arena, path, &text)) text = Prog_SettingsTemplate(scratch.arena, state);
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    u64 set = UINT64_MAX, commented = UINT64_MAX;
    for (u64 i = 0; i < lines.header.count; ++i) {
        String line = lines.v[i];
        b32 comment = line.length && line.value[0] == '#';
        while (line.length && (line.value[0] == '#' || line.value[0] == ' ')) line = StrFrom(line, 1);
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!equals.exists) continue;
        String key = StrFromTo(line, 0, (i64)equals.value);
        while (key.length && key.value[key.length - 1] == ' ') --key.length;
        if (!StrIsEqual(key, name)) continue;
        if (!comment) set = i;
        else if (commented == UINT64_MAX) commented = i;
    }
    String entry = StrFormat(scratch.arena, "%S = %S", name, value);
    u64 at = set != UINT64_MAX ? set : commented;
    StrBuilder out = {0};
    for (u64 i = 0; i < lines.header.count; ++i) {
        // The text's own last newline leaves an empty last piece.
        if (i + 1 == lines.header.count && !lines.v[i].length) break;
        StrBuildStr(scratch.arena, &out, i == at ? entry : lines.v[i]);
        StrBuildChar(scratch.arena, &out, '\n');
    }
    if (at == UINT64_MAX) {
        StrBuildStr(scratch.arena, &out, entry);
        StrBuildChar(scratch.arena, &out, '\n');
    }
    if (file) {
        P_WriteFile(scratch.arena, path, out.buffer);
        Prog_ReloadSettingsFile(state);
    } else {
        ArenaClear(&state->settings.runArena);
        state->settings.runText = StrCopy(&state->settings.runArena, out.buffer);
        Prog_ApplySettings(state, state->settings.runText);
    }
    ReleaseScratch(scratch);
}

// Shows `option` at `value` for now, without saving it, as while a slider is dragged; only the numbers have this.
function void Prog_PreviewOption(Prog_State *state, Prog_Option option, i32 value)
{
    const Prog_OptionDesc *desc = option < Prog_Option_Count ? &Prog_Options[option] : NULL;
    if (!desc || desc->choices) return;
    value = Min(Max(value, desc->least), desc->most);
    if (option == Prog_Option_FontSize) state->options.uiScale = (f32)value / Prog_FontPixels;
    if (option == Prog_Option_InspectorFontSize) Prog_SetInspectorTextSize(state, (u32)value);
    if (option == Prog_Option_PopupBlur) Prog_GlassBlur = (f32)value;
    if (option == Prog_Option_PopupOpacity) Prog_GlassPopup.a = (f32)value / 100.0f;
    if (option == Prog_Option_WindowOpacity) Prog_GlassWindow.a = (f32)value / 100.0f;
    if (option == Prog_Option_PopupOpacity || option == Prog_Option_WindowOpacity || option == Prog_Option_PopupBlur) Prog_ApplyTheme(&state->ui, state->options.transparent);
    if (option == Prog_Option_Spacing) state->options.spacingShift = value - 4;
    if (option == Prog_Option_InactiveOpacity) state->options.inactiveShift = value - 60;
}

// The choices of `option`: its table's, and for Load On Startup the saved layouts after them.
function const String *Prog_OptionChoices(const Prog_State *state, Prog_Option option, Arena *arena, u32 *count)
{
    const Prog_OptionDesc *desc = &Prog_Options[option];
    *count = desc->choiceCount;
    // The schemes take the custom ones after the built-in ones.
    b32 schemes = option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme;
    const ArrayStr *more = option == Prog_Option_LoadOnStartup ? &state->browser.layoutNames : schemes ? &state->settings.schemeNames : option == Prog_Option_Language ? &state->languages.names : NULL;
    if (!more || !more->header.count) return desc->choices;
    String *all = ArenaPushArray(arena, desc->choiceCount + more->header.count, String);
    for (u32 i = 0; i < desc->choiceCount; ++i) all[i] = desc->choices[i];
    for (u64 i = 0; i < more->header.count; ++i) all[desc->choiceCount + i] = more->v[i];
    *count = desc->choiceCount + (u32)more->header.count;
    return all;
}

// Starts typing in `option`'s slider, its value there selected to be typed over.
function void Prog_BeginSliderEdit(Prog_State *state, Prog_Option option)
{
    if (option >= Prog_Option_Count || Prog_Options[option].control != Prog_OptionControl_Slider) return;
    state->settings.sliderOption = (u8)(option + 1);
    state->settings.sliderInvalid = false;
    state->settings.sliderEdit = (Prog_TextEdit){0};
    String text = StrFormat(&state->frameArena, "%d", Prog_OptionValue(state, option));
    Prog_EditReplace(&state->settings.sliderEdit, (const u8 *)text.value, (u32)text.length);
    state->settings.sliderEdit.anchor = 0;
}

// Stops typing in a slider; `keep` sets its option to what was typed, worked out and rounded, which fails, typing on, while it does not read.
function b32 Prog_EndSliderEdit(Prog_State *state, b32 keep)
{
    if (!state->settings.sliderOption) return true;
    Prog_Option option = (Prog_Option)(state->settings.sliderOption - 1);
    f64 value = 0;
    if (keep && !Prog_EvaluateExpression(Prog_EditText(&state->settings.sliderEdit), &value)) {
        state->settings.sliderInvalid = true;
        return false;
    }
    state->settings.sliderOption = 0;
    state->settings.sliderInvalid = false;
    if (keep) Prog_SetOption(state, option, (i32)floor(value + 0.5));
    return true;
}

// The box being typed in changes the color as soon as it reads as one: a number up to its channel's greatest, or six hex digits.
function void Prog_PickerTyped(Prog_State *state)
{
    String text = Prog_EditText(&state->settings.pickerEdit);
    if (!text.length) return;
    u32 value = 0;
    u32 base = state->settings.pickerField == 7 ? 16 : 10;
    for (u64 i = 0; i < text.length; ++i) {
        u32 digit = (u32)Prog_HexDigit(text.value[i]);
        if (digit >= base) return;
        value = value * base + digit;
    }
    if (state->settings.pickerField == 7) {
        if (text.length == 6) Prog_PickHex(state, value);
        return;
    }
    local_persist const u32 greatest[6] = { 360, 100, 100, 255, 255, 255 };
    u32 channel = state->settings.pickerField - 1u;
    Prog_PickColor(state, channel, (f32)Min(value, greatest[channel]) / (f32)greatest[channel]);
}

// Sets an option that takes a name, such as a font's, to `text`; an empty one goes back to the default.
function void Prog_SetOptionText(Prog_State *state, Prog_Option option, String text)
{
    if (option >= Prog_Option_Count) return;
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Prog_WriteSetting(state, desc->setting, text);
}

// Sets `option` to `value`, kept within what it takes, in Settings.conf; without a config folder only for this run.
function void Prog_SetOption(Prog_State *state, Prog_Option option, i32 value)
{
    if (option >= Prog_Option_Count) return;
    // The system's, not Settings.conf's.
    if (option == Prog_Option_LongPaths) {
        Prog_SetLongPaths(state, value != 0);
        return;
    }
    // Following the system is having no theme line; leaving it keeps the theme shown.
    if (option == Prog_Option_SystemScheme) {
        String shown = {0};
        u8 scheme = Prog_ShownScheme(state, &shown);
        if (!shown.length) shown = scheme < Prog_BuiltInSchemes ? Prog_OptionSchemes[scheme] : S(Prog_DefaultScheme);
        Prog_WriteSetting(state, S("theme"), value ? (String){0} : shown);
        return;
    }
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Scratch scratch = GetScratch();
    u32 choiceCount = 0;
    const String *choices = Prog_OptionChoices(state, option, scratch.arena, &choiceCount);
    i32 least = choices ? 0 : desc->least, most = choices ? (i32)choiceCount - 1 : desc->most;
    value = Min(Max(value, least), most);
    String text = choices ? choices[value] : option == Prog_Option_FontSize ? StrFormat(scratch.arena, "%.4f", (f64)value / Prog_FontPixels) : StrFormat(scratch.arena, "%d", value);
    Prog_WriteSetting(state, desc->setting, text);
    ReleaseScratch(scratch);
    // What the folder lists, marks or measures changes with these, so it is listed again; applying the hidden files' does that itself.
    if (option == Prog_Option_ShowSystemFiles || option == Prog_Option_ShowRecents || option == Prog_Option_SortRecents ||
        (option >= Prog_Option_CalcFolderSizes && option <= Prog_Option_CalcFolderSizesNetwork)) {
        Prog_Reload(state);
    }
}

// What `option` is while Settings.conf leaves it out.
function i32 Prog__OptionDefault(Prog_Option option)
{
    switch (option) {
        case Prog_Option_FontSize: return (i32)Prog_FontPixels;
        case Prog_Option_InspectorFontSize: return Prog_InspectorFontSize;
        case Prog_Option_InspectorLayout: return Prog_InspectorLayout_Auto;
        case Prog_Option_TabStyle: return Prog_TabStyle_Classic;
        case Prog_Option_LightScheme: return Prog_LightScheme;
        case Prog_Option_Spacing: return 4;
        case Prog_Option_InactiveOpacity: return 60;
        case Prog_Option_LoadOnStartup: return Prog_Startup_LastSession;
        case Prog_Option_NewTabShow: return Prog_NewTab_Root;
        case Prog_Option_NewTabView: return Prog_NewTabView_Details;
        case Prog_Option_StoreRecents: return Prog_StoreRecents_Persistent;
        case Prog_Option_Notices: return Prog_NoticeLevel_All;
        case Prog_Option_CharacterKeyAction: return Prog_CharacterKeys_TypeInFilter;
        case Prog_Option_PopupBlur: return Prog_DefaultGlassBlur;
        case Prog_Option_CompressionLevel: return 9;
        case Prog_Option_VideoQuality: return 19;
        case Prog_Option_AudioVolume: return 100;
        case Prog_Option_NoticesInSidebar: return 1;
        case Prog_Option_CheckUpdates: return Prog_HasRepository ? 1 : 0;
        case Prog_Option_Language: {
            for (u32 i = 1; i < CArrayCount(Prog_OptionLanguages); ++i) if (StrIsEqual(Prog_SystemLanguage(), Prog_OptionLanguages[i])) return (i32)i;
            return 0;
        }
        case Prog_Option_PopupOpacity: return (i32)floorf(Prog_DefaultPopupOpacity * 100 + 0.5f);
        case Prog_Option_WindowOpacity: return (i32)floorf(Prog_DefaultGlassOpacity * 100 + 0.5f);
        case Prog_Option_Backdrop: return PlatformBackdrop_Acrylic;
        case Prog_Option_LoadThumbnails: case Prog_Option_Animations: case Prog_Option_RoundCorners: case Prog_Option_ShowFileExtension: case Prog_Option_SystemScheme:
        case Prog_Option_ShortenedPaths: case Prog_Option_Breadcrumbs: case Prog_Option_ConfirmEmptyTrash: case Prog_Option_SingleWindow: case Prog_Option_GoToWindow:
        case Prog_Option_VSync: case Prog_Option_HighlightCode: case Prog_Option_CalcFolderSizes: case Prog_Option_CalcFolderSizesSSD:
        case Prog_Option_ActOnPress: case Prog_Option_UnderlineOnHover: case Prog_Option_ClickToRename: case Prog_Option_Overscroll: case Prog_Option_Tooltips:
        case Prog_Option_Transparency: case Prog_Option_ShowHiddenFiles: case Prog_Option_VideoMuted: return 1;
        default: return 0;
    }
}

// Whether `option` is at its default; the colors, which follow the scheme, and the muted notices always are.
function b32 Prog_OptionIsDefault(const Prog_State *state, Prog_Option option)
{
    if (option >= Prog_Option_Count || option == Prog_Option_LongPaths) return true;
    // A scheme not chosen yet, which follows the system's mode.
    if (option == Prog_Option_ColorScheme && state->options.systemScheme) return true;
    switch (Prog_Options[option].control) {
        case Prog_OptionControl_Font: return !(option == Prog_Option_InspectorFont ? state->options.inspectorFont : state->options.font).length;
        case Prog_OptionControl_Switch: case Prog_OptionControl_Stepper: case Prog_OptionControl_Slider: case Prog_OptionControl_Choice:
            return Prog_OptionValue(state, option) == Prog__OptionDefault(option);
        default: return true;
    }
}

function void Prog_RestoreOption(Prog_State *state, Prog_Option option)
{
    if (Prog_OptionIsDefault(state, option)) return;
    if (Prog_Options[option].control == Prog_OptionControl_Font) Prog_SetOptionText(state, option, (String){0});
    else Prog_SetOption(state, option, Prog__OptionDefault(option));
}

// Gives `kind` the hotkeys `hotkeys` in Settings.conf, in place of its defaults; without a config folder only for this run.
function void Prog_SetHotkeys(Prog_State *state, Prog_CommandKind kind, const Prog_Hotkey *hotkeys, u32 count)
{
    Scratch scratch = GetScratch();
    String name = StrFormat(scratch.arena, "hotkey.%S", Prog_Commands[kind].name), value = Prog_HotkeyListSetting(scratch.arena, hotkeys, count);
    Prog_WriteSetting(state, name, value);
    ReleaseScratch(scratch);
}

function void Prog_SetTransparent(Prog_State *state, b32 transparent)
{
    state->options.transparent = transparent;
    Prog_ApplyTheme(&state->ui, state->options.transparent);
}

// Queues `option` set to `value`, as its controls do; `preview` shows it without saving it yet.
function void Prog__QueueOption(Prog_State *state, Prog_Option option, i32 value, u64 order, b32 preview)
{
    Prog_QueueCommand(state, Prog_CommandKind_OptionSet, (u64)option, preview ? 1 : 0, order)->target = (u64)(i64)value;
}

// A choice's name as the Settings screen shows it: longer words where Settings.conf has shorter ones, else with a capital first letter.
function String Prog__OptionName(Arena *arena, Prog_Option option, String name)
{
    // A language goes by its own name.
    if (option == Prog_Option_Language) return name;
    // The names below come of the settings' words with a capital first letter; listed here, they are translated as the rest are.
    local_persist const String words[] = { TrInit("Square"), TrInit("Round"), TrInit("Auto"), TrInit("Never"), TrInit("Always"), TrInit("Default"), TrInit("Acrylic"),
                                           TrInit("Mica"), TrInit("Tabbed"), TrInit("None"), TrInit("Persistent"), TrInit("Session"), TrInit("Root"), TrInit("Home"),
                                           TrInit("Current"), TrInit("All"), TrInit("Standard"), TrInit("Smooth"), TrInit("Instant"), TrInit("Center"), TrInit("Right") };
    (void)words;
    if (option == Prog_Option_LoadThumbnails && StrIsEqual(name, S("local"))) return Tr("Local Disks");
    if (option == Prog_Option_AudioFormat) {
        for (u32 i = 0; i < CArrayCount(Prog_AudioFormats); ++i) if (StrIsEqual(name, Prog_AudioFormats[i])) return Prog_AudioFormatLabels[i];
    }
    if (option == Prog_Option_VideoCodec) return StrIsEqual(name, S("hevc")) ? NoTr("HEVC (H.265)") : StrIsEqual(name, S("h264")) ? NoTr("H.264") : NoTr("AV1");
    if (option == Prog_Option_Borders) return StrFormat(arena, TrF("%S px"), name);
    if (option == Prog_Option_InspectorLayout && StrIsEqual(name, S("right"))) return Tr("Horizontal");
    if (option == Prog_Option_InspectorLayout && StrIsEqual(name, S("below"))) return Tr("Vertical");
    if (option == Prog_Option_LoadOnStartup && StrIsEqual(name, S("session"))) return Tr("Last Session");
    if (option == Prog_Option_NewTabView) {
        if (StrIsEqual(name, S("icons"))) return Tr("M Icons");
        if (StrIsEqual(name, S("large"))) return Tr("L Icons");
        if (StrIsEqual(name, S("xlarge"))) return Tr("XL Icons");
    }
    if (option == Prog_Option_Notices) {
        if (StrIsEqual(name, S("warnings"))) return Tr("Warnings And Errors");
        if (StrIsEqual(name, S("errors"))) return Tr("Errors Only");
        if (StrIsEqual(name, S("off"))) return Tr("None");
    }
    // A built-in scheme shows its theme's own name, and a custom one keeps its.
    b32 schemes = option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme;
    for (u32 i = 0; schemes && i < Prog_BuiltInSchemes; ++i) if (StrIsEqual(name, Prog_OptionSchemes[i])) return StrFromCStr(Prog_OptionSchemeLabels[i]);
    if (schemes) return name;
    // A layout keeps its own name.
    if (option == Prog_Option_LoadOnStartup && !StrIsEqual(name, S("root")) && !StrIsEqual(name, S("home"))) return name;
    if (option == Prog_Option_CharacterKeyAction) {
        if (StrIsEqual(name, S("filter"))) return Tr("Type In Filter");
        if (StrIsEqual(name, S("hotkey"))) return Tr("Trigger Hotkey");
        if (StrIsEqual(name, S("select"))) return Tr("Select Typed Item");
    }
    String result = StrCopy(arena, name);
    if (result.length && result.value[0] >= 'a' && result.value[0] <= 'z') ((char *)result.value)[0] = (char)(result.value[0] - 'a' + 'A');
    return Prog_Tr(result);
}

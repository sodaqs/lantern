// Settings.conf: read, applied and written as a template, and the choices its lines take.

// Closes the dropdowns of the Settings screen, the schemes' and the muted notices'.
function void Prog_CloseDropdowns(Prog_State *state)
{
    state->settings.schemesOpen = 0;
    Prog_CloseMuted(state);
}

// Opens the Settings screen, on the tab it showed last, or closes it; the logo of its About page is made as it opens.
function void Prog_ToggleSettings(Prog_State *state)
{
    Prog_CloseMenu(state);
    Prog_ClosePalette(state);
    state->settings.open = !state->settings.open;
    state->settings.typing = false;
    Prog_CloseDropdowns(state);
    if (!state->settings.open) return;
    state->settings.highlight = 0;
    Prog__LoadLogo(state);
}

function void Prog_CloseSettings(Prog_State *state) { state->settings.open = false; }

// A new frame, which says anew whether it draws the chip being rebound and the previews of the fonts.
function void Prog_SettingsFrameBegin(Prog_State *state) { state->settings.hotkeyChipShown = state->settings.fontPreviewsShown = false; }

// The frame is built: a chip being rebound that went out of sight, with its menu or its palette row, stops, and the previews of fonts out of sight go.
function void Prog_SettingsFrameEnd(Prog_State *state)
{
    if (state->settings.hotkeyKind && !state->settings.hotkeyChipShown) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, 0);
    if (!state->settings.fontPreviewsShown) Prog_ReleaseFontPreviews(state);
}

// The schemes' dropdown under `option`, highlighting the scheme it shows, or closed when it is open there.
function void Prog_OpenSchemes(Prog_State *state, Prog_Option option)
{
    if (state->settings.schemesOpen == option + 1) {
        state->settings.schemesOpen = 0;
        return;
    }
    state->settings.schemesOpen = (u8)(option + 1);
    state->settings.schemesHighlight = (u32)Prog_OptionValue(state, option);
}

// The theme's colors by the names the settings give them.
global const struct { const char *name; u64 offset; } Prog_ThemeColors[] = {
#define Prog__ThemeColor(field) { #field, offsetof(Prog_Theme, field) }
    Prog__ThemeColor(window), Prog__ThemeColor(background), Prog__ThemeColor(inner), Prog__ThemeColor(caption), Prog__ThemeColor(menu), Prog__ThemeColor(panel), Prog__ThemeColor(alternateRow),
    Prog__ThemeColor(separator), Prog__ThemeColor(hover), Prog__ThemeColor(selection), Prog__ThemeColor(focus), Prog__ThemeColor(tabBorder),
    Prog__ThemeColor(text), Prog__ThemeColor(textDim), Prog__ThemeColor(textHeading), Prog__ThemeColor(textMatch),
    Prog__ThemeColor(marquee), Prog__ThemeColor(accent), Prog__ThemeColor(track), Prog__ThemeColor(outline), Prog__ThemeColor(danger), Prog__ThemeColor(icon), Prog__ThemeColor(iconDisabled),
    Prog__ThemeColor(file), Prog__ThemeColor(folder), Prog__ThemeColor(contentHover), Prog__ThemeColor(contentSelection), Prog__ThemeColor(contentDisabledSelection),
    Prog__ThemeColor(outlineHover), Prog__ThemeColor(outlineSelection), Prog__ThemeColor(outlineDisabledSelection), Prog__ThemeColor(matchHover), Prog__ThemeColor(matchSelection),
    Prog__ThemeColor(matchDisabledSelection), Prog__ThemeColor(codeKeyword), Prog__ThemeColor(codeString), Prog__ThemeColor(codeNumber), Prog__ThemeColor(codeHeading),
    Prog__ThemeColor(hoverAmount), Prog__ThemeColor(hiddenAmount), Prog__ThemeColor(disabledAmount),
#undef Prog__ThemeColor
};
static_assert(sizeof(Prog_ThemeColors) / sizeof(Prog_ThemeColors[0]) * sizeof(R_Color) == sizeof(Prog_Theme));

// What Windows draws behind a see-through window, by its names in the settings, in PlatformBackdrop's order.
global const String Prog_OptionBackdrops[PlatformBackdrop_Count] = { SInit("acrylic"), SInit("mica"), SInit("tabbed"), SInit("none") };
global const String Prog_OptionOpenings[Prog_WindowOpening_Count] = { SInit("standard"), SInit("smooth"), SInit("instant") };

// A switch setting's words: on, true or 1, and off, false or 0.
function b32 Prog_SettingOn(String value) { return Prog_EqualFolded(value, S("on")) || Prog_EqualFolded(value, S("true")) || StrIsEqual(value, S("1")); }
function b32 Prog__SettingOff(String value) { return Prog_EqualFolded(value, S("off")) || Prog_EqualFolded(value, S("false")) || StrIsEqual(value, S("0")); }

// A setting's number, such as "1.25"; -1 when it is not one.
function f32 Prog__ParseNumber(String value)
{
    f32 number = 0, fraction = 0;
    for (u64 i = 0; i < value.length; ++i) {
        char c = value.value[i];
        if (c == '.' && fraction == 0) fraction = 0.1f;
        else if (c >= '0' && c <= '9' && fraction == 0) number = number * 10 + (f32)(c - '0');
        else if (c >= '0' && c <= '9') { number += (f32)(c - '0') * fraction; fraction *= 0.1f; }
        else return -1;
    }
    return value.length ? number : -1;
}

// The words Settings.conf has for the choices of the start, new tabs and recents.
global const String Prog_OptionStoreRecents[Prog_StoreRecents_Count] = { SInit("persistent"), SInit("session"), SInit("never") };
global const String Prog_OptionTabStyles[Prog_TabStyle_Count] = { SInit("rounded"), SInit("classic") };
// The notices shown, by Prog_NoticeKind: all of them, warnings and errors, errors, or none.
global const String Prog_OptionVideoCodecs[] = { SInit("hevc"), SInit("h264"), SInit("av1") };
global const String Prog_OptionNotices[Prog_NoticeKind_Count + 1] = { SInit("all"), SInit("warnings"), SInit("errors"), SInit("off") };
global const String Prog_OptionStartups[Prog_Startup_Count] = { SInit("session"), SInit("root"), SInit("home") };
global const String Prog_OptionNewTabs[Prog_NewTab_Count] = { SInit("root"), SInit("home"), SInit("current") };
global const String Prog_OptionNewTabViews[Prog_NewTabView_Count] = { SInit("details"), SInit("list"), SInit("columns"), SInit("icons"), SInit("large"), SInit("xlarge") };
global const String Prog_OptionCharacterKeys[Prog_CharacterKeys_Count] = { SInit("filter"), SInit("hotkey"), SInit("select") };

// Applies settings `text`, lines of "name = value", over the defaults; unknown names and bad values are skipped, and a line starting with '#' is a comment.
//   scale = 1.25                  the UI's size beyond the display's own scale
//   theme = nord                  a built-in scheme, under the colors below
//   animations = false            menus, scrolling and the caret change at once
//   color.<theme field> = #rrggbb[aa]
//   glass.window = #rrggbbaa      the transparent theme's tint over what is behind the window, the scheme's window color without it
//   glass.popup = #rrggbbaa       the tint over the blur under menus, the palette and the other floating boxes, the scheme's surface color without it
//   glass.opacity = 80            how much of glass.window's tint covers what is behind, in percent, where there is no backdrop to choose
//   glass.popupOpacity = 60       how much of the popups' tint covers that blur, in percent, over its own opacity, in every theme
//   glass.blur = 8                how far that blur reaches, a gaussian's standard deviation in logical pixels; 0 leaves them unblurred and opaque
//   glass.backdrop = acrylic      what Windows draws behind the window: acrylic, mica, tabbed or none
//   transparent = true            the transparent theme
//   inspector.fontSize = 10       the inspector's text size in points, and inspector.layout = auto, right or below where it sits
//   hotkey.<Command> = Ctrl+K, F6  replaces the command's default hotkeys; "none" leaves it without
// The value Settings.conf in `configDirectory` gives `name`, the last line's that sets it, in `arena`; empty without one. For what is read before the settings are.
function String Prog_SettingFromFile(Arena *arena, String configDirectory, String name)
{
    String text = {0}, result = {0};
    if (!configDirectory.length || !P_ReadFile(arena, Prog_JoinPath(arena, configDirectory, S("Settings.conf")), &text)) return result;
    ArrayStr lines = StrSplit(arena, text, '\n');
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        while (line.length && line.value[0] == ' ') line = StrFrom(line, 1);
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!equals.exists || line.value[0] == '#') continue;
        String field = StrFromTo(line, 0, (i64)equals.value), value = StrFrom(line, equals.value + 1);
        while (field.length && field.value[field.length - 1] == ' ') --field.length;
        while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
        if (StrIsEqual(field, name)) result = value;
    }
    return result;
}

// Whether the settings in `configDirectory` give each run a window of its own, read before the window opens.
function b32 Prog_SeparateInstances(String configDirectory)
{
    Scratch scratch = GetScratch();
    b32 result = Prog__SettingOff(Prog_SettingFromFile(scratch.arena, configDirectory, S("instances.single")));
    ReleaseScratch(scratch);
    return result;
}

// Makes `name` the language shown, which the menu items kept by their text follow.
function void Prog_ShowLanguage(Prog_State *state, String name)
{
    Prog_TranslateMenuLists(state, true);
    Prog_UseLanguage(state, name);
    Prog_TranslateMenuLists(state, false);
}

function void Prog_ApplySettings(Prog_State *state, String text)
{
    Prog_ThemeUser = Prog_ThemeCustom;
    b8 colorGiven[CArrayCount(Prog_ThemeColors)] = {0};
    MemCopy(state->settings.schemeGroups, Prog_SchemeColors[0], sizeof(state->settings.schemeGroups));
    state->settings.scheme = 0;
    state->settings.lightScheme = Prog_LightScheme;
    state->settings.schemeName.length = state->settings.lightSchemeName.length = state->settings.darkSchemeName.length = 0;
    Prog_GlassWindow = (R_Color){ 0, 0, 0, Prog_DefaultGlassOpacity };
    Prog_GlassPopup = (R_Color){ 0, 0, 0, Prog_DefaultPopupOpacity };
    Prog_GlassWindowOwn = Prog_GlassPopupOwn = false;
    Prog_GlassBlur = Prog_DefaultGlassBlur;
    state->options.glassBackdrop = PlatformBackdrop_Acrylic;
    state->options.uiScale = 1;
    state->options.animationsOff = false;
    state->options.transparent = true;
    state->settings.scheme = 0;
    state->options.systemScheme = true;
    state->options.spacingShift = 0;
    state->options.borderSize = 0;
    state->options.squareCorners = false;
    state->options.alternatingRows = false;
    state->options.inactiveShift = 0;
    state->options.actOnRelease = state->options.singleClick = state->options.singleClickFoldersOnly = state->options.hoverToSelect = false;
    state->options.clickToFocus = true;
    state->options.underlineAlways = state->options.doubleClickToParent = state->options.noClickRename = state->options.noOverscroll = state->options.reverseScroll = false;
    state->options.characterKeys = Prog_CharacterKeys_TypeInFilter;
    state->options.hideExtensions = state->options.showSystem = false;
    state->options.fullPaths = state->options.noTrail = state->options.sidebarTree = false;
    state->options.thumbnailMode = Prog_Thumbnails_LocalDisk;
    for (u32 i = 0; i < Prog_QuickAction_Count; ++i) state->options.quickOrder[i] = (u8)i;
    state->options.quickCount = Prog_QuickAction_Count;
    b32 pinnedBefore = state->options.pinnedPlaces;
    state->options.pinnedPlaces = false;
    state->options.showCheckboxes = state->options.noTrashConfirm = state->options.menuInline = state->options.menuQuickActions = state->options.noTooltips = state->options.separateInstances = state->options.gitFetch = state->options.mcp = state->options.showStatusBar = state->options.showSidebarFilter = state->options.showTabList = state->options.gotoInside = false;
    state->options.startup = Prog_Startup_LastSession;
    state->options.newTab = Prog_NewTab_Root;
    state->options.newTabView = Prog_NewTabView_Details;
    state->options.storeRecents = Prog_StoreRecents_Persistent;
    state->options.tabStyle = Prog_TabStyle_Classic;
    state->options.archiveLevel = 9;
    state->options.videoCodec = 0;
    state->options.videoQuality = 19;
    state->options.audioFormat = 0;
    state->options.audioFolderLength = 0;
    state->options.downloadAudio = state->options.downloadPlaylist = state->options.deleteFinishedTorrents = false;
    state->options.videoAutoplay = state->options.videoSound = false;
    state->options.audioVolume = 100;
    state->options.noticeLevel = Prog_NoticeKind_Info;
    state->options.noticesInSidebar = true;
    state->options.checkUpdates = Prog_HasRepository;
    state->options.showRecents = state->options.sortRecents = state->options.noVSync = state->options.noHighlight = false;
    state->options.windowOpening = Prog_WindowOpening_Standard;
    state->options.font.length = state->options.inspectorFont.length = 0;
    String system = Prog_SystemLanguage();
    state->options.language.length = (u32)system.length;
    MemCopy(state->options.language.text, system.value, system.length);
    state->options.noFolderSizes = state->options.noFolderSizesSolidState = state->options.folderSizesSpinning = state->options.folderSizesNetwork = false;
    b32 showHidden = true;
    u32 inspectorFontSize = Prog_InspectorFontSize;
    u8 inspectorLayout = Prog_InspectorLayout_Auto;
    Prog_ForgetHotkeys(state);
    Scratch scratch = GetScratch();
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        while (line.length && line.value[0] == ' ') line = StrFrom(line, 1);
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!line.length || line.value[0] == '#' || !equals.exists) continue;
        String name = StrFromTo(line, 0, (i64)equals.value), value = StrFrom(line, equals.value + 1);
        while (name.length && name.value[name.length - 1] == ' ') --name.length;
        while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
        R_Color color;
        f32 number = Prog__ParseNumber(value);
        if (StrIsEqual(name, S("scale"))) {
            if (number >= 0.5f && number <= 3) state->options.uiScale = number;
        } else if (StrIsEqual(name, S("glass.window")) && Prog_ParseColor(value, &color)) {
            Prog_GlassWindow = color;
            Prog_GlassWindowOwn = true;
        } else if (StrIsEqual(name, S("glass.popup")) && Prog_ParseColor(value, &color)) {
            Prog_GlassPopup = color;
            Prog_GlassPopupOwn = true;
        } else if (StrIsEqual(name, S("glass.opacity"))) {
            if (number >= 0 && number <= 100) Prog_GlassWindow.a = number / 100.0f;
        } else if (StrIsEqual(name, S("glass.popupOpacity"))) {
            if (number >= 0 && number <= 100) Prog_GlassPopup.a = number / 100.0f;
        } else if (StrIsEqual(name, S("glass.blur"))) {
            if (number >= 0 && number <= 100) Prog_GlassBlur = number;
        } else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionBackdrops[i])) state->options.glassBackdrop = (u8)i;
        } else if (StrIsEqual(name, S("theme")) && value.length) {
            // Colors given before the theme line are replaced with the rest; an empty one leaves the theme to the system.
            state->settings.scheme = Prog__UseScheme(state, value, state->settings.schemeGroups);
            Prog_ThemeUser = Prog__ThemeFromScheme(state->settings.schemeGroups);
            state->settings.schemeName.length = (u32)Min(value.length, (u64)sizeof(state->settings.schemeName.text));
            MemCopy(state->settings.schemeName.text, value.value, state->settings.schemeName.length);
            // One chosen is kept, whatever the system's mode.
            state->options.systemScheme = false;
        } else if (StrIsEqual(name, S("theme.light"))) {
            u32 unused[Prog_ColorGroupCount];
            state->settings.lightScheme = Prog__UseScheme(state, value, unused);
            state->settings.lightSchemeName.length = (u32)Min(value.length, (u64)sizeof(state->settings.lightSchemeName.text));
            MemCopy(state->settings.lightSchemeName.text, value.value, state->settings.lightSchemeName.length);
        } else if (StrIsEqual(name, S("theme.dark"))) {
            state->settings.darkSchemeName.length = (u32)Min(value.length, (u64)sizeof(state->settings.darkSchemeName.text));
            MemCopy(state->settings.darkSchemeName.text, value.value, state->settings.darkSchemeName.length);
        } else if (StrIsEqual(name, S("borders"))) {
            // In half pixels from 1 to 3; anything else is 1.
            f32 halves = floorf(number * 2 + 0.5f);
            state->options.borderSize = halves >= 2 && halves <= 6 ? (u8)(halves - 2) : 0;
        } else if (StrIsEqual(name, S("spacing"))) {
            if (number >= 0 && number <= 13) state->options.spacingShift = (i32)number - 4;
        } else if (StrIsEqual(name, S("corners"))) {
            state->options.squareCorners = Prog_EqualFolded(value, S("square"));
        } else if (StrIsEqual(name, S("rows.alternate"))) {
            state->options.alternatingRows = Prog_EqualFolded(value, S("on")) || Prog_EqualFolded(value, S("true")) || StrIsEqual(value, S("1"));
        } else if (StrIsEqual(name, S("files.extensions"))) {
            state->options.hideExtensions = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("files.hidden"))) {
            showHidden = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("paths.short"))) {
            state->options.fullPaths = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("paths.trail"))) {
            state->options.noTrail = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("places.pinned"))) {
            b32 on = Prog_SettingOn(value);
            // Read again at once when turned on.
            if (on && !pinnedBefore) Prog_LookAtPinned(state);
            state->options.pinnedPlaces = on;
        } else if (StrIsEqual(name, S("sidebar.tree"))) {
            state->options.sidebarTree = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("menus.inline"))) {
            state->options.menuInline = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("menus.quick"))) {
            state->options.menuQuickActions = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("menus.quick.order"))) {
            // The names of the buttons shown, in their order, comma separated; those left out are hidden.
            state->options.quickCount = 0;
            for (u64 at = 0; at <= value.length;) {
                Index comma = StrIndexChar(StrFrom(value, at), ',', SSF_CountOnFail);
                String part = StrFromTo(value, at, (i64)(at + comma.value));
                while (part.length && part.value[0] == ' ') part = StrFrom(part, 1);
                while (part.length && part.value[part.length - 1] == ' ') --part.length;
                at += comma.value + 1;
                for (u32 a = 0; a < Prog_QuickAction_Count; ++a) {
                    b32 taken = false;
                    for (u32 k = 0; k < state->options.quickCount; ++k) taken |= state->options.quickOrder[k] == a;
                    if (!taken && Prog_EqualFolded(part, Prog_QuickActionNames[a])) state->options.quickOrder[state->options.quickCount++] = (u8)a;
                }
            }
        } else if (StrIsEqual(name, S("tabs.style"))) {
            for (u32 i = 0; i < Prog_TabStyle_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionTabStyles[i])) state->options.tabStyle = (u8)i;
        } else if (StrIsEqual(name, S("tabs.list"))) {
            state->options.showTabList = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("sidebar.filter"))) {
            state->options.showSidebarFilter = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("statusbar"))) {
            state->options.showStatusBar = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("tooltips"))) {
            state->options.noTooltips = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("startup"))) {
            // Any other value names a saved layout.
            state->options.startupLayoutLength = 0;
            b32 known = false;
            for (u32 i = 0; i < Prog_Startup_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionStartups[i])) state->options.startup = (u8)i, known = true;
            if (!known && value.length <= sizeof(state->options.startupLayout)) {
                MemCopy(state->options.startupLayout, value.value, value.length);
                state->options.startupLayoutLength = (u32)value.length;
            }
        } else if (StrIsEqual(name, S("newtab"))) {
            for (u32 i = 0; i < Prog_NewTab_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionNewTabs[i])) state->options.newTab = (u8)i;
        } else if (StrIsEqual(name, S("newtab.view"))) {
            for (u32 i = 0; i < Prog_NewTabView_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionNewTabViews[i])) state->options.newTabView = (u8)i;
        } else if (StrIsEqual(name, S("language"))) {
            state->options.language.length = (u32)Min(value.length, (u64)sizeof(state->options.language.text));
            MemCopy(state->options.language.text, value.value, state->options.language.length);
        } else if (StrIsEqual(name, S("archive.level"))) {
            if (number >= 0 && number <= 9) state->options.archiveLevel = (u8)number;
        } else if (StrIsEqual(name, S("video.codec"))) {
            for (u32 i = 0; i < CArrayCount(Prog_OptionVideoCodecs); ++i) if (Prog_EqualFolded(value, Prog_OptionVideoCodecs[i])) state->options.videoCodec = (u8)i;
        } else if (StrIsEqual(name, S("audio.format"))) {
            for (u32 i = 0; i < CArrayCount(Prog_AudioFormats); ++i) if (Prog_EqualFolded(value, Prog_AudioFormats[i])) state->options.audioFormat = (u8)i;
        } else if (StrIsEqual(name, S("audio.folder"))) {
            state->options.audioFolderLength = (u32)Min(value.length, (u64)sizeof(state->options.audioFolder));
            MemCopy(state->options.audioFolder, value.value, state->options.audioFolderLength);
        } else if (StrIsEqual(name, S("download.audio"))) {
            state->options.downloadAudio = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("video.autoplay"))) {
            state->options.videoAutoplay = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("video.muted"))) {
            state->options.videoSound = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("download.playlist"))) {
            state->options.downloadPlaylist = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("torrents.delete"))) {
            state->options.deleteFinishedTorrents = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("audio.volume"))) {
            if (number >= 0 && number <= 100) state->options.audioVolume = (u8)number;
        } else if (StrIsEqual(name, S("video.quality"))) {
            if (number >= 0 && number <= 51) state->options.videoQuality = (u8)number;
        } else if (StrIsEqual(name, S("notices"))) {
            for (u32 i = 0; i <= Prog_NoticeKind_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionNotices[i])) state->options.noticeLevel = (u8)i;
        } else if (StrIsEqual(name, S("notices.sidebar"))) {
            state->options.noticesInSidebar = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("updates.check"))) {
            state->options.checkUpdates = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("recents.store"))) {
            for (u32 i = 0; i < Prog_StoreRecents_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionStoreRecents[i])) state->options.storeRecents = (u8)i;
        } else if (StrIsEqual(name, S("recents.highlight"))) {
            state->options.showRecents = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("recents.sort"))) {
            state->options.sortRecents = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("font")) || StrIsEqual(name, S("inspector.font"))) {
            Prog_FontName *font = StrIsEqual(name, S("font")) ? &state->options.font : &state->options.inspectorFont;
            font->length = (u32)Min(value.length, (u64)sizeof(font->text));
            MemCopy(font->text, value.value, font->length);
        } else if (StrIsEqual(name, S("vsync"))) {
            state->options.noVSync = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionOpenings[i])) state->options.windowOpening = (u8)i;
        } else if (StrIsEqual(name, S("inspector.highlight"))) {
            state->options.noHighlight = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("checkboxes"))) {
            state->options.showCheckboxes = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("git.fetch"))) {
            state->options.gitFetch = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("trash.confirm"))) {
            state->options.noTrashConfirm = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("instances.single"))) {
            state->options.separateInstances = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("goto.window"))) {
            state->options.gotoInside = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("mcp"))) {
            state->options.mcp = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("thumbnails"))) {
            if (Prog_EqualFolded(value, S("never"))) state->options.thumbnailMode = Prog_Thumbnails_Never;
            if (Prog_EqualFolded(value, S("always"))) state->options.thumbnailMode = Prog_Thumbnails_Always;
        } else if (StrIsEqual(name, S("folders.size"))) {
            state->options.noFolderSizes = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("folders.size.ssd"))) {
            state->options.noFolderSizesSolidState = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("folders.size.hdd"))) {
            state->options.folderSizesSpinning = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("folders.size.network"))) {
            state->options.folderSizesNetwork = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("files.system"))) {
            state->options.showSystem = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("click.onPress"))) {
            state->options.actOnRelease = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("click.single"))) {
            state->options.singleClick = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("click.singleFoldersOnly"))) {
            state->options.singleClickFoldersOnly = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("hover.select"))) {
            state->options.hoverToSelect = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("hover.focus"))) {
            state->options.clickToFocus = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("hover.underline"))) {
            state->options.underlineAlways = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("click.doubleToParent"))) {
            state->options.doubleClickToParent = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("click.rename"))) {
            state->options.noClickRename = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("scroll.over"))) {
            state->options.noOverscroll = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("scroll.reverse"))) {
            state->options.reverseScroll = Prog_SettingOn(value);
        } else if (StrIsEqual(name, S("keys.character"))) {
            for (u32 i = 0; i < Prog_CharacterKeys_Count; ++i) if (Prog_EqualFolded(value, Prog_OptionCharacterKeys[i])) state->options.characterKeys = (u8)i;
        } else if (StrIsEqual(name, S("inactive.opacity"))) {
            if (number >= 0 && number <= 100) state->options.inactiveShift = (i32)number - 60;
        } else if (StrIsEqual(name, S("transparent"))) {
            state->options.transparent = Prog_EqualFolded(value, S("on")) || Prog_EqualFolded(value, S("true")) || StrIsEqual(value, S("1"));
        } else if (StrIsEqual(name, S("inspector.fontSize"))) {
            if (number >= Prog_InspectorFontMin && number <= Prog_InspectorFontMax) inspectorFontSize = (u32)number;
        } else if (StrIsEqual(name, S("inspector.layout"))) {
            local_persist const String layouts[Prog_InspectorLayout_Count] = { SInit("auto"), SInit("right"), SInit("below") };
            for (u32 i = 0; i < Prog_InspectorLayout_Count; ++i) if (Prog_EqualFolded(value, layouts[i])) inspectorLayout = (u8)i;
        } else if (StrIsEqual(name, S("animations"))) {
            state->options.animationsOff = Prog_EqualFolded(value, S("off")) || Prog_EqualFolded(value, S("false")) || StrIsEqual(value, S("0"));
        } else if (name.length > 6 && StrIsEqual(StrFromTo(name, 0, 6), S("color."))) {
            String field = StrFrom(name, 6);
            for (u64 i = 0; i < CArrayCount(Prog_ThemeColors); ++i) {
                if (StrIsEqual(field, StrFromCStr(Prog_ThemeColors[i].name)) && Prog_ParseColor(value, &color)) {
                    *(R_Color *)((u8 *)&Prog_ThemeUser + Prog_ThemeColors[i].offset) = color;
                    colorGiven[i] = true;
                }
            }
        } else if (name.length > 7 && StrIsEqual(StrFromTo(name, 0, 7), S("hotkey."))) {
            String command = StrFrom(name, 7);
            for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
                if (!StrIsEqual(command, Prog_Commands[k].name)) continue;
                Prog_ReplaceHotkeys(state, (Prog_CommandKind)k);
                if (Prog_EqualFolded(value, S("none"))) break;
                for (u64 at = 0; at < value.length;) {
                    Index comma = StrIndexChar(StrFrom(value, at), ',', SSF_CountOnFail);
                    Prog_Hotkey hotkey = { .command = (u16)k };
                    if (Prog_ParseHotkey(StrFromTo(value, at, (i64)(at + comma.value)), &hotkey)) Prog_AddHotkey(state, hotkey);
                    at += comma.value + 1;
                }
                break;
            }
        }
    }
    ReleaseScratch(scratch);
    // Until a scheme is chosen, the system's light mode brings the light one, and its dark mode theme.dark's, the default dark one without it.
    state->settings.systemDark = !state->options.systemScheme || P_PrefersDarkColors();
    const Prog_FontName *dark = &state->settings.darkSchemeName;
    if (state->options.systemScheme && dark->length) {
        u32 unused[Prog_ColorGroupCount];
        state->settings.scheme = Prog__UseScheme(state, StrMake(dark->text, dark->length), state->settings.systemDark ? state->settings.schemeGroups : unused);
        state->settings.schemeName = *dark;
    }
    if (!state->settings.systemDark || (state->options.systemScheme && dark->length)) {
        if (!state->settings.systemDark) Prog__UseScheme(state, state->settings.lightSchemeName.length ? StrMake(state->settings.lightSchemeName.text, state->settings.lightSchemeName.length) : S("light"), state->settings.schemeGroups);
        // The settings' own colors stay over the scheme the system's mode brings.
        Prog_Theme given = Prog_ThemeUser;
        Prog_ThemeUser = Prog__ThemeFromScheme(state->settings.schemeGroups);
        for (u64 i = 0; i < CArrayCount(Prog_ThemeColors); ++i) {
            if (colorGiven[i]) *(R_Color *)((u8 *)&Prog_ThemeUser + Prog_ThemeColors[i].offset) = *(R_Color *)((u8 *)&given + Prog_ThemeColors[i].offset);
        }
    }
    // The inspector's text size and layout change with the file, and keep what its controls set otherwise.
    if (inspectorFontSize != state->settings.fileFontSize) Prog_SetInspectorTextSize(state, state->settings.fileFontSize = inspectorFontSize);
    // Hidden items too, which the shown tab takes when the file changes them, listing its folder again; that includes a listing still on
    // its way, as the first one is when the settings load.
    if ((showHidden ? 2u : 1u) != state->settings.fileHidden) {
        state->settings.fileHidden = showHidden ? 2 : 1;
        Prog_ShowHidden(state, showHidden);
    }
    if (inspectorLayout + 1u != state->settings.fileLayout) {
        Prog_SetInspectorLayout(state, inspectorLayout);
        state->settings.fileLayout = (u8)(inspectorLayout + 1);
    }
    Prog_ApplyTheme(&state->ui, state->options.transparent);
    Prog_ShowLanguage(state, StrMake(state->options.language.text, state->options.language.length));
}

function u64 Prog__HashText(u64 hash, String text)
{
    for (u64 i = 0; i < text.length; ++i) hash = (hash ^ (u8)text.value[i]) * UINT64_C(1099511628211);
    return (hash ^ 0xFF) * UINT64_C(1099511628211);
}

// What Settings.conf, the custom schemes' files and the chosen language's file hold, as a hash, which tells whether any has changed since they
// were applied, as when Matugen renders a scheme again for a new wallpaper.
function u64 Prog__SettingsHash(Prog_State *state, String *settings, Arena *arena)
{
    *settings = (String){0};
    u64 hash = UINT64_C(14695981039346656037);
    if (!state->configDirectory.length) return hash;
    P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, S("Settings.conf")), settings);
    hash = Prog__HashText(hash, *settings);
    P_DirectoryResult listing = P_EnumerateDirectory(arena, state->configDirectory, NULL);
    u64 extension = Prog_SchemeExtension.length;
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        String file = listing.files.v[i].name, text = {0};
        if (listing.files.v[i].kind != P_FileKind_File || file.length <= extension || !Prog_EqualFolded(StrFrom(file, file.length - extension), Prog_SchemeExtension)) continue;
        P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, file), &text);
        hash = Prog__HashText(Prog__HashText(hash, file), text);
    }
    // The chosen language's own file, which applies again once saved.
    String language = {0};
    if (state->options.language.length) {
        P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, StrFormat(arena, "%S.lang", StrMake(state->options.language.text, state->options.language.length))), &language);
    }
    return Prog__HashText(hash, language);
}

// Settings.conf, or the defaults without it, with the custom schemes it can name read again first.
// Without a settings folder, the lines set for this run stand in for the file.
function void Prog_ReloadSettingsFile(Prog_State *state)
{
    Scratch scratch = GetScratch();
    String text = {0};
    state->settings.hash = Prog__SettingsHash(state, &text, scratch.arena);
    if (!state->configDirectory.length) text = state->settings.runText;
    Prog_LoadSchemes(state);
    Prog_ApplySettings(state, text);
    ReleaseScratch(scratch);
}

// Every setting, commented out at its default, for a first edit.
function String Prog_SettingsTemplate(Arena *arena, const Prog_State *state)
{
    StrBuilder text = {0};
    StrBuildStr(arena, &text, S("# Lantern settings, applied as soon as this file is saved.\n"
                                "# Lines are \"name = value\", switches true or false; remove the # in front of a setting to change it.\n\n"
                                "# The size of everything, beyond the display's own scale.\n# scale = 1\n\n"
                                "# A theme by its name: lantern-dark, catppuccin-frappe, catppuccin-latte, nord, gruvbox, tokyo-night, one-dark,\n"
                                "# sonora-dark or a custom one; colors set before this line are replaced.\n# theme = lantern-dark\n"
                                "# Without a theme line, the system's light mode brings theme.light, and its dark mode theme.dark.\n# theme.light = catppuccin-latte\n# theme.dark = lantern-dark\n\n"
                                "# How the lists look: the space between items from 0 to 13, the corners, every other row tinted,\n"
                                "# and how much of inactive panels shows, from 0 to 100.\n# spacing = 4\n# corners = round\n# rows.alternate = false\n# inactive.opacity = 60\n\n"
                                "# The thickness of the outlines, in pixels: 1, 1.5, 2, 2.5 or 3; the lines between areas take the nearest whole pixels.\n# borders = 1\n\n"
                                "# The pointer: select on press or release, open with one click (folders only), select by hovering,\n"
                                "# give the keyboard to the panel it moves over, underline only the pointed name in single-click mode,\n"
                                "# go up with a double click on the background, rename the selected item with a slow second click on its name, scroll past the last item, and turn the wheel around.\n"
                                "# click.onPress = true\n# click.single = false\n# click.singleFoldersOnly = false\n# hover.select = false\n# hover.focus = false\n"
                                "# hover.underline = true\n"
                                "# click.doubleToParent = false\n# click.rename = true\n# scroll.over = true\n# scroll.reverse = false\n\n"
                                "# What a letter or other character key does in the lists, without modifiers but Shift: type into the filter (filter),\n"
                                "# run its hotkey, such as J to go down (hotkey), or select the item whose name starts with what is typed (select).\n"
                                "# keys.character = filter\n\n"
                                "# What the lists show: file extensions, hidden and dot files, and the system's own files.\n"
                                "# files.extensions = true\n# files.hidden = true\n# files.system = false\n\n"
                                "# The address bar: from the first recognized folder rather than the drive, and with the visited subfolders past the shown one.\n"
                                "# paths.short = true\n# paths.trail = true\n\n"
                                "# The sidebar's drives unfolding into the folders in them, as a tree.\n# sidebar.tree = false\n\n"
                                "# The folders pinned to Explorer's Quick access, after the bookmarks (Windows).\n# places.pinned = false\n\n"
                                "# Boxes that check items in place of their icons while several are selected.\n# checkboxes = false\n\n"
                                "# Submenus that open inside their menu, under their item, rather than beside it.\n# menus.inline = false\n\n"
                                "# A row of buttons for cutting, copying, renaming and deleting at the top of the menu of selected items.\n# menus.quick = false\n\n"
                                "# The buttons that row shows, in their order; those left out are hidden.\n# menus.quick.order = cut, copy, rename, delete\n\n"
                                "# Tips under the pointer when it rests on files, folders and buttons.\n# tooltips = true\n\n"
                                "# The bar at the bottom of each panel, with the filter box, the item counts and the view; without it, the filter's box shows only while typing in it.\n# statusbar = false\n\n"
                                "# The filter box at the top of the sidebar; without it, Filter Quick Access (Alt+F) shows it while typing in it.\n# sidebar.filter = false\n\n"
                                "# The title bar's button for searching the tabs; without it, Search Tabs (Ctrl+Shift+A) still opens the list there.\n# tabs.list = false\n\n"
                                "# How tabs look: classic, the shown one joined to the toolbar, or rounded, apart from one another.\n# tabs.style = classic\n\n"
                                "# Whether emptying the Recycle Bin (the Trash) asks first.\n# trash.confirm = true\n\n"
                                "# How hard the archives Lantern writes are compressed, from 0 (stored) to 9 (smallest, slowest).\n# archive.level = 9\n\n"));
    StrBuildStr(arena, &text, S("# What a start without folders to open shows: the last session, root (This PC) or home; what a new tab shows: root, home or current.\n"
                                "# startup = session\n# newtab = root\n"
                                "# The view a new tab or split starts in: details, list, columns, icons, large or xlarge.\n"
                                "# newtab.view = details\n\n"
                                "# Whether starting Lantern, or opening a folder in it from elsewhere, brings the open window forward, the folder in a new tab, rather\n"
                                "# than opening another window.\n# instances.single = true\n\n"
                                "# Whether Go To opens in a window of its own in the middle of the screen, on Windows, rather than over Lantern's; hotkey.GoToAnywhere\n"
                                "# opens it from any program while Lantern runs.\n# goto.window = true\n\n"
                                "# Whether AI agents can see what Lantern shows and act in it, through `lantern --mcp`, which an agent starts as an MCP server.\n# mcp = false\n\n"
                                "# The notices in the window's corner: all, warnings (and errors), errors or off.\n# notices = all\n"
                                "# Whether they and the progress of copies and downloads stack at the bottom of the sidebar while it shows, not in a panel's corner.\n"
                                "# notices.sidebar = true\n\n"
                                "# Whether GitHub is asked once a day for a newer Lantern, which the main menu and a notice then offer to update to.\n# updates.check = true\n\n"
                                "# How long recently visited folders are kept: persistent, session or never; whether lists mark them and sort them first.\n"
                                "# recents.store = persistent\n# recents.highlight = false\n# recents.sort = false\n\n"
                                "# Frames wait for the display's refresh, which saves power at the cost of slight input lag.\n# vsync = true\n\n"
                                "# How the window opens (Windows): standard, as Windows has it, a see-through one clear for a moment before its blur comes; smooth, solid until then; or instant, without an animation.\n# window.opening = standard\n\n"
                                "# Thumbnails in the icon views: never, local (not on network drives) or always.\n# thumbnails = local\n\n"
                                "# Subfolder sizes, measured by walking them, and on which drives: solid-state, spinning and network.\n"
                                "# folders.size = true\n# folders.size.ssd = true\n# folders.size.hdd = false\n# folders.size.network = false\n\n"
                                "# Easing for menus and scrolling, and the fading caret.\n# animations = true\n\n"
                                "# The inspector's text size in points, 8 to 16, where it sits (auto, right or below), and whether it colors code by its language.\n"
                                "# inspector.fontSize = 10\n# inspector.layout = auto\n# inspector.highlight = true\n\n"
                                "# The font families of the UI and of the inspector's text, by name; a family the system lacks falls back to its default.\n"
                                "# font = Segoe UI\n# inspector.font = Consolas\n\n"
                                "# Colors of the default theme, as #rrggbb or #rrggbbaa.\n"));
    for (u64 i = 0; i < CArrayCount(Prog_ThemeColors); ++i) {
        R_Color c = *(const R_Color *)((const u8 *)&Prog_ThemeCustom + Prog_ThemeColors[i].offset);
        u32 r = (u32)(c.r * 255 + 0.5f), g = (u32)(c.g * 255 + 0.5f), b = (u32)(c.b * 255 + 0.5f), a = (u32)(c.a * 255 + 0.5f);
        StrBuildStr(arena, &text, a == 255 ? StrFormat(arena, "# color.%s = #%02x%02x%02x\n", Prog_ThemeColors[i].name, r, g, b)
                                           : StrFormat(arena, "# color.%s = #%02x%02x%02x%02x\n", Prog_ThemeColors[i].name, r, g, b, a));
    }
    StrBuildStr(arena, &text, S("\n# Whether the shown folder's git repository, and those the Git column lists, are fetched now and then,\n"
                                "# as far as that needs no sign-in, to count the commits to pull.\n"
                                "# git.fetch = false\n"));
    StrBuildStr(arena, &text, S("\n# What Compress Video encodes to (hevc, h264 or av1), on the graphics card when it can, and its constant quality, from 0 (best,\n"
                                "# largest) to 51; 18 to 23 keeps a video looking as it did.\n# video.codec = hevc\n# video.quality = 19\n"
                                "\n# What Convert Audio converts to (mp3-320, mp3-v0, aac-256, opus-160 or flac), and the folder beside the files it goes into,\n"
                                "# by default named after the format, as MP3.\n# audio.format = mp3-320\n# audio.folder = MP3\n"
                                "\n# Whether a web address pasted into a folder, downloaded with yt-dlp, comes down as its sound alone, as MP3.\n# download.audio = false\n"
                                "\n# Whether the address of a video in a playlist downloads the whole playlist rather than the video alone.\n# download.playlist = false\n"
                                "\n# Whether a torrent downloaded whole, every file in it, sends its .torrent file to the bin.\n# torrents.delete = false\n"
                                "\n# How loud the inspector plays audio files, from 0 to 100.\n# audio.volume = 100\n"
                                "\n# Whether a video the inspector shows plays at once, and starts with its sound off, which its speaker turns on.\n"
                                "# video.autoplay = false\n# video.muted = true\n"));
    StrBuildStr(arena, &text, StrFormat(arena, "\n# The language of Lantern's text by its name: English, a built-in one, or a custom <name>.lang file in this folder.\n"
                                               "# Unset, the system's language when Lantern has it built in, and English otherwise.\n# language = %S\n", Prog_SystemLanguage()));
    StrBuildStr(arena, &text, S("\n# The transparent theme (the \"Transparency\" command), in the scheme's colors. glass.window and glass.popup give tints of\n"
                                "# their own, as #rrggbbaa whose last pair is the opacity: glass.window for what is behind the window, glass.popup for the blur\n"
                                "# under menus, the palette and the other floating boxes, in every theme. glass.opacity is the window tint's opacity alone in\n"
                                "# percent, where there is no backdrop to choose, glass.popupOpacity the popups', and glass.blur is how far that blur reaches, as\n"
                                "# a gaussian's standard deviation in pixels, 0 for none and opaque popups.\n"
                                "# glass.backdrop is what Windows draws behind the window: acrylic (its blur), mica, tabbed or none.\n"
                                "# transparent = true\n# glass.opacity = 80\n# glass.popupOpacity = 60\n# glass.blur = 8\n# glass.backdrop = acrylic\n"));
    StrBuildStr(arena, &text, S("\n# Hotkeys, several separated by commas, and \"G G\" for G pressed twice; \"none\" removes a command's.\n"));
    Prog_State defaults = {0};
    (void)state;
    for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
        if (!Prog_Commands[k].label.length) continue;
        StrBuildStr(arena, &text, StrFormat(arena, "# hotkey.%S = %S\n", Prog_Commands[k].name, Prog_HotkeysSetting(arena, &defaults, (Prog_CommandKind)k)));
    }
    return text.buffer;
}

// Whether `option` sets anything on this system: the backdrop, how the window opens, VSync and system files are Windows' alone.
function b32 Prog_OptionApplies(Prog_State *state, Prog_Option option)
{
    if (option == Prog_Option_Backdrop || option == Prog_Option_WindowOpening) return PlatformHasBackdrops();
    if (option == Prog_Option_GoToWindow) return PlatformHasPanel();
    if (option == Prog_Option_VSync) return PlatformHasVSync();
    if (option == Prog_Option_ShowSystemFiles) return P_HasSystemFiles();
    if (option == Prog_Option_PinnedPlaces) return P_HasPinnedFolders();
    if (option == Prog_Option_LongPaths) return P_HasPathLimit();
    // Torrents download with Aria2 Next.
    if (option == Prog_Option_DeleteFinishedTorrents) {
        Prog_LookUpPrograms(state);
        return state->programs.aria2Next;
    }
    return true;
}

// Each frame: saved settings apply at once.
function b32 Prog_SettingsTick(Prog_State *state)
{
    // The index is written into the same folder while a walk goes on, so only a change to the settings or the schemes applies them again.
    if (!P_DirectoryWatchTakeChanged(&state->settings.watch)) return false;
    // A language file made or taken away there changes the Language choices.
    Prog_ListLanguages(state);
    Scratch scratch = GetScratch();
    String text = {0};
    b32 result = Prog__SettingsHash(state, &text, scratch.arena) != state->settings.hash;
    if (result) Prog_ReloadSettingsFile(state);
    ReleaseScratch(scratch);
    return result;
}

// The dropdowns of the Settings screen go with it.
function void Prog_SettingsSettle(Prog_State *state) { if (!state->settings.open) Prog_CloseDropdowns(state); }

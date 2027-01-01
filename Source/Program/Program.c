// The interface's font, Inter, under the SIL Open Font License (Lib/Inter/LICENSE).
global const u8 Prog__InterFont[] = {
#embed "../Lib/Inter/Inter-Regular.ttf"
};

// Where a family's glyphs come from: Inter from the copy Lantern carries, falling back as the system's sans-serif font does, and any other
// family from the system.
function PlatformFontSource Prog_FontSource(String family)
{
    return StrIsEqual(family, Prog_DefaultFont) ? (PlatformFontSource){ .family = Prog_FallbackFont, .data = Prog__InterFont, .size = sizeof(Prog__InterFont) } : (PlatformFontSource){ .family = family };
}

#define Prog_Rgb(r, g, b) { (r) / 255.0f, (g) / 255.0f, (b) / 255.0f, 1 }

// The built-in schemes' colors, popular themes' palettes and Lantern's own dark one, in Prog_OptionSchemes' order, each by Prog_Option_ColorClear's
// order of the groups.
global const u32 Prog_SchemeColors[Prog_BuiltInSchemes][Prog_ColorGroupCount] = {
    { 0x191919, 0x1F1F1F, 0x191919, 0x1F1F1F, 0x383C3D, 0x191919, 0x383838, 0x1F1F1F, 0x1C1C1C, 0x1C1C1C, 0x9A9A9A, 0xDDDEE0, 0x6B7078, 0x999999, 0xDDDEE0, 0xDDDEE0, 0xFF6358, 0x0079A6, 0x505050, 0x00ADEE, 0x00AAFF, 0x595959, 0x595959, 0x595959, 0xDDDEE0, 0xDDDEE0, 0xA4A5A6, 0x757C80, 0xA5AEB3, 0x464A4D, 0x00B9FF, 0x00AAFF, 0x44B8E3, 0xC678DD, 0x98C379, 0xD19A66, 0x61AFEF },
    { 0x232634, 0x232634, 0x303446, 0x292C3C, 0x414559, 0x303446, 0x414559, 0x414559, 0x232634, 0x34384A, 0x949CBB, 0xC6D0F5, 0x838BA7, 0xA5ADCE, 0xC6D0F5, 0xC6D0F5, 0xE78284, 0x8CAAEE, 0x475270, 0x8CAAEE, 0x99D1DB, 0x595959, 0x595959, 0x595959, 0xC6D0F5, 0xC6D0F5, 0xA1A9C9, 0x737994, 0x949CBB, 0x626880, 0x99D1DB, 0x99D1DB, 0x7AA2AE, 0xCA9EE6, 0xA6D189, 0xEF9F76, 0x8CAAEE },
    { 0xDCE0E8, 0xDCE0E8, 0xEFF1F5, 0xE6E9EF, 0xCCD0DA, 0xEFF1F5, 0xCCD0DA, 0xCCD0DA, 0xDCE0E8, 0xE7EAEF, 0x7C7F93, 0x4C4F69, 0x8C8FA1, 0x6C6F85, 0x4C4F69, 0x4C4F69, 0xD20F39, 0x1E66F5, 0xC1D2F5, 0x1E66F5, 0x04A5E5, 0x808080, 0x666666, 0x666666, 0x4C4F69, 0x4C4F69, 0x75788C, 0x9CA0B0, 0x7C7F93, 0xACB0BE, 0x04A5E5, 0x04A5E5, 0x4BBCEA, 0x8839EF, 0x40A02B, 0xFE640B, 0x1E66F5 },
    { 0x242933, 0x242933, 0x2E3440, 0x292E39, 0x3B4252, 0x2E3440, 0x3B4252, 0x3B4252, 0x242933, 0x313744, 0x8A93A5, 0xD8DEE9, 0x616E88, 0xB8C0CE, 0xD8DEE9, 0xD8DEE9, 0xBF616A, 0x81A1C1, 0x434F60, 0x81A1C1, 0x88C0D0, 0x595959, 0x595959, 0x595959, 0xD8DEE9, 0xD8DEE9, 0xAEB4BF, 0x4C566A, 0x8A93A5, 0x4C566A, 0x88C0D0, 0x88C0D0, 0x6D96A5, 0x81A1C1, 0xA3BE8C, 0xB48EAD, 0x88C0D0 },
    { 0x1D2021, 0x1D2021, 0x282828, 0x222424, 0x3C3836, 0x282828, 0x3C3836, 0x3C3836, 0x1D2021, 0x2C2C2B, 0xA89984, 0xEBDBB2, 0x928374, 0xBDAE93, 0xEBDBB2, 0xEBDBB2, 0xFB4934, 0x83A598, 0x3F4744, 0x83A598, 0xFABD2F, 0x595959, 0x595959, 0x595959, 0xEBDBB2, 0xEBDBB2, 0xBAAE90, 0x7C6F64, 0xA89984, 0x665C54, 0xFABD2F, 0xFABD2F, 0xBB902D, 0xFB4934, 0xB8BB26, 0xD3869B, 0xFABD2F },
    { 0x13141C, 0x16161E, 0x1A1B26, 0x16161E, 0x292E42, 0x1A1B26, 0x292E42, 0x292E42, 0x13141C, 0x1D1F2C, 0x8F96BC, 0xC0CAF5, 0x737AA2, 0xA9B1D6, 0xC0CAF5, 0xC0CAF5, 0xF7768E, 0x7AA2F7, 0x323D5A, 0x7AA2F7, 0x7DCFFF, 0x595959, 0x595959, 0x595959, 0xC0CAF5, 0xC0CAF5, 0x979EC1, 0x545C7E, 0x8F96BC, 0x414868, 0x7DCFFF, 0x7DCFFF, 0x5F99BE, 0xBB9AF7, 0x9ECE6A, 0xFF9E64, 0x7AA2F7 },
    { 0x1E2227, 0x21252B, 0x282C34, 0x21252B, 0x31353F, 0x282C34, 0x31353F, 0x31353F, 0x1E2227, 0x2A2E36, 0x9DA5B4, 0xD7DAE0, 0x7F848E, 0xABB2BF, 0xD7DAE0, 0xD7DAE0, 0xE06C75, 0x61AFEF, 0x364D63, 0x61AFEF, 0x56B6C2, 0x595959, 0x595959, 0x595959, 0xD7DAE0, 0xD7DAE0, 0xABAFB5, 0x5C6370, 0x9DA5B4, 0x4B5263, 0x56B6C2, 0x56B6C2, 0x488D97, 0xC678DD, 0x98C379, 0xD19A66, 0x61AFEF },
    // Sonora's Dark theme: its chrome, its page's sheet and the sheet's edge, its see-through colors laid over the page, and its rows lit gray
    // as its sidebar's are rather than blue.
    { 0x070707, 0x070707, 0x0B0B0B, 0x141414, 0x262626, 0x171717, 0x181818, 0x272727, 0x1E1E1E, 0x0F0F0F, 0x919191, 0xFAFAFA, 0x919191, 0x8A8A8A, 0xFAFAFA, 0xFAFAFA, 0x7F1D1D, 0xF5F5F5, 0x262626, 0xA3A3A3, 0x60A5FA, 0x707070, 0x8C8C8C, 0x5E5E5E, 0xFAFAFA, 0xFAFAFA, 0xA3A3A3, 0x505050, 0x3A3A3A, 0x262626, 0x60A5FA, 0x93C5FD, 0x3B82F6, 0xC678DD, 0x98C379, 0xD19A66, 0x61AFEF },
};

function R_Color Prog__HexColor(u32 hex) { return (R_Color){ (f32)((hex >> 16) & 255) / 255.0f, (f32)((hex >> 8) & 255) / 255.0f, (f32)(hex & 255) / 255.0f, 1 }; }

// `from` moved toward `to` by `amount`, from 0 to 1, to the nearest byte.
function u32 Prog__ShiftHex(u32 from, u32 to, f32 amount)
{
    u32 result = 0;
    for (u32 shift = 0; shift < 24; shift += 8) {
        f32 a = (f32)((from >> shift) & 255), b = (f32)((to >> shift) & 255);
        result |= (u32)floorf(UI__Clamp(a + (b - a) * amount, 0, 255) + 0.5f) << shift;
    }
    return result;
}

// Each channel of `hex` raised by `levels`, up to 255.
function u32 Prog__RaiseHex(u32 hex, u32 levels)
{
    u32 result = 0;
    for (u32 shift = 0; shift < 24; shift += 8) result |= Min(((hex >> shift) & 255) + levels, 255u) << shift;
    return result;
}

// The theme a scheme's colors make: the popups have the surface's, the focus outline the selection's, and the disabled icons the
// icons' faded into the background by the disabled amount; the sections' titles show 8 levels brighter than their color, as measured in
// three schemes, within a level.
function Prog_Theme Prog__ThemeFromScheme(const u32 *groups)
{
#define Prog__Group(name) groups[Prog_Option_Color##name - Prog_Option_ColorClear]
#define Prog__GroupColor(name) Prog__HexColor(Prog__Group(name))
    Prog_Theme theme = {
        .window = Prog__GroupColor(Clear), .background = Prog__GroupColor(Background), .inner = Prog__GroupColor(Inner), .caption = Prog__GroupColor(Caption),
        .menu = Prog__GroupColor(Surface), .panel = Prog__GroupColor(Surface), .alternateRow = Prog__GroupColor(AlternatingRow), .separator = Prog__GroupColor(Separator),
        .hover = Prog__GroupColor(Hover), .selection = Prog__GroupColor(Selection), .focus = Prog__GroupColor(Selection), .tabBorder = Prog__GroupColor(Border),
        .text = Prog__GroupColor(Text), .textDim = Prog__GroupColor(Secondary), .textHeading = Prog__HexColor(Prog__RaiseHex(Prog__Group(Group), 8)),
        .textMatch = Prog__GroupColor(Match), .marquee = Prog__GroupColor(RectSelection), .accent = Prog__GroupColor(Progress), .track = Prog__GroupColor(Foreground),
        .outline = Prog__GroupColor(Outline), .danger = Prog__GroupColor(Warning), .icon = Prog__GroupColor(IconTint),
        .iconDisabled = Prog__HexColor(Prog__ShiftHex(Prog__Group(Background), Prog__Group(IconTint), (f32)(Prog__Group(Disabled) & 255) / 255.0f)),
        .file = Prog__GroupColor(File), .folder = Prog__GroupColor(Folder), .contentHover = Prog__GroupColor(ContentHover), .contentSelection = Prog__GroupColor(ContentSelection),
        .contentDisabledSelection = Prog__GroupColor(ContentDisabledSelection), .outlineHover = Prog__GroupColor(OutlineHover), .outlineSelection = Prog__GroupColor(OutlineSelection),
        .outlineDisabledSelection = Prog__GroupColor(OutlineDisabledSelection), .matchHover = Prog__GroupColor(MatchHover), .matchSelection = Prog__GroupColor(MatchSelection),
        .matchDisabledSelection = Prog__GroupColor(MatchDisabledSelection), .hoverAmount = Prog__GroupColor(Hover), .hiddenAmount = Prog__GroupColor(Hidden),
        .disabledAmount = Prog__GroupColor(Disabled), .codeKeyword = Prog__GroupColor(CodeKeyword), .codeString = Prog__GroupColor(CodeString),
        .codeNumber = Prog__GroupColor(CodeNumber), .codeHeading = Prog__GroupColor(CodeHeading),
    };
#undef Prog__GroupColor
#undef Prog__Group
    return theme;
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

// The hex digits of `text`, "#rrggbb" or "#rrggbbaa".
function b32 Prog__ParseColor(String text, R_Color *color)
{
    if (!text.length || text.value[0] != '#' || (text.length != 7 && text.length != 9)) return false;
    u32 channels[4] = { 0, 0, 0, 255 };
    for (u64 i = 1; i < text.length; ++i) {
        u32 digit = (u32)Prog__Hex(text.value[i]);
        if (digit > 15) return false;
        channels[(i - 1) / 2] = (i - 1) % 2 ? channels[(i - 1) / 2] + digit : digit * 16;
    }
    *color = (R_Color){ (f32)channels[0] / 255.0f, (f32)channels[1] / 255.0f, (f32)channels[2] / 255.0f, (f32)channels[3] / 255.0f };
    return true;
}

// The built-in schemes, before the custom ones, by their names in the settings and as the choices show them.
// The first is the default, and Prog_LightScheme the light one that "light" names.
global const String Prog_OptionSchemes[] = { SInit(Prog_DefaultScheme), SInit("catppuccin-frappe"), SInit("catppuccin-latte"), SInit("nord"), SInit("gruvbox"), SInit("tokyo-night"),
                                             SInit("one-dark"), SInit("sonora-dark") };
global const char *const Prog_OptionSchemeLabels[] = { NoTrF("Lantern Dark"), NoTrF("Catppuccin Frappé"), NoTrF("Catppuccin Latte"), NoTrF("Nord"), NoTrF("Gruvbox"),
                                                        NoTrF("Tokyo Night"), NoTrF("One Dark"), NoTrF("Sonora Dark") };
static_assert(Prog_LightScheme < Prog_BuiltInSchemes, "the light scheme built in");
static_assert(CArrayCount(Prog_OptionSchemeLabels) == Prog_BuiltInSchemes, "the built-in schemes labeled");
static_assert(CArrayCount(Prog_OptionSchemes) == Prog_BuiltInSchemes, "the built-in schemes counted");
static_assert(Prog_Option_ColorCodeHeading - Prog_Option_ColorClear + 1 == Prog_ColorGroupCount, "the color groups counted");

// The groups' names in a custom scheme's lines.
global const char *const Prog_ColorGroupNames[Prog_ColorGroupCount] = {
    "Clear", "Caption", "Background", "Surface", "Foreground", "Inner", "Border", "Outline", "Separator", "AlternatingRow", "IconTint", "Text", "Secondary", "Group",
    "File", "Folder", "Warning", "Progress", "Selection", "RectSelection", "Match", "Hidden", "Hover", "Disabled", "ContentHover", "ContentSelection",
    "ContentDisabledSelection", "OutlineHover", "OutlineSelection", "OutlineDisabledSelection", "MatchHover", "MatchSelection", "MatchDisabledSelection",
    "CodeKeyword", "CodeString", "CodeNumber", "CodeHeading",
};

// Gives `groups` the colors of the built-in scheme named `name`, or the default scheme's for an unknown one; "light" is the light one. Returns its place among the built-in schemes and UINT32_MAX for an unknown name.
function u32 Prog__BuiltInScheme(String name, u32 *groups)
{
    MemCopy(groups, Prog_SchemeColors[0], sizeof(Prog_SchemeColors[0]));
    if (Prog__EqualFolded(name, S("light"))) name = Prog_OptionSchemes[Prog_LightScheme];
    for (u32 i = 0; i < CArrayCount(Prog_OptionSchemes); ++i) {
        if (!Prog__EqualFolded(name, Prog_OptionSchemes[i])) continue;
        MemCopy(groups, Prog_SchemeColors[i], sizeof(Prog_SchemeColors[i]));
        return i;
    }
    return UINT32_MAX;
}

// Gives `groups` the colors a custom scheme's lines `text` set, "Group = #rrggbb" each, leaving the others as they are.
function void Prog__ReadSchemeText(String text, u32 *groups)
{
    for (u64 at = 0; at < text.length;) {
        u64 end = at + StrIndexChar(StrFrom(text, at), '\n', SSF_CountOnFail).value;
        String line = StrFromTo(text, at, (i64)end);
        at = end + 1;
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!equals.exists) continue;
        String field = StrFromTo(line, 0, (i64)equals.value), value = StrFrom(line, equals.value + 1);
        while (field.length && field.value[field.length - 1] == ' ') --field.length;
        while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
        R_Color color;
        for (u32 g = 0; g < Prog_ColorGroupCount; ++g) {
            if (!StrIsEqual(field, StrFromCStr(Prog_ColorGroupNames[g])) || !Prog__ParseColor(value, &color)) continue;
            groups[g] = (u32)(color.r * 255 + 0.5f) << 16 | (u32)(color.g * 255 + 0.5f) << 8 | (u32)(color.b * 255 + 0.5f);
        }
    }
}

// Gives `groups` the colors of the scheme named `name`: a built-in one, or a custom one's over the default scheme's.
// Returns its place among the built-in schemes and then the custom ones, 0 for an unknown name.
function u8 Prog__UseScheme(const Prog_State *state, String name, u32 *groups)
{
    u32 builtIn = Prog__BuiltInScheme(name, groups);
    if (builtIn != UINT32_MAX) return (u8)builtIn;
    for (u64 i = 0; i < state->schemeNames.header.count; ++i) {
        if (!Prog__EqualFolded(state->schemeNames.v[i], name)) continue;
        // A light scheme from before the code colors takes the light built-in scheme's, as the default dark one's are too pale on it.
        String text = state->schemeTexts.v[i];
        Prog__ReadSchemeText(text, groups);
        R_Color under = Prog__HexColor(groups[Prog_Option_ColorBackground - Prog_Option_ColorClear]);
        if (!StrIndexStr(text, S("Code"), SSF_None).exists && under.r + under.g + under.b > 1.5f) {
            u32 first = Prog_Option_ColorCodeKeyword - Prog_Option_ColorClear;
            MemCopy(groups + first, Prog_SchemeColors[Prog_LightScheme] + first, (Prog_ColorGroupCount - first) * sizeof(u32));
        }
        return (u8)(CArrayCount(Prog_OptionSchemes) + i);
    }
    return 0;
}

// The colors `groups` as a custom scheme's lines.
function String Prog_SchemeText(Arena *arena, const u32 *groups)
{
    StrBuilder text = {0};
    for (u32 g = 0; g < Prog_ColorGroupCount; ++g) StrBuildStr(arena, &text, StrFormat(arena, "%s = #%06X\n", Prog_ColorGroupNames[g], groups[g]));
    return text.buffer;
}

// What Windows draws behind a see-through window, by its names in the settings, in PlatformBackdrop's order.
global const String Prog_OptionBackdrops[PlatformBackdrop_Count] = { SInit("acrylic"), SInit("mica"), SInit("tabbed"), SInit("none") };
global const String Prog_OptionOpenings[Prog_WindowOpening_Count] = { SInit("standard"), SInit("smooth"), SInit("instant") };

// A switch setting's words: on, true or 1, and off, false or 0.
function b32 Prog__SettingOn(String value) { return Prog__EqualFolded(value, S("on")) || Prog__EqualFolded(value, S("true")) || StrIsEqual(value, S("1")); }
function b32 Prog__SettingOff(String value) { return Prog__EqualFolded(value, S("off")) || Prog__EqualFolded(value, S("false")) || StrIsEqual(value, S("0")); }

// The window's look as the settings in `configDirectory` choose it, read before anything else is, so that the window opens so rather than
// turning so with the first frame: see-through over its backdrop, or in its color.
// That color is the scheme's, the system's light one where the settings follow the system, a color.window of their own, or glass.window's
// while the window is see-through.
function void Prog_StartupWindow(String configDirectory, PlatformWindowDesc *desc)
{
    Scratch scratch = GetScratch();
    String text = {0}, theme = {0}, light = {0}, dark = {0};
    b32 system = true, transparent = true, own = false, glassOwn = false;
    u8 backdrop = PlatformBackdrop_Acrylic, opening = Prog_WindowOpening_Standard;
    R_Color glass = {0}, window = {0}, color;
    if (configDirectory.length) P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, S("Settings.conf")), &text);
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
        // A theme line replaces the colors set before it; an empty one leaves the theme to the system.
        if (StrIsEqual(name, S("theme")) && value.length) theme = value, own = false, system = false;
        else if (StrIsEqual(name, S("theme.light"))) light = value;
        else if (StrIsEqual(name, S("theme.dark"))) dark = value;
        else if (StrIsEqual(name, S("transparent"))) transparent = Prog__SettingOn(value);
        else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionOpenings[i])) opening = (u8)i;
        }
        else if (StrIsEqual(name, S("glass.window")) && Prog__ParseColor(value, &color)) glass = color, glassOwn = true;
        else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionBackdrops[i])) backdrop = (u8)i;
        }
        else if (StrIsEqual(name, S("color.window")) && Prog__ParseColor(value, &color)) window = color, own = true;
    }
    b32 lightMode = system && !P_PrefersDarkColors();
    String scheme = lightMode ? (light.length ? light : S("light")) : system ? dark : theme;
    u32 groups[Prog_ColorGroupCount];
    if (Prog__BuiltInScheme(scheme, groups) == UINT32_MAX && scheme.length) {
        // A custom one's file, by its name in either case.
        P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, configDirectory, NULL);
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            String file = listing.files.v[i].name, colors = {0};
            if (file.length != scheme.length + Prog_SchemeExtension.length || !Prog__EqualFolded(file, StrFormat(scratch.arena, "%S%S", scheme, Prog_SchemeExtension))) continue;
            if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, file), &colors)) Prog__ReadSchemeText(colors, groups);
            break;
        }
    }
    u32 result = groups[Prog_Option_ColorClear - Prog_Option_ColorClear];
    b32 tinted = transparent && glassOwn;
    R_Color chosen = tinted ? glass : own && !lightMode ? window : (R_Color){0};
    if (tinted || (own && !lightMode)) result = (u32)(chosen.r * 255 + 0.5f) << 16 | (u32)(chosen.g * 255 + 0.5f) << 8 | (u32)(chosen.b * 255 + 0.5f);
    desc->background = result;
    desc->transparent = transparent;
    desc->backdrop = backdrop;
    desc->solid = opening == Prog_WindowOpening_Smooth;
    desc->atOnce = opening == Prog_WindowOpening_Instant;
    ReleaseScratch(scratch);
}

// How much of its glass a see-through window shows at `now`, 0 to 1. While the system eases it in, it draws no blur behind it, so that the window
// would be clear; it is as good as opaque instead until `backdropAt`, and turns to glass over a fifth of a second from then.
function f32 Prog_OpeningGlass(u64 backdropAt, u64 now, b32 animate)
{
    if (now < backdropAt) return 0;
    f32 t = backdropAt && animate ? MinF32((f32)(now - backdropAt) / 200000.0f, 1) : 1;
    return t * t * (3 - 2 * t);
}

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

function void Prog_ApplySettings(Prog_State *state, String text)
{
    Prog_ThemeUser = Prog_ThemeCustom;
    b8 colorGiven[CArrayCount(Prog_ThemeColors)] = {0};
    MemCopy(state->schemeGroups, Prog_SchemeColors[0], sizeof(state->schemeGroups));
    state->scheme = 0;
    state->lightScheme = Prog_LightScheme;
    state->schemeName.length = state->lightSchemeName.length = state->darkSchemeName.length = 0;
    Prog_GlassWindow = (R_Color){ 0, 0, 0, Prog_DefaultGlassOpacity };
    Prog_GlassPopup = (R_Color){ 0, 0, 0, Prog_DefaultPopupOpacity };
    Prog_GlassWindowOwn = Prog_GlassPopupOwn = false;
    Prog_GlassBlur = Prog_DefaultGlassBlur;
    state->glassBackdrop = PlatformBackdrop_Acrylic;
    state->uiScale = 1;
    state->animationsOff = false;
    state->transparent = true;
    state->scheme = 0;
    state->systemScheme = true;
    state->spacingShift = 0;
    state->borderSize = 0;
    state->squareCorners = false;
    state->alternatingRows = false;
    state->inactiveShift = 0;
    state->actOnRelease = state->singleClick = state->singleClickFoldersOnly = state->hoverToSelect = false;
    state->clickToFocus = true;
    state->underlineAlways = state->doubleClickToParent = state->noClickRename = state->noOverscroll = state->reverseScroll = false;
    state->characterKeys = Prog_CharacterKeys_TypeInFilter;
    state->hideExtensions = state->showSystem = false;
    state->fullPaths = state->noTrail = state->sidebarTree = false;
    state->thumbnailMode = Prog_Thumbnails_LocalDisk;
    for (u32 i = 0; i < Prog_QuickAction_Count; ++i) state->quickOrder[i] = (u8)i;
    state->quickCount = Prog_QuickAction_Count;
    b32 pinnedBefore = state->pinnedPlaces;
    state->pinnedPlaces = false;
    state->showCheckboxes = state->noTrashConfirm = state->menuInline = state->menuQuickActions = state->noTooltips = state->separateInstances = state->gitFetch = state->mcp = state->showStatusBar = state->showSidebarFilter = state->showTabList = state->gotoInside = false;
    state->startup = Prog_Startup_LastSession;
    state->newTab = Prog_NewTab_Root;
    state->newTabView = Prog_NewTabView_Details;
    state->storeRecents = Prog_StoreRecents_Persistent;
    state->tabStyle = Prog_TabStyle_Classic;
    state->archiveLevel = 9;
    state->videoCodec = 0;
    state->videoQuality = 19;
    state->audioFormat = 0;
    state->audioFolderLength = 0;
    state->downloadAudio = state->downloadPlaylist = state->deleteFinishedTorrents = false;
    state->videoAutoplay = state->videoSound = false;
    state->audioVolume = 100;
    state->noticeLevel = Prog_NoticeKind_Info;
    state->noticesInSidebar = true;
    state->checkUpdates = Prog_HasRepository;
    state->showRecents = state->sortRecents = state->noVSync = state->noHighlight = false;
    state->windowOpening = Prog_WindowOpening_Standard;
    state->font.length = state->inspectorFont.length = 0;
    String system = Prog_SystemLanguage();
    state->language.length = (u32)system.length;
    MemCopy(state->language.text, system.value, system.length);
    state->noFolderSizes = state->noFolderSizesSolidState = state->folderSizesSpinning = state->folderSizesNetwork = false;
    b32 showHidden = true;
    u32 inspectorFontSize = Prog_InspectorFontSize;
    u8 inspectorLayout = Prog_InspectorLayout_Auto;
    state->userHotkeyCount = 0;
    MemZero(state->hotkeyOverridden, sizeof(state->hotkeyOverridden));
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
            if (number >= 0.5f && number <= 3) state->uiScale = number;
        } else if (StrIsEqual(name, S("glass.window")) && Prog__ParseColor(value, &color)) {
            Prog_GlassWindow = color;
            Prog_GlassWindowOwn = true;
        } else if (StrIsEqual(name, S("glass.popup")) && Prog__ParseColor(value, &color)) {
            Prog_GlassPopup = color;
            Prog_GlassPopupOwn = true;
        } else if (StrIsEqual(name, S("glass.opacity"))) {
            if (number >= 0 && number <= 100) Prog_GlassWindow.a = number / 100.0f;
        } else if (StrIsEqual(name, S("glass.popupOpacity"))) {
            if (number >= 0 && number <= 100) Prog_GlassPopup.a = number / 100.0f;
        } else if (StrIsEqual(name, S("glass.blur"))) {
            if (number >= 0 && number <= 100) Prog_GlassBlur = number;
        } else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionBackdrops[i])) state->glassBackdrop = (u8)i;
        } else if (StrIsEqual(name, S("theme")) && value.length) {
            // Colors given before the theme line are replaced with the rest; an empty one leaves the theme to the system.
            state->scheme = Prog__UseScheme(state, value, state->schemeGroups);
            Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
            state->schemeName.length = (u32)Min(value.length, (u64)sizeof(state->schemeName.text));
            MemCopy(state->schemeName.text, value.value, state->schemeName.length);
            // One chosen is kept, whatever the system's mode.
            state->systemScheme = false;
        } else if (StrIsEqual(name, S("theme.light"))) {
            u32 unused[Prog_ColorGroupCount];
            state->lightScheme = Prog__UseScheme(state, value, unused);
            state->lightSchemeName.length = (u32)Min(value.length, (u64)sizeof(state->lightSchemeName.text));
            MemCopy(state->lightSchemeName.text, value.value, state->lightSchemeName.length);
        } else if (StrIsEqual(name, S("theme.dark"))) {
            state->darkSchemeName.length = (u32)Min(value.length, (u64)sizeof(state->darkSchemeName.text));
            MemCopy(state->darkSchemeName.text, value.value, state->darkSchemeName.length);
        } else if (StrIsEqual(name, S("borders"))) {
            // In half pixels from 1 to 3; anything else is 1.
            f32 halves = floorf(number * 2 + 0.5f);
            state->borderSize = halves >= 2 && halves <= 6 ? (u8)(halves - 2) : 0;
        } else if (StrIsEqual(name, S("spacing"))) {
            if (number >= 0 && number <= 13) state->spacingShift = (i32)number - 4;
        } else if (StrIsEqual(name, S("corners"))) {
            state->squareCorners = Prog__EqualFolded(value, S("square"));
        } else if (StrIsEqual(name, S("rows.alternate"))) {
            state->alternatingRows = Prog__EqualFolded(value, S("on")) || Prog__EqualFolded(value, S("true")) || StrIsEqual(value, S("1"));
        } else if (StrIsEqual(name, S("files.extensions"))) {
            state->hideExtensions = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("files.hidden"))) {
            showHidden = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("paths.short"))) {
            state->fullPaths = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("paths.trail"))) {
            state->noTrail = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("places.pinned"))) {
            b32 on = Prog__SettingOn(value);
            // Read again at once when turned on.
            if (on && !pinnedBefore) state->pinnedTime = 0;
            state->pinnedPlaces = on;
        } else if (StrIsEqual(name, S("sidebar.tree"))) {
            state->sidebarTree = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("menus.inline"))) {
            state->menuInline = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("menus.quick"))) {
            state->menuQuickActions = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("menus.quick.order"))) {
            // The names of the buttons shown, in their order, comma separated; those left out are hidden.
            state->quickCount = 0;
            for (u64 at = 0; at <= value.length;) {
                Index comma = StrIndexChar(StrFrom(value, at), ',', SSF_CountOnFail);
                String part = StrFromTo(value, at, (i64)(at + comma.value));
                while (part.length && part.value[0] == ' ') part = StrFrom(part, 1);
                while (part.length && part.value[part.length - 1] == ' ') --part.length;
                at += comma.value + 1;
                for (u32 a = 0; a < Prog_QuickAction_Count; ++a) {
                    b32 taken = false;
                    for (u32 k = 0; k < state->quickCount; ++k) taken |= state->quickOrder[k] == a;
                    if (!taken && Prog__EqualFolded(part, Prog_QuickActionNames[a])) state->quickOrder[state->quickCount++] = (u8)a;
                }
            }
        } else if (StrIsEqual(name, S("tabs.style"))) {
            for (u32 i = 0; i < Prog_TabStyle_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionTabStyles[i])) state->tabStyle = (u8)i;
        } else if (StrIsEqual(name, S("tabs.list"))) {
            state->showTabList = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("sidebar.filter"))) {
            state->showSidebarFilter = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("statusbar"))) {
            state->showStatusBar = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("tooltips"))) {
            state->noTooltips = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("startup"))) {
            // Any other value names a saved layout.
            state->startupLayoutLength = 0;
            b32 known = false;
            for (u32 i = 0; i < Prog_Startup_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionStartups[i])) state->startup = (u8)i, known = true;
            if (!known && value.length <= sizeof(state->startupLayout)) {
                MemCopy(state->startupLayout, value.value, value.length);
                state->startupLayoutLength = (u32)value.length;
            }
        } else if (StrIsEqual(name, S("newtab"))) {
            for (u32 i = 0; i < Prog_NewTab_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionNewTabs[i])) state->newTab = (u8)i;
        } else if (StrIsEqual(name, S("newtab.view"))) {
            for (u32 i = 0; i < Prog_NewTabView_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionNewTabViews[i])) state->newTabView = (u8)i;
        } else if (StrIsEqual(name, S("language"))) {
            state->language.length = (u32)Min(value.length, (u64)sizeof(state->language.text));
            MemCopy(state->language.text, value.value, state->language.length);
        } else if (StrIsEqual(name, S("archive.level"))) {
            if (number >= 0 && number <= 9) state->archiveLevel = (u8)number;
        } else if (StrIsEqual(name, S("video.codec"))) {
            for (u32 i = 0; i < CArrayCount(Prog_OptionVideoCodecs); ++i) if (Prog__EqualFolded(value, Prog_OptionVideoCodecs[i])) state->videoCodec = (u8)i;
        } else if (StrIsEqual(name, S("audio.format"))) {
            for (u32 i = 0; i < CArrayCount(Prog_AudioFormats); ++i) if (Prog__EqualFolded(value, Prog_AudioFormats[i])) state->audioFormat = (u8)i;
        } else if (StrIsEqual(name, S("audio.folder"))) {
            state->audioFolderLength = (u32)Min(value.length, (u64)sizeof(state->audioFolder));
            MemCopy(state->audioFolder, value.value, state->audioFolderLength);
        } else if (StrIsEqual(name, S("download.audio"))) {
            state->downloadAudio = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("video.autoplay"))) {
            state->videoAutoplay = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("video.muted"))) {
            state->videoSound = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("download.playlist"))) {
            state->downloadPlaylist = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("torrents.delete"))) {
            state->deleteFinishedTorrents = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("audio.volume"))) {
            if (number >= 0 && number <= 100) state->audioVolume = (u8)number;
        } else if (StrIsEqual(name, S("video.quality"))) {
            if (number >= 0 && number <= 51) state->videoQuality = (u8)number;
        } else if (StrIsEqual(name, S("notices"))) {
            for (u32 i = 0; i <= Prog_NoticeKind_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionNotices[i])) state->noticeLevel = (u8)i;
        } else if (StrIsEqual(name, S("notices.sidebar"))) {
            state->noticesInSidebar = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("updates.check"))) {
            state->checkUpdates = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("recents.store"))) {
            for (u32 i = 0; i < Prog_StoreRecents_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionStoreRecents[i])) state->storeRecents = (u8)i;
        } else if (StrIsEqual(name, S("recents.highlight"))) {
            state->showRecents = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("recents.sort"))) {
            state->sortRecents = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("font")) || StrIsEqual(name, S("inspector.font"))) {
            Prog_FontName *font = StrIsEqual(name, S("font")) ? &state->font : &state->inspectorFont;
            font->length = (u32)Min(value.length, (u64)sizeof(font->text));
            MemCopy(font->text, value.value, font->length);
        } else if (StrIsEqual(name, S("vsync"))) {
            state->noVSync = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionOpenings[i])) state->windowOpening = (u8)i;
        } else if (StrIsEqual(name, S("inspector.highlight"))) {
            state->noHighlight = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("checkboxes"))) {
            state->showCheckboxes = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("git.fetch"))) {
            state->gitFetch = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("trash.confirm"))) {
            state->noTrashConfirm = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("instances.single"))) {
            state->separateInstances = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("goto.window"))) {
            state->gotoInside = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("mcp"))) {
            state->mcp = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("thumbnails"))) {
            if (Prog__EqualFolded(value, S("never"))) state->thumbnailMode = Prog_Thumbnails_Never;
            if (Prog__EqualFolded(value, S("always"))) state->thumbnailMode = Prog_Thumbnails_Always;
        } else if (StrIsEqual(name, S("folders.size"))) {
            state->noFolderSizes = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("folders.size.ssd"))) {
            state->noFolderSizesSolidState = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("folders.size.hdd"))) {
            state->folderSizesSpinning = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("folders.size.network"))) {
            state->folderSizesNetwork = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("files.system"))) {
            state->showSystem = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("click.onPress"))) {
            state->actOnRelease = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("click.single"))) {
            state->singleClick = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("click.singleFoldersOnly"))) {
            state->singleClickFoldersOnly = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("hover.select"))) {
            state->hoverToSelect = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("hover.focus"))) {
            state->clickToFocus = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("hover.underline"))) {
            state->underlineAlways = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("click.doubleToParent"))) {
            state->doubleClickToParent = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("click.rename"))) {
            state->noClickRename = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("scroll.over"))) {
            state->noOverscroll = Prog__SettingOff(value);
        } else if (StrIsEqual(name, S("scroll.reverse"))) {
            state->reverseScroll = Prog__SettingOn(value);
        } else if (StrIsEqual(name, S("keys.character"))) {
            for (u32 i = 0; i < Prog_CharacterKeys_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionCharacterKeys[i])) state->characterKeys = (u8)i;
        } else if (StrIsEqual(name, S("inactive.opacity"))) {
            if (number >= 0 && number <= 100) state->inactiveShift = (i32)number - 60;
        } else if (StrIsEqual(name, S("transparent"))) {
            state->transparent = Prog__EqualFolded(value, S("on")) || Prog__EqualFolded(value, S("true")) || StrIsEqual(value, S("1"));
        } else if (StrIsEqual(name, S("inspector.fontSize"))) {
            if (number >= Prog_InspectorFontMin && number <= Prog_InspectorFontMax) inspectorFontSize = (u32)number;
        } else if (StrIsEqual(name, S("inspector.layout"))) {
            local_persist const String layouts[Prog_InspectorLayout_Count] = { SInit("auto"), SInit("right"), SInit("below") };
            for (u32 i = 0; i < Prog_InspectorLayout_Count; ++i) if (Prog__EqualFolded(value, layouts[i])) inspectorLayout = (u8)i;
        } else if (StrIsEqual(name, S("animations"))) {
            state->animationsOff = Prog__EqualFolded(value, S("off")) || Prog__EqualFolded(value, S("false")) || StrIsEqual(value, S("0"));
        } else if (name.length > 6 && StrIsEqual(StrFromTo(name, 0, 6), S("color."))) {
            String field = StrFrom(name, 6);
            for (u64 i = 0; i < CArrayCount(Prog_ThemeColors); ++i) {
                if (StrIsEqual(field, StrFromCStr(Prog_ThemeColors[i].name)) && Prog__ParseColor(value, &color)) {
                    *(R_Color *)((u8 *)&Prog_ThemeUser + Prog_ThemeColors[i].offset) = color;
                    colorGiven[i] = true;
                }
            }
        } else if (name.length > 7 && StrIsEqual(StrFromTo(name, 0, 7), S("hotkey."))) {
            String command = StrFrom(name, 7);
            for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
                if (!StrIsEqual(command, Prog_Commands[k].name)) continue;
                state->hotkeyOverridden[k] = true;
                if (Prog__EqualFolded(value, S("none"))) break;
                for (u64 at = 0; at < value.length;) {
                    Index comma = StrIndexChar(StrFrom(value, at), ',', SSF_CountOnFail);
                    Prog_Hotkey hotkey = { .command = (u16)k };
                    if (Prog_ParseHotkey(StrFromTo(value, at, (i64)(at + comma.value)), &hotkey) && state->userHotkeyCount < CArrayCount(state->userHotkeys)) {
                        state->userHotkeys[state->userHotkeyCount++] = hotkey;
                    }
                    at += comma.value + 1;
                }
                break;
            }
        }
    }
    ReleaseScratch(scratch);
    // Until a scheme is chosen, the system's light mode brings the light one, and its dark mode theme.dark's, the default dark one without it.
    state->systemDark = !state->systemScheme || P_PrefersDarkColors();
    const Prog_FontName *dark = &state->darkSchemeName;
    if (state->systemScheme && dark->length) {
        u32 unused[Prog_ColorGroupCount];
        state->scheme = Prog__UseScheme(state, StrMake(dark->text, dark->length), state->systemDark ? state->schemeGroups : unused);
        state->schemeName = *dark;
    }
    if (!state->systemDark || (state->systemScheme && dark->length)) {
        if (!state->systemDark) Prog__UseScheme(state, state->lightSchemeName.length ? StrMake(state->lightSchemeName.text, state->lightSchemeName.length) : S("light"), state->schemeGroups);
        // The settings' own colors stay over the scheme the system's mode brings.
        Prog_Theme given = Prog_ThemeUser;
        Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
        for (u64 i = 0; i < CArrayCount(Prog_ThemeColors); ++i) {
            if (colorGiven[i]) *(R_Color *)((u8 *)&Prog_ThemeUser + Prog_ThemeColors[i].offset) = *(R_Color *)((u8 *)&given + Prog_ThemeColors[i].offset);
        }
    }
    // The inspector's text size and layout change with the file, and keep what its controls set otherwise.
    if (inspectorFontSize != state->settingInspectorFontSize) state->inspectorFontSize = state->settingInspectorFontSize = inspectorFontSize;
    // Hidden items too, which the shown tab takes when the file changes them, listing its folder again; that includes a listing still on
    // its way, as the first one is when the settings load.
    if ((showHidden ? 2u : 1u) != state->settingHidden) {
        b32 changed = state->showHidden != showHidden;
        state->settingHidden = showHidden ? 2 : 1;
        state->showHidden = showHidden;
        if (changed) Prog_Reload(state);
    }
    if (inspectorLayout + 1u != state->settingInspectorLayout) {
        state->inspectorLayout = inspectorLayout;
        state->settingInspectorLayout = (u8)(inspectorLayout + 1);
    }
    Prog__ApplyTheme(state);
    Prog_UseLanguage(state, StrMake(state->language.text, state->language.length));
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
    [Prog_Option_ColorForeground] = { TrInit("Foreground"), TrInit("Background color for scrollbar, dropdowns and other buttons."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorInner] = { TrInit("Inner"), TrInit("Background color for text field."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorBorder] = { TrInit("Border"), TrInit("Border color for panels, windows, and popups."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutline] = { TrInit("Outline"), TrInit("Outline color for UI elements like buttons and toggles."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorSeparator] = { TrInit("Separator"), TrInit("Color for line separators between item rows."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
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
    [Prog_Option_ColorHover] = { TrInit("Hover Opacity"), TrInit("Blends the selection with the background when hovering using the brightness value."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorDisabled] = { TrInit("Disabled Opacity"), TrInit("Controls the opacity of disabled items using the brightness value."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentHover] = { TrInit("Content Hover"), TrInit("Color of the content when items are hovered."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentSelection] = { TrInit("Content Selection"), TrInit("Color of the content when items are selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorContentDisabledSelection] = { TrInit("Content Disabled Selection"), TrInit("Color of the content when items are both disabled and selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutlineHover] = { TrInit("Outline Hover"), TrInit("Color of the outlines when items are hovered."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
    [Prog_Option_ColorOutlineSelection] = { TrInit("Outline Selection"), TrInit("Color of the outlines when items are selected."), Prog_OptionControl_Color, 0, 0, NULL, 0, {0} },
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
    [Prog_Option_Notices] = { TrInit("Notifications"), TrInit("Which notices show in the window's corner: all, warnings and errors, errors only, or none."),
                              Prog_OptionControl_Choice, 0, 0, Prog_OptionNotices, CArrayCount(Prog_OptionNotices), SInit("notices") },
    [Prog_Option_MutedNotices] = { TrInit("Muted Notifications"), TrInit("Kinds of notice muted with their bell, kept in MutedNotices.conf; the list shows any of them again."),
                                   Prog_OptionControl_Muted, 0, 0, NULL, 0, {0} },
    [Prog_Option_NoticesInSidebar] = { TrInit("Notifications In Sidebar"),
                                       TrInit("Shows notices and the progress of copies, downloads and other work at the bottom of the sidebar, rather than in a panel's corner."),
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
        return state->hasAria2Next;
    }
    return true;
}

// The scheme shown, by its place as `scheme` counts them, and its name: with the system's choice in its light mode, the light one.
function u8 Prog_ShownScheme(const Prog_State *state, String *name)
{
    b32 light = state->systemScheme && !state->systemDark;
    const Prog_FontName *named = light ? &state->lightSchemeName : &state->schemeName;
    if (name) *name = StrMake(named->text, named->length);
    return light ? state->lightScheme : state->scheme;
}

// The palette's groups by their names and icons, which Shortcuts names its groups by too.
global const String Prog_CommandGroupNames[Prog_CommandGroup_Count] = {
    TrInit("Quick"), TrInit("Folder"), TrInit("View"), TrInit("Sort"), TrInit("Inspector"), TrInit("Panels"), TrInit("Tabs"), TrInit("Go To"), TrInit("Misc"),
    TrInit("Options"), TrInit("Rename"), TrInit("Text"), TrInit("Scroll"),
};

function String Prog_CommandGroupIcon(u32 group)
{
    const String icons[] = { Icon_StarFilled, Icon_FolderFilled, Icon_Image, Icon_ArrowDownAZ, Icon_ScanEye, Icon_LayoutPanelLeft, Icon_AppWindow,
                             Icon_FolderSearch, Icon_Share2, Icon_SlidersHorizontal, Icon_TextCursorInput, Icon_TextAlignStart, Icon_ChevronsUpDown };
    static_assert(CArrayCount(icons) == Prog_CommandGroup_Count, "an icon for every group");
    return group < CArrayCount(icons) ? icons[group] : Icon_Settings;
}

// The Settings screen's tabs by their names, and each group's tab and name.
global const String Prog_SettingsTabNames[Prog_SettingsTab_Count] = {
    TrInit("General"), TrInit("Appearance"), TrInit("Files"), TrInit("Mouse and Keys"), TrInit("Inspector and Media"), TrInit("Shortcuts"),
};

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
    { Prog_SettingsGroup_Notifications, Prog_Option_Notices }, { Prog_SettingsGroup_Notifications, Prog_Option_NoticesInSidebar },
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
    if (row == Prog_SettingsRow_Update) return state->update.version.length != 0;
    if (row == Prog_SettingsRow_Setup) return P_CanInstall();
    if (row == Prog_SettingsRow_Source) return Prog_HasRepository;
    if (row >= Prog_Option_Count || !Prog_OptionApplies(state, (Prog_Option)row)) return false;
    // The see-through window's own, the drives whose folders are measured, and what a single click opens.
    if (row >= Prog_Option_WindowOpacity && row <= Prog_Option_Backdrop && !state->transparent) return false;
    if (row >= Prog_Option_CalcFolderSizesSSD && row <= Prog_Option_CalcFolderSizesNetwork && state->noFolderSizes) return false;
    if (row == Prog_Option_SingleClickFoldersOnly && !state->singleClick) return false;
    // The muted kinds of notice once there are any.
    if (row == Prog_Option_MutedNotices && !state->mutedNotices.header.count) return false;
    // The light and dark themes while the system's mode chooses between them.
    if (row == Prog_Option_LightScheme || row == Prog_Option_DarkScheme) return state->systemScheme;
    // A custom theme's colors, while they are open.
    if (Prog_Options[row].control == Prog_OptionControl_Color) return Prog_ShownScheme(state, NULL) >= Prog_BuiltInSchemes && state->colorsExpanded;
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
    String typed = Prog_EditText(&state->settingsSearch);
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
        case Prog_Option_FontSize: return (i32)floorf((state->uiScale > 0 ? state->uiScale : 1) * Prog_FontPixels + 0.5f);
        case Prog_Option_InspectorFontSize: return (i32)(state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize);
        case Prog_Option_InspectorLayout: return state->inspectorLayout;
        case Prog_Option_Animations: return !state->animationsOff;
        case Prog_Option_ColorScheme: return Prog_ShownScheme(state, NULL);
        case Prog_Option_DarkScheme: return state->scheme;
        case Prog_Option_LightScheme: return state->lightScheme;
        case Prog_Option_Spacing: return 4 + state->spacingShift;
        case Prog_Option_Borders: return (i32)state->borderSize;
        case Prog_Option_RoundCorners: return !state->squareCorners;
        case Prog_Option_InlineSubmenus: return state->menuInline;
        case Prog_Option_QuickActions: return state->menuQuickActions;
        case Prog_Option_Tooltips: return !state->noTooltips;
        case Prog_Option_StatusBar: return state->showStatusBar;
        case Prog_Option_SidebarFilter: return state->showSidebarFilter;
        case Prog_Option_TabList: return state->showTabList;
        case Prog_Option_TabStyle: return state->tabStyle;
        case Prog_Option_SystemScheme: return state->systemScheme;
        case Prog_Option_AlternatingRows: return state->alternatingRows;
        case Prog_Option_InactiveOpacity: return 60 + state->inactiveShift;
        case Prog_Option_ShowFileExtension: return !state->hideExtensions;
        case Prog_Option_ShowHiddenFiles: return state->showHidden;
        case Prog_Option_ShowSystemFiles: return state->showSystem;
        case Prog_Option_LongPaths: return state->longPaths;
        case Prog_Option_ShortenedPaths: return !state->fullPaths;
        case Prog_Option_Breadcrumbs: return !state->noTrail;
        case Prog_Option_SidebarTree: return state->sidebarTree;
        case Prog_Option_PinnedPlaces: return state->pinnedPlaces;
        case Prog_Option_ShowCheckboxes: return state->showCheckboxes;
        case Prog_Option_ConfirmEmptyTrash: return !state->noTrashConfirm;
        case Prog_Option_GitFetch: return state->gitFetch;
        case Prog_Option_CompressionLevel: return state->archiveLevel;
        case Prog_Option_VideoCodec: return state->videoCodec;
        case Prog_Option_VideoQuality: return state->videoQuality;
        case Prog_Option_AudioFormat: return state->audioFormat;
        case Prog_Option_DownloadAudio: return state->downloadAudio;
        case Prog_Option_VideoAutoplay: return state->videoAutoplay;
        case Prog_Option_VideoMuted: return !state->videoSound;
        case Prog_Option_DownloadPlaylist: return state->downloadPlaylist;
        case Prog_Option_DeleteFinishedTorrents: return state->deleteFinishedTorrents;
        case Prog_Option_AudioVolume: return state->audioVolume;
        case Prog_Option_StoreRecents: return state->storeRecents;
        case Prog_Option_Notices: return state->noticeLevel;
        case Prog_Option_NoticesInSidebar: return state->noticesInSidebar;
        case Prog_Option_CheckUpdates: return state->checkUpdates;
        case Prog_Option_Language: {
            String name = StrMake(state->language.text, state->language.length);
            for (u32 i = 1; name.length && i < CArrayCount(Prog_OptionLanguages); ++i) if (StrIsEqual(name, Prog_OptionLanguages[i])) return (i32)i;
            for (u64 i = 0; name.length && i < state->languageNames.header.count; ++i) if (StrIsEqual(name, state->languageNames.v[i])) return (i32)(CArrayCount(Prog_OptionLanguages) + i);
            return 0;
        }
        case Prog_Option_MutedNotices: return (i32)state->mutedNotices.header.count;
        case Prog_Option_ShowRecents: return state->showRecents;
        case Prog_Option_SortRecents: return state->sortRecents;
        case Prog_Option_LoadOnStartup: {
            String layout = StrMake((const char *)state->startupLayout, state->startupLayoutLength);
            for (u64 i = 0; layout.length && i < state->layoutNames.header.count; ++i) if (Prog__EqualFolded(state->layoutNames.v[i], layout)) return Prog_Startup_Count + (i32)i;
            return state->startup;
        }
        case Prog_Option_NewTabShow: return state->newTab;
        case Prog_Option_NewTabView: return state->newTabView;
        case Prog_Option_SingleWindow: return !state->separateInstances;
        case Prog_Option_GoToWindow: return !state->gotoInside;
        case Prog_Option_Mcp: return state->mcp;
        case Prog_Option_VSync: return !state->noVSync;
        case Prog_Option_WindowOpening: return state->windowOpening;
        case Prog_Option_HighlightCode: return !state->noHighlight;
        case Prog_Option_LoadThumbnails: return state->thumbnailMode == Prog_Thumbnails_Never ? 0 : state->thumbnailMode == Prog_Thumbnails_Always ? 2 : 1;
        case Prog_Option_CalcFolderSizes: return !state->noFolderSizes;
        case Prog_Option_CalcFolderSizesSSD: return !state->noFolderSizesSolidState;
        case Prog_Option_CalcFolderSizesHDD: return state->folderSizesSpinning;
        case Prog_Option_CalcFolderSizesNetwork: return state->folderSizesNetwork;
        case Prog_Option_ActOnPress: return !state->actOnRelease;
        case Prog_Option_SingleClick: return state->singleClick;
        case Prog_Option_SingleClickFoldersOnly: return state->singleClickFoldersOnly;
        case Prog_Option_HoverToSelect: return state->hoverToSelect;
        case Prog_Option_HoverToFocus: return !state->clickToFocus;
        case Prog_Option_UnderlineOnHover: return !state->underlineAlways;
        case Prog_Option_DoubleClickToParent: return state->doubleClickToParent;
        case Prog_Option_ClickToRename: return !state->noClickRename;
        case Prog_Option_Overscroll: return !state->noOverscroll;
        case Prog_Option_ReverseScroll: return state->reverseScroll;
        case Prog_Option_CharacterKeyAction: return state->characterKeys;
        case Prog_Option_Transparency: return state->transparent != 0;
        case Prog_Option_PopupBlur: return (i32)floorf(Prog_GlassBlur + 0.5f);
        case Prog_Option_PopupOpacity: return (i32)floorf(Prog_GlassPopup.a * 100 + 0.5f);
        case Prog_Option_WindowOpacity: return (i32)floorf(Prog_GlassWindow.a * 100 + 0.5f);
        case Prog_Option_Backdrop: return state->glassBackdrop;
        default: return 0;
    }
}

// Sets `name = value` in Settings.conf, over the line that sets it or that names it commented out, else at its end, and applies the file.
// Without a config folder the lines set this run stand in for the file, so that each keeps the ones before it.
function void Prog__WriteSetting(Prog_State *state, String name, String value)
{
    Scratch scratch = GetScratch();
    b32 file = state->configDirectory.length != 0;
    String path = file ? Prog_JoinPath(scratch.arena, state->configDirectory, S("Settings.conf")) : (String){0};
    String text = state->runSettings;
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
        ArenaClear(&state->runSettingsArena);
        state->runSettings = StrCopy(&state->runSettingsArena, out.buffer);
        Prog_ApplySettings(state, state->runSettings);
    }
    ReleaseScratch(scratch);
}

// Sets `option` to `value`, kept within what it takes, in Settings.conf; without a config folder only for this run.
// Shows `option` at `value` for now, without saving it, as while a slider is dragged; only the numbers have this.
function void Prog_PreviewOption(Prog_State *state, Prog_Option option, i32 value)
{
    const Prog_OptionDesc *desc = option < Prog_Option_Count ? &Prog_Options[option] : NULL;
    if (!desc || desc->choices) return;
    value = Min(Max(value, desc->least), desc->most);
    if (option == Prog_Option_FontSize) state->uiScale = (f32)value / Prog_FontPixels;
    if (option == Prog_Option_InspectorFontSize) state->inspectorFontSize = (u32)value;
    if (option == Prog_Option_PopupBlur) Prog_GlassBlur = (f32)value;
    if (option == Prog_Option_PopupOpacity) Prog_GlassPopup.a = (f32)value / 100.0f;
    if (option == Prog_Option_WindowOpacity) Prog_GlassWindow.a = (f32)value / 100.0f;
    if (option == Prog_Option_PopupOpacity || option == Prog_Option_WindowOpacity || option == Prog_Option_PopupBlur) Prog__ApplyTheme(state);
    if (option == Prog_Option_Spacing) state->spacingShift = value - 4;
    if (option == Prog_Option_InactiveOpacity) state->inactiveShift = value - 60;
}

// The choices of `option`: its table's, and for Load On Startup the saved layouts after them.
function const String *Prog_OptionChoices(const Prog_State *state, Prog_Option option, Arena *arena, u32 *count)
{
    const Prog_OptionDesc *desc = &Prog_Options[option];
    *count = desc->choiceCount;
    // The schemes take the custom ones after the built-in ones.
    b32 schemes = option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme;
    const ArrayStr *more = option == Prog_Option_LoadOnStartup ? &state->layoutNames : schemes ? &state->schemeNames : option == Prog_Option_Language ? &state->languageNames : NULL;
    if (!more || !more->header.count) return desc->choices;
    String *all = ArenaPushArray(arena, desc->choiceCount + more->header.count, String);
    for (u32 i = 0; i < desc->choiceCount; ++i) all[i] = desc->choices[i];
    for (u64 i = 0; i < more->header.count; ++i) all[desc->choiceCount + i] = more->v[i];
    *count = desc->choiceCount + (u32)more->header.count;
    return all;
}

// Whether `a` comes before `b`, letters of either case together.
function b32 Prog__BeforeFolded(String a, String b)
{
    for (u64 i = 0; i < Min(a.length, b.length); ++i) {
        u8 x = Prog__FoldAscii((u8)a.value[i]), y = Prog__FoldAscii((u8)b.value[i]);
        if (x != y) return x < y;
    }
    return a.length < b.length;
}

// Adds the scheme `name` with the colors `text` among `names` and `texts`, in its place by name.
function void Prog__PlaceScheme(Arena *arena, ArrayStr *names, ArrayStr *texts, String name, String text)
{
    u64 at = 0;
    while (at < names->header.count && Prog__BeforeFolded(names->v[at], name)) ++at;
    ArrayPush(arena, *names, (String){0});
    ArrayPush(arena, *texts, (String){0});
    for (u64 i = names->header.count - 1; i > at; --i) names->v[i] = names->v[i - 1], texts->v[i] = texts->v[i - 1];
    names->v[at] = StrCopy(arena, name);
    texts->v[at] = StrCopy(arena, text);
}

// The custom schemes, a file each in the settings folder, "<name>.scheme" with its colors' lines, in the order of their names.
// Matugen renders one from the wallpaper over its file, which then applies again.
function void Prog_LoadSchemes(Prog_State *state)
{
    ArenaClear(&state->schemesArena);
    state->schemeNames = state->schemeTexts = (ArrayStr){0};
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, state->configDirectory, NULL);
    u64 extension = Prog_SchemeExtension.length;
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        String file = listing.files.v[i].name, text = {0};
        if (listing.files.v[i].kind != P_FileKind_File || file.length <= extension || !Prog__EqualFolded(StrFrom(file, file.length - extension), Prog_SchemeExtension)) continue;
        String name = StrFromTo(file, 0, (i64)(file.length - extension));
        if (name.length > sizeof(state->schemeName.text) || !P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, file), &text)) continue;
        // Without the carriage returns an editor or Matugen on Windows ends its lines with.
        StrBuilder colors = {0};
        ArrayStr lines = StrSplit(scratch.arena, text, '\n');
        for (u64 l = 0; l < lines.header.count; ++l) {
            String line = lines.v[l];
            if (line.length && line.value[line.length - 1] == '\r') --line.length;
            StrBuildStr(scratch.arena, &colors, line);
            StrBuildChar(scratch.arena, &colors, '\n');
        }
        Prog__PlaceScheme(&state->schemesArena, &state->schemeNames, &state->schemeTexts, name, colors.buffer);
    }
    ReleaseScratch(scratch);
}

// Gives the custom scheme named `name` the colors `text`, in its place by name when it is new, or with `remove` takes it out; its file is
// written or deleted at once, as this happens only from a command.
function void Prog_SetScheme(Prog_State *state, String name, String text, b32 remove)
{
    Arena kept = {0};
    ArrayStr names = {0}, texts = {0};
    for (u64 i = 0; i < state->schemeNames.header.count; ++i) {
        if (Prog__EqualFolded(state->schemeNames.v[i], name)) continue;
        ArrayPush(&kept, names, StrCopy(&kept, state->schemeNames.v[i]));
        ArrayPush(&kept, texts, StrCopy(&kept, state->schemeTexts.v[i]));
    }
    if (!remove) Prog__PlaceScheme(&kept, &names, &texts, name, text);
    ArenaRelease(&state->schemesArena);
    state->schemesArena = kept;
    state->schemeNames = names;
    state->schemeTexts = texts;
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    String path = Prog_JoinPath(scratch.arena, state->configDirectory, StrFormat(scratch.arena, "%S%S", name, Prog_SchemeExtension));
    P_FileError error = remove ? P_DeleteItems(scratch.arena, &path, 1, false, NULL) : P_WriteFile(scratch.arena, path, text);
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("schemes.failed"), Tr("Couldn't save the themes"), error.message);
    }
    ReleaseScratch(scratch);
}

// An editable copy of the scheme `scheme`, by its place among the built-in and custom ones, named "Custom" with the first number not
// taken, which `option` then shows.
function b32 Prog_ForkScheme(Prog_State *state, u32 scheme, Prog_Option option)
{
    Scratch scratch = GetScratch();
    String name = {0};
    for (u32 n = 1; n < 1000 && !name.length; ++n) {
        String candidate = StrFormat(scratch.arena, NoTrF("Custom%u"), n);
        b32 taken = false;
        for (u64 i = 0; i < state->schemeNames.header.count && !taken; ++i) taken = Prog__EqualFolded(state->schemeNames.v[i], candidate);
        if (!taken) name = candidate;
    }
    u32 groups[Prog_ColorGroupCount];
    String shown = scheme < Prog_BuiltInSchemes ? Prog_OptionSchemes[scheme] : scheme - Prog_BuiltInSchemes < state->schemeNames.header.count ? state->schemeNames.v[scheme - Prog_BuiltInSchemes] : S("");
    Prog__UseScheme(state, shown, groups);
    if (name.length) {
        Prog_SetScheme(state, name, Prog_SchemeText(scratch.arena, groups), false);
        Prog_SetOptionText(state, option, name);
    }
    ReleaseScratch(scratch);
    return name.length != 0;
}

// The color the group of `option` has now.
function R_Color Prog_OptionColor(const Prog_State *state, Prog_Option option)
{
    return Prog__HexColor(state->schemeGroups[option - Prog_Option_ColorClear]);
}

function void Prog_RgbToHsb(R_Color color, f32 *hue, f32 *saturation, f32 *brightness)
{
    f32 high = MaxF32(color.r, MaxF32(color.g, color.b)), low = MinF32(color.r, MinF32(color.g, color.b)), span = high - low;
    f32 h = 0;
    if (span > 0 && high == color.r) h = (color.g - color.b) / span;
    else if (span > 0 && high == color.g) h = 2 + (color.b - color.r) / span;
    else if (span > 0) h = 4 + (color.r - color.g) / span;
    h /= 6;
    *hue = h < 0 ? h + 1 : h;
    *saturation = high > 0 ? span / high : 0;
    *brightness = high;
}

function R_Color Prog_HsbToRgb(f32 hue, f32 saturation, f32 brightness, f32 alpha)
{
    f32 h = (hue >= 1 ? 0 : hue) * 6, f = h - floorf(h), p = brightness * (1 - saturation), q = brightness * (1 - saturation * f), t = brightness * (1 - saturation * (1 - f));
    switch ((u32)h) {
        case 0: return (R_Color){ brightness, t, p, alpha };
        case 1: return (R_Color){ q, brightness, p, alpha };
        case 2: return (R_Color){ p, brightness, t, alpha };
        case 3: return (R_Color){ p, q, brightness, alpha };
        case 4: return (R_Color){ t, p, brightness, alpha };
        default: return (R_Color){ brightness, p, q, alpha };
    }
}

// Sets channel `channel` of the picker's color, hue, saturation and brightness then red, green and blue, to `value` from 0 to 1, and shows it.
function void Prog_PickColor(Prog_State *state, u32 channel, f32 value)
{
    u32 *group = &state->schemeGroups[state->colorOption - Prog_Option_ColorClear];
    R_Color color = Prog__HexColor(*group);
    value = UI__Clamp(value, 0, 1);
    if (channel < 3) {
        f32 *hsb[3] = { &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness };
        *hsb[channel] = value;
        color = Prog_HsbToRgb(state->pickerHue, state->pickerSaturation, state->pickerBrightness, 1);
    } else if (channel < 6) {
        f32 *rgb[3] = { &color.r, &color.g, &color.b };
        *rgb[channel - 3] = value;
        // A gray keeps the hue it had, which RGB alone has none of.
        f32 hue = state->pickerHue;
        Prog_RgbToHsb(color, &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness);
        if (state->pickerSaturation == 0) state->pickerHue = hue;
    }
    *group = (u32)(color.r * 255 + 0.5f) << 16 | (u32)(color.g * 255 + 0.5f) << 8 | (u32)(color.b * 255 + 0.5f);
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog__ApplyTheme(state);
}

// Closes the color picker, writing the scheme it changed once.
function void Prog_CloseColorPicker(Prog_State *state)
{
    String name;
    if (state->colorPicking && Prog_ShownScheme(state, &name) >= Prog_BuiltInSchemes) {
        Scratch scratch = GetScratch();
        Prog_SetScheme(state, StrCopy(scratch.arena, name), Prog_SchemeText(scratch.arena, state->schemeGroups), false);
        ReleaseScratch(scratch);
    }
    state->colorPicking = false;
    state->pickerField = 0;
    R_TextureRelease(state->pickerSquare);
    R_TextureRelease(state->pickerStrip);
    state->pickerSquare = state->pickerStrip = (R_TextureHandle){0};
}

// Sets the picker's color to `rgb`, as 0xRRGGBB, and shows it; a gray keeps the hue it had.
function void Prog_PickHex(Prog_State *state, u32 rgb)
{
    state->schemeGroups[state->colorOption - Prog_Option_ColorClear] = rgb & 0xFFFFFF;
    f32 hue = state->pickerHue;
    Prog_RgbToHsb(Prog__HexColor(rgb), &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness);
    if (state->pickerSaturation == 0) state->pickerHue = hue;
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog__ApplyTheme(state);
}

// What number box `field` of the picker shows: H, S, B, R, G and B as whole numbers, then the hex.
function String Prog_PickerFieldText(Prog_State *state, Arena *arena, u32 field)
{
    u32 rgb = state->schemeGroups[state->colorOption - Prog_Option_ColorClear];
    switch (field) {
        case 1: return StrFormat(arena, "%d", (i32)(state->pickerHue * 360 + 0.5f));
        case 2: return StrFormat(arena, "%d", (i32)(state->pickerSaturation * 100 + 0.5f));
        case 3: return StrFormat(arena, "%d", (i32)(state->pickerBrightness * 100 + 0.5f));
        case 4: return StrFormat(arena, "%u", (rgb >> 16) & 0xFF);
        case 5: return StrFormat(arena, "%u", (rgb >> 8) & 0xFF);
        case 6: return StrFormat(arena, "%u", rgb & 0xFF);
        case 7: return StrFormat(arena, "%06X", rgb);
        default: return (String){0};
    }
}

// Stops typing in a color group's hex box; `keep` sets the group to its six digits, saved in the shown custom scheme.
function void Prog_EndHexEdit(Prog_State *state, b32 keep)
{
    String text = Prog_EditText(&state->hexEdit), name;
    Prog_Option option = (Prog_Option)state->hexOption;
    state->hexOption = 0;
    if (!keep || text.length != 6 || Prog_ShownScheme(state, &name) < Prog_BuiltInSchemes) return;
    u32 rgb = 0;
    for (u64 i = 0; i < text.length; ++i) {
        u32 digit = (u32)Prog__Hex(text.value[i]);
        if (digit > 15) return;
        rgb = rgb * 16 + digit;
    }
    state->schemeGroups[option - Prog_Option_ColorClear] = rgb;
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog__ApplyTheme(state);
    Scratch scratch = GetScratch();
    Prog_SetScheme(state, StrCopy(scratch.arena, name), Prog_SchemeText(scratch.arena, state->schemeGroups), false);
    ReleaseScratch(scratch);
}

// Starts typing in `option`'s slider, its value there selected to be typed over.
function void Prog_BeginSliderEdit(Prog_State *state, Prog_Option option)
{
    if (option >= Prog_Option_Count || Prog_Options[option].control != Prog_OptionControl_Slider) return;
    state->sliderOption = (u8)(option + 1);
    state->sliderInvalid = false;
    state->sliderEdit = (Prog_TextEdit){0};
    String text = StrFormat(&state->frameArena, "%d", Prog_OptionValue(state, option));
    Prog__EditReplace(&state->sliderEdit, (const u8 *)text.value, (u32)text.length);
    state->sliderEdit.anchor = 0;
}

// Stops typing in a slider; `keep` sets its option to what was typed, worked out and rounded, which fails, typing on, while it does not read.
function b32 Prog_EndSliderEdit(Prog_State *state, b32 keep)
{
    if (!state->sliderOption) return true;
    Prog_Option option = (Prog_Option)(state->sliderOption - 1);
    f64 value = 0;
    if (keep && !Prog_EvaluateExpression(Prog_EditText(&state->sliderEdit), &value)) {
        state->sliderInvalid = true;
        return false;
    }
    state->sliderOption = 0;
    state->sliderInvalid = false;
    if (keep) Prog_SetOption(state, option, (i32)floor(value + 0.5));
    return true;
}

// The box being typed in changes the color as soon as it reads as one: a number up to its channel's greatest, or six hex digits.
function void Prog_PickerTyped(Prog_State *state)
{
    String text = Prog_EditText(&state->pickerEdit);
    if (!text.length) return;
    u32 value = 0;
    u32 base = state->pickerField == 7 ? 16 : 10;
    for (u64 i = 0; i < text.length; ++i) {
        u32 digit = (u32)Prog__Hex(text.value[i]);
        if (digit >= base) return;
        value = value * base + digit;
    }
    if (state->pickerField == 7) {
        if (text.length == 6) Prog_PickHex(state, value);
        return;
    }
    local_persist const u32 greatest[6] = { 360, 100, 100, 255, 255, 255 };
    u32 channel = state->pickerField - 1u;
    Prog_PickColor(state, channel, (f32)Min(value, greatest[channel]) / (f32)greatest[channel]);
}

// Sets an option that takes a name, such as a font's, to `text`; an empty one goes back to the default.
function void Prog_SetOptionText(Prog_State *state, Prog_Option option, String text)
{
    if (option >= Prog_Option_Count) return;
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Prog__WriteSetting(state, desc->setting, text);
}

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
        Prog__WriteSetting(state, S("theme"), value ? (String){0} : shown);
        return;
    }
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Scratch scratch = GetScratch();
    u32 choiceCount = 0;
    const String *choices = Prog_OptionChoices(state, option, scratch.arena, &choiceCount);
    i32 least = choices ? 0 : desc->least, most = choices ? (i32)choiceCount - 1 : desc->most;
    value = Min(Max(value, least), most);
    String text = choices ? choices[value] : option == Prog_Option_FontSize ? StrFormat(scratch.arena, "%.4f", (f64)value / Prog_FontPixels) : StrFormat(scratch.arena, "%d", value);
    Prog__WriteSetting(state, desc->setting, text);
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
        case Prog_Option_Notices: return Prog_NoticeKind_Info;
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
    if (option == Prog_Option_ColorScheme && state->systemScheme) return true;
    switch (Prog_Options[option].control) {
        case Prog_OptionControl_Font: return !(option == Prog_Option_InspectorFont ? state->inspectorFont : state->font).length;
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
    Prog__WriteSetting(state, name, value);
    ReleaseScratch(scratch);
}

function void Prog_SetTransparent(Prog_State *state, b32 transparent)
{
    state->transparent = transparent;
    Prog__ApplyTheme(state);
}

// The name being edited, with its selection and caret, in place of the name label: in a row's cell at its left, or in an icon view's
// cell, `width` pixels wide, in the middle, its text where the name's was.
function void Prog__RenameBox(Prog_State *state, UI_Size width, b32 icons, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String text = Prog_EditText(&state->rename);
    f32 pad = floorf(m->gap * 0.5f);
    f32 height = m->line + pad, above = floorf((height - m->line) * 0.5f);
    f32 boxWidth = R_TextWidth(m->font, text) + 2 * pad + Prog__CaretWidth(m);
    UI_SetNextPrefWidth(width);
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    if (icons) {
        // As tall as the name's line, with the box running past it above and below; the box is kept inside the cell's width instead.
        boxWidth = MinF32(boxWidth, width.value - 2 * (m->gap - pad));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextChildrenPadding((UI_Padding){ m->gap - pad, -above, m->gap - pad, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0 });
    } else {
        UI_SetNextPrefHeight(UI_Pixels(m->row));
        UI_SetNextChildrenPadding((UI_Padding){ m->gap - pad, 0, m->gap, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    }
    UI_Block *cell = UI_AddBlockFromKey(UI_KeyFromStr(0, S("RenameCell")), icons ? 0 : UI_Flag_Clip);
    // In a row, the box grows with its text as far as the cell goes, the name column's or, in the list view, the last layout's, and its text
    // scrolls past that.
    if (!icons) {
        f32 cellWidth = width.kind == UI_SizeKind_Pixels ? width.value : cell->rect.x1 - cell->rect.x0;
        if (cellWidth > 0) boxWidth = MaxF32(0, MinF32(boxWidth, cellWidth - (m->gap - pad) - m->gap));
    }
    UI_Parent(cell) {
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->focus });
        UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("RenameBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        state->renameRect = box->rect;
        Prog__EditMouse(state, box, &state->rename, pad, Prog_CommandKind_RenameCaret, m);
        UI_Parent(box) Prog__EditContents(&state->rename, pad, above, true, m);
    }
}

// Over a list whose server is not connected: why, when it is tried again, and a button that connects to it now.
function void Prog__ServerBanner(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_Server *server = Prog_ServerOf(state, state->directory.path);
    String name = Prog_ServerName(state, state->directory.path), text = {0}, button = Tr("Connect");
    b32 connecting = server && server->job, lost = server && server->lost;
    u64 now = UI->nowMicroseconds;
    if (connecting) {
        text = StrFormat(frame, lost ? TrF("Connecting to %S again...") : TrF("Connecting to %S..."), name);
    } else if (server && server->waiting) {
        text = StrFormat(frame, server->reply.need == P_ServerNeed_Trust ? TrF("%S is new here. Connect to check its key.")
                              : server->reply.need == P_ServerNeed_NewKey ? TrF("The key of %S has changed.") : TrF("%S asks you to log in."), name);
    } else if (server && server->retryAt) {
        u32 seconds = (u32)((server->retryAt - Min(now, server->retryAt) + 999999) / 1000000);
        text = lost ? StrFormat(frame, TrN(seconds, "Lost the connection to %S. Trying again in %u second", "Lost the connection to %S. Trying again in %u seconds"), name, seconds)
                    : StrFormat(frame, TrN(seconds, "Couldn't connect to %S. Trying again in %u second", "Couldn't connect to %S. Trying again in %u seconds"), name, seconds);
        button = Tr("Connect Now");
    } else {
        text = StrFormat(frame, TrF("Not connected to %S."), name);
    }
    R_Color tint = lost ? Prog__GitInk(Prog_GitMark_Modified) : theme->text;
    f32 tall = floorf(m->bar * 1.05f + 0.5f), margin = floorf(m->inset * 0.75f + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ margin, 0, margin, floorf(m->gap * 0.75f + 0.5f) });
    UI_Block *slot = Prog__Box(UI_Flex(), UI_Pixels(tall + floorf(m->gap * 0.75f + 0.5f)), UI_Layout_Vertical, theme->background, 0);
    UI_Parent(slot) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(m->inset * 0.75f + 0.5f), 0, floorf(m->gap * 0.75f + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextColors((UI_Colors){ .background = Prog__Fade(tint, 0.08f), .border = Prog__Fade(tint, 0.3f) });
        UI_Block *banner = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "ServerBanner/%" PRIu64, Prog__PanelId(state))), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip);
        UI_Parent(banner) {
            const Prog_Icon *spinner = connecting ? Prog_SpinnerIcon(state, now) : NULL;
            f32 lead = (f32)state->iconSize + floorf(7.2f * m->scale + 0.5f);
            if (spinner) {
                UI_KeepAnimating();
                UI_SetNextPrefWidth(UI_Pixels(lead));
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextImage(spinner->texture, spinner->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, theme->icon);
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                Prog__Icon(lost ? Icon_TriangleAlert : Icon_Server, lead, tall, lost ? tint : theme->icon, 0, m);
            }
            // Why it failed goes after what is shown for as long as it fits.
            String why = server && !connecting && !server->waiting && server->retryAt && !lost ? Prog_Tr(server->reply.error.message) : (String){0};
            if (why.length) text = StrFormat(frame, "%S. %S", text, why);
            // Cut to what its button leaves.
            f32 taken = floorf(m->inset * 0.75f + 0.5f) + floorf(m->gap * 0.75f + 0.5f) + lead;
            if (!connecting) taken += m->gap + MaxF32(R_TextWidth(m->font, button) + 2 * floorf(m->inset * 1.5f), m->line * 5);
            if (banner->rect.x1 > banner->rect.x0) text = Prog__Ellipsize(frame, m->font, text, MaxF32(0, banner->rect.x1 - banner->rect.x0 - taken));
            Prog__Label(text, UI_Flex(), tall, 0, theme->text, 0);
            if (!connecting) {
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(tall));
                UI_Interaction connect = Prog__DialogButton(UI_KeyFromStr(0, StrFormat(frame, "ServerConnect/%" PRIu64, Prog__PanelId(state))), button, tint, Prog__Fade(tint, 0.1f), m);
                if (connect.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerConnectNow, 0, 0, connect.clickOrder);
            }
        }
    }
}

// How wide Prog__HotkeyChipButton draws `chip`.
function f32 Prog__HotkeyChipWidth(const Prog_HotkeyChip *chip, const Prog_Metrics *m)
{
    f32 pad = floorf(4.8f * m->scale + 0.5f), height = floorf(m->line * 1.35f + 0.5f);
    return MaxF32(R_TextWidth(m->detail, chip->text) + 2 * pad, floorf(30.4f * m->scale + 0.5f)) + (chip->recording && !chip->adds ? height : 0);
}

// The commands other than `kind` that hotkey `slot` of `kind` also runs, a line each, after the words that say so.
function String Prog__ConflictText(Arena *arena, const Prog_State *state, Prog_CommandKind kind, u32 slot)
{
    const Prog_Hotkey *hotkeys[16];
    u32 count = Prog_CommandHotkeys(state, kind, hotkeys, CArrayCount(hotkeys));
    StrBuilder out = {0};
    StrBuildStr(arena, &out, Tr("Conflicts with commands:"));
    if (slot >= count) return out.buffer;
    if (Prog_HotkeyTaken(state, kind, slot)) return Tr("Another program has this key.");
    const Prog_Hotkey *hotkey = hotkeys[slot];
    for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
        if (k == (u32)kind || Prog_Commands[k].scope != Prog_Commands[kind].scope) continue;
        const Prog_Hotkey *others[16];
        u32 found = Prog_CommandHotkeys(state, (Prog_CommandKind)k, others, CArrayCount(others));
        for (u32 i = 0; i < found; ++i) {
            if (others[i]->key != hotkey->key || others[i]->mods != hotkey->mods || others[i]->lead != hotkey->lead) continue;
            StrBuildChar(arena, &out, '\n');
            StrBuildStr(arena, &out, Prog_Commands[k].label.length ? Prog_CommandLabel((Prog_CommandKind)k) : Prog_Commands[k].name);
            break;
        }
    }
    return out.buffer;
}

// A chip of `kind`'s hotkeys, as Prog__Chip draws one, that a click rebinds: solid in the danger color while another command has its key, edged
// in it while idle; while it is recording, "Press A Key" edged in the danger color with a button that deletes the hotkey, or for a new one filled
// in the selection color. `identity` tells apart the rows that show the same command's chips.
function void Prog__HotkeyChipButton(Prog_State *state, String identity, Prog_CommandKind kind, const Prog_HotkeyChip *chip, f32 slotHeight, b32 lit, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 height = floorf(m->line * 1.35f + 0.5f), radius = floorf(4.0f * m->scale + 0.5f);
    b32 mouse = chip->slot == UINT8_MAX, cross = chip->recording && !chip->adds;
    if (kind == state->hotkeyKind && chip->slot == state->hotkeySlot) state->hotkeyChipShown = true;
    UI_SetNextPrefWidth(UI_Pixels(Prog__HotkeyChipWidth(chip, m)));
    UI_SetNextPrefHeight(UI_Pixels(slotHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) {
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Hotkey/%S/%u/%u", identity, (u32)kind, (u32)chip->slot));
        b32 hot = !mouse && UI->hotKey == key;
        R_Color background = chip->conflict ? theme->danger : chip->adds ? theme->selection : theme->track;
        R_Color border = cross || chip->conflict ? theme->danger : lit || hot || chip->adds ? theme->text : theme->outline;
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness((cross || chip->conflict ? 1.2f : 0.8f) * m->scale);
        // A key that does nothing now is faded, its tip saying why, rather than edged as an error.
        if (chip->idle && !hot && !chip->recording) UI_SetNextOpacity(0.45f);
        UI_SetNextColors((UI_Colors){ .background = background, .border = border });
        UI_Block *face = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | (mouse ? 0 : UI_Flag_LeftMouseClickable));
        UI_Interaction interaction = UI_InteractionFromBlock(face);
        if (interaction.clicked && !chip->recording) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, (u64)kind, 0, interaction.clickOrder)->target = chip->slot;
        UI_Parent(face) {
            UI_SetNextFont(m->detail);
            Prog__Label(chip->text, UI_Flex(), height, 0, lit || hot || chip->conflict || chip->recording ? theme->text : theme->icon, 0.5f);
            if (cross) {
                UI_Key crossKey = UI_KeyFromStr(key, S("Delete"));
                R_Color fill = theme->danger;
                if (UI->hotKey != crossKey) fill.a *= 0.85f;
                UI_SetNextPrefWidth(UI_Pixels(height));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = fill, .text = theme->text });
                UI_SetNextText(Icon_X);
                UI_Block *remove = UI_AddBlockFromKey(crossKey, UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
                UI_Interaction removing = UI_InteractionFromBlock(remove);
                if (removing.clicked) {
                    Prog_Command *ask = Prog_QueueCommand(state, Prog_CommandKind_HotkeyDeleteAsk, (u64)kind, 0, removing.clickOrder);
                    ask->target = chip->slot;
                    ask->at = (UI_Vec2){ remove->rect.x0, remove->rect.y1 + floorf(4.0f * m->scale + 0.5f) };
                }
                Prog__PopupTooltip(state, Tr("Delete hotkey."));
            }
        }
        String tip = mouse ? Tr("Mouse hotkeys cannot be changed.") : chip->conflict ? Prog__ConflictText(frame, state, kind, chip->slot)
                   : chip->idle && Prog_Commands[kind].scope == Prog_HotkeyScope_Global ? Tr("A key for any program needs Ctrl, Alt or Win.")
                   : chip->idle ? Tr("Character Key Action not set to Trigger Hotkey.") : Tr("Press to set or remove hotkey.");
        if (!chip->recording) Prog__PopupTooltip(state, tip);
    }
}

// Asks before the delete button of a chip being rebound deletes its hotkey, in a box under the button; a click anywhere else keeps it.
function void Prog__HotkeyQuestion(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->hotkeyAsking) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("HotkeyQuestionCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, outside.pressOrder);
    String title = Tr("Delete assigned hotkey?");
    f32 button = floorf(96.0f * m->scale + 0.5f), gap = floorf(8.0f * m->scale + 0.5f), pad = floorf(8.0f * m->scale + 0.5f);
    f32 width = MaxF32(R_TextWidth(m->font, title) + 2 * m->inset, 2 * button + gap + 2 * pad), height = m->row + m->bar + 3 * pad;
    f32 x = MinF32(state->hotkeyAskAt.x, view.x1 - width - m->inset), y = MinF32(state->hotkeyAskAt.y, view.y1 - height - m->inset);
    UI_SetNextPrefWidth(UI_Pixels(floorf(width)));
    UI_SetNextPrefHeight(UI_Pixels(floorf(height)));
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(MaxF32(x, view.x0) - view.x0), floorf(MaxF32(y, view.y0) - view.y0) });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
    UI_SetNextCornerRadius(m->radius * 2);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("HotkeyQuestion")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(box) {
        Prog__Label(title, UI_Flex(), m->row, 0, theme->text, 0.5f);
        Prog__Spacer(UI_Flex(), UI_Pixels(pad));
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(buttons) for (u32 b = 0; b < 2; ++b) {
            UI_Key key = UI_KeyFromStr(0, b ? S("HotkeyQuestionCancel") : S("HotkeyQuestionDelete"));
            if (b) Prog__Spacer(UI_Pixels(gap), UI_Pixels(m->bar));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->bar));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(floorf(4.0f * m->scale + 0.5f));
            UI_SetNextBorderThickness(0.8f * m->scale);
            UI_SetNextColors((UI_Colors){ .background = UI->hotKey == key ? theme->hover : theme->track, .border = theme->outline, .text = theme->text });
            UI_SetNextText(b ? Tr("Cancel") : Tr("Delete"));
            UI_Interaction pressed = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
            if (pressed.clicked && b) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, pressed.clickOrder);
            if (pressed.clicked && !b) Prog_QueueCommand(state, Prog_CommandKind_HotkeyDelete, state->hotkeyKind, 0, pressed.clickOrder)->target = state->hotkeySlot;
        }
    }
}

typedef struct Prog_MenuPlace {
    u32 first, count;
    f32 x, y;
    f32 openerWidth;  // width of the panel that opened this one; 0 for the top level
    R_Rect opener;    // the row that opened this one, empty when it is out of sight
    R_Rect openerPanel;
    b32 leftward;     // the panel that opened this one opened to the left of its own opener
} Prog_MenuPlace;

// A submenu against its opener's panel becomes one shape with it, joined to the opener row as the shown tab is to the listing: the two sit side by side
// with one line between them, the line curving into the row's lines where there is room. Where an end of the submenu meets the panel's edge, the edges
// meet square. Each panel's border leaves out the whole side where they touch, which is drawn here instead as pieces of box outlines, the way the
// borders are, each inside its own whole-pixel clip: so the lines are as thick as the borders, their corners meet as a box's do, and no pixel is drawn
// twice, which a translucent theme would show lighter. What neither panel covers is filled as they are.
#define Prog_MenuGapCount 8

typedef struct Prog_MenuJoin {
    f32 mirror;                  // worked out for a submenu on the right, and mirrored across this for one on the left
    R_Rect parent, child, row;   // mirrored; the row on whole pixels
    f32 line;                    // the x where the panels meet, the panel's edge to its left and the submenu's to its right
    // Corners on the side where they touch that are squared off rather than rounded, because the other panel goes on past them or ends near them.
    b32 parentSquareTop, parentSquareBottom, childSquareTop, childSquareBottom;
    b32 rowTop;                  // the submenu starts level with the row, whose top line runs on as its own
    f32 topFlare, bottomFlare;   // the curves of the panel's edge into the row's lines
    u32 childShape, parentShape; // the panels' squared corners, unmirrored
    R_Rect parentGap, childGap;  // in root coordinates
} Prog_MenuJoin;

function R_Rect Prog__Mirror(R_Rect rect, f32 mirror)
{
    return mirror != 0 ? (R_Rect){ mirror - rect.x1, rect.y0, mirror - rect.x0, rect.y1 } : rect;
}

// R_Shape corners seen in a mirror.
function u32 Prog__MirrorShape(u32 shape, f32 mirror)
{
    if (mirror == 0) return shape;
    u32 result = shape & R_Shape_Inverted;
    if (shape & R_Shape_SquareTopLeft) result |= R_Shape_SquareTopRight;
    if (shape & R_Shape_SquareTopRight) result |= R_Shape_SquareTopLeft;
    if (shape & R_Shape_SquareBottomLeft) result |= R_Shape_SquareBottomRight;
    if (shape & R_Shape_SquareBottomRight) result |= R_Shape_SquareBottomLeft;
    return result;
}

// The radius of the curves into the row's lines, and with the panels' radius, how near the panel's top a submenu snaps level with it.
function f32 Prog__MenuFlare(const Prog_Metrics *m)
{
    return floorf(m->radius * 2 + 0.5f);
}

function Prog_MenuJoin Prog__MenuJoinShape(R_Rect row, R_Rect parent, R_Rect child, b32 left, f32 radius, const Prog_Metrics *m)
{
    Prog_MenuJoin result = { .mirror = left ? child.x0 + child.x1 : 0 };
    f32 b = m->stroke, flare = Prog__MenuFlare(m), R = radius;
    R_Rect P = Prog__Mirror(parent, result.mirror), C = Prog__Mirror(child, result.mirror);
    row = Prog__Mirror(row, result.mirror);
    // On the submenu's whole pixels, so that the row's lines run on into its edges without a step.
    f32 rowHeight = floorf(row.y1 - row.y0 + 0.5f);
    row.y0 = floorf(row.y0);
    row.y1 = row.y0 + rowHeight;
    f32 L = C.x0;
    result.parent = P, result.child = C, result.row = row, result.line = L;
    result.parentSquareTop = C.y0 < P.y0 + R;
    result.parentSquareBottom = C.y1 > P.y1 - R;
    result.childSquareTop = C.y0 > P.y0 - R;
    result.childSquareBottom = C.y1 < P.y1 + R;
    result.rowTop = fabsf(C.y0 - row.y0) < 0.5f;
    // The edge is straight between the panel's corners and clear of where the submenu's top or bottom meets it.
    f32 straightTop = result.parentSquareTop ? P.y0 + b : P.y0 + R, straightBottom = result.parentSquareBottom ? P.y1 - b : P.y1 - R;
    if (C.y0 > P.y0 + 0.5f) straightTop = MaxF32(straightTop, C.y0 + b);
    f32 top = result.rowTop ? 0 : floorf(MinF32(flare, row.y0 - straightTop - 1));
    f32 bottom = floorf(MinF32(flare, straightBottom - row.y1 - 1));
    if (C.y1 < P.y1 - 0.5f) bottom = MinF32(bottom, floorf(C.y1 - row.y1 - 2));
    result.topFlare = top >= 2 ? top : 0;
    result.bottomFlare = bottom >= 2 ? bottom : 0;
    result.childShape = (result.childSquareTop ? (left ? R_Shape_SquareTopRight : R_Shape_SquareTopLeft) : 0) |
                        (result.childSquareBottom ? (left ? R_Shape_SquareBottomRight : R_Shape_SquareBottomLeft) : 0);
    result.parentShape = (result.parentSquareTop ? (left ? R_Shape_SquareTopLeft : R_Shape_SquareTopRight) : 0) |
                         (result.parentSquareBottom ? (left ? R_Shape_SquareBottomLeft : R_Shape_SquareBottomRight) : 0);
    result.parentGap = Prog__Mirror((R_Rect){ L - R, P.y0 - 1, L + 1, P.y1 + 1 }, result.mirror);
    result.childGap = Prog__Mirror((R_Rect){ L - 1, C.y0 - 1, L + R, C.y1 + 1 }, result.mirror);
    return result;
}

// A block at `rect` in root coordinates, mirrored across `mirror` when it is not 0, inside a parent whose contents start at `origin`.
function UI_Block *Prog__JoinPiece(R_Rect rect, f32 mirror, UI_Vec2 origin, R_Color background, UI_Flags flags)
{
    rect = Prog__Mirror(rect, mirror);
    UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - origin.x, rect.y0 - origin.y });
    UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
    UI_SetNextColors((UI_Colors){ .background = background, .border = Prog_CurrentTheme()->tabBorder });
    return UI_AddBlock(UI_Flag_Floating | flags);
}

// The part of the box `box` inside `clip`, both mirrored: its outline, or with `fill` what lies outside its rounded shape, filled as the menus are.
// `clip` is on whole pixels, as the clips that draw it are, and is skipped when empty.
function void Prog__JoinBox(R_Rect clip, R_Rect box, f32 radius, u32 shape, f32 mirror, UI_Vec2 origin, b32 fill, f32 opacity, const Prog_Metrics *m)
{
    if (clip.x1 - clip.x0 <= 0 || clip.y1 - clip.y0 <= 0) return;
    UI_Block *holder = Prog__JoinPiece(clip, mirror, origin, (R_Color){0}, UI_Flag_Clip);
    R_Rect shown = Prog__Mirror(clip, mirror);
    UI_Parent(holder) {
        UI_SetNextCornerRadius(radius);
        UI_SetNextOpacity(opacity);
        UI_SetNextShape(Prog__MirrorShape(shape, mirror) | (fill ? R_Shape_Inverted : 0));
        if (fill) {
            UI_SetNextBlur(Prog__FloatingBlur(m));
            Prog__JoinPiece(box, mirror, (UI_Vec2){ shown.x0, shown.y0 }, Prog_CurrentTheme()->menu, UI_Flag_DrawBackground);
        } else {
            UI_SetNextBorderThickness(m->stroke);
            Prog__JoinPiece(box, mirror, (UI_Vec2){ shown.x0, shown.y0 }, (R_Color){0}, UI_Flag_DrawBorder);
        }
    }
}

// The opener's panel's corners squared off where it was drawn rounded, as it is for the first build after a submenu joins it. Drawn in root coordinates
// before the submenu.
function void Prog__MenuJoinFills(const Prog_MenuJoin *join, u32 parentShape, f32 opacity, f32 radius, const Prog_Metrics *m)
{
    R_Rect P = join->parent;
    f32 L = join->line, R = radius;
    UI_Vec2 origin = { UI->root->rect.x0, UI->root->rect.y0 };
    if (join->parentSquareTop && !(parentShape & join->parentShape & (R_Shape_SquareTopLeft | R_Shape_SquareTopRight))) Prog__JoinBox((R_Rect){ L - R, P.y0, L, P.y0 + R }, (R_Rect){ L - 2 * R, P.y0, L, P.y0 + 2 * R }, R, 0, join->mirror, origin, true, opacity, m);
    if (join->parentSquareBottom && !(parentShape & join->parentShape & (R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight))) Prog__JoinBox((R_Rect){ L - R, P.y1 - R, L, P.y1 }, (R_Rect){ L - 2 * R, P.y1 - 2 * R, L, P.y1 }, R, 0, join->mirror, origin, true, opacity, m);
}

// The sides where the panels touch, the line between them and the opener row's outline, as children of the submenu panel whose contents start at
// `origin`. Each piece shows the outline of a box placed so that only the lines wanted there fall inside its clip, and no two clips overlap.
function void Prog__MenuJoinLines(const Prog_MenuJoin *join, UI_Vec2 origin, f32 opacity, f32 radius, const Prog_Metrics *m)
{
    f32 b = m->stroke, band = ceilf(b), rowRadius = m->radius * 2, mirror = join->mirror, L = join->line, R = radius, outside = 4 * R;
    R_Rect P = join->parent, C = join->child, row = join->row;
    UI_SetNextOpacity(opacity);
    UI_Block *holder = Prog__JoinPiece((R_Rect){ origin.x, origin.y, origin.x, origin.y }, 0, origin, (R_Color){0}, 0);
    UI_Parent(holder) {
        b32 topLevel = fabsf(C.y0 - P.y0) < 0.5f, bottomLevel = fabsf(C.y1 - P.y1) < 0.5f;
        f32 cTop = join->topFlare, cBottom = join->bottomFlare;
        // Where the panel's edge opens for the row: at the curves, or at the row's lines, which turn into the edge as a box's corner.
        f32 openTop = cTop >= 1 ? floorf(row.y0 + b - cTop) : row.y0, openBottom = cBottom >= 1 ? ceilf(row.y1 - b + cBottom) : row.y1;
        // The panel's side: its corners, rounded or squared, and its edge, which is the line between the two.
        u32 parentShape = (join->parentSquareTop ? R_Shape_SquareTopRight : 0) | (join->parentSquareBottom ? R_Shape_SquareBottomRight : 0);
        R_Rect panelBox = { L - outside, P.y0, L, P.y1 };
        Prog__JoinBox((R_Rect){ L - R, P.y0, L, openTop }, panelBox, R, parentShape, mirror, origin, false, 1, m);
        Prog__JoinBox((R_Rect){ L - R, openBottom, L, P.y1 }, panelBox, R, parentShape, mirror, origin, false, 1, m);
        // The submenu's side: its top and bottom lines from where they meet the panel's edge, and its own edge where it goes on past the panel.
        R_Rect childBox = { L, C.y0, L + outside, C.y1 };
        u32 childShape = (join->childSquareTop ? R_Shape_SquareTopLeft : 0) | (join->childSquareBottom ? R_Shape_SquareBottomLeft : 0);
        if (!topLevel && C.y0 < P.y0) {
            Prog__JoinBox((R_Rect){ L, C.y0, L + R, P.y0 + band }, childBox, R, childShape, mirror, origin, false, 1, m);
        } else {
            Prog__JoinBox((R_Rect){ L, C.y0, L + R, C.y0 + band }, (R_Rect){ L - outside, C.y0, L + outside, C.y0 + outside }, 0, 0, mirror, origin, false, 1, m);
        }
        if (!bottomLevel && C.y1 > P.y1) {
            Prog__JoinBox((R_Rect){ L, P.y1 - band, L + R, C.y1 }, childBox, R, childShape, mirror, origin, false, 1, m);
        } else {
            Prog__JoinBox((R_Rect){ L, C.y1 - band, L + R, C.y1 }, (R_Rect){ L - outside, C.y1 - outside, L + outside, C.y1 }, 0, 0, mirror, origin, false, 1, m);
        }
        // The edge curves out of its straight part into the row's lines, as the shown tab's sides curve out into the strip's line.
        if (cTop >= 1) {
            Prog__JoinBox((R_Rect){ L - cTop, openTop, L, row.y0 + band }, (R_Rect){ L - 2 * cTop, row.y0 + b - 2 * cTop, L, row.y0 + b }, cTop, 0, mirror, origin, false, 1, m);
        }
        if (cBottom >= 1) {
            Prog__JoinBox((R_Rect){ L - cBottom, row.y1 - band, L, openBottom }, (R_Rect){ L - 2 * cBottom, row.y1 - b, L, row.y1 - b + 2 * cBottom }, cBottom, 0, mirror, origin, false, 1, m);
        }
        // Without a curve, a row's line turns into the edge as a box's corner does; level with the submenu, the top line runs straight on instead.
        b32 topCorner = cTop < 1 && !join->rowTop, bottomCorner = cBottom < 1;
        if (topCorner) Prog__JoinBox((R_Rect){ L - band, row.y0, L, row.y0 + band }, (R_Rect){ L - outside, row.y0 + b - outside, L, row.y0 + b }, 0, 0, mirror, origin, false, 1, m);
        if (bottomCorner) Prog__JoinBox((R_Rect){ L - band, row.y1 - band, L, row.y1 }, (R_Rect){ L - outside, row.y1 - b, L, row.y1 - b + outside }, 0, 0, mirror, origin, false, 1, m);
        // The row's outline, rounded at its outside end, up to the curves or corners.
        f32 topEnd = cTop >= 1 ? L - cTop : topCorner ? L - band : L, bottomEnd = cBottom >= 1 ? L - cBottom : L - band, end = MinF32(topEnd, bottomEnd);
        R_Rect rowBox = { row.x0, row.y0, L + outside, row.y1 };
        Prog__JoinBox((R_Rect){ row.x0, row.y0, end, row.y1 }, rowBox, rowRadius, 0, mirror, origin, false, 1, m);
        Prog__JoinBox((R_Rect){ end, row.y0, topEnd, row.y0 + band }, rowBox, rowRadius, 0, mirror, origin, false, 1, m);
        Prog__JoinBox((R_Rect){ end, row.y1 - band, bottomEnd, row.y1 }, rowBox, rowRadius, 0, mirror, origin, false, 1, m);
    }
}

// A menu panel's border, drawn by itself so that a joined submenu can leave gaps in it.
typedef struct Prog_MenuBorder {
    R_Rect rect;
    f32 radius, opacity;
    u32 shape;
    R_Rect gaps[Prog_MenuGapCount];
    u32 gapCount;
    f32 gapOpacity; // how much of the border still shows across the gaps, while the submenu joined there fades in
} Prog_MenuBorder;

function void Prog__MenuBorderGap(Prog_MenuBorder *border, R_Rect gap)
{
    if (border->gapCount < Prog_MenuGapCount) border->gaps[border->gapCount++] = gap;
}

function void Prog__MenuBorderDraw(const Prog_MenuBorder *border, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect, rect = border->rect;
    // Bands across the panel between the gaps' tops and bottoms, each drawn where no gap covers it.
    f32 cuts[2 * Prog_MenuGapCount + 2] = { rect.y0, rect.y1 };
    u32 cutCount = 2;
    for (u32 g = 0; g < border->gapCount; ++g) {
        cuts[cutCount++] = MinF32(MaxF32(border->gaps[g].y0, rect.y0), rect.y1);
        cuts[cutCount++] = MinF32(MaxF32(border->gaps[g].y1, rect.y0), rect.y1);
    }
    for (u32 i = 1; i < cutCount; ++i) for (u32 j = i; j > 0 && cuts[j - 1] > cuts[j]; --j) { f32 t = cuts[j]; cuts[j] = cuts[j - 1]; cuts[j - 1] = t; }
    for (u32 band = 0; band + 1 < cutCount; ++band) {
        f32 y0 = cuts[band], y1 = cuts[band + 1];
        if (y1 - y0 <= 0) continue;
        f32 spans[4 * Prog_MenuGapCount + 2] = { rect.x0, rect.x1 };
        u32 spanCount = 2;
        for (u32 g = 0; g < border->gapCount; ++g) {
            R_Rect gap = border->gaps[g];
            if (gap.y0 > y0 || gap.y1 < y1) continue;
            // Cut the gap's columns out of each span.
            f32 kept[4 * Prog_MenuGapCount + 2];
            u32 keptCount = 0;
            for (u32 s = 0; s < spanCount && keptCount + 4 <= CArrayCount(kept); s += 2) {
                if (gap.x0 > spans[s]) { kept[keptCount++] = spans[s]; kept[keptCount++] = MinF32(gap.x0, spans[s + 1]); }
                if (gap.x1 < spans[s + 1]) { kept[keptCount++] = MaxF32(gap.x1, spans[s]); kept[keptCount++] = spans[s + 1]; }
            }
            spanCount = keptCount;
            for (u32 k = 0; k < keptCount; ++k) spans[k] = kept[k];
        }
        // What the gaps cut out still shows, as faint as the joined submenu is not yet there.
        f32 cut[4 * Prog_MenuGapCount + 4];
        u32 cutSpans = 0;
        if (border->gapOpacity > 0) {
            f32 at = rect.x0;
            for (u32 s = 0; s <= spanCount; s += 2) {
                f32 end = s < spanCount ? spans[s] : rect.x1;
                if (end > at) { cut[cutSpans++] = at; cut[cutSpans++] = end; }
                if (s < spanCount) at = spans[s + 1];
            }
        }
        for (u32 s = 0; s < spanCount + cutSpans; s += 2) {
            b32 faint = s >= spanCount;
            f32 x0 = faint ? cut[s - spanCount] : spans[s], x1 = faint ? cut[s - spanCount + 1] : spans[s + 1];
            if (x1 - x0 <= 0) continue;
            UI_SetNextFloatingOffset((UI_Vec2){ x0 - view.x0, y0 - view.y0 });
            UI_SetNextPrefWidth(UI_Pixels(x1 - x0));
            UI_SetNextPrefHeight(UI_Pixels(y1 - y0));
            UI_Block *clip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_Parent(clip) {
                UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - x0, rect.y0 - y0 });
                UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
                UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
                UI_SetNextCornerRadius(border->radius);
                UI_SetNextShape(border->shape);
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextOpacity(border->opacity * (faint ? border->gapOpacity : 1));
                UI_SetNextColors((UI_Colors){ .border = Prog_CurrentTheme()->tabBorder });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
            }
        }
    }
}

// The quick actions' icons.
function String Prog_QuickActionIcon(u32 action)
{
    const String icons[Prog_QuickAction_Count] = { Icon_Scissors, Icon_Copy, Icon_TextCursorInput, Icon_Trash2 };
    return action < Prog_QuickAction_Count ? icons[action] : (String){0};
}

// The quick actions' row of the selection's menu, `y` down inside its padding and `width` across: buttons for cut, copy, rename and delete,
// each running the command for the selection and closing the menu, with a line between it and the items under it.
function void Prog__QuickActions(Prog_State *state, f32 y, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 line = m->separator, gap = floorf(4.0f * m->scale + 0.5f), buttonWidth = floorf(MinF32(width / (f32)Max(state->quickCount, 1u), Prog__ToolbarButtonWidth(m) * 1.6f));
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Block *row = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(row) {
        for (u32 k = 0; k < state->quickCount; ++k) {
            u32 action = state->quickOrder[k];
            UI_Interaction press = Prog__TextButton(StrFormat(&state->frameArena, "QuickAction/%u", action), Prog_QuickActionIcon(action), m->icons, UI_Pixels(buttonWidth), height, 0,
                                                    theme->icon, theme->text, theme->iconDisabled, Prog_CommandAvailable(state, Prog_QuickActionCommands[action]), m);
            // Its command's name and hotkeys, drawn over the menu as the tips of a menu's own buttons are.
            Prog__DescribeTooltip(state, Prog_QuickActionCommands[action], (String){0});
            if (state->tooltipKey == UI->parent->last->key) state->tooltipAbove = true;
            if (press.clicked) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, press.clickOrder);
                Prog_QueueCommand(state, Prog_QuickActionCommands[action], action == Prog_QuickAction_Copy, 0, press.clickOrder);
            }
        }
    }
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y + height + gap });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(line));
    UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// A system menu item that runs a Lantern command, as one, so that it shows the command's hotkeys and a choice its ring; NULL for the rest.
function const Prog_MenuCommand *Prog__OwnMenuCommand(const P_MenuItem *item, Prog_MenuCommand *own)
{
    if (item->action != P_MenuAction_Command) return NULL;
    *own = (Prog_MenuCommand){ .kind = (u16)item->id, .label = item->label, .checked = item->isDefault, .toggle = item->choice, .radio = item->choice };
    return own;
}

// The Lantern command that does what a system menu's verb does, whose hotkeys its row shows; None for the rest.
function Prog_CommandKind Prog__VerbCommand(String verb)
{
    if (StrIsEqual(verb, S("cut"))) return Prog_CommandKind_CutSelection;
    if (StrIsEqual(verb, S("copy"))) return Prog_CommandKind_CopySelection;
    if (StrIsEqual(verb, S("paste"))) return Prog_CommandKind_Paste;
    if (StrIsEqual(verb, S("delete"))) return Prog_CommandKind_Trash;
    if (StrIsEqual(verb, S("rename"))) return Prog_CommandKind_Rename;
    return Prog_CommandKind_None;
}

// One menu level as a floating panel, kept inside the window.
// Sets `child` when one of its items has its submenu open.
function b32 Prog__MenuPanel(Prog_State *state, u32 level, Prog_MenuPlace place, const Prog_Metrics *m, Prog_MenuPlace *child, Prog_MenuBorder *border,
                             Prog_MenuBorder *parentBorder)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // With inline submenus, the top level holds the open submenus' items too, each as deep as `depths` says.
    b32 flat = level == 0 && Prog_MenuInline(state);
    u32 room = flat ? Prog_MenuInlineRoom(state) : Max(place.count, 1u);
    u32 *visible = ArenaPushArray(&state->frameArena, room, u32);
    u8 *depths = ArenaPushArray(&state->frameArena, room, u8);
    String filter = Prog_MenuFilter(state, level);
    u32 shown = flat ? Prog_MenuInlineVisible(state, visible, depths) : Prog_MenuVisible(&state->menu, place.first, place.count, filter, visible);
    f32 indent = floorf(24.0f * m->scale + 0.5f);
    // The system menu's top level has its search field over the items, and stays open with nothing found.
    b32 search = level == 0 && !state->menuCommands;
    if (!shown && !search) {
        if (parentBorder) Prog__MenuBorderDraw(parentBorder, m);
        if (level > 0 && level - 1 < CArrayCount(state->menuSquare)) state->menuSquare[level - 1] = 0;
        return false;
    }
    // Rows inset from the panel edge, an icon column that every label lines up after, and hairline separators that lie on the boundary
    // between two rows rather than taking room of their own.
    f32 itemHeight = m->row, line = m->separator, separatorHeight = 0, pad = floorf(6.0f * m->scale + 0.5f);
    // Lantern's own menus show each hotkey in a chip and toggles as a box at the end.
    f32 chipGap = floorf(3.2f * m->scale + 0.5f);
    f32 box = floorf(16.0f * m->scale + 0.5f);
    Prog_HotkeyChip *chips = ArenaPushArray(&state->frameArena, Max(shown, 1u) * 3, Prog_HotkeyChip);
    u32 *chipCounts = ArenaPushArray(&state->frameArena, Max(shown, 1u), u32);
    u16 *chipKinds = ArenaPushArray(&state->frameArena, Max(shown, 1u), u16);
    f32 iconLeft = floorf(7.0f * m->scale + 0.5f), iconColumn = (f32)state->iconSize + floorf(8.0f * m->scale + 0.5f);
    // The search field is a band across the top in the inner color, over a line and a little room before the items.
    f32 fieldInset = floorf(2.4f * m->scale + 0.5f), fieldHeight = floorf(30.4f * m->scale + 0.5f);
    f32 searchHeight = search ? fieldInset + fieldHeight + line + floorf(4.0f * m->scale + 0.5f) - pad : 0;
    // The selection's menu can have a row of buttons for its commonest commands, at its edge by the pointer, over a line.
    b32 quick = search && state->menuQuick && state->quickCount;
    f32 quickButton = Prog__ToolbarButtonHeight(m) + floorf(4.0f * m->scale + 0.5f), quickHeight = quick ? quickButton + line + floorf(4.0f * m->scale + 0.5f) : 0;
    // The widest row's label and its chips together, rather than the longest label and the most chips of any rows.
    f32 rowWidth = 0, height = 2 * pad + searchHeight + quickHeight;
    b32 anySubmenu = false;
    for (u32 i = 0; i < shown; ++i) {
        const P_MenuItem *item = Prog_MenuItemAt(state, visible[i]);
        height += item->separator ? separatorHeight : itemHeight;
        f32 labelWidth = R_TextWidth(m->font, item->label) + depths[i] * indent, hotkeyWidth = 0;
        anySubmenu |= item->childCount != 0;
        if (!item->separator) {
            // A system item shows the hotkeys of the Lantern command that does the same.
            Prog_MenuCommand own;
            const Prog_MenuCommand *command = state->menuCommands ? &state->menuCommands[visible[i]] : Prog__OwnMenuCommand(item, &own);
            u32 mouse = command && command->mouse.length ? 1 : 0;
            if (mouse) chips[i * 3] = (Prog_HotkeyChip){ .text = command->mouse, .slot = UINT8_MAX };
            Prog_CommandKind kind = command ? (Prog_CommandKind)(command->hotkeysOf ? command->hotkeysOf : command->kind) : Prog__VerbCommand(item->verb);
            chipKinds[i] = (u16)kind;
            chipCounts[i] = mouse + (kind ? Prog_HotkeyChips(&state->frameArena, state, kind, chips + i * 3 + mouse, 3 - mouse) : 0);
            f32 end = command && command->toggle ? box + m->gap : 0;
            for (u32 c = 0; c < chipCounts[i]; ++c) end += Prog__HotkeyChipWidth(&chips[i * 3 + c], m) + chipGap;
            if (end > 0) hotkeyWidth = end + m->inset - floorf(5.6f * m->scale + 0.5f);
        }
        rowWidth = MaxF32(rowWidth, labelWidth + hotkeyWidth);
    }
    f32 arrow = anySubmenu ? m->line * 1.5f : 0;
    // A system menu's top level has a star on its highlighted row, for pinning the item to the top.
    b32 pins = level == 0 && !state->menuCommands;
    f32 star = pins ? floorf(24.0f * m->scale + 0.5f) : 0;
    R_Rect view = UI->root->rect;
    // A menu taller than the window fits it and scrolls, with a bar in a gutter on the right; one with inline submenus keeps where it opened, below which
    // it has the room.
    b32 placedBefore = flat && state->menuTopSerial == state->menuSerial + 1;
    f32 limit = placedBefore ? view.y1 - state->menuTop : view.y1 - view.y0;
    // The top level of a menu at the pointer opens to its left where it has no room to the right, and up from it where it has none below,
    // so that its first items stay by the pointer; where neither side has the room, it takes the side with more, which it fills and scrolls.
    b32 flips = level == 0 && state->menuFlips && state->menuRight <= 0 && !flat, upward = false;
    if (flips) {
        f32 roomBelow = view.y1 - place.y, roomAbove = state->menuAbove - view.y0;
        upward = height > roomBelow && roomAbove > roomBelow;
        limit = MinF32(limit, upward ? roomAbove : roomBelow);
    }
    b32 scrolls = height > limit;
    if (flips) height = MinF32(height, limit);
    f32 gutter = scrolls ? Prog__ScrollGutter(m) : 0;
    // Wide enough for the search field's hint beside its two buttons, a little apart from them.
    f32 fieldWidth = search ? iconLeft + iconColumn + R_TextWidth(m->font, Tr("Select a system command...")) + floorf(8.0f * m->scale + 0.5f) + 2 * Prog__ToolbarButtonWidth(m) + 2 * pad : 0;
    f32 width = floorf(MinF32(MaxF32(MaxF32(rowWidth + iconLeft + iconColumn + m->inset + arrow + star + 2 * pad, fieldWidth), m->line * 12), m->line * 36)) + gutter;
    if (flat) width = floorf(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuWidth/%u", state->menuSerial)), width, width) + 0.5f);
    f32 x = level == 0 && state->menuRight > 0 ? state->menuRight - width : place.x, y = place.y;
    // Submenus open to the right of their item, or to the left when there is no room; a menu pushed in from the right edge keeps a margin.
    // A submenu sits against its opener's panel, on the side the menus have been opening to while there is room, so that it does not cover the
    // panel before.
    if (flips && x + width > view.x1 && x - width >= view.x0) x = MinF32(x - width, view.x1 - width);
    else if (place.leftward && x - place.openerWidth - width >= view.x0) x -= place.openerWidth + width;
    else if (x + width > view.x1) x = place.openerWidth > 0 ? x - place.openerWidth - width : view.x1 - width - floorf(4.0f * m->scale + 0.5f);
    if (upward) y = state->menuAbove - MinF32(height, limit);
    // An end of a submenu near the same end of its opener's panel goes level with it, rather than leave a step too short to curve into.
    R_Rect parent = place.openerPanel;
    b32 opened = level > 0 && place.opener.y1 > place.opener.y0;
    f32 snap = floorf(10.0f * m->scale + 0.5f) + Prog__MenuFlare(m);
    if (opened && y > parent.y0 && y - parent.y0 < snap) y = parent.y0;
    f32 bottomStep = parent.y1 - (y + height);
    if (opened && fabsf(bottomStep) > 0 && fabsf(bottomStep) < snap && y + bottomStep <= place.opener.y0 && y + bottomStep >= view.y0) y += bottomStep;
    if (y + height > view.y1) y = view.y1 - height;
    x = floorf(MaxF32(view.x0, x));
    y = floorf(MaxF32(view.y0, y));
    // A new panel fades in while its rows spread from a little closer together to their place.
    UI_Key revealKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuReveal/%u/%u", level, place.first));
    f32 reveal = Prog__PopupReveal(revealKey);
    itemHeight *= 0.9f + 0.1f * reveal;
    height = 2 * pad + searchHeight + quickHeight;
    for (u32 i = 0; i < shown; ++i) height += Prog_MenuItemAt(state, visible[i])->separator ? separatorHeight : itemHeight;
    // On whole pixels, for a joined submenu's lines to meet its edges exactly.
    height = floorf(MinF32(height, flips ? limit : view.y1 - view.y0) + 0.5f);
    if (upward) y = floorf(MaxF32(view.y0, MinF32(state->menuAbove - height, view.y1 - height)));
    // Inline, the menu grows and shrinks with the submenus opening in it, as its rows slide.
    if (flat) {
        // It stays where it opened, and once it reaches the window's bottom its rows scroll.
        if (state->menuTopSerial != state->menuSerial + 1) {
            state->menuTop = y;
            state->menuTopSerial = state->menuSerial + 1;
        }
        y = state->menuTop;
        height = floorf(MinF32(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuHeight/%u", state->menuSerial)), height, height), view.y1 - y) + 0.5f);
    }
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(revealKey, S("Fade")));

    f32 radius = floorf(10.0f * m->scale + 0.5f);
    b32 joinRight = opened && fabsf(x - parent.x1) < 0.5f;
    b32 joinLeft = opened && fabsf(x + width - parent.x0) < 0.5f;
    if (level < CArrayCount(state->menuApart)) state->menuApart[level] = !joinRight && !joinLeft;
    Prog_MenuJoin join = {0};
    R_Rect rect = { x, y, x + width, y + height };
    *border = (Prog_MenuBorder){ .rect = rect, .radius = radius, .opacity = opacity };
    // The corners a joined submenu squares off on this panel, as it found them in the last build: the panel is drawn before its submenu is placed.
    u32 squared = level < CArrayCount(state->menuSquare) ? state->menuSquare[level] : 0;
    if (joinRight || joinLeft) {
        join = Prog__MenuJoinShape(place.opener, parent, rect, joinLeft, radius, m);
        Prog__MenuBorderGap(border, join.childGap);
        Prog__MenuBorderGap(parentBorder, join.parentGap);
        parentBorder->gapOpacity = 1 - opacity;
    }
    border->shape = join.childShape | squared;
    if (level > 0 && level - 1 < CArrayCount(state->menuSquare)) state->menuSquare[level - 1] = join.parentShape;
    if (parentBorder && !joinRight && !joinLeft) {
        // Apart from its opener's panel, a submenu covers that panel's border.
        Prog__MenuBorderDraw(parentBorder, m);
    }
    // A submenu joined on its left casts no shadow over its opener's panel, which it is one with, but does around it: the shadow is drawn in the
    // parts of the view beside, above and below that panel.
    if (joinLeft) {
        R_Rect parts[3] = { { view.x0, view.y0, parent.x0, view.y1 }, { parent.x0, view.y0, view.x1, parent.y0 }, { parent.x0, parent.y1, view.x1, view.y1 } };
        for (u32 p = 0; p < CArrayCount(parts); ++p) {
            if (parts[p].x1 <= parts[p].x0 || parts[p].y1 <= parts[p].y0) continue;
            UI_SetNextFloatingOffset((UI_Vec2){ parts[p].x0 - view.x0, parts[p].y0 - view.y0 });
            UI_SetNextPrefWidth(UI_Pixels(parts[p].x1 - parts[p].x0));
            UI_SetNextPrefHeight(UI_Pixels(parts[p].y1 - parts[p].y0));
            UI_Block *shade = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_Parent(shade) Prog__DropShadow(x - parts[p].x0, y - parts[p].y0, width, height, radius, opacity, m);
        }
    } else {
        Prog__DropShadow(x - view.x0, y - view.y0, width, height, radius, opacity, m);
    }
    if (joinRight || joinLeft) Prog__MenuJoinFills(&join, parentBorder->shape, opacity, radius, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextOpacity(opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ x - view.x0, y - view.y0 });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextShape(border->shape);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu });
    // Clickable so that clicks on the padding do not reach the catcher behind it, nor right clicks what is under it.
    // A submenu is not clipped, for its join to reach into its opener's panel. The border is drawn after whatever joins the panel.
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuPanel/%u", level)),
                                         UI_Flag_Floating | UI_Flag_DrawBackground | (level ? 0 : UI_Flag_Clip) | UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable);
    if (level < CArrayCount(state->menuRects)) {
        state->menuRects[level] = panel->rect;
        if (level + 1 < CArrayCount(state->menuRects)) state->menuRects[level + 1] = (R_Rect){0};
    }
    b32 result = false;
    f32 itemY = y + pad;
    UI_Parent(panel) {
        if (joinRight || joinLeft) Prog__MenuJoinLines(&join, (UI_Vec2){ x + pad, y + pad }, 1, radius, m);
        if (search) {
            // Inside the border, round at the top along the box's corners and square where it meets the line.
            // One box, so that a translucent tint is not laid twice; its top corners follow the panel's, squared where a submenu squares those.
            f32 bandX = fieldInset - pad, bandY = fieldInset - pad, bandWidth = width - 2 * fieldInset;
            UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY });
            UI_SetNextPrefWidth(UI_Pixels(bandWidth));
            UI_SetNextPrefHeight(UI_Pixels(fieldHeight));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ pad - fieldInset, 0, pad - fieldInset, 0 });
            UI_SetNextCornerRadius(MaxF32(0, radius - fieldInset));
            UI_SetNextShape(R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight | (border->shape & (R_Shape_SquareTopLeft | R_Shape_SquareTopRight)));
            UI_SetNextColors((UI_Colors){ .background = theme->inner });
            UI_Block *field = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            UI_Parent(field) {
                Prog__Spacer(UI_Pixels(iconLeft), UI_Pixels(fieldHeight));
                Prog__SearchIcon(iconColumn, fieldHeight, theme->textDim, 0, 0, m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(fieldHeight));
                UI_Block *text = UI_AddBlock(UI_Flag_Clip);
                UI_Parent(text) {
                    if (!state->menuSearch.length) {
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((fieldHeight - m->line) * 0.5f) });
                        UI_SetNextPrefHeight(UI_Pixels(m->line));
                        UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                        UI_SetNextText(Tr("Select a system command..."));
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                    }
                    Prog__EditContents(&state->menuSearch, 0, floorf((fieldHeight - m->line) * 0.5f), true, m);
                }
                // A pencil opens the menu editor in its place, a little apart from the text; a little smaller than the icons, as it fills more of
                // its square than the cross beside it.
                Prog__Spacer(UI_Pixels(floorf(8.0f * m->scale + 0.5f)), UI_Pixels(fieldHeight));
                UI_Interaction pencil = Prog__TextButton(S("MenuEditOpen"), Icon_Pencil, m->iconsMedium, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0, theme->icon, theme->text,
                                                         theme->iconDisabled, true, m);
                if (pencil.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditOpen, 0, 0, pencil.clickOrder);
                Prog__PopupTooltip(state, Tr("Edit menu: hide items and change their order"));
                // A button at its end closes the menu, in the middle of the field's height and as far from its end as from its top.
                UI_Interaction close = Prog__CloseButton(S("MenuSearchClose"), m);
                if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, close.clickOrder);
                Prog__Spacer(UI_Pixels(MaxF32(0, floorf((fieldHeight - Prog__ToolbarButtonHeight(m)) * 0.5f) - (pad - fieldInset))), UI_Pixels(fieldHeight));
            }
            UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY + fieldHeight });
            UI_SetNextPrefWidth(UI_Pixels(bandWidth));
            UI_SetNextPrefHeight(UI_Pixels(line));
            UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            Prog__Spacer(UI_Flex(), UI_Pixels(searchHeight));
            itemY += searchHeight;
        }
        // Always under the search field, whichever way the menu opened, so that the buttons are where the hand expects them.
        if (quick) {
            Prog__QuickActions(state, searchHeight, width - 2 * pad, quickButton, m);
            Prog__Spacer(UI_Flex(), UI_Pixels(quickHeight));
            itemY += quickHeight;
        }
        // The rows, in a list of their own under the search field, which scrolls when they do not fit.
        String listName = StrFormat(&state->frameArena, "MenuList/%u/%u/%u", state->menuSerial, level, place.first);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, height - 2 * pad - searchHeight - quickHeight)));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, gutter, 0 });
        UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, listName), UI_Flag_Clip | (scrolls ? UI_Flag_Scrollable : 0));
        // Rows are keyed by their item rather than their place and each slides to where it now is, so that one pinned to the top travels up over
        // the others while they move down to make room for it.
        UI_Key *keys = ArenaPushArray(&state->frameArena, Max(shown, 1u), UI_Key);
        f32 *placed = ArenaPushArray(&state->frameArena, Max(shown, 1u), f32), *slid = ArenaPushArray(&state->frameArena, Max(shown, 1u), f32);
        // Inline, each row of an open submenu goes by the item it opened under, the row before it one less deep.
        u32 *owners = ArenaPushArray(&state->frameArena, Max(shown, 1u), u32);
        f32 rowsHeight = 0, rowWidth = width - 2 * pad - gutter;
        for (u32 i = 0; i < shown; ++i) {
            const P_MenuItem *item = Prog_MenuItemAt(state, visible[i]);
            owners[i] = UINT32_MAX;
            for (u32 j = i; depths[i] && j-- > 0;) if (depths[j] < depths[i]) { owners[i] = j; break; }
            // A line goes by the row above it; a menu may hold one command twice, so each copy has a number of its own.
            u32 copy = 0;
            for (u32 j = 0; j < i; ++j) {
                const P_MenuItem *other = Prog_MenuItemAt(state, visible[j]);
                copy += other->id == item->id && StrIsEqual(other->label, item->label);
            }
            String identity = StrFormat(&state->frameArena, "Menu/%u/%u/%S/%u", level, item->id, item->label, copy);
            keys[i] = item->separator && i ? UI_KeyFromStr(keys[i - 1], S("Line")) : UI_KeyFromStr(0, identity);
            placed[i] = rowsHeight;
            rowsHeight += item->separator ? separatorHeight : itemHeight;
        }
        for (u32 i = 0; i < shown; ++i) {
            // The rows of a submenu that opens start drawn up under its item by all their height, and slide down with the rows after them.
            f32 start = placed[i];
            if (owners[i] != UINT32_MAX) {
                u32 owner = owners[i], end = owner + 1;
                while (end < shown && depths[end] > depths[owner]) ++end;
                start -= (end < shown ? placed[end] : rowsHeight) - placed[owner] - itemHeight;
            }
            slid[i] = UI_Animate(UI_KeyFromStr(keys[i], S("Y")), placed[i], start);
        }
        UI_Parent(list) for (u32 pass = 0; pass < 2; ++pass) for (u32 i = 0; i < shown; ++i) {
            // The row just pinned or unpinned is drawn last, over those it passes on its way.
            // Each row goes in the list again, out of the clip the one before may have gone in.
            UI_PopParent(list);
            u32 index = visible[i];
            const P_MenuItem *item = Prog_MenuItemAt(state, index);
            b32 moving = level == 0 && state->menuMoved.length && StrIsEqual(item->label, state->menuMoved) && fabsf(slid[i] - placed[i]) > 0.5f;
            if (moving != (pass == 1)) continue;
            // Rounded rather than floored, or a row easing down sits a pixel short through the tail of the ease and then jumps.
            f32 rowY = floorf(slid[i] - list->scrollShown.y + 0.5f);
            // A submenu's rows show only below the item they opened under, out of which they slide; each is drawn in a clip from there down.
            if (owners[i] != UINT32_MAX) {
                // A line on the item's bottom edge shows whole, half of it above the edge.
                f32 from = floorf(slid[owners[i]] - list->scrollShown.y + 0.5f) + itemHeight - (item->separator ? ceilf(line * 0.5f) : 0);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, from });
                UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, height - from)));
                UI_Block *below = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
                UI_PushParent(below);
                rowY -= from;
            }
            if (item->separator) {
                // A line on the boundary of the rows around it, left out next to a row its submenu joins, whose outline takes its place.
                b32 joinedNext = false;
                for (u32 side = 0; side < 2; ++side) {
                    if (side ? i + 1 >= shown : i == 0) continue;
                    u32 next = visible[side ? i + 1 : i - 1];
                    joinedNext |= level < state->menuDepth && state->menuPath[level] == next && level + 1 < CArrayCount(state->menuApart) && !state->menuApart[level + 1];
                }
                if (joinedNext) continue;
                UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY - floorf(line * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                continue;
            }
            b32 enabled = !item->disabled || item->childCount;
            UI_Key key = keys[i];
            // Moving the mouse onto an item decides the highlight and which submenu is open, as in native menus; the keyboard takes over until the mouse moves to another item.
            // Rows sliding under a still pointer do not take the highlight from the keyboard's or the pinned row's.
            // Inline, pointing only lights an item; a click opens its submenu.
            if (enabled && UI->hotKey == key && state->menuPointerMoved) {
                state->menuHighlight = index;
                state->menuDepth = level;
                if (item->childCount && level < CArrayCount(state->menuPath) && !flat) {
                    state->menuPath[level] = index;
                    state->menuDepth = level + 1;
                }
            }
            b32 open = !flat && level < state->menuDepth && state->menuPath[level] == index;
            b32 expanded = flat && item->childCount && Prog_MenuIsExpanded(state, index);
            // The row on its way covers those it passes in the menu's own color, unlit until it is in place.
            b32 highlighted = enabled && !moving && (open || state->menuHighlight == index);
            // The row whose submenu joins it is outlined by the submenu rather than lit.
            b32 joined = open && level + 1 < CArrayCount(state->menuApart) && !state->menuApart[level + 1];
            UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY });
            UI_SetNextPrefWidth(UI_Pixels(rowWidth));
            UI_SetNextPrefHeight(UI_Pixels(itemHeight));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ iconLeft, 0, 0, 0 });
            UI_SetNextCornerRadius(m->radius * 2);
            UI_SetNextColors((UI_Colors){ .background = moving ? Prog__ReadableFill() : theme->selection });
            UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_Floating | ((highlighted && !joined) || moving ? UI_Flag_DrawBackground : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
            // A highlight the keyboard moved scrolls into sight; the rows' places are the last layout's, in the list's content.
            // A first frame has no layout yet to go by, so it waits for the next.
            if (scrolls && state->menuReveal && state->menuHighlight == index && state->menuDepth == level && row->rect.y1 > row->rect.y0 && list->rect.y1 > list->rect.y0) {
                f32 top = row->rect.y0 - list->rect.y0 + list->scrollShown.y, room = list->rect.y1 - list->rect.y0;
                if (top < list->scrollOffset.y) list->scrollOffset.y = top;
                if (top + itemHeight > list->scrollOffset.y + room) list->scrollOffset.y = top + itemHeight - room;
                state->menuReveal = false;
            }
            UI_Interaction interaction = UI_InteractionFromBlock(row);
            if (interaction.clicked && !item->childCount) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, index, 0, interaction.clickOrder);
            } else if (interaction.clicked && flat) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuExpand, index, 0, interaction.clickOrder);
            }
            UI_Parent(row) {
                // Looked up as it is drawn, as a full icon atlas can give its cell to another.
                const Prog_Icon *icon = Prog_ImageIcon(state, item->icon);
                Prog_MenuCommand own;
                const Prog_MenuCommand *command = state->menuCommands ? &state->menuCommands[index] : Prog__OwnMenuCommand(item, &own);
                R_Color color = !enabled ? theme->textDim : command && command->danger ? theme->danger : theme->text;
                // An open submenu's items sit in from its item's.
                if (depths[i]) Prog__Spacer(UI_Pixels(depths[i] * indent), UI_Pixels(itemHeight));
                UI_SetNextPrefWidth(UI_Pixels(iconColumn));
                UI_SetNextPrefHeight(UI_Pixels(itemHeight));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                if (icon) UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, enabled ? (R_Color){ 1, 1, 1, 1 } : (R_Color){ 1, 1, 1, 0.4f });
                // A glyph of its own, or a check for the chosen one of a set.
                String glyph = command && command->icon.length ? command->icon : command && item->isDefault && !command->toggle ? Icon_Check : (String){0};
                if (!icon && glyph.length) {
                    UI_SetNextFont(m->icons);
                    UI_SetNextColors((UI_Colors){ .text = !enabled ? theme->iconDisabled : command->danger ? color : highlighted || !command->icon.length ? theme->text : theme->icon });
                    UI_SetNextText(glyph);
                }
                UI_AddBlock(icon ? UI_Flag_DrawImage : glyph.length ? UI_Flag_DrawText : 0);
                Prog__Label(item->label, UI_Flex(), itemHeight, 0, color, 0);
                // The star pins the item to the top of the system's menus, or unpins it; a pinned one shows it lit.
                b32 pinned = pins && Prog_MenuPinned(state, item->label);
                if (pins && !item->childCount && (highlighted || pinned)) {
                    UI_Interaction pin = Prog__TextButton(StrFormat(&state->frameArena, "MenuPin/%u/%u", item->id ? item->id : index, i), Icon_Star, m->icons, UI_Pixels(star), itemHeight, 0,
                                                          pinned && !highlighted ? theme->textMatch : theme->text, pinned && !highlighted ? theme->textMatch : theme->text, theme->iconDisabled, true, m);
                    if (pin.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuPinToggle, index, 0, pin.clickOrder);
                } else if (pins) {
                    Prog__Spacer(UI_Pixels(star), UI_Pixels(itemHeight));
                }
                for (u32 c = 0; c < chipCounts[i]; ++c) {
                    Prog__HotkeyChipButton(state, StrFormat(&state->frameArena, "Menu/%u", index), (Prog_CommandKind)chipKinds[i], &chips[i * 3 + c], itemHeight, highlighted, m);
                    Prog__Spacer(UI_Pixels(chipGap), UI_Pixels(itemHeight));
                }
                if (command && command->toggle) {
                    Prog__Spacer(UI_Pixels(m->gap - chipGap), UI_Pixels(itemHeight));
                    UI_SetNextPrefWidth(UI_Pixels(box));
                    UI_SetNextPrefHeight(UI_Pixels(itemHeight));
                    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *slot = UI_AddBlock(0);
                    UI_Parent(slot) if (command->radio) {
                        // One of a few choices: a ring, with a dot in the one chosen.
                        R_Color ring = item->isDefault || highlighted ? theme->text : theme->tabBorder, dot = theme->text;
                        if (!enabled) { ring.a *= 0.5f; dot.a *= 0.5f; }
                        UI_SetNextPrefWidth(UI_Pixels(box));
                        UI_SetNextPrefHeight(UI_Pixels(box));
                        UI_SetNextCornerRadius(box * 0.5f);
                        UI_SetNextBorderThickness(m->stroke);
                        UI_SetNextColors((UI_Colors){ .border = ring });
                        UI_Block *circle = UI_AddBlock(UI_Flag_DrawBorder);
                        f32 inner = floorf(box * 0.45f + 0.5f);
                        if (item->isDefault) UI_Parent(circle) {
                            UI_SetNextFloatingOffset((UI_Vec2){ floorf((box - inner) * 0.5f), floorf((box - inner) * 0.5f) });
                            UI_SetNextPrefWidth(UI_Pixels(inner));
                            UI_SetNextPrefHeight(UI_Pixels(inner));
                            UI_SetNextCornerRadius(inner * 0.5f);
                            UI_SetNextColors((UI_Colors){ .background = dot });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                    } else {
                        UI_SetNextPrefWidth(UI_Pixels(box));
                        UI_SetNextPrefHeight(UI_Pixels(box));
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
                        UI_SetNextBorderThickness(m->stroke);
                        UI_SetNextFont(m->iconsSmall);
                        // A box that cannot be changed shows dimmed.
                        R_Color fill = theme->selection, mark = theme->text;
                        if (!enabled) { fill.a *= 0.4f; mark.a *= 0.5f; }
                        UI_SetNextColors((UI_Colors){ .background = fill, .border = highlighted ? theme->text : theme->tabBorder, .text = mark });
                        UI_SetNextText(Icon_Check);
                        UI_AddBlock(item->isDefault ? UI_Flag_DrawBackground | UI_Flag_DrawText | (highlighted ? UI_Flag_DrawBorder : 0) : UI_Flag_DrawBorder);
                    }
                }
                if (command || chipCounts[i]) Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(itemHeight));
                if (item->childCount) Prog__Icon(Prog__FoldGlyph(key, expanded), arrow, itemHeight, highlighted ? theme->text : theme->icon, 0.5f, m);
            }
            if (open) {
                // The submenu starts level with its row, the row's top line running on as its own.
                b32 laidOut = row->rect.y1 > row->rect.y0, inSight = laidOut && row->rect.y0 >= list->rect.y0 - 0.5f && row->rect.y1 <= list->rect.y1 + 0.5f;
                *child = (Prog_MenuPlace){ item->firstChild, item->childCount, x + width, floorf(laidOut ? row->rect.y0 : itemY + placed[i]), width,
                                           inSight ? row->rect : (R_Rect){0}, (R_Rect){ x, y, x + width, y + height }, opened && x + width <= parent.x0 + 0.5f };
                result = true;
            }
        }
        // The rows float, so the list scrolls by a stand-in as tall as they are.
        UI_Parent(list) Prog__Spacer(UI_Pixels(rowWidth), UI_Pixels(rowsHeight));
        // Faded out while a submenu is open, which may join the panel across it.
        f32 bar = scrolls ? UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "%S/Bar", listName)), result ? 0.0f : 1.0f, 1) : 0;
        if (bar > 0.01f) Prog__ScrollBar(list, itemHeight, listName, bar, m);
    }
    // Over this panel, where the two borders lie on one another.
    if (joinRight || joinLeft) Prog__MenuBorderDraw(parentBorder, m);
    return result;
}

// The width of the palette and Go To in a window `view` wide: half of it, from 720 to 960 units,
// inside the margins.
function f32 Prog__PaletteWidth(f32 view, f32 margin, f32 s)
{
    return MinF32(view - 2 * margin, UI__Clamp(view * 0.5f, 720.0f * s, 960.0f * s));
}

// The keys that work a palette, in its footer: each key's chip, then what it does.
function void Prog__PaletteHints(const char *const *keys, const String *words, u32 count, f32 height, R_Color background, f32 radius, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_Block *hints = Prog__Box(UI_Flex(), UI_Pixels(height), UI_Layout_Horizontal, background, 0);
    hints->props.childrenAlignment = (UI_Vec2){ 0.5f, 0.5f };
    // At the box's bottom, round along its corners, which its clip alone would leave square.
    hints->props.cornerRadius = radius;
    hints->props.shape = R_Shape_SquareTopLeft | R_Shape_SquareTopRight;
    // The keys sit in quiet chips, flatter than the menus' hotkey chips.
    f32 chipPad = floorf(7.2f * s + 0.5f), chipHeight = floorf(16.0f * s + 0.5f);
    UI_Parent(hints) for (u32 i = 0; i < count; ++i) {
        if (keys[i]) {
            String key = StrFromCStr(keys[i]);
            UI_SetNextPrefWidth(UI_Pixels(MaxF32(R_TextWidth(m->detail, key) + 2 * chipPad, floorf(31.2f * s + 0.5f))));
            UI_SetNextPrefHeight(UI_Pixels(chipHeight));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(floorf(6.4f * s + 0.5f));
            UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * s + 0.5f)));
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder, .text = theme->textDim });
            UI_SetNextText(key);
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText);
            Prog__Spacer(UI_Pixels(floorf(1.6f * s + 0.5f)), UI_Pixels(height));
        } else {
            UI_SetNextFont(m->detail);
            Prog__LabelPadded(Prog_Tr(words[i]), UI_TextContent(), height, floorf(2.4f * s + 0.5f), floorf(12.8f * s + 0.5f), theme->textDim, 0);
        }
    }
}

// The heights of Go To's parts: the field typed in, the footer and what is left between its rows and their edges.
typedef struct Prog__GoToParts { f32 field, footer, pad; } Prog__GoToParts;
function Prog__GoToParts Prog__GoToSizes(f32 s) { return (Prog__GoToParts){ floorf(39.2f * s + 0.5f), floorf(31.2f * s + 0.5f), floorf(4.0f * s + 0.5f) }; }

// The palette's Go To mode: the path typed in a field with buttons that step back, forward and up through what was typed,
// then the recent folders and the bookmarks under titles that fold them, or what is inside the folder typed, and the keys that work it.
// In a window of its own it fills that, whose corners, edge and shadow are the system's, and stays as tall however few its rows.
function void Prog__GoTo(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 apart = state->gotoApart;
    R_Rect view = UI->root->rect;
    if (!apart) {
        UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
        UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
        UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PaletteCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
        UI_Interaction outside = UI_InteractionFromBlock(catcher);
        if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, outside.pressOrder);
    }
    u32 count;
    String folder;
    Prog_GoToItem *found = Prog_GoToMatches(state, &count, &folder);
    if (state->paletteHighlight != UINT32_MAX) state->paletteHighlight = count ? Min(state->paletteHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, row = m->row;
    Prog__GoToParts parts = Prog__GoToSizes(s);
    f32 field = parts.field, footer = parts.footer, pad = parts.pad;
    f32 top = apart ? 0 : 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f), bottom = apart ? 0 : floorf(60.0f * s + 0.5f);
    // The rows in order: each section's title, then its items unless it is folded; a folder typed shows its items alone.
    typedef struct { i32 item; i32 section; b32 ghost; } Row;
    // Typing without a separator searches, and the rows found are one list too.
    b32 searching = !folder.length && state->palette.length;
    b32 sections = !folder.length && !searching;
    Row *rows = ArenaPushArray(&state->frameArena, count + Prog_SidebarGroupMax + 1, Row);
    u32 rowCount = 0, highlightRow = 0;
    // A section with nothing in it, folded or not, has no title either.
    u64 shownRecents[Prog_ShownRecentCount];
    u64 sizes[Prog_GoToSection_Folder] = { Prog_ShownRecents(state, shownRecents), state->bookmarks.header.count, state->drives.header.count + state->serverCount, state->places.header.count };
    for (u32 n = 0; n < (sections ? Prog_SidebarGroupCount(state) : 1u); ++n) {
        u32 section = sections ? Prog_GoToSectionAt(state, n) : 0;
        u64 size = section < Prog_GoToSection_Folder ? sizes[section] : state->userGroups[section - Prog_GoToSection_Count].folders.header.count;
        if (sections && !size) continue;
        if (sections) rows[rowCount++] = (Row){ .item = -1, .section = (i32)section };
        for (u32 i = 0; i < count; ++i) {
            if (sections && found[i].section != section) continue;
            if (i == state->paletteHighlight) highlightRow = rowCount;
            rows[rowCount++] = (Row){ .item = (i32)i, .section = (i32)found[i].section };
        }
    }
    f32 room = view.y1 - view.y0 - top - bottom - field - 2 * line - footer - 2 * pad;
    // As the palette, the box reaches down to the bottom margin with the row after those that fit cut off.
    u32 visible = (u32)MaxF32(floorf((room + line) / row), 1.0f);
    // The list scrolls only as far as keeps the highlight in sight, with the title above it at the top, unless the wheel scrolled it.
    if (!state->paletteWheeled && highlightRow < state->gotoScroll + 1) state->gotoScroll = highlightRow ? highlightRow - (sections && rows[highlightRow - 1].item < 0 ? 1 : 0) : 0;
    if (!state->paletteWheeled && highlightRow >= state->gotoScroll + visible) state->gotoScroll = highlightRow - visible + 1;
    state->gotoScroll = rowCount > visible ? Min(state->gotoScroll, rowCount - visible) : 0;
    u32 first = state->gotoScroll, shown = Min(rowCount - first, visible + 1);
    // A section folding or unfolding eases while its title is in sight: its items, those it had for one folding up, show in a clip
    // `easeShown` tall, the rows after it move with it, and a box that does not fill its room grows or shrinks with it. The rows the list
    // scrolls by are the ones it has once the section is done.
    u32 easeFrom = UINT32_MAX, easeTo = 0;
    f32 easeShown = 0, easeFull = 0;
    Prog_GoToItem *ghosts = NULL;
    if (state->gotoEaseStart) {
        f32 since = (f32)(UI->nowMicroseconds - Min(state->gotoEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        u32 section = state->gotoEaseSection, title = UINT32_MAX;
        for (u32 r = 0; r < rowCount && title == UINT32_MAX; ++r) if (rows[r].item < 0 && (u32)rows[r].section == section) title = r;
        if (!UI->animate || !sections || eased > 0.999f || title == UINT32_MAX) {
            state->gotoEaseStart = 0;
        } else {
            u32 end = title + 1;
            Row *easedRows = rows;
            if (state->gotoEaseFolding) {
                // Its items as they were, listed again with it unfolded.
                b32 kept = section < Prog_GoToSection_Folder && state->gotoFolded[section];
                u32 keptGroups = state->gotoGroupsFolded, ghostCount = 0;
                if (section < Prog_GoToSection_Folder) state->gotoFolded[section] = false;
                else state->gotoGroupsFolded &= ~(1u << (section - Prog_GoToSection_Count));
                String ghostFolder = {0};
                Prog_GoToItem *all = Prog_GoToMatches(state, &ghostCount, &ghostFolder);
                if (section < Prog_GoToSection_Folder) state->gotoFolded[section] = kept;
                state->gotoGroupsFolded = keptGroups;
                ghosts = all;
                u32 ghostRows = 0;
                for (u32 i = 0; i < ghostCount; ++i) ghostRows += all[i].section == section;
                easedRows = ArenaPushArray(&state->frameArena, rowCount + ghostRows + 1, Row);
                MemCopy(easedRows, rows, (title + 1) * sizeof(Row));
                for (u32 i = 0; i < ghostCount; ++i) if (all[i].section == section) easedRows[end++] = (Row){ (i32)i, (i32)section, true };
                MemCopy(easedRows + end, rows + title + 1, (rowCount - title - 1) * sizeof(Row));
                rowCount += end - title - 1;
            } else {
                while (end < rowCount && rows[end].item >= 0) ++end;
            }
            if (title < first || title >= first + visible || end == title + 1) {
                state->gotoEaseStart = 0;
                if (state->gotoEaseFolding) rowCount -= end - title - 1;
            } else {
                UI_KeepAnimating();
                rows = easedRows;
                easeFrom = title + 1;
                easeTo = end;
                easeFull = (f32)(end - title - 1) * row - (end == rowCount ? line : 0);
                easeShown = floorf(easeFull * (state->gotoEaseFolding ? 1 - eased : eased) + 0.5f);
                shown = Min(rowCount - first, visible + 1 + (end - title - 1));
            }
        }
    }
    f32 width = apart ? view.x1 - view.x0 : floorf(Prog__PaletteWidth(view.x1 - view.x0, margin, s));
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f);
    // As the palette's, the list is as tall as its rows, or the room while they overflow it, whatever its scroll: at the end the last row
    // lines up with its bottom, the rows starting a pixel offset into the one the scroll is on.
    f32 total = (f32)rowCount * row - line - (easeFull - easeShown), inner = MinF32(total, room), most = MaxF32(0, total - inner);
    f32 pixel = MinF32((f32)first * row, most);
    u32 from = Min((u32)(pixel / row), first);
    f32 lag = pixel - (f32)from * row;
    shown = Min(rowCount - from, shown + (first - from) + 1);
    first = from;
    f32 listHeight = (apart ? room : inner) + 2 * pad;
    f32 height = field + line + listHeight + line + footer;
    // It rises into place as it opens and fades as it closes, at its own size throughout. A window of its own is there at once, whole.
    Prog__PopupLook look = apart ? (Prog__PopupLook){ 1, 1 } : Prog__PaletteLook(state, UI_KeyFromStr(0, S("GoToReveal")));
    f32 opacity = look.opacity;
    f32 radius = apart ? 0 : floorf(8.0f * s + 0.5f);
    UI_SetNextScale(look.scale);
    if (!apart) Prog__DropShadow(x, top, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(apart ? 0 : Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("GoTo")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(field));
        UI_Block *fieldClip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
        UI_Parent(fieldClip) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(field + radius));
            UI_SetNextCornerRadius(radius);
            UI_SetNextColors((UI_Colors){ .background = theme->inner });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.0f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            // The folder typed shows its own icon where the search glass is.
            const Prog_Icon *folderIcon = folder.length ? Prog_FolderIcon(state, folder) : NULL;
            f32 lead = floorf(22.4f * s + 0.5f);
            if (folderIcon) {
                UI_SetNextPrefWidth(UI_Pixels(lead));
                UI_SetNextPrefHeight(UI_Pixels(field));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextImage(folderIcon->texture, folderIcon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                // The glass sits a pixel further in than the folder's picture.
                f32 inset = floorf(0.8f * s + 0.5f);
                Prog__Spacer(UI_Pixels(inset), UI_Pixels(field));
                Prog__SearchIcon(lead - inset, field, theme->textDim, 0, 0, m);
            }
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.length) {
                    // A little past the caret.
                    UI_SetNextFloatingOffset((UI_Vec2){ floorf(3.2f * s + 0.5f), floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Open or expand a folder..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->palette, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            struct { String identity; String icon; Prog_CommandKind kind; b32 enabled; } buttons[] = {
                { S("GoToBack"), Icon_ArrowLeft, Prog_CommandKind_GoToBack, state->gotoHistoryAt > 0 },
                { S("GoToForward"), Icon_ArrowRight, Prog_CommandKind_GoToForward, state->gotoHistoryAt + 1 < state->gotoHistory.header.count },
                { S("GoToUp"), Icon_ArrowUp, Prog_CommandKind_GoToUp, folder.length != 0 },
            };
            for (u32 i = 0; i < CArrayCount(buttons); ++i) {
                UI_Interaction button = Prog__TextButton(buttons[i].identity, buttons[i].icon, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                         theme->icon, theme->text, theme->iconDisabled, buttons[i].enabled, m);
                if (button.clicked) Prog_QueueCommand(state, buttons[i].kind, 0, 0, button.clickOrder);
            }
            Prog__Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(field));
            Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
            Prog__Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(field));
            UI_Interaction close = Prog__CloseButton(S("GoToClose"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        // Room on the right for the scroll bar while there is one.
        // A section easing counts for as much as it shows, so that the scroll bar comes and goes with it.
        b32 scrolls = most > 0.5f;
        f32 bar = floorf(6.4f * s + 0.5f), gutter = scrolls ? floorf(19.2f * s + 0.5f) : floorf(6.4f * s + 0.5f);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad - floorf(lag), gutter, pad + floorf(lag) });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            UI_Block *outside = NULL;
            for (u32 r = first; r < first + shown; ++r) {
                Row at = rows[r];
                f32 face = row - line;
                // The section easing open or shut has its items in a clip as tall as it shows.
                if (r == easeFrom) outside = UI_PushParent(Prog__Box(UI_Flex(), UI_Pixels(easeShown), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip));
                if (r == easeTo && outside) {
                    UI_PopParent(outside);
                    outside = NULL;
                }
                if (at.item < 0) {
                    // A section's title, which folds it.
                    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoToSection/%d", at.section));
                    b32 folded = Prog_GoToFolded(state, (u32)at.section);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(12.0f * s + 0.5f), 0 });
                    UI_Block *title = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
                    UI_Interaction interaction = UI_InteractionFromBlock(title);
                    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GoToFold, (u64)at.section, 0, interaction.clickOrder);
                    UI_Parent(title) {
                        local_persist const String titles[] = { TrInit("Recents"), TrInit("Bookmarks"), TrInit("Storage"), TrInit("Places") };
                        const String icons[] = { Icon_Clock, Icon_Bookmark, Icon_HardDrive, Icon_Folders };
                        static_assert(CArrayCount(titles) == Prog_GoToSection_Folder, "a title for every section");
                        b32 own = at.section >= Prog_GoToSection_Count;
                        Prog__Icon(own ? Icon_FolderFilled : icons[at.section], (f32)state->iconSize + floorf(7.2f * s + 0.5f), face, theme->icon, 0, m);
                        Prog__Label(own ? state->userGroups[at.section - Prog_GoToSection_Count].name : Prog_Tr(titles[at.section]), UI_Flex(), face, 0, theme->text, 0);
                        Prog__Icon(Prog__FoldGlyph(key, !folded), floorf(m->line * 1.2f), face, theme->icon, 0.5f, m);
                    }
                    Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
                    continue;
                }
                Prog_GoToItem item = at.ghost ? ghosts[at.item] : found[at.item];
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoTo/%d/%S", at.section, item.path));
                b32 highlighted = !at.ghost && (u32)at.item == state->paletteHighlight, hot = UI->hotKey == key;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                // Section items sit in from their title; a folder's items do not.
                UI_SetNextChildrenPadding((UI_Padding){ floorf((sections ? 32.8f : 8.8f) * s + 0.5f), 0, pad, 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = theme->selection });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted ? UI_Flag_DrawBackground : 0) | (hot && !highlighted ? UI_Flag_DrawBorder : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked && !at.ghost) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, (u64)at.item, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    const Prog_Icon *icon = item.server ? NULL : item.file ? Prog_PathIcon(state, item.path, P_FileKind_File) : item.drive ? Prog_PathIcon(state, item.path, P_FileKind_Drive) : Prog_FolderIcon(state, item.path);
                    b32 faded = item.hidden && !highlighted;
                    f32 slot = (f32)state->iconSize + floorf(7.2f * s + 0.5f);
                    if (icon) {
                        UI_SetNextPrefWidth(UI_Pixels(slot));
                        UI_SetNextPrefHeight(UI_Pixels(face));
                        UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                        UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
                        UI_AddBlock(UI_Flag_DrawImage);
                    } else {
                        Prog__Icon(item.server ? Icon_Server : item.file ? Icon_File : item.drive ? Icon_HardDrive : Icon_FolderFilled, slot, face, faded ? theme->iconDisabled : theme->icon, 0, m);
                    }
                    // What was searched for shows in the match color, in the name and in the path.
                    String name = item.name.length ? item.name : Prog_PathName(state, item.path), where = item.server ? Prog_ServerShown(item.path) : Prog__GoToWhere(state, item.path), typed = Prog_EditText(&state->palette);
                    R_Color dim = highlighted ? theme->text : theme->textDim;
                    if (item.drive && item.drive->totalBytes) {
                        // A drive's fill shows under its name, as in the sidebar.
                        f32 nameWidth = R_TextWidth(m->font, name), bar = MaxF32(2.0f, floorf(4.0f * s + 0.5f));
                        f32 used = floorf(nameWidth * (f32)(item.drive->totalBytes - Min(item.drive->freeBytes, item.drive->totalBytes)) / (f32)item.drive->totalBytes);
                        f32 textTop = floorf((face - m->line - bar * 2) * 0.5f);
                        UI_SetNextPrefWidth(UI_Pixels(nameWidth));
                        UI_SetNextPrefHeight(UI_Pixels(face));
                        UI_Block *stack = UI_AddBlock(0);
                        UI_Parent(stack) {
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                            UI_SetNextPrefHeight(UI_Pixels(m->line));
                            UI_SetNextColors((UI_Colors){ .text = theme->text });
                            UI_SetNextText(name);
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + bar });
                            UI_SetNextPrefWidth(UI_Pixels(nameWidth));
                            UI_SetNextPrefHeight(UI_Pixels(bar));
                            UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->text : theme->track });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + bar });
                            UI_SetNextPrefWidth(UI_Pixels(used));
                            UI_SetNextPrefHeight(UI_Pixels(bar));
                            UI_SetNextColors((UI_Colors){ .background = theme->accent });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                    } else {
                        Prog__MarkedLabel(state, name, searching ? typed : (String){0}, m->font, face, faded ? theme->textDim : theme->text, faded, highlighted, m);
                    }
                    if (sections || searching) {
                        Prog__Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(face));
                        Prog__Icon(Icon_ChevronRight, R_TextWidth(m->icons, Icon_ChevronRight) + floorf(4.0f * s + 0.5f), face, dim, 0, m);
                        Prog__MarkedLabel(state, where, searching ? typed : (String){0}, m->detail, face, dim, faded, highlighted, m);
                    }
                }
                if (r + 1 < first + shown) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
            }
            if (outside) UI_PopParent(outside);
            if (scrolls) {
                // The scroll bar: a thumb as long as the share of the rows shown, where they are among all of them. It sits in the list's
                // padding, which moves up with the rows while they start part of a row in, so it is moved back down by as much. Dragged, as
                // the palette's.
                f32 track = listHeight - 2 * pad, thumb = MaxF32(floorf(track * inner / total), row);
                f32 wanted = Prog__ListScrollBar(state, S("GoToScrollBar"), width - pad - gutter, floorf(lag), gutter, bar, track, thumb, floorf((track - thumb) * pixel / most), pixel, total);
                if (wanted >= 0 && rowCount > visible) {
                    f32 to = wanted / MaxF32(1, track - thumb) * most;
                    state->gotoScroll = Min((u32)floorf(to / row + 0.5f), rowCount - visible);
                    state->paletteWheeled = true;
                }
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "Up", "Down", 0, "Tab", 0, "Enter", 0, "Right", 0, "Alt+E", 0, "Ctrl+Enter", 0, "Escape", 0 };
        // Shorter than the other footers' words, as Go To has more keys to name.
        local_persist const String words[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("all drives"), {0},
                                               TrInit("in panel"), {0}, TrInit("dismiss") };
        local_persist const String wordsDrives[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("places only"), {0},
                                                     TrInit("in panel"), {0}, TrInit("dismiss") };
        if (state->gotoSearching) UI_KeepAnimating();
        Prog__PaletteHints(keys, state->gotoDrives ? wordsDrives : words, CArrayCount(keys), footer, theme->background, radius, m);
    }
    if (apart && !PlatformPanelNeedsBorder()) return;
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// Go To in its own window, which it fills.
function void Prog_BuildGoTo(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->squareCorners;
    UI->reverseScroll = state->reverseScroll;
    UI->root->props.childrenPadding = (UI_Padding){0};
    Prog__GoTo(state, &metrics);
}

// That window's size on a display of `roomWidth` by `roomHeight` pixels: as wide as Go To is in a window over all of it, and two thirds as tall,
// 800 logical pixels at most, less what no whole row fits in.
function void Prog_GoToWindowSize(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale, i32 roomWidth, i32 roomHeight, i32 *width, i32 *height)
{
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    Prog__GoToParts parts = Prog__GoToSizes(scale);
    f32 chrome = parts.field + parts.footer + 2 * parts.pad + metrics.separator;
    f32 rows = MaxF32(1, floorf((MinF32((f32)roomHeight * 0.66f, 800.0f * scale) - chrome) / metrics.row));
    *width = (i32)floorf(Prog__PaletteWidth((f32)roomWidth, floorf(32.8f * scale + 0.5f), scale));
    *height = (i32)(chrome + rows * metrics.row);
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
                                           TrInit("Current"), TrInit("All"), TrInit("Standard"), TrInit("Smooth"), TrInit("Instant") };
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

function void Prog__ReleaseFontPreviews(Prog_State *state)
{
    for (u32 i = 0; i < CArrayCount(state->fontPreviews); ++i) {
        if (!state->fontPreviews[i].family) continue;
        R_FontRelease(&state->fontPreviews[i].font);
        ArenaRelease(&state->fontPreviews[i].arena);
        state->fontPreviews[i] = (typeof(state->fontPreviews[i])){0};
    }
}

// Family `family` at `pixels`, or NULL while it is not made yet or cannot be. Opening a font takes a moment, so a frame makes at most
// `*budget` of them and asks for another frame for the rest; a slot drawn this frame is never let go in it.
function const R_Font *Prog__FontPreview(Prog_State *state, u64 family, f32 pixels, u32 *budget)
{
    u32 free = UINT32_MAX;
    for (u32 i = 0; i < CArrayCount(state->fontPreviews); ++i) {
        typeof(state->fontPreviews[0]) *slot = &state->fontPreviews[i];
        if (slot->family == family + 1 && slot->pixels == pixels) {
            slot->frame = UI->frameIndex;
            return slot->made ? &slot->font : NULL;
        }
        if (slot->frame == UI->frameIndex && slot->family) continue;
        if (free == UINT32_MAX || !slot->family || (state->fontPreviews[free].family && slot->frame < state->fontPreviews[free].frame)) free = i;
    }
    if (free == UINT32_MAX) return NULL;
    if (!*budget) {
        UI->animating = true;
        return NULL;
    }
    --*budget;
    typeof(state->fontPreviews[0]) *slot = &state->fontPreviews[free];
    R_FontRelease(&slot->font);
    ArenaRelease(&slot->arena);
    *slot = (typeof(*slot)){ .family = family + 1, .frame = UI->frameIndex, .pixels = pixels };
    slot->made = R_FontCreate(&slot->arena, Prog_FontSource(state->fontNames[family]), pixels, &slot->font);
    return slot->made ? &slot->font : NULL;
}

// The font dropdown under the Font or Inspector Font option it opened from, over Options: a search row, which takes what is typed, over the
// families, each named in itself, with the one the option has checked. It opens upward where the window has no room below.
function void Prog__FontsDropdown(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    // A press anywhere else closes it, back to the Settings screen.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FontsCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, outside.pressOrder);
    u32 *matches = ArenaPushArray(frame, state->fontCount + 1, u32);
    u32 count = Prog_FontMatches(state, matches);
    state->paletteHighlight = count ? Min(state->paletteHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f);
    f32 field = floorf(28.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line, radius = floorf(6.4f * s + 0.5f), gap = floorf(0.8f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("FontsReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("FontsReveal")));
    row = floorf(row * grow + 0.5f);
    // Under its button, or where it was last seen while it is out of sight, as for a frame where its row is not built.
    UI_Block *button = UI__Find(UI_KeyFromStr(0, StrFormat(frame, "OptionFont/%u", (u32)state->fontOption)));
    if (button && button->rect.x1 > button->rect.x0) state->fontAnchor = button->rect;
    R_Rect anchor = state->fontAnchor.x1 > state->fontAnchor.x0 ? state->fontAnchor : (R_Rect){ view.x0 + (view.x1 - view.x0) * 0.5f, view.y0, view.x0 + (view.x1 - view.x0) * 0.5f, view.y0 };
    f32 width = MaxF32(anchor.x1 - anchor.x0, floorf(280.0f * s + 0.5f));
    f32 x = UI__Clamp(anchor.x0 - view.x0, 0, MaxF32(0, view.x1 - view.x0 - width));
    // Up to twelve families at once, below the button or above it, whichever has room for more.
    f32 below = view.y1 - anchor.y1 - gap, above = anchor.y0 - view.y0 - gap, chrome = field + line + 2 * pad;
    b32 up = below < chrome + 6 * row && above > below;
    u32 visible = (u32)UI__Clamp(floorf(((up ? above : below) - chrome + line) / row), 1, 12);
    if (!state->paletteWheeled && state->paletteHighlight < state->paletteScroll) state->paletteScroll = state->paletteHighlight;
    if (!state->paletteWheeled && state->paletteHighlight >= state->paletteScroll + visible) state->paletteScroll = state->paletteHighlight - visible + 1;
    state->paletteScroll = count > visible ? Min(state->paletteScroll, count - visible) : 0;
    u32 first = state->paletteScroll, shown = Min(count - Min(first, count), visible);
    f32 listHeight = (f32)Max(shown, 1u) * row - line + 2 * pad, height = field + line + listHeight;
    f32 y = up ? anchor.y0 - view.y0 - gap - height : anchor.y1 - view.y0 + gap;
    // The interface's own size: 9 points.
    f32 previewPixels = floorf(12.0f * s + 0.5f);
    u32 budget = 4;
    state->fontPreviewsShown = true;
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Fonts")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    String current = Prog__FontChosen(state, (Prog_Option)state->fontOption);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(10.4f * s + 0.5f), 0, inset, 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog__SearchIcon(floorf(20.8f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
                if (!state->palette.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Search fonts..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->palette, 0, textTop, true, m);
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        // Room on the right for the scroll bar while there is one.
        b32 scrolls = count > visible;
        f32 bar = floorf(4.8f * s + 0.5f), gutter = scrolls ? floorf(12.8f * s + 0.5f) : 0;
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset + gutter, pad });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) Prog__Label(state->fontsJob ? Tr("Listing the installed fonts...") : Tr("No font has that name"), UI_Flex(), row - line, floorf(8.0f * s + 0.5f), theme->textDim, 0);
            for (u32 i = first; i < first + shown; ++i) {
                String name = state->fontNames[matches[i]];
                b32 chosen = Prog__EqualFolded(name, current);
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Font/%S", name));
                b32 highlighted = i == state->paletteHighlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line;
                R_Color washed = theme->selection;
                washed.a *= theme->hoverAmount.r;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(4.0f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->selection : washed });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    u8 *marks = state->palette.length ? ArenaPushArray(frame, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->palette), marks);
                    // Each family's name in that family once it is made, and in the interface's until then.
                    const R_Font *preview = Prog__FontPreview(state, matches[i], previewPixels, &budget);
                    const R_Font *font = preview && preview->lineHeight > 0 ? preview : m->font;
                    // Centered by its letters, as some families have a far taller line than they need.
                    f32 lineHeight = font == m->font ? m->line : MinF32(ceilf(font->ascent + font->descent), face);
                    R_Color ink = highlighted ? theme->contentSelection : theme->text;
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - lineHeight) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog__MarkedText(name, marks, font, lineHeight, ink);
                    // The family the option has now.
                    if (chosen) Prog__Icon(Icon_Check, floorf(24.0f * s + 0.5f), face, ink, 0.5f, m);
                }
                if (i + 1 < first + shown) Prog__Spacer(UI_Flex(), UI_Pixels(line));
            }
        }
        // The scroll bar: a thumb as long as the share of families shown, where they are among all of them.
        if (scrolls) {
            f32 track = listHeight - 2 * pad, thumb = MaxF32(floorf(track * (f32)visible / (f32)count), row);
            f32 offset = floorf((track - thumb) * (f32)first / (f32)(count - visible));
            UI_SetNextFloatingOffset((UI_Vec2){ width - inset - floorf((gutter + bar) * 0.5f), field + line + pad + offset });
            UI_SetNextPrefWidth(UI_Pixels(bar));
            UI_SetNextPrefHeight(UI_Pixels(thumb));
            UI_SetNextOpacity(UI_ScrollBarShown(UI_KeyFromStr(0, S("FontsScrollBar")), (f32)first * row, (f32)count * row, false));
            UI_SetNextCornerRadius(floorf(bar * 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->track });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
}

// The listed branches holding what is typed, as indices into them, in git's order.
function u32 Prog_BranchMatches(const Prog_State *state, u32 *found)
{
    String typed = Prog_EditText(&state->branchesSearch);
    u32 count = 0;
    for (u64 i = 0; i < state->branches.header.count; ++i) {
        if (!typed.length || Prog_FilterMatch(state->branches.v[i], typed, NULL)) found[count++] = (u32)i;
    }
    return count;
}

// The dropdown of git branches under the branch in a panel's path bar: a search row over the repository's local branches, with the one
// checked out checked.
function void Prog__BranchesDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->branchesOpen) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    UI_Block *anchorBlock = UI__Find(state->branchesAnchor);
    if (!anchorBlock || anchorBlock->rect.x1 <= anchorBlock->rect.x0) return;
    R_Rect anchor = anchorBlock->rect;
    // A press anywhere else closes it.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, S("BranchesCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_GitBranchesOpen, 0, 0, outside.pressOrder)->panel = state->branchesPanel;
    u32 *matches = ArenaPushArray(frame, state->branches.header.count + 1, u32);
    u32 count = Prog_BranchMatches(state, matches);
    state->branchesHighlight = count ? Min(state->branchesHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f);
    f32 field = floorf(28.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line, radius = floorf(6.4f * s + 0.5f), gap = floorf(0.8f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("BranchesReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("BranchesReveal")));
    row = floorf(row * grow + 0.5f);
    f32 width = MaxF32(anchor.x1 - anchor.x0, floorf(240.0f * s + 0.5f));
    f32 x = UI__Clamp(anchor.x1 - view.x0 - width, 0, MaxF32(0, view.x1 - view.x0 - width));
    u32 visible = (u32)UI__Clamp(floorf((view.y1 - anchor.y1 - gap - field - line - 2 * pad + line) / row), 1, 12);
    if (state->branchesHighlight < state->branchesScroll) state->branchesScroll = state->branchesHighlight;
    if (state->branchesHighlight >= state->branchesScroll + visible) state->branchesScroll = state->branchesHighlight - visible + 1;
    state->branchesScroll = count > visible ? Min(state->branchesScroll, count - visible) : 0;
    u32 first = state->branchesScroll, shown = Min(count - Min(first, count), visible);
    f32 listHeight = (f32)Max(shown, 1u) * row - line + 2 * pad, height = field + line + listHeight, y = anchor.y1 - view.y0 + gap;
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Branches")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(10.4f * s + 0.5f), 0, inset, 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog__SearchIcon(floorf(20.8f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
                if (!state->branchesSearch.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Switch branch..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->branchesSearch, 0, textTop, true, m);
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) Prog__Label(state->branchesJob ? Tr("Listing the branches...") : Tr("No branch has that name"), UI_Flex(), row - line, floorf(8.0f * s + 0.5f), theme->textDim, 0);
            for (u32 i = first; i < first + shown; ++i) {
                String name = state->branches.v[matches[i]];
                b32 current = StrIsEqual(name, state->git.branch);
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Branch/%S", name));
                b32 highlighted = i == state->branchesHighlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line;
                R_Color washed = theme->selection;
                washed.a *= theme->hoverAmount.r;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(4.0f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->selection : washed });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, matches[i], 0, interaction.clickOrder)->panel = state->branchesPanel;
                UI_Parent(entry) {
                    R_Color ink = highlighted ? theme->contentSelection : theme->text;
                    u8 *marks = state->branchesSearch.length ? ArenaPushArray(frame, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->branchesSearch), marks);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - m->line) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog__MarkedText(name, marks, m->font, m->line, ink);
                    // The branch checked out.
                    if (current) Prog__Icon(Icon_Check, floorf(24.0f * s + 0.5f), face, ink, 0.5f, m);
                }
                if (i + 1 < first + shown) Prog__Spacer(UI_Flex(), UI_Pixels(line));
            }
        }
    }
}

// The dropdown of the muted kinds of notice under their option: each by its name with a button that shows it again, then one that shows
// them all again.
function void Prog__MutedDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->mutedOpen) return;
    Arena *frame = &state->frameArena;
    UI_Block *button = UI__Find(UI_KeyFromStr(0, S("OptionMuted")));
    u64 count = state->mutedNotices.header.count;
    if (!button || button->rect.x1 <= button->rect.x0 || !count) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    // Taller than the choices' rows, so that an x's hover keeps clear of the line under it.
    f32 s = m->scale, row = floorf(30.4f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f), line = MaxF32(1, floorf(0.8f * s + 0.5f));
    f32 slot = floorf(24.8f * s + 0.5f), lead = floorf(14.4f * s + 0.5f) - inset, radius = floorf(6.4f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("MutedReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("MutedReveal")));
    row = floorf(row * grow + 0.5f);
    f32 width = floorf(240.0f * s + 0.5f);
    for (u64 i = 0; i < count; ++i) width = MaxF32(width, 2 * inset + lead + R_TextWidth(m->font, Prog_NoticeKindName(frame, state->mutedNotices.v[i])) + slot + inset);
    f32 height = 2 * pad + (f32)(count + 1) * row + line;
    f32 x = MinF32(button->rect.x0 - view.x0, view.x1 - view.x0 - width), y = button->rect.y1 - view.y0 + floorf(0.8f * s + 0.5f);
    if (y + height > view.y1 - view.y0) y = MaxF32(0, button->rect.y0 - view.y0 - floorf(0.8f * s + 0.5f) - height);
    // A press anywhere else closes it.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, S("MutedCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_MutedNoticesOpen, 0, 0, outside.pressOrder);
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Muted")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        for (u64 i = 0; i <= count; ++i) {
            // A line before the last row, which shows them all again.
            if (i == count) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
            // A kind is shown again by its x alone; the last row, which shows them all again, as a whole.
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Muted/%" PRIu64, i));
            b32 all = i == count, lit = all && UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(2.4f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->selection });
            UI_Block *entry = UI_AddBlockFromKey(key, (all ? UI_Flag_LeftMouseClickable : 0) | (lit ? UI_Flag_DrawBackground : 0));
            UI_Interaction interaction = UI_InteractionFromBlock(entry);
            if (all && interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticesUnmuteAll, 0, 0, interaction.clickOrder);
            UI_Parent(entry) {
                R_Color ink = lit ? theme->contentSelection : theme->text;
                Prog__Spacer(UI_Pixels(lead), UI_Pixels(row));
                Prog__Label(i == count ? Tr("Restore all") : Prog_NoticeKindName(frame, state->mutedNotices.v[i]), UI_Flex(), row, 0, ink, 0);
                if (i < count) {
                    UI_Interaction unmute = Prog__CloseButton(StrFormat(frame, "Muted/%" PRIu64 "/Unmute", i), m);
                    if (unmute.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeUnmute, i, 0, unmute.clickOrder);
                    Prog__PopupTooltip(state, Tr("Remove from the muted ones, which shows it again."));
                }
            }
        }
    }
}

// The choice shown at `place` in an option's dropdown: the choices in their order but Character Key Action's, which lists Trigger Hotkey
// before Type In Filter, its default and first in Settings.conf's order.
function u32 Prog_ChoiceAt(Prog_Option option, u32 place)
{
    if (option == Prog_Option_CharacterKeyAction && place < 2) return place ^ 1;
    return place;
}

// The dropdown under the choice option it opened from: each choice's name, and a ring that the chosen one's is filled with a dot. For the
// schemes each has its background color in a circle before its name, the highlighted row offers to fork its scheme and, for a custom one,
// to delete it, and a line parts the custom schemes from the built-in ones.
function void Prog__SchemesDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->schemesOpen) return;
    Prog_Option option = (Prog_Option)(state->schemesOpen - 1);
    Arena *frame = &state->frameArena;
    UI_Block *button = UI__Find(UI_KeyFromStr(0, StrFormat(frame, "OptionChoice/%u", (u32)option)));
    if (!button || button->rect.x1 <= button->rect.x0) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    u32 count = 0;
    const String *names = Prog_OptionChoices(state, option, frame, &count);
    u32 shown = (u32)Prog_OptionValue(state, option);
    b32 schemes = option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme;
    f32 s = m->scale, row = floorf(25.6f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f), circle = floorf(16.0f * s + 0.5f);
    f32 slot = floorf(24.8f * s + 0.5f), ring = floorf(1.6f * s + 0.5f), line = MaxF32(1, floorf(0.8f * s + 0.5f)), parting = floorf(1.6f * s + 0.5f);
    f32 lead = floorf((schemes ? 16.0f : 14.4f) * s + 0.5f) - inset, trail = floorf(10.0f * s + 0.5f) + circle + floorf(7.2f * s + 0.5f);
    b32 parted = schemes && count > Prog_BuiltInSchemes;
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("SchemesReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("SchemesReveal")));
    row = floorf(row * grow + 0.5f);
    // The schemes' is as wide as their names and buttons need; another a little wider than its button, or than its longest name.
    f32 width = floorf(205.6f * s + 0.5f);
    // A name longer than that, as Catppuccin Frappé, widens it rather than being cut, past the swatch and the copy and choice buttons the row keeps room for.
    for (u32 i = 0; schemes && i < count; ++i) width = MaxF32(width, 2 * inset + 4 * slot + R_TextWidth(m->font, Prog__OptionName(frame, option, names[i])));
    if (!schemes) {
        width = floorf(170.4f * s + 0.5f);
        for (u32 i = 0; i < count; ++i) width = MaxF32(width, 2 * inset + lead + R_TextWidth(m->font, Prog__OptionName(frame, option, names[i])) + trail);
    }
    f32 height = 2 * pad + (f32)count * row + (parted ? parting : 0), radius = floorf(6.4f * s + 0.5f);
    // Under the button, or over it where the window has no room below.
    f32 x = MinF32(button->rect.x0 - view.x0, view.x1 - view.x0 - width), y = button->rect.y1 - view.y0 + floorf(0.8f * s + 0.5f);
    if (y + height > view.y1 - view.y0) y = MaxF32(0, button->rect.y0 - view.y0 - floorf(0.8f * s + 0.5f) - height);
    // A press anywhere else closes it, going no further.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, S("SchemesCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_SchemesOpen, (u64)option, 0, outside.pressOrder);
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, pad, 0, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Schemes")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        // The pointer's row is the highlighted one, else the keyboard's.
        u32 pointed = UINT32_MAX;
        for (u32 i = 0; i < count; ++i) {
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Scheme/%u", i));
            if (UI->hotKey == key || UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "Scheme/%u/Fork", i)) || UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "Scheme/%u/Delete", i))) pointed = i;
        }
        for (u32 place = 0; place < count; ++place) {
            u32 i = Prog_ChoiceAt(option, place);
            if (parted && i == Prog_BuiltInSchemes) {
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(parting));
                UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
                UI_AddBlock(UI_Flag_DrawBackground);
            }
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Scheme/%u", i));
            b32 lit = pointed == UINT32_MAX ? i == state->schemesHighlight : i == pointed, picked = i == shown;
            UI_Block *slotBox = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(slotBox) {
                UI_SetNextFloatingOffset((UI_Vec2){ inset, 0 });
                UI_SetNextPrefWidth(UI_Pixels(width - 2 * inset));
                UI_SetNextPrefHeight(UI_Pixels(row));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->selection });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable | (lit ? UI_Flag_DrawBackground : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemesPick, i, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    Prog__Spacer(UI_Pixels(lead), UI_Pixels(row));
                    if (schemes) {
                        u32 groups[Prog_ColorGroupCount];
                        Prog__UseScheme(state, names[i], groups);
                        UI_SetNextPrefWidth(UI_Pixels(circle));
                        UI_SetNextPrefHeight(UI_Pixels(circle));
                        UI_SetNextCornerRadius(circle * 0.5f);
                        UI_SetNextBorderThickness(line);
                        UI_SetNextColors((UI_Colors){ .background = Prog__HexColor(groups[Prog_Option_ColorBackground - Prog_Option_ColorClear]), .border = theme->outline });
                        UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                        Prog__Spacer(UI_Pixels(floorf(8.0f * s + 0.5f)), UI_Pixels(row));
                    }
                    R_Color ink = lit ? theme->contentSelection : theme->text;
                    String label = Prog__OptionName(frame, option, names[i]);
                    Prog__Label(schemes ? Prog__Ellipsize(frame, m->font, label, width - 2 * inset - 4 * slot) : label, UI_Flex(), row, 0, ink, 0);
                    if (lit && schemes) {
                        UI_Interaction fork = Prog__TextButton(StrFormat(frame, "Scheme/%u/Fork", i), Icon_Copy, m->icons, UI_Pixels(slot), row, 0, ink, theme->text, theme->iconDisabled, true, m);
                        if (fork.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeFork, i, 0, fork.clickOrder);
                        Prog__PopupTooltip(state, Tr("Create an editable copy of this theme."));
                        if (i >= Prog_BuiltInSchemes) {
                            UI_Interaction drop = Prog__TextButton(StrFormat(frame, "Scheme/%u/Delete", i), Icon_X, m->icons, UI_Pixels(slot), row, 0, ink, theme->text, theme->iconDisabled, true, m);
                            if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeDelete, i, 0, drop.clickOrder);
                            Prog__PopupTooltip(state, Tr("Delete theme."));
                        }
                    }
                    Prog__Spacer(UI_Pixels(floorf(10.0f * s + 0.5f)), UI_Pixels(row));
                    // The ring, filled with the selection color around a dot for the scheme shown; on the highlight it keeps only its ring.
                    UI_SetNextPrefWidth(UI_Pixels(circle));
                    UI_SetNextPrefHeight(UI_Pixels(circle));
                    UI_SetNextCornerRadius(circle * 0.5f);
                    UI_SetNextBorderThickness(ring);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
                    UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = lit ? theme->outlineSelection : theme->tabBorder });
                    UI_Block *radio = UI_AddBlock((picked && !lit ? UI_Flag_DrawBackground : UI_Flag_DrawBorder));
                    if (picked) UI_Parent(radio) {
                        f32 dot = floorf(5.6f * s + 0.5f);
                        UI_SetNextPrefWidth(UI_Pixels(dot));
                        UI_SetNextPrefHeight(UI_Pixels(dot));
                        UI_SetNextCornerRadius(dot * 0.5f);
                        UI_SetNextColors((UI_Colors){ .background = theme->contentSelection });
                        UI_AddBlock(UI_Flag_DrawBackground);
                    }
                    Prog__Spacer(UI_Pixels(floorf(7.2f * s + 0.5f)), UI_Pixels(row));
                }
            }
        }
    }
}

// The color picker, its top left where the pointer was as it opened and kept inside the window: the group's name over a square of the
// hue's saturations and brightnesses and a strip of the hues, beside them the color, its hue, saturation, brightness, red, green and blue
// as numbers out of their greatest, its hex, and Ok and Cancel.
function void Prog__ColorPicker(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->colorPicking) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerClose, 0, 0, outside.pressOrder);
    f32 s = m->scale, line = m->stroke;
    // A good deal smaller than the reference's 588 by 396, which is big for picking one color.
    f32 width = floorf(440.0f * s + 0.5f), height = floorf(320.0f * s + 0.5f), radius = floorf(6.4f * s + 0.5f), bevel = floorf(4.0f * s + 0.5f);
    // It fades in as the menus do.
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("ColorPickerReveal")));
    f32 head = floorf(26.4f * s + 0.5f), pad = floorf(8.0f * s + 0.5f), gap = floorf(8.0f * s + 0.5f), strip = floorf(18.0f * s + 0.5f);
    f32 apart = floorf(8.0f * s + 0.5f), column = floorf(140.0f * s + 0.5f), box = floorf(24.0f * s + 0.5f), rowGap = floorf(5.6f * s + 0.5f);
    f32 below = floorf(8.0f * s + 0.5f), label = floorf(18.4f * s + 0.5f), field = floorf(48.0f * s + 0.5f), slash = floorf(22.4f * s + 0.5f);
    f32 button = floorf(24.0f * s + 0.5f), margin = floorf(4.0f * s + 0.5f), ring = floorf(9.0f * s + 0.5f);
    f32 squareWidth = width - 2 * pad - gap - strip - apart - column, squareHeight = height - head - 2 * pad;
    f32 x = UI__Clamp(floorf(state->pickerAt.x - view.x0), margin, MaxF32(margin, view.x1 - view.x0 - width - margin));
    f32 y = UI__Clamp(floorf(state->pickerAt.y - view.y0), margin, MaxF32(margin, view.y1 - view.y0 - height - margin));
    R_Color color = Prog_OptionColor(state, (Prog_Option)state->colorOption);
    // The square and the strip are bevel pictures drawn smooth at any size; the square is drawn again as the hue changes.
    enum { SquareSide = 128, StripLength = 256 };
    if (!state->pickerStrip.u64[0] || state->pickerSquareHue != state->pickerHue) {
        Scratch scratch = GetScratch();
        u32 *pixels = ArenaPushArrayNoZero(scratch.arena, SquareSide * SquareSide, u32);
        for (u32 py = 0; py < SquareSide; ++py) {
            for (u32 px = 0; px < SquareSide; ++px) {
                R_Color c = Prog_HsbToRgb(state->pickerHue, (f32)px / (SquareSide - 1), 1 - (f32)py / (SquareSide - 1), 1);
                pixels[py * SquareSide + px] = 0xFF000000u | (u32)(c.b * 255 + 0.5f) << 16 | (u32)(c.g * 255 + 0.5f) << 8 | (u32)(c.r * 255 + 0.5f);
            }
        }
        if (state->pickerSquare.u64[0]) {
            R_TextureUpdateRGBA(state->pickerSquare, 0, 0, SquareSide, SquareSide, pixels);
        } else {
            state->pickerSquare = R_TextureCreateRGBA(SquareSide, SquareSide, pixels);
            R_TextureSmooth(state->pickerSquare);
        }
        state->pickerSquareHue = state->pickerHue;
        if (!state->pickerStrip.u64[0]) {
            // Red at both ends, the hues rising from the bottom.
            for (u32 py = 0; py < StripLength; ++py) {
                R_Color c = Prog_HsbToRgb(1 - (f32)py / (StripLength - 1), 1, 1, 1);
                pixels[py] = 0xFF000000u | (u32)(c.b * 255 + 0.5f) << 16 | (u32)(c.g * 255 + 0.5f) << 8 | (u32)(c.r * 255 + 0.5f);
            }
            state->pickerStrip = R_TextureCreateRGBA(1, StripLength, pixels);
            R_TextureSmooth(state->pickerStrip);
        }
        ReleaseScratch(scratch);
    }
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextColors((UI_Colors){ .background = Prog__ReadableFill(), .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPicker")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        // The heading follows the box's rounded top: rounded at all four corners and a radius taller, its lower corners cut off.
        UI_Block *heading = Prog__Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(heading) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(head + radius));
            UI_SetNextCornerRadius(radius);
            UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(head));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextColors((UI_Colors){ .text = theme->text });
            UI_SetNextText(StrFormat(&state->frameArena, TrF("%S color"), Prog_Tr(Prog_Options[state->colorOption].label)));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_Block *body = Prog__Box(UI_Flex(), UI_Flex(), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(body) {
            // Across the square saturation rises, and up it brightness.
            UI_SetNextPrefWidth(UI_Pixels(squareWidth));
            UI_SetNextPrefHeight(UI_Pixels(squareHeight));
            UI_SetNextChildrenPadding((UI_Padding){ line, line, line, line });
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(state->pickerSquare, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ squareWidth - 2 * line, squareHeight - 2 * line }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_Block *square = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerSquare")), UI_Flag_DrawImage | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable);
            UI_Interaction pick = UI_InteractionFromBlock(square);
            if (pick.pressed || (pick.active && pick.isDragging)) {
                f32 across = UI__Clamp((UI->mouse.x - square->rect.x0 - line) / MaxF32(1, squareWidth - 2 * line), 0, 1);
                f32 up = 1 - UI__Clamp((UI->mouse.y - square->rect.y0 - line) / MaxF32(1, squareHeight - 2 * line), 0, 1);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 1, 0, pick.pressOrder)->target = (u64)(across * 1e6f);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 2, 0, pick.pressOrder)->target = (u64)(up * 1e6f);
            }
            UI_Parent(square) {
                // A light ring around a dark one, which shows on either.
                f32 cx = floorf(line + state->pickerSaturation * (squareWidth - 2 * line)), cy = floorf(line + (1 - state->pickerBrightness) * (squareHeight - 2 * line));
                for (u32 r = 0; r < 2; ++r) {
                    f32 size = 2 * (ring + (f32)r * line);
                    UI_SetNextFloatingOffset((UI_Vec2){ cx - size * 0.5f, cy - size * 0.5f });
                    UI_SetNextPrefWidth(UI_Pixels(size));
                    UI_SetNextPrefHeight(UI_Pixels(size));
                    UI_SetNextCornerRadius(size * 0.5f);
                    UI_SetNextBorderThickness(line);
                    UI_SetNextColors((UI_Colors){ .border = r ? (R_Color){ 0, 0, 0, 0.5f } : (R_Color){ 1, 1, 1, 0.9f } });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
                }
            }
            Prog__Spacer(UI_Pixels(gap), UI_Pixels(squareHeight));
            UI_SetNextPrefWidth(UI_Pixels(strip));
            UI_SetNextPrefHeight(UI_Pixels(squareHeight));
            UI_SetNextChildrenPadding((UI_Padding){ line, line, line, line });
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(state->pickerStrip, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ strip - 2 * line, squareHeight - 2 * line }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_Block *hues = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerStrip")), UI_Flag_DrawImage | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable);
            UI_Interaction slide = UI_InteractionFromBlock(hues);
            if (slide.pressed || (slide.active && slide.isDragging)) {
                f32 up = 1 - UI__Clamp((UI->mouse.y - hues->rect.y0 - line) / MaxF32(1, squareHeight - 2 * line), 0, 1);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 0, 0, slide.pressOrder)->target = (u64)(up * 1e6f);
            }
            UI_Parent(hues) {
                f32 at = floorf(line + (1 - state->pickerHue) * (squareHeight - 2 * line) - line * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ -bevel * 0.5f, at });
                UI_SetNextPrefWidth(UI_Pixels(strip + bevel));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextColors((UI_Colors){ .background = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(squareHeight));
            UI_Block *side = Prog__Box(UI_Pixels(column), UI_Pixels(squareHeight), UI_Layout_Vertical, (R_Color){0}, 0);
            UI_Parent(side) {
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(box));
                UI_SetNextCornerRadius(bevel);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = color, .border = theme->tabBorder });
                UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                Prog__Spacer(UI_Flex(), UI_Pixels(below));
                local_persist const String labels[7] = { SInit("H:"), SInit("S:"), SInit("B:"), SInit("R:"), SInit("G:"), SInit("B:"), SInit("#:") };
                local_persist const String greatest[6] = { SInit("360"), SInit("100%"), SInit("100%"), SInit("255"), SInit("255"), SInit("255") };
                for (u32 f = 1; f <= 7; ++f) {
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *row = Prog__Box(UI_Flex(), UI_Pixels(box), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(row) {
                        Prog__Label(labels[f - 1], UI_Pixels(label), box, 0, theme->text, 0);
                        b32 typing = state->pickerField == f;
                        UI_SetNextPrefWidth(f == 7 ? UI_Flex() : UI_Pixels(field));
                        UI_SetNextPrefHeight(UI_Pixels(box));
                        UI_SetNextCornerRadius(bevel);
                        UI_SetNextBorderThickness(line);
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = typing ? theme->selection : theme->tabBorder, .text = theme->text });
                        if (!typing) UI_SetNextText(Prog_PickerFieldText(state, &state->frameArena, f));
                        UI_Block *number = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "ColorPickerField/%u", f)),
                                                              UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip | (typing ? UI_Flag_DrawBackground : UI_Flag_DrawText));
                        UI_Interaction press = UI_InteractionFromBlock(number);
                        if (press.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerEdit, f, 0, press.pressOrder);
                        if (typing) {
                            f32 wide = R_TextWidth(m->font, Prog_EditText(&state->pickerEdit));
                            f32 boxWidth = MaxF32(1, number->rect.x1 - number->rect.x0);
                            UI_Parent(number) Prog__EditContents(&state->pickerEdit, floorf((boxWidth - wide) * 0.5f), floorf((box - m->line) * 0.5f), true, m);
                        }
                        if (f < 7) {
                            Prog__Label(S("/"), UI_Pixels(slash), box, 0, theme->text, 0.5f);
                            UI_SetNextPrefWidth(UI_Flex());
                            UI_SetNextPrefHeight(UI_Pixels(box));
                            UI_SetNextCornerRadius(bevel);
                            UI_SetNextBorderThickness(line);
                            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                            UI_SetNextColors((UI_Colors){ .border = theme->separator, .text = theme->textDim });
                            UI_SetNextText(greatest[f - 1]);
                            UI_AddBlock(UI_Flag_DrawBorder | UI_Flag_DrawText);
                        }
                    }
                    Prog__Spacer(UI_Flex(), UI_Pixels(rowGap));
                }
                Prog__Spacer(UI_Flex(), UI_Flex());
                UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(button), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    for (u32 b = 0; b < 2; ++b) {
                        UI_Key key = UI_KeyFromStr(0, b ? S("ColorPickerCancel") : S("ColorPickerOk"));
                        b32 hot = UI->hotKey == key;
                        UI_SetNextPrefWidth(UI_Flex());
                        UI_SetNextPrefHeight(UI_Pixels(button));
                        UI_SetNextCornerRadius(bevel);
                        UI_SetNextBorderThickness(line);
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextColors((UI_Colors){ .background = theme->track, .border = hot ? theme->outlineHover : theme->tabBorder, .text = theme->text });
                        UI_SetNextText(b ? Tr("Cancel") : Tr("Ok"));
                        UI_Interaction click = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                        if (click.clicked) Prog_QueueCommand(state, b ? Prog_CommandKind_ColorPickerCancel : Prog_CommandKind_ColorPickerClose, 0, 0, click.clickOrder);
                        if (!b) Prog__Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(button));
                    }
                }
            }
        }
    }
}

// The password typed in `typed` as it is shown: a dot a character, with its caret and selection where they are in it.
function const Prog_TextEdit *Prog__SecretEdit(Prog_State *state, const Prog_TextEdit *typed)
{
    Prog_TextEdit *shown = &state->passwordShown;
    u32 dots = 0, cursor = 0, anchor = 0;
    for (u32 i = 0; i < typed->length && (dots + 1) * 3 <= sizeof(shown->text); ++i) {
        if ((typed->text[i] & 0xC0) == 0x80) continue;
        cursor += i < typed->cursor ? 1 : 0;
        anchor += i < typed->anchor ? 1 : 0;
        MemCopy(shown->text + dots * 3, "\xE2\x80\xA2", 3);
        ++dots;
    }
    shown->length = dots * 3;
    shown->cursor = Min(cursor, dots) * 3;
    shown->anchor = Min(anchor, dots) * 3;
    shown->version = typed->version;
    shown->typing = typed->typing;
    return shown;
}

// The box asking for an encrypted archive's password: its title, the password typed shown as dots, a line when the last one tried was
// wrong, and Open and Cancel.
function void Prog__PasswordBox(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->passwordArchive.length) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PasswordCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, outside.pressOrder);
    f32 s = m->scale, line = m->separator;
    f32 head = floorf(32.0f * s + 0.5f), field = floorf(36.8f * s + 0.5f), band = floorf(43.2f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    f32 note = state->passwordWrong ? m->row : 0;
    // It opens as the menus do, growing into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("PasswordReveal")));
    head = floorf(head * grow + 0.5f), field = floorf(field * grow + 0.5f), band = floorf(band * grow + 0.5f);
    f32 width = floorf(MinF32(view.x1 - view.x0 - 2 * m->inset, 400.0f * s) * grow), height = head + line + field + note + line + band;
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f), top = 2 * m->bar + floorf(11.2f * s + 0.5f);
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("PasswordReveal")));
    Prog__DropShadow(x, top, width, height, radius, opacity, m);
    const Prog_TextEdit *typed = &state->password, *shown = Prog__SecretEdit(state, typed);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = theme->background.a < 1 ? Prog__ReadableFill() : theme->background });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Password")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_Block *title = Prog__Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, Prog__ReadableFill(), 0);
        UI_Parent(title) Prog__Label(StrFormat(&state->frameArena, TrF("Password for %S"), Prog__FolderName(state->passwordArchive)), UI_Flex(), head, 0, theme->text, 0.5f);
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(8.8f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
        f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
        UI_Parent(box) {
            if (!shown->length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Type the archive's password..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog__EditContents(shown, 0, textTop, !state->passwordTrying, m);
        }
        if (note > 0) {
            UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, 0, 0 });
            UI_Block *wrong = Prog__Box(UI_Flex(), UI_Pixels(note), UI_Layout_Horizontal, theme->inner, 0);
            UI_Parent(wrong) Prog__Label(Tr("That password does not open it."), UI_Flex(), note, 0, theme->danger, 0);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(11.2f * s + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(band), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(buttons) {
            Prog__Spacer(UI_Flex(), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("PasswordOpen"), Tr("Open"), typed->length && !state->passwordTrying, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, 0);
            Prog__Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("PasswordCancel"), Tr("Cancel"), true, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, 0);
        }
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// The box of the dialog about a server for `index`, one of its fields: outlined, in the accent's color where the keyboard is.
function void Prog__ServerField(Prog_State *state, u32 index, String placeholder, UI_Size width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 secret = index == Prog_ServerField_Password, wrong = state->serverWrong && state->serverWrong == index;
    const Prog_TextEdit *typed = &state->serverFields[index], *shown = secret ? Prog__SecretEdit(state, typed) : typed;
    f32 height = floorf(m->bar * 0.9f), inset = floorf(m->gap + 0.5f), textTop = floorf((height - m->line) * 0.5f + 0.5f);
    b32 here = state->serverField == index;
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(m->radius * 2);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = wrong ? theme->danger : here ? theme->accent : theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "ServerField/%u", index)),
                                       UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    // The press says where in the text; which box it was in goes with it.
    Prog_Command *press = Prog__EditMouse(state, box, shown, inset, Prog_CommandKind_ServerField, m);
    if (press) press->target = index + 1;
    UI_Parent(box) {
        if (!typed->length) {
            UI_SetNextFloatingOffset((UI_Vec2){ inset, textTop });
            UI_SetNextPrefHeight(UI_Pixels(m->line));
            UI_SetNextColors((UI_Colors){ .text = theme->textDim });
            UI_SetNextText(placeholder);
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
        Prog__EditContents(shown, inset, textTop, here, m);
    }
}

// What a file's version is told apart by: its time and its size.
function String Prog__StampText(Arena *arena, P_FileStamp stamp)
{
    String size = Prog_FormatSize(arena, stamp.size);
    return stamp.modified ? StrFormat(arena, "%S, %S", P_FormatFileTime(arena, stamp.modified), size) : size;
}

// The questions about files opened from servers: whose version stays, where both changed, and whether to quit before what was saved is sent.
function void Prog__OpenedQuestion(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    if (Prog_QuitShows(state)) {
        const Prog_OpenedFile *first = NULL;
        u32 count = Prog_OpenedUnsent(state, &first);
        if (!first) return;
        String name = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(first->path), m->line * 14), server = Prog_ServerName(state, first->path);
        String title = count == 1 ? StrFormat(frame, TrF("\"%S\" is not on %S yet"), name, server) : StrFormat(frame, TrN(count, "%u file is not on its server yet", "%u files are not on their servers yet"), count);
        String detail = first->job ? Tr("It is being uploaded. Lantern quits once it is there.") : first->waits ? Tr("It is uploaded once the connection to it is back.") : Tr("What was saved in it last is only on this computer.");
        Prog__Answer answer = Prog__Question(S("QuitAsk"), Icon_TriangleAlert, title, &detail, count == 1, Tr("Quitting now loses what was saved."), (String){0}, (String){0}, Tr("Quit Anyway"), theme->danger, m);
        if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_QuitAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
        return;
    }
    const Prog_OpenedFile *file = Prog_OpenedAsked(state);
    if (!file) return;
    String name = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(file->path), m->line * 14);
    String details[] = { StrFormat(frame, TrF("On %S: %S"), Prog_ServerName(state, file->path), Prog__StampText(frame, file->theirs)),
                         StrFormat(frame, TrF("Yours: %S"), Prog__StampText(frame, file->seen)) };
    Prog__Answer answer = Prog__Question(S("OpenedAsk"), Icon_TriangleAlert, StrFormat(frame, TrF("\"%S\" changed on the server"), name), details, CArrayCount(details),
                                         Tr("Someone saved it after you opened it."), (String){0}, Tr("Save Beside"), Tr("Replace"), Prog__GitInk(Prog_GitMark_Modified), m);
    if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_OpenedAnswer, answer.confirmed ? 1 : answer.other ? 2 : 0, 0, answer.order);
}

// A host of ~/.ssh/config under the dialog that connects: a click connects to it, as it says the rest itself.
function void Prog__SshHostRow(Prog_State *state, u32 index, b32 picked, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_SshHost *host = &state->sshHosts.v[index];
    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SshHost/%S", host->name));
    b32 hot = UI->hotKey == key && !picked;
    f32 pad = m->gap, icon = (f32)state->iconSize + m->gap;
    R_Color washed = theme->selection;
    washed.a *= theme->hoverAmount.r;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    UI_SetNextColors((UI_Colors){ .background = picked ? theme->selection : washed });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (picked || hot ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerHost, index, 0, interaction.clickOrder);
    UI_Parent(row) {
        Prog__Icon(Icon_Server, icon, m->row, picked ? theme->text : theme->icon, 0, m);
        String detail = StrFormat(frame, "%S%s%S", host->user, host->user.length ? "@" : "", host->host.length ? host->host : host->name);
        if (host->port && host->port != 22) detail = StrFormat(frame, "%S:%u", detail, host->port);
        // The address gives way to the name where both do not fit.
        f32 most = width - 2 * pad - icon, named = MinF32(R_TextWidth(m->font, host->name), most);
        Prog__Label(Prog__Ellipsize(frame, m->font, host->name, named), UI_Flex(), m->row, 0, theme->text, 0);
        if (!StrIsEqual(detail, host->name)) Prog__Label(Prog__EllipsizeMiddle(frame, m->font, detail, MaxF32(0, most - named - m->inset)), UI_TextContent(), m->row, 0, picked ? Prog__Fade(theme->text, 0.7f) : theme->textDim, 1);
    }
}

// The dialog about a server: which one to connect to, whether to trust one seen for the first time or whose key changed, its password, that it
// takes only a key, and what the list keeps of it.
function void Prog__ServerDialog(Prog_State *state, const Prog_Metrics *m)
{
    u32 ask = state->serverAsk;
    b32 connect = ask == Prog_ServerAsk_Connect, edit = ask == Prog_ServerAsk_Edit;
    const Prog_Server *server = ask && !connect ? Prog_ServerOf(state, state->serverAsked) : NULL;
    if (!server && !connect) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    if (ask == Prog_ServerAsk_Trust || ask == Prog_ServerAsk_NewKey || ask == Prog_ServerAsk_Key) {
        const P_ServerReply *reply = &server->reply;
        String details[4] = {0}, title = {0}, note = {0};
        u32 count = 0;
        if (ask == Prog_ServerAsk_Trust) {
            title = StrFormat(frame, TrF("Trust the server %S?"), server->name);
            details[count++] = Tr("This is the first connection to it. Compare its key with the one its owner gave you:");
            details[count++] = reply->fingerprint;
        } else if (ask == Prog_ServerAsk_NewKey) {
            title = StrFormat(frame, TrF("The key of %S has changed"), server->name);
            details[count++] = Tr("The server may have been set up anew, or another computer may be answering in its place.");
            if (reply->known.length) details[count++] = StrFormat(frame, TrF("Before: %S"), reply->known);
            details[count++] = StrFormat(frame, TrF("Now: %S"), reply->fingerprint);
            note = Tr("Connect only if you know why.");
        } else {
            title = StrFormat(frame, TrF("%S lets in only with a key"), server->name);
            details[count++] = Tr("None of the keys on this computer was accepted. Choose the file of the one the server knows.");
        }
        R_Color tint = ask == Prog_ServerAsk_NewKey ? theme->danger : theme->accent;
        Prog__Answer answer = Prog__Question(S("ServerAsk"), ask == Prog_ServerAsk_NewKey ? Icon_TriangleAlert : ask == Prog_ServerAsk_Key ? Icon_LockKeyhole : Icon_Server, title, details, count, note,
                                             ask == Prog_ServerAsk_NewKey ? Tr("Don't Connect") : (String){0}, (String){0},
                                             ask == Prog_ServerAsk_Trust ? Tr("Trust") : ask == Prog_ServerAsk_NewKey ? Tr("Trust the New Key") : Tr("Choose Key File..."), tint, m);
        if (!answer.answered) return;
        if (answer.confirmed && ask == Prog_ServerAsk_Key) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, answer.order);
        else Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
        return;
    }
    // The boxes that take text, grown into place as the questions are.
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, edit ? S("ServerEdit") : connect ? S("ServerConnect") : S("ServerPassword")), revealKey = UI_KeyFromStr(panelKey, S("Reveal"));
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(revealKey, S("Fade"))), grow = Prog__PopupGrow(revealKey);
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, (theme->background.a < 1 ? 0 : 0.35f) * opacity } });
    // A press beside it leaves it open, as what was typed would be lost.
    UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(panelKey, S("Catcher")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    String title = edit ? Tr("Edit Server") : Tr("Connect to Server"), asks = Tr("Type the server's password...");
    if (server && !edit) {
        const P_ServerReply *reply = &server->reply;
        String who = {0};
        b32 plain = Prog_AsksPassword(reply->question, &who) || !reply->question.length;
        title = plain ? StrFormat(frame, TrF("Password for %S"), who.length ? who : Prog_ServerShown(server->root)) : Prog__TrimSpaces(reply->question);
        if (!plain) asks = (String){0};
    }
    // A label before each box, but for a password alone, which the title names; the port shares the address's line.
    const String names[Prog_ServerField_Count] = { Tr("Name"), Tr("Address"), Tr("Port"), Tr("User"), Tr("Password"), Tr("Key File") };
    const String hints[Prog_ServerField_Count] = { server ? Prog_ServerShown(server->root) : (String){0}, NoTr("example.com"), NoTr("22"), Tr("for example, root"),
                                                   connect ? Tr("not needed with a key") : asks, Tr("found by itself") };
    b32 trying = server && !edit && server->job, remembers = !edit && P_ServerRemembers(), keys = !edit && P_ServerTakesKeys();
    u32 fields[Prog_ServerField_Count], count = Prog_ServerFields(state, fields), rows = 0;
    f32 label = 0, field = floorf(m->bar * 0.9f), gap = m->gap;
    for (u32 i = 0; i < count; ++i) {
        if (fields[i] == Prog_ServerField_Port) continue;
        ++rows;
        if (count > 1) label = MaxF32(label, floorf(R_TextWidth(m->font, names[fields[i]]) + m->inset * 1.5f));
    }
    // As wide as its buttons need, in any language.
    String cancels = Tr("Cancel"), confirms = edit ? Tr("Save") : trying ? Tr("Connecting...") : Tr("Connect"), key = Tr("Choose Key File...");
    f32 least = Prog__DialogButtonWidth(cancels, m) + MaxF32(Prog__DialogButtonWidth(Tr("Connect"), m), Prog__DialogButtonWidth(confirms, m)) + gap + 2 * m->inset;
    if (keys) least += R_TextWidth(m->font, key) + gap + m->inset;
    f32 width = floorf(MinF32(MaxF32(m->line * (label > 0 ? 29.0f : 24.0f), least), view.x1 - view.x0 - 2 * m->inset)), inner = width - 2 * m->inset;
    // What is wrong with what was typed, or why the server could not be reached.
    String wrong = state->serverError.length ? Prog_Tr(state->serverError) : (String){0}, said[2];
    if (state->serverWrong == Prog_ServerField_Address) wrong = edit ? Tr("This is not a server's address, or it is in the list already.") : Tr("This is not a server's address.");
    if (state->serverWrong == Prog_ServerField_Port) wrong = Tr("A port is a number from 1 to 65535.");
    if (state->serverWrong == Prog_ServerField_User) wrong = Tr("This is not a user's name.");
    if (state->serverWrong == Prog_ServerField_Password) wrong = Tr("The server did not accept that password.");
    u32 saidCount = wrong.length ? Prog__WrapLines(frame, m->font, wrong, inner, inner, said, CArrayCount(said)) : 0;
    f32 noted = saidCount ? floorf((f32)saidCount * m->line + gap) : 0;
    // The hosts of ~/.ssh/config that what is typed as the address could be, under the buttons, which stay where they are as those change.
    u32 hosts[Prog_ShownSshHosts], offered = connect ? Prog_SshMatches(state, hosts, Prog_ShownSshHosts) : 0, shown = Min(offered, (u32)Prog_ShownSshHosts);
    f32 list = shown ? floorf(m->separator + m->inset + m->row * (f32)(shown + 1)) : 0;
    f32 height = floorf(m->row + floorf(gap * 0.5f) + (f32)rows * (field + gap) - gap + (remembers ? m->row : 0) + noted + gap + m->bar + 2 * m->inset + list);
    f32 shownWidth = floorf(width * grow), shownHeight = floorf(height * grow), radius = m->radius * 2;
    // Its top stays where it is as what is wrong and the hosts come and go.
    f32 room = view.y1 - view.y0, top = MaxF32(0, MinF32((room - (height - list - noted)) * 0.4f, room - height - m->inset));
    UI_Vec2 at = { floorf((view.x1 - view.x0 - shownWidth) * 0.5f), floorf(top + (height - shownHeight) * 0.5f) };
    Prog__DropShadow(at.x, at.y, shownWidth, shownHeight, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ at.x - floorf((width - shownWidth) * 0.5f), at.y - floorf((height - shownHeight) * 0.5f) });
    UI_SetNextScale(grow);
    UI_SetNextOpacity(opacity);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
    UI_Block *panel = UI_AddBlockFromKey(panelKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_MouseClickable);
    UI_Parent(panel) {
        Prog__Label(Prog__Ellipsize(frame, m->font, title, inner), UI_Flex(), m->row, 0, theme->text, 0);
        Prog__Spacer(UI_Flex(), UI_Pixels(floorf(gap * 0.5f)));
        for (u32 i = 0, row = 0; i < count; ++i) {
            u32 index = fields[i];
            if (index == Prog_ServerField_Port) continue;
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(line) {
                if (label > 0) Prog__Label(names[index], UI_Pixels(label), field, 0, theme->textDim, 0);
                Prog__ServerField(state, index, hints[index], UI_Flex(), m);
                if (index == Prog_ServerField_Address) {
                    Prog__Spacer(UI_Pixels(m->inset), UI_Pixels(field));
                    Prog__Label(names[Prog_ServerField_Port], UI_TextContent(), field, 0, theme->textDim, 0);
                    Prog__Spacer(UI_Pixels(gap), UI_Pixels(field));
                    Prog__ServerField(state, Prog_ServerField_Port, hints[Prog_ServerField_Port], UI_Pixels(floorf(R_TextWidth(m->font, S("65535")) + 2.5f * gap + 2 * m->stroke)), m);
                }
                if (index == Prog_ServerField_Key) {
                    Prog__Spacer(UI_Pixels(floorf(gap * 0.75f)), UI_Pixels(field));
                    UI_Interaction pick = Prog__TextButton(S("ServerPickKey"), Icon_FolderFilled, m->icons, UI_Pixels(field), field, 0, theme->icon, theme->text, theme->iconDisabled, true, m);
                    if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, pick.clickOrder);
                    Prog__PopupTooltip(state, key);
                }
            }
            if (++row < rows) Prog__Spacer(UI_Flex(), UI_Pixels(gap));
        }
        if (remembers) {
            f32 box = floorf(12.8f * m->scale + 0.5f);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ label, 0, 0, 0 });
            UI_Block *line = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ServerRemember")), UI_Flag_LeftMouseClickable);
            UI_Interaction toggle = UI_InteractionFromBlock(line);
            if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerRemember, 0, 0, toggle.clickOrder);
            UI_Parent(line) {
                b32 on = state->serverRemember;
                UI_SetNextPrefWidth(UI_Pixels(box));
                UI_SetNextPrefHeight(UI_Pixels(box));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = theme->accent, .border = on ? theme->accent : theme->textDim, .text = Prog__OnAccent() });
                UI_SetNextText(Icon_Check);
                UI_AddBlock(UI_Flag_DrawBorder | (on ? UI_Flag_DrawBackground | UI_Flag_DrawText : 0));
                Prog__Label(Tr("Remember in Windows"), UI_Flex(), m->row, gap, theme->text, 0);
            }
        }
        if (saidCount) Prog__Spacer(UI_Flex(), UI_Pixels(gap));
        for (u32 i = 0; i < saidCount; ++i) Prog__Label(said[i], UI_Flex(), m->line, 0, theme->danger, 0);
        Prog__Spacer(UI_Flex(), UI_Flex());
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(buttons) {
            if (keys) {
                UI_Interaction pick = Prog__TextButton(S("ServerKeyLink"), key, NULL, UI_TextContent(), field, floorf(gap * 0.5f), theme->textMatch, theme->textMatch, theme->textDim, !trying, m);
                if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, pick.clickOrder);
            }
            Prog__Spacer(UI_Flex(), UI_Pixels(m->bar));
            UI_Interaction cancel = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Cancel")), cancels, theme->text, Prog__Fade(theme->text, 0.08f), m);
            Prog__Spacer(UI_Pixels(gap), UI_Pixels(m->bar));
            b32 ready = edit || (!trying && state->serverFields[connect ? Prog_ServerField_Address : Prog_ServerField_Password].length);
            R_Color tint = ready ? theme->accent : theme->textDim;
            UI_Interaction confirm = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Confirm")), confirms, tint, Prog__Fade(tint, 0.16f), m);
            if (cancel.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 0, 0, cancel.clickOrder);
            if (confirm.clicked && ready) Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 1, 0, confirm.clickOrder);
        }
        if (shown) {
            Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
            Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *heading = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(heading) {
                UI_SetNextFont(m->detail);
                Prog__Label(Tr("From ~/.ssh/config"), UI_Flex(), m->row, 0, theme->textDim, 0);
                UI_SetNextFont(m->detail);
                if (offered > shown) Prog__Label(StrFormat(frame, TrF("and %u more"), offered - shown), UI_TextContent(), m->row, 0, theme->textDim, 1);
            }
            for (u32 i = 0; i < shown; ++i) Prog__SshHostRow(state, hosts[i], state->serverPick == i + 1, inner, m);
        }
    }
}

function void Prog__PaletteBody(Prog_State *state, const Prog_Metrics *m);

// The palette, Go To, Search Tabs or Options while open, and for a moment after they close as they fade out.
function void Prog__Palette(Prog_State *state, const Prog_Metrics *m)
{
    if (state->paletteOpen) {
        state->paletteShown = true;
        state->paletteFade = 1;
        Prog__PaletteBody(state, m);
        return;
    }
    if (state->paletteShown) {
        state->paletteShown = false;
        state->paletteClosedAt = UI->animate ? UI->nowMicroseconds : 0;
    }
    if (!state->paletteClosedAt) return;
    // Gone in 120 ms, quickly at first (Sonora's quick motion, ease-out-quint).
    f32 since = (f32)(UI->nowMicroseconds - Min(state->paletteClosedAt, UI->nowMicroseconds)) / 120000.0f;
    state->paletteFade = 1 - Prog__Bezier(since, 0.22f, 1, 0.36f, 1);
    if (since >= 1 || state->paletteFade < 0.01f) {
        state->paletteClosedAt = 0;
        return;
    }
    UI_KeepAnimating();
    UI_NoInput() Prog__PaletteBody(state, m);
}

function void Prog__PaletteBody(Prog_State *state, const Prog_Metrics *m)
{
    if (state->paletteMode == Prog_PaletteMode_GoTo) {
        Prog__GoTo(state, m);
        return;
    }
    if (state->paletteMode == Prog_PaletteMode_Tabs) {
        Prog__TabSearch(state, m);
        return;
    }
    if (state->paletteMode == Prog_PaletteMode_Layouts) {
        Prog__LayoutsPicker(state, m);
        return;
    }
    // The font dropdown opens over the Settings screen, under its button.
    if (state->paletteMode == Prog_PaletteMode_Fonts) {
        Prog__FontsDropdown(state, m);
        return;
    }
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PaletteCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, outside.pressOrder);
    Prog_PaletteRow rows[Prog_MaxPaletteRows];
    u32 count = Prog_PaletteMatches(state, rows);
    state->paletteHighlight = count ? Min(state->paletteHighlight, count - 1) : 0;
    String typed = Prog_EditText(&state->palette), other = Prog_OtherLayout(&state->frameArena, typed);
    b32 searching = typed.length > 0;
    // A row's group, and whether it is the group's heading rather than one of its rows.
#define Prog__RowGroup(i) ((u32)rows[i].group)
#define Prog__RowHeading(i) (rows[i].kind == Prog_CommandKind_None)
    // A group opened or closed eases its rows into sight or out of it, as a list's groups do: `easeShown` of their height shows, in a clip, and the rows after it move by what is hidden.
    b32 easing = false;
    u32 easeRows = 0, easeFirst = UINT32_MAX;
    f32 easeShown = 0;
    if (state->paletteEaseStart && !searching) {
        // Eased in and out, cubic, over 180 ms, which starts and lands softly where a decay would leap off at once.
        f32 since = (f32)(UI->nowMicroseconds - Min(state->paletteEaseStart, UI->nowMicroseconds)) / 1e6f, t = UI->animate ? MinF32(since / 0.18f, 1) : 1;
        f32 eased = t < 0.5f ? 4 * t * t * t : 1 - (2 - 2 * t) * (2 - 2 * t) * (2 - 2 * t) * 0.5f;
        for (u32 i = 0; i < count; ++i) {
            if (Prog__RowHeading(i) || Prog__RowGroup(i) != state->paletteEaseGroup) continue;
            if (easeFirst == UINT32_MAX) easeFirst = i;
            ++easeRows;
        }
        // One shut drops its rows once it has, the last frame showing none of them.
        easing = easeRows > 0;
        easeShown = state->paletteEaseFolding ? 1 - eased : eased;
        if (t >= 1) {
            state->paletteEaseStart = 0;
            easeShown = state->paletteEaseFolding ? 0 : 1;
            easing = easing && state->paletteEaseFolding;
        } else {
            UI_KeepAnimating();
        }
    }
    f32 s = m->scale, line = m->separator;
    f32 field = floorf(39.2f * s + 0.5f), footer = floorf(31.2f * s + 0.5f), pad = floorf(4.0f * s + 0.5f);
    f32 row = floorf((state->paletteCompact ? 24.0f : 40.8f) * s + 0.5f) + line;
    // A font taller than the reference's grows the rows rather than cutting off the description under the label.
    if (!state->paletteCompact) row = MaxF32(row, floorf(4.8f * s + 0.5f) + m->line + floorf(2.4f * s + 0.5f) + m->detail->lineHeight + line);
    f32 top = 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f), bottom = floorf(60.0f * s + 0.5f);
    // The box reaches down to the bottom margin, with as many rows as fit and the next one cut off under them, with lines between them.
    // The list scrolls only as far as keeps the highlight wholly in sight, unless the wheel scrolled it.
    f32 room = view.y1 - view.y0 - top - bottom - field - 2 * line - footer - 2 * pad;
    u32 visible = (u32)MaxF32(floorf((room + line) / row), 1.0f);
    if (!state->paletteWheeled && state->paletteHighlight < state->paletteScroll) state->paletteScroll = state->paletteHighlight;
    if (!state->paletteWheeled && state->paletteHighlight >= state->paletteScroll + visible) state->paletteScroll = state->paletteHighlight - visible + 1;
    state->paletteScroll = count > visible ? Min(state->paletteScroll, count - visible) : 0;
    // Of the easing rows' height, what is hidden, which the box gives up while no rows below fill it.
    f32 easeBody = (f32)easeRows * row, easeHidden = easing ? floorf(easeBody * (1 - easeShown) + 0.5f) : 0;
    // The list is as tall as its rows, or the room while they overflow it, whatever its scroll: at the end the last row lines up with its
    // bottom. The rows slide to where the scroll stops rather than jump, a pixel offset from the row the scroll is on.
    f32 total = (f32)count * row - line - easeHidden, inner = MinF32(total, room), most = MaxF32(0, total - inner);
    b32 overflows = most > 0.5f;
    f32 scrolled = count > visible ? UI_Animate(UI_KeyFromStr(0, S("PaletteScroll")), (f32)state->paletteScroll, (f32)state->paletteScroll) : 0;
    f32 pixel = MinF32(scrolled * row, most);
    u32 first = Min((u32)(pixel / row), count ? count - 1 : 0), shown = Min(count - first, visible + 2 + (easing ? easeRows : 0));
    f32 lag = pixel - (f32)first * row;
    f32 width = floorf(Prog__PaletteWidth(view.x1 - view.x0, margin, s));
    f32 listHeight = inner + 2 * pad;
    f32 height = field + line + listHeight + line + footer;
    // It rises into place as it opens and fades as it closes, at its own size throughout.
    Prog__PopupLook look = Prog__PaletteLook(state, UI_KeyFromStr(0, S("PaletteReveal")));
    f32 opacity = look.opacity;
    f32 radius = floorf(8.0f * s + 0.5f), x = floorf((view.x1 - view.x0 - width) * 0.5f);
    UI_SetNextScale(look.scale);
    Prog__DropShadow(x, top, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Palette")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.8f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, 0);
        // Round along the box's top corners, which its clip alone would leave square.
        box->props.cornerRadius = radius;
        box->props.shape = R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight;
        UI_Parent(box) {
            Prog__SearchIcon(floorf(22.4f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.length) {
                    // Placed as the edit's own text is.
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Select a command..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->palette, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            // The descriptions' switch, lit while they are hidden, then a line before the close button.
            UI_Key detailsKey = UI_KeyFromStr(0, S("PaletteDetailsButton"));
            b32 lit = state->paletteCompact || UI->hotKey == detailsKey;
            R_Color wash = theme->selection;
            wash.a *= theme->hoverAmount.r;
            UI_SetNextPrefWidth(UI_Pixels(Prog__ToolbarButtonWidth(m)));
            UI_SetNextPrefHeight(UI_Pixels(Prog__ToolbarButtonHeight(m)));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = wash, .text = lit ? theme->text : theme->icon });
            UI_SetNextFont(m->icons);
            UI_SetNextText(state->paletteCompact ? Icon_FileX : Icon_FileText);
            UI_Block *details = UI_AddBlockFromKey(detailsKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (lit ? UI_Flag_DrawBackground : 0));
            Prog__NoteTooltip(state, Prog_CommandKind_PaletteToggleDetails, Tr("Toggle Extra Details"));
            // Over the palette, which keeps the window's other tips out.
            if (state->tooltipKey == details->key) state->tooltipAbove = true;
            UI_Interaction toggle = UI_InteractionFromBlock(details);
            if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteToggleDetails, 0, 0, toggle.clickOrder);
            f32 apart = floorf(6.4f * s + 0.5f);
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(field));
            Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(field));
            UI_Interaction close = Prog__CloseButton(S("PaletteCloseButton"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        const String *groupNames = Prog_CommandGroupNames;
        // The groups in front of found commands are as wide as the widest name, as some languages' are long.
        f32 groupWidth = floorf(63.2f * s + 0.5f);
        for (u32 g = 0; g < Prog_CommandGroup_Count; ++g) groupWidth = MaxF32(groupWidth, ceilf(R_TextWidth(m->font, Prog_Tr(groupNames[g])) + m->gap));
        // Room on the right for the scroll bar while there is one.
        f32 bar = floorf(6.4f * s + 0.5f), side = floorf(6.4f * s + 0.5f), gutter = overflows ? floorf(19.2f * s + 0.5f) : side;
        UI_SetNextChildrenPadding((UI_Padding){ side, pad - floorf(lag), gutter, pad + floorf(lag) });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            UI_Block *easeBlock = NULL, *easeParent = NULL;
            for (u32 i = first; i < first + shown; ++i) {
                // The easing group's rows go in a clip as tall as what shows of them below the scroll.
                b32 eases = easing && !Prog__RowHeading(i) && Prog__RowGroup(i) == state->paletteEaseGroup;
                if (eases && !easeBlock) {
                    f32 above = (f32)(i - easeFirst) * row, inSight = (f32)(Min(easeFirst + easeRows, first + shown) - i) * row;
                    easeBlock = Prog__Box(UI_Flex(), UI_Pixels(MinF32(MaxF32(0, easeBody - easeHidden - above), inSight)), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
                    easeParent = UI_PushParent(easeBlock);
                }
                if (!eases && easeBlock) {
                    UI_PopParent(easeParent);
                    easeBlock = NULL;
                }
                Prog_PaletteRow at = rows[i];
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Palette/%u/%u", (u32)at.group, (u32)at.kind));
                b32 highlighted = i == state->paletteHighlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line, slot = floorf(21.6f * s + 0.5f);
                // The pointer's row is the highlight's color washed out, inside its outline; a command that would do nothing now is dimmed,
                // and highlighted in that washed-out color.
                R_Color washed = theme->selection;
                washed.a *= theme->hoverAmount.r;
                b32 able = at.kind == Prog_CommandKind_None || Prog_CommandAvailable(state, (Prog_CommandKind)at.kind);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(12.0f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = highlighted && able ? theme->selection : washed, .border = theme->selection });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0) | (hot ? UI_Flag_DrawBorder : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    // The highlight shows a row that would do nothing in full, on its washed-out color.
                    R_Color icon = highlighted ? theme->text : able ? theme->icon : theme->iconDisabled, named = able || highlighted ? theme->text : theme->textDim;
                    if (at.kind == Prog_CommandKind_None) {
                        // A group's title, which opens and closes it.
                        b32 open = !(state->paletteFolded & (1u << at.group));
                        Prog__Icon(Prog_CommandGroupIcon(at.group), slot, face, icon, 0, m);
                        Prog__Label(Prog_Tr(groupNames[at.group]), UI_Flex(), face, 0, theme->text, 0);
                        Prog__Icon(Prog__FoldGlyph(key, open), floorf(m->line * 1.2f), face, icon, 0.5f, m);
                    } else {
                        String label = Prog_CommandLabel((Prog_CommandKind)at.kind), tooltip = Prog_CommandTooltip((Prog_CommandKind)at.kind);
                        if (searching) {
                            // A command found by searching shows its group in front of it, and a check in place of its icon while it is on.
                            Prog__Icon(Prog_CommandChecked(state, (Prog_CommandKind)at.kind) ? Icon_Check : Prog_CommandGroupIcon(at.group), slot, face, icon, 0, m);
                            Prog__Label(Prog_Tr(groupNames[at.group]), UI_Pixels(groupWidth), face, 0, named, 0);
                            Prog__Icon(Icon_ChevronRight, floorf(20.8f * s + 0.5f), face, icon, 0, m);
                        } else if (Prog_CommandChecked(state, (Prog_CommandKind)at.kind)) {
                            // A check, as the menus have, for the view, the sort and the grouping shown now.
                            Prog__Icon(Icon_Check, slot + floorf(1.6f * s + 0.5f), face, icon, 0, m);
                        } else {
                            Prog__Spacer(UI_Pixels(slot + floorf(1.6f * s + 0.5f)), UI_Pixels(face));
                        }
                        // What was typed shows in the match color, in the label and in the description.
                        u8 *labelMarks = searching ? ArenaPushArray(&state->frameArena, label.length + 1, u8) : NULL;
                        u8 *tooltipMarks = searching ? ArenaPushArray(&state->frameArena, tooltip.length + 1, u8) : NULL;
                        if (searching) Prog_PaletteScore(label, tooltip, typed, other, labelMarks, tooltipMarks);
                        UI_SetNextPrefWidth(UI_Flex());
                        UI_SetNextPrefHeight(UI_Pixels(face));
                        UI_SetNextChildrenLayout(UI_Layout_Vertical);
                        UI_SetNextChildrenPadding((UI_Padding){ 0, state->paletteCompact ? floorf((face - m->line) * 0.5f) : floorf(4.8f * s + 0.5f), 0, 0 });
                        UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                        UI_Parent(texts) {
                            Prog__MarkedText(label, labelMarks, m->font, m->line, named);
                            if (!state->paletteCompact) {
                                Prog__Spacer(UI_Flex(), UI_Pixels(floorf(2.4f * s + 0.5f)));
                                R_Color described = theme->textDim;
                                if (!able && !highlighted) described.a *= 0.6f;
                                Prog__MarkedText(tooltip, tooltipMarks, m->detail, m->detail->lineHeight, highlighted ? theme->text : described);
                            }
                        }
                        // The highlighted row's buttons star it into Quick or out of it, bring back its default hotkeys once they changed and add a
                        // new one; then its chips, which a click rebinds.
                        if (highlighted) {
                            b32 quick = Prog_IsQuick(state, (Prog_CommandKind)at.kind);
                            UI_Interaction star = Prog__TextButton(StrFormat(&state->frameArena, "PaletteQuick/%u", (u32)at.kind), quick ? Icon_StarFilled : Icon_Star, m->icons,
                                                                   UI_Pixels(slot), face, 0, theme->text, theme->text, theme->iconDisabled, true, m);
                            if (star.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteQuickToggle, at.kind, 0, star.clickOrder);
                            Prog__PopupTooltip(state, quick ? Tr("Remove from Quick.") : Tr("Add to Quick."));
                            if (Prog_HotkeysChanged(state, (Prog_CommandKind)at.kind)) {
                                UI_Interaction restore = Prog__TextButton(StrFormat(&state->frameArena, "PaletteRestore/%u", (u32)at.kind), Icon_RotateCcw, m->icons, UI_Pixels(slot), face, 0,
                                                                          theme->text, theme->text, theme->iconDisabled, true, m);
                                if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRestore, at.kind, 0, restore.clickOrder);
                                Prog__PopupTooltip(state, Tr("Restore default hotkeys."));
                            }
                            UI_Interaction add = Prog__TextButton(StrFormat(&state->frameArena, "PaletteAdd/%u", (u32)at.kind), Icon_Plus, m->icons, UI_Pixels(slot), face, 0,
                                                                  theme->text, theme->text, theme->iconDisabled, true, m);
                            if (add.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, at.kind, 0, add.clickOrder)->target = Prog_NewHotkeySlot;
                            Prog__PopupTooltip(state, Tr("Assign new hotkey."));
                        }
                        Prog_HotkeyChip chips[4];
                        u32 chipCount = Prog_HotkeyChips(&state->frameArena, state, (Prog_CommandKind)at.kind, chips, CArrayCount(chips));
                        for (u32 c = 0; c < chipCount; ++c) {
                            Prog__Spacer(UI_Pixels(floorf(3.2f * s + 0.5f)), UI_Pixels(face));
                            Prog__HotkeyChipButton(state, NoTr("Palette"), (Prog_CommandKind)at.kind, &chips[c], face, highlighted, m);
                        }
                    }
                }
                if (i + 1 < first + shown) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
            }
            if (easeBlock) UI_PopParent(easeParent);
#undef Prog__RowGroup
#undef Prog__RowHeading
            if (overflows) {
                // The scroll bar: a thumb as long as the share of the rows shown, where they are among all of them. It sits in the list's padding,
                // which moves up with the rows while they slide part of a row, so it is moved back down by as much. Dragged, the list scrolls to
                // the row nearest where it is taken, and stays there rather than following the highlight.
                f32 track = listHeight - 2 * pad, thumb = MaxF32(floorf(track * inner / total), row);
                f32 wanted = Prog__ListScrollBar(state, S("PaletteScrollBar"), width - side - gutter, floorf(lag), gutter, bar, track, thumb, floorf((track - thumb) * pixel / most), pixel, total);
                if (wanted >= 0) {
                    f32 to = wanted / MaxF32(1, track - thumb) * most;
                    state->paletteScroll = Min((u32)floorf(to / row + 0.5f), count - visible);
                    state->paletteWheeled = true;
                }
            }
        }
        // The keys that work the palette.
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "Up", "Down", 0, "Enter", 0, "Escape", 0 };
        local_persist const String words[] = { {0}, {0}, TrInit("to navigate"), {0}, TrInit("to use"), {0}, TrInit("to dismiss") };
        // In its own band, unless the box is already in the menus' color, which a second coat would darken.
        Prog__PaletteHints(keys, words, CArrayCount(keys), footer, theme->background.a < 1 ? (R_Color){0} : theme->menu, radius, m);
    }
    // The outline over everything inside, so that rows do not cover it.
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// The name of the file a transfer is copying, read again while the job rewrites it; empty before the first.
function String Prog__TransferName(Arena *arena, P_Progress *progress)
{
    char *name = ArenaPushArrayNoZero(arena, CArrayCount(progress->name), char);
    for (u32 tries = 0; tries < 100; ++tries) {
        u32 version = atomic_load(&progress->nameVersion);
        if (version & 1) continue;
        u64 length = 0;
        while (length + 1 < CArrayCount(progress->name) && (name[length] = atomic_load_explicit(&progress->name[length], memory_order_relaxed))) ++length;
        atomic_thread_fence(memory_order_acquire);
        if (atomic_load_explicit(&progress->nameVersion, memory_order_relaxed) == version) return StrMake(name, length);
    }
    return (String){0};
}

// Copies and moves that take a while, in cards at the bottom right: what goes where, the file being copied, how far it is, and a question when a name is taken.
// How long a warning and an info show, from when they came or were last under the pointer, and how long they take to fade.
enum { Prog_NoticeInfoMicroseconds = 3000000, Prog_NoticeWarningMicroseconds = 6000000, Prog_NoticeFadeMicroseconds = 300000 };

// How long `notice` has left before it is gone, or UINT64_MAX for an error or one made to stay, which stays until closed.
function u64 Prog_NoticeLeft(const Prog_Notice *notice, u64 now)
{
    if (notice->kind == Prog_NoticeKind_Error || notice->action || notice->stays) return UINT64_MAX;
    u64 lasts = notice->kind == Prog_NoticeKind_Warning ? Prog_NoticeWarningMicroseconds : Prog_NoticeInfoMicroseconds, gone = now - Min(notice->since, now);
    return gone < lasts ? lasts - gone : 0;
}

// A card narrower than this puts on lines of their own what a wide one has side by side.
function b32 Prog__NarrowCard(f32 width, const Prog_Metrics *m)
{
    return width < m->line * 22;
}

// The buttons that mute a notice's kind and copy its message.
function void Prog__NoticeButtons(Prog_State *state, const Prog_Notice *notice, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    // A warning or an info can be muted; an error only by hand, in MutedNotices.conf.
    if (notice->kind != Prog_NoticeKind_Error && notice->keyLength) {
        UI_Interaction mute = Prog__TextButton(StrFormat(frame, "NoticeMute/%" PRIu64, notice->id), Icon_BellOff, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                               theme->icon, theme->text, theme->iconDisabled, true, m);
        if (mute.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeMute, notice->id, 0, mute.clickOrder);
        Prog__PopupTooltip(state, Tr("Don't show this again."));
    }
    UI_Interaction copy = Prog__TextButton(StrFormat(frame, "NoticeCopy/%" PRIu64, notice->id), Icon_Copy, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                           theme->icon, theme->text, theme->iconDisabled, true, m);
    if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeCopy, notice->id, 0, copy.clickOrder);
    Prog__PopupTooltip(state, Tr("Copy the message."));
}

// The notices over the copy and move cards of `stack`, the newest lowest: the kind's icon in its color, the title, how many times it came,
// and buttons to mute it, copy it and close it, over its message, a few lines at most; a narrow card has the first two under its message.
// A notice under the pointer does not fade.
function void Prog__Notices(Prog_State *state, Prog__CardStack stack, const Prog_Metrics *m)
{
    if (!state->noticeCount) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    u64 now = PlatformNowMicroseconds();
    f32 width = floorf(MinF32(m->line * 26, stack.corner.x1 - stack.corner.x0 - 2 * stack.margin)), pad = m->inset * 0.75f, lineHeight = m->detail->lineHeight + floorf(1.6f * m->scale + 0.5f);
    f32 slot = floorf(m->line * 1.6f + 0.5f), bottom = stack.bottom;
    b32 narrow = Prog__NarrowCard(width, m);
    for (u32 n = state->noticeCount; n-- > 0;) {
        Prog_Notice *notice = &state->notices[n];
        u64 left = Prog_NoticeLeft(notice, now);
        if (!left) continue;
        R_Color tint = notice->kind == Prog_NoticeKind_Error ? theme->danger : notice->kind == Prog_NoticeKind_Warning ? Prog__GitInk(Prog_GitMark_Modified) : theme->accent;
        String icon = notice->kind == Prog_NoticeKind_Error ? Icon_CircleX : notice->kind == Prog_NoticeKind_Warning ? Icon_TriangleAlert : Icon_Info;
        String title = StrMake((const char *)notice->title, notice->titleLength), message = StrMake((const char *)notice->message, notice->messageLength);
        String lines[4];
        u32 lineCount = Prog__WrapLines(frame, m->detail, message, width - 2 * pad - slot, width - 2 * pad - slot, lines, CArrayCount(lines));
        // The title beside the close button, and the mute and copy buttons on a wide card, going on to a second line, under them, where it is longer.
        f32 room = width - 2 * pad - slot - Prog__ToolbarButtonWidth(m) - (narrow ? 0 : 2) * m->row - (notice->count > 1 ? m->line * 2 : 0) - m->gap;
        String titles[2] = { title };
        u32 titleCount = Max(Prog__WrapLines(frame, m->font, title, MaxF32(0, room), width - 2 * pad - slot, titles, CArrayCount(titles)), 1u);
        f32 actionHeight = notice->action ? m->bar : narrow ? m->row : 0;
        f32 height = 2 * pad + m->row + (f32)(titleCount - 1) * m->line + (f32)lineCount * lineHeight + actionHeight;
        bottom -= height + m->gap;
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Notice/%" PRIu64, notice->id));
        // It fades in its last moment, and comes in as the menus do.
        f32 opacity = MinF32(Prog__FadeIn(key), left < Prog_NoticeFadeMicroseconds ? (f32)left / (f32)Prog_NoticeFadeMicroseconds : 1);
        // Over a shadow, as the dialogs are, which sets it apart from the see-through window under it.
        Prog__CardShadow(stack.corner, view, stack.corner.x1 - view.x0 - width - stack.margin, floorf(bottom), width, height, opacity, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ stack.corner.x1 - view.x0 - width - stack.margin, floorf(bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog__FloatingBlur(m));
        UI_SetNextOpacity(opacity);
        R_Color edge = tint;
        edge.a *= 0.7f;
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = edge });
        UI_Block *card = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        b32 hovered = UI->hotKey && (UI->hotKey == key || UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeCopy/%" PRIu64, notice->id)) ||
                                     UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeMute/%" PRIu64, notice->id)) ||
                                     UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeClose/%" PRIu64, notice->id)));
        if (hovered && notice->kind != Prog_NoticeKind_Error) notice->since = now;
        UI_Parent(card) {
            UI_Block *head = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(head) {
                Prog__Icon(icon, slot, m->row, tint, 0, m);
                Prog__Label(titles[0], UI_Flex(), m->row, 0, theme->text, 0);
                if (notice->count > 1) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(StrFormat(frame, "\u00D7%u", notice->count), UI_TextContent(), m->row, floorf(4.0f * m->scale + 0.5f), theme->textDim, 0);
                }
                if (!narrow) Prog__NoticeButtons(state, notice, m);
                UI_Interaction close = Prog__CloseButton(StrFormat(frame, "NoticeClose/%" PRIu64, notice->id), m);
                if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeClose, notice->id, 0, close.clickOrder);
            }
            for (u32 t = 1; t < titleCount; ++t) {
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(m->line), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__Spacer(UI_Pixels(slot), UI_Pixels(m->line));
                    Prog__Label(titles[t], UI_Flex(), m->line, 0, theme->text, 0);
                }
            }
            for (u32 l = 0; l < lineCount; ++l) {
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__Spacer(UI_Pixels(slot), UI_Pixels(lineHeight));
                    UI_SetNextFont(m->detail);
                    Prog__Label(lines[l], UI_Flex(), lineHeight, 0, theme->textDim, 0);
                }
            }
            // Its own button, at the right under the message, and a narrow card's others after it.
            if (notice->action || narrow) {
                UI_SetNextChildrenAlignment((UI_Vec2){ 1, 1 });
                UI_Block *actions = Prog__Box(UI_Flex(), UI_Pixels(actionHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(actions) {
                    Prog__Spacer(UI_Flex(), UI_Pixels(actionHeight));
                    if (notice->action) {
                        String label = StrMake((const char *)notice->actionLabel, notice->actionLength);
                        UI_Interaction act = Prog__TextButton(StrFormat(frame, "NoticeAction/%" PRIu64, notice->id), label, NULL, UI_TextContent(), Prog__ToolbarButtonHeight(m), m->inset,
                                                              theme->contentSelection, theme->contentSelection, theme->iconDisabled, true, m);
                        UI->parent->last->props.colors.background = theme->selection;
                        UI->parent->last->flags |= UI_Flag_DrawBackground;
                        if (act.clicked) Prog_QueueCommand(state, (Prog_CommandKind)notice->action, notice->id, 0, act.clickOrder);
                    }
                    if (narrow) Prog__NoticeButtons(state, notice, m);
                }
            }
        }
        if (left != UINT64_MAX) UI_KeepAnimating();
    }
}

// `milliseconds` as "1:23" or "1:02:03".
function String Prog__Clock(Arena *arena, u64 milliseconds)
{
    u64 seconds = milliseconds / 1000, hours = seconds / 3600;
    return hours ? StrFormat(arena, "%u:%02u:%02u", (u32)hours, (u32)(seconds / 60 % 60), (u32)(seconds % 60)) : StrFormat(arena, "%u:%02u", (u32)(seconds / 60), (u32)(seconds % 60));
}

// The panel in whose bottom right corner the card of a transfer into the folder of `targetHash` goes: the active one or another showing that
// folder, or else the one in the window's corner; while a panel is zoomed over the others, that one. UINT32_MAX for the window's corner.
function u32 Prog__CardPanel(const Prog_State *state, u64 targetHash, R_Rect view)
{
    if (state->zoomShownPanel) return Prog_PanelIndex(state, state->zoomShownPanel);
    u32 result = UINT32_MAX;
    for (u32 n = 0; n < state->panelCount; ++n) {
        u32 i = (state->currentPanel + n) % state->panelCount;
        const Prog_Panel *panel = &state->panels[i];
        String path = i == state->currentPanel ? state->directory.path : panel->directory.path;
        R_Rect rect = i == state->currentPanel ? state->panelRect : panel->panelRect;
        if (panel->inspectorOf || rect.x1 <= rect.x0) continue;
        if (targetHash && MapHashBytes(path.value, path.length) == targetHash) return i;
        if (rect.x1 >= view.x1 - 1 && rect.y1 >= view.y1 - 1) result = i;
    }
    return result;
}

// A transfer card's buttons that pause it and stop it.
function void Prog__TransferButtons(Prog_State *state, u32 slot, b32 paused, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Lucide draws these larger than its cross, which the smaller icons bring to its size.
    UI_Interaction pause = Prog__TextButton(StrFormat(&state->frameArena, "TransferPause/%u", slot), paused ? Icon_Play : Icon_Pause, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                            theme->icon, theme->text, theme->iconDisabled, true, m);
    if (pause.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferPause, slot, 0, pause.clickOrder);
    UI_Interaction cancel = Prog__TextButton(StrFormat(&state->frameArena, "TransferCancel/%u", slot), Icon_X, m->icons, UI_Pixels(m->row), m->row, 0,
                                             theme->icon, theme->text, theme->iconDisabled, true, m);
    if (cancel.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferCancel, slot, 0, cancel.clickOrder);
}

// The copy and move cards in the corners of the panels they go into, or at the bottom of the sidebar `sidebar` wide as it slides, the newest
// lowest; it gives the stack the notices go over.
function Prog__CardStack Prog__Transfers(Prog_State *state, f32 sidebar, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    u64 now = PlatformNowMicroseconds();
    f32 pad = m->inset * 0.75f;
    // Each panel's stack, then the window's and the sidebar's.
    u32 windowStack = Prog_MaxPanels, sidebarStack = Prog_MaxPanels + 1;
    Prog__CardStack stacks[Prog_MaxPanels + 2];
    for (u32 k = 0; k <= windowStack; ++k) {
        R_Rect corner = k == state->currentPanel ? state->panelRect : k < state->panelCount ? state->panels[k].panelRect : view;
        stacks[k] = (Prog__CardStack){ corner, m->inset, corner.y1 - view.y0 - m->pill - m->inset };
    }
    f32 edge = view.x0 + sidebar - m->separator;
    f32 snug = floorf(m->gap * 0.75f + 0.5f);
    // Over the sidebar's foot.
    stacks[sidebarStack] = (Prog__CardStack){ { edge - m->sidebar, view.y0, edge, view.y1 }, snug, view.y1 - view.y0 - snug - Prog__SidebarFooterHeight(m) };
    b32 inSidebar = state->noticesInSidebar && sidebar > m->separator;
    u64 torrentTarget = 0;
    for (u32 i = 0; i < Prog_TransferSlots; ++i) {
        Prog_Transfer *transfer = &state->transfers[i];
        P_Progress *progress = &transfer->progress;
        b32 asking = transfer->job && atomic_load(&progress->asking), paused = atomic_load(&progress->paused);
        u64 items = atomic_load(&progress->totalItems), doneItems = atomic_load(&progress->doneItems);
        u64 bytes = atomic_load(&progress->totalBytes), doneBytes = atomic_load(&progress->doneBytes);
        // Windows shows its own progress for copies outside archives, which leave the counts at zero and never show here.
        if (!transfer->job || !items || (!asking && now - transfer->started < UINT64_C(400000))) continue;
        String target = StrMake((const char *)transfer->target, transfer->targetLength);
        if (transfer->op == Prog_TransferOp_Torrent) torrentTarget = transfer->targetHash;
        // A question about a taken name needs a panel's room for its buttons.
        Prog__CardStack *at = &stacks[inSidebar && !asking ? sidebarStack : Min(Prog__CardPanel(state, transfer->targetHash, view), windowStack)];
        f32 width = floorf(MinF32(m->line * 26, at->corner.x1 - at->corner.x0 - 2 * at->margin));
        b32 narrow = Prog__NarrowCard(width, m);
        // An encoding's or a download's speed and time left stay whole after its name, which is cut short first; a narrow card has them under it.
        String name = Prog__TransferName(&state->frameArena, progress);
        Index dot = transfer->op >= Prog_TransferOp_CompressVideo ? StrIndexStr(name, S(" \u00B7 "), SSF_None) : (Index){0};
        String details = dot.exists ? StrFrom(name, dot.value) : (String){0};
        if (dot.exists) name = StrFromTo(name, 0, (i64)dot.value);
        f32 height = 2 * pad + m->row * 3 + (asking ? m->bar : 0) + (narrow ? m->gap + (details.length && !asking ? m->row : 0) : 0);
        at->bottom -= height + m->gap;
        // A card over a shadow and outlined as the dialogs are, which sets it apart from the see-through window under it.
        Prog__CardShadow(at->corner, view, at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom), width, height, 1, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog__FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = asking ? theme->accent : theme->hover });
        UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "Transfer/%u", i)),
                                            UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        // A click shows where it goes, whichever panel has the keyboard.
        UI_Interaction picked = UI_InteractionFromBlock(card);
        if (picked.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferReveal, i, 0, picked.clickOrder)->panel = 0;
        UI_Parent(card) {
            UI_Block *head = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(head) {
                b32 downloading = transfer->op == Prog_TransferOp_Download || transfer->op == Prog_TransferOp_Torrent || transfer->op == Prog_TransferOp_TorrentFetch;
                String title = downloading ? StrFormat(&state->frameArena, TrF("Downloading into %S"), target)
                             : transfer->op == Prog_TransferOp_CompressVideo ? StrFormat(&state->frameArena, TrN(items, "Compressing %u video", "Compressing %u videos"), (u32)items)
                             : transfer->op == Prog_TransferOp_ConvertAudio ? StrFormat(&state->frameArena, TrF("Converting into %S"), target)
                             : transfer->op == Prog_TransferOp_AudioTags ? Tr("Saving the tags")
                             : transfer->op == Prog_TransferOp_ExtractCover ? Tr("Saving the album cover")
                             : transfer->opening && transfer->server ? StrFormat(&state->frameArena, TrF("Downloading %S to open it"), target)
                             : transfer->opening ? StrFormat(&state->frameArena, TrF("Extracting %S to open it"), target)
                             : transfer->op == Prog_TransferOp_Pack ? StrFormat(&state->frameArena, TrN(items, "Compressing %u item into %S", "Compressing %u items into %S"), (u32)items, target)
                             : transfer->op == Prog_TransferOp_ExtractHere || transfer->op == Prog_TransferOp_ExtractToFolder ? StrFormat(&state->frameArena, TrF("Extracting into %S"), target)
                             : transfer->move ? StrFormat(&state->frameArena, TrN(items, "Moving %u item to %S", "Moving %u items to %S"), (u32)items, target)
                                              : StrFormat(&state->frameArena, TrN(items, "Copying %u item to %S", "Copying %u items to %S"), (u32)items, target);
                // A narrow card's title has the line to itself, its buttons going beside the name, and its percent beside the amount.
                b32 buttons = !narrow || asking;
                Prog__Label(Prog__Ellipsize(&state->frameArena, m->font, title, MaxF32(0, width - 2 * pad - (buttons ? 2 * m->row : 0))), UI_Flex(), m->row, 0, theme->text, 0);
                if (buttons) Prog__TransferButtons(state, i, paused, m);
            }
            if (asking) {
                String name = StrFromCStr(progress->conflictName);
                Prog__Label(StrFormat(&state->frameArena, TrF("\"%S\" is already in %S"), name, target), UI_Flex(), m->row, 0, theme->textHeading, 0);
                UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    struct { String label; P_Conflict answer; b32 shown; } choices[] = {
                        { Tr("Replace"), P_Conflict_Replace, !progress->conflictFolder },
                        { Tr("Keep Both"), P_Conflict_KeepBoth, true },
                        { Tr("Skip"), P_Conflict_Skip, true },
                    };
                    for (u32 c = 0; c < CArrayCount(choices); ++c) {
                        if (!choices[c].shown) continue;
                        UI_Interaction choice = Prog__TextButton(StrFormat(&state->frameArena, "TransferAnswer/%u/%u", i, c), choices[c].label, NULL, UI_TextContent(), m->bar * 0.8f, m->inset * 0.75f,
                                                                 c == 0 ? theme->danger : theme->text, theme->textHeading, theme->textDim, true, m);
                        if (choice.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswer, i, 0, choice.clickOrder)->target = (u64)choices[c].answer;
                        Prog__Spacer(UI_Pixels(m->gap * 0.5f), UI_Pixels(m->bar));
                    }
                    Prog__Spacer(UI_Flex(), UI_Pixels(m->bar));
                    // Only where more names may be taken.
                    if (items > 1) {
                        UI_Interaction all = Prog__TextButton(StrFormat(&state->frameArena, "TransferAll/%u", i), transfer->answerAll ? Tr("For all: on") : Tr("For all: off"), NULL, UI_TextContent(),
                                                              m->bar * 0.8f, m->inset * 0.75f, transfer->answerAll ? theme->textMatch : theme->textDim, theme->text, theme->textDim, true, m);
                        if (all.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswerAll, i, 0, all.clickOrder);
                    }
                }
            }
            // Bytes where there are any to copy; a move within one file system only counts its items.
            f32 done = bytes ? (f32)((f64)doneBytes / (f64)bytes) : (f32)((f64)doneItems / (f64)items);
            String percent = StrFormat(&state->frameArena, paused ? TrF("Paused at %u%%") : "%u%%", (u32)(UI__Clamp(done, 0, 1) * 100));
            if (!asking) {
                UI_Block *now = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(now) {
                    f32 room = width - 2 * pad - (narrow ? 2 * m->row : 2 * m->gap + R_TextWidth(m->font, details) + R_TextWidth(m->font, percent));
                    Prog__Label(Prog__Ellipsize(&state->frameArena, m->font, name, MaxF32(0, room)), UI_TextContent(), m->row, 0, theme->textDim, 0);
                    if (dot.exists && !narrow) Prog__Label(details, UI_TextContent(), m->row, 0, theme->textDim, 0);
                    Prog__Spacer(UI_Flex(), UI_Pixels(m->row));
                    if (narrow) Prog__TransferButtons(state, i, paused, m);
                    else Prog__Label(percent, UI_TextContent(), m->row, m->gap, theme->text, 1);
                }
                if (dot.exists && narrow) {
                    String rest = StrFrom(details, S(" \u00B7 ").length);
                    Prog__Label(Prog__Ellipsize(&state->frameArena, m->font, rest, MaxF32(0, width - 2 * pad)), UI_Flex(), m->row, 0, theme->textDim, 0);
                }
            }
            // A video's progress is in milliseconds of it, shown as times.
            // What is done, and of how much: a video's time, or a size, keeping its tenths so that it holds its width, or a count of items.
            b32 clock = transfer->op == Prog_TransferOp_CompressVideo && bytes;
            String doneText = clock ? Prog__Clock(&state->frameArena, Min(doneBytes, bytes)) : bytes ? Prog__FormatSize(&state->frameArena, Min(doneBytes, bytes), true)
                                                                                         : StrFormat(&state->frameArena, "%u", (u32)Min(doneItems, items));
            String amount = bytes ? StrFormat(&state->frameArena, TrF("%S of %S"), doneText, clock ? Prog__Clock(&state->frameArena, bytes) : Prog__FormatSize(&state->frameArena, bytes, true))
                                  : StrFormat(&state->frameArena, TrF("%u of %u"), (u32)Min(doneItems, items), (u32)items);
            // A narrow card's bar is as wide as it is, over the amount.
            f32 lineHeight = narrow ? m->gap : m->row;
            UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(line) {
                f32 barWidth = narrow ? width - 2 * pad : floorf(width * 0.62f), barHeight = MaxF32(3, floorf(4 * m->scale));
                UI_SetNextPrefWidth(UI_Pixels(barWidth));
                UI_SetNextPrefHeight(UI_Pixels(lineHeight));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *slot = UI_AddBlock(0);
                UI_Parent(slot) {
                    UI_SetNextPrefWidth(UI_Pixels(barWidth));
                    UI_SetNextPrefHeight(UI_Pixels(barHeight));
                    UI_SetNextCornerRadius(barHeight * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->track });
                    UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_Clip);
                    UI_Parent(track) {
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                        UI_SetNextPrefWidth(UI_Pixels(floorf(barWidth * UI__Clamp(done, 0, 1))));
                        UI_SetNextPrefHeight(UI_Pixels(barHeight));
                        UI_SetNextCornerRadius(barHeight * 0.5f);
                        UI_SetNextColors((UI_Colors){ .background = paused ? theme->textDim : theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
                if (!narrow) Prog__Label(amount, UI_Flex(), m->row, m->gap, theme->textDim, 1);
            }
            if (narrow) {
                UI_Block *under = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                // The amount gives way to the percent when both do not fit, as a paused one's longer text: the done part alone, then cut.
                f32 room = MaxF32(0, width - 2 * pad - R_TextWidth(m->font, percent) - m->gap);
                if (R_TextWidth(m->font, amount) > room) amount = Prog__Ellipsize(&state->frameArena, m->font, doneText, room);
                UI_Parent(under) {
                    Prog__Label(amount, UI_Flex(), m->row, 0, theme->textDim, 0);
                    Prog__Label(percent, UI_TextContent(), m->row, 0, theme->text, 1);
                }
            }
        }
    }
    // The torrents waiting for a slot, over the running ones' cards: the first few by name, each with a button that drops it.
    u32 waiting = 0, listed = 0;
    u64 rows[4];
    for (u64 i = 0; i < state->torrents.header.count; ++i) {
        String line = state->torrents.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (Prog_TorrentSlot(state, StrFromTo(line, 0, (i64)tab.value)) != UINT32_MAX) continue;
        if (listed < CArrayCount(rows)) rows[listed++] = i;
        ++waiting;
    }
    if (waiting) {
        Prog__CardStack *at = &stacks[inSidebar ? sidebarStack : Min(Prog__CardPanel(state, torrentTarget, view), windowStack)];
        f32 width = floorf(MinF32(m->line * 26, at->corner.x1 - at->corner.x0 - 2 * at->margin));
        f32 height = 2 * pad + m->row * (f32)(1 + listed + (waiting > listed));
        at->bottom -= height + m->gap;
        Prog__CardShadow(at->corner, view, at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom), width, height, 1, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog__FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
        UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentsWaiting")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        UI_Parent(card) {
            Prog__Label(StrFormat(&state->frameArena, TrN(waiting, "%u torrent waiting to start", "%u torrents waiting to start"), waiting), UI_Flex(), m->row, 0, theme->text, 0);
            for (u32 k = 0; k < listed; ++k) {
                String line = state->torrents.v[rows[k]];
                Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(m->row));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *entry = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "TorrentWaiting/%u", (u32)rows[k])), UI_Flag_LeftMouseClickable);
                UI_Interaction picked = UI_InteractionFromBlock(entry);
                if (picked.clicked) Prog_QueueCommand(state, Prog_CommandKind_TorrentReveal, rows[k], 0, picked.clickOrder)->panel = 0;
                UI_Parent(entry) {
                    Prog__Label(Prog__NameStem(Prog_EntryLeaf(StrFromTo(line, 0, (i64)tab.value))), UI_Flex(), m->row, 0, theme->textDim, 0);
                    UI_Interaction drop = Prog__TextButton(StrFormat(&state->frameArena, "TorrentDrop/%u", (u32)rows[k]), Icon_X, m->icons, UI_Pixels(m->row), m->row, 0,
                                                           theme->icon, theme->text, theme->iconDisabled, true, m);
                    if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_TorrentDrop, rows[k], 0, drop.clickOrder);
                    Prog__PopupTooltip(state, Tr("Don't download it after all."));
                }
            }
            if (waiting > listed) Prog__Label(StrFormat(&state->frameArena, TrF("and %u more"), waiting - listed), UI_Flex(), m->row, 0, theme->textDim, 0);
        }
    }
    // The sidebar's list stops over its cards, which last, while the notices float over it.
    f32 foot = Prog__SidebarFooterHeight(m);
    f32 cards = inSidebar && stacks[sidebarStack].bottom < view.y1 - view.y0 - snug - foot ? view.y1 - view.y0 - foot - stacks[sidebarStack].bottom + snug : 0;
    if (cards != state->sidebarCards) {
        state->sidebarCards = cards;
        UI_KeepAnimating();
    }
    return stacks[inSidebar ? sidebarStack : Min(Prog__CardPanel(state, 0, view), windowStack)];
}

// Asks before a permanent delete, counting the items it deletes and naming the first few.
function void Prog__DeleteConfirmation(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->confirmingDelete) return;
    Arena *frame = &state->frameArena;
    String title = state->confirmEmptyTrash ? StrFormat(frame, TrF("Permanently delete everything in the %S?"), Prog_PathName(state, state->confirmPaths[0]))
                                            : StrFormat(frame, TrN(state->confirmCount, "Permanently delete %u item?", "Permanently delete %u items?"), (u32)state->confirmCount);
    String details[1] = {0};
    u32 detailCount = 0;
    // The names go under the count, one alone too, in the same place and color: as many of the first three as fit whole in the line's room
    // beside what it says of the rest, and the first at least, cut in its middle when even it does not.
    if (!state->confirmEmptyTrash) {
        R_Rect view = UI->root->rect;
        f32 room = MinF32(m->line * 26, view.x1 - view.x0 - 5 * m->inset - floorf(m->row * 1.5f));
        u64 count = state->confirmCount, named = 0;
        String line = {0};
        for (u64 n = 1; n <= Min(count, (u64)3); ++n) {
            StrBuilder names = {0};
            for (u64 i = 0; i < n; ++i) StrBuildF(frame, &names, "%s%S", i ? ", " : "", Prog__FolderName(state->confirmPaths[i]));
            String tail = count > n ? StrFormat(frame, TrF("and %u more"), (u32)(count - n)) : (String){0};
            String candidate = tail.length ? StrFormat(frame, "%S %S", names.buffer, tail) : names.buffer;
            if (n > 1 && R_TextWidth(m->font, candidate) > room) break;
            line = candidate, named = n;
        }
        if (named == 1 && R_TextWidth(m->font, line) > room) {
            String tail = count > 1 ? StrFormat(frame, TrF("and %u more"), (u32)(count - 1)) : (String){0};
            String first = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(state->confirmPaths[0]), room - (tail.length ? R_TextWidth(m->font, StrFormat(frame, " %S", tail)) : 0));
            line = tail.length ? StrFormat(frame, "%S %S", first, tail) : first;
        }
        details[detailCount++] = line;
    }
    Prog__Answer answer = Prog__Question(S("DeletePanel"), Icon_TriangleAlert, title, details, detailCount,
                                         P_IsServerPath(state->confirmPaths[0]) ? Tr("The server has no bin, so this cannot be undone.") : Tr("This cannot be undone."), (String){0}, (String){0},
                                         Tr("Delete"), Prog_CurrentTheme()->danger, m);
    if (answer.answered) Prog_QueueCommand(state, answer.confirmed ? Prog_CommandKind_DeleteConfirm : Prog_CommandKind_DeleteCancel, 0, 0, answer.order);
}

// A system menu item's own icon in the menu editor, as the menu showed it; none for one without.
function void Prog__MenuEditIcon(Prog_State *state, String label, f32 height, f32 opacity, const Prog_Metrics *m)
{
    i64 at = Prog__ListPlace(&state->menuEditSystem, label);
    const Prog_Icon *icon = at >= 0 && state->menuEditIcons ? Prog_ImageIcon(state, state->menuEditIcons[at]) : NULL;
    UI_SetNextPrefWidth(UI_Pixels((f32)state->iconSize + floorf(8.0f * m->scale + 0.5f)));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
    if (icon) UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, (R_Color){ 1, 1, 1, opacity });
    UI_AddBlock(icon ? UI_Flag_DrawImage : 0);
}

// The menu editor, in the place of the system menu whose pencil opened it: the top level's items in their order, each with dots to drag it by and a minus that hides it, then the hidden ones, each with a plus that brings it back.
// Reset brings back the system's order and every item.
// The menu editor's section for the quick actions' row: its buttons as rows, those shown dragged by their dots into another order or hidden,
// and those hidden put back at the end, then a line.
function void Prog__MenuEditQuick(Prog_State *state, f32 width, f32 row, f32 title, f32 grip, f32 button, f32 pad, f32 gutter, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    UI_SetNextChildrenPadding((UI_Padding){ 2 * pad, 0, pad, 0 });
    UI_Block *heading = Prog__Box(UI_Flex(), UI_Pixels(title), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(heading) {
        UI_SetNextFont(m->detail);
        Prog__Label(Tr("Quick actions"), UI_Flex(), title, 0, theme->textDim, 0);
    }
    u32 count = state->quickCount;
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuEditQuickList")), 0);
    list->props.width = UI_Flex(), list->props.height = UI_Pixels((f32)count * row), list->props.childrenLayout = UI_Layout_Vertical;
    u32 dragged = state->quickDrag ? state->quickDrag - 1 : UINT32_MAX;
    u32 landing = (u32)Min(Max((i64)floorf((UI->mouse.y - list->rect.y0) / MaxF32(1, row) + 0.5f), (i64)0), (i64)count);
    b32 anyActive = false;
    UI_Parent(list) {
        for (u32 k = 0; k < count; ++k) {
            u32 action = state->quickOrder[k];
            String label = Prog_CommandLabel(Prog_QuickActionCommands[action]);
            UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            if (k == dragged) UI_SetNextOpacity(0.35f);
            UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(line) {
                UI_Key gripKey = UI_KeyFromStr(0, StrFormat(frame, "MenuEditQuickGrip/%u", action));
                UI_SetNextPrefWidth(UI_Pixels(grip));
                UI_SetNextPrefHeight(UI_Pixels(row));
                UI_Block *handle = UI_AddBlockFromKey(gripKey, UI_Flag_LeftMouseClickable);
                UI_Interaction drag = UI_InteractionFromBlock(handle);
                anyActive |= drag.active;
                if (drag.active && drag.isDragging) state->quickDrag = k + 1;
                if (drag.released && state->quickDrag == k + 1) {
                    Prog_QueueCommand(state, Prog_CommandKind_MenuEditQuickMove, k, 0, drag.pressOrder)->target = landing;
                    state->quickDrag = 0;
                }
                UI_Parent(handle) Prog__Icon(Icon_GripVertical, grip, row, UI->hotKey == gripKey || drag.active ? theme->text : theme->textDim, 0.5f, m);
                Prog__Icon(Prog_QuickActionIcon(action), grip, row, theme->icon, 0.5f, m);
                Prog__Spacer(UI_Pixels(floorf(pad * 0.5f)), UI_Pixels(row));
                Prog__Label(label, UI_Flex(), row, 0, theme->text, 0);
                UI_Interaction hide = Prog__TextButton(StrFormat(frame, "MenuEditQuickHide/%u", action), Icon_CircleMinus, m->icons, UI_Pixels(button), button, 0, theme->icon, theme->text,
                                                       theme->iconDisabled, true, m);
                if (hide.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditQuickToggle, k, 0, hide.clickOrder)->target = 1;
            }
        }
        if (state->quickDrag && dragged < count && landing != dragged && landing != dragged + 1) {
            UI_SetNextFloatingOffset((UI_Vec2){ pad + grip, (f32)landing * row - floorf(m->stroke) });
            UI_SetNextPrefWidth(UI_Pixels(width - 2 * pad - grip - gutter));
            UI_SetNextPrefHeight(UI_Pixels(MaxF32(2, floorf(1.6f * m->scale + 0.5f))));
            UI_SetNextColors((UI_Colors){ .background = theme->selection });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
    if (!anyActive) state->quickDrag = 0;
    for (u32 action = 0; action < Prog_QuickAction_Count; ++action) {
        b32 shown = false;
        for (u32 k = 0; k < count; ++k) shown |= state->quickOrder[k] == action;
        if (shown) continue;
        UI_SetNextChildrenPadding((UI_Padding){ pad + grip, 0, pad, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(line) {
            Prog__Icon(Prog_QuickActionIcon(action), grip, row, theme->iconDisabled, 0.5f, m);
            Prog__Spacer(UI_Pixels(floorf(pad * 0.5f)), UI_Pixels(row));
            Prog__Label(Prog_CommandLabel(Prog_QuickActionCommands[action]), UI_Flex(), row, 0, theme->textDim, 0);
            UI_Interaction back = Prog__TextButton(StrFormat(frame, "MenuEditQuickShow/%u", action), Icon_CirclePlus, m->icons, UI_Pixels(button), button, 0, theme->accent, theme->text,
                                                   theme->iconDisabled, true, m);
            if (back.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditQuickToggle, action, 0, back.clickOrder);
        }
    }
    Prog__Spacer(UI_Flex(), UI_Pixels(pad));
    Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
}

function void Prog__MenuEditor(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->menuEditing) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    R_Rect view = UI->root->rect;
    // A press anywhere else closes it.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuEditCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_MenuEditClose, 0, 0, outside.pressOrder);
    u64 total = state->menuEditLabels.header.count;
    u32 *shown = ArenaPushArray(frame, total + 1, u32), *hidden = ArenaPushArray(frame, total + 1, u32), shownCount = 0, hiddenCount = 0;
    f32 widest = 0;
    for (u64 i = 0; i < total; ++i) {
        String label = state->menuEditLabels.v[i];
        if (Prog__ListPlace(&state->menuHidden, label) >= 0) hidden[hiddenCount++] = (u32)i;
        else shown[shownCount++] = (u32)i;
        widest = MaxF32(widest, R_TextWidth(m->font, label));
    }
    f32 pad = floorf(6.4f * s + 0.5f), head = floorf(35.2f * s + 0.5f), row = floorf(24.0f * s + 0.5f), grip = floorf(20.8f * s + 0.5f), radius = floorf(10.0f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("MenuEditorReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("MenuEditorReveal")));
    row = floorf(row * grow + 0.5f);
    f32 button = Prog__ToolbarButtonHeight(m), title = floorf(24.0f * s + 0.5f), chevron = floorf(16.0f * s + 0.5f);
    f32 width = MaxF32(state->menuEditAt.x1 - state->menuEditAt.x0, widest + grip + chevron + button + 4 * pad + m->gap);
    width = floorf(MinF32(MaxF32(width, 260.0f * s), view.x1 - view.x0 - 2 * pad));
    f32 listHeight = (f32)shownCount * row, hiddenHeight = hiddenCount ? m->separator + title + (f32)hiddenCount * row + pad : 0;
    // With the quick actions on, their buttons come first, shown and hidden under a title of their own, over a line.
    b32 quickSection = state->menuQuickActions;
    f32 quickHeight = quickSection ? title + (f32)Prog_QuickAction_Count * row + pad + m->separator : 0;
    // Below the header, what does not fit in the window scrolls.
    f32 content = quickHeight + pad + listHeight + pad + hiddenHeight, room = MaxF32(row, view.y1 - view.y0 - head - m->separator - 2 * pad);
    f32 bodyHeight = MinF32(content, room);
    b32 scrolls = content > bodyHeight + 0.5f;
    f32 gutter = scrolls ? Prog__ScrollGutter(m) : 0;
    f32 height = head + m->separator + bodyHeight;
    f32 x = floorf(MaxF32(view.x0, MinF32(state->menuEditAt.x0, view.x1 - width))), y = floorf(MaxF32(view.y0, MinF32(state->menuEditAt.y0, view.y1 - height)));
    Prog__DropShadow(x - view.x0, y - view.y0, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x - view.x0, y - view.y0 });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuEditor")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_MouseClickable);
    UI_Parent(box) {
        UI_SetNextChildrenPadding((UI_Padding){ 2 * pad, 0, pad, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *header = Prog__Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(header) {
            Prog__Icon(Icon_Pencil, grip, head, theme->icon, 0, m);
            Prog__Label(Tr("Edit Menu"), UI_Flex(), head, 0, theme->text, 0);
            b32 changed = state->menuHidden.header.count || state->menuOrder.header.count || (state->menuQuickActions && !Prog_QuickActionsDefault(state));
            UI_Interaction reset = Prog__TextButton(S("MenuEditReset"), Tr("Reset"), NULL, UI_TextContent(), button, m->inset, theme->text, theme->text, theme->iconDisabled, changed, m);
            if (reset.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditReset, 0, 0, reset.clickOrder);
            Prog__PopupTooltip(state, Tr("Bring back the system's own order and every item"));
            Prog__Spacer(UI_Pixels(floorf(pad * 0.5f)), UI_Pixels(head));
            UI_Interaction done = Prog__TextButton(S("MenuEditDone"), Tr("Done"), NULL, UI_TextContent(), button, m->inset, theme->contentSelection, theme->contentSelection, theme->iconDisabled, true, m);
            UI->parent->last->props.colors.background = theme->selection;
            UI->parent->last->flags |= UI_Flag_DrawBackground;
            if (done.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditClose, 0, 0, done.clickOrder);
        }
        Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(bodyHeight));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, gutter, 0 });
        UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuEditBody")), UI_Flag_Clip | (scrolls ? UI_Flag_Scrollable : 0));
        UI_Block *outer = UI_PushParent(body);
        if (quickSection) Prog__MenuEditQuick(state, width, row, title, grip, button, pad, gutter, m);
        Prog__Spacer(UI_Flex(), UI_Pixels(pad));
        UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuEditList")), 0);
        list->props.width = UI_Flex(), list->props.height = UI_Pixels(listHeight), list->props.childrenLayout = UI_Layout_Vertical;
        // Where a row dragged by its dots would go: before the row whose middle the pointer is above.
        u32 dragged = state->menuEditDrag ? state->menuEditDrag - 1 : UINT32_MAX;
        u32 landing = (u32)Min(Max((i64)floorf((UI->mouse.y - list->rect.y0) / MaxF32(1, row) + 0.5f), (i64)0), (i64)shownCount);
        b32 anyActive = false;
        UI_Parent(list) {
            for (u32 k = 0; k < shownCount; ++k) {
                u32 index = shown[k];
                String label = state->menuEditLabels.v[index];
                UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                if (k == dragged) UI_SetNextOpacity(0.35f);
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    UI_Key gripKey = UI_KeyFromStr(0, StrFormat(frame, "MenuEditGrip/%S", label));
                    UI_SetNextPrefWidth(UI_Pixels(grip));
                    UI_SetNextPrefHeight(UI_Pixels(row));
                    UI_Block *handle = UI_AddBlockFromKey(gripKey, UI_Flag_LeftMouseClickable);
                    UI_Interaction drag = UI_InteractionFromBlock(handle);
                    anyActive |= drag.active;
                    if (drag.active && drag.isDragging) state->menuEditDrag = k + 1;
                    if (drag.released && state->menuEditDrag == k + 1) {
                        u64 before = landing < shownCount ? shown[landing] : (shownCount ? (u64)shown[shownCount - 1] + 1 : 0);
                        Prog_QueueCommand(state, Prog_CommandKind_MenuEditMove, index, 0, drag.pressOrder)->target = before;
                        state->menuEditDrag = 0;
                    }
                    UI_Parent(handle) Prog__Icon(Icon_GripVertical, grip, row, UI->hotKey == gripKey || drag.active ? theme->text : theme->textDim, 0.5f, m);
                    Prog__MenuEditIcon(state, label, row, 1, m);
                    Prog__Label(label, UI_Flex(), row, 0, theme->text, 0);
                    if (state->menuEditSubs[index]) Prog__Icon(Icon_ChevronRight, chevron, row, theme->textDim, 0.5f, m);
                    UI_Interaction hide = Prog__TextButton(StrFormat(frame, "MenuEditHide/%S", label), Icon_CircleMinus, m->icons, UI_Pixels(button), button, 0, theme->icon, theme->text,
                                                           theme->iconDisabled, true, m);
                    if (hide.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditToggle, index, 0, hide.clickOrder);
                }
            }
            if (state->menuEditDrag && dragged < shownCount) {
                // The line where it lands, and the row itself carried under the pointer.
                if (landing != dragged && landing != dragged + 1) {
                    UI_SetNextFloatingOffset((UI_Vec2){ pad + grip, (f32)landing * row - floorf(m->stroke) });
                    UI_SetNextPrefWidth(UI_Pixels(width - 2 * pad - grip - gutter));
                    UI_SetNextPrefHeight(UI_Pixels(MaxF32(2, floorf(1.6f * s + 0.5f))));
                    UI_SetNextColors((UI_Colors){ .background = theme->selection });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
                f32 carried = MinF32(MaxF32(UI->mouse.y - list->rect.y0 - row * 0.5f, -row * 0.5f), listHeight - row * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ floorf(pad * 0.5f), floorf(carried) });
                UI_SetNextPrefWidth(UI_Pixels(width - pad - gutter));
                UI_SetNextPrefHeight(UI_Pixels(row));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenPadding((UI_Padding){ floorf(pad * 0.5f), 0, pad, 0 });
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextCornerRadius(floorf(5.0f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = theme->track, .border = theme->selection });
                UI_Block *lifted = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                UI_Parent(lifted) {
                    Prog__Icon(Icon_GripVertical, grip, row, theme->text, 0.5f, m);
                    Prog__Label(state->menuEditLabels.v[shown[dragged]], UI_Flex(), row, 0, theme->text, 0);
                }
            }
        }
        if (!anyActive) state->menuEditDrag = 0;
        Prog__Spacer(UI_Flex(), UI_Pixels(pad));
        if (hiddenCount) {
            Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
            UI_SetNextChildrenPadding((UI_Padding){ 2 * pad, 0, pad, 0 });
            UI_Block *heading = Prog__Box(UI_Flex(), UI_Pixels(title), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(heading) {
                UI_SetNextFont(m->detail);
                Prog__Label(StrFormat(frame, TrF("Hidden \xC2\xB7 %u"), hiddenCount), UI_Flex(), title, 0, theme->textDim, 0);
            }
            for (u32 k = 0; k < hiddenCount; ++k) {
                u32 index = hidden[k];
                String label = state->menuEditLabels.v[index];
                UI_SetNextChildrenPadding((UI_Padding){ pad + grip, 0, pad, 0 });
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__MenuEditIcon(state, label, row, 0.4f, m);
                    Prog__Label(label, UI_Flex(), row, 0, theme->textDim, 0);
                    UI_Interaction back = Prog__TextButton(StrFormat(frame, "MenuEditShow/%S", label), Icon_CirclePlus, m->icons, UI_Pixels(button), button, 0, theme->accent, theme->text,
                                                           theme->iconDisabled, true, m);
                    if (back.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditToggle, index, 0, back.clickOrder);
                }
            }
            Prog__Spacer(UI_Flex(), UI_Pixels(pad));
        }
        UI_PopParent(outer);
        // The bar goes by the list's last layout, which a list just opened has yet to have, so another frame follows for it.
        if (scrolls && body->rect.y1 <= body->rect.y0) UI_KeepAnimating();
        if (scrolls) Prog__ScrollBar(body, row, S("MenuEdit"), 1, m);
    }
}

function void Prog__ContextMenu(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->menuOpen) {
        MemZero(state->menuSquare, sizeof(state->menuSquare));
        return;
    }
    // Clicks anywhere else close the menu and go no further; a right click goes on to open the menu of what it is on.
    UI_SetNextPrefWidth(UI_Pixels(UI->root->rect.x1 - UI->root->rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(UI->root->rect.y1 - UI->root->rect.y0));
    // The panels blur what is behind the menu as it was before any of them, so that joined ones read as one sheet of glass, with no panel's
    // shadow or tint in another's blur.
    UI_SetNextBlurSource(1);
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuCatcher")), UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_MiddleMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction interaction = UI_InteractionFromBlock(catcher);
    if (interaction.pressed) Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, interaction.pressOrder);
    state->menuPointerMoved = UI->mouse.x != state->menuPointer.x || UI->mouse.y != state->menuPointer.y;
    state->menuPointer = UI->mouse;
    // Each open level is its own top-level panel, so no panel clips the next.
    Prog_MenuPlace place = { .count = state->menu.rootCount, .x = state->menuAt.x, .y = state->menuAt.y };
    // Each panel's border is drawn once the next level has had its say on it, or once nothing more opens.
    Prog_MenuBorder borders[CArrayCount(state->menuPath) + 1] = {0};
    for (u32 level = 0; level <= CArrayCount(state->menuPath); ++level) {
        Prog_MenuPlace child = {0};
        if (!Prog__MenuPanel(state, level, place, m, &child, &borders[level], level ? &borders[level - 1] : NULL)) {
            if (borders[level].rect.y1 > borders[level].rect.y0) Prog__MenuBorderDraw(&borders[level], m);
            // Nothing joins the last panel.
            for (u32 rest = level; rest < CArrayCount(state->menuSquare); ++rest) state->menuSquare[rest] = 0;
            break;
        }
        place = child;
    }
    UI_SetNextBlurSource(2);
    UI_AddBlock(UI_Flag_Floating);
    state->menuHot = UI->hotKey;
}

// One drop zone at `box` (in the panel's coordinates): a faint frame around a sketch of the panel it would make, one of `parts` across or down,
// the `target`th washed in the selection color and outlined with it, filled with it while the pointer is over the zone.
// Returns whether the pointer is over it.
function b32 Prog__DropZone(R_Rect box, R_Rect panel, u32 parts, b32 across, u32 target, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 width = box.x1 - box.x0, height = box.y1 - box.y0, pad = floorf(7.2f * m->scale + 0.5f), radius = floorf(6.0f * m->scale + 0.5f);
    b32 hot = UI__Contains((R_Rect){ panel.x0 + box.x0, panel.y0 + box.y0, panel.x0 + box.x1, panel.y0 + box.y1 }, UI->mouse);
    // Lifted off the list under it by a menu's shadow.
    Prog__DropShadow(box.x0, box.y0, width, height, radius * 1.5f, 1, m);
    UI_SetNextFloatingOffset((UI_Vec2){ box.x0, box.y0 });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius * 1.5f);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->tabBorder });
    UI_Block *frame = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    UI_Parent(frame) {
        f32 innerWidth = width - 2 * pad, innerHeight = height - 2 * pad;
        f32 part = floorf(((across ? innerWidth : innerHeight) - (f32)(parts - 1) * pad) / (f32)parts);
        for (u32 i = 0; i < parts; ++i) {
            R_Color fill = theme->selection;
            fill.a *= i == target ? (hot ? 1 : theme->hoverAmount.r) : 0;
            UI_SetNextFloatingOffset(across ? (UI_Vec2){ pad + (f32)i * (part + pad), pad } : (UI_Vec2){ pad, pad + (f32)i * (part + pad) });
            UI_SetNextPrefWidth(UI_Pixels(across ? part : innerWidth));
            UI_SetNextPrefHeight(UI_Pixels(across ? innerHeight : part));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextColors((UI_Colors){ .background = fill, .border = i == target ? theme->selection : theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        }
    }
    return hot;
}

// While a tab is dragged over a panel, its drop zones: beside it on the left and right with into it between them in the middle, above it at the top and below it at the bottom.
// The tab's own panel has no "into", which would leave it where it is, and none at all while the tab is its only one, which a split would only move.
function void Prog__DropZones(Prog_State *state, R_Rect panel, f32 top, const Prog_Metrics *m)
{
    b32 own = Prog__PanelId(state) == state->tabDrop.fromPanel;
    if (own && state->tabCount <= 1) return;
    f32 s = m->scale, width = panel.x1 - panel.x0, height = panel.y1 - panel.y0;
    f32 side = floorf(70 * s), middle = floorf(96 * s), tall = floorf(94 * s), gap = floorf(12 * s), wide = floorf(118 * s), low = floorf(66 * s);
    f32 cx = floorf(width * 0.5f), cy = floorf(top + (height - top) * 0.5f);
    struct { R_Rect box; u32 parts; b32 across; u32 target; Prog_TabDrop drop; } zones[] = {
        { { cx - middle * 0.5f - gap - side, cy - tall * 0.5f, cx - middle * 0.5f - gap, cy + tall * 0.5f }, 2, true, 0, Prog_TabDrop_Left },
        { { cx - middle * 0.5f, cy - tall * 0.5f, cx + middle * 0.5f, cy + tall * 0.5f }, 1, true, 0, Prog_TabDrop_Into },
        { { cx + middle * 0.5f + gap, cy - tall * 0.5f, cx + middle * 0.5f + gap + side, cy + tall * 0.5f }, 2, true, 1, Prog_TabDrop_Right },
        { { cx - wide * 0.5f, top, cx + wide * 0.5f, top + low }, 2, false, 0, Prog_TabDrop_Top },
        { { cx - wide * 0.5f, height - low - gap, cx + wide * 0.5f, height - gap }, 2, false, 1, Prog_TabDrop_Bottom },
    };
    // The part of the panel the tab would take, washed under the zones while the pointer is over one: the body's half or all of it, and but for the bottom half a tab's height of the strip above it, shaped as a tab.
    for (u32 i = 0; i < CArrayCount(zones); ++i) {
        R_Rect box = zones[i].box;
        if ((own && zones[i].drop == Prog_TabDrop_Into) || !UI__Contains((R_Rect){ panel.x0 + box.x0, panel.y0 + box.y0, panel.x0 + box.x1, panel.y0 + box.y1 }, UI->mouse)) continue;
        Prog_TabDrop drop = zones[i].drop;
        // Over the panel's list and its column titles, its half or all of it, reaching a little up over the path bar's bottom, so that the titles
        // keep room under its edge, and a little in from its sides and the footer; the whole panel where it shows no list.
        u32 index = Prog_PanelIndex(state, Prog__PanelId(state));
        R_Rect list = index != UINT32_MAX ? state->panels[index].listRect : (R_Rect){0};
        if (list.y1 > list.y0) list.y0 -= state->panels[index].listHeader;
        // With the inspector open the split takes the panel as a whole, the inspector moving with the list, so its preview spans both.
        R_Rect inspector = index != UINT32_MAX ? state->panels[index].inspectorRect : (R_Rect){0};
        if (list.x1 > list.x0 && inspector.x1 > inspector.x0 && inspector.y1 > inspector.y0) {
            list = (R_Rect){ MinF32(list.x0, inspector.x0), MinF32(list.y0, inspector.y0), MaxF32(list.x1, inspector.x1), MaxF32(list.y1, inspector.y1) };
        }
        if (list.x1 <= list.x0 || list.y1 <= list.y0) list = panel;
        f32 inset = floorf(6.4f * s + 0.5f);
        f32 x0 = list.x0 - panel.x0 + inset, x1 = list.x1 - panel.x0 - inset, y0 = list.y0 - panel.y0 - inset, y1 = list.y1 - panel.y0 - inset;
        f32 midX = floorf((x0 + x1) * 0.5f), midY = floorf((y0 + y1) * 0.5f);
        if (drop == Prog_TabDrop_Left) x1 = midX;
        if (drop == Prog_TabDrop_Right) x0 = midX;
        if (drop == Prog_TabDrop_Top) y1 = midY;
        if (drop == Prog_TabDrop_Bottom) y0 = midY;
        // It grows out of the zone under the pointer into its place, easing out, afresh for each zone.
        UI_Key growKey = UI_KeyFromStr(UI_KeyFromStr(0, StrFormat(&state->frameArena, "SplitPreview/%" PRIu64, Prog__PanelId(state))), StrFormat(&state->frameArena, "%u", (u32)drop));
        if (UI_KeptOr(growKey, -1) < 0) UI_Animate(growKey, 0, 0);
        f32 grow = UI_Steady(growKey, 1, 0.12f), eased = 1 - (1 - grow) * (1 - grow) * (1 - grow);
        x0 = floorf(box.x0 + (x0 - box.x0) * eased + 0.5f), x1 = floorf(box.x1 + (x1 - box.x1) * eased + 0.5f);
        y0 = floorf(box.y0 + (y0 - box.y0) * eased + 0.5f), y1 = floorf(box.y1 + (y1 - box.y1) * eased + 0.5f);
        const Prog_Theme *theme = Prog_CurrentTheme();
        R_Color fill = theme->selection;
        fill.a *= theme->hoverAmount.r * (2.0f / 3.0f);
        UI_SetNextFloatingOffset((UI_Vec2){ x0, y0 });
        UI_SetNextPrefWidth(UI_Pixels(MaxF32(0, x1 - x0)));
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, y1 - y0)));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .background = fill, .border = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        break;
    }
    for (u32 i = 0; i < CArrayCount(zones); ++i) {
        if (own && zones[i].drop == Prog_TabDrop_Into) continue;
        if (Prog__DropZone(zones[i].box, panel, zones[i].parts, zones[i].across, zones[i].target, m)) {
            state->tabDrop.kind = (u8)zones[i].drop;
            state->tabDrop.panel = Prog__PanelId(state);
        }
    }
}

// A box that ticks a torrent's file `row` to be downloaded, or with UINT64_MAX all of them: filled with a tick when it is, with a dash when some
// of them are. It stays as it is, dimmed, while the download runs.
function void Prog__TorrentCheck(Prog_State *state, UI_Key key, u32 mark, u64 row, b32 fixed, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 box = floorf(16.0f * m->scale + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(box));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_SetNextPrefWidth(UI_Pixels(box));
        UI_SetNextPrefHeight(UI_Pixels(box));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextFont(m->iconsSmall);
        UI_SetNextOpacity(fixed ? 0.5f : 1);
        UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = UI->hotKey == key && !fixed ? theme->text : theme->tabBorder, .text = theme->text });
        UI_SetNextText(mark == 2 ? Icon_Check : Icon_Minus);
        UI_Block *check = UI_AddBlockFromKey(key, (fixed ? 0 : UI_Flag_LeftMouseClickable) | UI_Flag_DrawBorder | (mark ? UI_Flag_DrawBackground | UI_Flag_DrawText : 0));
        UI_Interaction tick = UI_InteractionFromBlock(check);
        if (tick.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTorrentToggle, row, 0, tick.clickOrder);
    }
}

// A torrent's files in the inspector, ticked to be downloaded: a box over them that ticks all of them, with the torrent's name and how many of
// them and of their bytes are ticked, then each file with its folders dimmed and its size. Only the rows in sight are built, and while the
// download runs, what it chose stays as it is.
function void Prog__InspectorTorrent(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_TorrentInfo *torrent = &state->torrent;
    f32 s = m->scale, row = m->row, gutter = Prog__ScrollGutter(m), box = floorf(16.0f * s + 0.5f);
    String path = Prog_JoinPath(frame, state->directory.path, entry->file.name);
    b32 fixed = Prog_TorrentSlot(state, path) != UINT32_MAX || Prog_TorrentWaiting(state, path) != UINT64_MAX;
    // The files shown, which leave out the padding.
    u32 *shown = ArenaPushArray(frame, torrent->fileCount, u32), count = 0, ticked = 0;
    u64 bytes = 0;
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        if (torrent->files[i].pad) continue;
        shown[count++] = i;
        if (!state->torrentSkip[i]) ++ticked, bytes += torrent->files[i].size;
    }
    // Keyed, for its width from the last frame, which the name is cut to; level with the rows' sizes, left of their scroll bar's room.
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset + gutter, 0 });
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *header = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentHeader")), 0);
    UI_Parent(header) {
        Prog__TorrentCheck(state, UI_KeyFromStr(0, S("TorrentAll")), ticked == count ? 2 : ticked ? 1 : 0, UINT64_MAX, fixed, row, m);
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        String summary = StrFormat(frame, "%S \u00B7 %S", StrFormat(frame, TrF("%u of %u"), ticked, count), Prog_FormatSize(frame, bytes));
        f32 room = MaxF32(0, header->rect.x1 - header->rect.x0 - 2 * m->inset - gutter - box - 2 * m->gap - R_TextWidth(m->detail, summary));
        Prog__Label(Prog__Ellipsize(frame, m->font, torrent->name, room), UI_Flex(), row, 0, theme->textHeading, 0);
        UI_SetNextFont(m->detail);
        Prog__LabelPadded(summary, UI_TextContent(), row, m->gap, 0, theme->textDim, 1);
    }
    Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, gutter, 0 });
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentFiles")), UI_Flag_Clip | UI_Flag_Scrollable);
    // A new torrent starts at its top.
    if (state->inspectorResetScroll) list->scrollOffset = list->scrollShown = (UI_Vec2){0}, state->inspectorResetScroll = false;
    UI_Parent(list) {
        // The rows in sight, and enough for a first frame that has no height yet.
        f32 view = MaxF32(list->rect.y1 - list->rect.y0, 40 * row);
        u32 first = (u32)Min((u64)MaxF32(0, floorf(list->scrollShown.y / row)), (u64)count);
        u32 last = (u32)Min((u64)first + (u64)ceilf(view / row) + 2, (u64)count);
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)first * row));
        f32 width = list->rect.x1 - list->rect.x0 - gutter - 2 * m->inset - box - m->gap;
        // Columns level from row to row: the widest size in sight, and once how far each is known, a usage bar and its percent in what the
        // widest name in sight leaves, within bounds.
        f32 sizeWidth = 0, nameWidth = 0;
        for (u32 k = first; k < last; ++k) {
            sizeWidth = MaxF32(sizeWidth, R_TextWidth(m->detail, Prog_FormatSize(frame, torrent->files[shown[k]].size)));
            nameWidth = MaxF32(nameWidth, R_TextWidth(m->font, torrent->files[shown[k]].path));
        }
        sizeWidth += m->gap;
        f32 usageWidth = state->torrentDone ? m->gap + floorf(UI__Clamp(width - sizeWidth - nameWidth - 2 * m->gap, 96.0f * s, 240.0f * s)) : 0;
        R_Color washed = theme->selection;
        washed.a *= theme->hoverAmount.r;
        for (u32 k = first; k < last; ++k) {
            u32 index = shown[k];
            const Prog_TorrentFile *file = &torrent->files[index];
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "TorrentFile/%u", index));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextColors((UI_Colors){ .background = washed });
            UI_Block *line = UI_AddBlockFromKey(key, (fixed ? 0 : UI_Flag_LeftMouseClickable) | (UI->hotKey == key && !fixed ? UI_Flag_DrawBackground : 0));
            UI_Interaction pick = UI_InteractionFromBlock(line);
            if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTorrentToggle, index, 0, pick.clickOrder);
            UI_Parent(line) {
                Prog__TorrentCheck(state, UI_KeyFromStr(key, S("Check")), state->torrentSkip[index] ? 0 : 2, index, fixed, row, m);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
                // Its name whole where it fits, its folders cut first.
                String size = Prog_FormatSize(frame, file->size);
                f32 room = MaxF32(0, width - sizeWidth - usageWidth);
                Index slash = StrIndexChar(file->path, '/', SSF_SearchBackwards);
                String folders = slash.exists ? StrFromTo(file->path, 0, (i64)slash.value + 1) : (String){0}, leaf = slash.exists ? StrFrom(file->path, slash.value + 1) : file->path;
                f32 leafWidth = R_TextWidth(m->font, leaf);
                if (folders.length) Prog__Label(Prog__Ellipsize(frame, m->font, folders, MaxF32(0, room - leafWidth)), UI_TextContent(), row, 0, theme->textDim, 0);
                Prog__Label(Prog__Ellipsize(frame, m->font, leaf, room), UI_TextContent(), row, 0, state->torrentSkip[index] ? theme->textDim : theme->text, 0);
                Prog__Spacer(UI_Flex(), UI_Pixels(row));
                // How far it is once that is known: a bar filled that far, then its percent.
                if (state->torrentDone) {
                    f32 share = file->size ? (f32)Min(state->torrentDone[index], file->size) / (f32)file->size : 1;
                    Prog__UsageCell(StrFormat(frame, "%u%%", (u32)floorf(share * 100)), usageWidth, row, m->gap, 0, share >= 1 ? theme->accent : theme->textDim, m);
                }
                UI_SetNextFont(m->detail);
                Prog__LabelPadded(size, UI_Pixels(sizeWidth), row, m->gap, 0, theme->textDim, 1);
            }
        }
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)(count - last) * row));
    }
    Prog__ScrollBar(list, row, S("TorrentFiles"), 1, m);
}

// The layout tree below `node` filling `rect`, its splits parted by dividers that drag to resize; `area` is the whole tree's rect.
function void Prog__Layout(Prog_State *state, u32 node, R_Rect rect, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_Split *split = &state->splits[node];
    if (split->kind == Prog_SplitKind_Panel) {
        // The zoomed panel is drawn over the others; its place here stays empty.
        if (split->panel == state->zoomShownPanel) {
            state->zoomFrom = rect;
            Prog__Spacer(UI_Pixels(rect.x1 - rect.x0), UI_Pixels(rect.y1 - rect.y0));
            return;
        }
        u32 index = Prog_PanelIndex(state, split->panel);
        if (index != UINT32_MAX) Prog__PanelUI(state, index, rect, area, scale, m);
        return;
    }
    if (split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) return;
    b32 across = split->kind == Prog_SplitKind_Horizontal;
    f32 length = across ? rect.x1 - rect.x0 : rect.y1 - rect.y0, line = m->separator, ratio = split->ratio > 0 ? split->ratio : 0.5f;
    b32 closesFirst = state->closingPanel && state->splits[split->first].kind == Prog_SplitKind_Panel && state->splits[split->first].panel == state->closingPanel;
    b32 closesSecond = state->closingPanel && state->splits[split->second].kind == Prog_SplitKind_Panel && state->splits[split->second].panel == state->closingPanel;
    f32 first = floorf(MaxF32(0, length - line) * ratio + 0.5f);
    if (closesFirst || closesSecond) {
        // The side that stays fills the split at once, with the window's buttons and corners its own, and the closing side slides off over it
        // past its edge, at its own size, uncovering it.
        f32 t = MinF32(1, (f32)(UI->nowMicroseconds - state->closingSince) / (f32)Prog_ClosingMicroseconds), eased = 1 - (1 - t) * (1 - t) * (1 - t);
        UI_KeepAnimating();
        R_Rect gone = rect;
        if (closesSecond) { if (across) gone.x0 = rect.x0 + first + line; else gone.y0 = rect.y0 + first + line; }
        else              { if (across) gone.x1 = rect.x0 + first;        else gone.y1 = rect.y0 + first; }
        f32 size = across ? gone.x1 - gone.x0 : gone.y1 - gone.y0, travel = floorf((size + line) * eased + 0.5f) * (closesSecond ? 1.0f : -1.0f);
        R_Rect moved = across ? (R_Rect){ gone.x0 + travel, gone.y0, gone.x1 + travel, gone.y1 } : (R_Rect){ gone.x0, gone.y0 + travel, gone.x1, gone.y1 + travel };
        UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
        UI_Block *box = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(box) {
            Prog__Layout(state, closesFirst ? split->second : split->first, rect, area, scale, m);
            UI_SetNextFloatingOffset((UI_Vec2){ moved.x0 - rect.x0, moved.y0 - rect.y0 });
            UI_SetNextPrefWidth(UI_Pixels(moved.x1 - moved.x0));
            UI_SetNextPrefHeight(UI_Pixels(moved.y1 - moved.y0));
            UI_Block *sliding = UI_AddBlock(UI_Flag_Floating);
            UI_Parent(sliding) Prog__Layout(state, closesFirst ? split->first : split->second, moved, area, scale, m);
        }
        return;
    }
    R_Rect a = rect, b = rect;
    if (across) { a.x1 = rect.x0 + first; b.x0 = a.x1 + line; }
    else        { a.y1 = rect.y0 + first; b.y0 = a.y1 + line; }
    UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
    UI_SetNextChildrenLayout(across ? UI_Layout_Horizontal : UI_Layout_Vertical);
    UI_Block *box = UI_AddBlock(0);
    UI_Parent(box) {
        Prog__Layout(state, split->first, a, area, scale, m);
        // Keys here are the window's, not the last built panel's.
        UI->keySeed = 0;
        UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Divider/%u", node));
        UI_SetNextPrefWidth(UI_Pixels(across ? line : rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(across ? rect.y1 - rect.y0 : line));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_Block *divider = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable);
        if (UI->hotKey == key || UI->activeKey == key) state->cursor = across ? PlatformCursor_ResizeHorizontal : PlatformCursor_ResizeVertical;
        // Through the title bar it gives way to the bar, under the window's top border, so that the strips on either side meet.
        if (across && rect.y0 <= area.y0) UI_Parent(divider) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, line });
            UI_SetNextPrefWidth(UI_Pixels(line));
            UI_SetNextPrefHeight(UI_Pixels(Prog__TitleStripHeight(m) - line));
            UI_SetNextColors((UI_Colors){ .background = theme->caption });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_Interaction drag = UI_InteractionFromBlock(divider);
        if (drag.active && drag.isDragging && length > line) {
            f32 at = (across ? UI->mouse.x - rect.x0 : UI->mouse.y - rect.y0) / (length - line);
            Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_ResizeSplit, node, 0, 0);
            command->target = (u64)(UI__Clamp(at, 0, 1) * 1e6f);
            command->panel = 0;
        }
        Prog__Layout(state, split->second, b, area, scale, m);
    }
}

// The radius of the sheet the panels lie on where it meets the sidebar, as Sonora rounds its page at its default corners.
function f32 Prog__SheetRadius(const Prog_Metrics *m)
{
    return floorf(9.0f * m->scale + 0.5f);
}

// The sheet's rounded corner at `x`, `y`, the top left of its edge: the chrome's color outside its curve, over what the panel under it draws
// there, and its edge round the curve, which the strip's line and the sidebar's edge run on from. A clear chrome is the window, which the
// sheet's own tint leaves outside its curve.
function void Prog__SheetCorner(f32 x, f32 y, f32 radius, const Prog_Metrics *m)
{
    if (radius <= m->separator) return;
    UI_Vec2 origin = { UI->root->rect.x0, UI->root->rect.y0 };
    R_Rect clip = { x, y, x + radius, y + radius }, box = { x, y, x + 2 * radius, y + 2 * radius };
    R_Color chrome = Prog_CurrentTheme()->caption;
    for (u32 part = chrome.a > 0 ? 0 : 1; part < 2; ++part) {
        UI_Block *holder = Prog__JoinPiece(clip, 0, origin, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(holder) {
            UI_SetNextCornerRadius(radius);
            if (part == 0) {
                UI_SetNextShape(R_Shape_Inverted);
                Prog__JoinPiece(box, 0, (UI_Vec2){ x, y }, chrome, UI_Flag_DrawBackground);
            } else {
                UI_SetNextBorderThickness(m->separator);
                Prog__JoinPiece(box, 0, (UI_Vec2){ x, y }, (R_Color){0}, UI_Flag_DrawBorder);
            }
        }
    }
}

// The panel that has the keyboard when `id` does: its owner for an inspector's.
function u64 Prog__FocusOwner(const Prog_State *state, u64 id)
{
    u32 at = Prog_PanelIndex(state, id);
    return at != UINT32_MAX && state->panels[at].inspectorOf ? state->panels[at].inspectorOf : id;
}

// The window's outline, where no system border draws it, over everything as Windows' border is,
// in the color of the top border the title bar draws, and round where the compositor rounds the window.
function void Prog__WindowBorder(const Prog_Metrics *m)
{
    if (!PlatformWindowNeedsBorder()) return;
    R_Rect view = UI->root->rect;
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextCornerRadius(PlatformWindowGetInfo().cornerRadius);
    UI_SetNextBorderThickness(m->separator);
    UI_SetNextColors((UI_Colors){ .border = Prog_CurrentTheme()->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder | UI_Flag_KeepCorners);
}

// The icon of the Settings screen's tab `tab`.
function String Prog_SettingsTabIcon(u32 tab)
{
    const String icons[] = { Icon_Settings, Icon_Palette, Icon_Folder, Icon_MousePointerClick, Icon_ScanEye, Icon_Keyboard };
    static_assert(CArrayCount(icons) == Prog_SettingsTab_Count, "an icon for every tab");
    return tab < CArrayCount(icons) ? icons[tab] : Icon_Settings;
}

// The name of group `group`: one of the screen's own, or past them a command group of Shortcuts.
function String Prog_SettingsGroupName(u32 group)
{
    return Prog_Tr(group < Prog_SettingsGroup_Count ? Prog_SettingsGroups[group].name : Prog_CommandGroupNames[Min(group - Prog_SettingsGroup_Count, (u32)Prog_CommandGroup_Count - 1)]);
}

function f32 Prog__SettingsRowHeight(const Prog_Metrics *m) { return Prog__Roomy(m->font, 40.0f, 2.6f, m->scale); }

// The themes' cards: Follow the System, then the built-in themes and the custom ones.
function u32 Prog__ThemeCardCount(const Prog_State *state) { return 1 + Prog_BuiltInSchemes + (u32)state->schemeNames.header.count; }

// How many cards go across a line of them `width` wide, and how wide and tall each is with its name under it.
function u32 Prog__ThemeCardsAcross(f32 width, const Prog_Metrics *m) { return width < 400.0f * m->scale ? 2 : 3; }

function void Prog__ThemeCardSize(f32 width, const Prog_Metrics *m, f32 *cardWidth, f32 *pictureHeight, f32 *cardHeight)
{
    u32 across = Prog__ThemeCardsAcross(width, m);
    f32 gap = floorf(12.0f * m->scale + 0.5f);
    *cardWidth = floorf((width - (f32)(across - 1) * gap) / (f32)across);
    *pictureHeight = floorf(*cardWidth * 0.62f + 0.5f);
    *cardHeight = *pictureHeight + floorf(7.0f * m->scale + 0.5f) + m->detail->lineHeight;
}

// How tall `row` is in a column of rows `width` wide.
function f32 Prog__SettingsRowSize(Prog_State *state, u32 row, f32 width, const Prog_Metrics *m)
{
    f32 s = m->scale;
    if (row == Prog_SettingsRow_Themes) {
        u32 across = Prog__ThemeCardsAcross(width, m), lines = (Prog__ThemeCardCount(state) + across - 1) / across;
        f32 cardWidth, picture, card;
        Prog__ThemeCardSize(width, m, &cardWidth, &picture, &card);
        return (f32)lines * card + (f32)(lines - 1) * floorf(14.0f * s + 0.5f) + floorf(14.0f * s + 0.5f);
    }
    if (row == Prog_SettingsRow_About) return Prog__Roomy(m->font, 76.0f, 5.0f, s);
    if (row >= Prog_SettingsRow_Command) return Prog__Roomy(m->font, 38.0f, 2.5f, s);
    if (row < Prog_Option_Count && Prog_Options[row].control == Prog_OptionControl_Color) return Prog__Roomy(m->font, 34.0f, 2.3f, s);
    return Prog__SettingsRowHeight(m);
}

// The width of the picker of `option`.
function f32 Prog__SettingsPickerWidth(Prog_Option option, const Prog_Metrics *m)
{
    b32 wide = option == Prog_Option_Language || option == Prog_Option_Font || option == Prog_Option_InspectorFont || option == Prog_Option_LoadOnStartup ||
               option == Prog_Option_CharacterKeyAction || option == Prog_Option_Notices;
    return floorf((wide ? 260.0f : 190.0f) * m->scale + 0.5f);
}

// Whether a choice `option` has is shown as segments, Sonora's tab bar of a few short choices, rather than a picker: while they fit in 300.
function b32 Prog__SettingsSegmented(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    if (Prog_Options[option].control != Prog_OptionControl_Choice || option == Prog_Option_Language || option == Prog_Option_LoadOnStartup ||
        option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme) {
        return false;
    }
    Scratch scratch = GetScratch();
    u32 count = 0;
    const String *choices = Prog_OptionChoices(state, option, scratch.arena, &count);
    f32 width = 0, pad = floorf(10.0f * m->scale + 0.5f);
    for (u32 i = 0; i < count; ++i) width += ceilf(R_TextWidth(m->detail, Prog__OptionName(scratch.arena, option, choices[i]))) + 2 * pad;
    ReleaseScratch(scratch);
    return count >= 2 && count <= 5 && width <= 300.0f * m->scale;
}

// How wide the control of `option` is, for its name to keep clear of it.
function f32 Prog__SettingsControlWidth(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    f32 s = m->scale;
    switch (Prog_Options[option].control) {
        case Prog_OptionControl_Switch: return floorf(floorf(Prog__Roomy(m->font, 26.0f, 1.7f, s) * 0.85f + 0.5f) * 1.75f + 0.5f);
        case Prog_OptionControl_Stepper: return 2 * floorf(30.0f * s + 0.5f) + floorf(40.0f * s + 0.5f);
        case Prog_OptionControl_Slider: return floorf(150.0f * s + 0.5f) + floorf(16.0f * s + 0.5f) + floorf(10.0f * s + 0.5f) + floorf(48.0f * s + 0.5f);
        case Prog_OptionControl_Color: return floorf(84.0f * s + 0.5f) + floorf(6.0f * s + 0.5f) + floorf(26.0f * s + 0.5f);
        case Prog_OptionControl_Expand: return floorf(150.0f * s + 0.5f);
        case Prog_OptionControl_Choice: {
            if (!Prog__SettingsSegmented(state, option, m)) return Prog__SettingsPickerWidth(option, m);
            Scratch scratch = GetScratch();
            u32 count = 0;
            const String *choices = Prog_OptionChoices(state, option, scratch.arena, &count);
            f32 width = 2 * (floorf(2.0f * s + 0.5f) + MaxF32(1, floorf(s + 0.5f))), pad = floorf(10.0f * s + 0.5f);
            for (u32 i = 0; i < count; ++i) width += ceilf(R_TextWidth(m->detail, Prog__OptionName(scratch.arena, option, choices[i]))) + 2 * pad;
            ReleaseScratch(scratch);
            return width;
        }
        default: return Prog__SettingsPickerWidth(option, m);
    }
}

// The control at the right of `option`'s row.
function void Prog__SettingsControl(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Arena *frame = &state->frameArena;
    f32 s = m->scale, height = Prog_RowHeight(m->font, s), line = MaxF32(1, floorf(s + 0.5f)), radius = Prog__ButtonRadius(m);
    i32 value = Prog_OptionValue(state, option);
    switch (desc->control) {
        case Prog_OptionControl_Switch: {
            // Sonora's: 85% of a small control tall, 1.75 times as wide, its knob 3 from its edges.
            f32 tall = floorf(Prog__Roomy(m->font, 26.0f, 1.7f, s) * 0.85f + 0.5f), wide = floorf(tall * 1.75f + 0.5f);
            UI_Interaction flip = Prog__Switch(UI_KeyFromStr(0, StrFormat(frame, "OptionSwitch/%u", (u32)option)), value, wide, tall, floorf(3.0f * s + 0.5f), m);
            if (flip.clicked) Prog__QueueOption(state, option, !value, flip.clickOrder, false);
        } break;
        case Prog_OptionControl_Stepper: {
            // Its value between - and +, in an outline.
            f32 cell = floorf(30.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(2 * cell + floorf(40.0f * s + 0.5f)));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->outline });
            UI_Block *box = UI_AddBlock(UI_Flag_DrawBorder | UI_Flag_Clip);
            UI_Parent(box) {
                for (u32 side = 0; side < 2; ++side) {
                    if (side) Prog__Label(StrFormat(frame, "%d", value), UI_Flex(), height, 0, theme->text, 0.5f);
                    b32 up = side == 1, enabled = up ? value < desc->most : value > desc->least;
                    UI_Interaction step = Prog__TextButton(StrFormat(frame, "OptionStep/%u/%u", (u32)option, side), up ? Icon_Plus : Icon_Minus, m->iconsMedium, UI_Pixels(cell), height,
                                                           0, theme->icon, theme->text, theme->iconDisabled, enabled, m);
                    if (step.clicked) Prog__QueueOption(state, option, value + (up ? 1 : -1), step.clickOrder, false);
                }
            }
        } break;
        case Prog_OptionControl_Slider: {
            // A track filled up to the value with a knob there, dragged or pressed along to set it, and the value beside it, which a click
            // types in, arithmetic too.
            f32 range = (f32)Max(desc->most - desc->least, 1), at = (f32)(value - desc->least) / range;
            f32 knob = floorf(16.0f * s + 0.5f), valueWidth = floorf(48.0f * s + 0.5f), gap = floorf(10.0f * s + 0.5f), trackWidth = floorf(150.0f * s + 0.5f);
            f32 thick = MaxF32(2, floorf(4.0f * s + 0.5f));
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionSlider/%u", (u32)option));
            UI_SetNextPrefWidth(UI_Pixels(trackWidth + knob));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_Block *slider = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
            UI_Interaction drag = UI_InteractionFromBlock(slider);
            // The wheel over it steps it, a notch a step.
            i32 notches = Prog__WheelNotches(slider);
            if (notches) Prog__QueueOption(state, option, Max(desc->least, Min(desc->most, value + notches)), 0, false);
            if (drag.active) {
                f32 along = UI__Clamp((UI->mouse.x - slider->rect.x0 - knob * 0.5f) / MaxF32(1, trackWidth), 0, 1);
                i32 wanted = desc->least + (i32)floorf(along * range + 0.5f);
                if (wanted != value) Prog__QueueOption(state, option, wanted, drag.pressOrder, true);
            }
            // Saved once, where it is let go.
            if (drag.released) Prog__QueueOption(state, option, value, drag.pressOrder, false);
            UI_Parent(slider) {
                f32 middle = floorf((height - thick) * 0.5f), x = floorf(at * trackWidth + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ knob * 0.5f, middle });
                UI_SetNextPrefWidth(UI_Pixels(trackWidth));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->track });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ knob * 0.5f, middle });
                UI_SetNextPrefWidth(UI_Pixels(x));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ x, floorf((height - knob) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(knob));
                UI_SetNextPrefHeight(UI_Pixels(knob));
                UI_SetNextCornerRadius(knob * 0.5f);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = theme->text, .border = UI->hotKey == key || drag.active ? theme->accent : theme->outline });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            }
            Prog__Spacer(UI_Pixels(gap), UI_Pixels(height));
            UI_Key valueKey = UI_KeyFromStr(0, StrFormat(frame, "OptionSliderValue/%u", (u32)option));
            b32 typing = state->sliderOption == option + 1, hot = UI->hotKey == valueKey;
            f32 box = floorf(26.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(valueWidth));
            UI_SetNextPrefHeight(UI_Pixels(box));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = typing ? theme->inner : (R_Color){0}, .border = typing ? (state->sliderInvalid ? theme->danger : theme->outlineSelection) : hot ? theme->outline : (R_Color){0} });
            UI_Block *number = UI_AddBlockFromKey(valueKey, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
            UI_Interaction edit = UI_InteractionFromBlock(number);
            if (edit.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_OptionSliderEdit, (u64)option, 0, edit.pressOrder);
            if (typing && state->sliderInvalid) Prog__PopupTooltip(state, Tr("Not a number or a sum that makes one."));
            UI_Parent(number) {
                if (typing) {
                    f32 typedWidth = R_TextWidth(m->font, Prog_EditText(&state->sliderEdit)) + Prog__CaretWidth(m);
                    Prog__EditContents(&state->sliderEdit, MaxF32(floorf(4.0f * s + 0.5f), floorf((valueWidth - typedWidth) * 0.5f)), floorf((box - m->line) * 0.5f), true, m);
                } else {
                    // Opacities are percentages.
                    b32 percent = option == Prog_Option_InactiveOpacity || option == Prog_Option_WindowOpacity || option == Prog_Option_PopupOpacity;
                    Prog__Label(StrFormat(frame, percent ? "%d%%" : "%d", value), UI_Flex(), box, 0, hot ? theme->text : theme->textDim, 0.5f);
                }
            }
        } break;
        case Prog_OptionControl_Expand: {
            // A built-in theme is copied to change its colors; a custom one's open under it.
            u32 shown = Prog_ShownScheme(state, NULL);
            if (shown < Prog_BuiltInSchemes) {
                UI_Interaction copy = Prog__SettingsButton(S("ThemeCopy"), Tr("Copy to Edit"), Icon_Copy, true, m);
                if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeFork, shown, 0, copy.clickOrder);
                Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Create an editable copy of this theme."));
            } else {
                UI_Interaction open = Prog__SettingsPicker(frame, UI_KeyFromStr(0, S("ThemeColors")), state->colorsExpanded ? Tr("Hide Colors") : Tr("Edit Colors"),
                                                           false, floorf(150.0f * s + 0.5f), m);
                if (open.clicked) Prog__QueueOption(state, option, 0, open.clickOrder, false);
            }
        } break;
        case Prog_OptionControl_Color: {
            // The color's hex digits in a field, which a press types in, and a swatch of it beside them, which a click opens the picker for.
            R_Color color = Prog_OptionColor(state, option);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionColor/%u", (u32)option));
            b32 hot = UI->hotKey == key, typing = state->hexOption == option;
            f32 field = floorf(84.0f * s + 0.5f), gap = floorf(6.0f * s + 0.5f), swatch = floorf(26.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(field));
            UI_SetNextPrefHeight(UI_Pixels(swatch));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = typing ? theme->outlineSelection : theme->outline, .text = theme->text });
            if (!typing) UI_SetNextText(StrFormat(frame, "#%06X", state->schemeGroups[option - Prog_Option_ColorClear]));
            UI_Block *hex = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "OptionHex/%u", (u32)option)),
                                               UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip | (typing ? 0 : UI_Flag_DrawText));
            UI_Interaction press = UI_InteractionFromBlock(hex);
            if (press.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_ColorHexEdit, (u64)option, 0, press.pressOrder);
            if (typing) UI_Parent(hex) Prog__EditContents(&state->hexEdit, floorf(6.0f * s + 0.5f), floorf((swatch - m->line) * 0.5f), true, m);
            Prog__Spacer(UI_Pixels(gap), UI_Pixels(swatch));
            UI_SetNextPrefWidth(UI_Pixels(swatch));
            UI_SetNextPrefHeight(UI_Pixels(swatch));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = color, .border = hot ? theme->text : theme->outline });
            UI_Interaction interaction = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable));
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Muted: {
            // How many kinds are muted, which a click lists.
            String label = StrFormat(frame, TrF("%u muted"), (u32)state->mutedNotices.header.count);
            UI_Interaction interaction = Prog__SettingsPicker(frame, UI_KeyFromStr(0, S("OptionMuted")), label, state->mutedOpen, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_MutedNoticesOpen, 0, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Font: {
            // The family's name, which a click lets be chosen from the installed ones.
            b32 open = state->paletteOpen && state->paletteMode == Prog_PaletteMode_Fonts && state->fontOption == option;
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionFont/%u", (u32)option));
            UI_Interaction interaction = Prog__SettingsPicker(frame, key, Prog__FontChosen(state, option), open, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_FontPickerOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Choice: {
            u32 choiceCount = 0;
            const String *choices = Prog_OptionChoices(state, option, frame, &choiceCount);
            if (!choiceCount) break;
            if (Prog__SettingsSegmented(state, option, m)) {
                // Sonora's tab bar: the choices side by side in an outline, the chosen one lit.
                f32 pad = floorf(10.0f * s + 0.5f), inset = floorf(2.0f * s + 0.5f), segment = height - 2 * (inset + line);
                UI_SetNextPrefWidth(UI_Pixels(Prog__SettingsControlWidth(state, option, m)));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ inset + line, 0, inset + line, 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = theme->track, .border = theme->outline });
                UI_Block *bar = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                UI_Parent(bar) for (u32 place = 0; place < choiceCount; ++place) {
                    u32 i = Prog_ChoiceAt(option, place);
                    String label = Prog__OptionName(frame, option, choices[i]);
                    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionSegment/%u/%u", (u32)option, i));
                    b32 chosen = (u32)value == i, hot = UI->hotKey == key;
                    UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(m->detail, label)) + 2 * pad));
                    UI_SetNextPrefHeight(UI_Pixels(segment));
                    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                    UI_SetNextCornerRadius(MaxF32(0, radius - inset));
                    UI_SetNextFont(m->detail);
                    UI_SetNextColors((UI_Colors){ .background = theme->selection, .text = chosen ? theme->contentSelection : hot ? theme->text : theme->textDim });
                    UI_SetNextText(label);
                    UI_Interaction pick = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (chosen ? UI_Flag_DrawBackground : 0)));
                    if (pick.clicked && !chosen) Prog__QueueOption(state, option, (i32)i, pick.clickOrder, false);
                }
                break;
            }
            String label = Prog__OptionName(frame, option, choices[Min((u32)value, choiceCount - 1)]);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionChoice/%u", (u32)option));
            UI_Interaction interaction = Prog__SettingsPicker(frame, key, label, state->schemesOpen == option + 1, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemesOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        default: break;
    }
}

// The name of a row and its (i), whose tip is the row's description, in `width` at most.
function void Prog__SettingsRowName(Prog_State *state, String identity, String label, String tooltip, f32 width, f32 height, b32 dim, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, info = floorf(20.0f * s + 0.5f), gap = floorf(4.0f * s + 0.5f);
    String shown = Prog__Ellipsize(&state->frameArena, m->font, label, MaxF32(0, width - info - gap));
    Prog__Label(shown, UI_Pixels(ceilf(R_TextWidth(m->font, shown)) + 1), height, 0, dim ? theme->textDim : theme->text, 0);
    if (!tooltip.length) return;
    Prog__Spacer(UI_Pixels(gap), UI_Pixels(height));
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "SettingsInfo/%S", identity));
    UI_SetNextPrefWidth(UI_Pixels(info));
    UI_SetNextPrefHeight(UI_Pixels(info));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextFont(m->iconsSmall);
    UI_SetNextColors((UI_Colors){ .text = UI->hotKey == key ? theme->text : theme->iconDisabled });
    UI_SetNextText(Icon_Info);
    UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
    Prog__DescribeTooltip(state, Prog_CommandKind_None, tooltip);
}

// The button that sets `option` back to its default, once it is not, before its control.
function void Prog__SettingsRestore(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 side = Prog__ToolbarButtonHeight(m);
    if (Prog_OptionIsDefault(state, option) || option == Prog_Option_ColorGroups) return;
    UI_Interaction restore = Prog__TextButton(StrFormat(&state->frameArena, "OptionRestore/%u", (u32)option), Icon_RotateCcw, m->iconsMedium, UI_Pixels(side), side, 0,
                                              theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
    if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_OptionRestore, (u64)option, 0, restore.clickOrder);
    Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Restore default setting"));
    Prog__Spacer(UI_Pixels(floorf(6.0f * m->scale + 0.5f)), UI_Pixels(side));
}

// A picture of Lantern in `groups`' colors, `width` by `height` at `x`, `y` in the block being built: its title bar and sidebar, the sheet on
// them with a tab, and rows of folders, one of them selected.
function void Prog__ThemePicture(const u32 *groups, f32 x, f32 y, f32 width, f32 height, f32 radius, const Prog_Metrics *m)
{
#define Prog__Group(name) Prog__HexColor(groups[Prog_Option_Color##name - Prog_Option_ColorClear])
    f32 s = m->scale, side = floorf(width * 0.27f), top = floorf(height * 0.17f), line = MaxF32(1, floorf(2.0f * s + 0.5f));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = Prog__Group(Caption) });
    UI_Block *picture = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
    UI_Parent(picture) {
        // The sidebar's names, the first lit.
        for (u32 i = 0; i < 4; ++i) {
            UI_SetNextFloatingOffset((UI_Vec2){ floorf(side * 0.22f), top + floorf(height * (0.1f + 0.13f * (f32)i)) });
            UI_SetNextPrefWidth(UI_Pixels(floorf(side * (i ? 0.5f : 0.62f))));
            UI_SetNextPrefHeight(UI_Pixels(line));
            UI_SetNextCornerRadius(line * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = i ? Prog__Group(Secondary) : Prog__Group(Text) });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        // The sheet, rounded where it meets the sidebar, and its tab on the strip over it.
        f32 tabWidth = floorf((width - side) * 0.36f), tabTop = floorf(top * 0.38f);
        UI_SetNextFloatingOffset((UI_Vec2){ side + floorf(width * 0.04f), tabTop });
        UI_SetNextPrefWidth(UI_Pixels(tabWidth));
        UI_SetNextPrefHeight(UI_Pixels(top - tabTop + line));
        UI_SetNextCornerRadius(floorf(3.0f * s + 0.5f));
        UI_SetNextShape(R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextColors((UI_Colors){ .background = Prog__Group(Background) });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        // Round where it meets the sidebar, and at the picture's own corner, which it fills.
        UI_SetNextFloatingOffset((UI_Vec2){ side, top });
        UI_SetNextPrefWidth(UI_Pixels(width - side));
        UI_SetNextPrefHeight(UI_Pixels(height - top));
        UI_SetNextCornerRadius(radius);
        UI_SetNextShape(R_Shape_SquareTopRight | R_Shape_SquareBottomLeft);
        UI_SetNextColors((UI_Colors){ .background = Prog__Group(Background) });
        UI_Block *sheet = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Parent(sheet) {
            f32 pitch = floorf((height - top) / 6.0f), folder = MaxF32(3, floorf(pitch * 0.42f)), left = floorf((width - side) * 0.08f);
            for (u32 i = 0; i < 5; ++i) {
                f32 rowY = floorf(pitch * 0.6f) + (f32)i * pitch;
                if (i == 1) {
                    UI_SetNextFloatingOffset((UI_Vec2){ floorf(left * 0.5f), rowY - floorf((pitch - folder) * 0.35f) });
                    UI_SetNextPrefWidth(UI_Pixels(width - side - left));
                    UI_SetNextPrefHeight(UI_Pixels(folder + 2 * floorf((pitch - folder) * 0.35f)));
                    UI_SetNextCornerRadius(floorf(2.0f * s + 0.5f));
                    UI_SetNextColors((UI_Colors){ .background = Prog__Group(Selection) });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
                UI_SetNextFloatingOffset((UI_Vec2){ left, rowY });
                UI_SetNextPrefWidth(UI_Pixels(folder));
                UI_SetNextPrefHeight(UI_Pixels(folder));
                UI_SetNextCornerRadius(MaxF32(1, floorf(folder * 0.2f)));
                UI_SetNextColors((UI_Colors){ .background = i == 3 ? Prog__Group(File) : Prog__Group(Folder) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                f32 widths[] = { 0.42f, 0.55f, 0.36f, 0.48f, 0.3f };
                UI_SetNextFloatingOffset((UI_Vec2){ left + folder + floorf(left * 0.6f), rowY + floorf((folder - line) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(floorf((width - side) * widths[i])));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextCornerRadius(line * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = i == 1 ? Prog__Group(ContentSelection) : Prog__Group(Text) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                // The details beside the names, dimmer.
                UI_SetNextFloatingOffset((UI_Vec2){ floorf((width - side) * 0.72f), rowY + floorf((folder - line) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(floorf((width - side) * 0.18f)));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextCornerRadius(line * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = Prog__Group(Secondary) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
    }
#undef Prog__Group
}

// The themes' cards across the column `width` wide at `y` in the page: Follow the System, half its light theme and half its dark one, then
// each theme in a picture of itself with its name under it, the chosen one ringed. A click chooses one; a custom one's cross deletes it.
function void Prog__ThemeCards(Prog_State *state, f32 x, f32 y, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, cardWidth, picture, card, gap = floorf(12.0f * s + 0.5f), lineGap = floorf(14.0f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    Prog__ThemeCardSize(width, m, &cardWidth, &picture, &card);
    u32 across = Prog__ThemeCardsAcross(width, m), count = Prog__ThemeCardCount(state);
    u32 names = 0;
    const String *schemes = Prog_OptionChoices(state, Prog_Option_ColorScheme, frame, &names);
    u32 shown = Prog_ShownScheme(state, NULL);
    f32 ring = MaxF32(1, floorf(2.0f * s + 0.5f)), apart = MaxF32(1, floorf(2.0f * s + 0.5f));
    y += floorf(6.0f * s + 0.5f);
    for (u32 c = 0; c < count; ++c) {
        b32 system = c == 0;
        u32 scheme = c - 1;
        if (!system && scheme >= names) continue;
        f32 cardX = x + (f32)(c % across) * (cardWidth + gap), cardY = y + (f32)(c / across) * (card + lineGap);
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "ThemeCard/%u", c));
        UI_Key dropKey = UI_KeyFromStr(key, S("Delete"));
        b32 chosen = system ? state->systemScheme : !state->systemScheme && scheme == shown, hot = UI->hotKey == key || UI->hotKey == dropKey;
        UI_SetNextFloatingOffset((UI_Vec2){ cardX, cardY });
        UI_SetNextPrefWidth(UI_Pixels(cardWidth));
        UI_SetNextPrefHeight(UI_Pixels(card));
        UI_Block *slot = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable);
        UI_Interaction pick = UI_InteractionFromBlock(slot);
        if (pick.clicked && !chosen) {
            if (system) Prog__QueueOption(state, Prog_Option_SystemScheme, 1, pick.clickOrder, false);
            else Prog__QueueOption(state, Prog_Option_ColorScheme, (i32)scheme, pick.clickOrder, false);
        }
        UI_Parent(slot) {
            u32 groups[Prog_ColorGroupCount];
            if (system) {
                // Half the light theme's picture and half the dark one's.
                String light = state->lightSchemeName.length ? StrMake(state->lightSchemeName.text, state->lightSchemeName.length) : S("light");
                Prog__UseScheme(state, light, groups);
                Prog__ThemePicture(groups, 0, 0, cardWidth, picture, radius, m);
                String dark = state->darkSchemeName.length ? StrMake(state->darkSchemeName.text, state->darkSchemeName.length) : S(Prog_DefaultScheme);
                Prog__UseScheme(state, dark, groups);
                f32 half = floorf(cardWidth * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ half, 0 });
                UI_SetNextPrefWidth(UI_Pixels(cardWidth - half));
                UI_SetNextPrefHeight(UI_Pixels(picture));
                UI_Parent(UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip)) Prog__ThemePicture(groups, -half, 0, cardWidth, picture, radius, m);
            } else {
                Prog__UseScheme(state, schemes[scheme], groups);
                Prog__ThemePicture(groups, 0, 0, cardWidth, picture, radius, m);
            }
            // Its outline, and the chosen one's ring a little outside it.
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(picture));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(MaxF32(1, floorf(s + 0.5f)));
            UI_SetNextColors((UI_Colors){ .border = hot && !chosen ? theme->textDim : theme->outline });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
            if (chosen) {
                UI_SetNextFloatingOffset((UI_Vec2){ -apart - ring, -apart - ring });
                UI_SetNextPrefWidth(UI_Pixels(cardWidth + 2 * (apart + ring)));
                UI_SetNextPrefHeight(UI_Pixels(picture + 2 * (apart + ring)));
                UI_SetNextCornerRadius(radius + apart + ring);
                UI_SetNextBorderThickness(ring);
                UI_SetNextColors((UI_Colors){ .border = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
            }
            String name = system ? Tr("System") : Prog__OptionName(frame, Prog_Option_ColorScheme, schemes[scheme]);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, picture + floorf(7.0f * s + 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = chosen || hot ? theme->text : theme->textDim });
            UI_SetNextText(Prog__Ellipsize(frame, m->detail, name, cardWidth));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText | UI_Flag_Clip);
            // A custom theme's cross, under the pointer, which asks before deleting it.
            if (!system && scheme >= Prog_BuiltInSchemes && hot) {
                f32 side = floorf(22.0f * s + 0.5f), inset = floorf(5.0f * s + 0.5f);
                R_Color fill = Prog__FloatingFill();
                fill.a = MaxF32(fill.a, 0.85f);
                UI_SetNextFloatingOffset((UI_Vec2){ cardWidth - side - inset, inset });
                UI_SetNextPrefWidth(UI_Pixels(side));
                UI_SetNextPrefHeight(UI_Pixels(side));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextCornerRadius(side * 0.5f);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = fill, .text = UI->hotKey == dropKey ? theme->text : theme->icon });
                UI_SetNextText(Icon_X);
                UI_Interaction drop = UI_InteractionFromBlock(UI_AddBlockFromKey(dropKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeDelete, scheme, 0, drop.clickOrder);
                Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Delete theme."));
            }
        }
    }
}

// The About rows: the logo, the name and the version, which a click copies, with Check for Updates; a newer version's Update; Lantern
// Setup; the repository.
function void Prog__SettingsAboutRow(Prog_State *state, u32 row, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    if (row == Prog_SettingsRow_About) {
        f32 logo = floorf(52.0f * s + 0.5f);
        if (state->setupLogo.u64[0]) {
            UI_SetNextPrefWidth(UI_Pixels(logo));
            UI_SetNextPrefHeight(UI_Pixels(logo));
            UI_SetNextImage(state->setupLogo, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ logo, logo }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_DrawImage);
            Prog__Spacer(UI_Pixels(floorf(14.0f * s + 0.5f)), UI_Pixels(height));
        }
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((height - m->title->lineHeight - m->detail->lineHeight - floorf(2.0f * s + 0.5f)) * 0.5f), 0, 0 });
        UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
            UI_SetNextFont(m->title);
            Prog__Label(NoTr("Lantern"), UI_Flex(), m->title->lineHeight, 0, theme->text, 0);
            Prog__Spacer(UI_Flex(), UI_Pixels(floorf(2.0f * s + 0.5f)));
            UI_Key key = UI_KeyFromStr(0, S("SettingsVersion"));
            String version = StrFormat(frame, TrF("Version %s"), LANTERN_VERSION);
            UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(m->detail, version)) + 1));
            UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = UI->hotKey == key ? theme->text : theme->textDim });
            UI_SetNextText(version);
            UI_Interaction copy = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
            if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_CopyVersion, 0, 0, copy.clickOrder);
            Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Copy the version, as for a bug report."));
        }
        if (Prog_HasRepository) {
            UI_Interaction check = Prog__SettingsButton(S("SettingsCheckUpdates"), Prog_CommandLabel(Prog_CommandKind_CheckForUpdates), Icon_RotateCcw, state->updateJob == NULL, m);
            if (check.clicked) Prog_QueueCommand(state, Prog_CommandKind_CheckForUpdates, 0, 0, check.clickOrder);
        }
        return;
    }
    String label, tooltip;
    Prog_SettingsRowText(row, false, &label, &tooltip);
    f32 room = width - floorf(180.0f * s + 0.5f);
    Prog__SettingsRowName(state, StrFormat(frame, "Row%u", row), label, tooltip, room, height, false, m);
    Prog__Spacer(UI_Flex(), UI_Pixels(height));
    if (row == Prog_SettingsRow_Update) {
        b32 busy = state->updateJob != NULL || state->updateReady;
        UI_Interaction update = Prog__SettingsButton(S("SettingsUpdate"), StrFormat(frame, TrF("Update to %S"), state->update.version), Icon_Download, !busy, m);
        if (update.clicked) Prog_QueueCommand(state, Prog_CommandKind_UpdateInstall, 0, 0, update.clickOrder);
    } else if (row == Prog_SettingsRow_Setup) {
        UI_Interaction setup = Prog__SettingsButton(S("SettingsSetup"), Tr("Open Setup"), Icon_HardDriveDownload, true, m);
        if (setup.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupOpen, 0, 0, setup.clickOrder);
    } else if (row == Prog_SettingsRow_Source) {
        UI_Interaction open = Prog__SettingsButton(S("SettingsSource"), NoTr("GitHub"), Icon_Share2, true, m);
        if (open.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupHomepage, 0, 0, open.clickOrder);
        Prog__DescribeTooltip(state, Prog_CommandKind_None, NoTr(Prog_RepositoryUrl));
    }
}

// A command's row on Shortcuts: its name and (i), a button that brings back its default hotkeys once they changed and one that adds a
// hotkey, then its hotkeys' chips, which a click rebinds.
function void Prog__SettingsCommandRow(Prog_State *state, Prog_CommandKind kind, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, side = Prog__ToolbarButtonHeight(m), gap = floorf(4.0f * s + 0.5f);
    Prog_HotkeyChip chips[4];
    u32 chipCount = Prog_HotkeyChips(frame, state, kind, chips, CArrayCount(chips));
    f32 chipsWidth = 0;
    for (u32 c = 0; c < chipCount; ++c) chipsWidth += Prog__HotkeyChipWidth(&chips[c], m) + gap;
    b32 changed = Prog_HotkeysChanged(state, kind);
    f32 room = width - chipsWidth - side * (changed ? 2 : 1) - 3 * gap;
    String tooltip = Prog_CommandTooltip(kind);
    Prog__SettingsRowName(state, StrFormat(frame, "Command%u", (u32)kind), Prog_CommandLabel(kind), tooltip, room, height, false, m);
    Prog__Spacer(UI_Flex(), UI_Pixels(height));
    if (changed) {
        UI_Interaction restore = Prog__TextButton(StrFormat(frame, "SettingsHotkeyRestore/%u", (u32)kind), Icon_RotateCcw, m->iconsMedium, UI_Pixels(side), side, 0,
                                                  theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
        if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRestore, (u64)kind, 0, restore.clickOrder);
        Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Restore default hotkeys."));
    }
    UI_Interaction add = Prog__TextButton(StrFormat(frame, "SettingsHotkeyAdd/%u", (u32)kind), Icon_Plus, m->iconsMedium, UI_Pixels(side), side, 0,
                                          theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
    if (add.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, (u64)kind, 0, add.clickOrder)->target = Prog_NewHotkeySlot;
    Prog__DescribeTooltip(state, Prog_CommandKind_None, Tr("Assign new hotkey."));
    for (u32 c = 0; c < chipCount; ++c) {
        Prog__Spacer(UI_Pixels(gap), UI_Pixels(height));
        Prog__HotkeyChipButton(state, NoTr("Settings"), kind, &chips[c], height, false, m);
    }
}

// The row `row` of the page, `width` wide and `height` tall in the block being built, lit `lit` after a search went to it.
function void Prog__SettingsRow(Prog_State *state, u32 row, f32 x, f32 y, f32 width, f32 height, f32 lit, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, pad = floorf(8.0f * s + 0.5f);
    if (row == Prog_SettingsRow_Themes) {
        Prog__ThemeCards(state, x, y, width, m);
        return;
    }
    R_Color mark = theme->selection;
    mark.a *= lit;
    UI_SetNextFloatingOffset((UI_Vec2){ x - pad, y });
    UI_SetNextPrefWidth(UI_Pixels(width + 2 * pad));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(floorf(8.0f * s + 0.5f));
    UI_SetNextColors((UI_Colors){ .background = mark });
    UI_Block *entry = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "SettingsRow/%u", row)), UI_Flag_Floating | UI_Flag_Clip | (lit > 0 ? UI_Flag_DrawBackground : 0));
    R_Rect r = entry->rect;
    b32 under = UI->mouse.x >= r.x0 && UI->mouse.x < r.x1 && UI->mouse.y >= r.y0 && UI->mouse.y < r.y1;
    UI_Parent(entry) {
        if (row >= Prog_SettingsRow_Command) {
            Prog__SettingsCommandRow(state, (Prog_CommandKind)(row - Prog_SettingsRow_Command), width, height, m);
        } else if (row >= Prog_Option_Count) {
            Prog__SettingsAboutRow(state, row, width, height, m);
        } else {
            // Over its own controls too, for Backspace to restore it.
            if (under) state->optionHovered = (u8)(row + 1);
            Prog_Option option = (Prog_Option)row;
            f32 control = Prog__SettingsControlWidth(state, option, m) + (Prog_OptionIsDefault(state, option) ? 0 : Prog__ToolbarButtonHeight(m) + floorf(6.0f * s + 0.5f));
            // The theme's colors sit in under Theme Colors.
            b32 color = Prog_Options[option].control == Prog_OptionControl_Color;
            f32 indent = color ? floorf(12.0f * s + 0.5f) : 0;
            if (indent > 0) Prog__Spacer(UI_Pixels(indent), UI_Pixels(height));
            String label, tooltip;
            Prog_SettingsRowText(row, false, &label, &tooltip);
            Prog__SettingsRowName(state, StrFormat(frame, "Option%u", row), label, tooltip, width - indent - control - floorf(16.0f * s + 0.5f), height, color, m);
            Prog__Spacer(UI_Flex(), UI_Pixels(height));
            Prog__SettingsRestore(state, option, m);
            Prog__SettingsControl(state, option, m);
        }
    }
}

// The rows the shown tab has, each in its group, and where each starts on its page and how tall it is, with the page's height: the tab's
// title, then its groups, a line between each two, each group's name in the column at its left, or over its rows where the page is narrow.
typedef struct Prog__SettingsLayout {
    u32 count;
    u32 *rows;
    u8 *groups;
    f32 *ys, *heights;
    f32 height;
    f32 column, x, rowsX, rowsWidth;
    b32 stacked;
} Prog__SettingsLayout;

function Prog__SettingsLayout Prog__SettingsLayOut(Prog_State *state, f32 pageWidth, const Prog_Metrics *m)
{
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    Prog__SettingsLayout result = {0};
    result.rows = ArenaPushArray(frame, Prog_SettingsMaxRows, u32);
    result.groups = ArenaPushArray(frame, Prog_SettingsMaxRows, u8);
    result.count = Prog_SettingsTabRows(state, state->settingsTab, result.rows, result.groups);
    result.ys = ArenaPushArray(frame, result.count + 1, f32);
    result.heights = ArenaPushArray(frame, result.count + 1, f32);
    f32 margin = floorf(24.0f * s + 0.5f);
    result.column = MinF32(floorf(640.0f * s + 0.5f), MaxF32(0, pageWidth - 2 * margin));
    result.x = floorf((pageWidth - result.column) * 0.5f);
    result.stacked = result.column < 520.0f * s;
    f32 label = result.stacked ? 0 : floorf(124.0f * s + 0.5f) + floorf(16.0f * s + 0.5f);
    result.rowsX = result.x + label;
    result.rowsWidth = result.column - label;
    f32 groupPad = floorf(18.0f * s + 0.5f), y = floorf(10.0f * s + 0.5f) + m->title->lineHeight + floorf(14.0f * s + 0.5f);
    for (u32 i = 0; i < result.count; ++i) {
        b32 first = i == 0 || result.groups[i] != result.groups[i - 1];
        if (first) {
            if (i) y += groupPad + MaxF32(1, floorf(s + 0.5f));
            y += groupPad;
            if (result.stacked) y += floorf(m->detail->lineHeight * 1.8f + 0.5f);
        }
        result.ys[i] = y;
        result.heights[i] = Prog__SettingsRowSize(state, result.rows[i], result.rowsWidth, m);
        y += result.heights[i];
    }
    result.height = y + groupPad + floorf(120.0f * s + 0.5f);
    return result;
}

// The search box's results under it: each row's tab's icon, its name with what was typed lit, and where it is, its tab and its group.
function void Prog__SettingsResults(Prog_State *state, f32 x, f32 y, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, pad = floorf(5.0f * s + 0.5f), rowHeight = Prog__Roomy(m->font, 34.0f, 2.3f, s), radius = floorf(10.0f * s + 0.5f);
    u32 found[6];
    u32 count = Prog_SettingsFind(state, found, CArrayCount(found));
    state->settingsHighlight = count ? Min(state->settingsHighlight, count - 1) : 0;
    f32 height = 2 * pad + (count ? (f32)count * rowHeight : rowHeight);
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("SettingsResults")));
    // In the page, which its offsets are from.
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SettingsResults")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    state->settingsSearchRect.y1 = MaxF32(state->settingsSearchRect.y1, box->rect.y1);
    UI_Parent(box) {
        if (!count) Prog__Label(Tr("No settings found"), UI_Flex(), rowHeight, floorf(10.0f * s + 0.5f), theme->textDim, 0);
        String typed = Prog_EditText(&state->settingsSearch), other = Prog_OtherLayout(frame, typed);
        for (u32 i = 0; i < count; ++i) {
            u32 row = found[i], group = 0, tab = Prog_SettingsRowTab(row, &group);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SettingsResult/%u", row));
            b32 lit = i == state->settingsHighlight || UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(rowHeight));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ floorf(10.0f * s + 0.5f), 0, floorf(10.0f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(6.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->selection });
            UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (lit ? UI_Flag_DrawBackground : 0));
            UI_Interaction go = UI_InteractionFromBlock(entry);
            if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_SettingsGo, row, 0, go.clickOrder);
            UI_Parent(entry) {
                Prog__Icon(Prog_SettingsTabIcon(tab), floorf(26.0f * s + 0.5f), rowHeight, lit ? theme->text : theme->icon, 0, m);
                String label, tooltip;
                Prog_SettingsRowText(row, false, &label, &tooltip);
                String where = StrFormat(frame, "%S  \xE2\x80\xBA  %S", Prog_Tr(Prog_SettingsTabNames[tab]), Prog_SettingsGroupName(group));
                f32 whereWidth = MinF32(ceilf(R_TextWidth(m->detail, where)) + 1, floorf(width * 0.45f));
                u8 *marks = ArenaPushArray(frame, label.length + 1, u8);
                Prog_PaletteScore(label, tooltip, typed, other, marks, NULL);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(rowHeight));
                UI_SetNextChildrenLayout(UI_Layout_Vertical);
                UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((rowHeight - m->line) * 0.5f), 0, 0 });
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) Prog__MarkedText(label, marks, m->font, m->line, lit ? theme->contentSelection : theme->text);
                UI_SetNextFont(m->detail);
                Prog__Label(Prog__Ellipsize(frame, m->detail, where, whereWidth), UI_Pixels(whereWidth), rowHeight, 0, lit ? theme->text : theme->textDim, 1);
            }
        }
    }
}

// The Settings screen in `area`, the room right of the sidebar: the active panel's tab strip with the Settings tab shown, and under it
// the page, its header with the search box and the tabs over the shown tab's rows, which scroll under it.
function void Prog__SettingsScreen(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 s = scale, width = area.x1 - area.x0;
    UI->keySeed = 0;
    Prog__UsePanel(state, state->activePanel);
    state->optionHovered = 0;
    f32 pageTop = area.y0 + m->separator + Prog__TitleStripHeight(m), pageHeight = MaxF32(0, area.y1 - pageTop);
    UI_SetNextFloatingOffset((UI_Vec2){ area.x0 - view.x0, area.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(area.y1 - area.y0));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *holder = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(holder) {
        // The window's top border over the strip, which keeps clear of the sidebar's toggle at the window's left edge.
        Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__TabStrip(state, width, true, MaxF32(0, Prog__ToggleRoom(m) - (area.x0 - view.x0)), true, state->sheetCorner, scale, m);
        // The page is the sheet, in the background color; over a see-through window the sheet's tint is under it already.
        b32 tinted = Prog__SheetTint(state).a > 0;
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(pageHeight));
        UI_SetNextColors((UI_Colors){ .background = theme->background });
        UI_Block *page = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SettingsPage")), UI_Flag_Clip | (tinted ? 0 : UI_Flag_DrawBackground));
        UI_Parent(page) {
            // The header: the search box, then the tabs in a pill, centered.
            f32 field = Prog__Roomy(m->font, 36.0f, 2.4f, s), tabHeight = Prog__Roomy(m->detail, 28.0f, 2.0f, s), pillPad = floorf(3.0f * s + 0.5f);
            f32 line = MaxF32(1, floorf(s + 0.5f)), pill = tabHeight + 2 * (pillPad + line);
            f32 headTop = floorf(24.0f * s + 0.5f), headGap = floorf(10.0f * s + 0.5f), header = headTop + field + headGap + pill + floorf(14.0f * s + 0.5f);
            Prog__SettingsLayout layout = Prog__SettingsLayOut(state, width, m);
            f32 contentHeight = MaxF32(0, pageHeight - header);
            state->settingsScrollMax = MaxF32(0, layout.height - contentHeight);
            // A row a search went to comes into the middle of what shows of the page.
            for (u32 i = 0; state->settingsJump && i < layout.count; ++i) {
                if (layout.rows[i] != state->settingsJump - 1) continue;
                state->settingsScroll = floorf(layout.ys[i] + layout.heights[i] * 0.5f - contentHeight * 0.5f);
                break;
            }
            state->settingsJump = 0;
            state->settingsScroll = UI__Clamp(state->settingsScroll, 0, state->settingsScrollMax);
            f32 scroll = floorf(UI_Animate(UI_KeyFromStr(0, StrFormat(frame, "SettingsScroll/%u", (u32)state->settingsTab)), state->settingsScroll, state->settingsScroll) + 0.5f);
            // The rows, under the header.
            UI_SetNextFloatingOffset((UI_Vec2){ 0, header });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(contentHeight));
            UI_Block *content = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            state->settingsPageRect = (R_Rect){ area.x0, pageTop + header, area.x1, area.y1 };
            u64 now = UI->nowMicroseconds;
            f32 since = state->settingsMarked ? (f32)(now - Min(state->settingsMarkedAt, now)) / 1e6f : 10;
            f32 lit = since < 1.4f ? 1 : MaxF32(0, 1 - (since - 1.4f) / 0.9f);
            if (state->settingsMarked && lit <= 0) state->settingsMarked = 0;
            if (lit > 0) UI_KeepAnimating();
            UI_Parent(content) {
                // The tab's title.
                String title = Prog_Tr(Prog_SettingsTabNames[state->settingsTab]);
                UI_SetNextFloatingOffset((UI_Vec2){ layout.x, floorf(10.0f * s + 0.5f) - scroll });
                UI_SetNextPrefWidth(UI_Pixels(layout.column));
                UI_SetNextPrefHeight(UI_Pixels(m->title->lineHeight));
                UI_SetNextFont(m->title);
                UI_SetNextColors((UI_Colors){ .text = theme->text });
                UI_SetNextText(title);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                f32 groupPad = floorf(18.0f * s + 0.5f);
                for (u32 i = 0; i < layout.count; ++i) {
                    f32 y = layout.ys[i] - scroll, h = layout.heights[i];
                    b32 first = i == 0 || layout.groups[i] != layout.groups[i - 1];
                    if (first) {
                        // The line over the group, and its name, beside its first row or over it.
                        if (i) {
                            UI_SetNextFloatingOffset((UI_Vec2){ layout.x, y - groupPad - line - (layout.stacked ? floorf(m->detail->lineHeight * 1.8f + 0.5f) : 0) });
                            UI_SetNextPrefWidth(UI_Pixels(layout.column));
                            UI_SetNextPrefHeight(UI_Pixels(line));
                            UI_SetNextColors((UI_Colors){ .background = theme->separator });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                        f32 firstHeight = layout.rows[i] >= Prog_SettingsRow_Command ? h : MinF32(h, Prog__SettingsRowHeight(m) * 2);
                        f32 nameY = layout.stacked ? y - floorf(m->detail->lineHeight * 1.8f + 0.5f) : y + floorf((firstHeight - m->detail->lineHeight) * 0.5f);
                        if (layout.rows[i] == Prog_SettingsRow_Themes) nameY = y + floorf(6.0f * s + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ layout.x, nameY });
                        UI_SetNextPrefWidth(UI_Pixels(layout.stacked ? layout.column : floorf(124.0f * s + 0.5f)));
                        UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
                        UI_SetNextFont(m->detail);
                        UI_SetNextColors((UI_Colors){ .text = theme->textHeading });
                        UI_SetNextText(Prog_SettingsGroupName(layout.groups[i]));
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText | UI_Flag_Clip);
                    }
                    // Only the rows in sight, and a little past it.
                    if (y + h < -h || y > contentHeight + h) continue;
                    f32 rowLit = state->settingsMarked == layout.rows[i] + 1 ? lit : 0;
                    Prog__SettingsRow(state, layout.rows[i], layout.rowsX, y, layout.rowsWidth, h, rowLit, m);
                }
            }
            // The scroll bar: a thumb as long as the share of the page shown, where it is, which drags the page.
            if (state->settingsScrollMax > 0) {
                f32 bar = floorf(6.0f * s + 0.5f), track = contentHeight - 2 * bar, thumb = MaxF32(floorf(track * contentHeight / layout.height), floorf(32.0f * s + 0.5f));
                UI_Key key = UI_KeyFromStr(0, S("SettingsThumb"));
                b32 active = UI->activeKey == key;
                // It shows while the page scrolls, and while the pointer is at the page's right edge.
                R_Rect lane = state->settingsPageRect;
                lane.x0 = lane.x1 - 2 * bar;
                b32 reached = active || UI->hotKey == key || (!UI->activeKey && !UI->hotKey && UI->mouseKnown && UI__Contains(lane, UI->mouse));
                UI_SetNextOpacity(UI_ScrollBarShown(key, scroll, layout.height, reached));
                UI_SetNextFloatingOffset((UI_Vec2){ width - 2 * bar, header + bar + floorf((track - thumb) * scroll / state->settingsScrollMax) });
                UI_SetNextPrefWidth(UI_Pixels(bar));
                UI_SetNextPrefHeight(UI_Pixels(thumb));
                UI_SetNextCornerRadius(bar * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = active || UI->hotKey == key ? theme->textDim : theme->track });
                UI_Interaction drag = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable));
                if (drag.pressed) state->settingsGrab = state->settingsScroll;
                if (drag.active && track > thumb) {
                    state->settingsScroll = UI__Clamp(state->settingsGrab + (UI->mouse.y - UI->pressOrigin.y) * state->settingsScrollMax / (track - thumb), 0, state->settingsScrollMax);
                }
            }
            // The header, over the rows' room: the search box, which a press types in, Ctrl+F's chip in it, and the tabs under it.
            f32 boxWidth = layout.column, boxX = layout.x;
            UI_Key boxKey = UI_KeyFromStr(0, S("SettingsSearch"));
            UI_SetNextFloatingOffset((UI_Vec2){ boxX, headTop });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ floorf(10.0f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(8.0f * s + 0.5f));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = state->settingsTyping ? theme->outlineSelection : UI->hotKey == boxKey ? theme->textDim : theme->outline });
            UI_Block *box = UI_AddBlockFromKey(boxKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
            state->settingsSearchRect = box->rect;
            UI_Interaction typeIn = UI_InteractionFromBlock(box);
            if (typeIn.pressed) Prog_QueueCommand(state, Prog_CommandKind_SettingsType, 1, 0, typeIn.pressOrder);
            UI_Parent(box) {
                Prog__SearchIcon(floorf(24.0f * s + 0.5f), field, theme->textDim, 0, 0, m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(field));
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                    if (!state->settingsSearch.length) {
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                        UI_SetNextPrefHeight(UI_Pixels(m->line));
                        UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                        UI_SetNextText(Tr("Search settings"));
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                    }
                    Prog__EditContents(&state->settingsSearch, 0, floorf((field - m->line) * 0.5f + 0.5f), state->settingsTyping, m);
                }
                Prog__Chip(NoTr("Ctrl F"), field, false, false, m);
            }
            // The tabs, each its icon and name, the shown one lit; where they do not fit, the others keep only their icons.
            f32 iconWidth = floorf(22.0f * s + 0.5f), tabPad = floorf(11.0f * s + 0.5f), gap = floorf(2.0f * s + 0.5f);
            f32 widths[Prog_SettingsTab_Count], total = 0;
            for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) widths[t] = iconWidth + ceilf(R_TextWidth(m->detail, Prog_Tr(Prog_SettingsTabNames[t]))) + 2 * tabPad;
            for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) total += widths[t] + (t ? gap : 0);
            b32 compact = total + 2 * (pillPad + line) > width - 2 * floorf(12.0f * s + 0.5f);
            if (compact) {
                total = 0;
                for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) {
                    if (t != state->settingsTab) widths[t] = iconWidth + 2 * floorf(6.0f * s + 0.5f);
                    total += widths[t] + (t ? gap : 0);
                }
            }
            f32 pillWidth = total + 2 * (pillPad + line);
            UI_SetNextFloatingOffset((UI_Vec2){ floorf((width - pillWidth) * 0.5f), headTop + field + headGap });
            UI_SetNextPrefWidth(UI_Pixels(pillWidth));
            UI_SetNextPrefHeight(UI_Pixels(pill));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ pillPad + line, 0, pillPad + line, 0 });
            UI_SetNextCornerRadius(floorf(10.0f * s + 0.5f));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = theme->caption, .border = theme->outline });
            UI_Block *tabs = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(tabs) for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) {
                if (t) Prog__Spacer(UI_Pixels(gap), UI_Pixels(tabHeight));
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SettingsTab/%u", t));
                b32 shown = t == state->settingsTab, hot = UI->hotKey == key;
                UI_SetNextPrefWidth(UI_Pixels(widths[t]));
                UI_SetNextPrefHeight(UI_Pixels(tabHeight));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ compact && !shown ? floorf(6.0f * s + 0.5f) : tabPad - floorf(2.0f * s + 0.5f), 0, 0, 0 });
                UI_SetNextCornerRadius(floorf(7.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->selection });
                UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (shown ? UI_Flag_DrawBackground : 0));
                UI_Interaction pick = UI_InteractionFromBlock(button);
                if (pick.clicked && !shown) Prog_QueueCommand(state, Prog_CommandKind_SettingsTab, t, 0, pick.clickOrder);
                R_Color ink = shown ? theme->contentSelection : hot ? theme->text : theme->textDim;
                UI_Parent(button) {
                    UI_SetNextFont(m->iconsMedium);
                    Prog__Label(Prog_SettingsTabIcon(t), UI_Pixels(iconWidth), tabHeight, 0, ink, 0);
                    if (!compact || shown) {
                        UI_SetNextFont(m->detail);
                        Prog__Label(Prog_Tr(Prog_SettingsTabNames[t]), UI_Flex(), tabHeight, 0, ink, 0);
                    }
                }
                if (compact && !shown) Prog__DescribeTooltip(state, Prog_CommandKind_None, Prog_Tr(Prog_SettingsTabNames[t]));
            }
            // What the search finds, over the rest, while it is typed in.
            if (state->settingsTyping && state->settingsSearch.length) Prog__SettingsResults(state, boxX, headTop + field + floorf(4.0f * s + 0.5f), boxWidth, m);
        }
    }
}

// The window's buttons at the top right of the Setup page, as the title strip has them.
function void Prog__SetupWindowButtons(Prog_State *state, f32 scale, const Prog_Metrics *m)
{
    if (!PlatformWindowHasButtons()) return;
    R_Rect view = UI->root->rect;
    f32 controlWidth = Prog__WindowButtonWidth(scale), height = Prog__TitleStripHeight(m) - m->separator;
    UI_SetNextFloatingOffset((UI_Vec2){ view.x1 - view.x0 - controlWidth * 3, 0 });
    UI_SetNextPrefWidth(UI_Pixels(controlWidth * 3));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *buttons = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(buttons) {
        Prog_WindowButton maximize = PlatformWindowIsMaximized() ? Prog_WindowButton_Restore : Prog_WindowButton_Maximize;
        Prog__WindowButton(state, S("WindowMinimize"), Prog_WindowButton_Minimize, Prog_CommandKind_WindowMinimize, controlWidth, height, scale, m);
        Prog__WindowButton(state, S("WindowMaximize"), maximize, Prog_CommandKind_WindowToggleMaximize, controlWidth, height, scale, m);
        Prog__WindowButton(state, S("WindowClose"), Prog_WindowButton_Close, Prog_CommandKind_WindowClose, controlWidth, height, scale, m);
    }
}

// A line of `text` in `font` floating at `x`, with its middle at `y`, in the Setup page.
function UI_Block *Prog__SetupText(String text, const R_Font *font, R_Color color, f32 x, f32 y)
{
    f32 height = font->lineHeight;
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(x + 0.5f), floorf(y - height * 0.5f + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(font, text))));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFont(font);
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(text);
    return UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
}

// One of the Setup page's buttons: its word in the large text, centered at `y`, lighter under the pointer and dimmer while it would do nothing.
function void Prog__SetupButton(Prog_State *state, String identity, String word, String tip, Prog_CommandKind command, b32 enabled, f32 middle, f32 y,
                                const R_Font *font, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    f32 width = ceilf(R_TextWidth(font, word)) + 2 * m->gap, height = font->lineHeight + m->gap;
    R_Color dim = theme->textDim, under = theme->background;
    R_Color color = !enabled ? (R_Color){ under.r + (dim.r - under.r) * 0.8f, under.g + (dim.g - under.g) * 0.8f, under.b + (dim.b - under.b) * 0.8f, 1 }
                  : UI->hotKey == key ? theme->text : dim;
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(middle - width * 0.5f + 0.5f), floorf(y - height * 0.5f + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextFont(font);
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(word);
    UI_Interaction interaction = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawText | (enabled ? UI_Flag_LeftMouseClickable : 0)));
    if (enabled && interaction.clicked) Prog_QueueCommand(state, command, 0, 0, interaction.clickOrder);
    if (enabled && tip.length) Prog__PopupTooltip(state, tip);
}

// The Setup page's lines across it, fading out smoothly at their ends: the fade's strip stretched across, in the line's color.
function void Prog__SetupLine(Prog_State *state, f32 middle, f32 y, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 half = floorf(356.0f * m->scale + 0.5f), thick = MaxF32(1, floorf(1.6f * m->scale + 0.5f));
    UI_SetNextFloatingOffset((UI_Vec2){ middle - half, floorf(y + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(2 * half));
    UI_SetNextPrefHeight(UI_Pixels(thick));
    UI_SetNextImage(state->setupFade, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ 2 * half, thick }, theme->tabBorder);
    UI_AddBlock(UI_Flag_Floating | (state->setupFade.u64[0] ? UI_Flag_DrawImage : 0));
}

// Lantern Setup, in place of the panels: the logo over the version, a line, where the install goes and its switches, then the buttons that
// install it or change it, uninstall it and go back. A press on the page's empty space moves the window.
function void Prog__SetupPage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 s = m->scale, middle = floorf((view.x1 - view.x0) * 0.5f);
    const R_Font *large = state->setupFonts[0] ? state->setupFonts[0] : m->font, *medium = state->setupFonts[1] ? state->setupFonts[1] : m->font;
    const R_Font *fine = state->setupFonts[2] ? state->setupFonts[2] : m->font, *title = state->setupFonts[3] ? state->setupFonts[3] : large;
    const P_Install *setup = &state->setup;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *page = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SetupPage")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable);
    UI_Interaction drag = UI_InteractionFromBlock(page);
    if (drag.pressed) Prog_QueueCommand(state, Prog_CommandKind_WindowMove, 0, 0, drag.pressOrder);
    UI_Parent(page) {
        f32 logo = floorf(128.0f * s + 0.5f), logoTop = floorf(51.6f * s + 0.5f);
        // The logo comes in as the page opens: it fades in and grows from 60% past its size and back, over 600 ms, and the name fades in after it.
        // The pointer coming onto it bounces it a little.
        f32 since = (f32)(UI->nowMicroseconds - Min(state->setupOpenedAt, UI->nowMicroseconds)) / 1e6f, t = UI->animate ? MinF32(since / 0.6f, 1) : 1;
        f32 back = 1 + 2.70158f * (t - 1) * (t - 1) * (t - 1) + 1.70158f * (t - 1) * (t - 1);
        f32 grown = 0.6f + 0.4f * back, shown = MinF32(t * 2.5f, 1), named = UI->animate ? MinF32(MaxF32((since - 0.2f) / 0.4f, 0), 1) : 1;
        UI_Key logoKey = UI_KeyFromStr(0, S("SetupLogo"));
        b32 over = UI->hotKey == logoKey;
        UI_Animation *hover = UI__Animation(UI_KeyFromStr(0, S("SetupLogoHover")), 0);
        if (hover && over && hover->value == 0 && t >= 1) hover->startMicroseconds = UI->nowMicroseconds;
        if (hover) hover->value = over ? 1.0f : 0.0f;
        f32 bounced = hover ? (f32)(UI->nowMicroseconds - Min(hover->startMicroseconds, UI->nowMicroseconds)) / 1e6f : 1;
        if (UI->animate && bounced < 0.4f && t >= 1) grown += 0.08f * sinf(bounced / 0.4f * 3.14159265f) * (1 - bounced / 0.4f);
        if (t < 1 || named < 1 || (UI->animate && bounced < 0.4f)) UI_KeepAnimating();
        if (state->setupLogo.u64[0]) {
            // Unrounded while it moves, so that it grows smoothly about its middle rather than a pixel at a time, which would also shake it.
            f32 size = grown == 1 ? logo : logo * grown;
            UI_SetNextFloatingOffset((UI_Vec2){ middle - size * 0.5f, logoTop + (logo - size) * 0.5f });
            UI_SetNextPrefWidth(UI_Pixels(size));
            UI_SetNextPrefHeight(UI_Pixels(size));
            UI_SetNextImage(state->setupLogo, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ size, size }, (R_Color){ 1, 1, 1, shown });
            // A click opens Lantern's page on GitHub, when the project has one.
            UI_Interaction click = UI_InteractionFromBlock(UI_AddBlockFromKey(logoKey, UI_Flag_Floating | UI_Flag_DrawImage | (Prog_HasRepository ? UI_Flag_LeftMouseClickable : 0) |
                                                                              (grown == 1 ? 0 : UI_Flag_ImageSubpixel)));
            if (Prog_HasRepository) {
                if (click.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupHomepage, 0, 0, click.clickOrder);
                Prog__PopupTooltip(state, Tr("Open Lantern's page on GitHub."));
            }
        }
        String name = NoTr("Lantern");
        R_Color nameInk = theme->icon;
        nameInk.a *= named;
        Prog__SetupText(name, title, nameInk, middle - floorf(R_TextWidth(title, name) * 0.5f), floorf(220.0f * s + 0.5f));
        // What runs and what is installed: the version in a brighter color.
        String before, version, after;
        if (setup->running) {
            before = StrFormat(frame, "%S ", Tr("Installed version")), version = S(LANTERN_VERSION), after = S(".");
        } else if (!setup->installed) {
            before = StrFormat(frame, "%S ", Tr("Standalone version")), version = S(LANTERN_VERSION), after = S(".");
        } else if (setup->same) {
            before = Tr("The same version is already installed at:"), version = after = (String){0};
        } else {
            before = StrFormat(frame, "%S (", Tr("A different version")), version = setup->version.length ? setup->version : Tr("unknown"), after = StrFormat(frame, ") %S", Tr("is installed."));
        }
        f32 lineWidth = R_TextWidth(medium, before) + R_TextWidth(medium, version) + R_TextWidth(medium, after), x = middle - floorf(lineWidth * 0.5f), y = floorf(282.8f * s + 0.5f);
        Prog__SetupText(before, medium, theme->textDim, x, y);
        if (version.length) Prog__SetupText(version, medium, theme->icon, x + R_TextWidth(medium, before), y);
        if (after.length) Prog__SetupText(after, medium, theme->textDim, x + R_TextWidth(medium, before) + R_TextWidth(medium, version), y);
        Prog__SetupLine(state, middle, floorf(318.4f * s + 0.5f), m);
        // Where it goes, which is always the same folder.
        f32 boxWidth = floorf(504.0f * s + 0.5f), boxLeft = middle - floorf(boxWidth * 0.5f), boxTop = floorf(393.6f * s + 0.5f), boxHeight = floorf(44.8f * s + 0.5f);
        Prog__SetupText(setup->installed ? Tr("Installed Path:") : Tr("Install Path:"), large, theme->textDim, boxLeft, floorf(360.8f * s + 0.5f));
        UI_SetNextFloatingOffset((UI_Vec2){ boxLeft, boxTop });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(boxHeight));
        UI_SetNextCornerRadius(floorf(2.4f * s + 0.5f));
        UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * s + 0.5f)));
        UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        String folder = Prog__Ellipsize(frame, fine, P_NativePath(frame, setup->folder), boxWidth - floorf(17.6f * s + 0.5f));
        Prog__SetupText(folder, fine, theme->textDim, boxLeft + floorf(8.8f * s + 0.5f), boxTop + floorf(boxHeight * 0.5f));
        // The switches, each after its name, in two columns of two rows.
        local_persist const String names[4] = { TrInit("Desktop shortcut:"), TrInit("Add to PATH:"), TrInit("Set as default:"), TrInit("Context menu:") };
        local_persist const String tips[4] = { TrInit("Creates a shortcut on the desktop for quick access to Lantern."),
                                                TrInit("Allows Lantern to be launched from the command line using Lantern.exe."),
                                                TrInit("Opens folders with Lantern and assigns it to the Win+E shortcut."),
                                                TrInit("Adds Lantern to Explorer's right-click menus: Show in Lantern on files, Open in Lantern on folders and Open Lantern here inside one.") };
        b32 values[4] = { state->setupDesktop, state->setupOnPath, state->setupDefault, state->setupMenu };
        u32 columns[4] = { 0, 1, 1, 0 }, rows[4] = { 0, 1, 0, 1 };
        f32 wide = floorf(45.6f * s + 0.5f), tall = floorf(28.8f * s + 0.5f);
        f32 labels[2] = { middle - floorf(225.6f * s + 0.5f), middle + floorf(18.4f * s + 0.5f) }, switches[2] = { middle - floorf(64.0f * s + 0.5f), middle + floorf(142.4f * s + 0.5f) };
        for (u32 i = 0; i < CArrayCount(values); ++i) {
            f32 row = floorf((484.4f + 43.2f * (f32)rows[i]) * s + 0.5f);
            Prog__SetupText(Prog_Tr(names[i]), medium, theme->textDim, labels[columns[i]], row + floorf(1.6f * s + 0.5f));
            UI_SetNextFloatingOffset((UI_Vec2){ switches[columns[i]], row - floorf(tall * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(wide));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
            UI_Parent(holder) {
                UI_Interaction flip = Prog__Switch(UI_KeyFromStr(0, StrFormat(frame, "SetupSwitch/%u", i)), values[i], wide, tall, floorf(2.4f * s + 0.5f), m);
                if (flip.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupToggle, i, 0, flip.clickOrder);
                Prog__PopupTooltip(state, tips[i]);
            }
        }
        if (!setup->installed) {
            String note = Tr("All options can be enabled or disabled after install.");
            Prog__SetupText(note, fine, theme->textDim, middle - floorf(R_TextWidth(fine, note) * 0.5f), floorf(552.0f * s + 0.5f));
        }
        // Install, replace or change; changing does something only once a switch differs from the install.
        b32 changed = state->setupDesktop != setup->desktopShortcut || state->setupOnPath != setup->onPath || state->setupDefault != setup->setDefault ||
                      state->setupMenu != setup->contextMenu;
        String word = !setup->installed ? Tr("Install") : setup->same ? Tr("Modify") : Tr("Install & Replace");
        String tip = !setup->installed ? StrFormat(frame, TrF("This will install version %s on your PC."), LANTERN_VERSION)
                   : setup->same ? Tr("This will apply modifications to the existing installation.")
                                 : StrFormat(frame, TrF("This will overwrite the existing version %S with version %s."), setup->version, LANTERN_VERSION);
        Prog__SetupButton(state, S("SetupInstall"), word, tip, Prog_CommandKind_SetupInstall, !setup->installed || !setup->same || changed, middle, floorf(608.0f * s + 0.5f), large, m);
        Prog__SetupLine(state, middle, floorf(646.4f * s + 0.5f), m);
        if (setup->installed) {
            Prog__SetupButton(state, S("SetupUninstall"), Tr("Uninstall"), Tr("This will remove the current version from your PC, including its shortcuts, right-click entries, default program registration and PATH changes."),
                              Prog_CommandKind_SetupUninstall, true, middle, floorf(688.8f * s + 0.5f), large, m);
        }
        Prog__SetupButton(state, S("SetupBack"), Tr("Back"), (String){0}, Prog_CommandKind_SetupBack, true, middle, floorf((setup->installed ? 744.0f : 688.8f) * s + 0.5f), large, m);
    }
}

#if defined(DEBUG)
// LANTERN_ICON_SHEET=1 covers a debug build's window with every icon glyph at the three sizes drawn, each under its number in Icons.txt, then the icons drawn by hand, so that they can be compared side by side.
function void Prog__IconSheet(Prog_State *state, const Prog_Metrics *m)
{
    local_persist i32 wanted = -1;
    if (wanted < 0) {
        Scratch scratch = GetScratch();
        wanted = P_EnvironmentValue(scratch.arena, S("LANTERN_ICON_SHEET")).length != 0;
        ReleaseScratch(scratch);
    }
    if (!wanted) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 cell = floorf(m->line * 2.6f + 0.5f), line = m->row;
    u32 columns = Max(1u, (u32)((view.x1 - view.x0) / cell));
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *sheet = UI_AddBlockFromKey(UI_KeyFromStr(0, S("IconSheet")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
    const R_Font *faces[3] = { m->icons, m->iconsMedium, m->iconsSmall };
    UI_Parent(sheet) {
        for (u32 i = 0; i <= Icon_Count; ++i) {
            f32 x = (f32)(i % columns) * cell, y = (f32)(i / columns) * (4 * line);
            UI_SetNextFloatingOffset((UI_Vec2){ x, y });
            UI_SetNextPrefWidth(UI_Pixels(cell));
            UI_SetNextPrefHeight(UI_Pixels(4 * line));
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Parent(UI_AddBlock(UI_Flag_Floating)) {
                UI_SetNextFont(m->detail);
                Prog__Label(i < Icon_Count ? StrFormat(frame, "%u", i) : S("hand"), UI_Pixels(cell), line, 0, theme->textDim, 0.5f);
                if (i == Icon_Count) {
                    Prog__SearchIcon(cell, line, theme->icon, 0.5f, 0, m);
                    continue;
                }
                u32 rune = Icon_FirstRune + i;
                char *bytes = ArenaPushArray(frame, 3, char);
                bytes[0] = (char)(0xE0 | (rune >> 12)), bytes[1] = (char)(0x80 | ((rune >> 6) & 0x3F)), bytes[2] = (char)(0x80 | (rune & 0x3F));
                for (u32 f = 0; f < 3; ++f) {
                    UI_SetNextFont(faces[f]);
                    Prog__Label((String){ bytes, 3 }, UI_Pixels(cell), line, 0, theme->icon, 0.5f);
                }
            }
        }
    }
}
#endif
function void Prog_BuildUI(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    state->iconsPending = 0;
    state->hotToolbarCommand = Prog_CommandKind_None;
    state->permissionsPath = (String){0};
    state->tabGhost = NULL;
    state->foreignOver = false;
    state->hasHoverRow = false;
    state->hoverSpacePanel = 0;
    state->hoverMenuPath = (String){0};
    state->tooltipKey = 0;
    state->tooltipAbove = false;
    state->tooltipPath = (String){0};
    state->cursor = PlatformCursor_Arrow;
    for (u32 i = 0; i < state->panelCount; ++i) state->panels[i].inspectorRect = state->panels[i].listRect = (R_Rect){0}, state->panels[i].listHeader = 0;
    state->inspectorTextRect = (R_Rect){0};
    state->bookmarkDropShown = 0;
    state->coverDropShownLength = 0;
    state->coverDropBulkShown = false;
    state->userGroupDropShown = state->userGroupDropShownIn = 0;
    ArenaClear(&state->dropPlaceArena);
    state->dropPlace = (String){0};
    state->pointerPanel = 0;
    Prog__EnsureTab(state);
    // A dragged tab is let go where the last build found it would go; Ctrl, held now, copies it.
    if (state->tabDrag && UI->activeKey != state->tabDragKey) {
        state->tabDrag = false;
        state->tabDropped = state->tabDrop;
        state->tabDropped.copy = (UI->mods & KeyMod_Control) != 0;
        if (state->tabDropped.kind != Prog_TabDrop_None) Prog_QueueCommand(state, Prog_CommandKind_TabDrop, 0, 0, 0)->panel = 0;
    }
    if (state->tabDragCancelled && UI->activeKey != state->tabDragKey) state->tabDragCancelled = false;
    state->tabDrop.kind = Prog_TabDrop_None;
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->squareCorners;
    UI->reverseScroll = state->reverseScroll;
    i32 iconSize = (i32)floorf(16.0f * scale + 0.5f);
    // Icons from another theme or the system's updated ones are loaded again in place; a new size's start over.
    b32 iconsChanged = P_IconThemeChanged();
    if (iconSize != state->iconSize) Prog__ResetIcons(state, iconSize);
    else if (iconsChanged) Prog_ReloadIcons(state);
    state->iconScale = scale;
    const Prog_Metrics *m = &metrics;
    // Maximized or full screen, the screen's top edge is the title bar's: the pointer pressed against it reaches the buttons along it, which
    // sit a little below.
    b32 edge = (PlatformWindowIsMaximized() || PlatformWindowIsFullscreen()) && !state->uiHidden;
    state->ui.snapAbove = edge ? m->separator + floorf(Prog__TitleStripHeight(m) * 0.25f) : 0;
    state->ui.snapTo = m->separator + floorf(Prog__TitleStripHeight(m) * 0.5f);

    UI->root->props.childrenPadding = (UI_Padding){0};
    UI->root->props.childrenLayout = UI_Layout_Horizontal;
    R_Rect view = UI->root->rect;
    Prog__VideoAdvance(state);
    if (state->setupOpen) {
        Prog__SetupPage(state, m);
        Prog__SetupWindowButtons(state, scale, m);
        Prog__Tooltip(state, m);
        Prog__WindowBorder(m);
        state->hotkeyChipShown = false;
        return;
    }
    // The sidebar springs in and out from the left edge as the inspector does: quickly, a little past its width and back as it opens, settling
    // in about a third of a second, and on a stiffer spring that stops at the edge as it shuts. Its contents move with it rather than squeezing.
    f32 full = m->sidebar + m->separator;
    f32 target = state->sidebarHidden || state->uiHidden ? 0.0f : 1.0f, shown = target;
    UI_Animation *spring = UI__Animation(UI_KeyFromStr(0, S("SidebarSlide")), target);
    if (spring && UI_SpringStep(spring, target, target > 0 ? 0.28f : 0.2f, target > 0 ? 0.76f : 1.0f)) {
        shown = MaxF32(0, spring->value);
        UI_KeepAnimating();
    }
    f32 sidebar = floorf(full * shown + 0.5f);
    // The panels lie on the chrome, the title bar and the sidebar, as a sheet with an edge of its own, rounded where it meets the sidebar and
    // in step with it as it slides, as Sonora's page lies on its chrome.
    f32 sheetTop = view.y0 + Prog__TitleStripHeight(m);
    state->sheetCorner = sidebar > 0 && !UI->squareCorners ? floorf(Prog__SheetRadius(m) * MinF32(1, sidebar / full) + 0.5f) : 0;
    if (sidebar > 0) {
        UI_SetNextPrefWidth(UI_Pixels(sidebar));
        UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenPadding((UI_Padding){ MinF32(0, sidebar - full), 0, 0, 0 });
        UI_Block *slide = UI_AddBlock(UI_Flag_Clip);
        // Past its width it stretches, its list as much wider, rather than leaving the window's edge.
        f32 over = MaxF32(0, sidebar - full);
        Prog_Metrics wide = *m;
        wide.sidebar += over;
        UI_Parent(slide) Prog__SidebarColumn(state, full + over, view.y1 - view.y0, scale, &wide);
    }
    R_Rect area = { view.x0 + sidebar, view.y0, view.x1, view.y1 };
    // Over a see-through window the sheet is a tint under the panels, which are clear; the shown tab is tinted as it is.
    R_Color sheet = Prog__SheetTint(state);
    if (sheet.a > 0) {
        f32 top = sheetTop + m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ area.x0 - view.x0, top - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(view.x1 - area.x0));
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, view.y1 - top)));
        UI_SetNextCornerRadius(MaxF32(0, state->sheetCorner - m->separator));
        UI_SetNextShape(R_Shape_SquareTopRight | R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextBlur(-1);
        UI_SetNextColors((UI_Colors){ .background = sheet });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    // A zoomed panel grows from its place to the whole area, easing, and shrinks back when unzoomed; the others are not built while it
    // covers them. Moving the keyboard to another panel unzooms it.
    u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    if (state->zoomedPanel && (owner != state->zoomedPanel || Prog_PanelIndex(state, state->zoomedPanel) == UINT32_MAX)) state->zoomedPanel = 0;
    if (state->zoomedPanel) state->zoomShownPanel = state->zoomedPanel;
    f32 zoomed = UI_Animate(UI_KeyFromStr(0, S("PanelZoom")), state->zoomedPanel ? 1.0f : 0.0f, 0);
    u32 zoomIndex = state->zoomShownPanel ? Prog_PanelIndex(state, state->zoomShownPanel) : UINT32_MAX;
    if (zoomIndex == UINT32_MAX || (!state->zoomedPanel && zoomed < 0.001f)) {
        state->zoomShownPanel = 0;
        zoomIndex = UINT32_MAX;
    }
    // The Settings screen takes the panels' place while it shows.
    if (state->settingsOpen) Prog__SettingsScreen(state, area, scale, m);
    else if (zoomIndex == UINT32_MAX || zoomed < 0.999f) Prog__Layout(state, 0, area, area, scale, m);
    if (zoomIndex != UINT32_MAX && !state->settingsOpen) {
        R_Rect from = state->zoomFrom, rect = {
            floorf(from.x0 + (area.x0 - from.x0) * zoomed + 0.5f), floorf(from.y0 + (area.y0 - from.y0) * zoomed + 0.5f),
            floorf(from.x1 + (area.x1 - from.x1) * zoomed + 0.5f), floorf(from.y1 + (area.y1 - from.y1) * zoomed + 0.5f),
        };
        UI->keySeed = 0;
        UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - view.x0, rect.y0 - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
        UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
        UI_Parent(holder) Prog__PanelUI(state, zoomIndex, rect, area, scale, m);
    }
    UI->keySeed = 0;
    if (sidebar > 0) {
        Prog__SidebarEdge(state, view.x0 + sidebar - full, view.x0 + sidebar, sheetTop + MaxF32(m->separator, state->sheetCorner), view.y1, scale, m);
        Prog__SheetCorner(view.x0 + sidebar - m->separator, sheetTop, state->sheetCorner, m);
    }
    // The sidebar's toggle stays at the window's top left corner, as Sonora's does, over the sidebar's title bar or the strip that takes its
    // place, rather than sliding with the sidebar; in the middle of the strip above its line.
    {
        f32 side = Prog__ToolbarButtonHeight(m), band = Prog__TitleStripHeight(m) - m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ Prog__SidebarPad(m), m->separator + floorf((band - side) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(side));
        UI_SetNextPrefHeight(UI_Pixels(side));
        UI_Parent(UI_AddBlock(UI_Flag_Floating)) Prog__SidebarToggle(state, side, m);
    }
    // A name being edited in the sidebar whose row is out of sight, folded away or with the sidebar gone, is dropped; one still sliding in is not.
    if (state->layoutSaving && state->nameFor && !state->nameShown && (sidebar >= full || state->sidebarHidden || state->uiHidden)) {
        Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, 0)->panel = 0;
    }
    state->nameShown = false;
    Prog__UsePanel(state, state->activePanel);
    // Under a moving pointer, the panel it is over takes the keyboard, as a click there would, and one the keyboard switched to keeps it
    // until the pointer moves. A panel's inspector counts as the panel; nothing switches while a press, a text box or a popup has the input.
    b32 moved = UI->mouse.x != state->focusMouse.x || UI->mouse.y != state->focusMouse.y;
    state->focusMouse = UI->mouse;
    if (!state->clickToFocus && moved && UI->mouseKnown && state->pointerPanel && !UI->activeKey && !state->tabDrag && !state->dragging && !state->renaming && !state->filtering &&
        !state->inspectorFiltering && !state->menuOpen && !state->paletteOpen && !state->typesOpen && !state->zoomShown && !state->confirmingDelete && !state->hotkeyKind) {
        u64 under = Prog__FocusOwner(state, state->pointerPanel);
        if (under != Prog__FocusOwner(state, state->panels[state->activePanel].id)) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, 0)->panel = under;
    }
    // The dragged tab's path and traits, for the window it may be dropped on to open.
    b32 outside = state->tabDrag && !UI__Contains(view, UI->mouse);
    String dragged = {0};
    u32 draggedFrom = outside ? Prog_PanelIndex(state, state->tabDrop.fromPanel) : UINT32_MAX;
    if (draggedFrom != UINT32_MAX) {
        Prog__UsePanel(state, draggedFrom);
        if (state->tabDrop.fromSlot < state->tabCount) {
            dragged = StrFormat(&state->frameArena, "%S\t%S", Prog_TabPath(state, state->tabDrop.fromSlot), Prog__TabTraits(state, state->tabDrop.fromSlot));
        }
        Prog__UsePanel(state, state->activePanel);
    }
    PlatformDragHover(outside, dragged);
    if (state->tabDrag) {
        if (!UI__Contains(view, UI->mouse)) state->tabDrop.kind = Prog_TabDrop_Window;
        state->tabDropOther = state->tabDrop.kind == Prog_TabDrop_Window && PlatformOtherWindowAtPointer(S(""));
        Prog__TabGhost(state, scale, m);
    }
    Prog__Notices(state, Prog__Transfers(state, sidebar, m), m);
    Prog__ContextMenu(state, m);
    Prog__MenuEditor(state, m);
    Prog__TypesPopup(state, m);
    Prog__FilesPopup(state, m);
    Prog__ZoomPopup(state, m);
    Prog__Palette(state, m);
    Prog__SchemesDropdown(state, m);
    Prog__MutedDropdown(state, m);
    Prog__BranchesDropdown(state, m);
    Prog__HotkeyQuestion(state, m);
    Prog__Tooltip(state, m);
    Prog__DeleteConfirmation(state, m);
    Prog__ColorPicker(state, m);
    Prog__LayoutSaveBox(state, m);
    Prog__PasswordBox(state, m);
    Prog__ServerDialog(state, m);
    Prog__LayoutQuestion(state, m);
    Prog__OpenedQuestion(state, m);
#if defined(DEBUG)
    Prog__IconSheet(state, m);
#endif
    Prog__WindowBorder(m);
    // A chip being rebound that went out of sight, with its menu or its palette row, stops.
    if (state->hotkeyKind && !state->hotkeyChipShown) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, 0);
    state->hotkeyChipShown = false;
    if (!state->fontPreviewsShown) Prog__ReleaseFontPreviews(state);
    state->fontPreviewsShown = false;
}

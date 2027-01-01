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

// Saves what was typed into the inspector's audio file's tag when `keep` says so and it changed, with what plays of the file stopped, as
// the file is written anew; a tag emptied is taken away.
function void Prog_EndTagEdit(Prog_State *state, b32 keep)
{
    u32 field = state->tagField;
    state->tagField = 0;
    String text = Prog_EditText(&state->tagEdit), before = Prog_EditText(&state->tagBefore);
    if (!keep || !field || StrIsEqual(text, before)) return;
    // The folder's name is a setting; one emptied, or the format's own, goes back to following the format.
    if (field == Prog_TagFieldFolder) {
        String own = Prog_AudioFolder(Prog__InspectorConvertFormat(state), (String){0}), name = Prog__TrimSpaces(text);
        b32 invalid = false;
        // Nor only dots, which name the folder itself or the one above.
        b32 dots = name.length != 0;
        for (u64 i = 0; i < name.length; ++i) invalid |= name.value[i] == '/' || name.value[i] == '\\' || name.value[i] == ':', dots &= name.value[i] == '.';
        invalid |= dots;
        if (invalid) {
            Prog_Notify(state, Prog_NoticeKind_Warning, S("audio.folder"), Tr("Not a folder's name"), Tr("A folder's name has no slashes or colons in it, and is not only dots."));
            return;
        }
        Prog__WriteSetting(state, S("audio.folder"), StrIsEqual(name, own) ? (String){0} : name);
        return;
    }
    u32 tag = field >= Prog_TagFieldBulk ? field - Prog_TagFieldBulk : field - 1;
    if (tag >= Prog_AudioTagCount) return;
    Scratch scratch = GetScratch();
    String path = StrCopy(scratch.arena, StrMake((const char *)state->tagPath, state->tagPathLength));
    // A shared tag goes into every one of the files.
    const String *paths = field >= Prog_TagFieldBulk ? state->bulk.paths : &path;
    u64 count = field >= Prog_TagFieldBulk ? state->bulk.count : 1;
    // A tab would end the line's value early, as the tags go to the job a "key\tvalue" line each.
    StrBuilder value = {0};
    for (u64 i = 0; i < text.length; ++i) StrBuildChar(scratch.arena, &value, text.value[i] == '\t' ? ' ' : text.value[i]);
    for (u64 i = 0; i < count; ++i) if (state->playerJob && state->playerHash == MapHashBytes(paths[i].value, paths[i].length)) Prog__StopPlayer(state);
    // An emptied value is written as nothing, which a tag can be, as it takes the tag away.
    String changes = StrFormat(scratch.arena, "%S\t%S", Prog_AudioTagKeys[tag], value.buffer);
    if (count) Prog__FileJobOp(state, Prog_JobKind_Transfer, paths, count, Prog_ParentPath(paths[0]), false, changes, Prog_TransferOp_AudioTags);
    ReleaseScratch(scratch);
}

// Makes the picture at `picture` the cover of the audio files `paths`, in place of any they have; those that take no cover keep their own.
function void Prog_SetCover(Prog_State *state, const String *paths, u64 count, String picture)
{
    const String pictures[] = { S("jpg"), S("jpeg"), S("png"), S("webp"), S("bmp"), S("gif"), S("tif"), S("tiff") };
    u64 holding = 0;
    for (u64 i = 0; i < count; ++i) holding += Prog_AudioHoldsCover(paths[i]) ? 1 : 0;
    if (!holding || !Prog__HasExtension(picture, pictures, CArrayCount(pictures))) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("cover.kind"), Tr("Not a cover"), Tr("Drop a picture on an MP3, FLAC or M4A file's cover."));
        return;
    }
    // The files, then the picture after them, as the job takes it.
    Scratch scratch = GetScratch();
    String *given = ArenaPushArray(scratch.arena, count + 1, String);
    for (u64 i = 0; i < count; ++i) {
        given[i] = StrCopy(scratch.arena, paths[i]);
        if (state->playerJob && state->playerHash == MapHashBytes(given[i].value, given[i].length)) Prog__StopPlayer(state);
    }
    given[count] = StrCopy(scratch.arena, picture);
    Prog__FileJobOp(state, Prog_JobKind_Transfer, given, count + 1, Prog_ParentPath(given[0]), false, (String){0}, Prog_TransferOp_AudioTags);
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

// A sidebar section title, which opens and closes the section; without an icon it shows the filled drive glyph.
// The box a sidebar name is edited in, in place of its text in a group's title or a folder's row, as the list's rename box looks: as wide
// as its text up to the room there, with the text where it was. A press anywhere else keeps the name, as Enter does.
function void Prog__SidebarNameBox(Prog_State *state, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 pad = floorf(m->gap * 0.5f), tall = m->line + pad, above = floorf((tall - m->line) * 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ -pad, 0, 0, 0 });
    UI_Block *cell = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SidebarNameCell")), 0);
    f32 room = cell->rect.x1 - cell->rect.x0 + pad, wide = R_TextWidth(m->font, Prog_EditText(&state->layoutName)) + 2 * pad + Prog__CaretWidth(m);
    UI_Key key = UI_KeyFromStr(0, S("SidebarNameBox"));
    UI_Parent(cell) {
        UI_SetNextPrefWidth(UI_Pixels(room > pad ? MinF32(wide, room) : wide));
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->focus });
        UI_Block *box = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        UI_Parent(box) Prog__EditContents(&state->layoutName, pad, above, true, m);
    }
    state->nameShown = true;
    // The sidebar scrolls to keep it in sight.
    UI_Block *sidebar = UI__Find(UI_KeyFromStr(0, S("Sidebar")));
    if (sidebar && cell->rect.y1 > cell->rect.y0) {
        f32 top = cell->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (cell->rect.y1 - cell->rect.y0);
        sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->gap - (sidebar->rect.y1 - sidebar->rect.y0)), top);
    }
    if (UI->lastPressTime != state->nameSince && UI->lastPressKey != key) {
        state->nameSince = UI->lastPressTime;
        Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, 0);
    }
}

// A slow second click's rename of `group`'s row `index`, which starts once the double-click time passes without another press.
function void Prog__AskSidebarRename(Prog_State *state, Prog_Group group, u64 index)
{
    if (state->noClickRename) return;
    state->sidebarRenameGroup = (u32)group + 1;
    state->sidebarRenameIndex = index;
    state->sidebarRenameAt = UI->nowMicroseconds + (UI->doubleClickMicroseconds ? UI->doubleClickMicroseconds : UINT64_C(500000));
    state->sidebarRenamePress = UI->lastPressTime;
}

function b32 Prog__SidebarKeyed(const Prog_State *state, u32 group, b32 title, String path);
function b32 Prog__SidebarStop(Prog_State *state, Prog_SidebarStop stop, UI_Block *row, const Prog_Metrics *m);

// A section's title, as Sonora's sidebar sets them: its name in small dim letters where the rows' icons start, a small control tall and a pad
// below what is over it, with the arrow that folds it at its right.
function void Prog__GroupTitle(Prog_State *state, Prog_Group group, String title, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Group/%S", title));
    b32 keyed = Prog__SidebarKeyed(state, (u32)group, true, (String){0});
    UI_Key connectKey = UI_KeyFromStr(0, S("GroupConnect"));
    b32 connects = group == Prog_Group_Storage && UI->hotKey == connectKey, hot = UI->hotKey == key || connects || state->groupDrag == (u32)group + 1 || keyed;
    f32 height = Prog__ToolbarButtonHeight(m);
    Prog__Spacer(UI_Flex(), UI_Pixels(floorf(8.0f * m->scale + 0.5f)));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ Prog__SidebarIndent(m), 0, floorf(4.0f * m->scale + 0.5f), 0 });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    // The keyboard's row is lit as the items' are.
    UI_SetNextColors((UI_Colors){ .background = keyed ? theme->selection : theme->alternateRow });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable | (hot ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    Prog__SidebarStop(state, (Prog_SidebarStop){ .group = (u32)group, .title = true, .node = UINT32_MAX }, row, m);
    if ((u32)group < Prog_SidebarGroupMax) state->groupTops[group] = row->rect.y0;
    // Dragged, it moves among the groups, before the one the line the sidebar draws is at; the click its release makes folds nothing.
    b32 moved = false;
    if (interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->sidebarFilter.length) state->groupDrag = (u32)group + 1;
    if (interaction.released && state->groupDrag == (u32)group + 1) {
        if (state->groupGap) Prog_QueueCommand(state, Prog_CommandKind_GroupMove, (u64)group, 0, interaction.clickOrder)->target = state->groupGap - 1;
        state->groupDrag = state->groupGap = 0;
        moved = true;
    }
    if (interaction.clicked && interaction.button == MouseButton_Left && !moved) Prog_QueueCommand(state, Prog_CommandKind_ToggleGroup, (u64)group, 0, interaction.clickOrder);
    // A right click opens the group's menu.
    if (interaction.pressed && interaction.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_GroupMenu, (u64)group, 0, interaction.pressOrder)->at = UI->mouse;
    UI_Parent(row) {
        R_Color color = hot ? theme->text : theme->textDim;
        if (state->layoutSaving && state->nameFor == 1 && (u32)group == Prog_Group_Count + state->nameGroup) {
            Prog__SidebarNameBox(state, height, m);
        } else {
            UI_SetNextFont(m->section);
            Prog__Label(title, UI_Flex(), height, 0, color, 0);
        }
        // Under the pointer the drives' title has a button that connects to a server.
        if (group == Prog_Group_Storage && hot) {
            // Lit as a circle, as a tab's close button is, an odd number of pixels wide, as the plus is, which so is in its middle.
            f32 ring = 2 * floorf(10.0f * m->scale) + 1;
            UI_SetNextPrefWidth(UI_Pixels(ring));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_SetNextChildrenPadding((UI_Padding){ 0, ceilf((height - ring) * 0.5f), 0, 0 });
            UI_Block *slot = UI_AddBlock(0);
            UI_Parent(slot) {
                UI_Interaction connect = Prog__TextButton(S("GroupConnect"), Icon_Plus, m->iconsSmall, UI_Pixels(ring), ring, 0, theme->textDim, theme->text, theme->iconDisabled, true, m);
                slot->last->props.cornerRadius = ring * 0.5f;
                if (connect.clicked) Prog_QueueCommand(state, Prog_CommandKind_ConnectToServer, 0, 0, connect.clickOrder);
                Prog__NoteTooltip(state, Prog_CommandKind_ConnectToServer, (String){0});
            }
        }
        UI_SetNextFont(m->iconsSmall);
        Prog__Label(Prog__FoldGlyph(key, Prog_GroupShown(state, group)), UI_Pixels(height), height, 0, color, 0.5f);
    }
}

// Whether the sidebar's tree shows its folder `folder`, as the panel would: a hidden or system one only with those files shown, or holding the folder shown, so that the way down to it shows whole.
function b32 Prog__TreeShows(const Prog_State *state, const Prog_TreeNode *folder)
{
    return ((!folder->hidden || state->showHidden) && (!folder->system || state->showSystem)) || Prog__UnderRoot(state->directory.path, folder->path);
}

// Whether the tree's folder `node` has a subfolder to show, once listed.
function b32 Prog__TreeHasRows(const Prog_State *state, u32 node)
{
    const Prog_TreeNode *folder = &state->treeNodes.v[node];
    for (u32 i = 0; i < folder->childCount; ++i) if (Prog__TreeShows(state, &state->treeNodes.v[folder->children[i]])) return true;
    return false;
}

// How many rows are under the tree's folder `node` while it is unfolded, counted without blocks for those out of sight, once a frame.
function u32 Prog__TreeRows(Prog_State *state, u32 node)
{
    Prog_TreeNode *folder = &state->treeNodes.v[node];
    if (folder->rowsFrame == UI->frameIndex + 1) return folder->rows;
    u32 result = 0;
    for (u32 i = 0; i < folder->childCount; ++i) {
        u32 child = folder->children[i];
        if (!Prog__TreeShows(state, &state->treeNodes.v[child])) continue;
        result += 1 + (state->treeNodes.v[child].open ? Prog__TreeRows(state, child) : 0);
    }
    folder = &state->treeNodes.v[node];
    folder->rows = result;
    folder->rowsFrame = UI->frameIndex + 1;
    return result;
}

// The key of the box of the rows under the tree's folder `node` at `depth`, by its path, which a copy of the tree down to what it shows keeps.
function UI_Key Prog__TreeBodyKey(Prog_State *state, u32 node, u32 depth)
{
    return UI_KeyFromStr(0, StrFormat(&state->frameArena, "TreeBody/%u/%S", depth, state->treeNodes.v[node].path));
}

// How tall the rows under the tree's folder `node` at `depth` stand: their box's height while it eases, the last layout's, and all of them while it is unfolded otherwise.
function f32 Prog__TreeBodyHeight(Prog_State *state, u32 node, u32 depth, f32 row)
{
    const Prog_TreeNode *folder = &state->treeNodes.v[node];
    if (!folder->open && !folder->easing) return 0;
    UI_Block *body = folder->easing ? UI__Find(Prog__TreeBodyKey(state, node, depth)) : NULL;
    if (body) return body->rect.y1 - body->rect.y0;
    return folder->easing ? 0 : (f32)Prog__TreeRows(state, node) * row;
}

// Whether the keyboard is on the sidebar's row of `group`, its title or its item of the folder `path`.
function b32 Prog__SidebarKeyed(const Prog_State *state, u32 group, b32 title, String path)
{
    return state->sidebarKeys && group == state->sidebarAtGroup && title == state->sidebarAtTitle && (title || StrIsEqual(path, state->sidebarAtPath));
}

// Notes a row of the sidebar the keyboard can go to, and brings it into sight once when the keyboard is on it.
function b32 Prog__SidebarStop(Prog_State *state, Prog_SidebarStop stop, UI_Block *row, const Prog_Metrics *m)
{
    if (state->sidebarStopCount == state->sidebarStopRoom) {
        u32 room = Max(state->sidebarStopRoom * 2, 64u);
        Prog_SidebarStop *grown = ArenaPushArrayNoZero(&state->sidebarStopArena, room, Prog_SidebarStop);
        if (state->sidebarStopCount) MemCopy(grown, state->sidebarStops, state->sidebarStopCount * sizeof(Prog_SidebarStop));
        state->sidebarStops = grown;
        state->sidebarStopRoom = room;
    }
    stop.path = StrCopy(&state->sidebarStopArena, stop.path);
    stop.rect = row->rect;
    state->sidebarStops[state->sidebarStopCount++] = stop;
    // A press on a row while the keyboard is in the sidebar moves the keyboard there.
    if (state->sidebarKeys && UI_InteractionFromBlock(row).pressed) Prog__SidebarHold(state, state->sidebarStopCount - 1);
    b32 result = Prog__SidebarKeyed(state, stop.group, stop.title, stop.path);
    // The row the keyboard went to as it came into the sidebar flashes, as a copied item does.
    // Over the whole row, as its light is, rather than inside its padding, from the row's last layout; a row new this frame has none yet.
    UI_Padding pad = row->props.childrenPadding;
    if (result && row->rect.x1 > row->rect.x0) UI_Parent(row) Prog__CopyFlash(state->sidebarKeysTime, Prog_CurrentTheme()->text, 0.25f, (UI_Vec2){ -pad.left, -pad.top }, UI_Pixels(row->rect.x1 - row->rect.x0), UI_Pixels(row->rect.y1 - row->rect.y0), m->radius);
    if (result && state->sidebarReveal && row->rect.y1 > row->rect.y0) {
        UI_Block *sidebar = UI__Find(UI_KeyFromStr(0, S("Sidebar")));
        if (sidebar) {
            f32 top = row->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (row->rect.y1 - row->rect.y0);
            sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->row - (sidebar->rect.y1 - sidebar->rect.y0)), MaxF32(0, top - m->row));
        }
        state->sidebarReveal = false;
    }
    return result;
}

// How the connection to a server is, at the right end of its row: a green dot once connected, an amber one when it was lost, a ring while it is
// not connected, and a spinner while it is being connected to.
function void Prog__ServerDot(Prog_State *state, const Prog_Server *server, P_ServerState connection, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 asking = state->serverAsk && state->serverAsk != Prog_ServerAsk_Edit && StrIsEqual(state->serverAsked, server->root);
    const Prog_Icon *spinner = connection == P_ServerState_Connecting || asking ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
    f32 slot = floorf(m->line * 1.3f), dot = floorf(5.6f * m->scale + 0.5f), size = spinner ? floorf(11.2f * m->scale + 0.5f) : dot;
    UI_SetNextPrefWidth(UI_Pixels(slot));
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_SetNextPrefWidth(UI_Pixels(size));
        UI_SetNextPrefHeight(UI_Pixels(size));
        if (spinner) {
            UI_KeepAnimating();
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(spinner->texture, spinner->uv, (UI_Vec2){ size, size }, theme->icon);
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            b32 off = connection == P_ServerState_Off;
            R_Color color = off ? theme->textDim : Prog__GitInk(connection == P_ServerState_Lost ? Prog_GitMark_Modified : Prog_GitMark_Untracked);
            UI_SetNextCornerRadius(size * 0.5f);
            UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * m->scale + 0.5f)));
            UI_SetNextColors((UI_Colors){ .background = color, .border = color });
            UI_AddBlock(off ? UI_Flag_DrawBorder : UI_Flag_DrawBackground);
        }
    }
}

// The room between two of the sidebar's rows, which its rows' slots are taller by.
function f32 Prog__SidebarRowGap(const Prog_Metrics *m) { return floorf(3.0f * m->scale + 0.5f); }

function void Prog__SidebarRow(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // A tree's row is known by its depth and its folder, rather than its node, which a copy of the tree down to what it shows numbers anew.
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Place/%u/%" PRIu64 "/%S", group, group == Prog_Group_Tree ? index >> 32 : index, path));
    UI_Key removeKey = UI_KeyFromStr(key, S("Remove")), arrowKey = UI_KeyFromStr(key, S("TreeArrow"));
    // A server's row stands after the drives' and the shares', and is known by the server, whose path changes as it is connected to.
    u64 beforeServers = state->drives.header.count + state->shares.header.count;
    const Prog_Server *server = group == Prog_Group_Storage && index >= beforeServers ? Prog_SavedServer(state, index - beforeServers) : NULL;
    if (server) key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Server/%S", server->root));
    // The sidebar's tree unfolds the drives and the shares, and its own folders, by an arrow before the icon, its rows a step in at each depth.
    u32 node = UINT32_MAX, depth = 0;
    if (group == Prog_Group_Tree) node = (u32)index, depth = (u32)(index >> 32);
    else if (state->sidebarTree && group == Prog_Group_Storage && !server && Prog_TreeFolder(path)) node = Prog_TreeNodeOf(state, path, true);
    f32 arrow = node != UINT32_MAX ? floorf(16.0f * m->scale + 0.5f) : 0, indent = (f32)depth * floorf(12.8f * m->scale + 0.5f);
    // Not lit under a drag, which would hide the line where it goes; a place dragged stays lit.
    b32 keyed = Prog__SidebarKeyed(state, (u32)group, false, path);
    b32 hot = ((UI->hotKey == key || UI->hotKey == removeKey || UI->hotKey == arrowKey) && !P_DropPending() &&
               (!state->sidebarDrag || (state->sidebarDragGroup == (u32)group + 1 && state->sidebarDrag == index + 1))) || keyed;
    b32 own = (u32)group >= Prog_Group_Count && group != Prog_Group_Tree;
    // Lit while it is shown, or while its menu is open; not under a drag, where only the folder a drop would go into is lit.
    b32 current = !P_DropPending() && (StrIsEqual(path, state->directory.path) || (state->menuOpen && StrIsEqual(path, state->menuTarget)));
    // A server's is lit in all of its folders, as nothing under it in the sidebar shows them.
    P_ServerState connection = server ? Prog_ServerStateOf(state, server) : P_ServerState_Off;
    const P_Place *mounted = server ? Prog_ServerMount(state, server) : NULL;
    b32 onServer = server && (mounted ? Prog__IsUnder(state->directory.path, mounted->path) : P_IsServerPath(state->directory.path) && StrIsEqual(Prog_ServerRoot(state->directory.path), server->root));
    current |= onServer && !P_DropPending();
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    // The bookmarks on either side of where a drag would put its folder move apart, easing, to open a gap there; the row keeps its place.
    f32 shift = 0;
    if (group == Prog_Group_Bookmarks) {
        UI_Key shiftKey = UI_KeyFromStr(key, S("Shift"));
        f32 apart = floorf(6.4f * m->scale + 0.5f);
        f32 target = !state->bookmarkGap ? 0 : index + 1 == state->bookmarkGap ? apart : index + 2 == state->bookmarkGap ? -apart : 0;
        if (target != 0 || UI_Kept(shiftKey) != 0) shift = floorf(UI_Animate(shiftKey, target, 0) + 0.5f);
    }
    UI_SetNextChildrenPadding((UI_Padding){ MaxF32(0, Prog__SidebarIndent(m) - arrow) + indent, shift, floorf(m->gap * 0.5f), -shift });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    // While the keyboard is in the sidebar, the row it is on is lit fully and the folder shown dimly, as the list lights its focus and its selection.
    R_Color fill = theme->selection;
    if (state->sidebarKeys && !hot) fill.a *= theme->hoverAmount.r;
    UI_SetNextColors((UI_Colors){ .background = fill });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_MiddleMouseClickable | UI_Flag_RightMouseClickable | (hot || current ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    Prog__SidebarStop(state, (Prog_SidebarStop){ .group = (u32)group, .index = index, .node = node, .depth = 1 + depth, .path = path }, row, m);
    // The folder the tree unfolded down to scrolls into sight once it is laid out.
    if (state->treeReveal && group == Prog_Group_Tree && Prog__PathsEqual(path, state->directory.path) && row->rect.y1 > row->rect.y0) {
        UI_Block *sidebar = UI__Find(UI_KeyFromStr(0, S("Sidebar")));
        if (sidebar) {
            f32 top = row->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (row->rect.y1 - row->rect.y0);
            sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->row - (sidebar->rect.y1 - sidebar->rect.y0)), MaxF32(0, top - m->row));
        }
        state->treeReveal = false;
    }
    if (UI->hotKey == key && path.length && !server) state->hoverMenuPath = path;
    // Under a drag the middle of a row takes it into its folder, lit; a bookmark's edges put it between the bookmarks instead. A server takes
    // it once its folder is known.
    if (P_DropPending() && path.length && (!server || (connection == P_ServerState_On && server->home.length)) && !StrIsEqual(path, Prog_ThisPC) && UI__Contains(row->rect, UI->mouse)) {
        f32 edge = group == Prog_Group_Bookmarks || own ? (row->rect.y1 - row->rect.y0) * 0.25f : 0;
        if (UI->mouse.y >= row->rect.y0 + edge && UI->mouse.y < row->rect.y1 - edge) {
            state->dropPlace = StrCopy(&state->dropPlaceArena, path);
            row->flags |= UI_Flag_DrawBackground;
        }
    }
    // A bookmark dragged away is dragged as its folder, which the bookmarks' edges take to move it among them.
    if (group == Prog_Group_Bookmarks && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->dragging && !state->dragRequested) {
        state->dragPlace = StrCopy(&state->dropPlaceArena, path);
        state->dragRequested = true;
    }
    if (interaction.pressed && interaction.button == MouseButton_Right) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarMenu, (u64)group, 0, interaction.pressOrder);
        command->target = index;
    }
    // A place, or a folder in a group of the user's, dragged moves among its group's, before the one the line the list draws is at; the click
    // its release makes opens nothing.
    b32 moved = false, draggable = group == Prog_Group_Places || own;
    if (draggable && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left) {
        state->sidebarDrag = index + 1;
        state->sidebarDragGroup = (u32)group + 1;
    }
    if (draggable && interaction.released && state->sidebarDrag == index + 1 && state->sidebarDragGroup == (u32)group + 1) {
        if (state->sidebarGap && group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceMove, index, 0, interaction.clickOrder)->target = state->sidebarGap - 1;
        if (state->sidebarGap && group != Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_GroupItemMove, (u64)group, 0, interaction.clickOrder)->target = index | ((state->sidebarGap - 1) << 32);
        state->sidebarDrag = state->sidebarGap = 0;
        state->sidebarDragGroup = 0;
        moved = true;
    }
    // Ctrl opens it in a new tab, as the middle button does.
    b32 inTab = interaction.button == MouseButton_Middle || (interaction.button == MouseButton_Left && (UI->mods & KeyMod_Control));
    if (interaction.clicked && interaction.button == MouseButton_Left && !inTab && !moved) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarOpen, (u64)group, 0, interaction.clickOrder);
        command->target = index;
        // One on the folder shown that is no double click's renames it, once the double-click time shows it is none, as in Explorer.
        if (interaction.pressCount == 1 && StrIsEqual(path, state->directory.path) && Prog__SidebarRenamable(group, path) && !Prog__PinnedRow(state, group, index)) Prog__AskSidebarRename(state, group, index);
    }
    if (UI->hotKey == key && !UI->activeKey && path.length && !StrIsEqual(path, Prog_ThisPC)) {
        state->tooltipKey = key;
        state->tooltipRect = row->rect;
        state->tooltipPath = path;
    }
    if (interaction.clicked && inTab) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarOpenInTab, (u64)group, 0, interaction.clickOrder);
        command->target = index;
    }
    UI_Parent(row) {
        // A folder listed without subfolders it would show has no arrow, nor has the bin, which opens as a list of its own.
        if (node != UINT32_MAX && ((state->treeNodes.v[node].listed && !Prog__TreeHasRows(state, node)) || P_IsTrashFolder(path))) {
            Prog__Spacer(UI_Pixels(arrow), UI_Pixels(m->row));
        } else if (node != UINT32_MAX) {
            UI_SetNextPrefWidth(UI_Pixels(arrow));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->iconsSmall);
            UI_SetNextColors((UI_Colors){ .text = UI->hotKey == arrowKey ? theme->text : theme->icon });
            UI_SetNextText(Prog__FoldGlyph(arrowKey, state->treeNodes.v[node].open));
            UI_Interaction unfold = UI_InteractionFromBlock(UI_AddBlockFromKey(arrowKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
            if (unfold.clicked) Prog_QueueCommand(state, Prog_CommandKind_SidebarTreeToggle, node, 0, unfold.clickOrder);
        }
        f32 slot = (f32)state->iconSize + Prog__SidebarIconGap(m);
        // A drive spinning up a disc shows a spinner until it answers.
        const Prog_Icon *spinner = drive && drive->busy ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
        if (spinner) UI_KeepAnimating();
        // The last run's device is not known to the shell yet, whose icon it gets once it is.
        b32 remembered = drive && drive->device && state->devicesRemembered;
        const Prog_Icon *icon = spinner ? spinner : remembered || server ? NULL : drive ? Prog_PathIcon(state, path, P_FileKind_Drive) : Prog_FolderIcon(state, path);
        if (remembered) {
            Prog__Spacer(UI_Pixels(slot), UI_Pixels(m->row));
        } else if (icon) {
            UI_SetNextPrefWidth(UI_Pixels(slot));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, spinner ? theme->icon : (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            Prog__Icon(server ? Icon_Server : drive ? Icon_HardDrive : StrIsEqual(path, Prog_ThisPC) ? Icon_Monitor : Icon_FolderFilled, slot, m->row, faded ? theme->iconDisabled : theme->icon, 0, m);
        }
        // Names are dim, as Sonora's sidebar has them, under the pointer too, and in the text's color only for the folder shown; one whose
        // folder is gone, or a recent the list fades, is dimmer still. What the sidebar's filter found is in the match color.
        b32 here = StrIsEqual(path, state->directory.path) || onServer;
        R_Color color = here ? theme->text : theme->textDim;
        if (faded && !here) color.a *= 0.6f;
        u8 *marks = state->sidebarFilter.length ? ArenaPushArray(&state->frameArena, name.length + 1, u8) : NULL;
        if (marks && !Prog_FilterMatchEither(name, Prog_EditText(&state->sidebarFilter), marks)) marks = NULL;
        if (drive && drive->totalBytes) {
            // The name sits a little high to leave room for the bar under it.
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_Block *stack = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(stack) {
                f32 bar = MaxF32(2.0f, floorf(4.0f * m->scale + 0.5f));
                f32 width = floorf(76.8f * m->scale);
                f32 used = floorf(width * (f32)(drive->totalBytes - Min(drive->freeBytes, drive->totalBytes)) / (f32)drive->totalBytes);
                f32 top = floorf((m->row - m->line - bar * 2) * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top });
                UI_SetNextPrefWidth(UI_Percent(1));
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_Block *named = UI_AddBlock(UI_Flag_Floating);
                UI_Parent(named) Prog__MarkedText(name, marks, m->font, m->line, color);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top + m->line + bar });
                UI_SetNextPrefWidth(UI_Pixels(width));
                UI_SetNextPrefHeight(UI_Pixels(bar));
        UI_SetNextColors((UI_Colors){ .background = theme->track });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top + m->line + bar });
                UI_SetNextPrefWidth(UI_Pixels(used));
                UI_SetNextPrefHeight(UI_Pixels(bar));
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        } else if (state->layoutSaving && state->nameFor == 2 && state->nameGroup == (u32)group && state->nameIndex == index) {
            Prog__SidebarNameBox(state, m->row, m);
        } else {
            // A server's address can be long, and ends in dots before its own dot.
            if (server && !marks && row->rect.x1 > row->rect.x0) {
                f32 taken = Prog__SidebarIndent(m) + slot + floorf(m->line * 1.3f) + floorf(m->gap * 0.5f);
                name = Prog__Ellipsize(&state->frameArena, m->font, name, row->rect.x1 - row->rect.x0 - taken);
            }
            Prog__MarkedText(name, marks, m->font, m->row, color);
        }
        if (server) Prog__ServerDot(state, server, connection, m);
        // A bookmark's x removes it, as a folder's in a group of the user's does; a place's eye hides it, or shows it again while hidden ones show.
        if ((group == Prog_Group_Bookmarks || group == Prog_Group_Places || own) && hot && !state->sidebarDrag && !Prog__PinnedRow(state, group, index)) {
            b32 removeHot = UI->hotKey == removeKey;
            f32 size = floorf(m->line * 1.3f);
            UI_SetNextPrefWidth(UI_Pixels(size));
            UI_SetNextPrefHeight(UI_Pixels(size));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextFont(m->icons);
            UI_SetNextColors((UI_Colors){ .background = theme->hover, .text = removeHot ? theme->text : theme->icon });
            // An x, as everything that removes or deletes something from a list has.
            UI_SetNextText(group != Prog_Group_Places ? Icon_X : faded ? Icon_Eye : Icon_EyeOff);
            UI_Block *remove = UI_AddBlockFromKey(removeKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (removeHot ? UI_Flag_DrawBackground : 0));
            UI_Interaction removing = UI_InteractionFromBlock(remove);
            if (removing.clicked && group == Prog_Group_Bookmarks) Prog_QueueCommand(state, Prog_CommandKind_RemoveBookmark, index, 0, removing.clickOrder);
            if (removing.clicked && group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceHiddenToggle, index, 0, removing.clickOrder);
            if (removing.clicked && own) Prog_QueueCommand(state, Prog_CommandKind_GroupItemRemove, (u64)group, 0, removing.clickOrder)->target = index;
        }
    }
}

// A row of the sidebar's in its slot, `m->row` tall: the row a control tall, as Sonora's are, and lit that tall, the rest of the slot the
// room apart from the next.
function void Prog__SidebarItem(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m)
{
    f32 apart = Prog__SidebarRowGap(m), above = floorf(apart * 0.5f);
    Prog_Metrics own = *m;
    own.row = m->row - apart;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, above, 0, apart - above });
    UI_Parent(UI_AddBlock(0)) Prog__SidebarRow(state, group, index, name, path, drive, faded, &own);
}

// The folders under the tree's folder `node`, a step in at `depth`, while it is unfolded, easing open and shut as a group does, none while the sidebar's filter finds items by name.
// Only the rows in sight get blocks, those above and below a space of their height.
function void Prog__SidebarTree(Prog_State *state, u32 node, u32 depth, const Prog_Metrics *m)
{
    if (node >= state->treeNodes.header.count || state->sidebarFilter.length || depth >= 64) return;
    b32 open = state->treeNodes.v[node].open;
    UI_Key key = Prog__TreeBodyKey(state, node, depth);
    UI_Block *last = UI__Find(key);
    // Its rows as the last layout had them, folders inside easing open or shut included; the first time, as they will be.
    f32 full = last ? last->contentSize.y : (f32)Prog__TreeRows(state, node) * m->row;
    f32 shown = UI_Animate(UI_KeyFromStr(key, S("Shown")), open ? 1.0f : 0.0f, open ? 1.0f : 0.0f);
    if (shown == (open ? 1.0f : 0.0f)) state->treeNodes.v[node].easing = false;
    if (!open && shown <= 0) return;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(shown >= 1 ? UI_Fill() : UI_Pixels(floorf(full * shown + 0.5f)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *body = UI_AddBlockFromKey(key, UI_Flag_Clip);
    // Where the rows are on the screen, from the last layout; a new body starts at the sidebar's top.
    UI_Block *sidebar = UI__Find(UI_KeyFromStr(0, S("Sidebar")));
    f32 top = sidebar ? sidebar->rect.y0 : 0, bottom = sidebar ? sidebar->rect.y1 : 1e9f, y = last ? last->rect.y0 : top, skipped = 0;
    UI_Parent(body) {
        for (u32 i = 0; i < state->treeNodes.v[node].childCount; ++i) {
            u32 child = state->treeNodes.v[node].children[i];
            const Prog_TreeNode *folder = &state->treeNodes.v[child];
            if (!Prog__TreeShows(state, folder)) continue;
            f32 height = m->row + Prog__TreeBodyHeight(state, child, depth + 1, m->row);
            // The way down to the folder shown is built out of sight too, while it is to scroll into sight.
            // With the keyboard in the sidebar every row is built, for the arrows to go through.
            if ((y + height <= top || y >= bottom) && !(state->treeReveal && Prog__UnderRoot(state->directory.path, folder->path)) && !state->sidebarKeys) {
                skipped += height;
                y += height;
                continue;
            }
            if (skipped > 0) Prog__Spacer(UI_Flex(), UI_Pixels(skipped));
            skipped = 0;
            Prog__SidebarItem(state, Prog_Group_Tree, child | ((u64)(depth + 1) << 32), Prog_EntryLeaf(folder->path), folder->path, NULL, folder->hidden, m);
            Prog__SidebarTree(state, child, depth + 1, m);
            y += height;
        }
        if (skipped > 0) Prog__Spacer(UI_Flex(), UI_Pixels(skipped));
    }
}

// The box for a group's items, which eases open and shut over its whole height, that of its items in the last frame; null while it is shut,
// when the items need no blocks.
function UI_Block *Prog__GroupBody(Prog_State *state, Prog_Group group, const Prog_Metrics *m)
{
    // A filter shows what it finds in every group, unless folded while it does.
    b32 open = Prog_GroupShown(state, group);
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GroupBody/%u", (u32)group));
    UI_Block *last = UI__Find(key);
    f32 full = last ? last->contentSize.y : 0;
    UI_Key shownKey = UI_KeyFromStr(key, S("Shown"));
    // Opened by a click, rather than open as the sidebar first shows, its items cascade in as it grows.
    b32 opening = open && UI_KeptOr(shownKey, 1) < 1;
    // Grown at a steady pace, eased out, quicker than the usual approach.
    f32 steady = UI_Steady(shownKey, open ? 1.0f : 0.0f, 0.08f), shown = 1 - (1 - steady) * (1 - steady) * (1 - steady);
    if (!open && shown <= 0) return NULL;
    // Its keys are kept only while it runs, so that it ends for good and frees them.
    UI_Key cascadeKey = UI_KeyFromStr(key, S("Cascade")), sinceKey = UI_KeyFromStr(key, S("Since"));
    if (open && (UI_Kept(cascadeKey) > 0 || (opening && UI->animate))) {
        u32 rows = 0;
        for (UI_Block *row = last ? last->first : NULL; row; row = row->next) ++rows;
        f32 seconds = (f32)(UI->nowMicroseconds - Min(UI->nowMicroseconds, UI_SinceStart(sinceKey))) / 1e6f + 1e-6f;
        if (seconds < UI_CascadeSeconds(rows)) {
            UI_Animate(cascadeKey, 1, 1);
            UI_TimeSince(sinceKey);
            UI_SetNextCascade(seconds);
            UI_KeepAnimating();
        }
    }
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(shown >= 1 ? UI_Fill() : UI_Pixels(floorf(full * shown + 0.5f)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    return UI_AddBlockFromKey(key, UI_Flag_Clip);
}

// Whether the Quick Access filter leaves the sidebar the item named `name`.
function b32 Prog__SidebarFinds(const Prog_State *state, String name)
{
    return !state->sidebarFilter.length || Prog_FilterMatchEither(name, Prog_EditText(&state->sidebarFilter), NULL);
}

// The Quick Access filter's box over the sections: a press starts filtering, and while it holds text a button clears it.
function void Prog__SidebarFilterBox(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 strip = Prog__StripHeight(m);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(strip));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *filter = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SidebarFilter")), UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(filter);
    if (press.pressed && !state->sidebarFiltering) Prog_QueueCommand(state, Prog_CommandKind_StartQuickAccessFilter, 0, 0, press.pressOrder);
    state->sidebarFilterRect = filter->rect;
    UI_Parent(filter) {
        // The glass and the text line up with the groups' icons and titles under them.
        Prog__Spacer(UI_Pixels(floorf(8.0f * m->scale + 0.5f)), UI_Pixels(strip));
        Prog__SearchIcon(floorf(m->line * 1.5f) - floorf(2.4f * m->scale + 0.5f), strip, theme->textDim, 0, 0, m);
        f32 pad = 0;
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(strip));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            f32 top = floorf((strip - m->line) * 0.5f);
            if (!state->sidebarFilter.length) {
                UI_SetNextFloatingOffset((UI_Vec2){ pad, top });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Filter..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            if (state->sidebarFilter.length || state->sidebarFiltering) Prog__EditContents(&state->sidebarFilter, pad, top, state->sidebarFiltering, m);
        }
        if (state->sidebarFilter.length) {
            UI_Interaction clear = Prog__TextButton(S("SidebarFilterClear"), Icon_X, m->icons, UI_Pixels(floorf(24.0f * m->scale + 0.5f)), strip, 0, theme->textDim, theme->text,
                                                    theme->iconDisabled, true, m);
            if (clear.clicked) Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, clear.clickOrder);
        }
        // A line across the whole sidebar under the box, level with the toolbar's.
        f32 side = Prog__SidebarPad(m);
        UI_SetNextFloatingOffset((UI_Vec2){ -side, strip - m->separator });
        UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
        UI_SetNextPrefHeight(UI_Pixels(m->separator));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// Quick Access: recently shown folders, bookmarks, drives and the user's folders, each under a title that opens and closes it. A filter leaves
// each section the items whose names it finds, and the sections without any out.
function void Prog__Sidebar(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Its rows a control tall and a few pixels apart, as Sonora's are: each row's slot takes the room between them too.
    Prog_Metrics own = *m;
    own.row = m->row + Prog__SidebarRowGap(m);
    m = &own;
    state->placesWanted = true;
    UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ Prog__SidebarPad(m), 0, Prog__SidebarPad(m), m->gap });
    // The chrome's color, which the title bar over it has too.
    UI_SetNextColors((UI_Colors){ .background = theme->caption });
    UI_SetNextEdgeFade(floorf(m->row * 0.75f));
    UI_Block *sidebar =UI_AddBlockFromKey(UI_KeyFromStr(0, S("Sidebar")), UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_RightMouseClickable);
    // The row the keyboard is on settles on one the last build laid out, before this build lays them out again.
    u32 settled = state->sidebarKeys ? Prog__SidebarAt(state) : UINT32_MAX;
    if (settled != UINT32_MAX) Prog__SidebarHold(state, settled);
    ArenaClear(&state->sidebarStopArena);
    if (!state->sidebarFilter.length) state->groupsFilterFolded = 0;
    state->sidebarStops = NULL;
    state->sidebarStopCount = state->sidebarStopRoom = 0;
    state->sidebarRect = sidebar->rect;
    // The rename a slow click asked for starts once the double-click time passed without another press.
    if (state->sidebarRenameAt && UI->lastPressTime != state->sidebarRenamePress) {
        state->sidebarRenameAt = 0;
    } else if (state->sidebarRenameAt && UI->nowMicroseconds >= state->sidebarRenameAt) {
        Prog_QueueCommand(state, Prog_CommandKind_SidebarRename, state->sidebarRenameGroup - 1, 0, 0)->target = state->sidebarRenameIndex;
        state->sidebarRenameAt = 0;
    } else if (state->sidebarRenameAt) {
        Prog_WakeAt(state, state->sidebarRenameAt);
    }
    // A right click on its empty space, where no group or place takes it, opens the sidebar's own menu.
    UI_Interaction background = UI_InteractionFromBlock(sidebar);
    if (background.pressed && background.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_SidebarBackgroundMenu, 0, 0, background.pressOrder)->at = UI->mouse;
    // The folder the tree unfolded to scrolls into sight only while Storage is open and nothing is filtered, rather than whenever that is next so.
    if (state->treeReveal && (!Prog_GroupOpen(state, Prog_Group_Storage) || state->sidebarFilter.length)) state->treeReveal = false;
    UI_Parent(sidebar) {
        if (state->showSidebarFilter || state->sidebarFiltering || state->sidebarFilter.length) Prog__SidebarFilterBox(state, m);
        // The groups, in the order they were put in.
        // A group's title dragged opens a gap, easing, where it would go, as the bookmarks do for a folder dragged among them.
        f32 groupApart = floorf(12.8f * m->scale + 0.5f), groupGaps[Prog_SidebarGroupMax + 1] = {0};
        for (u32 n = 0; n <= Prog_SidebarGroupCount(state) && n <= Prog_SidebarGroupMax; ++n) {
            UI_Key gapKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GroupGap/%u", n));
            f32 target = state->groupDrag && state->groupGap == n + 1 ? groupApart : 0;
            if (target != 0 || UI_Kept(gapKey) != 0) groupGaps[n] = floorf(UI_Animate(gapKey, target, 0) + 0.5f);
        }
        for (u32 n = 0; n <= Prog_SidebarGroupCount(state); ++n) {
            if (groupGaps[n] > 0) Prog__Spacer(UI_Flex(), UI_Pixels(groupGaps[n]));
            if (n == Prog_SidebarGroupCount(state)) break;
            u32 id = Prog_SidebarGroupAt(state, n);
            switch (id) {
                case Prog_Group_Recents: {
                    u64 indices[Prog_ShownRecentCount];
                    u32 shown = 0, listed = Prog_ShownRecents(state, indices);
                    for (u32 n = 0; n < listed; ++n) if (Prog__SidebarFinds(state, Prog_PathName(state, state->recents.v[indices[n]]))) indices[shown++] = indices[n];
                    if (shown || !state->sidebarFilter.length) Prog__GroupTitle(state, Prog_Group_Recents, Tr("Recents"), m);
                    UI_Block *body = shown || !state->sidebarFilter.length ? Prog__GroupBody(state, Prog_Group_Recents, m) : NULL;
                    if (body) UI_Parent(body) {
                        // Each row eases to its place by its folder, so that one opened again travels up over the others while they move down to make
                        // room for it; a folder new to the list starts in its place.
                        f32 slid[Prog_ShownRecentCount], placed[Prog_ShownRecentCount];
                        for (u32 n = 0; n < shown; ++n) {
                            placed[n] = (f32)n * m->row;
                            slid[n] = UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "RecentY/%S", state->recents.v[indices[n]])), placed[n], placed[n]);
                        }
                        Prog__Spacer(UI_Flex(), UI_Pixels((f32)shown * m->row));
                        // Open with none yet, it says so rather than showing nothing.
                        if (!shown) {
                            UI_Block *empty = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                            UI_Parent(empty) {
                                // In line with the folders' names, past where their icons are.
                                f32 indent = Prog__SidebarIndent(m) + (f32)state->iconSize + Prog__SidebarIconGap(m);
                                Prog__Spacer(UI_Pixels(indent), UI_Pixels(m->row));
                                Prog__Label(Tr("No recent folders yet"), UI_Flex(), m->row, 0, Prog_CurrentTheme()->textDim, 0);
                            }
                        }
                        for (u32 pass = 0; pass < 2; ++pass) {
                            for (u32 n = 0; n < shown; ++n) {
                                // Those rising are drawn last, over the rows they pass.
                                if ((slid[n] > placed[n] + 0.5f) != (pass == 1)) continue;
                                u64 i = indices[n];
                                String path = state->recents.v[i];
                                Prog__SidebarItem(state, Prog_Group_Recents, i, Prog_PathName(state, path), path, NULL, Prog_RecentFaded(state, i), m);
                                UI_Block *row = body->last;
                                row->flags |= UI_Flag_Floating;
                                // Rounded rather than floored, or a row easing sits a pixel short through the tail of the ease and then jumps.
                                row->props.floatingOffset = (UI_Vec2){ 0, floorf(slid[n] + 0.5f) };
                            }
                        }
                        // The keyboard goes down them in their order, not the order they were drawn in.
                        Prog_SidebarStop *stops = state->sidebarStopCount >= shown ? state->sidebarStops + state->sidebarStopCount - shown : NULL;
                        for (u32 n = 0; stops && n < shown; ++n) {
                            for (u32 k = n; k < shown; ++k) {
                                if (stops[k].index != indices[n]) continue;
                                Prog_SidebarStop swap = stops[n];
                                stops[n] = stops[k];
                                stops[k] = swap;
                                break;
                            }
                        }
                    }
                } break;
                case Prog_Group_Bookmarks: {
                    u64 count = state->bookmarks.header.count, found = 0, pinnedCount = 0;
                    for (u64 i = 0; i < count; ++i) found += Prog__SidebarFinds(state, Prog_PathName(state, state->bookmarks.v[i])) ? 1 : 0;
                    // Explorer's pinned folders follow the bookmarks' own, while the option shows them.
                    for (const P_Place *pinned; (pinned = Prog__PinnedBookmark(state, count + pinnedCount)); ++pinnedCount) found += Prog__SidebarFinds(state, pinned->name) ? 1 : 0;
                    if (found || !state->sidebarFilter.length) Prog__GroupTitle(state, Prog_Group_Bookmarks, Tr("Bookmarks"), m);
                    // A drag over the section pins its folders between the bookmarks the pointer is between, marked by a line there; the rects are the last layout's.
                    R_Rect title = sidebar->last ? sidebar->last->rect : (R_Rect){0}, zone = title;
                    u64 before = count;
                    f32 lineY = title.y1;
                    UI_Block *body = found || !state->sidebarFilter.length ? Prog__GroupBody(state, Prog_Group_Bookmarks, m) : NULL;
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < count; ++i) {
                            String path = state->bookmarks.v[i];
                            if (!Prog__SidebarFinds(state, Prog_PathName(state, path))) continue;
                            // One whose folder is gone, renamed or deleted elsewhere or on a drive taken away, is faded rather than dropped.
                            b32 missing = false;
                            for (u64 j = 0; j < state->missingBookmarks.header.count && !missing; ++j) missing = StrIsEqual(state->missingBookmarks.v[j], path);
                            Prog__SidebarItem(state, Prog_Group_Bookmarks, i, Prog_PathName(state, path), path, NULL, missing, m);
                            R_Rect row = body->last->rect;
                            zone.y1 = row.y1;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                        // By the name Explorer shows; a drop over them goes after the bookmarks' own.
                        for (u64 k = 0; k < pinnedCount; ++k) {
                            const P_Place *pinned = Prog__PinnedBookmark(state, count + k);
                            if (!Prog__SidebarFinds(state, pinned->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Bookmarks, count + k, pinned->name, pinned->path, NULL, false, m);
                            zone.y1 = body->last->rect.y1;
                        }
                    }
                    // Not while filtering, which leaves bookmarks out from between the others.
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 && UI->mouse.y < zone.y1 && !state->sidebarFilter.length;
                    state->bookmarkGap = P_DropPending() && inZone && !state->dropPlace.length ? before + 1 : 0;
                    if (state->bookmarkGap) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        // Floating offsets start inside the sidebar's padding.
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog__SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                    state->bookmarkDropShown = state->bookmarkGap;
                } break;
                case Prog_Group_Storage: {
                    u64 found = 0;
                    for (u64 i = 0; i < state->drives.header.count; ++i) found += Prog__SidebarFinds(state, state->drives.v[i].name) ? 1 : 0;
                    for (u64 i = 0; Prog_SavedServer(state, i); ++i) found += Prog__SidebarFinds(state, Prog_SavedServer(state, i)->name) ? 1 : 0;
                    for (u64 i = 0; i < state->shares.header.count; ++i) found += Prog__SidebarFinds(state, state->shares.v[i].name) ? 1 : 0;
                    if (found || !state->sidebarFilter.length) Prog__GroupTitle(state, Prog_Group_Storage, Tr("Storage"), m);
                    UI_Block *body = found || !state->sidebarFilter.length ? Prog__GroupBody(state, Prog_Group_Storage, m) : NULL;
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < state->drives.header.count; ++i) {
                            const P_Place *drive = &state->drives.v[i];
                            if (!Prog__SidebarFinds(state, drive->name) || Prog_DriveIsServer(state, i)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, i, drive->name, drive->path, drive, false, m);
                            if (state->sidebarTree) Prog__SidebarTree(state, Prog_TreeNodeOf(state, drive->path, false), 0, m);
                        }
                        // Then the shares of the servers the network drives, the bookmarks and the recents are on, as drives.
                        for (u64 i = 0; i < state->shares.header.count; ++i) {
                            const P_Place *share = &state->shares.v[i];
                            if (!Prog__SidebarFinds(state, share->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, state->drives.header.count + i, share->name, share->path, share, false, m);
                            if (state->sidebarTree) Prog__SidebarTree(state, Prog_TreeNodeOf(state, share->path, false), 0, m);
                        }
                        // And the servers connected to by their addresses.
                        for (u64 i = 0; Prog_SavedServer(state, i); ++i) {
                            const Prog_Server *server = Prog_SavedServer(state, i);
                            if (!Prog__SidebarFinds(state, server->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, state->drives.header.count + state->shares.header.count + i, server->name, Prog_ServerPath(state, server), NULL, false, m);
                        }
                    }
                } break;
                case Prog_Group_Places: {
                    // Hidden places show only while asked for, faded, to show them again; a place dragged among the others is marked by a line where it goes.
                    u64 count = state->places.header.count, found = 0;
                    for (u64 i = 0; i < count; ++i) {
                        const P_Place *place = &state->places.v[i];
                        found += Prog__SidebarFinds(state, place->name) && (state->placesShowHidden || !Prog_PlaceHidden(state, place->path)) ? 1 : 0;
                    }
                    if (found || !state->sidebarFilter.length) Prog__GroupTitle(state, Prog_Group_Places, Tr("Places"), m);
                    UI_Block *body = found || !state->sidebarFilter.length ? Prog__GroupBody(state, Prog_Group_Places, m) : NULL;
                    u64 before = count;
                    f32 lineY = 0;
                    R_Rect zone = {0};
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < count; ++i) {
                            const P_Place *place = &state->places.v[i];
                            b32 hidden = Prog_PlaceHidden(state, place->path);
                            if ((hidden && !state->placesShowHidden) || !Prog__SidebarFinds(state, place->name)) continue;
                            b32 named = StrIsEqual(place->path, Prog_ThisPC) || StrIsEqual(place->path, P_NetworkFolder());
                            Prog__SidebarItem(state, Prog_Group_Places, i, named ? Prog_PathName(state, place->path) : place->name, place->path, NULL, hidden, m);
                            R_Rect row = body->last->rect;
                            zone = zone.y1 > zone.y0 ? (R_Rect){ zone.x0, zone.y0, zone.x1, row.y1 } : row;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                    }
                    // Only over the places, and not while filtering, which leaves some out from between the others.
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 - m->row * 0.5f && UI->mouse.y < zone.y1 + m->row * 0.5f;
                    if (state->sidebarDragGroup == Prog_Group_Places + 1) state->sidebarGap = state->sidebarDrag && body && inZone && !state->sidebarFilter.length ? before + 1 : 0;
                    if (state->sidebarDragGroup == Prog_Group_Places + 1 && state->sidebarGap && lineY > 0) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog__SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                } break;
                default: {
                    // A group of the user's: its folders, which folders dragged onto it from anywhere join and which move by dragging, with a line
                    // where one would go; empty, it says so.
                    u32 own = id - Prog_Group_Count;
                    if (own >= state->userGroupCount) break;
                    const Prog_UserGroup *userGroup = &state->userGroups[own];
                    u64 count = userGroup->folders.header.count, found = 0;
                    for (u64 i = 0; i < count; ++i) found += Prog__SidebarFinds(state, Prog_PathName(state, userGroup->folders.v[i])) ? 1 : 0;
                    if (!found && state->sidebarFilter.length) break;
                    Prog__GroupTitle(state, (Prog_Group)id, userGroup->name, m);
                    R_Rect zone = sidebar->last ? sidebar->last->rect : (R_Rect){0};
                    UI_Block *body = Prog__GroupBody(state, (Prog_Group)id, m);
                    u64 before = count;
                    f32 lineY = zone.y1;
                    if (body) UI_Parent(body) {
                        if (!count) Prog__Label(Tr("Drag folders here"), UI_Flex(), m->row, Prog__SidebarIndent(m), theme->textDim, 0);
                        for (u64 i = 0; i < count; ++i) {
                            String path = userGroup->folders.v[i];
                            if (!Prog__SidebarFinds(state, Prog_PathName(state, path))) continue;
                            Prog__SidebarItem(state, (Prog_Group)id, i, Prog_PathName(state, path), path, NULL, false, m);
                            R_Rect row = body->last->rect;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                        zone.y1 = MaxF32(zone.y1, body->rect.y1);
                    }
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 && UI->mouse.y < zone.y1 && !state->sidebarFilter.length;
                    b32 dragging = state->sidebarDrag && state->sidebarDragGroup == id + 1, dropping = P_DropPending() && !state->dropPlace.length && inZone;
                    if (dragging) state->sidebarGap = inZone ? before + 1 : 0;
                    if (dropping) {
                        state->userGroupDropShown = before + 1;
                        state->userGroupDropShownIn = own + 1;
                    }
                    if ((dragging && inZone) || dropping) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog__SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                } break;
            }
        }
        // Enter or Down in the filter's box, on what this build found.
        Prog__SidebarSettlePending(state);
        // A group's title dragged goes before the group whose upper half the pointer is over, or last, marked by a line there.
        // One whose press the system took away ends without a move.
        if (state->groupDrag && !UI->activeKey) state->groupDrag = state->groupGap = 0;
        if (state->groupDrag) {
            u32 count = Prog_SidebarGroupCount(state), before = count;
            f32 end = sidebar->rect.y0 + sidebar->contentSize.y - sidebar->scrollShown.y - groupGaps[Min(count, (u32)Prog_SidebarGroupMax)];
            f32 lineY = end + groupGaps[Min(count, (u32)Prog_SidebarGroupMax)] * 0.5f;
            for (u32 n = 0; n < count && before == count; ++n) {
                f32 top = state->groupTops[Prog_SidebarGroupAt(state, n)], next = n + 1 < count ? state->groupTops[Prog_SidebarGroupAt(state, n + 1)] : end;
                if (UI->mouse.y < (top + next) * 0.5f) {
                    before = n;
                    lineY = top - groupGaps[n] * 0.5f;
                }
            }
            // Just above or below itself it stays where it is, so neither is offered.
            u32 at = count;
            for (u32 n = 0; n < count; ++n) if (Prog_SidebarGroupAt(state, n) == state->groupDrag - 1) at = n;
            state->groupGap = before == at || before == at + 1 ? 0 : before + 1;
            if (state->groupGap) {
                f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ left - Prog__SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                UI_SetNextPrefHeight(UI_Pixels(thickness));
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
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

// The character cells `text` takes, with tabs to the next stop of four.
function u32 Prog__TextCells(String text)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length;) {
        u32 width = 0;
        rune c = StrDecodeCells(text, &i, &width);
        cells += c == '\t' ? 4 - cells % 4 : width;
    }
    return cells;
}

// The same, but no more than about `most`, however long the text goes on.
function u32 Prog__TextCellsWithin(String text, u32 most)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length && cells < most;) {
        u32 width = 0;
        rune c = StrDecodeCells(text, &i, &width);
        cells += c == '\t' ? 4 - cells % 4 : width;
    }
    return cells;
}

// The offset in `text`, one row of the inspector, nearest to `cell` cells from its start, between its characters.
function u64 Prog__OffsetAtCell(String text, f32 cell)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length;) {
        u64 next = i;
        u32 width = 0;
        rune c = StrDecodeCells(text, &next, &width);
        if (c == '\t') width = 4 - cells % 4;
        if (width && cell < (f32)cells + (f32)width * 0.5f) return i;
        cells += width;
        i = next;
    }
    return text.length;
}

// Letters, digits and underscores, and any byte of a character past ASCII, which a double click selects runs of.
function b32 Prog__WordByte(u8 c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c >= 0x80;
}

// The rows `line` takes wrapped at `columns` cells: a space that does not fit starts the next row, and a word that does not is moved to it whole,
// unless it is the row's only one. `starts`, when not NULL, gets where each of the first `room` rows starts.
function u32 Prog__WrapLine(String line, u32 columns, u32 *starts, u32 room)
{
    u32 rows = 1, cells = 0;
    u64 rowStart = 0, breakAt = 0;
    if (starts && room) starts[0] = 0;
    for (u64 i = 0; i < line.length;) {
        u8 c = (u8)line.value[i];
        u64 next = i;
        u32 characterCells = 0;
        StrDecodeCells(line, &next, &characterCells);
        u32 width = c == '\t' ? 4 - cells % 4 : characterCells;
        if (cells && cells + width > columns) {
            u64 at = c != ' ' && c != '	' && breakAt > rowStart ? breakAt : i;
            if (starts && rows < room) starts[rows] = (u32)at;
            ++rows;
            rowStart = breakAt = at;
            cells = Prog__TextCells(StrFromTo(line, at, (i64)i));
            width = c == '\t' ? 4 - cells % 4 : characterCells;
        }
        cells += width;
        if (c == ' ' || c == '\t') breakAt = next;
        i = next;
    }
    return rows;
}

// One row of the inspector's text in `font`, `cell` wide per character: tabs to their stops, with `marks` spaces as dots and tabs as dashes,
// and the bytes flagged in `matched`, when not NULL, in the match color.
// A code token's color: lighter hues on a dark theme and deeper ones on a light one, told apart by how bright its text is.
function R_Color Prog__TokenColor(const Prog_Theme *theme, u8 kind)
{
    switch (kind) {
        case Prog_Token_Keyword: return theme->codeKeyword;
        case Prog_Token_String: return theme->codeString;
        case Prog_Token_Comment: return theme->textDim;
        case Prog_Token_Number: return theme->codeNumber;
        case Prog_Token_Heading: return theme->codeHeading;
        default: return theme->text;
    }
}

// Nothing is made for what is past `most` cells, the row's right edge, as a line not wrapped may be megabytes long.
function void Prog__InspectorRow(Prog_State *state, String text, const u8 *matched, const u8 *tokens, const R_Font *font, f32 cell, u32 most, f32 height, b32 marks, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 cells = 0;
    for (u64 start = 0; start < text.length && cells < most;) {
        u8 c = (u8)text.value[start];
        if (c == '\t') {
            u32 width = 4 - cells % 4;
            cells += width;
            ++start;
            UI_SetNextPrefWidth(UI_Pixels((f32)width * cell));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_Block *tab = UI_AddBlock(0);
            if (marks) UI_Parent(tab) {
                // A dash from the tab's first cell, short of the next stop.
                f32 thick = MaxF32(1, floorf(1.6f * m->scale + 0.5f));
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((height - thick + 1) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels((f32)width * cell - floorf(cell * 0.67f)));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextColors((UI_Colors){ .background = theme->textDim });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            continue;
        }
        // A run of spaces, as dots when marked, or of everything else up to the next tab or space, or to where the filter's letters start or stop.
        b32 spaces = c == ' ', match = matched && matched[start];
        u8 token = tokens ? tokens[start] : 0;
        u64 end = start;
        u32 runCells = 0;
        while (end < text.length && cells + runCells < most && text.value[end] != '\t' && (text.value[end] == ' ') == spaces && (matched && matched[end]) == match &&
               (tokens ? tokens[end] : 0) == token) {
            u32 width = 0;
            StrDecodeCells(text, &end, &width);
            runCells += width;
        }
        String run = StrFromTo(text, start, (i64)end);
        cells += runCells;
        start = end;
        if (spaces && !marks) {
            Prog__Spacer(UI_Pixels((f32)runCells * cell), UI_Pixels(height));
            continue;
        }
        StrBuilder dots = {0};
        if (spaces) for (u64 i = 0; i < run.length; ++i) StrBuildStr(&state->frameArena, &dots, S("·"));
        UI_SetNextFont(font);
        Prog__Label(spaces ? dots.buffer : run, UI_Pixels((f32)runCells * cell), height, 0, spaces ? theme->textDim : match ? theme->textMatch : Prog__TokenColor(theme, token), 0);
    }
}

// How a byte of the hex view looks: its kind, zero, a printable character or neither, and how bright its value makes it, in four steps.
function u32 Prog__HexLook(u8 byte)
{
    return byte == 0 ? 0 : (byte >= 0x20 && byte < 0x7F ? 8u : 16u) + 1u + (byte >> 6);
}

function R_Color Prog__HexInk(const Prog_Theme *theme, u32 look)
{
    R_Color color = look == 0 ? theme->textDim : look < 16 ? theme->text : theme->textMatch;
    color.a *= look == 0 ? 0.5f : 0.55f + 0.15f * (f32)((look & 7) - 1);
    return color;
}

// A scroll bar for more than the view's block holds, as a big file's: the thumb `share` of the way down its track and `visible` of it long;
// true once it is let go after a drag, with where it was left in `target`, as a share of the way.
function b32 Prog__WholeScrollBar(UI_Block *view, f32 share, f32 visible, String name, f32 *target, const Prog_Metrics *m)
{
    f32 s = m->scale, viewHeight = view->rect.y1 - view->rect.y0;
    if (viewHeight <= 0 || visible >= 1) return false;
    f32 margin = Prog__ScrollMargin(s), track = MaxF32(0, viewHeight - margin * 2);
    f32 thumb = MinF32(track, MaxF32(floorf(track * visible), floorf(24.0f * s + 0.5f)));
    // Where the thumb was taken, and where it is dragged to while it is, of the bar dragged.
    local_persist f32 grab, held = -1;
    local_persist UI_Key heldKey;
    UI_Key key = UI_KeyFromStr(0, StrFormat(UI->frameArena, "%S/ScrollThumb", name));
    b32 holding = held >= 0 && heldKey == key;
    f32 place = floorf((track - thumb) * MinF32(MaxF32(holding ? held : share, 0), 1));
    f32 x = view->rect.x1 - UI->parent->rect.x0, y = view->rect.y0 - UI->parent->rect.y0;
    // By the view's own scroll, as a big file's moves the thumb by less than a pixel.
    f32 shown = UI_ScrollBarShown(key, view->scrollShown.y, 1, holding || Prog__ScrollBarNear(key, view, s));
    UI_Block *bar = Prog__ScrollThumb(key, x, y + margin + place, thumb, shown, s);
    UI_Interaction drag = UI_InteractionFromBlock(bar);
    if (drag.pressed) grab = UI->mouse.y - (view->rect.y0 + margin + place);
    if (drag.active && track > thumb) {
        held = MinF32(MaxF32((UI->mouse.y - grab - view->rect.y0 - margin) / (track - thumb), 0), 1);
        heldKey = key;
    }
    if (drag.released && holding) {
        *target = held;
        held = -1;
        return true;
    }
    return false;
}

// The inspector's hex view: the file's bytes in rows, as many to a row as fit, each colored by its kind and brighter the higher its value,
// zeros at half strength, from pages read as they come into sight. It holds up to Prog_HexRows rows from hexBase at a time, moved along as
// the view nears either end, with a scroll bar for the whole file. Dragging over either column selects bytes, which Copy takes as hex, and
// the peek bar under the rows reads those from the selection's start as numbers.
function void Prog__InspectorHex(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const R_Font *font = state->monoFont ? state->monoFont : m->font;
    f32 s = m->scale, size = (f32)(state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize);
    f32 pitch = floorf((size + 6.8f) * s + 0.5f), cell = R_TextWidth(font, S("M"));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    f32 margin = floorf(32.8f * s + 0.5f), left = floorf(9.6f * s + 0.5f), above = floorf(13.6f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ 0, above, margin, floorf(4.0f * s + 0.5f) });
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorText")), UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(view);
    b32 dragging = UI->activeKey == view->key;
    if (UI->hotKey == view->key || dragging) state->cursor = PlatformCursor_Text;
    if (state->inspectorResetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->hexBase = 0;
        state->inspectorResetScroll = false;
    }
    if (!UI->animate) view->scrollShown = view->scrollOffset;
    UI_LimitScrollEase(view);
    // A view new this frame has no size yet, so its rows in sight come in the next.
    if (view->rect.y1 <= view->rect.y0) UI_KeepAnimating();
    u64 total = state->hexSize;
    u32 places = Prog_HexPlaces(total);
    u32 perLine = Prog_HexPerLine(places, (view->rect.x1 - view->rect.x0 - left - margin) / cell);
    u64 totalRows = (total + perLine - 1) / perLine, span = Prog_HexRows, lastBase = totalRows > span ? totalRows - span : 0;
    u64 baseRow = Min(state->hexBase / perLine, lastBase);
    f32 height = MaxF32(0, view->rect.y1 - view->rect.y0);
    u64 seen = (u64)(height / pitch) + 1;
    // A find's match, or a place the scroll bar was let go at, comes to the view's middle.
    if (state->hexJumpTo != UINT64_MAX) {
        u64 row = Min(state->hexJumpTo / perLine, totalRows), top = row > seen / 2 ? row - seen / 2 : 0;
        baseRow = Min(top > span / 2 ? top - span / 2 : 0, lastBase);
        view->scrollOffset.y = view->scrollShown.y = (f32)(top - baseRow) * pitch;
        state->hexJumpTo = UINT64_MAX;
    }
    // Near either end of the rows it holds, the window moves to have the top row in its middle, and the scroll back by as many rows.
    u64 topRow = baseRow + (u64)MaxF32(0, floorf(view->scrollShown.y / pitch)), reach = span / 8, windowRows = Min(totalRows - baseRow, span);
    if ((baseRow > 0 && topRow < baseRow + reach) || (baseRow < lastBase && topRow + seen + reach > baseRow + windowRows)) {
        u64 rebased = Min(topRow > span / 2 ? topRow - span / 2 : 0, lastBase);
        f32 shift = (f32)((i64)baseRow - (i64)rebased) * pitch;
        view->scrollOffset.y = MaxF32(0, view->scrollOffset.y + shift);
        view->scrollShown.y = MaxF32(0, view->scrollShown.y + shift);
        baseRow = rebased;
        windowRows = Min(totalRows - baseRow, span);
    }
    state->hexBase = baseRow * perLine;
    f32 from = MinF32(view->scrollOffset.y, view->scrollShown.y), to = MaxF32(view->scrollOffset.y, view->scrollShown.y) + height;
    u64 first = Min((u64)MaxF32(0, floorf(from / pitch)), windowRows), last = Min((u64)MaxF32(0, ceilf(to / pitch)) + 1, windowRows);
    // The byte under the pointer, of the rows in sight, and the one it was pressed on: a press selects that, and a drag from there the bytes
    // up to the one it is over.
    u64 hit = UINT64_MAX, pressedOn = UINT64_MAX;
    for (u32 which = 0; which < 2 && last > first && total; ++which) {
        UI_Vec2 at = which ? UI->pressOrigin : UI->mouse;
        f32 pointerRow = floorf((at.y - view->rect.y0 - above + view->scrollShown.y) / pitch);
        u64 pointed = baseRow + (u64)MinF32(MaxF32(pointerRow, (f32)first), (f32)(last - 1));
        u64 byte = Min(pointed * perLine + Prog_HexByteAt(places, perLine, (at.x - view->rect.x0 - left) / cell), total - 1);
        if (which) pressedOn = byte;
        else hit = byte;
    }
    if (pressedOn != UINT64_MAX && press.pressed) {
        state->hexPress = hit = pressedOn;
        state->previewAnchor = hit;
        state->previewCaret = hit + 1;
        state->previewTextFocus = true;
    } else if (hit != UINT64_MAX && dragging) {
        state->previewAnchor = Min(state->hexPress, hit);
        state->previewCaret = Max(state->hexPress, hit) + 1;
        f32 over = UI->mouse.y < view->rect.y0 ? UI->mouse.y - view->rect.y0 : UI->mouse.y > view->rect.y1 ? UI->mouse.y - view->rect.y1 : 0;
        if (over != 0) {
            view->scrollOffset.y = MaxF32(0, view->scrollOffset.y + over * 0.25f);
            UI_KeepAnimating();
        }
    }
    u64 selectFrom = Min(state->previewAnchor, state->previewCaret), selectTo = Min(Max(state->previewAnchor, state->previewCaret), total);
    Arena *frame = &state->frameArena;
    UI_Parent(view) {
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)first * pitch));
        for (u64 row = first; row < last; ++row) {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(pitch));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_Block *rowBlock = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(rowBlock) {
                Prog__Spacer(UI_Pixels(left), UI_Pixels(pitch));
                u64 offset = (baseRow + row) * perLine, count = Min((u64)perLine, total - offset);
                const u8 *page = state->hexPages[offset / Prog_HexPageBytes];
                // A page not read yet is asked for, one at a time, and its rows stay empty until it comes.
                if (!page) {
                    if (!state->hexPageJob) {
                        P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                        input->kind = Prog_JobKind_HexPage;
                        input->panel = Prog__PanelId(state);
                        input->path = StrCopy(&job->arena, state->previewPath);
                        input->copy = StrCopy(&job->arena, state->previewCopy);
                        input->offset = offset / Prog_HexPageBytes * Prog_HexPageBytes;
                        job->input = input;
                        state->hexPageJob = job;
                        P_JobSubmit(job);
                    }
                    continue;
                }
                const u8 *bytes = page + offset % Prog_HexPageBytes;
                // The selected bytes of the row, behind their hex and their characters.
                u64 a = Max(selectFrom, offset), b = Min(selectTo, offset + count);
                if (a < b) {
                    u64 spans[2][2] = { { Prog_HexByteColumn(places, a - offset), Prog_HexByteColumn(places, b - 1 - offset) + 2 },
                                        { Prog_HexCharColumn(places, perLine, a - offset), Prog_HexCharColumn(places, perLine, b - offset) } };
                    for (u32 part = 0; part < 2; ++part) {
                        UI_SetNextFloatingOffset((UI_Vec2){ left + (f32)spans[part][0] * cell, 0 });
                        UI_SetNextPrefWidth(UI_Pixels((f32)(spans[part][1] - spans[part][0]) * cell));
                        UI_SetNextPrefHeight(UI_Pixels(pitch));
                        UI_SetNextColors((UI_Colors){ .background = theme->selection });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
                String text = Prog_HexRowText(frame, bytes, count, offset, perLine, places);
                UI_SetNextFont(font);
                Prog__Label(StrFromTo(text, 0, places), UI_Pixels((f32)(places + 2) * cell), pitch, 0, theme->textDim, 0);
                // Runs of bytes that look alike share a label, in the hex columns and then in the characters.
                for (u32 part = 0; part < 2; ++part) {
                    for (u64 at = 0; at < count;) {
                        u32 look = Prog__HexLook(bytes[at]);
                        u64 end = at + 1;
                        while (end < count && Prog__HexLook(bytes[end]) == look) ++end;
                        u64 start = part ? Prog_HexCharColumn(places, perLine, at) : Prog_HexByteColumn(places, at);
                        // The last hex run takes the spaces up to the characters, which keeps a short last row's characters under those above.
                        u64 stop = part ? Prog_HexCharColumn(places, perLine, end) : end == count ? Prog_HexCharColumn(places, perLine, 0) : Prog_HexByteColumn(places, end);
                        UI_SetNextFont(font);
                        Prog__Label(StrFromTo(text, start, (i64)stop), UI_Pixels((f32)(stop - start) * cell), pitch, 0, Prog__HexInk(theme, look), 0);
                        at = end;
                    }
                }
            }
        }
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)(windowRows - last) * pitch));
    }
    // A file of more rows than the view holds has a scroll bar for all of them.
    if (totalRows > span) {
        f32 target = 0, share = (f32)((f64)(baseRow + (u64)(view->scrollShown.y / pitch)) / (f64)Max(totalRows > seen ? totalRows - seen : 0, (u64)1));
        if (Prog__WholeScrollBar(view, share, (f32)((f64)seen / (f64)totalRows), S("InspectorText"), &target, m)) {
            state->hexJumpTo = ((u64)((f64)target * (f64)(totalRows > seen ? totalRows - seen : 0)) + seen / 2) * perLine;
        }
    } else {
        Prog__ScrollBar(view, pitch, S("InspectorText"), 1, m);
    }
    // The peek bar: the bytes from the selection's start as numbers, little-endian, as many of them as there are, and else how to get them.
    StrBuilder peek = {0};
    u8 held[8] = {0};
    u32 have = 0;
    for (; selectFrom < selectTo && have < 8 && selectFrom + have < total; ++have) {
        const u8 *page = state->hexPages[(selectFrom + have) / Prog_HexPageBytes];
        if (!page) break;
        held[have] = page[(selectFrom + have) % Prog_HexPageBytes];
    }
    if (have) {
        u64 value = 0;
        for (u32 i = 0; i < have; ++i) value |= (u64)held[i] << (8 * i);
        StrBuildStr(frame, &peek, StrFormat(frame, "%llX", (unsigned long long)selectFrom));
        for (u32 width = 1; width <= 8 && width <= have; width *= 2) {
            u64 part = width == 8 ? value : value & ((UINT64_C(1) << (8 * width)) - 1);
            StrBuildStr(frame, &peek, StrFormat(frame, "    u%u %llu", width * 8, (unsigned long long)part));
        }
        f32 single = 0;
        f64 twice = 0;
        if (have >= 4) MemCopy(&single, held, 4), StrBuildStr(frame, &peek, StrFormat(frame, "    f32 %g", (f64)single));
        if (have >= 8) MemCopy(&twice, held, 8), StrBuildStr(frame, &peek, StrFormat(frame, "    f64 %g", twice));
    }
    UI_SetNextChildrenPadding((UI_Padding){ left, 0, margin, 0 });
    UI_Block *bar = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
    UI_Parent(bar) {
        UI_SetNextFont(have ? font : m->detail);
        Prog__Label(have ? peek.buffer : Tr("Select bytes to read them as numbers"), UI_Flex(), m->row, 0, theme->textDim, 0);
    }
}

// Which of the inspector text's shown lines holds `row`: the row itself without wrapping, else found among the lines' first rows.
function u32 Prog__TextRowLine(const Prog_State *state, u32 row, u32 columns, u32 shownCount)
{
    if (!columns) return row;
    u32 low = 0, high = shownCount;
    while (low + 1 < high) {
        u32 middle = (low + high) / 2;
        if (state->previewRows[middle] <= row) low = middle;
        else high = middle;
    }
    return low;
}

// A big text file's scroll bar, for the whole file rather than the window it holds: the thumb sits where the top line is in the file, by its
// bytes, and let go elsewhere, the view goes there, in the window when it holds that place, else at the count's step there once counted.
function void Prog__TextScrollBar(Prog_State *state, UI_Block *view, f32 pitch, u32 top, u32 columns, u32 shownCount, const Prog_Metrics *m)
{
    u32 count = state->previewLineCount;
    String text = state->previewText;
    f32 viewHeight = view->rect.y1 - view->rect.y0;
    if (viewHeight <= 0 || !state->previewSize || !count) return;
    u64 at = state->previewOffset + state->previewLines[Min(top, count - 1)];
    f64 lines = state->textIndex.done ? (f64)state->textIndex.lines : (f64)state->previewSize * (f64)count / (f64)Max(text.length, (u64)1);
    f32 target = 0;
    if (!Prog__WholeScrollBar(view, (f32)((f64)at / (f64)state->previewSize), (f32)MinF64(1, (f64)viewHeight / (lines * (f64)pitch)), S("InspectorText"), &target, m)) return;
    u64 place = (u64)((f64)target * (f64)state->previewSize);
    if (place >= state->previewOffset && place < state->previewOffset + text.length) {
        u32 low = 0, high = count;
        while (low + 1 < high) {
            u32 middle = (low + high) / 2;
            if (state->previewOffset + state->previewLines[middle] <= place) low = middle;
            else high = middle;
        }
        // The view's rows are the lines kept by a filter, so the line found becomes the last kept one at or above it.
        u32 kept = 0;
        high = shownCount;
        while (kept + 1 < high) {
            u32 middle = (kept + high) / 2;
            if (state->previewKept[middle] <= low) kept = middle;
            else high = middle;
        }
        view->scrollOffset.y = view->scrollShown.y = (f32)(columns && state->previewRows ? state->previewRows[kept] : kept) * pitch;
    } else if (state->textIndex.done && state->textIndex.count) {
        u64 step = Min(place / Prog_TextStep, state->textIndex.count - 1);
        Prog_RequestTextWindow(state, state->textIndex.offsets[step], state->textIndex.numbers[step], state->textIndex.states[step], true);
    }
}

function void Prog__WrapLook(Arena *arena, Prog_LineLook *look, String whole, u32 columns, u32 room)
{
    look->starts = ArenaPushArrayNoZero(arena, room, u32);
    look->starts[0] = 0;
    look->rows = columns ? Min(Prog__WrapLine(whole, columns, look->starts, room), room) : 1;
}

// The look of the line `whole`, the text's line `line`, wrapped into `room` rows of `columns` cells unless that is 0, with what `filter` or, when
// `found` is what it finds, that marks. A long line's is kept while it shows, the others' are made in the frame arena.
function Prog_LineLook Prog__LookAtLine(Prog_State *state, String whole, u32 line, String filter, String found, u32 columns, u32 room)
{
    Arena *arena = &state->frameArena;
    Prog_LongLine *kept = NULL;
    if (whole.length >= Prog_LongLineBytes) {
        Prog_LongLine wanted = { .text = whole.value, .length = whole.length, .textVersion = state->textVersion, .filterVersion = state->inspectorFilter.version,
                                 .columns = columns, .finding = (b8)(state->inspectorFind != 0), .plain = (b8)(state->noHighlight != 0) };
        for (u32 i = 0; i < Prog_LongLines; ++i) {
            Prog_LongLine *slot = &state->longLines[i];
            if (slot->text == wanted.text && slot->length == wanted.length && slot->textVersion == wanted.textVersion && slot->filterVersion == wanted.filterVersion &&
                slot->finding == wanted.finding && slot->plain == wanted.plain) {
                slot->drawn = UI->frameIndex;
                if (slot->columns != columns) {
                    slot->columns = columns;
                    ArenaPopTo(&slot->arena, slot->wrapAt);
                    Prog__WrapLook(&slot->arena, &slot->look, whole, columns, room);
                }
                return slot->look;
            }
            if (!kept || slot->drawn < kept->drawn) kept = slot;
        }
        ArenaReset(&kept->arena, Prog_IdleArenaBytes);
        wanted.arena = kept->arena;
        wanted.drawn = UI->frameIndex;
        *kept = wanted;
        arena = &kept->arena;
    }
    Prog_LineLook look = {0};
    if (filter.length || found.length) look.matched = ArenaPushArray(arena, whole.length + 1, u8);
    if (filter.length) {
        Prog_FilterMatch(whole, filter, look.matched);
    } else if (found.length) {
        // What it finds is lit where it is, each match whole; the first that reaches into the line is looked for by halves.
        u64 from = state->previewLines[line], to = from + whole.length;
        u32 low = 0, high = state->findCount;
        while (low < high) {
            u32 middle = low + (high - low) / 2;
            if (state->findMatches[middle] + found.length <= from) low = middle + 1;
            else high = middle;
        }
        for (u32 k = low; k < state->findCount && state->findMatches[k] < to; ++k) {
            for (u64 b = Max(state->findMatches[k], from); b < Min(state->findMatches[k] + found.length, to); ++b) look.matched[b - from] = 1;
        }
    }
    if (state->previewLineStates && !state->noHighlight) {
        look.tokens = ArenaPushArrayNoZero(arena, whole.length + 1, u8);
        Prog_SyntaxLine(state->previewSyntax, whole, state->previewLineStates[line], look.tokens);
    }
    if (kept) kept->wrapAt = ArenaPos(arena);
    Prog__WrapLook(arena, &look, whole, columns, room);
    if (kept) kept->look = look;
    return look;
}

// The inspector's text: its lines in the monospace font, numbered in a gutter unless hidden, wrapped to the width when asked.
// Only the rows in sight get blocks, with spacers for the rest.
function void Prog__InspectorText(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const R_Font *font = state->monoFont ? state->monoFont : m->font;
    f32 s = m->scale, size = (f32)(state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize);
    f32 pitch = floorf((size + 6.8f) * s + 0.5f), cell = R_TextWidth(font, S("M"));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    // The text stops short of the right edge, leaving the scroll bar room.
    f32 margin = floorf(32.8f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf(13.6f * s + 0.5f), margin, floorf(4.0f * s + 0.5f) });
    // Its text is selected by dragging over it, a word by a double click and a line by a third.
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorText")), UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(view);
    b32 dragging = UI->activeKey == view->key;
    state->inspectorTextRect = view->rect;
    if (UI->hotKey == view->key || dragging) state->cursor = PlatformCursor_Text;
    if (state->inspectorResetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->inspectorResetScroll = false;
    }
    if (!UI->animate) view->scrollShown = view->scrollOffset;
    UI_LimitScrollEase(view);
    if (view->rect.y1 <= view->rect.y0) UI_KeepAnimating();
    // A big file's filter looks through the whole file in a job, whose lines show in place of the window once found; until then, the
    // window's that it keeps. A filter changed or cleared puts the window back where it was.
    String found = Prog_EditText(&state->inspectorFilter);
    // Finding keeps every line, with what it finds lit.
    String filter = state->inspectorFind ? (String){0} : found;
    if (state->previewWindowed) {
        u32 version = state->inspectorFilter.version;
        if (state->textFound && (!filter.length || state->textFind.version != version)) {
            Prog_ShowTextWindow(state);
            view->scrollOffset.y = view->scrollShown.y = state->textSavedScroll;
        }
        if (filter.length && state->textFindAsked != version) Prog_RequestTextFind(state);
        if (filter.length && !state->textFound && state->textFind.done && state->textFind.version == version) {
            state->textSaved = (Prog_FoundLines){ .text = state->previewText, .lines = state->previewLines, .states = state->previewLineStates, .count = state->previewLineCount };
            state->textSavedScroll = view->scrollOffset.y;
            ++state->textVersion;
            state->previewText = state->textFind.text;
            state->previewLines = state->textFind.lines;
            state->previewLineStates = state->textFind.states;
            state->previewLineCount = state->textFind.count;
            state->previewNumbers = state->textFind.numbers;
            state->previewKept = state->previewRows = NULL;
            state->previewAnchor = state->previewCaret = 0;
            state->textFound = true;
            view->scrollOffset.y = view->scrollShown.y = 0;
        }
    }
    String text = state->previewText;
    // What is worked out of a big file's window goes with it.
    Arena *textArena = state->previewWindowed ? &state->textWindowArena : &state->previewArena;
    u64 selectFrom = Min(state->previewAnchor, state->previewCaret), selectTo = Max(state->previewAnchor, state->previewCaret);
    u32 lineCount = state->previewLineCount;
    // The lines the filter keeps, picked again when it changes; the rows are then worked out again too.
    // Only what it finds typed anew picks a match, not a big file's window moving on.
    if (state->previewKeptVersion != state->inspectorFilter.version && state->inspectorFind && found.length) state->findPick = true;
    if (!state->previewKept || state->previewKeptVersion != state->inspectorFilter.version) {
        state->previewKept = ArenaPushArray(textArena, lineCount + 1, u32);
        // The rows' starts, made once wrapping needs them, are refilled in place as the width changes, which a divider's drag or the inspector's opening does every frame.
        state->previewRows = NULL;
        u32 kept = 0;
        for (u32 i = 0; i < lineCount; ++i) {
            if (!filter.length || Prog_FilterMatch(StrFromTo(text, state->previewLines[i], (i64)state->previewLines[i + 1]), filter, NULL)) state->previewKept[kept++] = i;
        }
        state->previewKeptCount = kept;
        state->previewKeptVersion = state->inspectorFilter.version;
        state->previewRowColumns = 0;
        // ponytail: a big file finds only in the window it holds; finding across the whole of it would go through a job, as filtering does.
        state->findCount = state->inspectorFind ? Prog_FindMatches(text, found, NULL) : 0;
        state->findMatches = state->findCount ? ArenaPushArrayNoZero(textArena, state->findCount, u64) : NULL;
        if (state->findCount) Prog_FindMatches(text, found, state->findMatches);
    }
    // Typing more of what it finds stays on the match it was on, or goes on to the next.
    if (state->findPick) {
        state->findPick = false;
        if (state->findCount) {
            u64 at = Min(state->previewAnchor, state->previewCaret);
            u32 pick = 0;
            while (pick < state->findCount && state->findMatches[pick] < at) ++pick;
            state->previewAnchor = state->findMatches[pick < state->findCount ? pick : 0];
            state->previewCaret = state->previewAnchor + found.length;
            state->findJump = true;
        }
    }
    for (; state->findSteps > 0; --state->findSteps) Prog__InspectorFindStep(state, false);
    for (; state->findSteps < 0; ++state->findSteps) Prog__InspectorFindStep(state, true);
    u32 shownCount = state->previewKeptCount;
    // The numbers sit in a gutter that grows for long files; the text starts closer to the edge without them.
    u32 digits = 1;
    u64 total = !state->previewWindowed ? lineCount : state->textIndex.done ? state->textIndex.lines : state->previewFirstLine + lineCount;
    for (u64 n = total; n >= 10; n /= 10) ++digits;
    f32 digitWidth = R_TextWidth(m->detail, S("0")), numbers = (f32)digits * digitWidth;
    // A hex dump has its offsets for numbers and an archive's listing its sizes, and their lines are not wrapped.
    b32 numbered = !state->inspectorHideNumbers && !state->previewHex && !state->previewArchive;
    f32 gap = floorf(10.4f * s + 0.5f), left = !numbered ? floorf(9.6f * s + 0.5f) : MaxF32(floorf(52.0f * s + 0.5f), floorf(26.4f * s + 0.5f) + numbers + gap);
    f32 room = MaxF32(cell, view->rect.x1 - view->rect.x0 - left - margin);
    b32 wrap = state->previewDocument ? !state->documentUnwrapped : state->inspectorWrap;
    u32 columns = wrap && !state->previewHex && !state->previewArchive ? Max((u32)(room / cell), 1u) : 0;
    // Each line's first row, worked out again when the width in characters changes.
    if (columns && (state->previewRowColumns != columns || !state->previewRows)) {
        if (!state->previewRows) state->previewRows = ArenaPushArray(textArena, lineCount + 1, u32);
        u32 rows = 0;
        for (u32 i = 0; i < shownCount; ++i) {
            u32 line = state->previewKept[i];
            state->previewRows[i] = rows;
            rows += Prog__WrapLine(StrFromTo(text, state->previewLines[line], (i64)state->previewLines[line + 1]), columns, NULL, 0);
        }
        state->previewRows[shownCount] = rows;
        state->previewRowColumns = columns;
    }
    u32 rowCount = columns ? state->previewRows[shownCount] : shownCount;
    // A match gone to is brought into sight, in the middle when it was out of it; finding keeps every line, so the shown ones are the lines.
    if (state->findJump && state->inspectorFind && lineCount && shownCount == lineCount) {
        state->findJump = false;
        u64 at = state->previewAnchor;
        u32 low = 0, high = lineCount - 1;
        while (low < high) {
            u32 mid = (low + high + 1) / 2;
            if (state->previewLines[mid] <= at) low = mid;
            else high = mid - 1;
        }
        u32 row = low;
        if (columns) {
            // As many row starts as the line wraps into, however long it is.
            u32 room = Max(state->previewRows[low + 1] - state->previewRows[low], 1u);
            u32 *starts = ArenaPushArrayNoZero(&state->frameArena, room, u32);
            String whole = StrFromTo(text, state->previewLines[low], (i64)state->previewLines[low + 1]);
            u32 rows = Min(Prog__WrapLine(whole, columns, starts, room), room), r = 0;
            while (r + 1 < rows && starts[r + 1] <= at - state->previewLines[low]) ++r;
            row = state->previewRows[low] + r;
        }
        f32 y = (f32)row * pitch, tall = view->rect.y1 - view->rect.y0;
        if (y < view->scrollOffset.y || y + pitch > view->scrollOffset.y + tall) view->scrollOffset.y = MaxF32(0, y - floorf((tall - pitch) * 0.5f));
    }
    // A big file's window: a new one keeps the line that was at the top there, and the line at the top now is noted for the next.
    if (state->previewWindowed && !state->textFound && shownCount) {
        if (state->textKeepTop) {
            u64 at = state->textTopLine >= state->previewFirstLine ? state->textTopLine - state->previewFirstLine : 0;
            u32 shown = (u32)Min(at, (u64)shownCount - 1);
            f32 y = (f32)(columns ? state->previewRows[shown] : shown) * pitch + state->textTopPart, moved = y - view->scrollOffset.y;
            view->scrollOffset.y = MaxF32(0, y);
            view->scrollShown.y = MaxF32(0, view->scrollShown.y + moved);
            state->textKeepTop = false;
        }
        u32 top = Min(Prog__TextRowLine(state, (u32)MaxF32(0, floorf(view->scrollOffset.y / pitch)), columns, shownCount), shownCount - 1);
        state->textTopLine = state->previewFirstLine + state->previewKept[top];
        state->textTopPart = view->scrollOffset.y - (f32)(columns ? state->previewRows[top] : top) * pitch;
    }
    f32 from = MinF32(view->scrollOffset.y, view->scrollShown.y), to = MaxF32(view->scrollOffset.y, view->scrollShown.y) + (view->rect.y1 - view->rect.y0);
    u32 first = Min((u32)MaxF32(0, floorf(from / pitch)), rowCount), last = Min((u32)MaxF32(0, ceilf(to / pitch)) + 1, rowCount);
    // The row and cell under the pointer, among the rows in sight; above them it is the first one's start, and below the last one's end.
    f32 pointerRow = floorf((UI->mouse.y - view->rect.y0 - floorf(13.6f * s + 0.5f) + view->scrollShown.y) / pitch);
    f32 pointerCell = (UI->mouse.x - view->rect.x0 - left) / cell;
    if (pointerRow < (f32)first) pointerCell = -1;
    if (pointerRow >= (f32)last) pointerCell = 1e9f;
    u32 hitRow = last > first ? (u32)MinF32(MaxF32(pointerRow, (f32)first), (f32)(last - 1)) : UINT32_MAX, hitLine = 0;
    u64 hit = UINT64_MAX;
    // A big file's window moves on as the view nears either of its ends: ahead from a line it holds, back to a step of the count, once the
    // whole file has been counted.
    if (state->previewWindowed && !filter.length && lineCount) {
        u32 reach = 2000, top = Min(Prog__TextRowLine(state, first, columns, shownCount), lineCount - 1), bottom = Prog__TextRowLine(state, last, columns, shownCount);
        if (bottom + reach >= lineCount && state->previewOffset + text.length < state->previewSize && top > 0) {
            u32 from = top > reach ? top - reach : top;
            Prog_RequestTextWindow(state, state->previewOffset + state->previewLines[from], state->previewFirstLine + from, state->previewLineStates ? state->previewLineStates[from] : 0, false);
        } else if (top < reach && state->previewOffset > 0 && state->textIndex.done && state->textIndex.count) {
            u64 at = state->previewOffset + state->previewLines[top], back = at > Prog_TextWindow / 2 ? at - Prog_TextWindow / 2 : 0;
            u64 step = Min(back / Prog_TextStep, state->textIndex.count - 1);
            while (step > 0 && state->textIndex.offsets[step] >= state->previewOffset) --step;
            if (state->textIndex.offsets[step] < state->previewOffset) {
                Prog_RequestTextWindow(state, state->textIndex.offsets[step], state->textIndex.numbers[step], state->textIndex.states[step], false);
            }
        }
    }
    // How many cells there are up to the view's right edge, and one more for the one it cuts.
    u32 across = (u32)(MaxF32(0, view->rect.x1 - view->rect.x0 - left) / cell) + 2;
    UI_Parent(view) {
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)first * pitch));
        // The shown line holding the first row in sight.
        u32 shown = Prog__TextRowLine(state, first, columns, shownCount);
        for (u32 row = first; row < last && shown < shownCount; ++shown) {
            u32 line = state->previewKept[shown];
            String whole = StrFromTo(text, state->previewLines[line], (i64)state->previewLines[line + 1]);
            if (whole.length && whole.value[whole.length - 1] == '\n') --whole.length;
            if (whole.length && whole.value[whole.length - 1] == '\r') --whole.length;
            u32 room = columns ? Max(state->previewRows[shown + 1] - state->previewRows[shown], 1u) : 1;
            Prog_LineLook look = Prog__LookAtLine(state, whole, line, filter, state->inspectorFind ? found : (String){0}, columns, room);
            const u8 *matched = look.matched, *tokens = look.tokens;
            const u32 *starts = look.starts;
            u32 rows = look.rows;
            u32 lineRow = columns ? state->previewRows[shown] : shown;
            for (u32 r = row - lineRow; r < rows && row < last; ++r, ++row) {
                u64 end = r + 1 < rows ? starts[r + 1] : whole.length;
                u64 lineStart = state->previewLines[line], rowFrom = lineStart + starts[r], rowTo = lineStart + end;
                if (row == hitRow) {
                    // Below the last row, its end.
                    hit = pointerCell >= 1e9f ? rowTo : rowFrom + Prog__OffsetAtCell(StrFromTo(whole, starts[r], (i64)end), pointerCell);
                    hitLine = line;
                }
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(pitch));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_Block *rowBlock = UI_AddBlock(UI_Flag_Clip);
                UI_Parent(rowBlock) {
                    // What of the row is selected, behind its text, and a cell more for the line break when the selection goes on past it.
                    if (selectFrom < selectTo && selectTo > rowFrom && selectFrom <= rowTo) {
                        u64 a = Max(selectFrom, rowFrom), b = Min(selectTo, rowTo);
                        f32 x0 = (f32)Prog__TextCellsWithin(StrFromTo(whole, starts[r], (i64)(a - lineStart)), across) * cell;
                        f32 x1 = (f32)Prog__TextCellsWithin(StrFromTo(whole, starts[r], (i64)(b - lineStart)), across) * cell + (selectTo > rowTo && r + 1 == rows ? cell : 0);
                        if (x1 > x0) {
                            UI_SetNextFloatingOffset((UI_Vec2){ left + x0, 0 });
                            UI_SetNextPrefWidth(UI_Pixels(x1 - x0));
                            UI_SetNextPrefHeight(UI_Pixels(pitch));
                            UI_SetNextColors((UI_Colors){ .background = theme->selection });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                    }
                    // The number shows on a line's first row, right-aligned against the gap before the text.
                    if (numbered && r == 0) {
                        UI_SetNextFont(m->detail);
                        u64 number = state->previewNumbers ? state->previewNumbers[line] : state->previewFirstLine + line;
                        Prog__Label(StrFormat(&state->frameArena, "%llu", (unsigned long long)(number + 1)), UI_Pixels(left - gap), pitch, 0, theme->textDim, 1);
                        Prog__Spacer(UI_Pixels(gap), UI_Pixels(pitch));
                    } else {
                        Prog__Spacer(UI_Pixels(left), UI_Pixels(pitch));
                    }
                    Prog__InspectorRow(state, StrFromTo(whole, starts[r], (i64)end), matched ? matched + starts[r] : NULL, tokens ? tokens + starts[r] : NULL, font, cell, across, pitch,
                                       state->inspectorWhitespace, m);
                }
            }
        }
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)(rowCount - last) * pitch));
    }
    if (hit != UINT64_MAX && press.pressed) {
        state->previewAnchor = state->previewCaret = hit;
        state->previewClicks = press.pressCount;
        state->previewTextFocus = true;
        if (press.pressCount == 2) {
            while (state->previewAnchor > 0 && Prog__WordByte((u8)text.value[state->previewAnchor - 1])) --state->previewAnchor;
            while (state->previewCaret < text.length && Prog__WordByte((u8)text.value[state->previewCaret])) ++state->previewCaret;
        } else if (press.pressCount >= 3) {
            state->previewAnchor = state->previewLines[hitLine];
            state->previewCaret = state->previewLines[hitLine + 1];
        }
    } else if (hit != UINT64_MAX && dragging && state->previewClicks < 2) {
        state->previewCaret = hit;
        // Holding the pointer past the top or bottom edge scrolls, faster the further out it is, as the lists' boxes do.
        f32 over = UI->mouse.y < view->rect.y0 ? UI->mouse.y - view->rect.y0 : UI->mouse.y > view->rect.y1 ? UI->mouse.y - view->rect.y1 : 0;
        if (over != 0) {
            view->scrollOffset.y = MaxF32(0, view->scrollOffset.y + over * 0.25f);
            UI_KeepAnimating();
        }
    }
    if (state->previewWindowed && !state->textFound) Prog__TextScrollBar(state, view, pitch, shownCount ? state->previewKept[Min(Prog__TextRowLine(state, first, columns, shownCount), shownCount - 1)] : 0, columns, shownCount, m);
    else Prog__ScrollBar(view, pitch, S("InspectorText"), 1, m);
}

// The item's permissions where the system has them, as the inspector's toolbar shows them: their letters, owner's, group's and others',
// each turned on and off by a click.
function void Prog__PermissionChips(Prog_State *state, const Prog_Entry *entry, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    u16 mode = entry->file.mode;
    state->permissionsPath = Prog_JoinPath(frame, state->directory.path, entry->file.name);
    local_persist const char letters[3] = { 'r', 'w', 'x' };
    f32 cell = floorf(14.4f * s + 0.5f), apart = floorf(6.4f * s + 0.5f), gap = MaxF32(1, floorf(1.6f * s + 0.5f));
    UI_SetNextPrefWidth(UI_Pixels(9 * cell + 2 * apart + 6 * gap));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        for (u32 bit = 0; bit < 9; ++bit) {
            if (bit && bit % 3 == 0) Prog__Spacer(UI_Pixels(apart), UI_Pixels(height));
            else if (bit) Prog__Spacer(UI_Pixels(gap), UI_Pixels(height));
            u16 flag = (u16)(0400 >> bit);
            b32 on = (mode & flag) != 0;
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Permission/%u", bit));
            b32 hot = UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Pixels(cell));
            UI_SetNextPrefHeight(UI_Pixels(cell));
            UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            // As ls and eza color them: read in yellow, write in red and run in green, the scheme's own.
            R_Color ink = bit % 3 == 0 ? theme->codeNumber : bit % 3 == 1 ? theme->danger : theme->codeString;
            UI_SetNextColors((UI_Colors){ .background = hot ? theme->hover : theme->track, .text = on ? ink : theme->textDim });
            UI_SetNextText(on ? StrMake(&letters[bit % 3], 1) : S("-"));
            UI_Block *letter = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
            UI_Interaction toggle = UI_InteractionFromBlock(letter);
            if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_PermissionsSet, 0, 0, toggle.clickOrder)->target = (u64)(mode ^ flag);
            local_persist const String tips[9] = {
                TrInit("The owner may read"), TrInit("The owner may write"), TrInit("The owner may run"),
                TrInit("The group may read"), TrInit("The group may write"), TrInit("The group may run"),
                TrInit("Others may read"), TrInit("Others may write"), TrInit("Others may run"),
            };
            if (hot) Prog__PopupTooltip(state, Prog_Tr(tips[bit]));
        }
    }
}

// The value of the audio field `field` in a row of the inspector's details, lit under the pointer, which a press types in, in a field while it
// does; `dim` for one with no value of its own, cut to `room` and aligned at `alignX`; a `locked` one, too long to edit, takes no press.
function void Prog__TagField(Prog_State *state, u32 field, String value, b32 dim, b32 locked, f32 room, f32 row, f32 alignX, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorTag/%u", field));
    b32 typing = state->tagField == field, hot = UI->hotKey == key && !locked;
    // The folder's name has no label beside it saying what it is, as a tag has, so it is always in a box, which shows it can be typed in.
    b32 boxed = field == Prog_TagFieldFolder;
    f32 inset = floorf(4.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextFont(m->detail);
    UI_SetNextTextAlignment((UI_Vec2){ alignX, 0.5f });
    if (boxed && !typing) UI_SetNextChildrenPadding((UI_Padding){ inset, 0, inset, 0 });
    UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = typing ? theme->inner : hot ? theme->hover : (R_Color){0}, .border = typing ? theme->outlineSelection : theme->tabBorder,
                                  .text = dim ? theme->textDim : theme->text });
    if (!typing) UI_SetNextText(Prog__Ellipsize(&state->frameArena, m->detail, value, room - (boxed ? 2 * inset : 0)));
    UI_Block *box = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | (locked ? 0 : UI_Flag_LeftMouseClickable) | UI_Flag_Clip | (typing || boxed ? UI_Flag_DrawBorder : 0) |
                                                (typing ? 0 : UI_Flag_DrawText));
    // The text cursor over it says it can be typed in, as the fill under the pointer does.
    if (hot || (typing && UI__Contains(box->rect, UI->mouse))) state->cursor = PlatformCursor_Text;
    if (typing) state->tagFieldRect = box->rect;
    UI_Interaction press = UI_InteractionFromBlock(box);
    if (press.pressed && !typing && !locked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTagEdit, field - 1u, 0, press.pressOrder);
    if (typing) UI_Parent(box) Prog__EditContents(&state->tagEdit, inset, floorf((row - m->line) * 0.5f), true, m);
}

// The format Convert Audio converts to, `format`, as a button that drops the list of them under it, and its width; with no `row` it is only measured.
function f32 Prog__ConvertFormatButton(Prog_State *state, u32 format, f32 row, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, apart = floorf(6.4f * s + 0.5f), chevron = floorf(m->line * 1.2f);
    String label = Prog_AudioFormatLabels[format];
    f32 width = R_TextWidth(m->detail, label) + 2 * apart + chevron;
    if (row <= 0) return width;
    UI_Key formatKey = UI_KeyFromStr(0, S("InspectorAudioFormat"));
    // Lit while its menu is open, as the other dropdowns' buttons are.
    b32 listed = state->menuOpen && state->menuOpener == Prog_CommandKind_InspectorAudioFormatMenu;
    R_Color wash = listed ? theme->selection : Prog__ButtonWash(formatKey, UI->hotKey == formatKey, UI->activeKey == formatKey, theme->selection);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ apart, 0, apart, 0 });
    UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
    UI_SetNextColors((UI_Colors){ .background = wash });
    UI_Block *button = UI_AddBlockFromKey(formatKey, UI_Flag_LeftMouseClickable | (wash.a > 0 ? UI_Flag_DrawBackground : 0));
    UI_Interaction pick = UI_InteractionFromBlock(button);
    UI_Parent(button) {
        UI_SetNextFont(m->detail);
        Prog__Label(label, UI_TextContent(), row, 0, theme->text, 0);
        Prog__SmallIcon(Icon_ChevronDown, chevron, row, theme->textDim, 0.5f, m);
    }
    if (pick.clicked) {
        Prog_QueueCommand(state, Prog_CommandKind_InspectorAudioFormatMenu, 0, 0, pick.clickOrder)->at = (UI_Vec2){ button->rect.x0, button->rect.y1 + floorf(2.4f * s + 0.5f) };
    }
    if (pick.hot) Prog__PopupTooltip(state, Tr("The format Convert Audio converts to."));
    return width;
}

// Convert Audio on one line, `room` wide, for the inspector's footer or under its list: the format, the folder beside the files it goes into,
// typed in as a tag is, and the button that converts them, last, after everything it takes, which for a folder's or a selection's files says it
// takes all of them. In less room the labels go, the folder's first.
function void Prog__ConvertLine(Prog_State *state, f32 room, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, row = floorf(20.8f * s + 0.5f);
    b32 all = state->bulk.count && state->currentPanel == state->activePanel;
    String toLabel = Tr("Convert to"), nameLabel = Tr("Folder name"), convert = all ? Tr("Convert All") : Tr("Convert");
    // Never the format the file is in already.
    u32 format = Prog__InspectorConvertFormat(state);
    f32 toWidth = R_TextWidth(m->detail, toLabel) + m->gap, nameWidth = R_TextWidth(m->detail, nameLabel) + m->gap, button = Prog__ActionButtonWidth(convert, m);
    f32 fixed = Prog__ConvertFormatButton(state, format, 0, m) + m->gap + floorf(64.0f * s + 0.5f) + m->gap + button;
    b32 names = room >= fixed + toWidth + nameWidth, says = room >= fixed + toWidth;
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *line = Prog__Box(UI_Pixels(room), UI_Pixels(height), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(line) {
        if (says) {
            UI_SetNextFont(m->detail);
            Prog__Label(toLabel, UI_Pixels(toWidth), row, 0, theme->textDim, 0);
        }
        f32 used = Prog__ConvertFormatButton(state, format, row, m) + (says ? toWidth : 0) + (names ? nameWidth : 0) + 2 * m->gap + button;
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        if (names) {
            UI_SetNextFont(m->detail);
            Prog__Label(nameLabel, UI_Pixels(nameWidth), row, 0, theme->textDim, 0);
        }
        String into = Prog_AudioFolder(format, StrMake((const char *)state->audioFolder, state->audioFolderLength));
        Prog__TagField(state, Prog_TagFieldFolder, into, false, false, MaxF32(0, room - used), row, 0, m);
        if (UI->hotKey == UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorTag/%u", (u32)Prog_TagFieldFolder))) {
            Prog__PopupTooltip(state, Tr("The folder beside the file that the converted audio goes into."));
        }
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        UI_Interaction go = Prog__ActionButton(S("InspectorConvert"), convert, true, m);
        if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_ConvertAudio, 0, 0, go.clickOrder);
    }
}

function void Prog__InspectorDetails(Prog_State *state, const Prog_Entry *entry, f32 paneWidth, f32 paneHeight, f32 under, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // It opens under the toolbar, whose name and button stay in sight over it, as a menu does: fading in while its rows spread from a little closer together.
    if (!state->inspectorDetails) return;
    UI_Key reveal = UI_KeyFromStr(0, S("InspectorDetailsReveal"));
    f32 opacity = Prog__FadeIn(reveal);
    f32 s = m->scale, row = floorf(20.8f * s * Prog__PopupGrow(reveal) + 0.5f), margin = floorf(9.6f * s + 0.5f);
    f32 width = floorf(MinF32(MaxF32(paneWidth - 2 * margin, 244.0f * s), 358.4f * s) + 0.5f);
    f32 top = floorf(3.2f * s + 0.5f), bottom = floorf(6.4f * s + 0.5f), left = floorf(13.6f * s + 0.5f), right = floorf(12.8f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    Arena *frame = &state->frameArena;
    b32 folder = entry->file.kind == P_FileKind_Directory;
    String path = P_NativePath(frame, Prog_JoinPath(frame, state->directory.path, entry->file.name));
    String none = S("--");
    String size = folder ? (entry->measured ? Prog_FormatSize(frame, entry->bytes) : none) : Prog_FormatSize(frame, entry->file.size);
    String created = entry->file.createdTimeUnix ? P_FormatFileTime(frame, entry->file.createdTimeUnix) : none;
    String labels[24], values[24];
    u8 tags[24] = {0};
    u32 count = 0;
    labels[count] = Tr("Path"), values[count++] = path;
    labels[count] = Tr("Type"), values[count++] = Prog_Tr(entry->type);
    labels[count] = Tr("Size"), values[count++] = size;
    if (folder) {
        labels[count] = Tr("Subfolders"), values[count++] = entry->measured && entry->folders ? StrFormat(frame, "%" PRIu64, entry->folders) : none;
        labels[count] = Tr("Subfiles"), values[count++] = entry->measured && entry->files ? StrFormat(frame, "%" PRIu64, entry->files) : none;
    }
    labels[count] = Tr("Created"), values[count++] = created;
    labels[count] = Tr("Modified"), values[count++] = Prog_EntryModified(frame, entry);
    // A file with more than one name, each a hard link to the same data, once its preview has counted them.
    if (!folder && state->previewLinks > 1 && !Prog_PreviewComing(state)) labels[count] = Tr("Hard links"), values[count++] = StrFormat(frame, "%u", state->previewLinks);
    // A picture's size in pixels, once it is read; a video's is among its details.
    // Not the picture kept up from the item before while this one's is read.
    // A PDF's page has a size in points, not pixels, so it has none.
    b32 pictured = state->previewImage && !Prog_PreviewComing(state) && !state->previewWaveform && !state->pdf.pageCount && !Prog_IsVideo(entry->file.name) && state->previewImageWidth > 0;
    if (pictured) labels[count] = Tr("Dimensions"), values[count++] = StrFormat(frame, "%d \u00D7 %d", state->previewImageWidth, state->previewImageHeight);
    // An audio or video file's details, once its preview has read them.
    for (u64 at = 0; state->previewMedia.length && at < state->previewMedia.length && count < CArrayCount(labels);) {
        Index end = StrIndexChar(StrFrom(state->previewMedia, at), '\n', SSF_CountOnFail);
        String line = StrFromTo(state->previewMedia, at, (i64)(at + end.value));
        at += end.value + 1;
        Index tab = StrIndexChar(line, '\t', SSF_None);
        if (tab.exists) labels[count] = Prog_Tr(StrFromTo(line, 0, (i64)tab.value)), values[count++] = StrFrom(line, tab.value + 1);
    }
    // An audio file's tags, which a click types in where FFmpeg can write them; or those several share, those selected or the folder's, in
    // place of the one file's, with "Mixed" for a tag they differ in, but for the title and the track, which are each file's own.
    b32 tools = Prog__HasFfmpeg(state) && !Prog_Distant(state);
    b32 bulk = tools && state->bulk.count && state->currentPanel == state->activePanel;
    b32 editable = tools && !bulk && state->previewTags.read;
    for (u32 t = 0; editable && t < Prog_AudioTagCount && count < CArrayCount(labels); ++t) {
        tags[count] = (u8)(t + 1);
        labels[count] = Prog_Tr(Prog_AudioTagLabels[t]), values[count++] = state->previewTags.values[t].length ? state->previewTags.values[t] : none;
    }
    String mixed = Tr("Mixed");
    if (bulk && count < CArrayCount(labels)) labels[count] = Tr("Audio files"), values[count++] = StrFormat(frame, "%" PRIu64, state->bulk.count);
    for (u32 t = 0; bulk && t < Prog_AudioTagCount && count < CArrayCount(labels); ++t) {
        if (StrIsEqual(Prog_AudioTagKeys[t], S("title")) || StrIsEqual(Prog_AudioTagKeys[t], S("track"))) continue;
        tags[count] = (u8)(Prog_TagFieldBulk + t);
        labels[count] = Prog_Tr(Prog_AudioTagLabels[t]);
        values[count++] = (state->bulk.mixed & (1u << t)) ? mixed : state->bulk.values[t].length ? state->bulk.values[t] : none;
    }
    // Under them, their shared cover; converting them is under the inspector's list, or in its footer.
    f32 coverSide = 3 * row, extra = bulk ? coverSide + top : 0;
    // In a pane too short for all of it, it stops short of the pane's bottom and scrolls.
    f32 whole = (f32)count * row + extra + top + bottom, height = MinF32(whole, MaxF32(row, paneHeight - under - margin));
    b32 scrolls = height < whole;
    UI_SetNextOpacity(opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ paneWidth - width - margin, under });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorDetails")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable | (scrolls ? UI_Flag_Scrollable : 0));
    UI_Parent(card) {
        {
            Prog__Spacer(UI_Flex(), UI_Pixels(top));
            for (u32 i = 0; i < count; ++i) {
                UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(labels[i], UI_TextContent(), row, 0, theme->text, 0);
                    Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
                    // A value too long for the card ends in an ellipsis, and the path is cut in its middle, keeping its last folders.
                    f32 room = width - left - right - m->gap - R_TextWidth(m->detail, labels[i]);
                    if (tags[i]) {
                        u32 tag = tags[i] >= Prog_TagFieldBulk ? tags[i] - (u32)Prog_TagFieldBulk : tags[i] - 1u;
                        u32 cut = tags[i] >= Prog_TagFieldBulk ? state->bulk.cut & ~state->bulk.mixed : state->previewTags.cut;
                        Prog__TagField(state, tags[i], values[i], values[i].value == none.value || values[i].value == mixed.value, (cut >> tag) & 1, room, row, 1, m);
                    } else {
                        // A click copies the whole value, the path's too, though it shows cut; it lights under the pointer to say so.
                        String shown = i == 0 ? Prog__EllipsizeMiddle(frame, m->detail, values[i], room) : Prog__Ellipsize(frame, m->detail, values[i], room);
                        UI_Key valueKey = UI_KeyFromStr(0, StrFormat(frame, "InspectorDetail/%u", i));
                        b32 copies = values[i].value != none.value, lit = copies && UI->hotKey == valueKey;
                        // As wide as its text, so that what lights under the pointer is the value, not the row.
                        f32 pad = floorf(4.0f * s + 0.5f);
                        Prog__Spacer(UI_Flex(), UI_Pixels(row));
                        UI_SetNextPrefWidth(UI_Pixels(R_TextWidth(m->detail, shown) + pad));
                        UI_SetNextPrefHeight(UI_Pixels(row));
                        UI_SetNextChildrenPadding((UI_Padding){ pad, 0, 0, 0 });
                        UI_SetNextFont(m->detail);
                        UI_SetNextTextAlignment((UI_Vec2){ 1, 0.5f });
                        UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
                        UI_SetNextColors((UI_Colors){ .background = lit ? theme->hover : (R_Color){0}, .text = lit ? theme->text : theme->textDim });
                        UI_SetNextText(shown);
                        UI_Interaction copy = UI_InteractionFromBlock(UI_AddBlockFromKey(valueKey, UI_Flag_DrawText | UI_Flag_DrawBackground | (copies ? UI_Flag_LeftMouseClickable : 0)));
                        if (copy.clicked && copies) {
                            // One too long for it is cut where a character starts, not inside one.
                            state->detailCopyLength = (u32)Prog_CutUtf8(values[i], sizeof(state->detailCopy)).length;
                            MemCopy(state->detailCopy, values[i].value, state->detailCopyLength);
                            Prog_QueueCommand(state, Prog_CommandKind_InspectorCopyDetail, 0, 0, copy.clickOrder);
                        }
                        if (lit) Prog__PopupTooltip(state, Tr("Click to copy."));
                    }
                }
            }
            // The files' cover, the first one's among them, which a picture dropped on gives to all that take one.
            if (bulk) {
                Prog__Spacer(UI_Flex(), UI_Pixels(top));
                UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(coverSide), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__InspectorCover(state, state->bulkCover, true, coverSide, m);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(coverSide));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                        UI_SetNextFont(m->detail);
                        Prog__Label(StrFormat(frame, TrF("Covers: %u of %u"), (u32)state->bulk.covered, (u32)state->bulk.count), UI_Flex(), row, 0, theme->text, 0);
                        UI_SetNextFont(m->detail);
                        Prog__Label(state->bulk.coverable ? Tr("Click or drop a picture for all") : Tr("Their format takes no cover"), UI_Flex(), row, 0, theme->textDim, 0);
                    }
                    // Their covers saved as pictures beside them, one for each that differs.
                    if (state->bulk.covered) {
                        line->props.childrenAlignment = (UI_Vec2){ 0, 0.5f };
                        UI_Interaction save = Prog__ActionButton(S("InspectorSaveCovers"), Tr("Save Covers"), true, m);
                        if (save.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorSaveCover, 1, 0, save.clickOrder);
                        if (save.hot) Prog__PopupTooltip(state, Tr("Save the covers as pictures beside the files, one for each cover that differs."));
                    }
                }
            }
        }
    }
    UI_SetNextOpacity(opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ paneWidth - width - margin, under });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// Makes the inspector's panel of panel `owner` (an id) current, with its own block keys, and returns its index; UINT32_MAX while there is none.
// Prog__LeaveInspectorPanel puts the owner and its keys back.
function u32 Prog__EnterInspectorPanel(Prog_State *state, u64 owner)
{
    u32 inner = Prog_InspectorPanel(state, owner, false);
    if (inner == UINT32_MAX) return inner;
    Prog__UsePanel(state, inner);
    UI->keySeed = Prog_PanelKeySeed(state->panels[inner].id);
    return inner;
}

function void Prog__LeaveInspectorPanel(Prog_State *state, u64 owner)
{
    Prog__UsePanel(state, Prog_PanelIndex(state, owner));
    UI->keySeed = Prog_PanelKeySeed(owner);
}

// What the inspector says over an archive's list: what it holds in all, then its own size, `packed`, and how much of its contents' size the
// packing saves.
function String Prog_ArchiveSummary(Arena *arena, P_DirectoryTotals totals, u64 packed)
{
    String size = Prog_FormatSize(arena, packed);
    u64 items = totals.folders + totals.files;
    if (!totals.complete) return StrFormat(arena, TrN(items, "Over %S item, packed to %S", "Over %S items, packed to %S"), Prog__FormatCount(arena, items), size);
    StrBuilder text = {0};
    if (totals.folders) StrBuildFormat(arena, &text, TrN(totals.folders, "%S folder", "%S folders"), Prog__FormatCount(arena, totals.folders));
    if (totals.folders) StrBuildStr(arena, &text, S(", "));
    StrBuildFormat(arena, &text, TrN(totals.files, "%S file, %S, packed to %S", "%S files, %S, packed to %S"), Prog__FormatCount(arena, totals.files),
                   Prog_FormatSize(arena, totals.bytes), size);
    u32 saved = totals.bytes > packed ? (u32)((f64)(totals.bytes - packed) * 100.0 / (f64)totals.bytes + 0.5) : 0;
    StrBuildChar(arena, &text, ' ');
    if (saved) StrBuildFormat(arena, &text, TrF("(%u%% smaller)"), saved);
    else StrBuildStr(arena, &text, Tr("(no smaller)"));
    return text.buffer;
}

// A folder in the inspector: the list of the inspector's panel, worked as a panel's, with its column titles in Details and its status bar under it.
function void Prog__InspectorList(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u64 owner = state->panels[state->currentPanel].id;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFolder")), UI_Flag_Clip);
    R_Rect rect = body->rect;
    u32 inner = Prog__EnterInspectorPanel(state, owner);
    if (inner == UINT32_MAX) {
        UI_Parent(body) Prog__Label(Tr("Loading..."), UI_Flex(), m->row, 0, theme->textDim, 0.5f);
        return;
    }
    {
        state->panelRect = rect;
        if (UI__Contains(rect, UI->mouse)) state->pointerPanel = state->panels[inner].id;
        Prog_Columns columns = Prog__Columns(state, m->scale, rect.x1 - rect.x0 - 2 * m->inset - (state->listScrolls ? Prog__ScrollGutter(m) : 0));
        UI_Parent(body) {
            UI_Block *column = Prog__Box(UI_Flex(), UI_Flex(), UI_Layout_Vertical, theme->background, 0);
            UI_Parent(column) {
                if (Prog_ZoomView(state->zoom) == Prog_View_Details) {
                    Prog__Header(state, &columns, m);
                    Prog__Box(UI_Flex(), UI_Pixels(floorf(4.8f * m->scale + 0.5f)), UI_Layout_Horizontal, theme->background, 0);
                }
                Prog__List(state, &columns, m);
            }
            if (state->showStatusBar || state->filtering || state->filter.length) Prog__StatusBar(state, m);
        }
    }
    Prog__LeaveInspectorPanel(state, owner);
}

// The inspector's filter box at its footer's left: what it holds with buttons to keep it and to clear it, or while empty and idle `prompt`.
function void Prog__InspectorFilterBox(Prog_State *state, String prompt, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 radius = floorf(10.4f * m->scale + 0.5f), inset = floorf(2.4f * m->scale + 0.5f);
    b32 active = state->inspectorFiltering || state->inspectorFilter.length;
    UI_SetNextPrefWidth(UI_Pixels(floorf(m->line * 15.3f) + floorf(6.4f * m->scale + 0.5f) + radius));
    UI_SetNextPrefHeight(UI_Pixels(m->pill + radius));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
    UI_SetNextChildrenPadding(active ? (UI_Padding){ radius, inset, m->gap, 0 } : (UI_Padding){ m->gap + radius, 0, m->gap, 0 });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->panel, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFilterBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Interaction interaction = UI_InteractionFromBlock(box);
    state->inspectorFilterRect = box->rect;
    if (interaction.pressed) Prog_QueueCommand(state, Prog_CommandKind_InspectorStartFilter, 1, 0, interaction.pressOrder);
    UI_Parent(box) {
        if (active) {
            f32 tall = m->pill - inset;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(tall + radius));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
            UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, 0, 0 });
            UI_SetNextCornerRadius(floorf(8.0f * m->scale + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->inner });
            UI_Block *well = UI_AddBlock(UI_Flag_DrawBackground);
            UI_Parent(well) {
                Prog__SearchIcon(m->iconSlot - m->gap, tall, state->inspectorFilter.length ? theme->text : theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_Block *field = UI_AddBlock(UI_Flag_Clip);
                UI_Parent(field) Prog__EditContents(&state->inspectorFilter, floorf(m->gap * 0.5f), floorf((tall - m->line) * 0.5f), state->inspectorFiltering, m);
            }
            UI_Block *buttons = Prog__Box(UI_Fill(), UI_Pixels(tall), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(buttons) {
                // Text finds or filters, lit while it filters; finding goes back and on, and filtering is kept while it is typed.
                if (!state->previewHex) Prog__PillButton(state, S("InspectorFilterMode"), Icon_Funnel, Prog_CommandKind_InspectorToggleFind, !state->inspectorFind, m);
                if (state->inspectorFind && !state->previewHex) {
                    Prog__PillButton(state, S("InspectorFindPrev"), Icon_ChevronUp, Prog_CommandKind_InspectorFindPrev, false, m);
                    Prog__PillButton(state, S("InspectorFindNext"), Icon_ChevronDown, Prog_CommandKind_InspectorApplyFilter, false, m);
                } else if (state->inspectorFiltering) {
                    Prog__PillButton(state, S("InspectorFilterApply"), Icon_Check, Prog_CommandKind_InspectorApplyFilter, false, m);
                }
                Prog__PillButton(state, S("InspectorFilterRemove"), Icon_X, Prog_CommandKind_InspectorRemoveFilter, false, m);
            }
        } else {
            Prog__SearchIcon(m->iconSlot - m->gap, m->pill, theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
            Prog__Label(prompt, UI_Flex(), m->pill, m->gap * 0.5f, theme->textDim, 0);
        }
    }
}

// The model's axes in the view's lower left corner, as Blender and Herta show them: a short line to a dot for each, its letter beyond it, the
// farthest drawn first. They are the file's own, so that a Z-up file's Z points up. `rows` turns the view's Y-up space to the view.
function void Prog__ModelAxes(Prog_State *state, f32 width, f32 height, const f32 rows[3][3], const Prog_Metrics *m)
{
    local_persist const String names[3] = { SInit("X"), SInit("Y"), SInit("Z") };
    local_persist const u32 colors[3] = { 0xD57B7F, 0x83B993, 0x7C9ED5 };
    f32 s = m->scale, length = floorf(16.0f * s + 0.5f), dot = MaxF32(2, floorf(4.0f * s + 0.5f)), stroke = MaxF32(1, 1.5f * s), gap = floorf(3.0f * s + 0.5f);
    // Each axis in the view's Y-up space: a Z-up file's Y is the view's -Z and its Z the view's Y.
    f32 axes[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    if (state->model.zUp) axes[1][1] = 0, axes[1][2] = -1, axes[2][1] = 1, axes[2][2] = 0;
    f32 tips[3][3];
    for (u32 a = 0; a < 3; ++a) for (u32 r = 0; r < 3; ++r) tips[a][r] = rows[r][0] * axes[a][0] + rows[r][1] * axes[a][1] + rows[r][2] * axes[a][2];
    // Room for the letters whichever way the axes point, as far as one pointing straight left or down reaches, so that the axes line up with
    // the left edge of the details below and keep their place as they turn.
    f32 letters = MaxF32(R_TextWidth(m->detail, names[0]), MaxF32(R_TextWidth(m->detail, names[1]), R_TextWidth(m->detail, names[2])));
    f32 ox = length + gap + letters, oy = height - (length + gap + m->line);
    if (ox > width || oy < 0) return;
    u32 order[3] = { 0, 1, 2 };
    for (u32 i = 0; i < 3; ++i) for (u32 j = i + 1; j < 3; ++j) if (tips[order[j]][2] < tips[order[i]][2]) { u32 swap = order[i]; order[i] = order[j]; order[j] = swap; }
    for (u32 i = 0; i < 3; ++i) {
        u32 a = order[i];
        R_Color color = Prog__HexColor(colors[a]);
        f32 dx = tips[a][0] * length, dy = -tips[a][1] * length, reach = sqrtf(dx * dx + dy * dy);
        // The line in a block around it, from its corner nearest the view's top left.
        f32 left = ox + MinF32(dx, 0) - stroke, top = oy + MinF32(dy, 0) - stroke;
        UI_SetNextFloatingOffset((UI_Vec2){ left, top });
        UI_SetNextPrefWidth(UI_Pixels(fabsf(dx) + 2 * stroke));
        UI_SetNextPrefHeight(UI_Pixels(fabsf(dy) + 2 * stroke));
        UI_SetNextLine((UI_Vec2){ ox - left, oy - top }, (UI_Vec2){ ox + dx - left, oy + dy - top }, stroke);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawLine);
        UI_SetNextFloatingOffset((UI_Vec2){ ox + dx - dot * 0.5f, oy + dy - dot * 0.5f });
        UI_SetNextPrefWidth(UI_Pixels(dot));
        UI_SetNextPrefHeight(UI_Pixels(dot));
        UI_SetNextCornerRadius(dot * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        // The letter past the tip, along the axis, or above the middle when the axis points at the view.
        f32 ux = reach > 0.5f ? dx / reach : 0, uy = reach > 0.5f ? dy / reach : -1, letter = R_TextWidth(m->detail, names[a]);
        f32 away = reach + gap + (fabsf(ux) * letter + fabsf(uy) * m->line) * 0.5f;
        UI_SetNextFloatingOffset((UI_Vec2){ floorf(ox + ux * away - letter * 0.5f), floorf(oy + uy * away - m->line * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(letter));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextFont(m->detail);
        UI_SetNextColors((UI_Colors){ .text = color });
        UI_SetNextText(names[a]);
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
    }
}

// The model's parts to draw, with the see-through ones from the farthest to the nearest as `toward`, the view's depth row, sees them:
// each one's triangles written in that order over its indices, and the parts themselves in the order of their triangles' average depth.
function const R_MeshPart *Prog__ModelOrder(Prog_State *state, const f32 toward[4])
{
    Prog_ModelView *model = &state->model;
    if (!model->seeTriangles) return model->parts;
    Arena *frame = &state->frameArena;
    R_MeshPart *parts = ArenaPushArrayNoZero(frame, model->partCount, R_MeshPart);
    MemCopy(parts, model->parts, model->partCount * sizeof(R_MeshPart));
    f32 *depth = ArenaPushArrayNoZero(frame, model->partCount, f32);
    u32 *sorted = ArenaPushArrayNoZero(frame, model->seeTriangles * 3, u32);
    for (u32 i = 0, at = 0; i < model->partCount; ++i) {
        u64 count = model->parts[i].count / 3;
        depth[i] = 0;
        if (!model->parts[i].blend || !count) continue;
        Scratch scratch = GetScratchEx(frame);
        f32 *keys = ArenaPushArrayNoZero(scratch.arena, count, f32);
        u32 *order = ArenaPushArrayNoZero(scratch.arena, count, u32);
        for (u64 t = 0; t < count; ++t) {
            const f32 *middle = model->seeMiddles + (u64)(at + t) * 3;
            keys[t] = toward[0] * middle[0] + toward[1] * middle[1] + toward[2] * middle[2];
            depth[i] += keys[t] / (f32)count;
            order[t] = (u32)t;
        }
        Prog_SortByKey(scratch.arena, keys, order, count);
        u32 *out = sorted + (u64)at * 3;
        for (u64 t = 0; t < count; ++t) MemCopy(out + t * 3, model->seeIndices + (u64)(at + order[t]) * 3, 12);
        R_MeshIndices(model->mesh, model->parts[i].first, out, count * 3);
        ReleaseScratch(scratch);
        at += (u32)count;
    }
    // The see-through parts among themselves, farthest first, in the places they had in the list; the solid ones stay.
    u32 *see = ArenaPushArrayNoZero(frame, model->partCount, u32);
    f32 *keys = ArenaPushArrayNoZero(frame, model->partCount, f32);
    u32 seeCount = 0;
    for (u32 i = 0; i < model->partCount; ++i) if (model->parts[i].blend) keys[i] = depth[i], see[seeCount++] = i;
    u32 *places = ArenaPushArrayNoZero(frame, Max(seeCount, 1u), u32);
    MemCopy(places, see, seeCount * 4);
    Prog_SortByKey(frame, keys, see, seeCount);
    for (u32 k = 0; k < seeCount; ++k) parts[places[k]] = model->parts[see[k]];
    return parts;
}

// A 3D model on the GPU, `height` tall above its details: dragging turns it about its up axis and tips it toward the view, the wheel zooms,
// and a double click puts it back as it first showed. It is drawn into a texture of the view's size whenever the view or the size changes.
function void Prog__InspectorModel(Prog_State *state, f32 height, const Prog_Metrics *m)
{
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorModel")), UI_Flag_Clip | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction drag = UI_InteractionFromBlock(view);
    if (drag.pressed) state->model.dragFrom = UI->mouse;
    if (drag.pressed && drag.pressCount == 2) state->model.yaw = 0.5235988f, state->model.pitch = 0.3490659f, state->model.zoom = 1;
    if (drag.active && drag.isDragging) {
        // A view's width of dragging turns it about once around.
        f32 turn = 6.2831853f / MaxF32(view->rect.x1 - view->rect.x0, 1);
        state->model.yaw -= (UI->mouse.x - state->model.dragFrom.x) * turn;
        state->model.pitch = MinF32(MaxF32(state->model.pitch + (UI->mouse.y - state->model.dragFrom.y) * turn, -1.5533f), 1.5533f);
        state->model.dragFrom = UI->mouse;
    }
    i32 notches = Prog__WheelNotches(view);
    if (notches) state->model.zoom = MinF32(MaxF32(state->model.zoom * powf(1.15f, (f32)notches), 0.2f), 20.0f);
    // What is shown eases to the turn and zoom asked for, as the RAD Debugger's views do, the zoom by its ratio; a new model starts there.
    if (state->model.shownZoom <= 0) {
        state->model.shownYaw = state->model.yaw, state->model.shownPitch = state->model.pitch, state->model.shownZoom = state->model.zoom;
    } else {
        state->model.shownYaw = UI_Approach(state->model.shownYaw, state->model.yaw, 0.0005f);
        state->model.shownPitch = UI_Approach(state->model.shownPitch, state->model.pitch, 0.0005f);
        state->model.shownZoom = expf(UI_Approach(logf(state->model.shownZoom), logf(state->model.zoom), 0.0005f));
    }
    i32 width = (i32)(view->rect.x1 - view->rect.x0), tall = (i32)(view->rect.y1 - view->rect.y0);
    // A view new this frame has no size yet.
    if (width <= 0 || tall <= 0) {
        UI_KeepAnimating();
        return;
    }
    if (width != state->model.textureWidth || tall != state->model.textureHeight) {
        R_TextureRelease(state->model.texture);
        state->model.texture = R_TexturePremultiplied(R_TextureCreateRGBA(width, tall, NULL));
        state->model.textureWidth = width, state->model.textureHeight = tall;
        state->model.stale = true;
    }
    f32 now[3] = { state->model.shownYaw, state->model.shownPitch, state->model.shownZoom };
    if (state->model.stale || MemCompare(now, state->model.drawn, sizeof(now))) {
        // Centered, turned about Y, tipped about X, and scaled so that its bounds fill 88% of the shorter side; depth is not zoomed, so that
        // it stays within the view space's -1 to 1.
        f32 cy = cosf(now[0]), sy = sinf(now[0]), cp = cosf(now[1]), sp = sinf(now[1]);
        f32 fit = 0.88f / state->model.radius, s = fit * now[2];
        f32 r[3][3] = { { cy, 0, -sy }, { -sp * sy, cp, -sp * cy }, { cp * sy, sp, cp * cy } };
        f32 rows[3][4];
        for (u32 i = 0; i < 3; ++i) {
            f32 scale = i == 2 ? fit : s;
            for (u32 k = 0; k < 3; ++k) rows[i][k] = r[i][k] * scale;
            rows[i][3] = -(rows[i][0] * state->model.center[0] + rows[i][1] * state->model.center[1] + rows[i][2] * state->model.center[2]);
        }
        f32 matrix[16] = { rows[0][0], rows[1][0], rows[2][0], 0, rows[0][1], rows[1][1], rows[2][1], 0, rows[0][2], rows[1][2], rows[2][2], 0, rows[0][3], rows[1][3], rows[2][3], 1 };
        MemCopy(state->model.turn, r, sizeof(r));
        R_MeshDraw(state->model.mesh, state->model.texture, width, tall, matrix, Prog__ModelOrder(state, rows[2]), state->model.partCount);
        MemCopy(state->model.drawn, now, sizeof(now));
        state->model.stale = false;
    }
    UI_Parent(view) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels((f32)width));
        UI_SetNextPrefHeight(UI_Pixels((f32)tall));
        UI_SetNextImage(state->model.texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ (f32)width, (f32)tall }, (R_Color){ 1, 1, 1, 1 });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
        Prog__ModelAxes(state, (f32)width, (f32)tall, state->model.turn, m);
    }
    (void)m;
}

// A PDF's pages one below another, each as wide as the view, scrolled by the wheel and the scroll bar. The pages in sight are drawn at that
// width, one at a time, the first from the preview's picture until then, and one not drawn yet shows blank until it comes.
function void Prog__InspectorPdf(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, left = floorf(10.4f * s + 0.5f), right = floorf(18.4f * s + 0.5f), gap = floorf(9.6f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ left, gap, right, 0 });
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorPdf")), UI_Flag_Clip | UI_Flag_Scrollable);
    if (state->inspectorResetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->inspectorResetScroll = false;
    }
    if (!UI->animate) view->scrollShown = view->scrollOffset;
    UI_LimitScrollEase(view);
    // A view new this frame has no size yet, so its pages come in the next.
    if (view->rect.y1 <= view->rect.y0) UI_KeepAnimating();
    f32 width = floorf(MaxF32(1, view->rect.x1 - view->rect.x0 - left - right));
    f32 from = MinF32(view->scrollOffset.y, view->scrollShown.y) - gap, to = MaxF32(view->scrollOffset.y, view->scrollShown.y) + (view->rect.y1 - view->rect.y0);
    u32 wanted = UINT32_MAX;
    f32 at = 0, skipped = 0;
    UI_Parent(view) {
        for (u32 i = 0; i < state->pdf.pageCount; ++i) {
            f32 height = floorf(width * state->pdf.sizes[2 * i + 1] / MaxF32(1, state->pdf.sizes[2 * i]) + 0.5f);
            if (at + height < from || at > to) {
                skipped += height + gap;
                at += height + gap;
                continue;
            }
            if (skipped > 0) Prog__Spacer(UI_Pixels(width), UI_Pixels(skipped));
            skipped = 0;
            Prog_PdfPage *drawn = NULL;
            for (u32 d = 0; d < Prog_PdfDrawn && !drawn; ++d) if (state->pdf.drawn[d].texture.u64[0] && state->pdf.drawn[d].page == i) drawn = &state->pdf.drawn[d];
            if (drawn) drawn->used = UI->frameIndex;
            // Drawn again once the view is a tenth wider or narrower than the page was drawn for.
            // Not while the inspector slides, whose widths on the way would each be drawn for nothing.
            if ((!drawn || fabsf((f32)drawn->width - width) > width * 0.1f) && wanted == UINT32_MAX && !state->inspectorSliding) wanted = i;
            R_TextureHandle texture = drawn ? drawn->texture : i == 0 && state->previewPicture ? state->previewTexture : (R_TextureHandle){0};
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(height));
            if (texture.u64[0]) {
                UI_SetNextImage(texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ width, height }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                UI_SetNextColors((UI_Colors){ .background = (R_Color){ 1, 1, 1, 1 } });
                UI_AddBlock(UI_Flag_DrawBackground);
            }
            Prog__Spacer(UI_Pixels(width), UI_Pixels(gap));
            at += height + gap;
        }
        if (skipped > 0) Prog__Spacer(UI_Pixels(width), UI_Pixels(skipped));
    }
    if (wanted != UINT32_MAX && !state->pdf.job && view->rect.y1 > view->rect.y0) {
        P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
        input->kind = Prog_JobKind_PdfPage;
        input->panel = Prog__PanelId(state);
        input->path = StrCopy(&job->arena, state->previewPath);
        input->copy = StrCopy(&job->arena, state->previewCopy);
        input->offset = wanted;
        input->size = (u64)width;
        job->input = input;
        state->pdf.job = job;
        P_JobSubmit(job);
    }
    (void)theme;
    Prog__ScrollBar(view, floorf(m->row * 3), S("InspectorPdf"), 1, m);
}

// A video's controls, as a phone's player has them, in a frosted bar: Play or Pause, the time it is at, how far it has played, which a press
// or a drag seeks along, its length, and its speaker, the buttons round as the bar is. Under the picture where the room has space for them
// below it, where they always show; else over the picture's bottom, showing while the pointer moves over the picture and for two seconds
// after, and while the video is not playing, fading in and out. `x`, `y` are where the picture is in the room the block being built is,
// `shownWidth` by `shownHeight` its size there.
// The speaker turns the sound off and on; under the pointer, as Sonora's, a slider rises over it, which a press or a drag sets how loud by,
// and the wheel over either turns it up and down, a twentieth a notch, which turns the sound on.
function void Prog__VideoControls(Prog_State *state, UI_Block *view, f32 x, f32 y, f32 shownWidth, f32 shownHeight, f32 roomWidth, f32 roomHeight,
                                  const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, side = Prog__ToolbarButtonHeight(m), pad = floorf(6.0f * s + 0.5f), gap = floorf(10.0f * s + 0.5f);
    f32 height = side + 2 * pad, width = MinF32(roomWidth, MinF32(floorf(560.0f * s + 0.5f), MaxF32(floorf(300.0f * s + 0.5f), shownWidth - 2 * gap)));
    f32 left = UI__Clamp(floorf(x + (shownWidth - width) * 0.5f), 0, MaxF32(0, roomWidth - width));
    b32 below = roomHeight - (y + shownHeight) >= height + gap;
    f32 top = below ? y + shownHeight + gap : y + shownHeight - height - gap;
    u64 hash = MapHashBytes(state->previewPath.value, state->previewPath.length), now = UI->nowMicroseconds;
    b32 mine = (state->playerJob || state->videoJob) && state->playerHash == hash, playing = mine && state->videoJob && !state->videoPaused;
    b32 framed = state->videoTexture.u64[0] && state->videoHash == hash;
    // How loud, and whether the slider is open: while the pointer is over the speaker, the slider or the way between them, or drags it.
    UI_Key speakerKey = UI_KeyFromStr(0, S("VideoMute")), zoneKey = UI_KeyFromStr(0, S("VideoVolumeZone")), sliderKey = UI_KeyFromStr(0, S("VideoVolume"));
    b32 volumeOpen = UI->hotKey == speakerKey || UI->hotKey == zoneKey || UI->hotKey == sliderKey || UI->activeKey == sliderKey;
    u32 level = state->volumeDragging ? state->volumeDragged : state->videoUnmuted ? state->audioVolume : 0;
    atomic_store(&state->playerVolume, level);
    // Over the picture, they show while the pointer moves over it and a little after.
    b32 over = UI->mouseKnown && UI__Contains(view->rect, UI->mouse);
    b32 moved = over && (UI->mouse.x != state->videoPointer.x || UI->mouse.y != state->videoPointer.y);
    if (moved) state->videoPointerAt = now;
    state->videoPointer = UI->mouse;
    // The small pictures over the bar are read as the pointer moves over the video, so that they are there once it comes to the bar.
    f64 length = MaxF64(state->previewSeconds * 1000, 1);
    UI_Key seekKey = UI_KeyFromStr(0, S("VideoSeek"));
    UI_Block *seekBlock = UI__Find(seekKey);
    b32 pointing = seekBlock && (UI->hotKey == seekKey || UI->activeKey == seekKey);
    f32 seekWidth = seekBlock ? MaxF32(1, seekBlock->rect.x1 - seekBlock->rect.x0) : 1, seekAt = seekBlock ? UI__Clamp((UI->mouse.x - seekBlock->rect.x0) / seekWidth, 0, 1) : 0;
    Prog_VideoStrip *strip = &state->strip;
    f64 share = state->previewSeconds / Prog_StripTiles;
    u32 tile = Min((u32)(seekAt * (f32)Prog_StripTiles), (u32)Prog_StripTiles - 1);
    if ((moved || strip->hash == hash) && state->previewSeconds > 0 && !Prog_Distant(state)) Prog__AskForStrip(state, hash, pointing ? tile : UINT32_MAX, now);
    if (strip->hash == hash) strip->frame = UI->frameIndex;
    UI_Key key = UI_KeyFromStr(0, S("VideoControls"));
    b32 wanted = below || !playing || state->scrubbing || volumeOpen || (over && now - Min(state->videoPointerAt, now) < 2000000);
    f32 opacity = UI_Steady(key, wanted ? 1.0f : 0.0f, 0.18f);
    if (opacity <= 0) return;
    // The box over the bar where the pointer is on it, with what is there in the video and the time; the time alone, as a tip, where there is no
    // room for it over the bar or nothing to show.
    f32 fit = floorf(176.0f * s + 0.5f) / (f32)Max(Max(state->previewImageWidth, state->previewImageHeight), 1), rimmed = floorf(4.0f * s + 0.5f);
    f32 peekWidth = floorf((f32)state->previewImageWidth * fit + 0.5f), peekHeight = floorf((f32)state->previewImageHeight * fit + 0.5f);
    f32 peekLabel = m->detail->lineHeight + floorf(4.0f * s + 0.5f), peekBoxHeight = rimmed + peekHeight + peekLabel, peekTop = top - floorf(8.0f * s + 0.5f) - peekBoxHeight;
    u32 shownTile = strip->hash == hash ? Prog_StripShown(strip->states, tile, share) : (u32)Prog_StripTiles;
    b32 peeking = pointing && peekTop >= 0 && strip->hash == hash && (shownTile < Prog_StripTiles || strip->coarse || strip->exact);
    f32 seekX = 0;
    u64 at = mine || framed ? state->videoClock : 0;
    UI_SetNextFloatingOffset((UI_Vec2){ left, top });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(floorf(height * 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill(), .border = theme->tabBorder });
    UI_Block *bar = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    f32 speakerX = 0;
    i32 notches = 0;
    UI_Parent(bar) {
        UI_Interaction play = Prog__TextButton(S("VideoPlay"), playing ? Icon_Pause : Icon_Play, m->icons, UI_Pixels(side), side, 0, theme->text, theme->text,
                                               theme->iconDisabled, true, m);
        UI->parent->last->props.cornerRadius = side * 0.5f;
        if (play.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorPlay, 0, 0, play.clickOrder);
        // The times either side of the bar, in room for the longer so that the bar keeps its place.
        String total = Prog__Clock(frame, (u64)length);
        f32 clock = ceilf(R_TextWidth(m->detail, total)) + 2 * floorf(8.0f * s + 0.5f);
        // While the bar is dragged, where it is dragged to.
        u64 shownAt = state->scrubbing && seekBlock ? (u64)((f64)seekAt * length) : Min(at, (u64)length);
        UI_SetNextFont(m->detail);
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        Prog__Label(Prog__Clock(frame, shownAt), UI_Pixels(clock), side, 0, theme->text, 0.5f);
        // How far it has played: the accent over a track, a knob where it is under the pointer; a press and a drag move it, and letting go
        // plays from there.
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(side));
        UI_Block *track = UI_AddBlockFromKey(seekKey, UI_Flag_LeftMouseClickable);
        UI_Interaction seek = UI_InteractionFromBlock(track);
        f32 trackWidth = MaxF32(1, track->rect.x1 - track->rect.x0), pointed = UI__Clamp((UI->mouse.x - track->rect.x0) / trackWidth, 0, 1);
        // How wide it is, is known only from the frame after its first.
        if (trackWidth <= 1) UI->animating = true;
        if (seek.pressed) state->scrubbing = true;
        b32 dropped = state->scrubbing && seek.released;
        if (dropped) Prog_QueueCommand(state, Prog_CommandKind_InspectorSeek, 0, 0, UINT64_MAX)->target = (u64)((f64)pointed * length);
        if (!seek.active) state->scrubbing = false;
        f32 along = state->scrubbing || dropped ? pointed : (f32)MinF64((f64)at / length, 1);
        UI_Parent(track) {
            f32 thick = MaxF32(3, floorf(4.0f * s + 0.5f)), knob = floorf(12.0f * s + 0.5f), filled = floorf(along * trackWidth + 0.5f);
            for (u32 layer = 0; layer < 2; ++layer) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((side - thick) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(layer ? filled : trackWidth));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
                if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            if (UI->hotKey == seekKey || seek.active) {
                UI_SetNextFloatingOffset((UI_Vec2){ filled - floorf(knob * 0.5f), floorf((side - knob) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(knob));
                UI_SetNextPrefHeight(UI_Pixels(knob));
                UI_SetNextCornerRadius(knob * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
        seekX = left + track->rect.x0 - bar->rect.x0 + pointed * trackWidth;
        if ((UI->hotKey == seekKey || seek.active) && !peeking) Prog__DescribeTooltip(state, Prog_CommandKind_None, Prog__Clock(frame, (u64)((f64)pointed * length)));
        UI_SetNextFont(m->detail);
        Prog__Label(total, UI_Pixels(clock), side, 0, theme->textDim, 0.5f);
        String speaker = !level ? Icon_VolumeX : level < 34 ? Icon_Volume : level < 67 ? Icon_Volume1 : Icon_Volume2;
        UI_Interaction mute = Prog__TextButton(S("VideoMute"), speaker, m->icons, UI_Pixels(side), side, 0, theme->text, theme->text, theme->iconDisabled, true, m);
        UI_Block *speakerBlock = UI->parent->last;
        speakerBlock->props.cornerRadius = side * 0.5f;
        speakerBlock->flags |= UI_Flag_TakesWheel;
        speakerX = left + pad + (speakerBlock->rect.x0 - bar->rect.x0 - pad);
        notches += Prog__WheelNotches(speakerBlock);
        if (mute.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorMute, 0, 0, mute.clickOrder);
    }
    if (peeking) {
        f32 boxWidth = MaxF32(peekWidth, ceilf(R_TextWidth(m->detail, Prog__Clock(frame, (u64)length)))) + 2 * rimmed;
        UI_SetNextFloatingOffset((UI_Vec2){ UI__Clamp(floorf(seekX - boxWidth * 0.5f), 0, MaxF32(0, roomWidth - boxWidth)), peekTop });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(peekBoxHeight));
        UI_SetNextCornerRadius(floorf(6.0f * s + 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextOpacity(opacity);
        UI_SetNextBlur(Prog__FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill(), .border = theme->tabBorder });
        UI_Block *box = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        UI_Parent(box) {
            // Half a pixel in from its edges, so that its neighbors in the texture do not show at them.
            f32 across = (f32)(strip->width * Prog_StripColumns), down = (f32)(strip->height * (Prog_StripTiles / Prog_StripColumns));
            f32 tileX = (f32)((i32)(shownTile % Prog_StripColumns) * strip->width), tileY = (f32)((i32)(shownTile / Prog_StripColumns) * strip->height);
            R_Rect uv = { (tileX + 0.5f) / across, (tileY + 0.5f) / down, (tileX + (f32)strip->width - 0.5f) / across, (tileY + (f32)strip->height - 0.5f) / down };
            UI_SetNextFloatingOffset((UI_Vec2){ floorf((boxWidth - peekWidth) * 0.5f), rimmed });
            UI_SetNextPrefWidth(UI_Pixels(peekWidth));
            UI_SetNextPrefHeight(UI_Pixels(peekHeight));
            UI_SetNextColors((UI_Colors){ .background = theme->background });
            if (shownTile < Prog_StripTiles) UI_SetNextImage(strip->texture, uv, (UI_Vec2){ peekWidth, peekHeight }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_Floating | (shownTile < Prog_StripTiles ? UI_Flag_DrawImage : UI_Flag_DrawBackground));
            UI_SetNextFloatingOffset((UI_Vec2){ 0, rimmed + peekHeight });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(peekLabel));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = theme->text });
            UI_SetNextText(Prog__Clock(frame, (u64)((f64)seekAt * length)));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
    }
    // The slider over the speaker, in a frosted box of its own, the way down to the speaker counting as over it; its fill rises from the
    // bottom as far as how loud, with its knob there and the percent over it.
    if (volumeOpen || state->volumeDragging) {
        f32 rise = floorf(132.0f * s + 0.5f), inset = floorf(8.0f * s + 0.5f), label = m->detail->lineHeight + floorf(4.0f * s + 0.5f);
        f32 boxWidth = side + 2 * floorf(4.0f * s + 0.5f), boxHeight = label + rise + 2 * inset, rim = floorf(6.0f * s + 0.5f);
        f32 boxX = UI__Clamp(speakerX + floorf((side - boxWidth) * 0.5f), 0, MaxF32(0, roomWidth - boxWidth));
        f32 boxY = MaxF32(0, top + pad - rim - boxHeight);
        UI_SetNextFloatingOffset((UI_Vec2){ boxX, boxY });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(top + pad - boxY));
        UI_Block *zone = UI_AddBlockFromKey(zoneKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
        notches += Prog__WheelNotches(zone);
        UI_Parent(zone) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(boxHeight));
            UI_SetNextCornerRadius(floorf(boxWidth * 0.5f));
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextOpacity(opacity);
            UI_SetNextBlur(Prog__FloatingBlur(m));
            UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill(), .border = theme->tabBorder });
            UI_Block *box = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(box) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, inset });
                UI_SetNextPrefWidth(UI_Pixels(boxWidth));
                UI_SetNextPrefHeight(UI_Pixels(label));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextFont(m->detail);
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(StrFormat(frame, "%u", level));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, inset + label });
                UI_SetNextPrefWidth(UI_Pixels(boxWidth));
                UI_SetNextPrefHeight(UI_Pixels(rise));
                UI_Block *slider = UI_AddBlockFromKey(sliderKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
                UI_Interaction drag = UI_InteractionFromBlock(slider);
                notches += Prog__WheelNotches(slider);
                if (drag.pressed) state->volumeDragging = true;
                if (state->volumeDragging && drag.active) state->volumeDragged = (u8)(UI__Clamp((slider->rect.y1 - UI->mouse.y) / MaxF32(1, rise), 0, 1) * 100 + 0.5f);
                if (state->volumeDragging && !drag.active) {
                    state->volumeDragging = false;
                    Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, UINT64_MAX)->target = state->volumeDragged;
                }
                UI_Parent(slider) {
                    f32 thick = MaxF32(3, floorf(4.0f * s + 0.5f)), knob = floorf(12.0f * s + 0.5f), filled = floorf(rise * (f32)level / 100.0f + 0.5f);
                    f32 middle = floorf((boxWidth - thick) * 0.5f);
                    for (u32 layer = 0; layer < 2; ++layer) {
                        UI_SetNextFloatingOffset((UI_Vec2){ middle, layer ? rise - filled : 0 });
                        UI_SetNextPrefWidth(UI_Pixels(thick));
                        UI_SetNextPrefHeight(UI_Pixels(layer ? filled : rise));
                        UI_SetNextCornerRadius(thick * 0.5f);
                        UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
                        if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                    UI_SetNextFloatingOffset((UI_Vec2){ floorf((boxWidth - knob) * 0.5f), UI__Clamp(rise - filled - floorf(knob * 0.5f), 0, rise - knob) });
                    UI_SetNextPrefWidth(UI_Pixels(knob));
                    UI_SetNextPrefHeight(UI_Pixels(knob));
                    UI_SetNextCornerRadius(knob * 0.5f);
                    UI_SetNextColors((UI_Colors){ .background = theme->text });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
            }
        }
    }
    // The wheel over the speaker or the slider, a twentieth a notch, which turns the sound on.
    if (notches) Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, 0)->target = (u64)Max(0, Min((i32)(level ? level : 0) + notches * 5, 100));
    if (opacity < 1) UI_KeepAnimating();
    // Hidden once the pointer has rested a while, which needs a frame then though nothing else moves.
    if (!below && playing && over) Prog_WakeAt(state, state->videoPointerAt + 2000000);
}

// The video playing in the inspector shows the frame whose time has come, from the ring its decoding fills, put into its texture, the late
// ones before it passed over, and the window wakes for the next one, whether or not anything is animated.
function void Prog__VideoAdvance(Prog_State *state)
{
    // The small pictures along its bar go once the bar is no longer drawn.
    if (state->strip.hash && state->strip.frame + 1 < UI->frameIndex) Prog__DropStrip(state);
    Prog_VideoFrames *video = state->video;
    if (!video) return;
    u64 now = PlatformNowMicroseconds(), taken = atomic_load(&video->taken), written = atomic_load(&video->written);
    // Its first frame lets its sound and its clock go, held until it came, so that they start with it.
    if (state->videoWaiting && written > taken) {
        state->videoWaiting = false;
        state->videoHeardAt = state->videoClockAt = now;
        state->videoClockBase = state->videoClock;
        atomic_store(&state->playerHeld, false);
    }
    u64 clock = Prog_VideoClock(state, now);
    u64 due = Prog_VideoDue(video, taken, written, clock);
    if (due != UINT64_MAX) {
        Prog_ShowVideoFrame(state, video, video->pixels + (due % Prog_VideoRing) * (u64)video->width * (u64)video->height * 4, state->playerHash);
        taken = due + 1;
        atomic_store(&video->taken, taken);
    }
    if (!state->videoPaused) UI_WakeAt(Prog_VideoNext(video, taken, written, clock, now));
}

// The pixel at (`x`, `y`) of the inspector's picture, read back from the graphics card as the pointer comes to it.
function u32 Prog__PreviewPixel(Prog_State *state, i32 x, i32 y)
{
    u64 texture = state->previewTexture.u64[0];
    if (state->pixelRead.texture != texture || state->pixelRead.filled != state->previewSubmitted || state->pixelRead.x != x || state->pixelRead.y != y) {
        state->pixelRead.texture = texture, state->pixelRead.filled = state->previewSubmitted;
        state->pixelRead.x = x, state->pixelRead.y = y;
        state->pixelRead.color = R_TextureReadPixel(state->previewTexture, x, y);
    }
    return state->pixelRead.color;
}

// The inspector's image: fitted, at its own size or zoomed, centered in the view and dragged to move it while it does not fit,
// over a checkered grid, with a minimap of the part in sight. An audio file's waveform fills the view instead, in the accent.
function void Prog__InspectorImage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The picture keeps inside a margin, wider above it and at the right, where the scroll bar of the text view would be.
    f32 s = m->scale, left = floorf(10.4f * s + 0.5f), right = floorf(15.2f * s + 0.5f), top = floorf(18.4f * s + 0.5f), bottom = floorf(8.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorImage")), UI_Flag_Clip | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction drag = UI_InteractionFromBlock(view);
    f32 roomWidth = MaxF32(1, view->rect.x1 - view->rect.x0 - left - right), roomHeight = MaxF32(1, view->rect.y1 - view->rect.y0 - top - bottom);
    f32 width = (f32)Max(state->previewImageWidth, 1), height = (f32)Max(state->previewImageHeight, 1);
    f32 fit = MinF32(roomWidth / width, roomHeight / height), least = MinF32(fit, 1), fitted = Prog__FittedScale(state, fit);
    state->imageFit = fit;
    f32 scale = state->imageScaleMode == Prog_ImageScale_Fit ? fitted : state->imageScaleMode == Prog_ImageScale_Original ? 1 : state->imageScale;
    // The wheel zooms by a steady ratio, a fine-grained one smoothly, and a double click goes between fitting the view and 1:1, both about
    // the point under the pointer, which stays where it is.
    f32 wanted = scale;
    b32 audio = state->previewWaveform;
    if (!audio && UI->hotKey == view->key && UI->wheel.y != 0 && !(UI->mods & KeyMod_Control)) wanted = MinF32(MaxF32(scale * powf(1.2f, UI->wheel.y), least), 32.0f);
    b32 toFit = !audio && drag.pressed && drag.pressCount == 2 && state->imageScaleMode != Prog_ImageScale_Fit;
    if (!audio && drag.pressed && drag.pressCount == 2) wanted = toFit ? fitted : 1;
    if (wanted != scale || toFit) {
        f32 px = UI->mouse.x - view->rect.x0 - left, py = UI->mouse.y - view->rect.y0 - top;
        f32 u = (px - ((roomWidth - width * scale) * 0.5f + state->imagePan.x)) / scale, v = (py - ((roomHeight - height * scale) * 0.5f + state->imagePan.y)) / scale;
        state->imagePan.x = px - u * wanted - (roomWidth - width * wanted) * 0.5f;
        state->imagePan.y = py - v * wanted - (roomHeight - height * wanted) * 0.5f;
        state->imageScaleMode = toFit ? Prog_ImageScale_Fit : wanted == 1 ? Prog_ImageScale_Original : Prog_ImageScale_Custom;
        state->imageScale = wanted;
        scale = wanted;
    }
    f32 shownWidth = audio ? roomWidth : floorf(width * scale + 0.5f), shownHeight = audio ? roomHeight : floorf(height * scale + 0.5f);
    if (drag.pressed) state->imageDragFrom = UI->mouse;
    if (drag.active && drag.isDragging && !audio && !state->scrubbing) {
        state->imagePan.x += UI->mouse.x - state->imageDragFrom.x;
        state->imagePan.y += UI->mouse.y - state->imageDragFrom.y;
        state->imageDragFrom = UI->mouse;
    }
    f32 spareX = MaxF32(0, (shownWidth - roomWidth) * 0.5f), spareY = MaxF32(0, (shownHeight - roomHeight) * 0.5f);
    state->imagePan.x = MinF32(MaxF32(state->imagePan.x, -spareX), spareX);
    state->imagePan.y = MinF32(MaxF32(state->imagePan.y, -spareY), spareY);
    // In the room's coordinates.
    f32 x = floorf((roomWidth - shownWidth) * 0.5f + state->imagePan.x), y = floorf((roomHeight - shownHeight) * 0.5f + state->imagePan.y);
    UI_Parent(view) {
        UI_SetNextFloatingOffset((UI_Vec2){ left, top });
        UI_SetNextPrefWidth(UI_Pixels(roomWidth));
        UI_SetNextPrefHeight(UI_Pixels(roomHeight));
        UI_Block *room = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
        UI_Parent(room) {
            // The grid: squares a little lighter than the background between plain ones.
            if (!state->imageHideGrid && !audio) {
                f32 cell = floorf(36.0f * s + 0.5f);
                R_Color light = theme->background;
                light.r += 4.0f / 255.0f, light.g += 4.0f / 255.0f, light.b += 5.0f / 255.0f;
                for (u32 row = 0; (f32)row * cell < roomHeight; ++row) {
                    for (u32 column = (row + 1) & 1; (f32)column * cell < roomWidth; column += 2) {
                        UI_SetNextFloatingOffset((UI_Vec2){ (f32)column * cell, (f32)row * cell });
                        UI_SetNextPrefWidth(UI_Pixels(cell));
                        UI_SetNextPrefHeight(UI_Pixels(cell));
                        UI_SetNextColors((UI_Colors){ .background = light });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
            }
            // An audio file's waveform shows how far it has played: what is heard in the accent, the rest dimmed, with the playhead between,
            // which goes on smoothly from what the player last said. A press on it, and a drag after, moves the playhead under the pointer,
            // and letting go plays from there, so that ffmpeg starts again once rather than at every step; a faint line under the pointer
            // shows where a press would go.
            f32 start = view->rect.x0 + left + x;
            f32 pointed = UI__Clamp((UI->mouse.x - start) / MaxF32(shownWidth, 1), 0, 1);
            // A video plays under controls of its own, Prog__VideoControls.
            b32 video = !audio && Prog_IsVideo(state->previewPath);
            b32 across = UI->mouse.x >= start && UI->mouse.x < start + shownWidth;
            if (audio && drag.pressed && across) state->scrubbing = true;
            // A video's controls keep it themselves, built after this.
            if (!video && (!audio || (!drag.active && !drag.released))) state->scrubbing = false;
            // The frame it is let go in still shows it where it was dropped, as the seek starts playing from there only on the next.
            b32 dropped = state->scrubbing && drag.released;
            if (dropped) {
                Prog_QueueCommand(state, Prog_CommandKind_InspectorSeek, 0, 0, UINT64_MAX)->target = (u64)((f64)pointed * state->previewSeconds * 1000);
                state->scrubbing = false;
            }
            u64 previewHash = MapHashBytes(state->previewPath.value, state->previewPath.length);
            b32 played = audio && state->playerJob && state->playerHash == previewHash;
            // A video shows the frame that plays, and the one it stopped on, in place of its still.
            b32 framed = video && state->videoTexture.u64[0] && state->videoHash == previewHash;

            P_Progress *progress = &state->playerProgress[state->playerSlot];
            u64 heard = atomic_load(&progress->doneBytes), now = UI->nowMicroseconds;
            if (heard != state->playheadHeard) state->playheadHeard = heard, state->playheadAt = now;
            u64 since = played && !atomic_load(&progress->paused) ? Min((now - Min(state->playheadAt, now)) / 1000, (u64)250) : 0;
            f64 length = MaxF64(state->previewSeconds * 1000, 1);
            f64 along = state->scrubbing || dropped ? (f64)pointed : played ? MinF64((f64)(heard + since) / length, 1) : 0;
            b32 split = audio && (state->scrubbing || dropped || played);
            f32 cut = split ? floorf((f32)along * shownWidth) : shownWidth;
            R_Color dim = theme->accent;
            dim.a *= 0.35f;
            for (u32 part = 0; part < 2; ++part) {
                f32 from = part ? cut : 0, to = part ? shownWidth : cut;
                if (to <= from) continue;
                UI_SetNextFloatingOffset((UI_Vec2){ x + from, y });
                UI_SetNextPrefWidth(UI_Pixels(to - from));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                R_Rect uv = { from / shownWidth, 0, to / shownWidth, 1 };
                R_Color tint = !audio ? (R_Color){ 1, 1, 1, 1 } : part ? dim : theme->accent;
                UI_SetNextImage(framed ? state->videoTexture : state->previewTexture, audio ? uv : (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ to - from, shownHeight }, tint);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
            }
            if (video) Prog__VideoControls(state, view, x, y, shownWidth, shownHeight, roomWidth, roomHeight, m);
            f32 head = MaxF32(1, floorf(1.6f * s + 0.5f));
            if (split) {
                UI_SetNextFloatingOffset((UI_Vec2){ x + cut - floorf(head * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(head));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                UI_SetNextColors((UI_Colors){ .background = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                // Thirty times a second is as smooth as a playhead this slow can look.
                if (played && !atomic_load(&progress->paused)) UI_WakeAt(now + 33000);
            }
            if (audio && !state->scrubbing && UI->hotKey == view->key && UI->mouse.x >= start && UI->mouse.x < start + shownWidth) {
                R_Color faint = theme->text;
                faint.a *= 0.3f;
                UI_SetNextFloatingOffset((UI_Vec2){ x + floorf(pointed * shownWidth) - floorf(head * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(head));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                UI_SetNextColors((UI_Colors){ .background = faint });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            // The time under the pointer, or where the playhead is dragged to, beside it and inside the waveform.
            if (audio && state->previewSeconds > 0 && (state->scrubbing || (UI->hotKey == view->key && across))) {
                String at = Prog__Clock(&state->frameArena, (u64)((f64)pointed * state->previewSeconds * 1000));
                f32 pad = floorf(4.8f * s + 0.5f), tagWidth = R_TextWidth(m->detail, at) + 2 * pad, tagHeight = floorf(m->line * 1.3f), lineX = x + floorf(pointed * shownWidth);
                UI_SetNextFloatingOffset((UI_Vec2){ lineX + pad + tagWidth > x + shownWidth ? lineX - pad - tagWidth : lineX + pad, y + pad });
                UI_SetNextPrefWidth(UI_Pixels(tagWidth));
                UI_SetNextPrefHeight(UI_Pixels(tagHeight));
                UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
                UI_SetNextFont(m->detail);
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextColors((UI_Colors){ .background = theme->menu, .text = theme->text });
                UI_SetNextText(at);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText);
            }
            // Its edge, for pictures with clear parts.
            f32 line = MaxF32(1, floorf(0.8f * s + 0.5f));
            UI_SetNextFloatingOffset((UI_Vec2){ x - line, y - line });
            UI_SetNextPrefWidth(UI_Pixels(shownWidth + 2 * line));
            UI_SetNextPrefHeight(UI_Pixels(shownHeight + 2 * line));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | (audio ? 0 : UI_Flag_DrawBorder));
        }
        // Zoomed in far enough that its pixels show, the one under the pointer is read out beside it: its color, its value and where it is. A rough
        // copy has none of its own.
        f32 overX = UI->mouse.x - (view->rect.x0 + left + x), overY = UI->mouse.y - (view->rect.y0 + top + y);
        b32 over = UI->hotKey == view->key && !drag.active && overX >= 0 && overY >= 0 && overX < shownWidth && overY < shownHeight;
        if (!audio && over && scale >= 4 && state->previewImage && !state->previewDraft && state->previewTexture.u64[0] && state->previewTextureWidth > 0 && state->previewTextureHeight > 0) {
            i32 px = Min((i32)(overX / scale), (i32)width - 1), py = Min((i32)(overY / scale), (i32)height - 1);
            i32 tx = Min((i32)((f32)px * (f32)state->previewTextureWidth / width), state->previewTextureWidth - 1);
            i32 ty = Min((i32)((f32)py * (f32)state->previewTextureHeight / height), state->previewTextureHeight - 1);
            u32 pixel = Prog__PreviewPixel(state, tx, ty);
            u32 r = pixel & 0xFF, g = (pixel >> 8) & 0xFF, b = (pixel >> 16) & 0xFF, a = pixel >> 24;
            Arena *frame = &state->frameArena;
            String value = a == 255 ? StrFormat(frame, "#%02X%02X%02X", r, g, b) : StrFormat(frame, "#%02X%02X%02X%02X", r, g, b, a);
            String where = StrFormat(frame, "%d, %d", px, py);
            f32 pad = floorf(6.4f * s + 0.5f), swatch = floorf(m->line * 0.9f), tall = m->row;
            f32 cardWidth = pad + swatch + pad + R_TextWidth(m->detail, value) + m->gap + R_TextWidth(m->detail, where) + pad;
            f32 cardX = UI->mouse.x - view->rect.x0 + floorf(16.0f * s), cardY = UI->mouse.y - view->rect.y0 + floorf(16.0f * s);
            if (cardX + cardWidth > view->rect.x1 - view->rect.x0) cardX = UI->mouse.x - view->rect.x0 - floorf(8.0f * s) - cardWidth;
            if (cardY + tall > view->rect.y1 - view->rect.y0) cardY = UI->mouse.y - view->rect.y0 - floorf(8.0f * s) - tall;
            UI_SetNextFloatingOffset((UI_Vec2){ floorf(cardX), floorf(cardY) });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextColors((UI_Colors){ .background = Prog__ReadableFill(), .border = theme->tabBorder });
            UI_Block *card = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(card) {
                UI_SetNextPrefWidth(UI_Pixels(swatch));
                UI_SetNextPrefHeight(UI_Pixels(swatch));
                UI_SetNextCornerRadius(floorf(2.4f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = { (f32)r / 255.0f, (f32)g / 255.0f, (f32)b / 255.0f, 1 }, .border = theme->tabBorder });
                UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                Prog__Spacer(UI_Pixels(pad), UI_Pixels(tall));
                UI_SetNextFont(m->detail);
                Prog__Label(value, UI_TextContent(), tall, 0, theme->text, 0);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(tall));
                UI_SetNextFont(m->detail);
                Prog__Label(where, UI_TextContent(), tall, 0, theme->textDim, 0);
            }
        }
        // The minimap: the whole picture dimmed in the bottom right corner, with the part in sight bright and outlined.
        if (!state->imageHideMinimap && (shownWidth > roomWidth + 0.5f || shownHeight > roomHeight + 0.5f)) {
            f32 most = floorf(240.0f * s + 0.5f), tall = floorf(160.0f * s + 0.5f), shrink = MinF32(most / width, tall / height);
            f32 mapWidth = floorf(width * shrink), mapHeight = floorf(height * shrink), edge = floorf(1.6f * s + 0.5f);
            f32 mapX = left + roomWidth - floorf(10.4f * s + 0.5f) - mapWidth, mapY = top + roomHeight - floorf(10.4f * s + 0.5f) - mapHeight;
            UI_SetNextFloatingOffset((UI_Vec2){ mapX - edge, mapY - edge });
            UI_SetNextPrefWidth(UI_Pixels(mapWidth + 2 * edge));
            UI_SetNextPrefHeight(UI_Pixels(mapHeight + 2 * edge));
            UI_SetNextBorderThickness(edge);
            UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->outline });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_SetNextFloatingOffset((UI_Vec2){ mapX, mapY });
            UI_SetNextPrefWidth(UI_Pixels(mapWidth));
            UI_SetNextPrefHeight(UI_Pixels(mapHeight));
            UI_SetNextImage(state->previewTexture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ mapWidth, mapHeight }, (R_Color){ 0.35f, 0.35f, 0.35f, 1 });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
            R_Rect seen = {
                MaxF32(0, -x / shownWidth), MaxF32(0, -y / shownHeight),
                MinF32(1, (roomWidth - x) / shownWidth), MinF32(1, (roomHeight - y) / shownHeight),
            };
            f32 seenWidth = floorf((seen.x1 - seen.x0) * mapWidth), seenHeight = floorf((seen.y1 - seen.y0) * mapHeight);
            UI_SetNextFloatingOffset((UI_Vec2){ mapX + floorf(seen.x0 * mapWidth), mapY + floorf(seen.y0 * mapHeight) });
            UI_SetNextPrefWidth(UI_Pixels(seenWidth));
            UI_SetNextPrefHeight(UI_Pixels(seenHeight));
            UI_SetNextImage(state->previewTexture, seen, (UI_Vec2){ seenWidth, seenHeight }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(MaxF32(1, floorf(1.2f * s + 0.5f)));
            UI_SetNextColors((UI_Colors){ .border = theme->text });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage | UI_Flag_DrawBorder);
        }
    }
}

// A toolbar button that runs `kind` on `row`, with `kind`'s tooltip or `tip`.
function void Prog__ToolbarRowButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, u64 row, String tip, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Interaction interaction = Prog__TextButton(identity, icon, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                  theme->icon, theme->text, theme->iconDisabled, true, m);
    if (tip.length) Prog__DescribeTooltip(state, kind, tip);
    else Prog__NoteTooltip(state, kind, (String){0});
    if (interaction.clicked) Prog_QueueCommand(state, kind, row, 0, interaction.clickOrder);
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

// Audio plays through ffmpeg.
function b32 Prog__HasFfmpeg(Prog_State *state)
{
    Prog_LookUpPrograms(state);
    return state->hasFfmpeg;
}

// The inspector's tools for an audio file, a video or a torrent. Its toolbar has how an audio file plays, with how far it is. Its footer,
// `room` wide, has what is done with a video or a torrent: the codec and quality of Compress Video, which Options sets too, and the button
// that starts it; downloading the torrent, or pausing and stopping its download.
function void Prog__InspectorTools(Prog_State *state, const Prog_Entry *entry, f32 tight, b32 footer, f32 room, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = footer ? m->pill : Prog__StripHeight(m), apart = floorf(6.4f * s + 0.5f);
    Arena *frame = &state->frameArena;
    String path = Prog_JoinPath(frame, state->directory.path, entry->file.name);
    u64 hash = MapHashBytes(path.value, path.length);
    b32 audio = Prog_IsAudio(entry->file.name), video = Prog_IsVideo(entry->file.name);
    // Playing an audio file is in the toolbar, a video's in the controls over it; compressing a video and a torrent's download are in the
    // footer.
    if (footer == audio) return;
    if (!footer) {
        Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
        Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
    }
    // The footer's are in a line of their own, in the middle of its height.
    UI_Block *line = NULL, *outer = NULL;
    if (footer) {
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        line = Prog__Box(UI_Pixels(room), UI_Pixels(bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        outer = UI_PushParent(line);
    }
    if (!footer) {
        P_Progress *progress = &state->playerProgress[state->playerSlot];
        b32 mine = state->playerJob && state->playerHash == hash, playing = mine && !atomic_load(&progress->paused);
        Prog__ToolbarRowButton(state, S("InspectorPlay"), playing ? Icon_Pause : Icon_Play, Prog_CommandKind_InspectorPlay, 0, (String){0}, m);
        if (mine) {
            u64 at = atomic_load(&progress->doneBytes), length = (u64)(state->previewSeconds * 1000);
            String clock = length ? StrFormat(frame, "%S / %S", Prog__Clock(frame, Min(at, length)), Prog__Clock(frame, length)) : Prog__Clock(frame, at);
            UI_SetNextFont(m->detail);
            Prog__LabelPadded(clock, UI_TextContent(), bar, apart, apart, theme->textDim, 0);
            if (playing) UI_WakeAt(UI->nowMicroseconds + 100000);
        }
        // How loud: the speaker turns the sound off and on again, and the bar beside it sets it by a press, a drag or the wheel, which what
        // plays follows as it moves; the setting is kept once it is let go.
        Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
        u32 volume = state->volumeDragging ? state->volumeDragged : state->audioMuted ? 0 : state->audioVolume;
        String speaker = !volume ? Icon_VolumeX : volume < 34 ? Icon_Volume : volume < 67 ? Icon_Volume1 : Icon_Volume2;
        Prog__ToolbarRowButton(state, S("InspectorMute"), speaker, Prog_CommandKind_InspectorMute, 0, (String){0}, m);
        f32 track = floorf(64.0f * s + 0.5f), thick = MaxF32(2, floorf(3.2f * s + 0.5f)), knob = floorf(11.2f * s + 0.5f);
        UI_SetNextPrefWidth(UI_Pixels(track + knob));
        UI_SetNextPrefHeight(UI_Pixels(bar));
        UI_Block *slider = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorVolume")), UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
        UI_Interaction drag = UI_InteractionFromBlock(slider);
        if (drag.pressed) state->volumeDragging = true;
        if (state->volumeDragging) state->volumeDragged = (u8)(UI__Clamp((UI->mouse.x - slider->rect.x0 - knob * 0.5f) / track, 0, 1) * 100 + 0.5f);
        atomic_store(&state->playerVolume, state->volumeDragging ? state->volumeDragged : state->audioMuted ? 0u : state->audioVolume);
        if (state->volumeDragging && !drag.active) {
            state->volumeDragging = false;
            Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, UINT64_MAX)->target = state->volumeDragged;
        }
        i32 notches = Prog__WheelNotches(slider);
        if (notches) Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, 0)->target = (u64)Max(0, Min((i32)volume + notches * 5, 100));
        UI_Parent(slider) {
            f32 y = floorf((bar - thick) * 0.5f), filled = floorf(track * (f32)volume / 100.0f + 0.5f);
            for (u32 layer = 0; layer < 2; ++layer) {
                UI_SetNextFloatingOffset((UI_Vec2){ floorf(knob * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(layer ? filled : track));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
                if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            UI_SetNextFloatingOffset((UI_Vec2){ filled, floorf((bar - knob) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(knob));
            UI_SetNextPrefHeight(UI_Pixels(knob));
            UI_SetNextCornerRadius(knob * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = theme->text });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        // Its percent, in room for 100% so that nothing after it moves.
        UI_SetNextFont(m->detail);
        Prog__LabelPadded(StrFormat(frame, "%u%%", volume), UI_Pixels(R_TextWidth(m->detail, S("100%")) + 2 * apart), bar, apart, apart, theme->textDim, 0);
    } else if (video) {
        local_persist const String codecKeys[3] = { SInit("InspectorCodecHevc"), SInit("InspectorCodecH264"), SInit("InspectorCodecAv1") };
        const String codecLabels[3] = { NoTr("HEVC"), NoTr("H.264"), NoTr("AV1") };
        const R_Font *codecFonts[3] = { m->detail, m->detail, m->detail };
        local_persist const String codecTips[3] = { TrInit("Compress Video encodes to HEVC (H.265): small files that most players play."),
                                                    TrInit("Compress Video encodes to H.264: larger, but plays everywhere."),
                                                    TrInit("Compress Video encodes to AV1: the smallest, for newer players and graphics cards.") };
        Prog__ChoiceGroup(state, codecKeys, codecLabels, codecFonts, codecTips, 3, state->videoCodec, Prog_CommandKind_InspectorVideoCodec, Prog_CommandKind_CompressVideo, m);
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
        String tip = Tr("Compress Video's quality: lower is better and larger; 18 to 23 looks as the original does.");
        Prog__ToolbarRowButton(state, S("InspectorQualityDown"), Icon_Minus, Prog_CommandKind_InspectorVideoQuality, 0, tip, m);
        UI_SetNextFont(m->detail);
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        Prog__LabelPadded(StrFormat(frame, TrF("Q %u"), (u32)state->videoQuality), UI_Pixels(floorf(36.0f * s + 0.5f)), bar, 0, 0, theme->text, 0.5f);
        Prog__ToolbarRowButton(state, S("InspectorQualityUp"), Icon_Plus, Prog_CommandKind_InspectorVideoQuality, 1, tip, m);
        // The button that compresses it comes last, in words, as Convert does.
        Prog__Spacer(UI_Flex(), UI_Pixels(bar));
        UI_Interaction go = Prog__ActionButton(S("InspectorCompress"), Tr("Compress"), true, m);
        Prog__NoteTooltip(state, Prog_CommandKind_CompressVideo, (String){0});
        if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_CompressVideo, 0, 0, go.clickOrder);
    } else {
        u32 slot = Prog_TorrentSlot(state, path);
        u64 waiting = Prog_TorrentWaiting(state, path);
        if (waiting != UINT64_MAX) {
            // Waiting for a slot, which its button gives up.
            Prog__ToolbarRowButton(state, S("InspectorTorrentDrop"), Icon_X, Prog_CommandKind_TorrentDrop, waiting, Tr("Don't download it after all."), m);
            UI_SetNextFont(m->detail);
            Prog__LabelPadded(Tr("Waiting for a free slot"), UI_TextContent(), bar, apart, apart, theme->textDim, 0);
        } else if (slot == UINT32_MAX) {
            // Not without a file ticked that is still to come, once its files are known.
            b32 any = !state->torrent.fileCount;
            for (u32 i = 0; i < state->torrent.fileCount && state->torrentSkip; ++i) {
                b32 whole = state->torrentDone && state->torrentDone[i] >= state->torrent.files[i].size;
                any |= !state->torrentSkip[i] && !state->torrent.files[i].pad && !whole;
            }
            UI_Interaction go = Prog__ActionButton(S("InspectorDownload"), Tr("Download"), any, m);
            Prog__NoteTooltip(state, Prog_CommandKind_DownloadTorrent, (String){0});
            if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_DownloadTorrent, 0, 0, go.clickOrder);
        } else {
            P_Progress *progress = &state->transfers[slot].progress;
            b32 paused = atomic_load(&progress->paused);
            Prog__ToolbarRowButton(state, S("InspectorTorrentPause"), paused ? Icon_Play : Icon_Pause, Prog_CommandKind_TransferPause, slot,
                                   paused ? Tr("Go on with the download.") : Tr("Pause the download."), m);
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
            Prog__ToolbarRowButton(state, S("InspectorTorrentCancel"), Icon_X, Prog_CommandKind_TransferCancel, slot, Tr("Stop the download; downloading it again goes on from here."), m);
            // How far it is, with its speed, peers and time left.
            u64 bytes = atomic_load(&progress->totalBytes), done = atomic_load(&progress->doneBytes);
            String status = Prog__TransferName(frame, progress);
            Index dot = StrIndexStr(status, S(" \u00B7 "), SSF_None);
            String text = bytes ? StrFormat(frame, "%u%%", (u32)(Min(done, bytes) * 100 / bytes)) : Tr("Starting...");
            if (dot.exists) text = StrFormat(frame, "%S%S", text, StrFrom(status, dot.value));
            UI_SetNextFont(m->detail);
            Prog__LabelPadded(text, UI_TextContent(), bar, apart, apart, theme->textDim, 0);
        }
    }
    if (line) UI_PopParent(outer);
}

// An audio file's cover in a `side` square, or a frame with a picture's icon where it has none; a drag over it outlines it, and drops its
// picture there as the cover.
function void Prog__InspectorCover(Prog_State *state, R_TextureHandle texture, b32 shared, f32 side, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextPrefWidth(UI_Pixels(side));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextCornerRadius(floorf(4.8f * s + 0.5f));
    UI_SetNextBorderThickness(MaxF32(m->stroke, floorf(1.6f * s + 0.5f)));
    UI_Block *cover = UI_AddBlockFromKey(UI_KeyFromStr(0, shared ? S("InspectorCover/Shared") : S("InspectorCover")), 0);
    b32 dragged = P_DropPending() && UI__Contains(cover->rect, UI->mouse) && !Prog_Distant(state);
    b32 over = dragged && (shared ? state->bulk.coverable != 0 : Prog_AudioHoldsCover(state->previewPath));
    if (over && shared) state->coverDropBulkShown = true;
    else if (over) {
        state->coverDropShownLength = (u32)Min(state->previewPath.length, sizeof(state->coverDropShown));
        MemCopy(state->coverDropShown, state->previewPath.value, state->coverDropShownLength);
    }
    b32 has = texture.u64[0] != 0;
    UI_Key saveKey = 0;
    cover->props.colors =(UI_Colors){ .background = has ? (R_Color){0} : theme->track, .border = over ? theme->accent : theme->tabBorder };
    cover->flags |= UI_Flag_DrawBorder | UI_Flag_Clip | (has ? 0 : UI_Flag_DrawBackground);
    UI_Parent(cover) {
        if (has) {
            UI_SetNextPrefWidth(UI_Pixels(side));
            UI_SetNextPrefHeight(UI_Pixels(side));
            UI_SetNextImage(texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ side, side }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_DrawImage);
            // A file's own cover is saved as a picture beside it from the button in its corner, dark under a light arrow whatever the cover's colors.
            if (!shared && state->previewTags.cover.length && !Prog_Distant(state)) {
                f32 size = floorf(20.8f * s + 0.5f), edge = floorf(3.2f * s + 0.5f);
                saveKey = UI_KeyFromStr(0, S("InspectorSaveCover"));
                b32 hot = UI->hotKey == saveKey;
                UI_SetNextFloatingOffset((UI_Vec2){ side - size - edge, side - size - edge });
                UI_SetNextPrefWidth(UI_Pixels(size));
                UI_SetNextPrefHeight(UI_Pixels(size));
                UI_SetNextCornerRadius(size * 0.5f);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextText(Icon_Download);
                UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, hot ? 0.85f : 0.6f }, .text = { 1, 1, 1, hot ? 1.0f : 0.85f } });
                UI_Interaction save = UI_InteractionFromBlock(UI_AddBlockFromKey(saveKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                if (save.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorSaveCover, 0, 0, save.clickOrder);
                if (hot) Prog__PopupTooltip(state, Tr("Save the album cover as a picture beside the file."));
            }
        } else {
            Prog__Icon(Icon_Image, side, side, over ? theme->accent : theme->iconDisabled, 0.5f, m);
        }
    }
    // It takes the pointer, which a tooltip needs, though a press does nothing.
    // A click asks for the picture, where the files take one.
    b32 takes = !Prog_Distant(state) && (shared ? state->bulk.coverable != 0 : Prog_AudioHoldsCover(state->previewPath));
    cover->flags |= UI_Flag_LeftMouseClickable;
    UI_Interaction press = UI_InteractionFromBlock(cover);
    if (press.clicked && takes) Prog_QueueCommand(state, Prog_CommandKind_InspectorPickCover, shared ? 1 : 0, 0, press.clickOrder);
    if (!P_DropPending() && UI->hotKey == cover->key && !UI->activeKey && takes) Prog__PopupTooltip(state, has ? Tr("Click, or drop a picture here, to replace the album cover.") : Tr("Click, or drop a picture here, to add an album cover."));
    UI_SetNextPrefWidth(UI_Pixels(m->inset));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_AddBlock(0);
}

// An item's type and size, and a folder's counts once measured, the line under its name in the inspector.
function String Prog__FactsLine(Prog_State *state, const Prog_Entry *entry)
{
    Arena *frame = &state->frameArena;
    String type = Prog_Tr(entry->type);
    return entry->file.kind == P_FileKind_Directory
        ? (entry->measured ? StrFormat(frame, "%S, %S, %S, %S", type, StrFormat(frame, TrN(entry->folders, "%u folder", "%u folders"), (u32)entry->folders),
                                       StrFormat(frame, TrN(entry->files, "%u file", "%u files"), (u32)entry->files), Prog_FormatSize(frame, entry->bytes)) : type)
        : StrFormat(frame, "%S, %S", type, Prog_FormatSize(frame, entry->file.size));
}

// An item's name over its type and size, or a folder's counts, and when it was changed, a line each.
function void Prog__InspectorFacts(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__Label(entry->file.name, UI_Flex(), m->row, 0, theme->textHeading, 0);
    Prog__Label(Prog__FactsLine(state, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
    Prog__Label(Prog_EntryModified(&state->frameArena, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
}

// A treemap cell's color by its file's type: the twenty largest types each a hue of their own, the others and a folder's smaller files gray.
function R_Color Prog__UsageColor(u32 type)
{
    if (type >= 20) return (R_Color){ 0.42f, 0.42f, 0.44f, 1 };
    return Prog_HsbToRgb(fmodf(0.08f + (f32)type * 0.618034f, 1.0f), 0.62f, 0.86f, 1);
}

// The path of the usage's folder `index` as the view shows it: from the folder scanned, by its name, in the system's separators, cut at its start to `width` so that its end shows.
function String Prog__UsageShownPath(Prog_State *state, String path, const R_Font *font, f32 width)
{
    Arena *frame = &state->frameArena;
    String root = state->usage.path, text = Prog_PathName(state, root);
    if (path.length > root.length) text = StrFormat(frame, "%S/%S", text, StrFrom(path, root.length + (root.value[root.length - 1] == '/' ? 0 : 1)));
    text = P_NativePath(frame, text);
    if (R_TextWidth(font, text) <= width) return text;
    String dots = S("...");
    f32 room = width - R_TextWidth(font, dots);
    u64 from = text.length;
    // ponytail: measures every suffix, as Prog__Ellipsize does every prefix; a path is short enough for that.
    while (from > 0) {
        u64 at = from - 1;
        while (at > 0 && (text.value[at] & 0xC0) == 0x80) --at;
        if (R_TextWidth(font, StrFrom(text, at)) > room) break;
        from = at;
    }
    return StrFormat(frame, "%S%S", dots, StrFrom(text, from));
}

// The tree's rows: each folder, and while it is open its folders, largest first, then a row for its files (marked by the top bit), up to `most`.
function void Prog__UsageRows(const Prog_Usage *usage, const b8 *open, u32 index, u32 depth, u32 *rows, u8 *depths, u32 *count, u32 most)
{
    if (*count >= most) return;
    rows[*count] = index;
    depths[(*count)++] = (u8)Min(depth, 255u);
    if (!open[index]) return;
    const Prog_UsageFolder *folder = &usage->folders[index];
    for (u32 child = folder->firstChild; child != UINT32_MAX && *count < most; child = usage->folders[child].nextSibling) {
        Prog__UsageRows(usage, open, child, depth + 1, rows, depths, count, most);
    }
    if ((folder->fileCount || folder->restFiles) && *count < most) {
        rows[*count] = index | 0x80000000u;
        depths[(*count)++] = (u8)Min(depth + 1, 255u);
    }
}

// A cell's shaded square: lighter at its top left, darker at its bottom right, as a cushion lit from above.
function UI_Quad Prog__UsageQuad(R_Rect rect, R_Color color)
{
    R_Color light = { MinF32(1, color.r * 1.22f), MinF32(1, color.g * 1.22f), MinF32(1, color.b * 1.22f), color.a };
    R_Color dark = { color.r * 0.55f, color.g * 0.55f, color.b * 0.55f, color.a };
    return (UI_Quad){ rect, { light, color, color, dark } };
}

// A percent of the whole, as the Percent Full column shows a drive's fullness.
function void Prog__UsagePercent(Arena *frame, u64 part, u64 whole, f32 width, f32 height, const Prog_Metrics *m)
{
    f32 fraction = whole ? (f32)((f64)part / (f64)whole) : 0;
    Prog__FullnessCell(StrFormat(frame, "%.1f%%", (f64)fraction * 100), width, height, 0, m);
}

// The inspector's disk usage view of the folder it shows: what it holds in all, a treemap of everything in it by size, its folders as a tree and its kinds of file, with what the pointer is over in a line under the treemap.
function void Prog__InspectorUsage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, row = m->row, line = m->separator;
    Prog_Usage *usage = &state->usage;
    b32 shown = usage->folderCount && StrIsEqual(usage->path, state->previewPath);
    Prog_JobInput *scanning = state->usageJob ? state->usageJob->input : NULL;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
    UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorUsageView")), UI_Flag_Clip);
    f32 width = MaxF32(0, body->rect.x1 - body->rect.x0 - 2 * m->inset), height = body->rect.y1 - body->rect.y0;
    UI_Parent(body) {
        // What it holds in all, or what the scan has found so far, which the next frames bring up to date.
        UI_Block *summary = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(summary) {
            String text;
            if (scanning) {
                u64 folders = atomic_load(&scanning->usage.folders), files = atomic_load(&scanning->usage.files), bytes = atomic_load(&scanning->usage.bytes);
                text = StrFormat(frame, TrF("Scanning... %S, %S, %S"), StrFormat(frame, TrN(files, "%S file", "%S files"), Prog__FormatCount(frame, files)),
                                 StrFormat(frame, TrN(folders, "%S folder", "%S folders"), Prog__FormatCount(frame, folders)), Prog_FormatSize(frame, bytes));
                Prog_WakeAt(state, UI->nowMicroseconds + 100000);
            } else if (shown) {
                const Prog_UsageFolder *root = &usage->folders[0];
                text = StrFormat(frame, TrF("%S in %S and %S, scanned in %S"), Prog_FormatSize(frame, root->bytes),
                                 StrFormat(frame, TrN(root->files, "%S file", "%S files"), Prog__FormatCount(frame, root->files)),
                                 StrFormat(frame, TrN(root->folders, "%S folder", "%S folders"), Prog__FormatCount(frame, root->folders)),
                                 StrFormat(frame, TrF("%.1f s"), (f64)usage->microseconds / 1e6));
            } else {
                text = Tr("Scanning...");
            }
            UI_SetNextFont(m->detail);
            Prog__Label(Prog__Ellipsize(frame, m->detail, text, MaxF32(0, width - Prog__ToolbarButtonWidth(m))), UI_Flex(), m->bar, 0, theme->textDim, 0);
            if (shown || scanning) Prog__ToolbarRowButton(state, S("UsageRescan"), Icon_RotateCcw, Prog_CommandKind_InspectorUsageRescan, 0, (String){0}, m);
        }
        if (!shown) continue;

        // The treemap, laid out again only when its size or the usage changes.
        f32 mapHeight = floorf(MaxF32(MinF32(height * 0.45f, width), floorf(96.0f * s + 0.5f)));
        R_Rect wanted = { 0, 0, floorf(width), mapHeight };
        if (wanted.x1 != state->usageCellsFor.x1 || wanted.y1 != state->usageCellsFor.y1) {
            ArenaClear(&state->usageCellsArena);
            state->usageCellCount = Prog_UsageLayout(&state->usageCellsArena, usage, 0, wanted, &state->usageCells);
            state->usageCellsFor = wanted;
            state->usageHover = UINT32_MAX;
        }
        UI_Key mapKey = UI_KeyFromStr(0, S("UsageMap"));
        // The cell the pointer was over in the last frame, which this one brings up to date.
        u32 hover = state->usageHover < state->usageCellCount ? state->usageHover : UINT32_MAX;
        // A cell each, dimmed but for the type chosen, then the chosen folder's outline and the pointed cell's.
        u32 count = state->usageCellCount;
        UI_Quad *quads = ArenaPushArray(frame, count + 8, UI_Quad);
        u32 quadCount = 0;
        R_Rect chosen = {0};
        for (u32 i = 0; i < count; ++i) {
            const Prog_UsageCell *cell = &state->usageCells[i];
            if (cell->frame) {
                R_Color edge = theme->background;
                quads[quadCount++] = (UI_Quad){ cell->rect, { edge, edge, edge, edge } };
                if (cell->folder == state->usageSelected && cell->folder && state->usageFile == UINT32_MAX) chosen = cell->rect;
                continue;
            }
            if (cell->folder == state->usageSelected && !cell->rest && cell->file == state->usageFile) chosen = cell->rect;
            R_Color color = Prog__UsageColor(cell->type);
            if (state->usageType != UINT32_MAX && cell->type != state->usageType) color = (R_Color){ color.r * 0.3f, color.g * 0.3f, color.b * 0.3f, 1 };
            quads[quadCount++] = Prog__UsageQuad(cell->rect, color);
        }
        R_Rect outlines[2] = { chosen, hover != UINT32_MAX ? state->usageCells[hover].rect : (R_Rect){0} };
        R_Color outlineColors[2] = { theme->accent, theme->text };
        for (u32 o = 0; o < 2; ++o) {
            R_Rect r = outlines[o];
            if (r.x1 <= r.x0) continue;
            f32 t = o ? 1 : MaxF32(2, floorf(1.6f * s + 0.5f));
            R_Color c = outlineColors[o];
            R_Rect sides[4] = { { r.x0, r.y0, r.x1, r.y0 + t }, { r.x0, r.y1 - t, r.x1, r.y1 }, { r.x0, r.y0, r.x0 + t, r.y1 }, { r.x1 - t, r.y0, r.x1, r.y1 } };
            for (u32 k = 0; k < 4; ++k) quads[quadCount++] = (UI_Quad){ sides[k], { c, c, c, c } };
        }
        UI_SetNextQuads(quads, quadCount);
        UI_SetNextPrefWidth(UI_Pixels(wanted.x1));
        UI_SetNextPrefHeight(UI_Pixels(mapHeight));
        UI_Block *map = UI_AddBlockFromKey(mapKey, UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable | UI_Flag_Clip);
        UI_Interaction pick = UI_InteractionFromBlock(map);
        u32 over = UINT32_MAX;
        if ((pick.hot || pick.active) && UI__Contains(map->rect, UI->mouse)) {
            f32 x = UI->mouse.x - map->rect.x0, y = UI->mouse.y - map->rect.y0;
            for (u32 i = state->usageCellCount; i-- > 0 && over == UINT32_MAX;) {
                R_Rect r = state->usageCells[i].rect;
                if (!state->usageCells[i].frame && x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1) over = i;
            }
        }
        if (over != state->usageHover) {
            state->usageHover = over;
            UI_KeepAnimating();
        }
        hover = over;
        // A press chooses what it is on, a file or its folder, whose rows in the tree open to it, and the keys that trash and delete act on it; a double one shows it in its folder, and the right button opens its menu.
        if (pick.pressed && hover != UINT32_MAX) {
            const Prog_UsageCell *cell = &state->usageCells[hover];
            state->usageSelected = cell->folder;
            state->usageFile = cell->file;
            state->usagePress = UI->lastPressTime;
            state->usageReveal = true;
            for (u32 at = usage->folders[cell->folder].parent; at != UINT32_MAX; at = usage->folders[at].parent) state->usageOpen[at] = true;
            if (pick.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageMenu, 0, 0, pick.pressOrder)->at = UI->mouse;
            else if (pick.pressCount == 2) Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageShowInFolder, 0, 0, pick.pressOrder);
        }
        // What the pointer is over, or the folder chosen, with its size after its path.
        String about, size;
        if (hover != UINT32_MAX) {
            const Prog_UsageCell *cell = &state->usageCells[hover];
            const Prog_UsageFolder *at = &usage->folders[cell->folder];
            about = Prog_UsageFolderPath(frame, usage, cell->folder);
            if (cell->file != UINT32_MAX) {
                about = Prog_JoinPath(frame, about, usage->files[cell->file].name);
                size = Prog_FormatSize(frame, usage->files[cell->file].bytes);
            } else if (cell->rest) {
                size = StrFormat(frame, TrN(at->restFiles, "%S smaller file, %S", "%S smaller files, %S"), Prog__FormatCount(frame, at->restFiles), Prog_FormatSize(frame, at->restBytes));
            } else {
                size = Prog_FormatSize(frame, at->bytes);
            }
        } else {
            about = Prog_UsageFolderPath(frame, usage, state->usageSelected);
            size = Prog_FormatSize(frame, usage->folders[state->usageSelected].bytes);
        }
        UI_Block *status = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(status) {
            f32 sizeShown = R_TextWidth(m->detail, size) + m->gap;
            UI_SetNextFont(m->detail);
            Prog__Label(Prog__UsageShownPath(state, about, m->detail, MaxF32(0, width - sizeShown)), UI_Flex(), row, 0, hover != UINT32_MAX ? theme->text : theme->textDim, 0);
            UI_SetNextFont(m->detail);
            Prog__Label(size, UI_TextContent(), row, 0, theme->textDim, 1);
        }

        // The folders, as a tree, and the kinds of file, each a list under its column titles; the details that do not fit the width are left out.
        f32 percentWidth = floorf(68.0f * s + 0.5f), sizeWidth = floorf(76.0f * s + 0.5f), countWidth = floorf(68.0f * s + 0.5f);
        f32 dateWidth = floorf(132.0f * s + 0.5f), chevron = floorf(16.0f * s + 0.5f), indent = floorf(12.8f * s + 0.5f);
        b32 counts = width >= floorf(380.0f * s + 0.5f), dates = width >= floorf(600.0f * s + 0.5f);
        f32 listsHeight = MaxF32(0, height - m->bar - mapHeight - row - 2 * line - 2 * row);
        f32 treeHeight = floorf(listsHeight * 0.6f), typesHeight = listsHeight - treeHeight;
        for (u32 list = 0; list < 2; ++list) {
            Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
            // Column titles.
            UI_Block *titles = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(titles) {
                if (list) Prog__Spacer(UI_Pixels(floorf(10.4f * s + 0.5f) + m->gap), UI_Pixels(row));
                else Prog__Spacer(UI_Pixels(chevron), UI_Pixels(row));
                UI_SetNextFont(m->detail);
                Prog__LabelPadded(list ? Tr("Type") : Tr("Folder"), UI_Flex(), row, floorf(m->gap * 0.5f), 0, theme->textDim, 0);
                UI_SetNextFont(m->detail);
                Prog__LabelPadded(Tr("Percent"), UI_Pixels(percentWidth), row, 0, floorf(6.4f * s + 0.5f), theme->textDim, 1);
                UI_SetNextFont(m->detail);
                Prog__Label(Tr("Size"), UI_Pixels(sizeWidth), row, 0, theme->textDim, 1);
                if (counts) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(Tr("Files"), UI_Pixels(countWidth), row, 0, theme->textDim, 1);
                }
                if (counts && !list) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(Tr("Folders"), UI_Pixels(countWidth), row, 0, theme->textDim, 1);
                }
                if (dates && !list) {
                    UI_SetNextFont(m->detail);
                    Prog__LabelPadded(Tr("Modified"), UI_Pixels(dateWidth), row, m->gap, 0, theme->textDim, 0);
                }
            }
            u32 most = list ? usage->typeCount : Min(usage->folderCount * 2 + 1, 20000u);
            u32 *rows = list ? NULL : ArenaPushArray(frame, most + 1, u32), rowCount = list ? usage->typeCount : 0;
            u8 *depths = list ? NULL : ArenaPushArray(frame, most + 1, u8);
            if (!list) Prog__UsageRows(usage, state->usageOpen, 0, 0, rows, depths, &rowCount, most);
            f32 listHeight = MaxF32(0, (list ? typesHeight : treeHeight));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(listHeight));
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            b32 scrolls = (f32)rowCount * row > listHeight;
            UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, list ? S("UsageTypes") : S("UsageTree")), UI_Flag_Clip | (scrolls ? UI_Flag_Scrollable : 0));
            // The folder the treemap chose scrolls into sight.
            if (!list && state->usageReveal) {
                for (u32 i = 0; i < rowCount; ++i) {
                    if (rows[i] != state->usageSelected) continue;
                    f32 top = (f32)i * row;
                    if (top < view->scrollOffset.y) view->scrollOffset.y = top;
                    if (top + row > view->scrollOffset.y + listHeight) view->scrollOffset.y = top + row - listHeight;
                }
                state->usageReveal = false;
            }
            f32 rowWidth = width - (scrolls ? Prog__ScrollGutter(m) : 0), scrolled = view->scrollShown.y;
            u32 first = (u32)MinF32((f32)rowCount, MaxF32(0, floorf(scrolled / row))), last = Min(rowCount, first + (u32)(listHeight / row) + 2);
            UI_Parent(view) {
                for (u32 i = first; i < last; ++i) {
                    u32 index = list ? i : rows[i] & 0x7FFFFFFFu;
                    b32 filesRow = !list && (rows[i] & 0x80000000u);
                    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, list ? "UsageType/%u" : filesRow ? "UsageFiles/%u" : "UsageFolder/%u", index));
                    b32 picked = list ? state->usageType == index : !filesRow && state->usageSelected == index;
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, (f32)i * row - scrolled });
                    UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                    UI_SetNextPrefHeight(UI_Pixels(row));
                    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_SetNextCornerRadius(m->radius);
                    // Lit and outlined as the list's rows are, with their text in the colors that read on that: the selection's while chosen, the pointer's under it.
                    b32 hot = UI->hotKey == key;
                    Prog_ItemLook look = Prog__ItemLook(picked, hot, false);
                    R_Color ink = picked ? theme->contentSelection : hot ? theme->contentHover : theme->text, dim = picked || hot ? ink : theme->textDim;
                    UI_SetNextColors((UI_Colors){ .background = look.fill, .border = look.border });
                    UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable | (list ? 0 : UI_Flag_RightMouseClickable) |
                                                         look.flags);
                    UI_Interaction act = UI_InteractionFromBlock(entry);
                    UI_Parent(entry) {
                        if (list) {
                            const Prog_UsageType *type = &usage->types[index];
                            if (act.clicked) state->usageType = picked ? UINT32_MAX : index;
                            f32 swatch = floorf(10.4f * s + 0.5f), top = floorf((row - swatch) * 0.5f);
                            UI_Quad *mark = ArenaPushStruct(frame, UI_Quad);
                            *mark = Prog__UsageQuad((R_Rect){ 0, top, swatch, top + swatch }, Prog__UsageColor(index));
                            UI_SetNextQuads(mark, 1);
                            Prog__Spacer(UI_Pixels(swatch + m->gap), UI_Pixels(row));
                            String name = type->extension.length ? StrFormat(frame, ".%S", type->extension) : Tr("(No extension)");
                            if (type->name.length) name = StrFormat(frame, "%S  %S", name, type->name);
                            f32 fixed = swatch + m->gap + percentWidth + sizeWidth + (counts ? countWidth : 0);
                            Prog__LabelPadded(Prog__Ellipsize(frame, m->font, name, MaxF32(0, rowWidth - fixed - m->gap)), UI_Flex(), row, floorf(m->gap * 0.5f), 0, ink, 0);
                            Prog__UsagePercent(frame, type->bytes, usage->folders[0].bytes, percentWidth, row, m);
                            UI_SetNextFont(m->detail);
                            Prog__Label(Prog_FormatSize(frame, type->bytes), UI_Pixels(sizeWidth), row, 0, ink, 1);
                            if (counts) {
                                UI_SetNextFont(m->detail);
                                Prog__Label(Prog__FormatCount(frame, type->files), UI_Pixels(countWidth), row, 0, dim, 1);
                            }
                            continue;
                        }
                        const Prog_UsageFolder *folder = &usage->folders[index];
                        u64 parentBytes = folder->parent != UINT32_MAX ? usage->folders[folder->parent].bytes : folder->bytes;
                        u64 bytes = folder->bytes, files = folder->files, folders = folder->folders;
                        String name = index ? folder->name : Prog_PathName(state, folder->name);
                        if (filesRow) {
                            // The folder's own files, which its folders leave of its size.
                            u64 below = 0;
                            for (u32 child = folder->firstChild; child != UINT32_MAX; child = usage->folders[child].nextSibling) below += usage->folders[child].bytes;
                            parentBytes = bytes, bytes -= below, files = folder->fileCount + folder->restFiles, folders = 0;
                            name = StrFormat(frame, TrN(files, "[%S file]", "[%S files]"), Prog__FormatCount(frame, files));
                        } else if (act.pressed && act.button == MouseButton_Right) {
                            // The right button chooses it and opens its menu.
                            state->usageSelected = index, state->usageFile = UINT32_MAX, state->usagePress = UI->lastPressTime;
                            Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageMenu, 0, 0, act.pressOrder)->at = UI->mouse;
                        } else if (act.clicked && act.button == MouseButton_Left) {
                            // A press chooses the folder; one on the chosen folder, a double one, or one on its arrow opens or closes it.
                            f32 arrowEnd = entry->rect.x0 + (f32)depths[i] * indent + chevron;
                            if ((picked && state->usageFile == UINT32_MAX) || act.pressCount == 2 || UI->mouse.x < arrowEnd) state->usageOpen[index] = !state->usageOpen[index];
                            state->usageSelected = index, state->usageFile = UINT32_MAX, state->usagePress = UI->lastPressTime;
                        }
                        Prog__Spacer(UI_Pixels((f32)depths[i] * indent), UI_Pixels(row));
                        b32 opens = !filesRow && (folder->firstChild != UINT32_MAX || folder->fileCount || folder->restFiles);
                        if (opens) Prog__SmallIcon(Prog__FoldGlyph(key, state->usageOpen[index]), chevron, row, dim, 0.5f, m);
                        else Prog__Spacer(UI_Pixels(chevron), UI_Pixels(row));
                        R_Color nameColor = filesRow || folder->hidden || folder->system || folder->unreadable ? dim : ink;
                        f32 fixed = (f32)depths[i] * indent + chevron + percentWidth + sizeWidth + (counts ? 2 * countWidth : 0) + (dates ? dateWidth : 0);
                        Prog__LabelPadded(Prog__Ellipsize(frame, m->font, name, MaxF32(0, rowWidth - fixed - m->gap)), UI_Flex(), row, floorf(m->gap * 0.5f), 0, nameColor, 0);
                        Prog__UsagePercent(frame, bytes, parentBytes, percentWidth, row, m);
                        UI_SetNextFont(m->detail);
                        Prog__Label(Prog_FormatSize(frame, bytes), UI_Pixels(sizeWidth), row, 0, ink, 1);
                        if (counts) {
                            UI_SetNextFont(m->detail);
                            Prog__Label(Prog__FormatCount(frame, files), UI_Pixels(countWidth), row, 0, dim, 1);
                            UI_SetNextFont(m->detail);
                            Prog__Label(filesRow ? (String){0} : Prog__FormatCount(frame, folders), UI_Pixels(countWidth), row, 0, dim, 1);
                        }
                        if (dates) {
                            UI_SetNextFont(m->detail);
                            Prog__LabelPadded(!filesRow && folder->modified ? P_FormatFileTime(frame, folder->modified) : (String){0}, UI_Pixels(dateWidth), row, m->gap, 0, dim, 0);
                        }
                    }
                }
                // The rows float, so the list scrolls by a stand-in as tall as they are.
                Prog__Spacer(UI_Pixels(rowWidth), UI_Pixels((f32)rowCount * row));
            }
            if (scrolls) Prog__ScrollBar(view, row, list ? S("UsageTypes") : S("UsageTree"), 1, m);
        }
    }
}

// The inspector beside the list or below it, `size` wide or tall with its divider:
// a toolbar with its layouts, the text view's switches and the item's name, the focused item's text, picture or folder,
// and a footer with the filter and what the item holds.
function void Prog__Inspector(Prog_State *state, f32 size, b32 below, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = Prog__StripHeight(m);
    Prog__Box(below ? UI_Flex() : UI_Pixels(m->separator), below ? UI_Pixels(m->separator) : UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
    f32 inner = size - m->separator;
    const Prog_Entry *entry = !state->loading && state->hasFocus && state->focusedRow < state->directory.count ? &state->directory.entries[state->focusedRow] : NULL;
    b32 text = entry && !state->previewPicture && ((state->previewText.length && state->previewLines) || state->previewHex);
    b32 pdf = entry && state->pdf.pageCount && state->previewImage;
    b32 model = entry && state->model.mesh.u64[0];
    b32 image = entry && state->previewImage && !pdf;
    b32 archive = entry && Prog_PreviewsArchive(state, entry);
    b32 folder = entry && (entry->file.kind == P_FileKind_Directory || archive);
    // A folder or a drive can show by what takes its space.
    b32 measurable = entry && !archive && (entry->file.kind == P_FileKind_Directory || entry->file.kind == P_FileKind_Drive);
    UI_SetNextPrefWidth(below ? UI_Flex() : UI_Pixels(inner));
    UI_SetNextPrefHeight(below ? UI_Pixels(inner) : UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *pane = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Inspector")), UI_Flag_DrawBackground | UI_Flag_Clip);
    state->panels[state->currentPanel].inspectorRect = pane->rect;
    UI_Parent(pane) {
        UI_Block *toolbar = Prog__Box(UI_Flex(), UI_Pixels(bar), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(toolbar) {
            // The groups sit a little closer to the lines between them than the list toolbar's buttons do.
            f32 tight = m->gap - floorf(1.6f * s + 0.5f);
            Prog__Spacer(UI_Pixels(floorf(3.2f * s + 0.5f)), UI_Pixels(bar));
            Prog__ToolbarButton(state, S("InspectorClose"), Icon_X, Prog_CommandKind_TogglePreview, true, m);
            // Where the inspector goes, its details, a folder's disk usage and the folder's bookmark and kept view are in its three-dot menu.
            // An audio file's waveform and a video's frame leave the zoom to the pictures, for their own tools.
            b32 media = entry && (Prog_IsAudio(entry->file.name) || Prog_IsVideo(entry->file.name));
            if (image && !media) {
                // An image's scales the same way, then its grid and minimap.
                local_persist const String scaleKeys[Prog_ImageScale_Count] = { SInit("InspectorScaleFit"), SInit("InspectorScaleOriginal"), SInit("InspectorScaleCustom") };
                const String scaleLabels[Prog_ImageScale_Count] = { Icon_Minimize2, S("1:1"), Icon_Maximize2 };
                const R_Font *scaleFonts[Prog_ImageScale_Count] = { NULL, m->detail, NULL };
                local_persist const String scaleTips[Prog_ImageScale_Count] = {
                    TrInit("Display image scaled to fit within the viewport."), TrInit("Display image at its original source size, no scaling."),
                    TrInit("Display image with a custom scale adjustment."),
                };
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__ChoiceGroup(state, scaleKeys, scaleLabels, scaleFonts, scaleTips, Prog_ImageScale_Count, state->imageScaleMode, Prog_CommandKind_InspectorSetImageScale,
                                  Prog_CommandKind_InspectorToggleImageScale, m);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
                UI_Interaction grid = Prog__TextButton(S("InspectorGrid"), Icon_Hash, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                       state->imageHideGrid ? theme->iconDisabled : theme->icon, theme->text, theme->iconDisabled, true, m);
                Prog__NoteTooltip(state, Prog_CommandKind_InspectorToggleImageGrid, (String){0});
                if (grid.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorToggleImageGrid, 0, 0, grid.clickOrder);
                Prog__ToolbarButton(state, S("InspectorMinimap"), state->imageHideMinimap ? Icon_LocateOff : Icon_Locate, Prog_CommandKind_InspectorToggleImageMinimap, true, m);
            }
            if (entry && Prog_IsAudio(entry->file.name) && Prog__HasFfmpeg(state)) Prog__InspectorTools(state, entry, tight, false, 0, m);
            if (text) {
                f32 apart = floorf(6.4f * s + 0.5f);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(m->gap - floorf(0.8f * s + 0.5f)), UI_Pixels(bar));
                b32 wraps = state->previewDocument ? !state->documentUnwrapped : state->inspectorWrap;
                Prog__ToolbarButton(state, S("InspectorWrap"), wraps ? Icon_TextWrap : Icon_TextAlignStart, Prog_CommandKind_InspectorToggleWordWrap, true, m);
                Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
                Prog__ToolbarButton(state, S("InspectorNumbers"), state->inspectorHideNumbers ? Icon_ListX : Icon_ListOrdered, Prog_CommandKind_InspectorToggleLineNumbers, true, m);
                Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
                Prog__ToolbarButton(state, S("InspectorWhitespace"), state->inspectorWhitespace ? Icon_Minus : Icon_Space, Prog_CommandKind_InspectorToggleWhitespace, true, m);
            }
            // The item's permissions, where the system has them, after a line.
            if (entry && entry->file.mode) {
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__PermissionChips(state, entry, bar, m);
            }
            // Where the controls end, which the name is cut to.
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(bar));
            UI_Block *rest = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorToolbarRest")), 0);
            // The item's name, cut to the room the controls leave beside the three-dot menu.
            String name = entry ? entry->file.name : Prog_PathName(state, state->directory.path);
            f32 after = floorf(m->inset * 0.4f), button = m->gap + Prog__ToolbarButtonWidth(m);
            f32 fits = MaxF32(0, pane->rect.x1 - rest->rect.x0 - button - after);
            Prog__Label(Prog__Ellipsize(&state->frameArena, m->font, name, fits), UI_TextContent(), bar, 0, theme->text, 0);
            Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
            Prog__MenuButton(state, S("InspectorMenu"), Icon_EllipsisVertical, Prog_CommandKind_InspectorMenu, true, 0, m);
            Prog__Spacer(UI_Pixels(after), UI_Pixels(bar));
        }
        // Converting an audio file, or a folder's or a selection's audio files, on a line under the toolbar, the same place for each.
        // A folder's audio files, or a selection's, whatever item is focused among them.
        b32 several = !archive && state->bulk.count && state->currentPanel == state->activePanel;
        b32 convertLine = entry && !Prog_Distant(state) && (several || (!folder && Prog_IsAudio(entry->file.name))) && Prog__HasFfmpeg(state);
        // It slides open as it comes, as a folder's audio files are counted, and shut as it goes, at an even speed over 120 ms, from wherever it was,
        // moving what is under it along rather than at once.
        Prog_Panel *owner = &state->panels[state->currentPanel];
        if (convertLine != owner->convertOpen) owner->convertOpen = (b8)convertLine, owner->convertFrom = owner->convertShown;
        UI_Key slideKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorConvertLine/%" PRIu64 "/%u", owner->id, (u32)convertLine));
        f32 slid = UI->animate ? MinF32(1, (f32)UI_TimeSince(slideKey) / 120000.0f) : 1;
        if (slid < 1) UI_KeepAnimating();
        f32 target = convertLine ? m->pill : 0, lineHeight = floorf(owner->convertFrom + (target - owner->convertFrom) * slid + 0.5f);
        owner->convertShown = lineHeight;
        if (lineHeight > 0) {
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
            UI_SetNextOpacity(lineHeight / m->pill);
            UI_Block *converting = Prog__Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, theme->background, UI_Flag_Clip);
            if (convertLine) UI_Parent(converting) Prog__ConvertLine(state, MaxF32(0, pane->rect.x1 - pane->rect.x0 - 2 * m->inset), m->pill, m);
        }
        if (entry && state->torrent.fileCount && state->torrentSkip) {
            Prog__InspectorTorrent(state, entry, m);
        } else if (text && state->previewHex) {
            Prog__InspectorHex(state, m);
        } else if (text) {
            Prog__InspectorText(state, m);
        } else if (pdf) {
            Prog__InspectorPdf(state, m);
        } else if (image && Prog_IsAudio(entry->file.name)) {
            // An audio file's facts over its waveform, which takes the rest.
            // Its cover, or where one goes, comes first, which a picture dropped on replaces.
            b32 coverable = state->previewCover.u64[0] || (Prog_AudioHoldsCover(entry->file.name) && state->previewTags.read && !Prog_Distant(state));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(3 * m->row + m->inset));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, 0 });
            UI_Parent(UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFacts")), UI_Flag_Clip)) {
                if (coverable) Prog__InspectorCover(state, state->previewCover, false, 3 * m->row, m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(3 * m->row));
                UI_SetNextChildrenLayout(UI_Layout_Vertical);
                // Its title, and who it is by and from, as its tags have them, the file's name being in the toolbar; one without them shows as any file does.
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                    String title = state->previewTags.values[0], artist = state->previewTags.values[1], album = state->previewTags.values[2];
                    String by = artist.length && album.length ? StrFormat(&state->frameArena, "%S · %S", artist, album) : artist.length ? artist : album;
                    if (title.length || by.length) {
                        Prog__Label(title.length ? title : entry->file.name, UI_Flex(), m->row, 0, theme->textHeading, 0);
                        Prog__Label(by.length ? by : Prog__FactsLine(state, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
                        Prog__Label(by.length ? Prog__FactsLine(state, entry) : Prog_EntryModified(&state->frameArena, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
                    } else {
                        Prog__InspectorFacts(state, entry, m);
                    }
                }
            }
            Prog__InspectorImage(state, m);
        } else if (image) {
            Prog__InspectorImage(state, m);
        } else if (measurable && state->inspectorUsage) {
            Prog__InspectorUsage(state, m);
        } else if (folder) {
            if (archive) {
                String summary = state->previewArchiveCounted ? Prog_ArchiveSummary(&state->frameArena, state->previewArchiveTotals, entry->file.size) : Tr("Counting...");
                Prog__Label(summary, UI_Flex(), m->row, m->inset, theme->textDim, 0);
            }
            Prog__InspectorList(state, m);
        } else {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
            UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorBody")), UI_Flag_Clip);
            UI_Parent(body) {
                f32 room = (pane->rect.x1 - pane->rect.x0) - 2 * m->inset;
                if (!entry) {
                    Prog__Label(Tr("Nothing to preview"), UI_Flex(), m->row, 0, theme->textDim, 0.5f);
                } else {
                    // A picture as wide as the pane, but no taller than half of it.
                    f32 side = floorf(MinF32(room, MaxF32(0, (body->rect.y1 - body->rect.y0) * 0.5f)));
                    // A model takes all the height its details leave, to be turned in.
                    f32 belowModel = 3 * m->row + 2 * m->inset;
                    if (model && body->rect.y1 - body->rect.y0 > belowModel) {
                        Prog__InspectorModel(state, floorf(body->rect.y1 - body->rect.y0 - belowModel), m);
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                    } else if (state->previewPicture && side > 0) {
                        UI_SetNextPrefWidth(UI_Flex());
                        UI_SetNextPrefHeight(UI_Pixels(side));
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextImage(state->previewTexture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ side, side }, (R_Color){ 1, 1, 1, 1 });
                        UI_AddBlock(UI_Flag_DrawImage);
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                    }
                    Prog__InspectorFacts(state, entry, m);
                    // One on a server that is too large to bring down unasked waits for its button.
                    if (state->previewOffered && !state->previewJob) {
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                        UI_Interaction download = Prog__ActionButton(S("InspectorDownload"), Tr("Download and Show"), true, m);
                        if (download.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorDownload, 0, 0, download.clickOrder);
                    }
                    // A file inside an archive is taken out before it shows, which a large one takes a while for.
                    P_Progress *taking = state->previewJob ? ((Prog_JobInput *)state->previewJob->input)->progress : NULL;
                    u64 total = taking ? atomic_load(&taking->totalBytes) : 0, done = total ? Min(atomic_load(&taking->doneBytes), total) : 0;
                    if (total && UI->nowMicroseconds - Min(state->previewSubmitted, UI->nowMicroseconds) >= 400000) {
                        f32 part = (f32)((f64)done / (f64)total), barWidth = floorf(MinF32(room, m->line * 16)), barHeight = MaxF32(3, floorf(4 * m->scale));
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                        const char *doing = P_IsServerPath(state->previewPath) ? TrF("Downloading it to preview, %u%%") : TrF("Extracting it from the archive to preview, %u%%");
                        Prog__Label(StrFormat(&state->frameArena, doing, (u32)(part * 100)), UI_Flex(), m->row, 0, theme->text, 0);
                        UI_SetNextPrefWidth(UI_Pixels(barWidth));
                        UI_SetNextPrefHeight(UI_Pixels(barHeight));
                        UI_SetNextCornerRadius(barHeight * 0.5f);
                        UI_SetNextColors((UI_Colors){ .background = theme->track });
                        UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_Clip);
                        UI_Parent(track) {
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                            UI_SetNextPrefWidth(UI_Pixels(floorf(barWidth * part)));
                            UI_SetNextPrefHeight(UI_Pixels(barHeight));
                            UI_SetNextCornerRadius(barHeight * 0.5f);
                            UI_SetNextColors((UI_Colors){ .background = theme->accent });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                        Prog__Label(StrFormat(&state->frameArena, TrF("%S of %S"), Prog_FormatSize(&state->frameArena, done), Prog_FormatSize(&state->frameArena, total)), UI_Flex(), m->row, 0,
                                    theme->textDim, 0);
                    }
                    if (taking) UI_WakeAt(UI->nowMicroseconds + Prog_ProgressMicroseconds);
                }
            }
        }
        // The footer: the text's filter, then its encoding, its line count and its size in points; a folder's list has its own status bar.
        f32 radius = floorf(10.4f * s + 0.5f);
        UI_Block *footer = NULL;
        if (!folder) {
            UI_SetNextChildrenPadding((UI_Padding){ -radius, 0, -radius, 0 });
            footer = Prog__Box(UI_Flex(), UI_Pixels(m->pill), UI_Layout_Horizontal, theme->background, 0);
        }
        if (footer) UI_Parent(footer) {
            // In the hex view the box finds bytes, written as hex, or text.
            if (text) Prog__InspectorFilterBox(state, state->previewHex ? Tr("Find bytes or text...") : StrFormat(&state->frameArena, TrF("Filter %u lines..."), state->previewWindowed && state->textIndex.done ? (u32)Min(state->textIndex.lines, (u64)UINT32_MAX) : state->previewLineCount), m);
            // What is done with a video or a torrent, where a text's filter goes; a video's frame has its scale after them.
            b32 video = entry && Prog_IsVideo(entry->file.name);
            b32 tools = entry && (video || Prog_IsTorrent(entry->file.name));
            if (tools) {
                f32 scaleRoom = image && video ? floorf(m->line * 2.4f) + 2 * radius + m->gap + floorf(9.6f * s + 0.5f) : 0;
                Prog__Spacer(UI_Pixels(radius + m->inset), UI_Pixels(m->pill));
                Prog__InspectorTools(state, entry, 0, true, MaxF32(0, pane->rect.x1 - pane->rect.x0 - 2 * m->inset - scaleRoom), m);
                Prog__Spacer(UI_Flex(), UI_Pixels(m->pill));
            // An image's type, size and date there, the name being in the toolbar, cut short of the scale beside it.
            } else if (image && !Prog_IsAudio(entry->file.name)) {
                String facts = StrFormat(&state->frameArena, "%S, %S", Prog__FactsLine(state, entry), Prog_EntryModified(&state->frameArena, entry));
                if (state->previewImageWidth > 0 && !Prog_PreviewComing(state) && !state->pdf.pageCount) facts = StrFormat(&state->frameArena, "%d \u00D7 %d, %S", state->previewImageWidth, state->previewImageHeight, facts);
                f32 fits = MaxF32(0, pane->rect.x1 - pane->rect.x0 - radius - m->inset - floorf(m->line * 2.4f) - 2 * radius - m->gap - floorf(9.6f * s + 0.5f));
                Prog__LabelPadded(Prog__Ellipsize(&state->frameArena, m->font, facts, fits), UI_Flex(), m->pill, radius + m->inset, 0, theme->textDim, 0);
            } else {
                Prog__Spacer(UI_Flex(), UI_Pixels(m->pill));
            }
            if (pdf) {
                String pages = StrFormat(&state->frameArena, TrN(state->pdf.pageCount, "%u page", "%u pages"), state->pdf.pageCount);
                Prog__LabelPadded(pages, UI_TextContent(), m->pill, 0, radius, theme->textDim, 0);
            }
            if (image && !Prog_IsAudio(entry->file.name)) {
                // An image's scale, filled up to its own size; a waveform, which fills the view, has none.
                f32 scale = state->imageScaleMode == Prog_ImageScale_Fit ? Prog__FittedScale(state, state->imageFit) : state->imageScaleMode == Prog_ImageScale_Original ? 1 : state->imageScale;
                UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(m->stroke);
                UI_Block *zoom = Prog__Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
                zoom->props.colors.border = theme->tabBorder;
                zoom->props.childrenAlignment = (UI_Vec2){ 0, 0 };
                UI_Parent(zoom) {
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *slot = Prog__Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(slot) Prog__FillBar(StrFormat(&state->frameArena, "%u%%", (u32)(scale * 100.0f + 0.5f)), MinF32(scale, 1), m);
                }
            }
            if (text) {
                UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(m->stroke);
                UI_Block *facts = Prog__Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
                facts->props.colors.border = theme->tabBorder;
                facts->props.childrenAlignment = (UI_Vec2){ 0, 0 };
                UI_Parent(facts) {
                    f32 before = floorf(7.2f * s + 0.5f);
                    Prog__LabelPadded(state->previewHex ? NoTr("Hex") : state->previewArchive ? Tr("Archive") : S("UTF-8"), UI_TextContent(), m->pill, before, floorf(13.6f * s + 0.5f), theme->text, 0);
                    Prog__Icon(Icon_TextAlignStart, 0, m->pill, theme->icon, 0.5f, m);
                    // The lines the filter keeps out of all of them, of a big file's window those it holds until those of the whole file are
                    // found, with a plus where there were more than it holds; the whole file's once counted; for hex, the file's size.
                    u64 every = state->previewWindowed && state->textIndex.done ? state->textIndex.lines : state->textFound ? state->previewFirstLine + state->textSaved.count : state->previewLineCount;
                    u64 among = state->textFound ? every : state->previewLineCount;
                    // Finding counts its matches and which of them is selected.
                    u32 match = 0;
                    while (state->inspectorFind && match < state->findCount && state->findMatches[match] < state->previewAnchor) ++match;
                    b32 onMatch = state->inspectorFind && match < state->findCount && state->findMatches && state->findMatches[match] == state->previewAnchor;
                    String lines = state->previewHex ? Prog_FormatSize(&state->frameArena, state->hexSize)
                                 : state->inspectorFind && state->inspectorFilter.length ? StrFormat(&state->frameArena, "%u/%u", onMatch ? match + 1 : 0, state->findCount)
                                 : state->inspectorFilter.length ? StrFormat(&state->frameArena, "%u%s/%llu", state->previewKeptCount, state->textFound && state->textFind.cut ? "+" : "", (unsigned long long)among)
                                 : StrFormat(&state->frameArena, "%llu", (unsigned long long)every);
                    Prog__LabelPadded(lines, UI_TextContent(), m->pill, floorf(10.4f * s + 0.5f), floorf(12.0f * s + 0.5f), theme->text, 0);
                    // The text's size, filled from the least to the most it can be.
                    u32 points = state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize;
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *slot = Prog__Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(slot) Prog__FillBar(StrFormat(&state->frameArena, "%u", points), (f32)(points - Prog_InspectorFontMin) / (f32)(Prog_InspectorFontMax - Prog_InspectorFontMin), m);
                }
            }
        }
        // Under the line that converts, where there is one, which it leaves in sight.
        if (entry) Prog__InspectorDetails(state, entry, pane->rect.x1 - pane->rect.x0, pane->rect.y1 - pane->rect.y0, bar + lineHeight, m);
    }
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

// The sidebar with, above it in the title bar, its button at its right edge over the strip line.
// The sidebar's foot, under its list and its cards: the Settings row, which opens the Settings screen, lit while it shows and with a dot
// while a newer version waits, and the command palette's button beside it, as Sonora has its settings at the foot of its sidebar.
function void Prog__SidebarFooter(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, pad = Prog__SidebarPad(m), row = m->row, gap = floorf(4.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
    UI_SetNextPrefHeight(UI_Pixels(Prog__SidebarFooterHeight(m)));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenPadding((UI_Padding){ pad, floorf(8.0f * s + 0.5f), pad, floorf(10.0f * s + 0.5f) });
    UI_Parent(UI_AddBlock(0)) {
        UI_Key key = UI_KeyFromStr(0, S("SidebarSettings"));
        b32 open = state->settingsOpen, hot = UI->hotKey == key;
        R_Color wash = Prog__ButtonWash(key, hot, UI->activeKey == key, theme->selection);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(row));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextChildrenPadding((UI_Padding){ Prog__SidebarIndent(m), 0, 0, 0 });
        UI_SetNextCornerRadius(Prog__ButtonRadius(m));
        UI_SetNextColors((UI_Colors){ .background = open ? theme->selection : wash });
        UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Interaction click = UI_InteractionFromBlock(button);
        if (click.clicked) Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, click.clickOrder);
        Prog__NoteTooltip(state, Prog_CommandKind_OpenOptions, (String){0});
        UI_Parent(button) {
            f32 glyph = floorf(16.0f * s + 0.5f);
            R_Color ink = open ? theme->contentSelection : hot ? theme->text : theme->textDim;
            Prog__Icon(Icon_Settings, glyph, row, open ? theme->contentSelection : hot ? theme->text : theme->icon, 0.5f, m);
            // A dot in the accent color over the gear's corner while a newer version waits, which the About page offers.
            if (state->update.version.length) {
                f32 dot = floorf(6.0f * s + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ Prog__SidebarIndent(m) + glyph - floorf(dot * 0.6f), floorf((row - glyph) * 0.5f) - floorf(dot * 0.3f) });
                UI_SetNextPrefWidth(UI_Pixels(dot));
                UI_SetNextPrefHeight(UI_Pixels(dot));
                UI_SetNextCornerRadius(dot * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog__Spacer(UI_Pixels(floorf(10.0f * s + 0.5f)), UI_Pixels(row));
            Prog__Label(Prog_CommandLabel(Prog_CommandKind_OpenOptions), UI_Flex(), row, 0, ink, 0);
        }
        Prog__Spacer(UI_Pixels(gap), UI_Pixels(row));
        UI_Interaction palette = Prog__TextButton(S("SidebarPalette"), Icon_Terminal, m->icons, UI_Pixels(row), row, 0, theme->icon, theme->text, theme->iconDisabled, true, m);
        if (palette.clicked) Prog_QueueCommand(state, Prog_CommandKind_CommandPalette, 0, 0, palette.clickOrder);
        Prog__NoteTooltip(state, Prog_CommandKind_CommandPalette, (String){0});
    }
}

function void Prog__SidebarColumn(Prog_State *state, f32 width, f32 height, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *column = UI_AddBlock(0);
    UI_Parent(column) {
        // The window's top border over the title bar, then the bar as tall as the strips beside it.
        Prog__Box(UI_Pixels(width), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        f32 strip = Prog__TitleStripHeight(m);
        UI_Block *bar = Prog__Box(UI_Pixels(width), UI_Pixels(strip), UI_Layout_Horizontal, theme->caption, 0);
        bar->props.childrenAlignment = (UI_Vec2){ 0, 0.5f };
        UI_Parent(bar) {
            // No line under it: the title bar and the sidebar are one piece of chrome, which the panels' sheet lies on. The sidebar's toggle
            // floats over its left end, staying there as the sidebar slides.
            Prog__Caption(state, S("SidebarCaption"), width, strip, 0);
        }
        R_Color chrome = theme->caption;
        UI_Block *body = Prog__Box(UI_Pixels(width), UI_Flex(), UI_Layout_Horizontal, chrome, 0);
        UI_Parent(body) {
            // The list, over the room of the progress cards at its bottom.
            UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Block *list = UI_AddBlock(0);
            UI_Parent(list) {
                Prog__Sidebar(state, m);
                if (state->sidebarCards > 0) Prog__Box(UI_Pixels(m->sidebar), UI_Pixels(state->sidebarCards), UI_Layout_Horizontal, chrome, 0);
                Prog__SidebarFooter(state, m);
            }
            // The sheet's left edge, from where its rounded corner ends.
            UI_SetNextPrefWidth(UI_Pixels(m->separator));
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Parent(UI_AddBlock(0)) {
                Prog__Spacer(UI_Pixels(m->separator), UI_Pixels(MaxF32(0, state->sheetCorner - m->separator)));
                Prog__Box(UI_Pixels(m->separator), UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
            }
        }
    }
}

// The sidebar's edge line, from `y0` down, ends at `x`. It drags by a grip 2 px wider than the line on each side, built over the panels so
// that its right side takes the pointer from them, and lights a round-ended band a pixel past each side of the line: dimly under the pointer, fully when pressed.
// The line keeps where it was taken under the pointer.
function void Prog__SidebarEdge(Prog_State *state, f32 left, f32 x, f32 y0, f32 y1, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, S("SidebarEdge"));
    b32 hot = UI->hotKey == key, active = UI->activeKey == key;
    if (hot || active) state->cursor = PlatformCursor_ResizeHorizontal;
    f32 reach = floorf(1.6f * scale + 0.5f), glow = floorf(0.8f * scale + 0.5f), line = x - m->separator;
    if (hot || active) {
        // The dim light is opaque, the selection at 35% over the list's background, so that the line does not show through it.
        R_Color color = theme->selection, under = theme->background;
        if (!active) color = (R_Color){ under.r + (color.r - under.r) * 0.35f, under.g + (color.g - under.g) * 0.35f, under.b + (color.b - under.b) * 0.35f, 1 };
        UI_SetNextFloatingOffset((UI_Vec2){ line - glow - UI->root->rect.x0, y0 - UI->root->rect.y0 });
        UI_SetNextPrefWidth(UI_Pixels(m->separator + 2 * glow));
        UI_SetNextPrefHeight(UI_Pixels(y1 - y0));
        UI_SetNextCornerRadius(m->separator * 0.5f + glow);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ line - reach - UI->root->rect.x0, y0 - UI->root->rect.y0 });
    UI_SetNextPrefWidth(UI_Pixels(m->separator + 2 * reach));
    UI_SetNextPrefHeight(UI_Pixels(y1 - y0));
    UI_Interaction drag = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable));
    if (drag.pressed) state->sidebarGrab = UI->mouse.x - line;
    if (drag.active && drag.isDragging) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_ResizeSidebar, 0, 0, 0);
        command->target = (u64)(MaxF32(UI->mouse.x - state->sidebarGrab - left, 0) / scale * 1000.0f);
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

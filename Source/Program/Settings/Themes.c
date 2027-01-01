// The themes: those built in and those in the settings folder, as text and as colors.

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

// The scheme shown, by its place as `scheme` counts them, and its name: with the system's choice in its light mode, the light one.
function u8 Prog_ShownScheme(const Prog_State *state, String *name)
{
    b32 light = state->systemScheme && !state->systemDark;
    const Prog_FontName *named = light ? &state->lightSchemeName : &state->schemeName;
    if (name) *name = StrMake(named->text, named->length);
    return light ? state->lightScheme : state->scheme;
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

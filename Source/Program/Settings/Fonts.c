// The fonts: the one the interface carries, and the list to choose from.

// The family an option's font is drawn in without one of the settings' own, as the system matches the default.
function String Prog_FontDefault(const Prog_State *state, Prog_Option option)
{
    const Prog_FontName *used = option == Prog_Option_InspectorFont ? &state->settings.inspectorFontUsed : &state->settings.fontUsed;
    return StrMake(used->text, used->length);
}

// The family an option's font is drawn in: the settings' own, or the default's.
function String Prog__FontChosen(const Prog_State *state, Prog_Option option)
{
    const Prog_FontName *font = option == Prog_Option_InspectorFont ? &state->options.inspectorFont : &state->options.font;
    return font->length ? StrMake(font->text, font->length) : Prog_FontDefault(state, option);
}

// The font picker's rows: the families whose names hold the text, then those with its letters in order.
function u32 Prog_FontMatches(const Prog_State *state, u32 *out)
{
    String text = Prog_EditText(&state->palette.text);
    u32 count = 0;
    for (u32 tier = 0; tier < 2; ++tier) {
        for (u64 i = 0; i < state->settings.fontCount; ++i) {
            String name = state->settings.fontNames[i];
            b32 named = Prog_ContainsFolded(name, text), letters = !named && Prog_FilterMatch(name, text, NULL);
            if ((tier == 0 && named) || (tier == 1 && letters)) out[count++] = (u32)i;
        }
    }
    return count;
}

// Every font family by name, each once, though a system lists some more than once.
typedef struct Prog__FontsListed {
    String *names;
    u64 count;
} Prog__FontsListed;

function void Prog__FontsRun(P_Job *job)
{
    Prog__FontsListed *result = job->result = ArenaPushStruct(&job->arena, Prog__FontsListed);
    // Inter, which Lantern carries, whether the system has it or not.
    ArrayStr found = PlatformFontFamilies(&job->arena);
    String *names = ArenaPushArray(&job->arena, found.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i <= found.header.count; ++i) {
        String name = i < found.header.count ? found.v[i] : Prog_DefaultFont;
        u64 at = count;
        while (at && Prog_CompareNames(names[at - 1], name) > 0) --at;
        if ((at && Prog_EqualFolded(names[at - 1], name)) || !name.length || name.value[0] == '@') continue;
        MemMove(&names[at + 1], &names[at], (count - at) * sizeof(String));
        names[at] = name;
        ++count;
    }
    result->names = names;
    result->count = count;
}

function b32 Prog__FontsDone(Prog_State *state, P_Job *job)
{
    if (state->settings.fontsJob == job) state->settings.fontsJob = NULL;
    if (!job->result || P_IsCancelled(&job->cancelToken)) return false;
    ArenaRelease(&state->settings.fontsArena);
    state->settings.fontsArena = job->arena;
    job->arena = (Arena){0};
    const Prog__FontsListed *listed = job->result;
    state->settings.fontNames = listed->names;
    state->settings.fontCount = listed->count;
    // The picker, open meanwhile, goes to the family the option has.
    if (state->palette.open && state->palette.mode == Prog_PaletteMode_Fonts && !state->palette.text.length) Prog_OpenFontPicker(state, (Prog_Option)state->settings.fontOption);
    return true;
}

global const Prog_JobType Prog_FontsJob = { .name = "Fonts", .queue = Prog_Queue_Quick, .run = Prog__FontsRun, .done = Prog__FontsDone };

// The font dropdown for `option`, over the Settings screen, on the family it has; the families are listed in a job the first time.
function void Prog_OpenFontPicker(Prog_State *state, Prog_Option option)
{
    Prog_CloseMenu(state);
    if (!state->palette.open || state->palette.mode != Prog_PaletteMode_Fonts) state->settings.fontAnchor = (R_Rect){0};
    state->palette.open = true;
    state->palette.mode = Prog_PaletteMode_Fonts;
    state->palette.text = (Prog_TextEdit){0};
    state->settings.fontOption = (u8)option;
    state->palette.highlight = 0;
    state->palette.wheeled = false;
    state->palette.wheelRows = 0;
    String current = Prog__FontChosen(state, option);
    for (u64 i = 0; i < state->settings.fontCount; ++i) {
        if (Prog_EqualFolded(state->settings.fontNames[i], current)) state->palette.highlight = (u32)i;
    }
    if (state->settings.fontNames || state->settings.fontsJob) return;
    state->settings.fontsJob = Prog_JobCreate(state, &Prog_FontsJob, Prog_JobOwner_Window);
    P_JobSubmit(state->settings.fontsJob);
}

// Back to the Settings screen from the font dropdown.
function void Prog_CloseFontPicker(Prog_State *state)
{
    state->palette.open = false;
    state->palette.wheelRows = 0;
}

// The color picker for the color of `option`, which only a custom scheme has.
function void Prog_OpenColorPicker(Prog_State *state, Prog_Option option)
{
    if (Prog_ShownScheme(state, NULL) < Prog_BuiltInSchemes || option < Prog_Option_ColorClear || option > Prog_Option_ColorCodeHeading) return;
    state->settings.colorPicking = true;
    state->settings.colorOption = (u8)option;
    state->settings.pickerOriginal = state->settings.schemeGroups[option - Prog_Option_ColorClear];
    state->settings.pickerAt = UI ? UI->mouse : (UI_Vec2){0};
    state->settings.pickerField = 0;
    state->settings.pickerSquareHue = -1;
    R_Color color = Prog_OptionColor(state, option);
    Prog_RgbToHsb(color, &state->settings.pickerHue, &state->settings.pickerSaturation, &state->settings.pickerBrightness);
}

// The interface's font, Inter, under the SIL Open Font License (Lib/Inter/LICENSE).
global const u8 Prog__InterFont[] = {
#embed "../../Lib/Inter/Inter-Regular.ttf"
};

// Where a family's glyphs come from: Inter from the copy Lantern carries, falling back as the system's sans-serif font does, and any other
// family from the system.
function PlatformFontSource Prog_FontSource(String family)
{
    return StrIsEqual(family, Prog_DefaultFont) ? (PlatformFontSource){ .family = Prog_FallbackFont, .data = Prog__InterFont, .size = sizeof(Prog__InterFont) } : (PlatformFontSource){ .family = family };
}

function void Prog_ReleaseFontPreviews(Prog_State *state)
{
    for (u32 i = 0; i < CArrayCount(state->settings.fontPreviews); ++i) {
        if (!state->settings.fontPreviews[i].family) continue;
        R_FontRelease(&state->settings.fontPreviews[i].font);
        ArenaRelease(&state->settings.fontPreviews[i].arena);
        state->settings.fontPreviews[i] = (typeof(state->settings.fontPreviews[i])){0};
    }
}

// Family `family` at `pixels`, or NULL while it is not made yet or cannot be. Opening a font takes a moment, so a frame makes at most
// `*budget` of them and asks for another frame for the rest; a slot drawn this frame is never let go in it.
function const R_Font *Prog__FontPreview(Prog_State *state, u64 family, f32 pixels, u32 *budget)
{
    u32 free = UINT32_MAX;
    for (u32 i = 0; i < CArrayCount(state->settings.fontPreviews); ++i) {
        typeof(state->settings.fontPreviews[0]) *slot = &state->settings.fontPreviews[i];
        if (slot->family == family + 1 && slot->pixels == pixels) {
            slot->frame = UI->frameIndex;
            return slot->made ? &slot->font : NULL;
        }
        if (slot->frame == UI->frameIndex && slot->family) continue;
        if (free == UINT32_MAX || !slot->family || (state->settings.fontPreviews[free].family && slot->frame < state->settings.fontPreviews[free].frame)) free = i;
    }
    if (free == UINT32_MAX) return NULL;
    if (!*budget) {
        UI->animating = true;
        return NULL;
    }
    --*budget;
    typeof(state->settings.fontPreviews[0]) *slot = &state->settings.fontPreviews[free];
    R_FontRelease(&slot->font);
    ArenaRelease(&slot->arena);
    *slot = (typeof(*slot)){ .family = family + 1, .frame = UI->frameIndex, .pixels = pixels };
    slot->made = R_FontCreate(&slot->arena, Prog_FontSource(state->settings.fontNames[family]), pixels, &slot->font);
    return slot->made ? &slot->font : NULL;
}

// The font dropdown under the Font or Inspector Font option it opened from, over Options: a search row, which takes what is typed, over the
// families, each named in itself, with the one the option has checked. It opens upward where the window has no room below.
function void Prog_FontsDropdown(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    // A press anywhere else closes it, back to the Settings screen.
    Prog_CloseOutside(state, S("FontsCatcher"), Prog_CommandKind_PaletteClose, 0);
    u32 *matches = ArenaPushArray(frame, state->settings.fontCount + 1, u32);
    u32 count = Prog_FontMatches(state, matches);
    state->palette.highlight = count ? Min(state->palette.highlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f);
    f32 field = floorf(28.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line, radius = floorf(6.4f * s + 0.5f), gap = floorf(0.8f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("FontsReveal")));
    row = floorf(row * look.scale + 0.5f);
    // Under its button, or where it was last seen while it is out of sight, as for a frame where its row is not built.
    UI_Block *button = UI_Find(UI_KeyFromStr(0, StrFormat(frame, "OptionFont/%u", (u32)state->settings.fontOption)));
    if (button && button->rect.x1 > button->rect.x0) state->settings.fontAnchor = button->rect;
    R_Rect anchor = state->settings.fontAnchor.x1 > state->settings.fontAnchor.x0 ? state->settings.fontAnchor : (R_Rect){ view.x0 + (view.x1 - view.x0) * 0.5f, view.y0, view.x0 + (view.x1 - view.x0) * 0.5f, view.y0 };
    f32 width = MaxF32(anchor.x1 - anchor.x0, floorf(280.0f * s + 0.5f));
    f32 x = UI_Clamp(anchor.x0 - view.x0, 0, MaxF32(0, view.x1 - view.x0 - width));
    // Up to twelve families at once, below the button or above it, whichever has room for more.
    f32 below = view.y1 - anchor.y1 - gap, above = anchor.y0 - view.y0 - gap, chrome = field + line + 2 * pad;
    b32 up = below < chrome + 6 * row && above > below;
    u32 visible = (u32)UI_Clamp(floorf(((up ? above : below) - chrome + line) / row), 1, 12);
    if (!state->palette.wheeled && state->palette.highlight < state->palette.scroll) state->palette.scroll = state->palette.highlight;
    if (!state->palette.wheeled && state->palette.highlight >= state->palette.scroll + visible) state->palette.scroll = state->palette.highlight - visible + 1;
    state->palette.scroll = count > visible ? Min(state->palette.scroll, count - visible) : 0;
    u32 first = state->palette.scroll, shown = Min(count - Min(first, count), visible);
    f32 listHeight = (f32)Max(shown, 1u) * row - line + 2 * pad, height = field + line + listHeight;
    f32 y = up ? anchor.y0 - view.y0 - gap - height : anchor.y1 - view.y0 + gap;
    // The interface's own size: 9 points.
    f32 previewPixels = floorf(12.0f * s + 0.5f);
    u32 budget = 4;
    state->settings.fontPreviewsShown = true;
    Prog_Popup popup = { .x = x, .y = y, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .edge = line, .fill = theme->menu };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Fonts")), &popup, UI_Flag_LeftMouseClickable, m);
    String current = Prog__FontChosen(state, (Prog_Option)state->settings.fontOption);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(10.4f * s + 0.5f), 0, inset, 0 });
        UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog_SearchIcon(floorf(20.8f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
                if (!state->palette.text.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Search fonts..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog_EditContents(&state->palette.text, 0, textTop, true, m);
            }
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        // Room on the right for the scroll bar while there is one.
        b32 scrolls = count > visible;
        f32 bar = floorf(4.8f * s + 0.5f), gutter = scrolls ? floorf(12.8f * s + 0.5f) : 0;
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset + gutter, pad });
        UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) Prog_Label(state->settings.fontsJob ? Tr("Listing the installed fonts...") : Tr("No font has that name"), UI_Flex(), row - line, floorf(8.0f * s + 0.5f), theme->textDim, 0);
            for (u32 i = first; i < first + shown; ++i) {
                String name = state->settings.fontNames[matches[i]];
                b32 chosen = Prog_EqualFolded(name, current);
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Font/%S", name));
                b32 highlighted = i == state->palette.highlight, hot = UI->hotKey == key && !highlighted;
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
                    u8 *marks = state->palette.text.length ? ArenaPushArray(frame, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->palette.text), marks);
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
                    UI_Parent(texts) Prog_MarkedText(name, marks, font, lineHeight, ink);
                    // The family the option has now.
                    if (chosen) Prog_IconBlock(Icon_Check, floorf(24.0f * s + 0.5f), face, ink, 0.5f, m);
                }
                if (i + 1 < first + shown) Prog_Spacer(UI_Flex(), UI_Pixels(line));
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

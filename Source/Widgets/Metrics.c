// The sizes everything is laid out by. They derive from the font's line height so the layout keeps its proportions at any font size and
// display scale.

// The text's size in pixels, its em, or as near as its line height tells where the font does not say.
function f32 Prog__TextPixels(const R_Font *font)
{
    return font->pixelSize > 0 ? font->pixelSize : font->lineHeight / 1.2f;
}

// `design` pixels at the scale, as Sonora sizes its controls, or `lines` times the text's size where that is more, so that a larger text
// still fits.
function f32 Prog__Roomy(const R_Font *font, f32 design, f32 lines, f32 scale)
{
    return MaxF32(floorf(design * scale + 0.5f), floorf(Prog__TextPixels(font) * lines + 0.5f));
}

// A control's height, Sonora's: list rows, the column header, the sidebar's rows and the pills are as tall.
function f32 Prog_RowHeight(const R_Font *font, f32 scale)
{
    return Prog__Roomy(font, 32.0f, 2.0f, scale);
}

function Prog_Metrics Prog__Metrics(const R_Font *font, const R_Font *icons, f32 scale)
{
    f32 line = font->lineHeight;
    // The title strip, a pixel shorter than the bar, is as tall as Sonora's title bar.
    f32 title = Prog__Roomy(font, 36.0f, 2.4f, scale);
    return (Prog_Metrics){
        .font = font,
        .detail = font,
        .section = font,
        .title = font,
        .icons = icons,
        .iconsSmall = icons,
        .iconsMedium = icons,
        .line = line,
        .row = Prog_RowHeight(font, scale),
        .bar = title + floorf(0.8f * scale + 0.5f),
        .pill = Prog_RowHeight(font, scale),
        .separator = MaxF32(1.0f, floorf(1.6f * scale + 0.5f)),
        .stroke = 1.2f * scale,
        .sidebar = floorf(Prog_SidebarDefault * scale + 0.5f),
        .inset = floorf(15.0f * scale + 0.5f),
        .gap = floorf(8.0f * scale + 0.5f),
        .iconSlot = floorf(30.0f * scale + 0.5f),
        .radius = 3.0f * scale,
        .scale = scale,
    };
}

// The metrics of a frame as the settings have them: the spacing, the borders and the sidebar's width, with the fonts the app made.
function Prog_Metrics Prog__FrameMetrics(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    Prog_Metrics metrics = Prog__Metrics(font, icons, scale);
    if (state->sidebarWidth > 0) metrics.sidebar = floorf(state->sidebarWidth * scale + 0.5f);
    // Spacing moves the rows apart or together from the default 4, two pixels a step at 125%.
    metrics.row = MaxF32(metrics.line + 2, metrics.row + (f32)state->spacingShift * floorf(1.6f * scale + 0.5f));
    // The border size is in pixels at any scale: the outlines' as it is, half pixels drawn soft, and the lines between areas, which the
    // layout sizes boxes by, in the nearest whole pixels, so that they stay crisp.
    f32 border = 1 + 0.5f * (f32)state->borderSize;
    metrics.stroke = border;
    metrics.separator = floorf(border + 0.5f);
    metrics.detail = state->smallFont ? state->smallFont : font;
    metrics.section = state->sectionFont ? state->sectionFont : font;
    metrics.title = state->titleFont ? state->titleFont : font;
    metrics.iconsSmall = state->smallIcons ? state->smallIcons : icons;
    metrics.iconsMedium = state->mediumIcons ? state->mediumIcons : icons;
    return metrics;
}

function f32 Prog__CaretWidth(const Prog_Metrics *m)
{
    return MaxF32(1.0f, floorf(1.6f * m->scale + 0.5f));
}

function UI_Block *Prog__Box(UI_Size width, UI_Size height, UI_Layout layout, R_Color background, UI_Flags flags)
{
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(height);
    UI_SetNextChildrenLayout(layout);
    // Horizontal strips center their items vertically; vertical stacks start at the top.
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, layout == UI_Layout_Horizontal ? 0.5f : 0 });
    UI_SetNextColors((UI_Colors){ .background = background });
    return UI_AddBlock(UI_Flag_DrawBackground | flags);
}

function void Prog__Spacer(UI_Size width, UI_Size height)
{
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(height);
    UI_AddBlock(0);
}

function void Prog__LabelPadded(String text, UI_Size width, f32 height, f32 left, f32 right, R_Color color, f32 alignX)
{
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
    UI_SetNextTextAlignment((UI_Vec2){ alignX, 0.5f });
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(text);
    UI_AddBlock(UI_Flag_DrawText | UI_Flag_Clip);
}

function R_Color Prog__FloatingFill(void)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    return theme->background.a < 1 ? theme->menu : theme->background;
}

// The menus' color, opaque enough to read over what is under it, for a box with no blur to set it apart, as a dragged tab.
function R_Color Prog__ReadableFill(void)
{
    R_Color result = Prog_CurrentTheme()->menu;
    result.a = MaxF32(result.a, 0.9f);
    return result;
}

// How far a floating box blurs what is under it: only where its fill lets that show through, as in the transparent theme.
// With no blur set there, -1, which tints what is under it unblurred the same way.
function f32 Prog__FloatingBlur(const Prog_Metrics *m)
{
    if (Prog_CurrentTheme()->menu.a >= 1) return 0;
    f32 blur = floorf(Prog_GlassBlur * m->scale + 0.5f);
    return blur > 0 ? blur : -1;
}

function void Prog__Label(String text, UI_Size width, f32 height, f32 padding, R_Color color, f32 alignX)
{
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenPadding((UI_Padding){ padding, 0, padding, 0 });
    UI_SetNextTextAlignment((UI_Vec2){ alignX, 0.5f });
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(text);
    UI_AddBlock(UI_Flag_DrawText | UI_Flag_Clip);
}

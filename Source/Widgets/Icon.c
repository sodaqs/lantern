// The icons drawn from the icon font or by hand.

// The glyph of a two-way control, for the block added next: `from` while off and `to` while on, `from` turned by `radians` while it changes,
// which `key` keeps the turn of, eased out. At rest it is the glyph itself, which lands on whole pixels as a turned one may not.
function String Prog__TurnGlyph(UI_Key key, b32 on, String from, String to, f32 radians)
{
    f32 turn = UI_Steady(UI_KeyFromStr(key, S("Turn")), on ? 1.0f : 0.0f, 0.15f);
    if (turn <= 0) return from;
    if (turn >= 1) return to;
    // Quick away from where it was, gentle into place, whichever way it turns.
    f32 eased = on ? 1 - (1 - turn) * (1 - turn) * (1 - turn) : turn * turn * turn;
    UI_SetNextRotation(eased * radians);
    return from;
}

// The arrow of something that folds, pointing right while folded and down while open.
function String Prog_FoldGlyph(UI_Key key, b32 open) { return Prog__TurnGlyph(key, open, Icon_ChevronRight, Icon_ChevronDown, 1.5707964f); }

// An icon at the smaller size, for the breadcrumbs' separators.
function void Prog_SmallIcon(String icon, f32 width, f32 height, R_Color color, f32 alignX, const Prog_Metrics *m)
{
    UI_SetNextFont(m->iconsSmall);
    Prog_Label(icon, width > 0 ? UI_Pixels(width) : UI_TextContent(), height, 0, color, alignX);
}

// The header's sort arrow in the middle of a `width` by `height` slot: a solid head on a short stem, pointing up or `down`, in whole pixels.
function void Prog_SortArrow(b32 down, f32 width, f32 height, R_Color color, const Prog_Metrics *m)
{
    f32 rows = MaxF32(2, floorf(3.2f * m->scale + 0.5f)), stem = MaxF32(1, floorf(1.6f * m->scale + 0.5f)), tail = floorf(4.8f * m->scale + 0.5f);
    f32 top = floorf((height - rows - tail) * 0.5f), middle = floorf(width * 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) {
        // The head widens a pixel on each side per row, from the stem's width at its point.
        for (f32 r = 0; r < rows; ++r) {
            f32 across = stem + 2 * r;
            UI_SetNextFloatingOffset((UI_Vec2){ middle - floorf(across * 0.5f), down ? top + tail + rows - 1 - r : top + r });
            UI_SetNextPrefWidth(UI_Pixels(across));
            UI_SetNextPrefHeight(UI_Pixels(1));
            UI_SetNextColors((UI_Colors){ .background = color });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_SetNextFloatingOffset((UI_Vec2){ middle - floorf(stem * 0.5f), down ? top : top + rows });
        UI_SetNextPrefWidth(UI_Pixels(stem));
        UI_SetNextPrefHeight(UI_Pixels(tail));
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

function void Prog_IconBlock(String icon, f32 width, f32 height, R_Color color, f32 alignX, const Prog_Metrics *m)
{
    UI_SetNextFont(m->icons);
    Prog_Label(icon, width > 0 ? UI_Pixels(width) : UI_TextContent(), height, 0, color, alignX);
}

// The search glass where Prog_IconBlock would put its glyph, `down` lower, drawn as a ring and a handle: the glyph's ring is off the center of
// its square, so that it lands unevenly on the pixels at most sizes, while this one's is a whole number of them across, at whole pixels.
function void Prog_SearchIcon(f32 width, f32 height, R_Color color, f32 alignX, f32 down, const Prog_Metrics *m)
{
    // Lucide's glass, as every icon; `down` moves it below the middle of its line.
    Prog_IconBlock(Icon_Search, width, height, color, alignX, m);
    if (down != 0) UI->parent->last->props.childrenPadding.top += down * 2;
}

// A dashed outline around the current parent, `width` x `height`, its dashes starting `inset` from the corners.
function void Prog_DashedOutline(f32 width, f32 height, f32 inset, R_Color color, const Prog_Metrics *m)
{
    f32 thickness = MaxF32(1, floorf(m->scale));
    f32 dash = floorf(5.0f * m->scale + 0.5f), gap = floorf(2.5f * m->scale + 0.5f);
    for (u32 edge = 0; edge < 4; ++edge) {
        b32 horizontal = edge < 2;
        f32 length = (horizontal ? width : height) - inset;
        for (f32 at = inset; at < length; at += dash + gap) {
            f32 piece = MinF32(dash, length - at);
            UI_Vec2 offset = horizontal ? (UI_Vec2){ at, edge == 0 ? 0 : height - thickness } : (UI_Vec2){ edge == 2 ? 0 : width - thickness, at };
            UI_SetNextFloatingOffset(offset);
            UI_SetNextPrefWidth(UI_Pixels(horizontal ? piece : thickness));
            UI_SetNextPrefHeight(UI_Pixels(horizontal ? thickness : piece));
            UI_SetNextColors((UI_Colors){ .background = color });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
}

// An icon glyph in a bottom bar's pill. The icon font sets its glyphs higher in their line than the text's, so it is moved down to center
// its ink on the pill, as the text's is.
function void Prog_StatusIcon(String icon, f32 width, f32 height, R_Color color, const Prog_Metrics *m)
{
    Prog_IconBlock(icon, width, height, color, 0.5f, m);
    UI->parent->last->props.childrenPadding.top = 2 * floorf(0.8f * m->scale + 0.5f);
}

// A rectangle of an icon drawn from them, filled, or outlined `border` thick.
function void Prog_IconRect(f32 x, f32 y, f32 width, f32 height, R_Color color, f32 border, f32 radius)
{
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    if (border > 0) UI_SetNextBorderThickness(border);
    UI_SetNextColors((UI_Colors){ .background = color, .border = color });
    UI_AddBlock(UI_Flag_Floating | (border > 0 ? UI_Flag_DrawBorder : UI_Flag_DrawBackground));
}

// A dashed outline with round corners, `width` by `height` at `x`, `y` in the parent: the corners are cut from a rounded outline,
// and the edges between them dashes of `dash` with gaps of `gap`.
function void Prog__RoundDashedOutline(f32 x, f32 y, f32 width, f32 height, f32 radius, f32 thick, f32 dash, f32 gap, R_Color color)
{
    for (u32 corner = 0; corner < 4; ++corner) {
        b32 right = (b32)(corner & 1), lower = (b32)(corner >> 1);
        UI_SetNextFloatingOffset((UI_Vec2){ x + (right ? width - radius : 0), y + (lower ? height - radius : 0) });
        UI_SetNextPrefWidth(UI_Pixels(radius));
        UI_SetNextPrefHeight(UI_Pixels(radius));
        UI_Block *clip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
        UI_Parent(clip) {
            UI_SetNextFloatingOffset((UI_Vec2){ right ? -radius : 0, lower ? -radius : 0 });
            UI_SetNextPrefWidth(UI_Pixels(2 * radius));
            UI_SetNextPrefHeight(UI_Pixels(2 * radius));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(thick);
            UI_SetNextColors((UI_Colors){ .border = color });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
        }
    }
    for (u32 side = 0; side < 4; ++side) {
        b32 across = side < 2;
        f32 length = (across ? width : height) - 2 * radius;
        for (f32 at = 0; at < length; at += dash + gap) {
            f32 piece = MinF32(dash, length - at);
            f32 px = across ? x + radius + at : (side == 2 ? x : x + width - thick);
            f32 py = across ? (side == 0 ? y : y + height - thick) : y + radius + at;
            UI_SetNextFloatingOffset((UI_Vec2){ px, py });
            UI_SetNextPrefWidth(UI_Pixels(across ? piece : thick));
            UI_SetNextPrefHeight(UI_Pixels(across ? thick : piece));
            UI_SetNextColors((UI_Colors){ .background = color });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
}

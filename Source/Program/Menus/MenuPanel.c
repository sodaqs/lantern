// A menu as it is drawn, its submenus joined to it.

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
function UI_Block *Prog_JoinPiece(R_Rect rect, f32 mirror, UI_Vec2 origin, R_Color background, UI_Flags flags)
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
    UI_Block *holder = Prog_JoinPiece(clip, mirror, origin, (R_Color){0}, UI_Flag_Clip);
    R_Rect shown = Prog__Mirror(clip, mirror);
    UI_Parent(holder) {
        UI_SetNextCornerRadius(radius);
        UI_SetNextOpacity(opacity);
        UI_SetNextShape(Prog__MirrorShape(shape, mirror) | (fill ? R_Shape_Inverted : 0));
        if (fill) {
            UI_SetNextBlur(Prog_FloatingBlur(m));
            Prog_JoinPiece(box, mirror, (UI_Vec2){ shown.x0, shown.y0 }, Prog_CurrentTheme()->menu, UI_Flag_DrawBackground);
        } else {
            UI_SetNextBorderThickness(m->stroke);
            Prog_JoinPiece(box, mirror, (UI_Vec2){ shown.x0, shown.y0 }, (R_Color){0}, UI_Flag_DrawBorder);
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
    UI_Block *holder = Prog_JoinPiece((R_Rect){ origin.x, origin.y, origin.x, origin.y }, 0, origin, (R_Color){0}, 0);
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
    f32 line = m->separator, gap = floorf(4.0f * m->scale + 0.5f), buttonWidth = floorf(MinF32(width / (f32)Max(state->options.quickCount, 1u), Prog_ToolbarButtonWidth(m) * 1.6f));
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Block *row = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(row) {
        for (u32 k = 0; k < state->options.quickCount; ++k) {
            u32 action = state->options.quickOrder[k];
            UI_Interaction press = Prog_TextButton(StrFormat(&state->frameArena, "QuickAction/%u", action), Prog_QuickActionIcon(action), m->icons, UI_Pixels(buttonWidth), height, 0,
                                                   theme->icon, theme->text, theme->iconDisabled, Prog_CommandAvailable(state, Prog_QuickActionCommands[action]), m);
            // Its command's name and hotkeys, drawn over the menu as the tips of a menu's own buttons are.
            Prog_DescribeTooltip(state, Prog_QuickActionCommands[action], (String){0});
            Prog_TooltipAbove(state);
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

// A menu level as it is put together: its rows, what their columns and the bands over them take, and the panel's place.
typedef struct Prog__MenuOpenLevel {
    u32 index;
    Prog_MenuPlace place;
    b32 search;       // the system menu's top level, with its search field over the items and a star on the highlighted one, which pins it to the top
    b32 quick;        // under the field is a row of buttons for the selection's commonest commands
    b32 flat;         // with inline submenus, the top level holds the open submenus' items too
    b32 opened;       // from an item in sight, which its panel may join
    // The rows by their items' places in the menu, how deep each is in the open submenus, and the chips of its hotkeys, up to three each.
    u32 *visible;
    u32 shown;
    u8 *depths;
    Prog_HotkeyChip *chips;
    u32 *chipCounts;
    u16 *chipKinds;   // the command the chips are of
    f32 rowWidth;     // the widest row's label and its chips
    f32 itemHeight, line, pad, indent, iconLeft, iconColumn, chipGap, box, star, arrow;
    f32 fieldInset, fieldHeight, searchHeight, quickButton, quickHeight;
    // The panel, and its outline where it is joined to its opener's.
    f32 x, y, width, height, gutter, radius, opacity;
    b32 scrolls, joined;
    Prog_MenuJoin join;
    // Each row's key, its place in the list and where it is on its way there, and inline, the row whose submenu it is in, the row before it
    // that is less deep, or UINT32_MAX.
    UI_Key *keys;
    f32 *placed, *slid;
    u32 *owners;
    f32 rowsHeight, across;
} Prog__MenuOpenLevel;

// Measures the rows of `level` and the bands over them, and finds the rows' hotkeys.
function void Prog__MenuMeasure(Prog_State *state, Prog__MenuOpenLevel *level, const Prog_Metrics *m)
{
    // Rows inset from the panel edge, an icon column that every label lines up after, and hairline separators that lie on the boundary
    // between two rows rather than taking room of their own.
    level->indent = floorf(24.0f * m->scale + 0.5f);
    level->itemHeight = m->row;
    level->line = m->separator;
    level->pad = floorf(6.0f * m->scale + 0.5f);
    // Lantern's own menus show each hotkey in a chip and toggles as a box at the end.
    level->chipGap = floorf(3.2f * m->scale + 0.5f);
    level->box = floorf(16.0f * m->scale + 0.5f);
    level->chips = ArenaPushArray(&state->frameArena, Max(level->shown, 1u) * 3, Prog_HotkeyChip);
    level->chipCounts = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u32);
    level->chipKinds = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u16);
    level->iconLeft = floorf(7.0f * m->scale + 0.5f);
    level->iconColumn = (f32)state->icons.size + floorf(8.0f * m->scale + 0.5f);
    // The search field is a band across the top in the inner color, over a line and a little room before the items.
    level->fieldInset = floorf(2.4f * m->scale + 0.5f), level->fieldHeight = floorf(30.4f * m->scale + 0.5f);
    level->searchHeight = level->search ? level->fieldInset + level->fieldHeight + level->line + floorf(4.0f * m->scale + 0.5f) - level->pad : 0;
    level->quickButton = Prog_ToolbarButtonHeight(m) + floorf(4.0f * m->scale + 0.5f);
    level->quickHeight = level->quick ? level->quickButton + level->line + floorf(4.0f * m->scale + 0.5f) : 0;
    // The widest row's label and its chips together, rather than the longest label and the most chips of any rows.
    level->rowWidth = 0, level->height = 2 * level->pad + level->searchHeight + level->quickHeight;
    b32 anySubmenu = false;
    for (u32 i = 0; i < level->shown; ++i) {
        const P_MenuItem *item = Prog_MenuItemAt(state, level->visible[i]);
        level->height += item->separator ? 0 : level->itemHeight;
        f32 labelWidth = R_TextWidth(m->font, item->label) + level->depths[i] * level->indent, hotkeyWidth = 0;
        anySubmenu |= item->childCount != 0;
        if (!item->separator) {
            // A system item shows the hotkeys of the Lantern command that does the same.
            Prog_MenuCommand own;
            const Prog_MenuCommand *command = state->menu.commands ? &state->menu.commands[level->visible[i]] : Prog__OwnMenuCommand(item, &own);
            u32 mouse = command && command->mouse.length ? 1 : 0;
            if (mouse) level->chips[i * 3] = (Prog_HotkeyChip){ .text = command->mouse, .slot = UINT8_MAX };
            Prog_CommandKind kind = command ? (Prog_CommandKind)(command->hotkeysOf ? command->hotkeysOf : command->kind) : Prog__VerbCommand(item->verb);
            level->chipKinds[i] = (u16)kind;
            level->chipCounts[i] = mouse + (kind ? Prog_HotkeyChips(&state->frameArena, state, kind, level->chips + i * 3 + mouse, 3 - mouse) : 0);
            f32 end = command && command->toggle ? level->box + m->gap : 0;
            for (u32 c = 0; c < level->chipCounts[i]; ++c) end += Prog_HotkeyChipWidth(&level->chips[i * 3 + c], m) + level->chipGap;
            if (end > 0) hotkeyWidth = end + m->inset - floorf(5.6f * m->scale + 0.5f);
        }
        level->rowWidth = MaxF32(level->rowWidth, labelWidth + hotkeyWidth);
    }
    level->arrow = anySubmenu ? m->line * 1.5f : 0;
    level->star = level->search ? floorf(24.0f * m->scale + 0.5f) : 0;
}

// Finds where the panel of `level` goes, inside the window, and how large it is as it opens.
function void Prog__MenuPlacePanel(Prog_State *state, Prog__MenuOpenLevel *level, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect;
    // A menu taller than the window fits it and scrolls, with a bar in a gutter on the right; one with inline submenus keeps where it opened, below which
    // it has the room.
    b32 placedBefore = level->flat && state->menu.topSerial == state->menu.serial + 1;
    f32 limit = placedBefore ? view.y1 - state->menu.top : view.y1 - view.y0;
    // The top level of a menu at the pointer opens to its left where it has no room to the right, and up from it where it has none below,
    // so that its first items stay by the pointer; where neither side has the room, it takes the side with more, which it fills and scrolls.
    b32 flips = level->index == 0 && state->menu.flips && state->menu.right <= 0 && !level->flat, upward = false;
    if (flips) {
        f32 roomBelow = view.y1 - level->place.y, roomAbove = state->menu.above - view.y0;
        upward = level->height > roomBelow && roomAbove > roomBelow;
        limit = MinF32(limit, upward ? roomAbove : roomBelow);
    }
    level->scrolls = level->height > limit;
    if (flips) level->height = MinF32(level->height, limit);
    level->gutter = level->scrolls ? Prog_ScrollGutter(m) : 0;
    // Wide enough for the search field's hint beside its two buttons, a little apart from them.
    f32 hintWidth = level->search ? R_TextWidth(m->font, Tr("Select a system command...")) : 0;
    f32 fieldWidth = level->search ? level->iconLeft + level->iconColumn + hintWidth + floorf(8.0f * m->scale + 0.5f) + 2 * Prog_ToolbarButtonWidth(m) + 2 * level->pad : 0;
    level->width = floorf(MinF32(MaxF32(MaxF32(level->rowWidth + level->iconLeft + level->iconColumn + m->inset + level->arrow + level->star + 2 * level->pad, fieldWidth), m->line * 12),
                                 m->line * 36)) + level->gutter;
    if (level->flat) level->width = floorf(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuWidth/%u", state->menu.serial)), level->width, level->width) + 0.5f);
    level->x = level->index == 0 && state->menu.right > 0 ? state->menu.right - level->width : level->place.x;
    level->y = level->place.y;
    // Submenus open to the right of their item, or to the left when there is no room; a menu pushed in from the right edge keeps a margin.
    // A submenu sits against its opener's panel, on the side the menus have been opening to while there is room, so that it does not cover the
    // panel before.
    if (flips && level->x + level->width > view.x1 && level->x - level->width >= view.x0) level->x = MinF32(level->x - level->width, view.x1 - level->width);
    else if (level->place.leftward && level->x - level->place.openerWidth - level->width >= view.x0) level->x -= level->place.openerWidth + level->width;
    else if (level->x + level->width > view.x1) level->x = level->place.openerWidth > 0 ? level->x - level->place.openerWidth - level->width : view.x1 - level->width - floorf(4.0f * m->scale + 0.5f);
    if (upward) level->y = state->menu.above - MinF32(level->height, limit);
    // An end of a submenu near the same end of its opener's panel goes level with it, rather than leave a step too short to curve into.
    R_Rect parent = level->place.openerPanel;
    f32 snap = floorf(10.0f * m->scale + 0.5f) + Prog__MenuFlare(m);
    if (level->opened && level->y > parent.y0 && level->y - parent.y0 < snap) level->y = parent.y0;
    f32 bottomStep = parent.y1 - (level->y + level->height);
    if (level->opened && fabsf(bottomStep) > 0 && fabsf(bottomStep) < snap && level->y + bottomStep <= level->place.opener.y0 && level->y + bottomStep >= view.y0) level->y += bottomStep;
    if (level->y + level->height > view.y1) level->y = view.y1 - level->height;
    level->x = floorf(MaxF32(view.x0, level->x));
    level->y = floorf(MaxF32(view.y0, level->y));
    // A new panel fades in while its rows spread from a little closer together to their place.
    UI_Key revealKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuReveal/%u/%u", level->index, level->place.first));
    f32 reveal = Prog_PopupReveal(revealKey);
    level->itemHeight *= 0.9f + 0.1f * reveal;
    level->height = 2 * level->pad + level->searchHeight + level->quickHeight;
    for (u32 i = 0; i < level->shown; ++i) level->height += Prog_MenuItemAt(state, level->visible[i])->separator ? 0 : level->itemHeight;
    // On whole pixels, for a joined submenu's lines to meet its edges exactly.
    level->height = floorf(MinF32(level->height, flips ? limit : view.y1 - view.y0) + 0.5f);
    if (upward) level->y = floorf(MaxF32(view.y0, MinF32(state->menu.above - level->height, view.y1 - level->height)));
    // Inline, the menu grows and shrinks with the submenus opening in it, as its rows slide.
    if (level->flat) {
        // It stays where it opened, and once it reaches the window's bottom its rows scroll.
        if (state->menu.topSerial != state->menu.serial + 1) {
            state->menu.top = level->y;
            state->menu.topSerial = state->menu.serial + 1;
        }
        level->y = state->menu.top;
        level->height = floorf(MinF32(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuHeight/%u", state->menu.serial)), level->height, level->height), view.y1 - level->y) + 0.5f);
    }
    level->opacity = Prog_FadeIn(UI_KeyFromStr(revealKey, S("Fade")));
}

// Joins the panel of `level` to its opener's where the two meet, and casts its shadow. `border` is its border, which those it joins leave gaps in.
function void Prog__MenuJoinOpener(Prog_State *state, Prog__MenuOpenLevel *level, Prog_MenuBorder *border, Prog_MenuBorder *parentBorder, const Prog_Metrics *m)
{
    level->radius = floorf(10.0f * m->scale + 0.5f);
    R_Rect parent = level->place.openerPanel, view = UI->root->rect;
    b32 joinRight = level->opened && fabsf(level->x - parent.x1) < 0.5f;
    b32 joinLeft = level->opened && fabsf(level->x + level->width - parent.x0) < 0.5f;
    if (level->index < CArrayCount(state->menu.apart)) state->menu.apart[level->index] = !joinRight && !joinLeft;
    level->joined = joinRight || joinLeft;
    R_Rect rect = { level->x, level->y, level->x + level->width, level->y + level->height };
    *border = (Prog_MenuBorder){ .rect = rect, .radius = level->radius, .opacity = level->opacity };
    // The corners a joined submenu squares off on this panel, as it found them in the last build: the panel is drawn before its submenu is placed.
    u32 squared = level->index < CArrayCount(state->menu.square) ? state->menu.square[level->index] : 0;
    if (level->joined) {
        level->join = Prog__MenuJoinShape(level->place.opener, parent, rect, joinLeft, level->radius, m);
        Prog__MenuBorderGap(border, level->join.childGap);
        Prog__MenuBorderGap(parentBorder, level->join.parentGap);
        parentBorder->gapOpacity = 1 - level->opacity;
    }
    border->shape = level->join.childShape | squared;
    if (level->index > 0 && level->index - 1 < CArrayCount(state->menu.square)) state->menu.square[level->index - 1] = level->join.parentShape;
    if (parentBorder && !level->joined) {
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
            UI_Parent(shade) Prog_DropShadow(level->x - parts[p].x0, level->y - parts[p].y0, level->width, level->height, level->radius, level->opacity, m);
        }
    } else {
        Prog_DropShadow(level->x - view.x0, level->y - view.y0, level->width, level->height, level->radius, level->opacity, m);
    }
    if (level->joined) Prog__MenuJoinFills(&level->join, parentBorder->shape, level->opacity, level->radius, m);
}

// The search field over the system menu's items, with the menu editor's button and the one that closes the menu. `squared` are the panel's corners
// that are square.
function void Prog__MenuSearchField(Prog_State *state, const Prog__MenuOpenLevel *level, u32 squared, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Inside the border, round at the top along the box's corners and square where it meets the line.
    // One box, so that a translucent tint is not laid twice; its top corners follow the panel's, squared where a submenu squares those.
    f32 bandX = level->fieldInset - level->pad, bandY = level->fieldInset - level->pad, bandWidth = level->width - 2 * level->fieldInset;
    UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY });
    UI_SetNextPrefWidth(UI_Pixels(bandWidth));
    UI_SetNextPrefHeight(UI_Pixels(level->fieldHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ level->pad - level->fieldInset, 0, level->pad - level->fieldInset, 0 });
    UI_SetNextCornerRadius(MaxF32(0, level->radius - level->fieldInset));
    UI_SetNextShape(R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight | (squared & (R_Shape_SquareTopLeft | R_Shape_SquareTopRight)));
    UI_SetNextColors((UI_Colors){ .background = theme->inner });
    UI_Block *field = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    UI_Parent(field) {
        Prog_Spacer(UI_Pixels(level->iconLeft), UI_Pixels(level->fieldHeight));
        Prog_SearchIcon(level->iconColumn, level->fieldHeight, theme->textDim, 0, 0, m);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(level->fieldHeight));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            if (!state->menu.search.length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((level->fieldHeight - m->line) * 0.5f) });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Select a system command..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog_EditContents(&state->menu.search, 0, floorf((level->fieldHeight - m->line) * 0.5f), true, m);
        }
        // A pencil opens the menu editor in its place, a little apart from the text; a little smaller than the icons, as it fills more of
        // its square than the cross beside it.
        Prog_Spacer(UI_Pixels(floorf(8.0f * m->scale + 0.5f)), UI_Pixels(level->fieldHeight));
        UI_Interaction pencil = Prog_TextButton(S("MenuEditOpen"), Icon_Pencil, m->iconsMedium, UI_Pixels(Prog_ToolbarButtonWidth(m)), Prog_ToolbarButtonHeight(m), 0, theme->icon, theme->text,
                                                theme->iconDisabled, true, m);
        if (pencil.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditOpen, 0, 0, pencil.clickOrder);
        Prog_PopupTooltip(state, Tr("Edit menu: hide items and change their order"));
        // A button at its end closes the menu, in the middle of the field's height and as far from its end as from its top.
        UI_Interaction close = Prog_CloseButton(S("MenuSearchClose"), m);
        if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, close.clickOrder);
        Prog_Spacer(UI_Pixels(MaxF32(0, floorf((level->fieldHeight - Prog_ToolbarButtonHeight(m)) * 0.5f) - (level->pad - level->fieldInset))), UI_Pixels(level->fieldHeight));
    }
    UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY + level->fieldHeight });
    UI_SetNextPrefWidth(UI_Pixels(bandWidth));
    UI_SetNextPrefHeight(UI_Pixels(level->line));
    UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    Prog_Spacer(UI_Flex(), UI_Pixels(level->searchHeight));
}

// Finds where each row goes in the list and where it is on its way there.
// Rows are keyed by their item rather than their place and each slides to where it now is, so that one pinned to the top travels up over
// the others while they move down to make room for it.
function void Prog__MenuSlideRows(Prog_State *state, Prog__MenuOpenLevel *level)
{
    level->keys = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), UI_Key);
    level->placed = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), f32);
    level->slid = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), f32);
    // Inline, each row of an open submenu goes by the item it opened under, the row before it one less deep.
    level->owners = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u32);
    level->rowsHeight = 0, level->across = level->width - 2 * level->pad - level->gutter;
    for (u32 i = 0; i < level->shown; ++i) {
        const P_MenuItem *item = Prog_MenuItemAt(state, level->visible[i]);
        level->owners[i] = UINT32_MAX;
        for (u32 j = i; level->depths[i] && j-- > 0;) if (level->depths[j] < level->depths[i]) { level->owners[i] = j; break; }
        // A line goes by the row above it; a menu may hold one command twice, so each copy has a number of its own.
        u32 copy = 0;
        for (u32 j = 0; j < i; ++j) {
            const P_MenuItem *other = Prog_MenuItemAt(state, level->visible[j]);
            copy += other->id == item->id && StrIsEqual(other->label, item->label);
        }
        String identity = StrFormat(&state->frameArena, "Menu/%u/%u/%S/%u", level->index, item->id, item->label, copy);
        level->keys[i] = item->separator && i ? UI_KeyFromStr(level->keys[i - 1], S("Line")) : UI_KeyFromStr(0, identity);
        level->placed[i] = level->rowsHeight;
        level->rowsHeight += item->separator ? 0 : level->itemHeight;
    }
    for (u32 i = 0; i < level->shown; ++i) {
        // The rows of a submenu that opens start drawn up under its item by all their height, and slide down with the rows after them.
        f32 start = level->placed[i];
        if (level->owners[i] != UINT32_MAX) {
            u32 owner = level->owners[i], end = owner + 1;
            while (end < level->shown && level->depths[end] > level->depths[owner]) ++end;
            start -= (end < level->shown ? level->placed[end] : level->rowsHeight) - level->placed[owner] - level->itemHeight;
        }
        level->slid[i] = UI_Animate(UI_KeyFromStr(level->keys[i], S("Y")), level->placed[i], start);
    }
}

// The line that row `i` is, on the boundary of the rows around it, left out next to a row its submenu joins, whose outline takes its place.
function void Prog__MenuRowLine(Prog_State *state, const Prog__MenuOpenLevel *level, u32 i, f32 rowY)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 joinedNext = false;
    for (u32 side = 0; side < 2; ++side) {
        if (side ? i + 1 >= level->shown : i == 0) continue;
        u32 next = level->visible[side ? i + 1 : i - 1];
        joinedNext |= level->index < state->menu.depth && state->menu.path[level->index] == next && level->index + 1 < CArrayCount(state->menu.apart) && !state->menu.apart[level->index + 1];
    }
    if (joinedNext) return;
    UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY - floorf(level->line * 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(level->across));
    UI_SetNextPrefHeight(UI_Pixels(level->line));
    UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// What shows at a row's end whether a toggle is on: a check box, or a ring for one of a few choices.
function void Prog__MenuRowToggle(const Prog__MenuOpenLevel *level, b32 radio, b32 checked, b32 enabled, b32 highlighted, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Pixels(level->box));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) if (radio) {
        // One of a few choices: a ring, with a dot in the one chosen.
        R_Color ring = checked || highlighted ? theme->text : theme->tabBorder, dot = theme->text;
        if (!enabled) { ring.a *= 0.5f; dot.a *= 0.5f; }
        UI_SetNextPrefWidth(UI_Pixels(level->box));
        UI_SetNextPrefHeight(UI_Pixels(level->box));
        UI_SetNextCornerRadius(level->box * 0.5f);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .border = ring });
        UI_Block *circle = UI_AddBlock(UI_Flag_DrawBorder);
        f32 inner = floorf(level->box * 0.45f + 0.5f);
        if (checked) UI_Parent(circle) {
            UI_SetNextFloatingOffset((UI_Vec2){ floorf((level->box - inner) * 0.5f), floorf((level->box - inner) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(inner));
            UI_SetNextPrefHeight(UI_Pixels(inner));
            UI_SetNextCornerRadius(inner * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = dot });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    } else {
        UI_SetNextPrefWidth(UI_Pixels(level->box));
        UI_SetNextPrefHeight(UI_Pixels(level->box));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextFont(m->iconsSmall);
        // A box that cannot be changed shows dimmed.
        R_Color fill = theme->selection, mark = theme->text;
        if (!enabled) { fill.a *= 0.4f; mark.a *= 0.5f; }
        UI_SetNextColors((UI_Colors){ .background = fill, .border = highlighted ? theme->text : theme->tabBorder, .text = mark });
        UI_SetNextText(Icon_Check);
        UI_AddBlock(checked ? UI_Flag_DrawBackground | UI_Flag_DrawText | (highlighted ? UI_Flag_DrawBorder : 0) : UI_Flag_DrawBorder);
    }
}

// What row `i` shows, from its icon to the arrow of its submenu.
function void Prog__MenuRowContents(Prog_State *state, const Prog__MenuOpenLevel *level, u32 i, b32 enabled, b32 highlighted, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 index = level->visible[i];
    const P_MenuItem *item = Prog_MenuItemAt(state, index);
    // Looked up as it is drawn, as a full icon atlas can give its cell to another.
    const Prog_Icon *icon = Prog_ImageIcon(state, item->icon);
    Prog_MenuCommand own;
    const Prog_MenuCommand *command = state->menu.commands ? &state->menu.commands[index] : Prog__OwnMenuCommand(item, &own);
    R_Color color = !enabled ? theme->textDim : command && command->danger ? theme->danger : theme->text;
    // An open submenu's items sit in from its item's.
    if (level->depths[i]) Prog_Spacer(UI_Pixels(level->depths[i] * level->indent), UI_Pixels(level->itemHeight));
    UI_SetNextPrefWidth(UI_Pixels(level->iconColumn));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
    if (icon) UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, enabled ? (R_Color){ 1, 1, 1, 1 } : (R_Color){ 1, 1, 1, 0.4f });
    // A glyph of its own, or a check for the chosen one of a set.
    String glyph = command && command->icon.length ? command->icon : command && item->isDefault && !command->toggle ? Icon_Check : (String){0};
    if (!icon && glyph.length) {
        UI_SetNextFont(m->icons);
        UI_SetNextColors((UI_Colors){ .text = !enabled ? theme->iconDisabled : command->danger ? color : highlighted || !command->icon.length ? theme->text : theme->icon });
        UI_SetNextText(glyph);
    }
    UI_AddBlock(icon ? UI_Flag_DrawImage : glyph.length ? UI_Flag_DrawText : 0);
    Prog_Label(item->label, UI_Flex(), level->itemHeight, 0, color, 0);
    // The star pins the item to the top of the system's menus, or unpins it; a pinned one shows it lit.
    b32 pinned = level->search && Prog_MenuPinned(state, item->label);
    if (level->search && !item->childCount && (highlighted || pinned)) {
        UI_Interaction pin = Prog_TextButton(StrFormat(&state->frameArena, "MenuPin/%u/%u", item->id ? item->id : index, i), Icon_Star, m->icons, UI_Pixels(level->star), level->itemHeight, 0,
                                             pinned && !highlighted ? theme->textMatch : theme->text, pinned && !highlighted ? theme->textMatch : theme->text, theme->iconDisabled, true, m);
        if (pin.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuPinToggle, index, 0, pin.clickOrder);
    } else if (level->search) {
        Prog_Spacer(UI_Pixels(level->star), UI_Pixels(level->itemHeight));
    }
    for (u32 c = 0; c < level->chipCounts[i]; ++c) {
        Prog_HotkeyChipButton(state, StrFormat(&state->frameArena, "Menu/%u", index), (Prog_CommandKind)level->chipKinds[i], &level->chips[i * 3 + c], level->itemHeight, highlighted, m);
        Prog_Spacer(UI_Pixels(level->chipGap), UI_Pixels(level->itemHeight));
    }
    if (command && command->toggle) {
        Prog_Spacer(UI_Pixels(m->gap - level->chipGap), UI_Pixels(level->itemHeight));
        Prog__MenuRowToggle(level, command->radio, item->isDefault, enabled, highlighted, m);
    }
    if (command || level->chipCounts[i]) Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(level->itemHeight));
    if (item->childCount) {
        b32 expanded = level->flat && Prog_MenuIsExpanded(state, index);
        Prog_IconBlock(Prog_FoldGlyph(level->keys[i], expanded), level->arrow, level->itemHeight, highlighted ? theme->text : theme->icon, 0.5f, m);
    }
}

// Row `i` at `rowY` in `list`, an item to choose. True while it has its submenu open, whose place goes to `child`.
function b32 Prog__MenuRow(Prog_State *state, const Prog__MenuOpenLevel *level, UI_Block *list, u32 i, f32 rowY, b32 moving, Prog_MenuPlace *child, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 index = level->visible[i];
    const P_MenuItem *item = Prog_MenuItemAt(state, index);
    b32 enabled = !item->disabled || item->childCount;
    UI_Key key = level->keys[i];
    // Moving the mouse onto an item decides the highlight and which submenu is open, as in native menus; the keyboard takes over until the mouse
    // moves to another item.
    // Rows sliding under a still pointer do not take the highlight from the keyboard's or the pinned row's.
    // Inline, pointing only lights an item; a click opens its submenu.
    if (enabled && UI->hotKey == key && state->menu.pointerMoved) {
        state->menu.highlight = index;
        state->menu.depth = level->index;
        if (item->childCount && level->index < CArrayCount(state->menu.path) && !level->flat) {
            state->menu.path[level->index] = index;
            state->menu.depth = level->index + 1;
        }
    }
    b32 open = !level->flat && level->index < state->menu.depth && state->menu.path[level->index] == index;
    // The row on its way covers those it passes in the menu's own color, unlit until it is in place.
    b32 highlighted = enabled && !moving && (open || state->menu.highlight == index);
    // The row whose submenu joins it is outlined by the submenu rather than lit.
    b32 outlined = open && level->index + 1 < CArrayCount(state->menu.apart) && !state->menu.apart[level->index + 1];
    UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY });
    UI_SetNextPrefWidth(UI_Pixels(level->across));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ level->iconLeft, 0, 0, 0 });
    UI_SetNextCornerRadius(m->radius * 2);
    UI_SetNextColors((UI_Colors){ .background = moving ? Prog_ReadableFill() : theme->selection });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_Floating | ((highlighted && !outlined) || moving ? UI_Flag_DrawBackground : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
    // A highlight the keyboard moved scrolls into sight; the rows' places are the last layout's, in the list's content.
    // A first frame has no layout yet to go by, so it waits for the next.
    if (level->scrolls && state->menu.reveal && state->menu.highlight == index && state->menu.depth == level->index && row->rect.y1 > row->rect.y0 && list->rect.y1 > list->rect.y0) {
        f32 top = row->rect.y0 - list->rect.y0 + list->scrollShown.y, room = list->rect.y1 - list->rect.y0;
        if (top < list->scrollOffset.y) list->scrollOffset.y = top;
        if (top + level->itemHeight > list->scrollOffset.y + room) list->scrollOffset.y = top + level->itemHeight - room;
        state->menu.reveal = false;
    }
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    if (interaction.clicked && !item->childCount) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, index, 0, interaction.clickOrder);
    } else if (interaction.clicked && level->flat) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuExpand, index, 0, interaction.clickOrder);
    }
    UI_Parent(row) {
        Prog__MenuRowContents(state, level, i, enabled, highlighted, m);
    }
    if (open) {
        // The submenu starts level with its row, the row's top line running on as its own.
        b32 laidOut = row->rect.y1 > row->rect.y0, inSight = laidOut && row->rect.y0 >= list->rect.y0 - 0.5f && row->rect.y1 <= list->rect.y1 + 0.5f;
        f32 top = laidOut ? row->rect.y0 : level->y + level->pad + level->searchHeight + level->quickHeight + level->placed[i];
        *child = (Prog_MenuPlace){ item->firstChild, item->childCount, level->x + level->width, floorf(top), level->width, inSight ? row->rect : (R_Rect){0},
                                   (R_Rect){ level->x, level->y, level->x + level->width, level->y + level->height }, level->opened && level->x + level->width <= level->place.openerPanel.x0 + 0.5f };
    }
    return open;
}

// The rows of `level`, in a list of their own under the search field, which scrolls when they do not fit. True when one has its submenu open, whose place
// goes to `child`.
function b32 Prog__MenuRows(Prog_State *state, Prog__MenuOpenLevel *level, Prog_MenuPlace *child, const Prog_Metrics *m)
{
    b32 result = false;
    String listName = StrFormat(&state->frameArena, "MenuList/%u/%u/%u", state->menu.serial, level->index, level->place.first);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, level->height - 2 * level->pad - level->searchHeight - level->quickHeight)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, level->gutter, 0 });
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, listName), UI_Flag_Clip | (level->scrolls ? UI_Flag_Scrollable : 0));
    Prog__MenuSlideRows(state, level);
    UI_Parent(list) for (u32 pass = 0; pass < 2; ++pass) for (u32 i = 0; i < level->shown; ++i) {
        // The row just pinned or unpinned is drawn last, over those it passes on its way.
        // Each row goes in the list again, out of the clip the one before may have gone in.
        UI_PopParent(list);
        u32 index = level->visible[i];
        const P_MenuItem *item = Prog_MenuItemAt(state, index);
        b32 moving = level->index == 0 && state->menu.moved.length && StrIsEqual(item->label, state->menu.moved) && fabsf(level->slid[i] - level->placed[i]) > 0.5f;
        if (moving != (pass == 1)) continue;
        // Rounded rather than floored, or a row easing down sits a pixel short through the tail of the ease and then jumps.
        f32 rowY = floorf(level->slid[i] - list->scrollShown.y + 0.5f);
        // A submenu's rows show only below the item they opened under, out of which they slide; each is drawn in a clip from there down.
        if (level->owners[i] != UINT32_MAX) {
            // A line on the item's bottom edge shows whole, half of it above the edge.
            f32 from = floorf(level->slid[level->owners[i]] - list->scrollShown.y + 0.5f) + level->itemHeight - (item->separator ? ceilf(level->line * 0.5f) : 0);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, from });
            UI_SetNextPrefWidth(UI_Pixels(level->across));
            UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, level->height - from)));
            UI_Block *below = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_PushParent(below);
            rowY -= from;
        }
        if (item->separator) {
            Prog__MenuRowLine(state, level, i, rowY);
            continue;
        }
        result |= Prog__MenuRow(state, level, list, i, rowY, moving, child, m);
    }
    // The rows float, so the list scrolls by a stand-in as tall as they are.
    UI_Parent(list) Prog_Spacer(UI_Pixels(level->across), UI_Pixels(level->rowsHeight));
    // Faded out while a submenu is open, which may join the panel across it.
    f32 bar = level->scrolls ? UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "%S/Bar", listName)), result ? 0.0f : 1.0f, 1) : 0;
    if (bar > 0.01f) Prog_ScrollBar(list, level->itemHeight, listName, bar, m);
    return result;
}

// One menu level as a floating panel, kept inside the window.
// Sets `child` when one of its items has its submenu open.
function b32 Prog__MenuPanel(Prog_State *state, u32 index, Prog_MenuPlace place, const Prog_Metrics *m, Prog_MenuPlace *child, Prog_MenuBorder *border,
                             Prog_MenuBorder *parentBorder)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The system menu's top level has its search field over the items, and stays open with nothing found.
    b32 search = index == 0 && !state->menu.commands;
    Prog__MenuOpenLevel made = { .index = index, .place = place, .search = search, .quick = search && state->menu.quick && state->options.quickCount,
                                 .flat = index == 0 && Prog_MenuInline(state), .opened = index > 0 && place.opener.y1 > place.opener.y0 }, *level = &made;
    u32 room = level->flat ? Prog_MenuInlineRoom(state) : Max(level->place.count, 1u);
    level->visible = ArenaPushArray(&state->frameArena, room, u32);
    level->depths = ArenaPushArray(&state->frameArena, room, u8);
    String filter = Prog_MenuFilter(state, level->index);
    level->shown = level->flat ? Prog_MenuInlineVisible(state, level->visible, level->depths) : Prog_MenuVisible(&state->menu.content, level->place.first, level->place.count, filter, level->visible);
    if (!level->shown && !level->search) {
        if (parentBorder) Prog__MenuBorderDraw(parentBorder, m);
        if (level->index > 0 && level->index - 1 < CArrayCount(state->menu.square)) state->menu.square[level->index - 1] = 0;
        return false;
    }
    Prog__MenuMeasure(state, level, m);
    Prog__MenuPlacePanel(state, level, m);
    Prog__MenuJoinOpener(state, level, border, parentBorder, m);
    UI_SetNextPrefWidth(UI_Pixels(level->width));
    UI_SetNextPrefHeight(UI_Pixels(level->height));
    UI_SetNextOpacity(level->opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ level->x - UI->root->rect.x0, level->y - UI->root->rect.y0 });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ level->pad, level->pad, level->pad, level->pad });
    UI_SetNextCornerRadius(level->radius);
    UI_SetNextShape(border->shape);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu });
    // Clickable so that clicks on the padding do not reach the catcher behind it, nor right clicks what is under it.
    // A submenu is not clipped, for its join to reach into its opener's panel. The border is drawn after whatever joins the panel.
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuPanel/%u", level->index)),
                                         UI_Flag_Floating | UI_Flag_DrawBackground | (level->index ? 0 : UI_Flag_Clip) | UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable);
    if (level->index < CArrayCount(state->menu.rects)) {
        state->menu.rects[level->index] = panel->rect;
        if (level->index + 1 < CArrayCount(state->menu.rects)) state->menu.rects[level->index + 1] = (R_Rect){0};
    }
    b32 result = false;
    UI_Parent(panel) {
        if (level->joined) Prog__MenuJoinLines(&level->join, (UI_Vec2){ level->x + level->pad, level->y + level->pad }, 1, level->radius, m);
        if (level->search) {
            Prog__MenuSearchField(state, level, border->shape, m);
        }
        // Always under the search field, whichever way the menu opened, so that the buttons are where the hand expects them.
        if (level->quick) {
            Prog__QuickActions(state, level->searchHeight, level->width - 2 * level->pad, level->quickButton, m);
            Prog_Spacer(UI_Flex(), UI_Pixels(level->quickHeight));
        }
        result = Prog__MenuRows(state, level, child, m);
    }
    // Over this panel, where the two borders lie on one another.
    if (level->joined) Prog__MenuBorderDraw(parentBorder, m);
    return result;
}

function void Prog_ContextMenu(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->menu.open) {
        MemZero(state->menu.square, sizeof(state->menu.square));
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
    state->menu.pointerMoved = UI->mouse.x != state->menu.pointer.x || UI->mouse.y != state->menu.pointer.y;
    state->menu.pointer = UI->mouse;
    // Each open level is its own top-level panel, so no panel clips the next.
    Prog_MenuPlace place = { .count = state->menu.content.rootCount, .x = state->menu.at.x, .y = state->menu.at.y };
    // Each panel's border is drawn once the next level has had its say on it, or once nothing more opens.
    Prog_MenuBorder borders[CArrayCount(state->menu.path) + 1] = {0};
    for (u32 level = 0; level <= CArrayCount(state->menu.path); ++level) {
        Prog_MenuPlace child = {0};
        if (!Prog__MenuPanel(state, level, place, m, &child, &borders[level], level ? &borders[level - 1] : NULL)) {
            if (borders[level].rect.y1 > borders[level].rect.y0) Prog__MenuBorderDraw(&borders[level], m);
            // Nothing joins the last panel.
            for (u32 rest = level; rest < CArrayCount(state->menu.square); ++rest) state->menu.square[rest] = 0;
            break;
        }
        place = child;
    }
    UI_SetNextBlurSource(2);
    UI_AddBlock(UI_Flag_Floating);
    state->menu.hot = UI->hotKey;
}

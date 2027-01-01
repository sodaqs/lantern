// Scroll bars, which show only while their view scrolls or the pointer is at its edge.

// The scroll bar of the palette's or Go To's list, at `x`, `y` in the block being built: a rail `width` wide and `track` long, the gutter,
// which takes the pointer, with a thumb `thumb` long `at` down it, `bar` wide in its middle. The thumb is dragged, and a press on the rail
// elsewhere takes the thumb's middle there. It shows while the list, `total` long and `scrolled` down, scrolls and while the pointer is over
// the rail. `grab` keeps how far down the thumb the pointer holds it. Returns where the thumb's top is wanted along the rail while it does,
// else -1.
function f32 Prog_ListScrollBar(f32 *grab, String identity, f32 x, f32 y, f32 width, f32 bar, f32 track, f32 thumb, f32 at, f32 scrolled, f32 total)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(track));
    UI_Block *rail = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable);
    UI_Interaction drag = UI_InteractionFromBlock(rail);
    b32 held = UI->activeKey == key, hot = UI->hotKey == key;
    f32 visible = UI_ScrollBarShown(key, scrolled, total, held || hot);
    if (drag.pressed) {
        f32 inside = UI->mouse.y - rail->rect.y0 - at;
        *grab = inside >= 0 && inside <= thumb ? inside : floorf(thumb * 0.5f);
    }
    f32 result = held ? UI_Clamp(UI->mouse.y - rail->rect.y0 - *grab, 0, MaxF32(0, track - thumb)) : -1;
    UI_Parent(rail) {
        UI_SetNextFloatingOffset((UI_Vec2){ floorf((width - bar) * 0.5f), at });
        UI_SetNextPrefWidth(UI_Pixels(bar));
        UI_SetNextPrefHeight(UI_Pixels(thumb));
        UI_SetNextOpacity(visible);
        UI_SetNextCornerRadius(floorf(bar * 0.5f));
        UI_SetNextColors((UI_Colors){ .background = held || hot ? theme->textDim : theme->track });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    return result;
}

// A scroll bar's thumb, as newer apps draw it: a thin pill at the view's right edge that widens as the pointer comes over it or drags it.
// The block that takes presses is the lane's full width, so the thin pill is easy to catch; the pill inside it is drawn right-aligned.
function UI_Block *Prog_ScrollThumb(UI_Key key, f32 x, f32 y, f32 length, f32 opacity, f32 s)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 lane = Prog__ScrollLane(s);
    b32 wide = UI->hotKey == key || UI->activeKey == key;
    f32 thin = MaxF32(2, floorf(3.0f * s + 0.5f)), full = floorf(7.0f * s + 0.5f);
    f32 thick = UI_Animate(UI_KeyFromStr(key, S("Width")), wide ? full : thin, thin);
    if (fabsf(thick - (wide ? full : thin)) > 0.05f) UI_KeepAnimating();
    R_Color color = theme->track;
    if (!wide) color.a *= 0.75f;
    UI_SetNextFloatingOffset((UI_Vec2){ x - lane, y });
    UI_SetNextPrefWidth(UI_Pixels(lane));
    UI_SetNextPrefHeight(UI_Pixels(length));
    UI_SetNextOpacity(opacity);
    UI_Block *result = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable);
    UI_Parent(result) {
        UI_SetNextFloatingOffset((UI_Vec2){ lane - thick - floorf(2.0f * s + 0.5f), 0 });
        UI_SetNextPrefWidth(UI_Pixels(thick));
        UI_SetNextPrefHeight(UI_Pixels(length));
        UI_SetNextCornerRadius(thick * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    return result;
}

// Whether the pointer is at `view`'s right edge, where its scroll bar `key` is, or holds that: a bar out of sight comes back under it. A menu
// or a box over the view keeps the pointer from it, and so does a drag of something else.
function b32 Prog_ScrollBarNear(UI_Key key, const UI_Block *view, f32 s)
{
    if (UI->activeKey) return UI->activeKey == key;
    if (UI->hotKey == key) return true;
    R_Rect lane = UI_Intersect((R_Rect){ view->rect.x1 - Prog__ScrollLane(s), view->rect.y0, view->rect.x1, view->rect.y1 }, view->clipRect);
    if (!UI->mouseKnown || !UI_Contains(lane, UI->mouse)) return false;
    // What is under the pointer is the view, or in it.
    const UI_Block *hot = UI_Find(UI->hotKey);
    while (hot && hot != view) hot = hot->parent;
    return !UI->hotKey || hot;
}

// The scroll bar at the right edge of `view`, a block in the current parent: a thin thumb as long as the share in sight, where that is,
// dragged to scroll. It shows while the view scrolls and while the pointer is at that edge. `pitch` is kept for the callers, which pass the view's row.
function void Prog_ScrollBar(UI_Block *view, f32 pitch, String name, f32 opacity, const Prog_Metrics *m)
{
    (void)pitch;
    f32 s = m->scale;
    f32 viewHeight = view->rect.y1 - view->rect.y0, content = view->contentSize.y;
    if (content > viewHeight && viewHeight > 0) {
        f32 margin = Prog_ScrollMargin(s), track = MaxF32(0, viewHeight - margin * 2);
        f32 thumb = MinF32(track, MaxF32(floorf(track * viewHeight / content), floorf(24.0f * s + 0.5f)));
        f32 at = floorf((track - thumb) * MinF32(1, view->scrollShown.y / (content - viewHeight)));
        f32 x = view->rect.x1 - UI->parent->rect.x0, y = view->rect.y0 - UI->parent->rect.y0;
        UI_Key key = UI_KeyFromStr(0, StrFormat(UI->frameArena, "%S/ScrollThumb", name));
        f32 shown = UI_ScrollBarShown(key, view->scrollShown.y, content, Prog_ScrollBarNear(key, view, s));
        UI_Block *bar = Prog_ScrollThumb(key, x, y + margin + at, thumb, opacity * shown, s);
        // Dragged, the thumb follows the pointer from where it was taken, and the view scrolls with it at once.
        local_persist f32 grab;
        UI_Interaction drag = UI_InteractionFromBlock(bar);
        if (drag.pressed) grab = UI->mouse.y - (view->rect.y0 + margin + at);
        if (drag.active && track > thumb) {
            f32 share = MinF32(MaxF32((UI->mouse.y - grab - view->rect.y0 - margin) / (track - thumb), 0), 1);
            view->scrollOffset.y = view->scrollShown.y = floorf(share * (content - viewHeight) + 0.5f);
        }
    }
}

// The room on the right of a list that scrolls, for its scroll bar.
function f32 Prog_ScrollGutter(const Prog_Metrics *m) { return floorf(12.8f * m->scale + 0.5f); }

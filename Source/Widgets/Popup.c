// What floats over the rest: how a popup comes, its box and its shadow.

// The wheel's turn this frame over `block`, in whole notches and at least one, or 0 when it is not under the pointer; Ctrl+wheel zooms instead.
function i32 Prog_WheelNotches(const UI_Block *block)
{
    if (UI->hotKey != block->key || UI->wheel.y == 0 || (UI->mods & KeyMod_Control)) return 0;
    i32 notches = (i32)roundf(UI->wheel.y);
    return notches ? notches : UI->wheel.y > 0 ? 1 : -1;
}

// The palette's, Go To's and the layouts' look, as Sonora's menus rise: from 2% smaller and clear into place, easing out
// sharply (ease-out-expo), from when `key` was first used; and as they close, fading out as `fade` falls from 1 to 0, a little smaller.
// Their rows and size stay as they are throughout, so that nothing shifts as they come and go.
function Prog_PopupLook Prog_PaletteLook(f32 fade, UI_Key key)
{
    f32 in = 1;
    if (UI->animate) {
        f32 t = Prog_Passed(UI_TimeSince(key), Prog_Motion_PaletteCome);
        if (t < 1) UI_KeepAnimating();
        in = Prog_Bezier(t, 0.16f, 1, 0.3f, 1);
    }
    f32 out = 1 - fade;
    return (Prog_PopupLook){ .scale = (1 - 0.02f * (1 - in)) * (1 - 0.01f * out), .opacity = in * fade };
}

// The look of a popup that came as `key` was first used: along `spring` from `least` of its size and `below` its place, in sight a little sooner.
function Prog_PopupLook Prog__PopupComing(UI_Key key, Prog_Spring spring, f32 least, f32 below)
{
    f32 in = UI->animate ? Prog_SpringTo(key, 1, 0, spring) : 1;
    return (Prog_PopupLook){ .scale = least + (1 - least) * in, .opacity = MinF32(1, in * 1.25f), .lift = below * (1 - in) };
}

// The look of a menu and all that opens as menus do, from a little above its place, and of a dialog, from below it; and how they go.
function Prog_PopupLook Prog_PopupOpening(UI_Key key, const Prog_Metrics *m) { return Prog__PopupComing(key, Prog_Spring_PopupCome, 0.96f, -6 * m->scale); }
function Prog_PopupLook Prog_DialogOpening(UI_Key key, const Prog_Metrics *m) { return Prog__PopupComing(key, Prog_Spring_DialogCome, 0.96f, 10 * m->scale); }
function UI_Leave Prog_PopupLeave(const Prog_Metrics *m) { return (UI_Leave){ .seconds = Prog_Leave_Popup, .scale = 0.97f, .lift = -4 * m->scale }; }

// How far from its place a slide starts at most, whatever the distance.
function f32 Prog_SlideCap(const Prog_Metrics *m) { return floorf(30.0f * m->scale + 0.5f); }

// The shadow of what floats at `x`, `y` of the block being built: a wide one that falls below it and a narrow one that marks its edge, darker on
// a dark theme, where less of them shows. Keyed, it goes as the box does, by `leave`; a key of 0 is for one that never goes on its own.
function void Prog_DropShadow(UI_Key key, f32 x, f32 y, f32 width, f32 height, f32 radius, Prog_PopupLook look, UI_Leave leave, const Prog_Metrics *m)
{
    b32 dark = Prog_DarkTheme();
    const struct { f32 down, reach, spread, dark; } parts[] = { { dark ? 14 : 12, dark ? 36 : 32, -4, dark ? 0.34f : 0.14f }, { 1, 3, 0, dark ? 0.22f : 0.08f } };
    f32 s = m->scale;
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextScale(look.scale);
    UI_SetNextLift(look.lift);
    UI_SetNextOpacity(look.opacity);
    if (key) UI_SetNextLeave(leave);
    UI_Block *holder = key ? UI_AddBlockFromKey(key, UI_Flag_Floating) : UI_AddBlock(UI_Flag_Floating);
    UI_Parent(holder) for (u32 i = 0; i < CArrayCount(parts); ++i) {
        // Half of the fade is outside its edge and half inside, as a blur's is.
        f32 reach = parts[i].reach * s, out = reach * 0.5f + parts[i].spread * s;
        UI_SetNextFloatingOffset((UI_Vec2){ -out, parts[i].down * s - out });
        UI_SetNextPrefWidth(UI_Pixels(width + 2 * out));
        UI_SetNextPrefHeight(UI_Pixels(height + 2 * out));
        UI_SetNextCornerRadius(radius + out);
        UI_SetNextSoftness(reach);
        UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, parts[i].dark } });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// Covers the window under a popup, so that presses and the wheel outside it go no further; `flags` are for what else it does, as drawing the
// color set for it.
function UI_Interaction Prog_Backdrop(UI_Key key, UI_Flags flags)
{
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    return UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel | flags));
}

function void Prog__PopupPlace(const Prog_Popup *popup, const Prog_Metrics *m)
{
    UI_SetNextPrefWidth(UI_Pixels(popup->width));
    UI_SetNextPrefHeight(UI_Pixels(popup->height));
    UI_SetNextFloatingOffset((UI_Vec2){ popup->x, popup->y });
    UI_SetNextCornerRadius(popup->radius);
    UI_SetNextOpacity(popup->opacity);
    UI_SetNextScale(popup->scale);
    UI_SetNextLift(popup->lift);
    if (!popup->stays) UI_SetNextLeave(Prog_PopupLeave(m));
}

// A popup's shadow and its box, which what the popup holds is built in, a row under another. `flags` say which presses stay in the box rather
// than go on to what is under it, and whether it scrolls. Once it is built no more, it and its shadow fade away on their own.
function UI_Block *Prog_PopupBox(UI_Key key, const Prog_Popup *popup, UI_Flags flags, const Prog_Metrics *m)
{
    if (!popup->noShadow) {
        Prog_PopupLook look = { .scale = popup->scale, .opacity = popup->opacity, .lift = popup->lift };
        Prog_DropShadow(UI_KeyFromStr(key, S("Shadow")), popup->x, popup->y, popup->width, popup->height, popup->radius, look, popup->stays ? (UI_Leave){0} : Prog_PopupLeave(m), m);
    }
    Prog__PopupPlace(popup, m);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding(popup->padding);
    UI_SetNextBorderThickness(popup->edge);
    if (!popup->noBlur) UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = popup->fill, .border = Prog_PopupLine() });
    return UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | (popup->edge > 0 ? UI_Flag_DrawBorder : 0) | UI_Flag_Clip | flags);
}

// The outline of the popup `key` whose rows reach its edges, over all that it holds: built after them, beside the box.
function void Prog_PopupEdge(UI_Key key, const Prog_Popup *popup, const Prog_Metrics *m)
{
    Prog__PopupPlace(popup, m);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .border = Prog_PopupLine() });
    UI_AddBlockFromKey(UI_KeyFromStr(key, S("Edge")), UI_Flag_Floating | UI_Flag_DrawBorder);
}

// A card's shadow, at `x`, `y` from `view`'s corner, kept within its stack's corner, so that a card in the sidebar casts none over the panel beside it.
function void Prog_CardShadow(R_Rect corner, R_Rect view, f32 x, f32 y, f32 width, f32 height, f32 opacity, const Prog_Metrics *m)
{
    UI_SetNextFloatingOffset((UI_Vec2){ corner.x0 - view.x0, corner.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(corner.x1 - corner.x0));
    UI_SetNextPrefHeight(UI_Pixels(corner.y1 - corner.y0));
    UI_Block *clip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    Prog_PopupLook look = { .scale = 1, .opacity = opacity };
    UI_Parent(clip) Prog_DropShadow(0, x - (corner.x0 - view.x0), y - (corner.y0 - view.y0), width, height, m->panel, look, (UI_Leave){0}, m);
}

// What floats over the rest: how a popup comes, its box and its shadow.

// The wheel's turn this frame over `block`, in whole notches and at least one, or 0 when it is not under the pointer; Ctrl+wheel zooms instead.
function i32 Prog_WheelNotches(const UI_Block *block)
{
    if (UI->hotKey != block->key || UI->wheel.y == 0 || (UI->mods & KeyMod_Control)) return 0;
    i32 notches = (i32)roundf(UI->wheel.y);
    return notches ? notches : UI->wheel.y > 0 ? 1 : -1;
}

// How far a popup has faded in under `key`, evenly.
function f32 Prog_FadeIn(UI_Key key)
{
    if (!UI->animate) return 1;
    f32 shown = Prog_Passed(UI_TimeSince(key), Prog_Motion_PopupFade);
    if (shown < 1) UI_KeepAnimating();
    return shown;
}

// How far a popup that opened as `key` was first used has grown into place, from 0 to 1, easing.
// Menus, context menus and Go To all open so: a tenth smaller, growing into place while they fade in.
function f32 Prog_PopupReveal(UI_Key key)
{
    if (!UI->animate) return 1;
    f32 reveal = Prog_Decayed(UI_TimeSince(key), Prog_Motion_PopupGrow);
    if (reveal >= 0.995f) return 1;
    UI_KeepAnimating();
    return reveal;
}

// The size a popup opening as `key` takes of its own, as it grows from a tenth smaller into place.
function f32 Prog_PopupGrow(UI_Key key) { return 0.9f + 0.1f * Prog_PopupReveal(key); }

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
    return (Prog_PopupLook){ (1 - 0.02f * (1 - in)) * (1 - 0.01f * out), in * fade };
}

// The look of a popup that opens as the menus do, from when `key` was first used.
function Prog_PopupLook Prog_PopupOpening(UI_Key key) { return (Prog_PopupLook){ Prog_PopupGrow(key), Prog_FadeIn(key) }; }

// How far from its place a slide starts at most, whatever the distance.
function f32 Prog_SlideCap(const Prog_Metrics *m) { return floorf(30.0f * m->scale + 0.5f); }

// The shadow of menus, the palette and Go To: only to the right and below, a fifth dark at the box's edge and fading out over 10.4 logical pixels.
// Offsets are from the root.
function void Prog_DropShadow(f32 x, f32 y, f32 width, f32 height, f32 radius, f32 opacity, const Prog_Metrics *m)
{
    f32 reach = floorf(10.4f * m->scale + 0.5f), shift = floorf(0.8f * m->scale + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(width + reach));
    UI_SetNextPrefHeight(UI_Pixels(height + reach));
    UI_SetNextFloatingOffset((UI_Vec2){ x + shift, y + shift });
    UI_SetNextCornerRadius(radius + reach);
    UI_SetNextSoftness(reach);
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, 0.2f } });
    UI_SetNextOpacity(opacity);
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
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

function void Prog__PopupPlace(const Prog_Popup *popup)
{
    UI_SetNextPrefWidth(UI_Pixels(popup->width));
    UI_SetNextPrefHeight(UI_Pixels(popup->height));
    UI_SetNextFloatingOffset((UI_Vec2){ popup->x, popup->y });
    UI_SetNextCornerRadius(popup->radius);
    UI_SetNextOpacity(popup->opacity);
    UI_SetNextScale(popup->scale);
}

// A popup's shadow and its box, which what the popup holds is built in, a row under another. `flags` say which presses stay in the box rather
// than go on to what is under it, and whether it scrolls.
function UI_Block *Prog_PopupBox(UI_Key key, const Prog_Popup *popup, UI_Flags flags, const Prog_Metrics *m)
{
    if (!popup->noShadow) {
        UI_SetNextScale(popup->scale);
        Prog_DropShadow(popup->x, popup->y, popup->width, popup->height, popup->radius, popup->opacity, m);
    }
    Prog__PopupPlace(popup);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding(popup->padding);
    UI_SetNextBorderThickness(popup->edge);
    if (!popup->noBlur) UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = popup->fill, .border = Prog_CurrentTheme()->tabBorder });
    return UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | (popup->edge > 0 ? UI_Flag_DrawBorder : 0) | UI_Flag_Clip | flags);
}

// The outline of a popup whose rows reach its edges, over all that it holds: built after them, beside the box.
function void Prog_PopupEdge(const Prog_Popup *popup, const Prog_Metrics *m)
{
    Prog__PopupPlace(popup);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .border = Prog_CurrentTheme()->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// A card's shadow, at `x`, `y` from `view`'s corner, kept within its stack's corner, so that a card in the sidebar casts none over the panel beside it.
function void Prog_CardShadow(R_Rect corner, R_Rect view, f32 x, f32 y, f32 width, f32 height, f32 opacity, const Prog_Metrics *m)
{
    UI_SetNextFloatingOffset((UI_Vec2){ corner.x0 - view.x0, corner.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(corner.x1 - corner.x0));
    UI_SetNextPrefHeight(UI_Pixels(corner.y1 - corner.y0));
    UI_Block *clip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(clip) Prog_DropShadow(x - (corner.x0 - view.x0), y - (corner.y0 - view.y0), width, height, m->radius * 2, opacity, m);
}

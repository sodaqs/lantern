// What floats over the rest: how a popup comes, its shadow, and the tip of what the pointer rests on.

// The wheel's turn this frame over `block`, in whole notches and at least one, or 0 when it is not under the pointer; Ctrl+wheel zooms instead.
function i32 Prog__WheelNotches(const UI_Block *block)
{
    if (UI->hotKey != block->key || UI->wheel.y == 0 || (UI->mods & KeyMod_Control)) return 0;
    i32 notches = (i32)roundf(UI->wheel.y);
    return notches ? notches : UI->wheel.y > 0 ? 1 : -1;
}

// How far a popup has faded in under `key`: evenly over 85 ms.
function f32 Prog__FadeIn(UI_Key key)
{
    if (!UI->animate) return 1;
    f32 shown = MinF32(1, (f32)UI_TimeSince(key) / 85000.0f);
    if (shown < 1) UI_KeepAnimating();
    return shown;
}

// How far a popup that opened as `key` was first used has grown into place, from 0 to 1, easing with an 18 ms time constant.
// Menus, context menus and Go To all open so: a tenth smaller, growing into place while they fade in.
function f32 Prog__PopupReveal(UI_Key key)
{
    if (!UI->animate) return 1;
    f32 reveal = 1 - expf(-(f32)UI_TimeSince(key) / 18000.0f);
    if (reveal >= 0.995f) return 1;
    UI_KeepAnimating();
    return reveal;
}

// The size a popup opening as `key` takes of its own, as it grows from a tenth smaller into place.
function f32 Prog__PopupGrow(UI_Key key) { return 0.9f + 0.1f * Prog__PopupReveal(key); }

// A cubic Bezier easing from 0 to 1 through the control points (x1, y1) and (x2, y2), as CSS's cubic-bezier(), at `t` of the way.
function f32 Prog__Bezier(f32 t, f32 x1, f32 y1, f32 x2, f32 y2)
{
    if (t <= 0) return 0;
    if (t >= 1) return 1;
#define Prog__Curve(u, a, b) (3 * (1 - (u)) * (1 - (u)) * (u) * (a) + 3 * (1 - (u)) * (u) * (u) * (b) + (u) * (u) * (u))
    // The curve's parameter where its x is `t`, halving the span it is in: x rises with it throughout for control points' x in [0, 1].
    f32 low = 0, high = 1, u = t;
    for (u32 i = 0; i < 24; ++i) {
        f32 x = Prog__Curve(u, x1, x2);
        if (fabsf(x - t) < 1e-5f) break;
        if (x < t) low = u;
        else high = u;
        u = (low + high) * 0.5f;
    }
    f32 result = Prog__Curve(u, y1, y2);
#undef Prog__Curve
    return result;
}

// The palette's, Go To's and the layouts' look, as Sonora's menus rise: from 2% smaller and clear into place over 250 ms, easing out
// sharply (ease-out-expo), from when `key` was first used; and as they close, fading out as `paletteFade` says, a little smaller.
// Their rows and size stay as they are throughout, so that nothing shifts as they come and go.
function Prog__PopupLook Prog__PaletteLook(const Prog_State *state, UI_Key key)
{
    f32 in = 1;
    if (UI->animate) {
        f32 t = MinF32(1, (f32)UI_TimeSince(key) / 250000.0f);
        if (t < 1) UI_KeepAnimating();
        in = Prog__Bezier(t, 0.16f, 1, 0.3f, 1);
    }
    f32 out = 1 - state->paletteFade;
    return (Prog__PopupLook){ (1 - 0.02f * (1 - in)) * (1 - 0.01f * out), in * state->paletteFade };
}

// How far from its place a slide starts at most, whatever the distance.
function f32 Prog__SlideCap(const Prog_Metrics *m) { return floorf(30.0f * m->scale + 0.5f); }

// Gives the tip of the button just added, when it is under the pointer, `words` over its command `kind`, a line each; with kind None only the words.
function void Prog__DescribeTooltip(Prog_State *state, Prog_CommandKind kind, String words)
{
    Prog__NoteTooltip(state, kind, (String){0});
    UI_Block *button = UI->parent->last;
    if (!button || state->tooltipKey != button->key) return;
    state->tooltipDetail = words;
    state->tooltipDescribes = true;
}

// The same for a button inside a menu or the palette, whose tip shows over them.
function void Prog__PopupTooltip(Prog_State *state, String words)
{
    Prog__DescribeTooltip(state, Prog_CommandKind_None, words);
    UI_Block *button = UI->parent->last;
    if (button && state->tooltipKey == button->key) state->tooltipAbove = true;
}

// The same with `key`, which does what the button does, in a chip after the words.
function void Prog__PopupTooltipKey(Prog_State *state, String words, String key)
{
    Prog__PopupTooltip(state, words);
    UI_Block *button = UI->parent->last;
    if (button && state->tooltipKey == button->key) state->tooltipChip = key;
}

// The shadow of menus, the palette and Go To: only to the right and below, a fifth dark at the box's edge and fading out over 10.4 logical pixels.
// Offsets are from the root.
function void Prog__DropShadow(f32 x, f32 y, f32 width, f32 height, f32 radius, f32 opacity, const Prog_Metrics *m)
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

// A card's shadow, at `x`, `y` from `view`'s corner, kept within its stack's corner, so that a card in the sidebar casts none over the panel beside it.
function void Prog__CardShadow(R_Rect corner, R_Rect view, f32 x, f32 y, f32 width, f32 height, f32 opacity, const Prog_Metrics *m)
{
    UI_SetNextFloatingOffset((UI_Vec2){ corner.x0 - view.x0, corner.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(corner.x1 - corner.x0));
    UI_SetNextPrefHeight(UI_Pixels(corner.y1 - corner.y0));
    UI_Block *clip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(clip) Prog__DropShadow(x - (corner.x0 - view.x0), y - (corner.y0 - view.y0), width, height, m->radius * 2, opacity, m);
}

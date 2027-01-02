// How the times and springs of Motion.h are moved by.

// A time of Motion.h as the clock counts it.
function u64 Prog_Microseconds(u32 milliseconds) { return (u64)milliseconds * 1000; }

// How far a move that takes `milliseconds` is `since` microseconds after it started, evenly from 0 to 1; over at once without animations.
function f32 Prog_Passed(u64 since, u32 milliseconds) { return UI->animate ? MinF32(1, (f32)since / (f32)Prog_Microseconds(milliseconds)) : 1; }

// The same for one that is quick at first and ever slower, `milliseconds` its time constant.
function f32 Prog_Decayed(u64 since, u32 milliseconds) { return UI->animate ? 1 - expf(-(f32)since / (f32)Prog_Microseconds(milliseconds)) : 1; }

// The value kept under `key`, moved toward `target` at a steady pace that covers 1 in `milliseconds`, for a curve to ease.
function f32 Prog_Steady(UI_Key key, f32 target, u32 milliseconds) { return UI_Steady(key, target, (f32)milliseconds / 1000.0f); }

// The value kept under `key`, starting at `initial`, along `spring` toward `target`, which it is at once it has come to rest.
function f32 Prog_SpringTo(UI_Key key, f32 target, f32 initial, Prog_Spring spring)
{
    UI_Animation *animation = UI_AnimationOf(key, initial);
    return animation && UI_SpringStep(animation, target, spring.response, spring.damping) ? animation->value : target;
}

// How far what `key` is for is lit, from 0 to 1, over `milliseconds` both ways and easing at either end. Nothing is kept of it while it is out.
function f32 Prog_Lit(UI_Key key, b32 on, u32 milliseconds)
{
    if (!UI->animate) return on ? 1.0f : 0.0f;
    if (!on && UI_Kept(key) <= 0) return 0;
    UI_Animation *animation = UI_AnimationOf(key, 0);
    if (!animation) return on ? 1.0f : 0.0f;
    f32 target = on ? 1.0f : 0.0f, step = UI->dt * 1000.0f / (f32)milliseconds;
    if (fabsf(target - animation->value) <= step) {
        animation->value = target;
    } else {
        animation->value += on ? step : -step;
        UI->animating = true;
    }
    f32 t = animation->value;
    return t * t * (3 - 2 * t);
}

// The same along `spring`, which may go a little past 1.
function f32 Prog_Sprung(UI_Key key, b32 on, Prog_Spring spring)
{
    if (!UI->animate) return on ? 1.0f : 0.0f;
    if (!on && UI_Kept(key) == 0) return 0;
    return Prog_SpringTo(key, on ? 1.0f : 0.0f, 0, spring);
}

// An even move from 0 to 1 eased out: quick away from where it was, gentle into place.
function f32 Prog_EaseOut(f32 t) { return 1 - (1 - t) * (1 - t) * (1 - t); }

// A cubic Bezier easing from 0 to 1 through the control points (x1, y1) and (x2, y2), as CSS's cubic-bezier(), at `t` of the way.
function f32 Prog_Bezier(f32 t, f32 x1, f32 y1, f32 x2, f32 y2)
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

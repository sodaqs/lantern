// What is switched, ticked and chosen: a switch, a check box, a slider, and a few choices side by side.

// A knob, a white pill over two small shadows, at `x`, `y` of the block being built.
function void Prog_Knob(f32 x, f32 y, f32 width, f32 height, R_Color color, const Prog_Metrics *m)
{
    const struct { f32 down, reach, dark; } shadows[] = { { 2, 6, 0.16f }, { 1, 2, 0.2f } };
    f32 s = m->scale;
    for (u32 i = 0; i < CArrayCount(shadows); ++i) {
        f32 reach = shadows[i].reach * s;
        UI_SetNextFloatingOffset((UI_Vec2){ x - reach * 0.5f, y - reach * 0.5f + shadows[i].down * s });
        UI_SetNextPrefWidth(UI_Pixels(width + reach));
        UI_SetNextPrefHeight(UI_Pixels(height + reach));
        UI_SetNextCornerRadius((height + reach) * 0.5f);
        UI_SetNextSoftness(reach);
        UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, shadows[i].dark } });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(height * 0.5f);
    UI_SetNextColors((UI_Colors){ .background = color });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// A switch, on while `on`, which reports its clicks. Its knob crosses over along a spring, longer the faster it goes and while it is held, and
// the track takes the accent as it does.
function f32 Prog__SwitchHeight(const Prog_Metrics *m) { return floorf(20.0f * m->scale + 0.5f); }
function f32 Prog_SwitchWidth(const Prog_Metrics *m) { return floorf(36.0f * m->scale + 0.5f); }
function UI_Interaction Prog_Switch(UI_Key key, b32 on, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 wide = Prog_SwitchWidth(m), tall = Prog__SwitchHeight(m), inset = floorf(2.0f * m->scale + 0.5f), knob = tall - 2 * inset;
    Prog_Feel feel = Prog_FeelOf(key, UI->hotKey == key, UI->activeKey == key);
    UI_Key knobKey = UI_KeyFromStr(key, S("Knob"));
    f32 at = UI_Clamp(Prog_SpringTo(knobKey, on ? 1.0f : 0.0f, on ? 1.0f : 0.0f, Prog_Spring_Switch), 0, 1);
    UI_Animation *moving = UI_AnimationOf(knobKey, at);
    f32 speed = moving && UI->animate ? MinF32(1, fabsf(moving->velocity) / 6.0f) : 0, length = knob + 4.0f * m->scale * feel.press + 0.28f * knob * speed;
    UI_SetNextPrefWidth(UI_Pixels(wide));
    UI_SetNextPrefHeight(UI_Pixels(tall));
    UI_SetNextCornerRadius(tall * 0.5f);
    UI_SetNextColors((UI_Colors){ .background = Prog_Mix(Prog_Ink(Prog_Ink_Track + 0.05f * feel.hover), theme->accent, at) });
    UI_Block *toggle = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable);
    UI_Interaction result = UI_InteractionFromBlock(toggle);
    UI_Parent(toggle) Prog_Knob(inset + at * (wide - 2 * inset - length), inset, length, knob, Prog_Mix((R_Color){ 0.97f, 0.97f, 0.97f, 1 }, Prog_OnAccent(), at), m);
    return result;
}

// A line of `thick` from `from` to `to`, both shares of the `side` of the block being built.
function void Prog__Stroke(UI_Vec2 from, UI_Vec2 to, f32 side, f32 thick, R_Color color)
{
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(side));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextLine((UI_Vec2){ from.x * side, from.y * side }, (UI_Vec2){ to.x * side, to.y * side }, thick);
    UI_SetNextColors((UI_Colors){ .background = color });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawLine);
}

// How far the mark of the box `key` is on its way in, kept under `way`, a little past 1 as it lands. One that comes into view already marked,
// as a selected row scrolled to, has it there.
function f32 Prog__MarkWay(UI_Key key, UI_Key way, b32 on)
{
    return on && !UI_Find(key) ? Prog_SpringTo(way, 1, 1, Prog_Spring_Check) : Prog_Sprung(way, on, on ? Prog_Spring_Check : Prog_Spring_Uncheck);
}

// A check box, ticked while `on` and with a dash while `partly`: it fills as it is ticked, and the tick is drawn along its way. `hot` lights it
// where the row it is in is what a press takes. `flags` say what it takes itself, and whether it floats, at the offset set for it.
function f32 Prog_CheckSize(const Prog_Metrics *m) { return floorf(16.0f * m->scale + 0.5f); }
function UI_Interaction Prog_CheckBox(UI_Key key, b32 on, b32 partly, b32 hot, UI_Flags flags, const Prog_Metrics *m)
{
    f32 side = Prog_CheckSize(m), stroke = 1.8f * m->scale;
    b32 filled = on || partly;
    Prog_Feel feel = Prog_FeelOf(key, hot || UI->hotKey == key, UI->activeKey == key);
    f32 way = Prog__MarkWay(key, UI_KeyFromStr(key, S("Tick")), filled), t = UI_Clamp(way, 0, 1);
    R_Color edge = Prog_ControlEdge(feel.hover);
    edge.a *= 1 - t;
    UI_SetNextPrefWidth(UI_Pixels(side));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextCornerRadius(floorf(5.0f * m->scale + 0.5f));
    UI_SetNextBorderThickness(MaxF32(1, floorf(m->scale + 0.5f)));
    UI_SetNextScale(1 - 0.06f * feel.press + 0.5f * (way - t));
    UI_SetNextColors((UI_Colors){ .background = Prog_Mix(Prog_Ink(Prog_Ink_Well), Prog_CurrentTheme()->accent, t), .border = edge });
    UI_Block *box = UI_AddBlockFromKey(key, flags | UI_Flag_DrawBackground | (edge.a > 0 ? UI_Flag_DrawBorder : 0));
    UI_Interaction result = UI_InteractionFromBlock(box);
    if (t <= 0) return result;
    R_Color ink = Prog_OnAccent();
    ink.a *= MinF32(1, t * 2);
    // It goes out as what it last was, a dash or a tick.
    UI_Animation *dash = UI_AnimationOf(UI_KeyFromStr(key, S("Dash")), 0);
    if (dash && filled) dash->value = partly ? 1.0f : 0.0f;
    UI_Parent(box) {
        if (dash ? dash->value > 0 : partly) {
            Prog__Stroke((UI_Vec2){ 0.5f - 0.22f * t, 0.5f }, (UI_Vec2){ 0.5f + 0.22f * t, 0.5f }, side, stroke, ink);
        } else {
            // The short arm is a third of the way.
            const UI_Vec2 from = { 0.25f, 0.53f }, turn = { 0.43f, 0.7f }, to = { 0.76f, 0.33f };
            f32 first = MinF32(1, t / 0.34f), second = UI_Clamp((t - 0.34f) / 0.66f, 0, 1);
            Prog__Stroke(from, (UI_Vec2){ from.x + (turn.x - from.x) * first, from.y + (turn.y - from.y) * first }, side, stroke, ink);
            if (second > 0) Prog__Stroke(turn, (UI_Vec2){ turn.x + (to.x - turn.x) * second, turn.y + (to.y - turn.y) * second }, side, stroke, ink);
        }
    }
    return result;
}

// The ring of one of a few choices, with a dot that grows in the one chosen; `hot` where the row it is in is under the pointer.
function void Prog_RadioMark(UI_Key key, b32 on, b32 hot, const Prog_Metrics *m)
{
    f32 side = Prog_CheckSize(m), way = Prog__MarkWay(key, UI_KeyFromStr(key, S("Dot")), on), t = UI_Clamp(way, 0, 1);
    UI_SetNextPrefWidth(UI_Pixels(side));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextCornerRadius(side * 0.5f);
    UI_SetNextBorderThickness(MaxF32(1, floorf(m->scale + 0.5f)));
    UI_SetNextColors((UI_Colors){ .background = Prog_Mix(Prog_Ink(Prog_Ink_Well), Prog_CurrentTheme()->accent, t), .border = Prog_Fade(Prog_ControlEdge(hot ? 1.0f : 0.0f), 1 - t) });
    UI_Block *ring = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | (t < 1 ? UI_Flag_DrawBorder : 0));
    if (t <= 0) return;
    f32 dot = 6.0f * m->scale * way;
    UI_Parent(ring) {
        UI_SetNextFloatingOffset((UI_Vec2){ (side - dot) * 0.5f, (side - dot) * 0.5f });
        UI_SetNextPrefWidth(UI_Pixels(dot));
        UI_SetNextPrefHeight(UI_Pixels(dot));
        UI_SetNextCornerRadius(dot * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = Prog_OnAccent() });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// A slider's track from `x`, `width` long in the middle of the block being built, `height` tall, filled up to `at` of the way, with the knob there.
function f32 Prog_SliderKnob(const Prog_Metrics *m) { return floorf(16.0f * m->scale + 0.5f); }
function void Prog_SliderBar(f32 x, f32 width, f32 height, f32 at, Prog_Feel feel, const Prog_Metrics *m)
{
    f32 thick = MaxF32(2, floorf(4.0f * m->scale + 0.5f)), middle = floorf((height - thick) * 0.5f), to = floorf(at * width + 0.5f);
    for (u32 i = 0; i < 2; ++i) {
        UI_SetNextFloatingOffset((UI_Vec2){ x, middle });
        UI_SetNextPrefWidth(UI_Pixels(i ? to : width));
        UI_SetNextPrefHeight(UI_Pixels(thick));
        UI_SetNextCornerRadius(thick * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = i ? Prog_CurrentTheme()->accent : Prog_Ink(Prog_Ink_Track) });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    f32 knob = Prog_SliderKnob(m) * (1 + 0.08f * feel.hover - 0.06f * feel.press);
    Prog_Knob(x + to - knob * 0.5f, (height - knob) * 0.5f, knob, knob, (R_Color){ 0.97f, 0.97f, 0.97f, 1 }, m);
}

// What lies under the one chosen of several, at `x`, `y` of the block being built, and slides to the next one chosen: the edge in front goes
// ahead and the one behind catches up. It is white on a light theme, over a small shadow, and a layer of the text's color on a dark one.
function void Prog_ChoiceBed(UI_Key key, f32 x, f32 y, f32 width, f32 height, f32 radius, const Prog_Metrics *m)
{
    UI_Key leftKey = UI_KeyFromStr(key, S("Left")), rightKey = UI_KeyFromStr(key, S("Right"));
    b32 rightward = x + width > UI_KeptOr(rightKey, x + width);
    f32 left = Prog_SpringTo(leftKey, x, x, rightward ? Prog_Spring_Trail : Prog_Spring_Lead);
    f32 right = Prog_SpringTo(rightKey, x + width, x + width, rightward ? Prog_Spring_Lead : Prog_Spring_Trail);
    b32 dark = Prog_DarkTheme();
    if (!dark) {
        f32 reach = 3.0f * m->scale;
        UI_SetNextFloatingOffset((UI_Vec2){ left - reach * 0.5f, y - reach * 0.5f + m->scale });
        UI_SetNextPrefWidth(UI_Pixels(MaxF32(0, right - left) + reach));
        UI_SetNextPrefHeight(UI_Pixels(height + reach));
        UI_SetNextCornerRadius(radius + reach * 0.5f);
        UI_SetNextSoftness(reach);
        UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, 0.14f } });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ left, y });
    UI_SetNextPrefWidth(UI_Pixels(MaxF32(0, right - left)));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = dark ? Prog_Ink(0.13f) : (R_Color){ 1, 1, 1, 1 } });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// A few choices side by side on a faint bed, the chosen one on a layer of its own that slides to the next. A NULL font is the icon font's. A
// choice is a toolbar button's square, or as wide as its words and a little room beside them where they would not fit in it, as a codec's name.
function Prog_Choice Prog_ChoiceGroup(const String *keys, const String *labels, const R_Font *const *fonts, u32 count, u32 chosen, const Prog_Metrics *m)
{
    Prog_Choice result = {0};
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = Prog_StripHeight(m), inset = floorf(2.0f * s + 0.5f), side = floorf(8.0f * s + 0.5f);
    f32 widths[8], width = 2 * inset, height = Prog_ToolbarButtonHeight(m), tall = height - 2 * inset, at = inset;
    Assert(count <= CArrayCount(widths));
    for (u32 i = 0; i < count; ++i) {
        f32 words = fonts && fonts[i] ? ceilf(R_TextWidth(fonts[i], labels[i])) + 2 * side : 0;
        widths[i] = MaxF32(Prog_ToolbarButtonWidth(m), words);
        width += widths[i];
    }
    UI_SetNextChildrenPadding((UI_Padding){ inset, 0, inset, 0 });
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *group = Prog_Box(UI_Pixels(width), UI_Pixels(bar), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(group) {
        UI_SetNextFloatingOffset((UI_Vec2){ -inset, floorf((bar - height) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextColors((UI_Colors){ .background = Prog_Ink(Prog_Ink_Well) });
        UI_Parent(UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground)) {
            for (u32 i = 0; i < chosen && i < count; ++i) at += widths[i];
            if (chosen < count) Prog_ChoiceBed(UI_KeyFromStr(0, keys[0]), at, inset, widths[chosen], tall, m->radius - inset, m);
        }
        for (u32 i = 0; i < count; ++i) {
            UI_Key key = UI_KeyFromStr(0, keys[i]);
            f32 lit = chosen == i ? 1 : 0.7f * Prog_FeelOf(key, UI->hotKey == key, UI->activeKey == key).hover;
            UI_SetNextPrefWidth(UI_Pixels(widths[i]));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextColors((UI_Colors){ .text = Prog_Mix(theme->icon, theme->text, lit) });
            UI_SetNextFont(fonts && fonts[i] ? fonts[i] : m->icons);
            UI_SetNextText(labels[i]);
            UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
            if (UI->hotKey == key) result.hot = button, result.hotIndex = i;
            UI_Interaction interaction = UI_InteractionFromBlock(button);
            if (interaction.clicked) result.clicked = true, result.index = i, result.order = interaction.clickOrder;
        }
    }
    return result;
}

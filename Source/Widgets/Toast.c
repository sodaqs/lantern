// The stack of toasts at the window's foot: the newest in front, those before it standing behind it with their edges over it, and all of them one
// over another while the pointer is on the stack, each with all of its text.

// A toast's text as it is broken into lines.
typedef struct Prog__ToastText {
    String titles[6], lines[20];
    u32 titleCount, lineCount;
    f32 height;  // of the toast with it
} Prog__ToastText;

typedef struct Prog__ToastLaid {
    Prog__ToastText closed, whole;  // a few lines of it at most, and all of it, as the open stack has it
    f32 room;                       // how wide the text may be
    f32 open;                       // its height in the open stack: of all of its text, of a few lines where the window is too low for it, or 0 for none
    b32 under;                      // its own button is under its text rather than beside it
    b32 narrow;                     // it has no room for the buttons that only the open stack shows
} Prog__ToastLaid;

function f32 Prog__ToastPixels(f32 logical, const Prog_Metrics *m) { return floorf(logical * m->scale + 0.5f); }

// What is around the text: the margins over and under it, and its left edge, past the icon.
function f32 Prog__ToastPad(const Prog_Metrics *m) { return Prog__ToastPixels(14, m); }
function f32 Prog__ToastLeft(const Prog_Metrics *m) { return Prog__ToastPixels(44, m); }
function f32 Prog__ToastTitleLine(const Prog_Metrics *m) { return MaxF32(Prog__ToastPixels(20, m), m->font->lineHeight); }
function f32 Prog__ToastTextLine(const Prog_Metrics *m) { return MaxF32(Prog__ToastPixels(18, m), m->detail->lineHeight); }
function f32 Prog__ToastButtonHeight(const Prog_Metrics *m) { return Prog_Roomy(m->detail, 28.0f, 2.0f, m->scale); }

function String Prog__ToastTimes(Arena *frame, const Prog_Toast *toast) { return toast->count > 1 ? StrFormat(frame, "\u00D7%u", toast->count) : (String){0}; }

function Prog__ToastText Prog__BreakToast(Arena *frame, const Prog_Toast *toast, f32 room, b32 under, u32 titles, u32 lines, const Prog_Metrics *m)
{
    Prog__ToastText result = {0};
    String times = Prog__ToastTimes(frame, toast);
    f32 first = times.length ? MaxF32(0, room - R_TextWidth(m->detail, times) - Prog__ToastPixels(6, m)) : room;
    result.titleCount = Prog_WrapLines(frame, m->font, toast->title, first, room, result.titles, Min(titles, (u32)CArrayCount(result.titles)));
    result.lineCount = Prog_WrapLines(frame, m->detail, toast->message, room, room, result.lines, Min(lines, (u32)CArrayCount(result.lines)));
    result.height = 2 * Prog__ToastPad(m) + (f32)Max(result.titleCount, 1u) * Prog__ToastTitleLine(m);
    if (result.lineCount) result.height += Prog__ToastPixels(2, m) + (f32)result.lineCount * Prog__ToastTextLine(m);
    if (under) result.height += Prog__ToastPixels(10, m) + Prog__ToastButtonHeight(m);
    return result;
}

// The text keeps clear of the buttons that only the open stack shows, so that it breaks as it did once they come.
function Prog__ToastLaid Prog__LayToast(Arena *frame, const Prog_Toast *toast, f32 width, const Prog_Metrics *m)
{
    Prog__ToastLaid result = {0};
    f32 button = Prog__ToastPixels(24, m), least = Prog__ToastPixels(40, m);
    f32 clear = width - Prog__ToastLeft(m) - Prog__ToastPixels(24, m) - button, room = clear - (toast->mutes ? 2 : 1) * button;
    result.narrow = room < Prog__ToastPixels(140, m);
    if (result.narrow) room = clear;
    f32 own = toast->action.length ? Prog_WordButtonWidth(toast->action, (String){0}, Prog__ToastButtonHeight(m), m) + Prog__ToastPixels(8, m) : 0;
    result.room = MaxF32(least, room - own);
    result.whole = Prog__BreakToast(frame, toast, result.room, false, UINT32_MAX, UINT32_MAX, m);
    // Its own button is beside a text of a line or two, and under a longer one, which has the whole width then.
    if (own > 0 && (room - own < Prog__ToastPixels(120, m) || result.whole.titleCount + result.whole.lineCount > 2)) {
        result.under = true;
        result.room = MaxF32(least, room);
        result.whole = Prog__BreakToast(frame, toast, result.room, true, UINT32_MAX, UINT32_MAX, m);
    }
    result.closed = Prog__BreakToast(frame, toast, result.room, result.under, 2, 3, m);
    return result;
}

// Notes what the pointer did with a button just added.
function void Prog__ToastPressed(Prog_ToastsShown *shown, const Prog_Toast *toast, Prog_ToastPart part, UI_Interaction interaction)
{
    const UI_Block *button = UI->parent->last;
    if (interaction.clicked) shown->id = toast->id, shown->pressed = part, shown->order = interaction.clickOrder;
    if (UI->hotKey == button->key) shown->hot = part, shown->button = button;
}

function void Prog__ToastIconButton(Arena *frame, Prog_ToastsShown *shown, const Prog_Toast *toast, Prog_ToastPart part, const char *name, String icon, const R_Font *icons, f32 ink,
                                    const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 side = Prog__ToastPixels(24, m);
    Prog__ToastPressed(shown, toast, part, Prog_TextButton(StrFormat(frame, "Toast%s/%" PRIu64, name, toast->id), icon, icons, UI_Pixels(side), side, 0,
                                                           Prog_Fade(theme->icon, ink), theme->text, theme->iconDisabled, true, m));
}

function void Prog__ToastOwnButton(Arena *frame, Prog_ToastsShown *shown, const Prog_Toast *toast, const Prog_Metrics *m)
{
    Prog__ToastPressed(shown, toast, Prog_ToastPart_Action, Prog_WordButton(UI_KeyFromStr(0, StrFormat(frame, "ToastAction/%" PRIu64, toast->id)), toast->action, (String){0},
                                                                            Prog_ButtonKind_Soft, Prog__ToastButtonHeight(m), true, m));
}

// A box of a toast's, at `x`, `y` from its corner.
function UI_Block *Prog__ToastBox(f32 x, f32 y, f32 width, f32 height, UI_Layout layout)
{
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(layout);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, layout == UI_Layout_Horizontal ? 0.5f : 0 });
    return UI_AddBlock(UI_Flag_Floating);
}

// What is on a toast `width` by `height`: its icon, its text and its buttons, of which the one that closes it is always there, `tools` how far the
// others have come. The buttons stay where they are as the toast grows upward, so that none moves from under the pointer.
function void Prog__ToastContents(Arena *frame, Prog_ToastsShown *shown, const Prog_Toast *toast, const Prog__ToastLaid *laid, b32 whole, f32 width, f32 height, f32 tools,
                                  const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog__ToastText *text = whole ? &laid->whole : &laid->closed;
    f32 pad = Prog__ToastPad(m), left = Prog__ToastLeft(m), titleLine = Prog__ToastTitleLine(m), textLine = Prog__ToastTextLine(m), edge = Prog__ToastPixels(16, m);
    f32 button = Prog__ToastPixels(24, m), own = Prog__ToastButtonHeight(m), foot = pad + (laid->under ? Prog__ToastPixels(10, m) + own : 0);
    UI_Parent(Prog__ToastBox(edge, pad, edge, titleLine, UI_Layout_Horizontal)) Prog_IconBlock(toast->icon, edge, titleLine, toast->tint, 0.5f, m);
    UI_Parent(Prog__ToastBox(left, pad, laid->room, text->height, UI_Layout_Vertical)) {
        for (u32 i = 0; i < text->titleCount; ++i) {
            String times = i ? (String){0} : Prog__ToastTimes(frame, toast);
            UI_Parent(Prog_Box(UI_Flex(), UI_Pixels(titleLine), UI_Layout_Horizontal, (R_Color){0}, 0)) {
                Prog_Label(text->titles[i], UI_TextContent(), titleLine, 0, theme->text, 0);
                if (times.length) {
                    UI_SetNextFont(m->detail);
                    Prog_LabelPadded(times, UI_TextContent(), titleLine, Prog__ToastPixels(6, m), 0, theme->textDim, 0);
                }
            }
        }
        if (text->lineCount) Prog_Spacer(UI_Flex(), UI_Pixels(Prog__ToastPixels(2, m)));
        // While it grows, the lines there is room for.
        f32 room = height - foot - pad - (f32)text->titleCount * titleLine;
        for (u32 i = 0; i < text->lineCount && (f32)(i + 1) * textLine <= room; ++i) {
            UI_SetNextFont(m->detail);
            Prog_Label(text->lines[i], UI_Flex(), textLine, 0, theme->textDim, 0);
        }
    }
    f32 muting = laid->narrow ? 0 : (toast->mutes ? 2 : 1) * button;
    b32 beside = toast->action.length && !laid->under;
    f32 across = muting + (beside ? Prog_WordButtonWidth(toast->action, (String){0}, Prog__ToastButtonHeight(m), m) + Prog__ToastPixels(8, m) : 0) + button, tall = MaxF32(button, own);
    // In the middle of the text, as it is while closed.
    f32 middle = foot + (laid->closed.height - foot - pad) * 0.5f;
    UI_Parent(Prog__ToastBox(width - Prog__ToastPixels(12, m) - across, height - floorf(middle + tall * 0.5f), across, tall, UI_Layout_Horizontal)) {
        UI_SetNextPrefWidth(UI_Pixels(muting));
        UI_SetNextPrefHeight(UI_Pixels(button));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextOpacity(tools);
        UI_Block *come = UI_AddBlock(0);
        if (tools > 0.01f && muting > 0) {
            UI_Parent(come) {
                if (toast->mutes) Prog__ToastIconButton(frame, shown, toast, Prog_ToastPart_Mute, "Mute", Icon_BellOff, m->iconsSmall, 1, m);
                Prog__ToastIconButton(frame, shown, toast, Prog_ToastPart_Copy, "Copy", Icon_Copy, m->iconsSmall, 1, m);
            }
        }
        if (beside) {
            Prog__ToastOwnButton(frame, shown, toast, m);
            Prog_Spacer(UI_Pixels(Prog__ToastPixels(8, m)), UI_Pixels(button));
        }
        Prog__ToastIconButton(frame, shown, toast, Prog_ToastPart_Close, "Close", Icon_X, m->icons, 0.5f + 0.5f * tools, m);
    }
    // Under the text, or further left where it is too wide for that.
    f32 under = MaxF32(edge, MinF32(left, width - edge - Prog_WordButtonWidth(toast->action, (String){0}, Prog__ToastButtonHeight(m), m)));
    if (laid->under) UI_Parent(Prog__ToastBox(under, height - pad - own, width - under - edge, own, UI_Layout_Horizontal)) Prog__ToastOwnButton(frame, shown, toast, m);
}

// The value kept under `key`, along the toasts' spring toward `target`, or as it is for one on its way out, which goes from where it was.
function f32 Prog__ToastValue(UI_Key key, f32 target, b32 going)
{
    if (!going) return Prog_SpringTo(key, target, target, Prog_Spring_ToastMove);
    const UI_Animation *animation = UI_AnimationOf(key, target);
    return animation ? animation->value : target;
}

// Gives the `count` toasts their heights in an open stack that may be `tall`, and returns its own: each a few lines, the newest first, for as many as
// there is room for, then all of its text where there is room left. The newest always shows.
function f32 Prog__OpenToasts(Prog__ToastLaid *laid, const Prog_Toast *toasts, u32 count, f32 tall, f32 gap)
{
    f32 result = 0, left = tall + gap;
    for (u32 i = count; i-- > 0;) {
        if (toasts[i].going) continue;
        f32 height = laid[i].closed.height;
        if (result > 0 && height + gap > left) break;
        laid[i].open = height;
        left -= height + gap;
        result += height + gap;
    }
    for (u32 i = count; i-- > 0;) {
        f32 more = laid[i].whole.height - laid[i].closed.height;
        if (laid[i].open <= 0 || more > left) continue;
        laid[i].open = laid[i].whole.height;
        left -= more;
        result += more;
    }
    return MaxF32(0, result - gap);
}

// Draws the `count` toasts, the oldest first, with the front one's foot at `place`, and says what the pointer did with them. The stack opens under
// the pointer where `mayOpen`.
function Prog_ToastsShown Prog_Toasts(Arena *frame, const Prog_Toast *toasts, u32 count, Prog_ToastsPlace place, b32 mayOpen, const Prog_Metrics *m)
{
    Prog_ToastsShown result = {0};
    UI_Key key = UI_KeyFromStr(0, S("Toasts"));
    const UI_Block *before = UI_Find(key);
    result.open = mayOpen && before && UI_HotWithin(before);
    f32 gap = Prog__ToastPixels(8, m), peek = Prog__ToastPixels(10, m), front = 0;
    u32 shown = 0;
    Prog__ToastLaid *laid = ArenaPushArray(frame, count, Prog__ToastLaid);
    for (u32 i = count; i-- > 0;) {
        laid[i] = Prog__LayToast(frame, &toasts[i], place.width, m);
        if (toasts[i].going) continue;
        if (!shown++) front = laid[i].closed.height;
    }
    f32 open = Prog__OpenToasts(laid, toasts, count, place.bottom - place.top, gap);
    f32 tools = UI_Animate(UI_KeyFromStr(key, S("Tools")), result.open ? 1 : 0, 0);
    // The stack takes the presses on it, and those between the toasts while it is open, which keeps it open. Each toast covers those behind it, as
    // it blurs what is behind them all.
    // Open, it is as tall as closed at least, where there is room for the front one alone: it would otherwise shrink from under the pointer.
    f32 closed = front + peek * (f32)Min(Max(shown, 1u) - 1, 2u), height = !shown ? 0 : result.open ? MaxF32(open, closed) : closed;
    UI_SetNextFloatingOffset((UI_Vec2){ place.x, place.bottom - height });
    UI_SetNextPrefWidth(UI_Pixels(shown ? place.width : 0));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextBlurSource(1);
    UI_Block *stack = UI_AddBlockFromKey(key, UI_Flag_Floating | (shown ? UI_Flag_MouseClickable : 0));
    f32 *rises = ArenaPushArray(frame, count, f32), rise = 0;
    u32 *levels = ArenaPushArray(frame, count, u32), level = 0;
    for (u32 i = count; i-- > 0;) {
        // One the open stack has no room for waits behind the last that it has.
        b32 left = result.open && !toasts[i].going && laid[i].open <= 0;
        rises[i] = !result.open ? peek * (f32)Min(level, 3u) : left ? MaxF32(0, open - front) : rise;
        levels[i] = level;
        if (toasts[i].going) continue;
        if (!left) rise += laid[i].open + gap;
        ++level;
    }
    UI_Parent(stack) {
        for (u32 i = 0; i < count; ++i) {
            const Prog_Toast *toast = &toasts[i];
            b32 behind = levels[i] && !result.open, hidden = result.open ? laid[i].open <= 0 : levels[i] >= 3;
            UI_Key own = UI_KeyFromStr(0, StrFormat(frame, "Toast/%" PRIu64, toast->id));
            f32 up = Prog__ToastValue(UI_KeyFromStr(own, S("Rise")), rises[i], toast->going);
            f32 tall = floorf(Prog__ToastValue(UI_KeyFromStr(own, S("Height")), result.open && !hidden ? laid[i].open : behind || hidden ? front : laid[i].closed.height, toast->going) + 0.5f);
            f32 scale = Prog__ToastValue(UI_KeyFromStr(own, S("Scale")), behind ? 1 - 0.05f * (f32)Min(levels[i], 3u) : 1, toast->going);
            f32 come = Prog_SpringTo(UI_KeyFromStr(own, S("Come")), toast->going ? 0 : 1, 0, toast->going ? Prog_Spring_ToastGo : Prog_Spring_ToastCome);
            UI_Key lit = UI_KeyFromStr(own, S("Lit")), contents = UI_KeyFromStr(own, S("Contents"));
            f32 opacity = UI_Animate(lit, toast->going ? UI_KeptOr(lit, 1) : hidden ? 0 : 1, 1) * UI_Clamp(come, 0, 1);
            f32 ink = UI_Animate(contents, toast->going ? UI_KeptOr(contents, 1) : behind || hidden ? 0 : 1, 1);
            if (opacity <= 0.004f) continue;
            Prog_Popup box = {
                .x = 0, .y = floorf(height - up - tall + (1 - come) * Prog__ToastPixels(24, m) + 0.5f), .width = place.width, .height = tall,
                .radius = m->panel, .opacity = opacity, .scale = scale, .stays = true, .edge = m->stroke, .fill = Prog_CurrentTheme()->menu,
            };
            UI_Block *card = Prog_PopupBox(own, &box, 0, m);
            if (ink <= 0.01f) continue;
            UI_Parent(card) {
                UI_SetNextOpacity(ink);
                UI_Parent(Prog__ToastBox(0, 0, place.width, tall, UI_Layout_Vertical)) {
                    // One on its way out takes no presses, which are for what is under it, and keeps its text as it was.
                    if (toast->going) UI_NoInput() Prog__ToastContents(frame, &result, toast, &laid[i], tall > laid[i].closed.height, place.width, tall, tools, m);
                    else Prog__ToastContents(frame, &result, toast, &laid[i], result.open && laid[i].open >= laid[i].whole.height, place.width, tall, tools, m);
                }
            }
        }
    }
    UI_SetNextBlurSource(2);
    UI_AddBlock(UI_Flag_Floating);
    return result;
}

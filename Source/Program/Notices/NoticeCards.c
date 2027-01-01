// The notices as cards, and the list of the muted ones.

// The dropdown of the muted kinds of notice under their option: each by its name with a button that shows it again, then one that shows
// them all again.
function void Prog__MutedDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->mutedOpen) return;
    Arena *frame = &state->frameArena;
    UI_Block *button = UI__Find(UI_KeyFromStr(0, S("OptionMuted")));
    u64 count = state->mutedNotices.header.count;
    if (!button || button->rect.x1 <= button->rect.x0 || !count) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    // Taller than the choices' rows, so that an x's hover keeps clear of the line under it.
    f32 s = m->scale, row = floorf(30.4f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f), line = MaxF32(1, floorf(0.8f * s + 0.5f));
    f32 slot = floorf(24.8f * s + 0.5f), lead = floorf(14.4f * s + 0.5f) - inset, radius = floorf(6.4f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("MutedReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("MutedReveal")));
    row = floorf(row * grow + 0.5f);
    f32 width = floorf(240.0f * s + 0.5f);
    for (u64 i = 0; i < count; ++i) width = MaxF32(width, 2 * inset + lead + R_TextWidth(m->font, Prog_NoticeKindName(frame, state->mutedNotices.v[i])) + slot + inset);
    f32 height = 2 * pad + (f32)(count + 1) * row + line;
    f32 x = MinF32(button->rect.x0 - view.x0, view.x1 - view.x0 - width), y = button->rect.y1 - view.y0 + floorf(0.8f * s + 0.5f);
    if (y + height > view.y1 - view.y0) y = MaxF32(0, button->rect.y0 - view.y0 - floorf(0.8f * s + 0.5f) - height);
    // A press anywhere else closes it.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, S("MutedCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_MutedNoticesOpen, 0, 0, outside.pressOrder);
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Muted")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        for (u64 i = 0; i <= count; ++i) {
            // A line before the last row, which shows them all again.
            if (i == count) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
            // A kind is shown again by its x alone; the last row, which shows them all again, as a whole.
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Muted/%" PRIu64, i));
            b32 all = i == count, lit = all && UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(2.4f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->selection });
            UI_Block *entry = UI_AddBlockFromKey(key, (all ? UI_Flag_LeftMouseClickable : 0) | (lit ? UI_Flag_DrawBackground : 0));
            UI_Interaction interaction = UI_InteractionFromBlock(entry);
            if (all && interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticesUnmuteAll, 0, 0, interaction.clickOrder);
            UI_Parent(entry) {
                R_Color ink = lit ? theme->contentSelection : theme->text;
                Prog__Spacer(UI_Pixels(lead), UI_Pixels(row));
                Prog__Label(i == count ? Tr("Restore all") : Prog_NoticeKindName(frame, state->mutedNotices.v[i]), UI_Flex(), row, 0, ink, 0);
                if (i < count) {
                    UI_Interaction unmute = Prog__CloseButton(StrFormat(frame, "Muted/%" PRIu64 "/Unmute", i), m);
                    if (unmute.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeUnmute, i, 0, unmute.clickOrder);
                    Prog__PopupTooltip(state, Tr("Remove from the muted ones, which shows it again."));
                }
            }
        }
    }
}

// Copies and moves that take a while, in cards at the bottom right: what goes where, the file being copied, how far it is, and a question when a name is taken.
// How long a warning and an info show, from when they came or were last under the pointer, and how long they take to fade.
enum { Prog_NoticeInfoMicroseconds = 3000000, Prog_NoticeWarningMicroseconds = 6000000, Prog_NoticeFadeMicroseconds = 300000 };

// How long `notice` has left before it is gone, or UINT64_MAX for an error or one made to stay, which stays until closed.
function u64 Prog_NoticeLeft(const Prog_Notice *notice, u64 now)
{
    if (notice->kind == Prog_NoticeKind_Error || notice->action || notice->stays) return UINT64_MAX;
    u64 lasts = notice->kind == Prog_NoticeKind_Warning ? Prog_NoticeWarningMicroseconds : Prog_NoticeInfoMicroseconds, gone = now - Min(notice->since, now);
    return gone < lasts ? lasts - gone : 0;
}

// A card narrower than this puts on lines of their own what a wide one has side by side.
function b32 Prog__NarrowCard(f32 width, const Prog_Metrics *m)
{
    return width < m->line * 22;
}

// The buttons that mute a notice's kind and copy its message.
function void Prog__NoticeButtons(Prog_State *state, const Prog_Notice *notice, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    // A warning or an info can be muted; an error only by hand, in MutedNotices.conf.
    if (notice->kind != Prog_NoticeKind_Error && notice->keyLength) {
        UI_Interaction mute = Prog__TextButton(StrFormat(frame, "NoticeMute/%" PRIu64, notice->id), Icon_BellOff, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                               theme->icon, theme->text, theme->iconDisabled, true, m);
        if (mute.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeMute, notice->id, 0, mute.clickOrder);
        Prog__PopupTooltip(state, Tr("Don't show this again."));
    }
    UI_Interaction copy = Prog__TextButton(StrFormat(frame, "NoticeCopy/%" PRIu64, notice->id), Icon_Copy, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                           theme->icon, theme->text, theme->iconDisabled, true, m);
    if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeCopy, notice->id, 0, copy.clickOrder);
    Prog__PopupTooltip(state, Tr("Copy the message."));
}

// The notices over the copy and move cards of `stack`, the newest lowest: the kind's icon in its color, the title, how many times it came,
// and buttons to mute it, copy it and close it, over its message, a few lines at most; a narrow card has the first two under its message.
// A notice under the pointer does not fade.
function void Prog__Notices(Prog_State *state, Prog__CardStack stack, const Prog_Metrics *m)
{
    if (!state->noticeCount) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    u64 now = PlatformNowMicroseconds();
    f32 width = floorf(MinF32(m->line * 26, stack.corner.x1 - stack.corner.x0 - 2 * stack.margin)), pad = m->inset * 0.75f, lineHeight = m->detail->lineHeight + floorf(1.6f * m->scale + 0.5f);
    f32 slot = floorf(m->line * 1.6f + 0.5f), bottom = stack.bottom;
    b32 narrow = Prog__NarrowCard(width, m);
    for (u32 n = state->noticeCount; n-- > 0;) {
        Prog_Notice *notice = &state->notices[n];
        u64 left = Prog_NoticeLeft(notice, now);
        if (!left) continue;
        R_Color tint = notice->kind == Prog_NoticeKind_Error ? theme->danger : notice->kind == Prog_NoticeKind_Warning ? Prog__GitInk(Prog_GitMark_Modified) : theme->accent;
        String icon = notice->kind == Prog_NoticeKind_Error ? Icon_CircleX : notice->kind == Prog_NoticeKind_Warning ? Icon_TriangleAlert : Icon_Info;
        String title = StrMake((const char *)notice->title, notice->titleLength), message = StrMake((const char *)notice->message, notice->messageLength);
        String lines[4];
        u32 lineCount = Prog__WrapLines(frame, m->detail, message, width - 2 * pad - slot, width - 2 * pad - slot, lines, CArrayCount(lines));
        // The title beside the close button, and the mute and copy buttons on a wide card, going on to a second line, under them, where it is longer.
        f32 room = width - 2 * pad - slot - Prog__ToolbarButtonWidth(m) - (narrow ? 0 : 2) * m->row - (notice->count > 1 ? m->line * 2 : 0) - m->gap;
        String titles[2] = { title };
        u32 titleCount = Max(Prog__WrapLines(frame, m->font, title, MaxF32(0, room), width - 2 * pad - slot, titles, CArrayCount(titles)), 1u);
        f32 actionHeight = notice->action ? m->bar : narrow ? m->row : 0;
        f32 height = 2 * pad + m->row + (f32)(titleCount - 1) * m->line + (f32)lineCount * lineHeight + actionHeight;
        bottom -= height + m->gap;
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Notice/%" PRIu64, notice->id));
        // It fades in its last moment, and comes in as the menus do.
        f32 opacity = MinF32(Prog__FadeIn(key), left < Prog_NoticeFadeMicroseconds ? (f32)left / (f32)Prog_NoticeFadeMicroseconds : 1);
        // Over a shadow, as the dialogs are, which sets it apart from the see-through window under it.
        Prog__CardShadow(stack.corner, view, stack.corner.x1 - view.x0 - width - stack.margin, floorf(bottom), width, height, opacity, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ stack.corner.x1 - view.x0 - width - stack.margin, floorf(bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog__FloatingBlur(m));
        UI_SetNextOpacity(opacity);
        R_Color edge = tint;
        edge.a *= 0.7f;
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = edge });
        UI_Block *card = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        b32 hovered = UI->hotKey && (UI->hotKey == key || UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeCopy/%" PRIu64, notice->id)) ||
                                     UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeMute/%" PRIu64, notice->id)) ||
                                     UI->hotKey == UI_KeyFromStr(0, StrFormat(frame, "NoticeClose/%" PRIu64, notice->id)));
        if (hovered && notice->kind != Prog_NoticeKind_Error) notice->since = now;
        UI_Parent(card) {
            UI_Block *head = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(head) {
                Prog__Icon(icon, slot, m->row, tint, 0, m);
                Prog__Label(titles[0], UI_Flex(), m->row, 0, theme->text, 0);
                if (notice->count > 1) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(StrFormat(frame, "\u00D7%u", notice->count), UI_TextContent(), m->row, floorf(4.0f * m->scale + 0.5f), theme->textDim, 0);
                }
                if (!narrow) Prog__NoticeButtons(state, notice, m);
                UI_Interaction close = Prog__CloseButton(StrFormat(frame, "NoticeClose/%" PRIu64, notice->id), m);
                if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeClose, notice->id, 0, close.clickOrder);
            }
            for (u32 t = 1; t < titleCount; ++t) {
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(m->line), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__Spacer(UI_Pixels(slot), UI_Pixels(m->line));
                    Prog__Label(titles[t], UI_Flex(), m->line, 0, theme->text, 0);
                }
            }
            for (u32 l = 0; l < lineCount; ++l) {
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__Spacer(UI_Pixels(slot), UI_Pixels(lineHeight));
                    UI_SetNextFont(m->detail);
                    Prog__Label(lines[l], UI_Flex(), lineHeight, 0, theme->textDim, 0);
                }
            }
            // Its own button, at the right under the message, and a narrow card's others after it.
            if (notice->action || narrow) {
                UI_SetNextChildrenAlignment((UI_Vec2){ 1, 1 });
                UI_Block *actions = Prog__Box(UI_Flex(), UI_Pixels(actionHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(actions) {
                    Prog__Spacer(UI_Flex(), UI_Pixels(actionHeight));
                    if (notice->action) {
                        String label = StrMake((const char *)notice->actionLabel, notice->actionLength);
                        UI_Interaction act = Prog__TextButton(StrFormat(frame, "NoticeAction/%" PRIu64, notice->id), label, NULL, UI_TextContent(), Prog__ToolbarButtonHeight(m), m->inset,
                                                              theme->contentSelection, theme->contentSelection, theme->iconDisabled, true, m);
                        UI->parent->last->props.colors.background = theme->selection;
                        UI->parent->last->flags |= UI_Flag_DrawBackground;
                        if (act.clicked) Prog_QueueCommand(state, (Prog_CommandKind)notice->action, notice->id, 0, act.clickOrder);
                    }
                    if (narrow) Prog__NoticeButtons(state, notice, m);
                }
            }
        }
        if (left != UINT64_MAX) UI_KeepAnimating();
    }
}

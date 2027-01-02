// The notices as cards, and the list of the muted ones.

// The dropdown of the muted kinds of notice under their option: each by its name with a button that shows it again, then one that shows
// them all again.
function void Prog_MutedDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->muted.open) return;
    Arena *frame = &state->frameArena;
    UI_Block *button = UI_Find(UI_KeyFromStr(0, S("OptionMuted")));
    u64 count = state->muted.kinds.header.count;
    if (!button || button->rect.x1 <= button->rect.x0 || !count) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    // Taller than the choices' rows, so that an x's hover keeps clear of the line under it.
    f32 s = m->scale, row = floorf(30.4f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f), line = MaxF32(1, floorf(0.8f * s + 0.5f));
    f32 slot = floorf(24.8f * s + 0.5f), lead = floorf(14.4f * s + 0.5f) - inset, radius = floorf(6.4f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("MutedReveal")));
    row = floorf(row * look.scale + 0.5f);
    f32 width = floorf(240.0f * s + 0.5f);
    for (u64 i = 0; i < count; ++i) width = MaxF32(width, 2 * inset + lead + R_TextWidth(m->font, Prog_NoticeKindName(frame, state->muted.kinds.v[i])) + slot + inset);
    f32 height = 2 * pad + (f32)(count + 1) * row + line;
    f32 x = MinF32(button->rect.x0 - view.x0, view.x1 - view.x0 - width), y = button->rect.y1 - view.y0 + floorf(0.8f * s + 0.5f);
    if (y + height > view.y1 - view.y0) y = MaxF32(0, button->rect.y0 - view.y0 - floorf(0.8f * s + 0.5f) - height);
    // A press anywhere else closes it.
    Prog_CloseOutside(state, S("MutedCatcher"), Prog_CommandKind_MutedNoticesOpen, 0);
    Prog_Popup popup = { .x = x, .y = y, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .edge = line, .padding = { inset, pad, inset, pad }, .fill = theme->menu };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Muted")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        for (u64 i = 0; i <= count; ++i) {
            // A line before the last row, which shows them all again.
            if (i == count) Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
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
                Prog_Spacer(UI_Pixels(lead), UI_Pixels(row));
                Prog_Label(i == count ? Tr("Restore all") : Prog_NoticeKindName(frame, state->muted.kinds.v[i]), UI_Flex(), row, 0, ink, 0);
                if (i < count) {
                    UI_Interaction unmute = Prog_CloseButton(StrFormat(frame, "Muted/%" PRIu64 "/Unmute", i), m);
                    if (unmute.clicked) Prog_QueueCommand(state, Prog_CommandKind_NoticeUnmute, i, 0, unmute.clickOrder);
                    Prog_PopupTooltip(state, Tr("Remove from the muted ones, which shows it again."));
                }
            }
        }
    }
}

// Where the notices go over the panels of `area`: at its foot, in the middle or at its right, over the status bar, and over the list alone where the
// inspector beside it leaves them room.
function Prog_ToastsPlace Prog_NoticesPlace(Prog_State *state, R_Rect area, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect, inspector = state->panels[0].inspectorRect;
    f32 margin = floorf(16.0f * m->scale + 0.5f), width = floorf(400.0f * m->scale + 0.5f);
    b32 alone = state->panelCount == 1 && !state->settings.open && inspector.x1 > inspector.x0 && inspector.x0 - area.x0 >= width + 2 * margin;
    // Only what shows is moved there, as a spring draws frames until it rests.
    b32 shown = state->notices.count || state->notices.goingCount;
    f32 beside = alone ? area.x1 - inspector.x0 : 0;
    area.x1 -= shown ? Prog_SpringTo(UI_KeyFromStr(0, S("NoticesBeside")), beside, beside, Prog_Spring_ToastMove) : beside;
    width = MaxF32(0, MinF32(width, area.x1 - area.x0 - 2 * margin));
    Prog_ToastsPlace result = { .width = width, .top = Prog_TitleStripHeight(m) + floorf(8.0f * m->scale + 0.5f), .bottom = view.y1 - view.y0 - margin };
    result.x = floorf((state->options.noticePlace == Prog_NoticePlace_Right ? area.x1 - margin - width : (area.x0 + area.x1 - width) * 0.5f) - view.x0);
    const R_Rect *panel = &state->panel.rect;
    f32 raised = 0;
    if (!state->settings.open && Prog_StatusBarShown(state) && panel->y1 >= view.y1 - 1 && panel->x0 - view.x0 < result.x + width && panel->x1 - view.x0 > result.x) raised = m->pill;
    result.bottom -= shown ? Prog_SpringTo(UI_KeyFromStr(0, S("NoticesRaised")), raised, raised, Prog_Spring_ToastMove) : raised;
    return result;
}

// The notices, `place` being theirs and `cards` the top of the cards under them, which they stand over. They wait while the pointer is on them,
// and nothing is drawn anew for them until the next one's time is up.
function void Prog_Notices(Prog_State *state, Prog_ToastsPlace place, f32 cards, const Prog_Metrics *m)
{
    const Prog_NoticesState *notices = &state->notices;
    u32 count = 0;
    Prog_Toast toasts[2 * Prog_MaxNotices] = {0};
    const Prog_Theme *theme = Prog_CurrentTheme();
    for (u32 live = 0, going = 0; live < notices->count || going < notices->goingCount;) {
        // Those on their way out keep their places among the rest.
        b32 goes = going < notices->goingCount && (live == notices->count || notices->going[going].order < notices->v[live].order);
        const Prog_Notice *notice = goes ? &notices->going[going++] : &notices->v[live++];
        Prog_Toast *toast = &toasts[count++];
        *toast = (Prog_Toast){
            .id = notice->id, .count = notice->count, .going = (b8)goes,
            .title = StrMake((const char *)notice->title, notice->titleLength), .message = StrMake((const char *)notice->message, notice->messageLength),
            .action = StrMake((const char *)notice->actionLabel, notice->actionLength),
            // An error is muted only by hand, in MutedNotices.conf.
            .mutes = notice->kind != Prog_NoticeKind_Error && notice->keyLength,
        };
        switch (notice->kind) {
            case Prog_NoticeKind_Done: toast->icon = Icon_CircleCheck, toast->tint = Prog_GitInk(Prog_GitMark_Added); break;
            case Prog_NoticeKind_Warning: toast->icon = Icon_TriangleAlert, toast->tint = Prog_GitInk(Prog_GitMark_Modified); break;
            case Prog_NoticeKind_Error: toast->icon = Icon_CircleX, toast->tint = theme->danger; break;
            default: toast->icon = Icon_Info, toast->tint = theme->accent; break;
        }
    }
    if (!count) {
        Prog_NoticesPointed(state, false);
        return;
    }
    f32 over = MaxF32(0, place.bottom - (cards - floorf(8.0f * m->scale + 0.5f)));
    place.bottom = floorf(place.bottom - Prog_SpringTo(UI_KeyFromStr(0, S("NoticesOver")), over, over, Prog_Spring_ToastMove));
    Prog_ToastsShown shown = Prog_Toasts(&state->frameArena, toasts, count, place, Prog_NoticesMayOpen(state), m);
    Prog_NoticesPointed(state, shown.open);
    local_persist const u16 commands[Prog_ToastPart_Count] = { [Prog_ToastPart_Close] = Prog_CommandKind_NoticeClose, [Prog_ToastPart_Copy] = Prog_CommandKind_NoticeCopy, [Prog_ToastPart_Mute] = Prog_CommandKind_NoticeMute };
    u16 command = commands[shown.pressed];
    for (u32 i = 0; i < notices->count && shown.pressed == Prog_ToastPart_Action; ++i) if (notices->v[i].id == shown.id) command = notices->v[i].action;
    if (command) Prog_QueueCommand(state, (Prog_CommandKind)command, shown.id, 0, shown.order);
    if (shown.hot == Prog_ToastPart_Mute) Prog_DescribeTooltipOf(state, shown.button, Prog_CommandKind_None, Tr("Don't show this again."));
    if (shown.hot == Prog_ToastPart_Copy) Prog_DescribeTooltipOf(state, shown.button, Prog_CommandKind_None, Tr("Copy the message."));
    if (notices->goingCount) UI_KeepAnimating();
    u64 left = UINT64_MAX;
    for (u32 i = 0; i < notices->count; ++i) left = Min(left, Prog_NoticeLeft(&notices->v[i]));
    if (left != UINT64_MAX && !notices->pointed && !notices->away) UI_WakeAt(PlatformNowMicroseconds() + left);
}

// A question over the window, with a button for each answer.

// A question over a dimmed window that takes every click: `icon` in a tinted circle beside its title, lines of detail and a `note` in `tint`, then `refusal`, or Cancel when empty, and
// `answer`, both in `tint`, as the danger color for what cannot be undone, with `other` between them where there is a third. It grows and fades in as the menus do, over a shadow.
function Prog__Answer Prog__Question(String identity, String icon, String title, const String *details, u32 detailCount, String note, String refusal, String other, String answer, R_Color tint,
                                      const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, identity), revealKey = UI_KeyFromStr(panelKey, S("Reveal"));
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(revealKey, S("Fade"))), grow = Prog__PopupGrow(revealKey);
    Prog__Answer result = {0};
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    // Over a see-through window the dimming would make it a dark, nearly opaque sheet, so there it only takes the clicks, as the palette does.
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, (theme->background.a < 1 ? 0 : 0.35f) * opacity } });
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(panelKey, S("Catcher")),
                                                                        UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) result = (Prog__Answer){ .answered = true, .order = outside.pressOrder };
    f32 badge = floorf(m->row * 1.5f), textWidth = R_TextWidth(m->font, title);
    for (u32 i = 0; i < detailCount; ++i) textWidth = MaxF32(textWidth, R_TextWidth(m->font, details[i]));
    textWidth = MaxF32(textWidth, R_TextWidth(m->font, note));
    if (!refusal.length) refusal = Tr("Cancel");
    u32 lines = 1 + detailCount + (note.length ? 1 : 0);
    f32 least = m->line * 22;
    if (other.length) least = MaxF32(least, R_TextWidth(m->font, refusal) + R_TextWidth(m->font, other) + R_TextWidth(m->font, answer) + 11 * m->inset + 2 * m->gap);
    f32 width = floorf(MinF32(MaxF32(badge + textWidth + 3 * m->inset, least), view.x1 - view.x0 - 2 * m->inset));
    f32 header = MaxF32(badge, m->row * (f32)lines), height = floorf(header + m->bar + m->inset * 3);
    f32 shownWidth = floorf(width * grow), shownHeight = floorf(height * grow);
    UI_Vec2 at = { floorf((view.x1 - view.x0 - shownWidth) * 0.5f), floorf((view.y1 - view.y0 - shownHeight) * 0.4f) };
    f32 radius = m->radius * 2;
    Prog__DropShadow(at.x, at.y, shownWidth, shownHeight, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ at.x - floorf((width - shownWidth) * 0.5f), at.y - floorf((height - shownHeight) * 0.5f) });
    UI_SetNextScale(grow);
    UI_SetNextOpacity(opacity);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
    // Every button's press on it stays in it, rather than reaching the catcher under it and leaving the question.
    UI_Block *panel = UI_AddBlockFromKey(panelKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_MouseClickable);
    UI_Parent(panel) {
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(header));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
        UI_Block *top = UI_AddBlock(0);
        UI_Parent(top) {
            UI_SetNextPrefWidth(UI_Pixels(badge));
            UI_SetNextPrefHeight(UI_Pixels(badge));
            UI_SetNextCornerRadius(badge * 0.5f);
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->icons);
            UI_SetNextText(icon);
            UI_SetNextColors((UI_Colors){ .background = Prog__Fade(tint, 0.15f), .text = tint });
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
            Prog__Spacer(UI_Pixels(m->inset), UI_Pixels(badge));
            UI_Block *text = Prog__Box(UI_Flex(), UI_Flex(), UI_Layout_Vertical, (R_Color){0}, 0);
            UI_Parent(text) {
                Prog__Label(title, UI_Flex(), m->row, 0, theme->text, 0);
                for (u32 i = 0; i < detailCount; ++i) Prog__Label(details[i], UI_Flex(), m->row, 0, theme->textDim, 0);
                if (note.length) Prog__Label(note, UI_Flex(), m->row, 0, tint, 0);
            }
        }
        Prog__Spacer(UI_Flex(), UI_Flex());
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(buttons) {
            Prog__Spacer(UI_Flex(), UI_Pixels(m->bar));
            UI_Interaction cancel = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Cancel")), refusal, theme->text, Prog__Fade(theme->text, 0.08f), m);
            Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(m->bar));
            UI_Interaction between = {0};
            if (other.length) {
                between = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Other")), other, theme->text, Prog__Fade(theme->text, 0.08f), m);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(m->bar));
            }
            UI_Interaction confirm = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Confirm")), answer, tint, Prog__Fade(tint, 0.16f), m);
            // The first of a frame's answers counts, as a later one finds the question gone.
            if (cancel.clicked && (!result.answered || cancel.clickOrder < result.order)) result = (Prog__Answer){ .answered = true, .order = cancel.clickOrder };
            if (between.clicked && (!result.answered || between.clickOrder < result.order)) result = (Prog__Answer){ .answered = true, .other = true, .order = between.clickOrder };
            if (confirm.clicked && (!result.answered || confirm.clickOrder < result.order)) result = (Prog__Answer){ .answered = true, .confirmed = true, .order = confirm.clickOrder };
        }
    }
    return result;
}

// A question over the window, with a button for each answer.

// Darkens the window behind a dialog, `opacity` of the way, and takes the presses outside it. Over a see-through window the dimming would make it
// a dark, nearly opaque sheet, so there it only takes the presses, as the palette does.
function UI_Interaction Prog_DialogBackdrop(UI_Key key, f32 opacity)
{
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, (Prog_CurrentTheme()->background.a < 1 ? 0 : 0.35f) * opacity } });
    return Prog_Backdrop(key, UI_Flag_DrawBackground);
}

// A dialog's box in the middle of the window's width over its shadow, drawn larger from its center as it opens; `top` is where its edge is as it
// is drawn then. Every button's press on it stays in it, rather than reaching what is behind it and closing the dialog.
function UI_Block *Prog_DialogBox(UI_Key key, f32 width, f32 height, f32 top, Prog_PopupLook look, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 shownWidth = floorf(width * look.scale), shownHeight = floorf(height * look.scale), radius = m->radius * 2;
    f32 x = floorf((UI->root->rect.x1 - UI->root->rect.x0 - shownWidth) * 0.5f);
    Prog_DropShadow(x, top, shownWidth, shownHeight, radius, look.opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x - floorf((width - shownWidth) * 0.5f), top - floorf((height - shownHeight) * 0.5f) });
    UI_SetNextScale(look.scale);
    UI_SetNextOpacity(look.opacity);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
    return UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_MouseClickable);
}

// A question over a dimmed window that takes every click: `icon` in a tinted circle beside its title, lines of detail and a `note` in `tint`, then `refusal`, or Cancel when empty, and
// `answer`, both in `tint`, as the danger color for what cannot be undone, with `other` between them where there is a third. It grows and fades in as the menus do, over a shadow.
function Prog_Answer Prog_Question(String identity, String icon, String title, const String *details, u32 detailCount, String note, String refusal, String other, String answer, R_Color tint,
                                      const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, identity);
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(panelKey, S("Reveal")));
    Prog_Answer result = {0};
    UI_Interaction outside = Prog_DialogBackdrop(UI_KeyFromStr(panelKey, S("Catcher")), look.opacity);
    if (outside.pressed) result = (Prog_Answer){ .answered = true, .order = outside.pressOrder };
    f32 badge = floorf(m->row * 1.5f), textWidth = R_TextWidth(m->font, title);
    for (u32 i = 0; i < detailCount; ++i) textWidth = MaxF32(textWidth, R_TextWidth(m->font, details[i]));
    textWidth = MaxF32(textWidth, R_TextWidth(m->font, note));
    if (!refusal.length) refusal = Tr("Cancel");
    u32 lines = 1 + detailCount + (note.length ? 1 : 0);
    f32 least = m->line * 22;
    if (other.length) least = MaxF32(least, R_TextWidth(m->font, refusal) + R_TextWidth(m->font, other) + R_TextWidth(m->font, answer) + 11 * m->inset + 2 * m->gap);
    f32 width = floorf(MinF32(MaxF32(badge + textWidth + 3 * m->inset, least), view.x1 - view.x0 - 2 * m->inset));
    f32 header = MaxF32(badge, m->row * (f32)lines), height = floorf(header + m->bar + m->inset * 3);
    UI_Block *panel = Prog_DialogBox(panelKey, width, height, floorf((view.y1 - view.y0 - floorf(height * look.scale)) * 0.4f), look, m);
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
            UI_SetNextColors((UI_Colors){ .background = Prog_Fade(tint, 0.15f), .text = tint });
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
            Prog_Spacer(UI_Pixels(m->inset), UI_Pixels(badge));
            UI_Block *text = Prog_Box(UI_Flex(), UI_Flex(), UI_Layout_Vertical, (R_Color){0}, 0);
            UI_Parent(text) {
                Prog_Label(title, UI_Flex(), m->row, 0, theme->text, 0);
                for (u32 i = 0; i < detailCount; ++i) Prog_Label(details[i], UI_Flex(), m->row, 0, theme->textDim, 0);
                if (note.length) Prog_Label(note, UI_Flex(), m->row, 0, tint, 0);
            }
        }
        Prog_Spacer(UI_Flex(), UI_Flex());
        UI_Block *buttons = Prog_Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(buttons) {
            Prog_Spacer(UI_Flex(), UI_Pixels(m->bar));
            UI_Interaction cancel = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Cancel")), refusal, theme->text, Prog_Fade(theme->text, 0.08f), m);
            Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(m->bar));
            UI_Interaction between = {0};
            if (other.length) {
                between = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Other")), other, theme->text, Prog_Fade(theme->text, 0.08f), m);
                Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(m->bar));
            }
            UI_Interaction confirm = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Confirm")), answer, tint, Prog_Fade(tint, 0.16f), m);
            // The first of a frame's answers counts, as a later one finds the question gone.
            if (cancel.clicked && (!result.answered || cancel.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .order = cancel.clickOrder };
            if (between.clicked && (!result.answered || between.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .other = true, .order = between.clickOrder };
            if (confirm.clicked && (!result.answered || confirm.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .confirmed = true, .order = confirm.clickOrder };
        }
    }
    return result;
}

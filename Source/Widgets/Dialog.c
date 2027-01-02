// A question over the window, with a button for each answer, and one that is answered by typing.

// The room between a dialog's edge and what it holds.
function f32 Prog_DialogPad(const Prog_Metrics *m) { return floorf(20.0f * m->scale + 0.5f); }

// Darkens the window behind a dialog, `opacity` of the way, and takes the presses outside it: less over a see-through window, which it would
// make a dark, nearly opaque sheet.
function UI_Interaction Prog_DialogBackdrop(UI_Key key, f32 opacity)
{
    f32 dark = Prog_CurrentTheme()->background.a < 1 ? 0.2f : Prog_DarkTheme() ? 0.5f : 0.3f;
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, dark } });
    UI_SetNextOpacity(opacity);
    UI_SetNextLeave((UI_Leave){ .seconds = Prog_Leave_Popup });
    return Prog_Backdrop(key, UI_Flag_DrawBackground);
}

// A dialog's box in the middle of the window's width, `top` from its edge, over its shadow, as `look` has it while it comes. It shows little of
// what is under it, which the backdrop has darkened and which would gray a light theme's box. Every button's
// press on it stays in it, rather than reaching what is behind it and closing the dialog.
function UI_Block *Prog_DialogBox(UI_Key key, f32 width, f32 height, f32 top, Prog_PopupLook look, const Prog_Metrics *m)
{
    f32 x = floorf((UI->root->rect.x1 - UI->root->rect.x0 - width) * 0.5f), pad = Prog_DialogPad(m);
    Prog_Popup popup = {
        .x = x, .y = top, .width = width, .height = height, .radius = m->surface, .opacity = look.opacity, .scale = look.scale, .lift = look.lift, .edge = m->stroke,
        .fill = Prog_ReadableFill(), .padding = { pad, pad, pad, pad },
    };
    return Prog_PopupBox(key, &popup, UI_Flag_MouseClickable, m);
}

// The row at a dialog's foot, its buttons at the right, which are put in it after this.
function UI_Block *Prog_DialogFoot(const Prog_Metrics *m)
{
    Prog_Spacer(UI_Flex(), UI_Flex());
    return Prog_Box(UI_Flex(), UI_Pixels(Prog_DialogButtonHeight(m)), UI_Layout_Horizontal, (R_Color){0}, 0);
}

function f32 Prog_DialogButtonGap(const Prog_Metrics *m) { return floorf(8.0f * m->scale + 0.5f); }

// A question over a dimmed window that takes every click: `icon` in a circle beside its title, lines of detail and a `note`, then `refusal`, or
// Cancel when empty, and `answer`, filled as `kind` says, in the danger color for what cannot be undone, as the icon and the note are then too,
// with `other` between them where there is a third.
function Prog_Answer Prog_Question(String identity, String icon, String title, const String *details, u32 detailCount, String note, String refusal, String other, String answer,
                                   Prog_ButtonKind kind, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, identity);
    Prog_PopupLook look = Prog_DialogOpening(UI_KeyFromStr(panelKey, S("Reveal")), m);
    Prog_Answer result = {0};
    UI_Interaction outside = Prog_DialogBackdrop(UI_KeyFromStr(panelKey, S("Catcher")), look.opacity);
    if (outside.pressed) result = (Prog_Answer){ .answered = true, .order = outside.pressOrder };
    R_Color tint = kind == Prog_ButtonKind_Danger ? theme->danger : theme->text;
    f32 s = m->scale, pad = Prog_DialogPad(m), gap = floorf(14.0f * s + 0.5f), badge = floorf(36.0f * s + 0.5f), pitch = floorf(m->line * 1.45f + 0.5f);
    f32 apart = Prog_DialogButtonGap(m), textWidth = R_TextWidth(m->font, title);
    for (u32 i = 0; i < detailCount; ++i) textWidth = MaxF32(textWidth, R_TextWidth(m->font, details[i]));
    textWidth = MaxF32(textWidth, R_TextWidth(m->font, note));
    if (!refusal.length) refusal = Tr("Cancel");
    u32 lines = 1 + detailCount + (note.length ? 1 : 0);
    f32 least = Prog_DialogButtonWidth(refusal, m) + apart + Prog_DialogButtonWidth(answer, m) + (other.length ? Prog_DialogButtonWidth(other, m) + apart : 0) + 2 * pad;
    f32 width = floorf(MinF32(MaxF32(MaxF32(badge + gap + ceilf(textWidth) + 2 * pad, least), 380.0f * s), view.x1 - view.x0 - 2 * m->inset));
    f32 header = MaxF32(badge, pitch * (f32)lines), height = floorf(pad + header + floorf(20.0f * s + 0.5f) + Prog_DialogButtonHeight(m) + pad);
    UI_Block *panel = Prog_DialogBox(panelKey, width, height, floorf((view.y1 - view.y0 - height) * 0.4f), look, m);
    UI_Parent(panel) {
        UI_Block *top = Prog_Box(UI_Flex(), UI_Pixels(header), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(top) {
            UI_SetNextPrefWidth(UI_Pixels(badge));
            UI_SetNextPrefHeight(UI_Pixels(badge));
            UI_SetNextCornerRadius(badge * 0.5f);
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->icons);
            UI_SetNextText(icon);
            UI_SetNextColors((UI_Colors){ .background = Prog_Fade(tint, kind == Prog_ButtonKind_Danger ? 0.15f : 0.08f), .text = tint });
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(badge));
            // Level with the circle where it is shorter than it.
            UI_SetNextChildrenPadding((UI_Padding){ 0, floorf(MaxF32(0, badge - pitch * (f32)lines) * 0.5f), 0, 0 });
            UI_Block *text = Prog_Box(UI_Flex(), UI_Flex(), UI_Layout_Vertical, (R_Color){0}, 0);
            UI_Parent(text) {
                Prog_Label(title, UI_Flex(), pitch, 0, theme->text, 0);
                for (u32 i = 0; i < detailCount; ++i) Prog_Label(details[i], UI_Flex(), pitch, 0, theme->textDim, 0);
                if (note.length) Prog_Label(note, UI_Flex(), pitch, 0, tint, 0);
            }
        }
        UI_Parent(Prog_DialogFoot(m)) {
            Prog_Spacer(UI_Flex(), UI_Flex());
            UI_Interaction cancel = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Cancel")), refusal, Prog_ButtonKind_Outline, true, m);
            Prog_Spacer(UI_Pixels(apart), UI_Flex());
            UI_Interaction between = {0};
            if (other.length) {
                between = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Other")), other, Prog_ButtonKind_Outline, true, m);
                Prog_Spacer(UI_Pixels(apart), UI_Flex());
            }
            UI_Interaction confirm = Prog_DialogButton(UI_KeyFromStr(panelKey, S("Confirm")), answer, kind, true, m);
            // The first of a frame's answers counts, as a later one finds the question gone.
            if (cancel.clicked && (!result.answered || cancel.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .order = cancel.clickOrder };
            if (between.clicked && (!result.answered || between.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .other = true, .order = between.clickOrder };
            if (confirm.clicked && (!result.answered || confirm.clickOrder < result.order)) result = (Prog_Answer){ .answered = true, .confirmed = true, .order = confirm.clickOrder };
        }
    }
    return result;
}

// A question answered by typing: `title` over a field with the text of `edit`, or `hint` while it is empty, what is `wrong` with it, and `count`
// buttons, the first of which refuses, as a press outside the box does. `caret` is off while the answer is being tried.
function Prog_Choice Prog_AskText(String identity, String title, const Prog_TextEdit *edit, String hint, String wrong, b32 caret, const Prog_DialogChoice *choices, u32 count,
                                  const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, identity);
    Prog_PopupLook look = Prog_DialogOpening(UI_KeyFromStr(panelKey, S("Reveal")), m);
    UI_Interaction outside = Prog_DialogBackdrop(UI_KeyFromStr(panelKey, S("Catcher")), look.opacity);
    Prog_Choice result = { .clicked = outside.pressed, .order = outside.pressOrder };
    f32 s = m->scale, pad = Prog_DialogPad(m), pitch = floorf(m->line * 1.45f + 0.5f), gap = floorf(12.0f * s + 0.5f), field = Prog_FieldHeight(m), apart = Prog_DialogButtonGap(m);
    f32 least = 2 * pad - apart;
    for (u32 i = 0; i < count; ++i) least += Prog_DialogButtonWidth(choices[i].text, m) + apart;
    f32 width = floorf(MinF32(MaxF32(least, 420.0f * s), view.x1 - view.x0 - 2 * m->inset));
    f32 height = pad + pitch + gap + field + (wrong.length ? pitch + floorf(4.0f * s + 0.5f) : 0) + floorf(20.0f * s + 0.5f) + Prog_DialogButtonHeight(m) + pad;
    UI_Block *panel = Prog_DialogBox(panelKey, width, height, floorf((view.y1 - view.y0 - height) * 0.35f), look, m);
    UI_Parent(panel) {
        Prog_Label(Prog_Ellipsize(UI->frameArena, m->font, title, width - 2 * pad), UI_Flex(), pitch, 0, theme->text, 0);
        Prog_Spacer(UI_Flex(), UI_Pixels(gap));
        UI_Parent(Prog_FieldBox(UI_KeyFromStr(panelKey, S("Field")), UI_Flex(), field, true, wrong.length != 0, 0, m)) Prog_FieldText(edit, hint, field, caret, m);
        if (wrong.length) {
            Prog_Spacer(UI_Flex(), UI_Pixels(floorf(4.0f * s + 0.5f)));
            Prog_Label(wrong, UI_Flex(), pitch, 0, theme->danger, 0);
        }
        UI_Parent(Prog_DialogFoot(m)) {
            Prog_Spacer(UI_Flex(), UI_Flex());
            for (u32 i = 0; i < count; ++i) {
                if (i) Prog_Spacer(UI_Pixels(apart), UI_Flex());
                UI_Interaction press = Prog_DialogButton(UI_KeyFromStr(panelKey, StrFormat(UI->frameArena, "Choice/%u", i)), choices[i].text, choices[i].kind, !choices[i].unable, m);
                if (press.clicked && (!result.clicked || press.clickOrder < result.order)) result = (Prog_Choice){ .clicked = true, .index = i, .order = press.clickOrder };
            }
        }
    }
    return result;
}

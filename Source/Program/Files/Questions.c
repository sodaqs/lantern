// The questions before deleting and for an archive's password.

// The password typed in `typed` as it is shown: a dot a character, with its caret and selection where they are in it.
function const Prog_TextEdit *Prog__SecretEdit(Prog_State *state, const Prog_TextEdit *typed)
{
    Prog_TextEdit *shown = &state->passwordShown;
    u32 dots = 0, cursor = 0, anchor = 0;
    for (u32 i = 0; i < typed->length && (dots + 1) * 3 <= sizeof(shown->text); ++i) {
        if ((typed->text[i] & 0xC0) == 0x80) continue;
        cursor += i < typed->cursor ? 1 : 0;
        anchor += i < typed->anchor ? 1 : 0;
        MemCopy(shown->text + dots * 3, "\xE2\x80\xA2", 3);
        ++dots;
    }
    shown->length = dots * 3;
    shown->cursor = Min(cursor, dots) * 3;
    shown->anchor = Min(anchor, dots) * 3;
    shown->version = typed->version;
    shown->typing = typed->typing;
    return shown;
}

// The box asking for an encrypted archive's password: its title, the password typed shown as dots, a line when the last one tried was
// wrong, and Open and Cancel.
function void Prog__PasswordBox(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->passwordArchive.length) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PasswordCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, outside.pressOrder);
    f32 s = m->scale, line = m->separator;
    f32 head = floorf(32.0f * s + 0.5f), field = floorf(36.8f * s + 0.5f), band = floorf(43.2f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    f32 note = state->passwordWrong ? m->row : 0;
    // It opens as the menus do, growing into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("PasswordReveal")));
    head = floorf(head * grow + 0.5f), field = floorf(field * grow + 0.5f), band = floorf(band * grow + 0.5f);
    f32 width = floorf(MinF32(view.x1 - view.x0 - 2 * m->inset, 400.0f * s) * grow), height = head + line + field + note + line + band;
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f), top = 2 * m->bar + floorf(11.2f * s + 0.5f);
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("PasswordReveal")));
    Prog__DropShadow(x, top, width, height, radius, opacity, m);
    const Prog_TextEdit *typed = &state->password, *shown = Prog__SecretEdit(state, typed);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = theme->background.a < 1 ? Prog__ReadableFill() : theme->background });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Password")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_Block *title = Prog__Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, Prog__ReadableFill(), 0);
        UI_Parent(title) Prog__Label(StrFormat(&state->frameArena, TrF("Password for %S"), Prog__FolderName(state->passwordArchive)), UI_Flex(), head, 0, theme->text, 0.5f);
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(8.8f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
        f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
        UI_Parent(box) {
            if (!shown->length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Type the archive's password..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog__EditContents(shown, 0, textTop, !state->passwordTrying, m);
        }
        if (note > 0) {
            UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, 0, 0 });
            UI_Block *wrong = Prog__Box(UI_Flex(), UI_Pixels(note), UI_Layout_Horizontal, theme->inner, 0);
            UI_Parent(wrong) Prog__Label(Tr("That password does not open it."), UI_Flex(), note, 0, theme->danger, 0);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(11.2f * s + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(band), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(buttons) {
            Prog__Spacer(UI_Flex(), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("PasswordOpen"), Tr("Open"), typed->length && !state->passwordTrying, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, 0);
            Prog__Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("PasswordCancel"), Tr("Cancel"), true, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, 0);
        }
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// Asks before a permanent delete, counting the items it deletes and naming the first few.
function void Prog__DeleteConfirmation(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->confirmingDelete) return;
    Arena *frame = &state->frameArena;
    String title = state->confirmEmptyTrash ? StrFormat(frame, TrF("Permanently delete everything in the %S?"), Prog_PathName(state, state->confirmPaths[0]))
                                            : StrFormat(frame, TrN(state->confirmCount, "Permanently delete %u item?", "Permanently delete %u items?"), (u32)state->confirmCount);
    String details[1] = {0};
    u32 detailCount = 0;
    // The names go under the count, one alone too, in the same place and color: as many of the first three as fit whole in the line's room
    // beside what it says of the rest, and the first at least, cut in its middle when even it does not.
    if (!state->confirmEmptyTrash) {
        R_Rect view = UI->root->rect;
        f32 room = MinF32(m->line * 26, view.x1 - view.x0 - 5 * m->inset - floorf(m->row * 1.5f));
        u64 count = state->confirmCount, named = 0;
        String line = {0};
        for (u64 n = 1; n <= Min(count, (u64)3); ++n) {
            StrBuilder names = {0};
            for (u64 i = 0; i < n; ++i) StrBuildF(frame, &names, "%s%S", i ? ", " : "", Prog__FolderName(state->confirmPaths[i]));
            String tail = count > n ? StrFormat(frame, TrF("and %u more"), (u32)(count - n)) : (String){0};
            String candidate = tail.length ? StrFormat(frame, "%S %S", names.buffer, tail) : names.buffer;
            if (n > 1 && R_TextWidth(m->font, candidate) > room) break;
            line = candidate, named = n;
        }
        if (named == 1 && R_TextWidth(m->font, line) > room) {
            String tail = count > 1 ? StrFormat(frame, TrF("and %u more"), (u32)(count - 1)) : (String){0};
            String first = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(state->confirmPaths[0]), room - (tail.length ? R_TextWidth(m->font, StrFormat(frame, " %S", tail)) : 0));
            line = tail.length ? StrFormat(frame, "%S %S", first, tail) : first;
        }
        details[detailCount++] = line;
    }
    Prog__Answer answer = Prog__Question(S("DeletePanel"), Icon_TriangleAlert, title, details, detailCount,
                                         P_IsServerPath(state->confirmPaths[0]) ? Tr("The server has no bin, so this cannot be undone.") : Tr("This cannot be undone."), (String){0}, (String){0},
                                         Tr("Delete"), Prog_CurrentTheme()->danger, m);
    if (answer.answered) Prog_QueueCommand(state, answer.confirmed ? Prog_CommandKind_DeleteConfirm : Prog_CommandKind_DeleteCancel, 0, 0, answer.order);
}

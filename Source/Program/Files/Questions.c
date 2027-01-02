// The questions before deleting and for an archive's password.

// The password typed in `typed` as it is shown: a dot a character, with its caret and selection where they are in it.
function const Prog_TextEdit *Prog_SecretEdit(Prog_State *state, const Prog_TextEdit *typed)
{
    Prog_TextEdit *shown = &state->files.passwordShown;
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
function void Prog_PasswordBox(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->files.passwordArchive.length) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("PasswordCatcher"), Prog_CommandKind_ArchivePasswordButton, 1);
    f32 s = m->scale, line = m->separator;
    f32 head = floorf(32.0f * s + 0.5f), field = floorf(36.8f * s + 0.5f), band = floorf(43.2f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    f32 note = state->files.passwordWrong ? m->row : 0;
    // It opens as the menus do, growing into place.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("PasswordReveal")));
    head = floorf(head * look.scale + 0.5f), field = floorf(field * look.scale + 0.5f), band = floorf(band * look.scale + 0.5f);
    f32 width = floorf(MinF32(view.x1 - view.x0 - 2 * m->inset, 400.0f * s) * look.scale), height = head + line + field + note + line + band;
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f), top = 2 * m->bar + floorf(11.2f * s + 0.5f);
    const Prog_TextEdit *typed = &state->files.password, *shown = Prog_SecretEdit(state, typed);
    Prog_Popup popup = { .x = x, .y = top, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .noBlur = true, .fill = theme->background.a < 1 ? Prog_ReadableFill() : theme->background };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Password")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        UI_Block *title = Prog_Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, Prog_ReadableFill(), 0);
        UI_Parent(title) Prog_Label(StrFormat(&state->frameArena, TrF("Password for %S"), Prog_FolderName(state->files.passwordArchive)), UI_Flex(), head, 0, theme->text, 0.5f);
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(8.8f * s + 0.5f), 0 });
        UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
        f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
        UI_Parent(box) {
            if (!shown->length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Type the archive's password..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog_EditContents(shown, 0, textTop, !state->files.passwordTrying, m);
        }
        if (note > 0) {
            UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, 0, 0 });
            UI_Block *wrong = Prog_Box(UI_Flex(), UI_Pixels(note), UI_Layout_Horizontal, theme->inner, 0);
            UI_Parent(wrong) Prog_Label(Tr("That password does not open it."), UI_Flex(), note, 0, theme->danger, 0);
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(11.2f * s + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog_Box(UI_Flex(), UI_Pixels(band), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(buttons) {
            Prog_Spacer(UI_Flex(), UI_Pixels(band));
            if (Prog_LayoutButton(state, S("PasswordOpen"), Tr("Open"), typed->length && !state->files.passwordTrying, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, 0);
            Prog_Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(band));
            if (Prog_LayoutButton(state, S("PasswordCancel"), Tr("Cancel"), true, m)) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, 0);
        }
    }
    Prog_PopupEdge(&popup, m);
}

// Asks before a permanent delete, counting the items it deletes and naming the first few.
function void Prog_DeleteConfirmation(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->files.confirmingDelete) return;
    Arena *frame = &state->frameArena;
    String title = state->files.confirmEmptyTrash ? StrFormat(frame, TrF("Permanently delete everything in the %S?"), Prog_PathName(state, state->files.confirmPaths[0]))
                                            : StrFormat(frame, TrN(state->files.confirmCount, "Permanently delete %u item?", "Permanently delete %u items?"), (u32)state->files.confirmCount);
    String details[1] = {0};
    u32 detailCount = 0;
    // The names go under the count, one alone too, in the same place and color: as many of the first three as fit whole in the line's room
    // beside what it says of the rest, and the first at least, cut in its middle when even it does not.
    if (!state->files.confirmEmptyTrash) {
        R_Rect view = UI->root->rect;
        f32 room = MinF32(m->line * 26, view.x1 - view.x0 - 5 * m->inset - floorf(m->row * 1.5f));
        u64 count = state->files.confirmCount, named = 0;
        String line = {0};
        for (u64 n = 1; n <= Min(count, (u64)3); ++n) {
            StrBuilder names = {0};
            for (u64 i = 0; i < n; ++i) StrBuildF(frame, &names, "%s%S", i ? ", " : "", Prog_FolderName(state->files.confirmPaths[i]));
            String tail = count > n ? StrFormat(frame, TrF("and %u more"), (u32)(count - n)) : (String){0};
            String candidate = tail.length ? StrFormat(frame, "%S %S", names.buffer, tail) : names.buffer;
            if (n > 1 && R_TextWidth(m->font, candidate) > room) break;
            line = candidate, named = n;
        }
        if (named == 1 && R_TextWidth(m->font, line) > room) {
            String tail = count > 1 ? StrFormat(frame, TrF("and %u more"), (u32)(count - 1)) : (String){0};
            String first = Prog_EllipsizeMiddle(frame, m->font, Prog_FolderName(state->files.confirmPaths[0]), room - (tail.length ? R_TextWidth(m->font, StrFormat(frame, " %S", tail)) : 0));
            line = tail.length ? StrFormat(frame, "%S %S", first, tail) : first;
        }
        details[detailCount++] = line;
    }
    Prog_Answer answer = Prog_Question(S("DeletePanel"), Icon_TriangleAlert, title, details, detailCount,
                                       P_IsServerPath(state->files.confirmPaths[0]) ? Tr("The server has no bin, so this cannot be undone.") : Tr("This cannot be undone."), (String){0}, (String){0},
                                       Tr("Delete"), Prog_CurrentTheme()->danger, m);
    if (answer.answered) Prog_QueueCommand(state, answer.confirmed ? Prog_CommandKind_DeleteConfirm : Prog_CommandKind_DeleteCancel, 0, 0, answer.order);
}

// The archive password box takes typing, Enter trying the password and Escape dismissing the box; what is typed is not copied out.
function b32 Prog_PasswordInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->files.passwordArchive.length || !Prog_IsKeyboard(event)) return false;
    b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
    if (event->kind == PlatformEventKind_Text) Prog_EditInsert(&state->files.password, event->codepoint);
    else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, order);
    else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, order);
    else if (!copies) Prog_EditKey(state, &state->files.password, event);
    return true;
}

// The delete confirmation takes the keyboard: Enter deletes, Escape cancels, and nothing else gets through.
function b32 Prog_DeleteInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->files.confirmingDelete) return false;
    if (event->kind == PlatformEventKind_KeyDown && !event->isRepeat && event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_DeleteConfirm, 0, 0, order);
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_DeleteCancel, 0, 0, order);
    return true;
}

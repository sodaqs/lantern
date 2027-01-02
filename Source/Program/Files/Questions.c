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

// The dialog asking for an encrypted archive's password, the one typed shown as dots, with a line when the last one tried was wrong.
function void Prog_PasswordBox(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->files.passwordArchive.length) return;
    const Prog_TextEdit *typed = &state->files.password;
    String title = StrFormat(&state->frameArena, TrF("Password for %S"), Prog_FolderName(state->files.passwordArchive));
    const Prog_DialogChoice choices[] = { { Tr("Cancel"), Prog_ButtonKind_Outline, false }, { Tr("Open"), Prog_ButtonKind_Primary, !typed->length || state->files.passwordTrying } };
    Prog_Choice choice = Prog_AskText(S("PasswordQuestion"), title, Prog_SecretEdit(state, typed), Tr("Type the archive's password..."),
                                      state->files.passwordWrong ? Tr("That password does not open it.") : (String){0}, !state->files.passwordTrying, choices, CArrayCount(choices), m);
    if (choice.clicked) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, choice.index ? 0 : 1, 0, choice.order);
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
                                       Tr("Delete"), Prog_ButtonKind_Danger, m);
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

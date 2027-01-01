// The box that renames an item in its row.

function void Prog_BeginRename(Prog_State *state, u64 row)
{
    if (state->loading || row >= state->directory.count) return;
    const Prog_Entry *entry = &state->directory.entries[row];
    String name = Prog_EntryLeaf(entry->file.name);
    if (entry->file.name.length >= sizeof(state->renameFrom)) return;
    Prog_CloseMenu(state);
    state->filtering = false;
    // A new box, whose Undo has nothing of the rename before.
    Prog_TextEdit *edit = &state->rename;
    *edit = (Prog_TextEdit){ .version = edit->version + 1 };
    MemCopy(edit->text, name.value, name.length);
    MemCopy(state->renameFrom, entry->file.name.value, entry->file.name.length);
    state->renameFromLength = (u32)entry->file.name.length;
    edit->length = (u32)name.length;
    // Files start with the part before the extension selected, as in Explorer.
    u32 end = edit->length;
    if (entry->file.kind != P_FileKind_Directory) {
        for (u32 i = edit->length; i > 1; --i) {
            if (edit->text[i - 1] == '.') { end = i - 1; break; }
        }
    }
    edit->anchor = 0;
    edit->cursor = end;
    state->renaming = true;
    state->focusedRow = row;
    state->hasFocus = true;
    state->revealFocus = true;
}

function void Prog_EndRename(Prog_State *state, b32 commit)
{
    if (!state->renaming) return;
    state->renaming = false;
    String listed = StrMake((const char *)state->renameFrom, state->renameFromLength);
    String from = Prog_EntryLeaf(listed), prefix = Prog_EntryParent(listed);
    String to = Prog_EditText(&state->rename);
    if (!commit || !to.length || StrIsEqual(from, to) || state->loading) return;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_Rename;
    input->path = prefix.length ? Prog_JoinPath(&job->arena, state->directory.path, prefix) : StrCopy(&job->arena, state->directory.path);
    input->prefix = StrCopy(&job->arena, prefix);
    input->name = StrCopy(&job->arena, from);
    input->newName = StrCopy(&job->arena, to);
    job->input = input;
    P_JobSubmit(job);
}

// Renames the folder at `path`, a sidebar's, to `name` in a job, as the list's rename does.
function void Prog_RenamePath(Prog_State *state, String path, String name)
{
    String from = Prog_FolderName(path);
    if (!name.length || StrIsEqual(from, name)) return;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->panel = Prog_PanelId(state);
    input->kind = Prog_JobKind_Rename;
    input->path = StrCopy(&job->arena, Prog_ParentPath(path));
    input->name = StrCopy(&job->arena, from);
    input->newName = StrCopy(&job->arena, name);
    job->input = input;
    P_JobSubmit(job);
}

// Puts at the rename box's caret the date asked for, or the smallest number from 1 up that makes a name no other item in the folder has.
function void Prog_RenameInsert(Prog_State *state, Prog_CommandKind kind)
{
    if (!state->renaming) return;
    Arena *frame = &state->frameArena;
    String renamed = StrMake((const char *)state->renameFrom, state->renameFromLength);
    const Prog_Entry *entry = NULL;
    for (u64 i = 0; i < state->directory.count && !entry; ++i) {
        if (StrIsEqual(state->directory.entries[i].file.name, renamed)) entry = &state->directory.entries[i];
    }
    String text = {0};
    if (kind == Prog_CommandKind_RenameInsertCurrentDate) text = P_FormatFileDate(frame, P_NowUnix());
    else if (kind == Prog_CommandKind_RenameInsertCreateDate && entry && entry->file.createdTimeUnix) text = P_FormatFileDate(frame, entry->file.createdTimeUnix);
    else if (kind == Prog_CommandKind_RenameInsertModifiedDate && entry) text = P_FormatFileDate(frame, entry->file.modifiedTimeUnix);
    else if (kind == Prog_CommandKind_RenameInsertIncrementalID) {
        Prog_TextEdit *edit = &state->rename;
        u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
        String before = StrMake((const char *)edit->text, from), after = StrMake((const char *)edit->text + to, edit->length - to);
        String prefix = Prog_EntryParent(renamed);
        for (u32 id = 1; !text.length; ++id) {
            String number = StrFormat(frame, "%u", id);
            String candidate = StrFormat(frame, "%S%S%S%S%S", prefix, prefix.length ? S("/") : S(""), before, number, after);
            b32 taken = false;
            for (u64 i = 0; i < state->directory.count && !taken; ++i) {
                String name = state->directory.entries[i].file.name;
                taken = name.length == candidate.length && Prog_PathsEqual(name, candidate) && !StrIsEqual(name, renamed);
            }
            if (!taken) text = number;
        }
    }
    if (text.length) Prog_EditReplace(&state->rename, (const u8 *)text.value, (u32)text.length);
}

// The name being edited, with its selection and caret, in place of the name label: in a row's cell at its left, or in an icon view's
// cell, `width` pixels wide, in the middle, its text where the name's was.
function void Prog_RenameBox(Prog_State *state, UI_Size width, b32 icons, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String text = Prog_EditText(&state->rename);
    f32 pad = floorf(m->gap * 0.5f);
    f32 height = m->line + pad, above = floorf((height - m->line) * 0.5f);
    f32 boxWidth = R_TextWidth(m->font, text) + 2 * pad + Prog_CaretWidth(m);
    UI_SetNextPrefWidth(width);
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    if (icons) {
        // As tall as the name's line, with the box running past it above and below; the box is kept inside the cell's width instead.
        boxWidth = MinF32(boxWidth, width.value - 2 * (m->gap - pad));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextChildrenPadding((UI_Padding){ m->gap - pad, -above, m->gap - pad, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0 });
    } else {
        UI_SetNextPrefHeight(UI_Pixels(m->row));
        UI_SetNextChildrenPadding((UI_Padding){ m->gap - pad, 0, m->gap, 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    }
    UI_Block *cell = UI_AddBlockFromKey(UI_KeyFromStr(0, S("RenameCell")), icons ? 0 : UI_Flag_Clip);
    // In a row, the box grows with its text as far as the cell goes, the name column's or, in the list view, the last layout's, and its text
    // scrolls past that.
    if (!icons) {
        f32 cellWidth = width.kind == UI_SizeKind_Pixels ? width.value : cell->rect.x1 - cell->rect.x0;
        if (cellWidth > 0) boxWidth = MaxF32(0, MinF32(boxWidth, cellWidth - (m->gap - pad) - m->gap));
    }
    UI_Parent(cell) {
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->focus });
        UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("RenameBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        state->renameRect = box->rect;
        Prog_EditMouse(state, box, &state->rename, pad, Prog_CommandKind_RenameCaret, m);
        UI_Parent(box) Prog_EditContents(&state->rename, pad, above, true, m);
    }
}

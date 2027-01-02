// The box that renames an item in its row.

function void Prog_BeginRename(Prog_State *state, u64 row)
{
    if (state->panel.loading || row >= state->tab.directory.count) return;
    const Prog_Entry *entry = &state->tab.directory.entries[row];
    String name = Prog_EntryLeaf(entry->file.name);
    if (entry->file.name.length >= sizeof(state->files.renameFrom)) return;
    Prog_CloseMenu(state);
    Prog_TypeInFilter(state, false);
    // A new box, whose Undo has nothing of the rename before.
    Prog_TextEdit *edit = &state->files.rename;
    *edit = (Prog_TextEdit){ .version = edit->version + 1 };
    MemCopy(edit->text, name.value, name.length);
    MemCopy(state->files.renameFrom, entry->file.name.value, entry->file.name.length);
    state->files.renameFromLength = (u32)entry->file.name.length;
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
    state->files.renaming = true;
    Prog_FocusRow(state, row);
}

// Renames `name` to `newName` inside `folder`, which is `prefix` below the folder shown.
typedef struct Prog__RenameInput {
    String folder;
    String prefix;
    String name;
    String newName;
} Prog__RenameInput;

function void Prog__RenameRun(P_Job *job)
{
    const Prog__RenameInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    String problem = Prog_NameProblem(input->newName);
    *error = problem.length ? (P_FileError){ 1, problem } : P_NameError(&job->arena, input->newName);
    if (!error->code) *error = P_RenamePath(&job->arena, input->folder, input->name, input->newName);
}

function b32 Prog__RenameDone(Prog_State *state, P_Job *job)
{
    const Prog__RenameInput *input = job->input;
    const P_FileError *error = job->result;
    if (error && error->code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("rename.failed"), StrFormat(&state->frameArena, TrF("Couldn't rename \"%S\" to \"%S\""), input->name, input->newName), error->message);
    } else {
        String from = Prog_JoinPath(&state->frameArena, input->folder, input->name), to = Prog_JoinPath(&state->frameArena, input->folder, input->newName);
        Prog_PushUndo(state, Prog_UndoKind_Rename, &from, &to, 1);
        Prog_FollowMoved(state, &from, &to, 1);
        Prog__FolderChanged(state, input->folder);
        Prog_LookAtPlaces(state);
        // The folder shown, renamed from the sidebar, goes on showing under its new name.
        if (Prog_IsUnder(state->tab.directory.path, from)) {
            Prog_FollowShown(state, StrFormat(&state->frameArena, "%S%S", to, StrFrom(state->tab.directory.path, from.length)));
        }
        // Reloading now, rather than on the watch, selects the new name without waiting.
        String listed = input->prefix.length ? StrFormat(&state->frameArena, "%S/%S", input->prefix, input->newName) : input->newName;
        String shownFolder = input->prefix.length ? Prog_JoinPath(&state->frameArena, state->tab.directory.path, input->prefix) : state->tab.directory.path;
        // While the next item is being renamed, the selection stays with it.
        if (StrIsEqual(shownFolder, input->folder) && state->files.renaming) Prog_Reload(state);
        else if (StrIsEqual(shownFolder, input->folder) && Prog_SelectNext(state, listed)) {
            Prog_Reload(state);
        }
    }
    return true;
}

global const Prog_JobType Prog_RenameJob = { .name = "Rename", .queue = Prog_Queue_Quick, .run = Prog__RenameRun, .done = Prog__RenameDone };

function void Prog_EndRename(Prog_State *state, b32 commit)
{
    if (!state->files.renaming) return;
    state->files.renaming = false;
    String listed = StrMake((const char *)state->files.renameFrom, state->files.renameFromLength);
    String from = Prog_EntryLeaf(listed), prefix = Prog_EntryParent(listed);
    String to = Prog_EditText(&state->files.rename);
    if (!commit || !to.length || StrIsEqual(from, to) || state->panel.loading) return;
    P_Job *job = Prog_JobCreate(state, &Prog_RenameJob, Prog_PanelId(state));
    Prog__RenameInput *input = job->input = ArenaPushStruct(&job->arena, Prog__RenameInput);
    input->folder = prefix.length ? Prog_JoinPath(&job->arena, state->tab.directory.path, prefix) : StrCopy(&job->arena, state->tab.directory.path);
    input->prefix = StrCopy(&job->arena, prefix);
    input->name = StrCopy(&job->arena, from);
    input->newName = StrCopy(&job->arena, to);
    P_JobSubmit(job);
}

// Ends a rename whose row is gone or left, without giving the item the name typed.
function void Prog_DropRename(Prog_State *state) { state->files.renaming = false; }

// Renames the folder at `path`, a sidebar's, to `name` in a job, as the list's rename does.
function void Prog_RenamePath(Prog_State *state, String path, String name)
{
    String from = Prog_FolderName(path);
    if (!name.length || StrIsEqual(from, name)) return;
    P_Job *job = Prog_JobCreate(state, &Prog_RenameJob, Prog_PanelId(state));
    Prog__RenameInput *input = job->input = ArenaPushStruct(&job->arena, Prog__RenameInput);
    input->folder = StrCopy(&job->arena, Prog_ParentPath(path));
    input->name = StrCopy(&job->arena, from);
    input->newName = StrCopy(&job->arena, name);
    P_JobSubmit(job);
}

// Puts at the rename box's caret the date asked for, or the smallest number from 1 up that makes a name no other item in the folder has.
function void Prog_RenameInsert(Prog_State *state, Prog_CommandKind kind)
{
    if (!state->files.renaming) return;
    Arena *frame = &state->frameArena;
    String renamed = StrMake((const char *)state->files.renameFrom, state->files.renameFromLength);
    const Prog_Entry *entry = NULL;
    for (u64 i = 0; i < state->tab.directory.count && !entry; ++i) {
        if (StrIsEqual(state->tab.directory.entries[i].file.name, renamed)) entry = &state->tab.directory.entries[i];
    }
    String text = {0};
    if (kind == Prog_CommandKind_RenameInsertCurrentDate) text = P_FormatFileDate(frame, P_NowUnix());
    else if (kind == Prog_CommandKind_RenameInsertCreateDate && entry && entry->file.createdTimeUnix) text = P_FormatFileDate(frame, entry->file.createdTimeUnix);
    else if (kind == Prog_CommandKind_RenameInsertModifiedDate && entry) text = P_FormatFileDate(frame, entry->file.modifiedTimeUnix);
    else if (kind == Prog_CommandKind_RenameInsertIncrementalID) {
        Prog_TextEdit *edit = &state->files.rename;
        u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
        String before = StrMake((const char *)edit->text, from), after = StrMake((const char *)edit->text + to, edit->length - to);
        String prefix = Prog_EntryParent(renamed);
        for (u32 id = 1; !text.length; ++id) {
            String number = StrFormat(frame, "%u", id);
            String candidate = StrFormat(frame, "%S%S%S%S%S", prefix, prefix.length ? S("/") : S(""), before, number, after);
            b32 taken = false;
            for (u64 i = 0; i < state->tab.directory.count && !taken; ++i) {
                String name = state->tab.directory.entries[i].file.name;
                taken = name.length == candidate.length && Prog_PathsEqual(name, candidate) && !StrIsEqual(name, renamed);
            }
            if (!taken) text = number;
        }
    }
    if (text.length) Prog_EditReplace(&state->files.rename, (const u8 *)text.value, (u32)text.length);
}

// The name being edited, with its selection and caret, in place of the name label: in a row's cell at its left, or in an icon view's
// cell, `width` pixels wide, in the middle, its text where the name's was.
function void Prog_RenameBox(Prog_State *state, UI_Size width, b32 icons, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String text = Prog_EditText(&state->files.rename);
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
        UI_SetNextCornerRadius(floorf(6.0f * m->scale + 0.5f));
        UI_SetNextColors((UI_Colors){ .background = theme->background.a < 1 ? Prog_ReadableFill() : theme->background, .border = theme->outlineSelection });
        UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("RenameBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        state->files.renameRect = box->rect;
        Prog_EditMouse(state, box, &state->files.rename, pad, Prog_CommandKind_RenameCaret, m);
        UI_Parent(box) Prog_EditContents(&state->files.rename, pad, above, true, m);
    }
}

// The rename box takes the keyboard; a click anywhere else commits it, but going back or forward, by the toolbar, the keys or the
// mouse's side buttons, cancels it and goes.
function b32 Prog_RenameInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->files.renaming) return false;
    b32 historyButton = state->hotToolbarCommand == Prog_CommandKind_Back || state->hotToolbarCommand == Prog_CommandKind_Forward;
    if (event->kind == PlatformEventKind_MouseDown) {
        R_Rect box = state->files.renameRect;
        if (!(event->x >= box.x0 && event->x < box.x1 && event->y >= box.y0 && event->y < box.y1)) {
            Prog_QueueCommand(state, historyButton ? Prog_CommandKind_RenameCancel : Prog_CommandKind_RenameCommit, 0, 0, order);
        }
    } else if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->files.rename, event->codepoint);
    } else if (event->kind == PlatformEventKind_KeyDown) {
        // Of the hotkeys only the rename box's own reach it.
        KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
        const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Rename, Key_None, event->key, held);
        const Prog_Hotkey *browser = own ? NULL : Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
        if (own) {
            Prog_QueueCommand(state, own->command, 0, 0, order);
            state->swallowText = true;
        } else if (browser && (browser->command == Prog_CommandKind_Back || browser->command == Prog_CommandKind_Forward)) {
            Prog_QueueCommand(state, Prog_CommandKind_RenameCancel, 0, 0, order);
            Prog_QueueCommand(state, browser->command, 0, 0, order);
            state->swallowText = true;
        }
        else if (event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_RenameCommit, 0, 0, order);
        else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_RenameCancel, 0, 0, order);
        else Prog_EditKey(state, &state->files.rename, event);
    }
    return true;
}

// Items dragged out of a listing, and dropped on a tab.

// Opens `row`, or the selection or focused row when it is UINT64_MAX, in new tabs behind the shown one: folders themselves and files' containing folders.
function void Prog_OpenInTabs(Prog_State *state, u64 row)
{
    if (state->panel.loading) return;
    Arena *frame = &state->frameArena;
    // Each opens after the previous one, keeping the selection's order.
    u32 at = state->panel.activeTab + 1;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        b32 wanted = row != UINT64_MAX ? i == row : state->tab.selectedCount ? entry->selected : state->tab.hasFocus && i == state->tab.focusedRow;
        if (!wanted) continue;
        String name = entry->file.kind == P_FileKind_Directory ? entry->file.name : Prog_EntryParent(entry->file.name);
        String path = name.length ? Prog_JoinPath(frame, state->tab.directory.path, name) : state->tab.directory.path;
        Prog_OpenTab(state, path, at++, false);
    }
}

// Whether `path` is one of the items Lantern's own drag carries.
function b32 Prog_Dragged(const Prog_State *state, String path)
{
    for (u64 i = 0; state->files.dragging && i < state->files.draggedCount; ++i) {
        if (StrIsEqual(state->files.draggedPaths[i], path)) return true;
    }
    return false;
}

// Starts the system's drag of `names` in `folder`, keeping their paths while it runs.
function void Prog__DragNames(Prog_State *state, String folder, const String *names, u64 count, String archive, String inner)
{
    ArenaClear(&state->files.draggedArena);
    state->files.draggedPaths = ArenaPushArray(&state->files.draggedArena, Max(count, (u64)1), String);
    for (u64 i = 0; i < count; ++i) state->files.draggedPaths[i] = Prog_JoinPath(&state->files.draggedArena, folder, names[i]);
    state->files.draggedCount = count;
    state->files.dragging = true;
    if (archive.length) P_DragArchiveItems(archive, inner, names, count);
    else P_DragFiles(folder, names, count);
    state->files.dragging = false;
    state->files.draggedCount = 0;
}

function void Prog_DragSelection(Prog_State *state)
{
    state->files.dragRequested = false;
    // A bookmark's folder, from the sidebar.
    if (state->dragPlace.length) {
        Scratch scratch = GetScratch();
        String path = StrCopy(scratch.arena, state->dragPlace), name = Prog_FolderName(path);
        state->dragPlace = (String){0};
        Prog__DragNames(state, Prog_ParentPath(path), &name, 1, (String){0}, (String){0});
        UI_CancelActive();
        ReleaseScratch(scratch);
        return;
    }
    if (state->panel.loading || !state->tab.selectedCount) return;
    Scratch scratch = GetScratch();
    String *names = ArenaPushArray(scratch.arena, state->tab.selectedCount, String);
    u64 *rows = ArenaPushArray(scratch.arena, state->tab.selectedCount, u64);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.directory.count && count < state->tab.selectedCount; ++i) {
        if (state->tab.directory.entries[i].selected) rows[count++] = i;
    }
    String folder = Prog_RowsFolder(state, scratch.arena, rows, &count, names), archive = {0}, inner = {0};
    if (!state->tab.directory.archive || !Prog_ArchiveSplit(folder, &archive, &inner)) archive = inner = (String){0};
    Prog__DragNames(state, folder, names, count, archive, inner);
    // The system's drag loop took the button release.
    UI_CancelActive();
    ReleaseScratch(scratch);
}

// The text selected in the inspector's text view, when it has some: with its filter on, only of the lines it shows, in `arena`.
function b32 Prog_InspectorSelection(const Prog_State *state, Arena *arena, String *text)
{
    // The hex view's bytes as hex, sixteen to a line, while they are all kept.
    if (state->preview.shown && state->preview.hex) {
        u64 from = Min(state->preview.anchor, state->preview.caret), to = Min(Max(state->preview.anchor, state->preview.caret), state->preview.hexSize);
        if (from >= to || to - from > Prog_HexCopyBytes || !state->preview.hexPages) return false;
        local_persist const char digits[] = "0123456789ABCDEF";
        char *out = ArenaPushArrayNoZero(arena, (to - from) * 3, char);
        for (u64 at = from; at < to; ++at) {
            const u8 *page = at / Prog_HexPageBytes < state->preview.hexPageCount ? state->preview.hexPages[at / Prog_HexPageBytes] : NULL;
            if (!page) return false;
            u8 byte = page[at % Prog_HexPageBytes];
            char *put = out + (at - from) * 3;
            put[0] = digits[byte >> 4], put[1] = digits[byte & 15], put[2] = (at - from) % 16 == 15 ? '\n' : ' ';
        }
        *text = StrMake(out, (to - from) * 3 - 1);
        return true;
    }
    u64 from = Min(state->preview.anchor, state->preview.caret), to = Min(Max(state->preview.anchor, state->preview.caret), state->preview.text.length);
    if (!state->preview.shown || state->preview.hex || from >= to) return false;
    if (!Prog_EditText(&state->preview.filter).length || !state->preview.kept) {
        *text = StrFromTo(state->preview.text, from, (i64)to);
        return true;
    }
    StrBuilder kept = {0};
    for (u32 i = 0; i < state->preview.keptCount; ++i) {
        u32 line = state->preview.kept[i];
        u64 a = Max(from, (u64)state->preview.lines[line]), b = Min(to, (u64)state->preview.lines[line + 1]);
        if (a < b) StrBuildStr(arena, &kept, StrFromTo(state->preview.text, a, (i64)b));
    }
    *text = kept.buffer;
    return text->length > 0;
}

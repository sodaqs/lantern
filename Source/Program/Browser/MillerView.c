// Miller columns: the shown folder's parents and the folder in focus beside it.

// A column's listing: the slot that asked for it takes it, unless another folder took the slot meanwhile.
function b32 Prog__MillerDone(Prog_State *state, P_Job *job)
{
    for (u32 i = 0; state->panel.millerColumns && i < Prog_MillerSlots; ++i) {
        Prog_MillerColumn *column = &state->panel.millerColumns->v[i];
        if (column->job != job) continue;
        column->job = NULL;
        if (!job->result || P_IsCancelled(&job->cancelToken)) return false;
        ArenaRelease(&column->arena);
        column->arena = job->arena;
        job->arena = (Arena){0};
        const Prog__FilesListed *listed = job->result;
        column->items = listed->items;
        column->count = listed->count;
        column->listed = true;
        column->listedAt = PlatformNowMicroseconds();
        if (!column->watch.native) P_DirectoryWatchStart(&column->watch, column->path, state->wake, state->wakeUser);
        return true;
    }
    return false;
}

global const Prog_JobType Prog_MillerJob = { .name = "MillerList", .queue = Prog_Queue_Quick, .run = Prog__FilesRun, .done = Prog__MillerDone };

// The current panel's Miller column listing `path` this frame. Its listing is asked for when there is none yet, or when it comes back into view
// a while after the last; the items listed before stay until the new ones come. The one shown least recently is taken for a new folder.
function Prog_MillerColumn *Prog_MillerList(Prog_State *state, String path)
{
    u64 now = PlatformNowMicroseconds();
    if (!state->panel.millerColumns) state->panel.millerColumns = ArenaPushStruct(&state->panel.millerArena, Prog_MillerColumns);
    Prog_MillerColumn *column = NULL, *oldest = NULL;
    for (u32 i = 0; i < Prog_MillerSlots && !column; ++i) {
        Prog_MillerColumn *slot = &state->panel.millerColumns->v[i];
        if (slot->path.length && StrIsEqual(slot->path, path) && slot->hidden == state->tab.showHidden) column = slot;
        else if (!oldest || slot->usedFrame < oldest->usedFrame) oldest = slot;
    }
    if (!column) {
        column = oldest;
        if (column->job) P_RequestCancel(&column->job->cancelToken);
        P_DirectoryWatchStop(&column->watch);
        ArenaRelease(&column->arena);
        ArenaClear(&column->pathArena);
        *column = (Prog_MillerColumn){ .pathArena = column->pathArena, .hidden = state->tab.showHidden };
        column->path = StrCopy(&column->pathArena, path);
    }
    b32 back = column->usedFrame + 1 < UI->frameIndex;
    column->usedFrame = UI->frameIndex;
    if (back) column->revealed = false;
    if (!column->job && (!column->listed || column->stale || (back && now - Min(column->listedAt, now) > UINT64_C(2000000)))) {
        column->stale = false;
        P_Job *job = Prog_JobCreate(state, &Prog_MillerJob, Prog_PanelId(state));
        Prog__FilesInput *input = job->input = ArenaPushStruct(&job->arena, Prog__FilesInput);
        input->folder = StrCopy(&job->arena, path);
        input->showHidden = state->tab.showHidden;
        input->showSystem = state->options.showSystem;
        column->job = job;
        P_JobSubmit(job);
    }
    return column;
}

// A press on row `row` of Miller column `slot` goes to that column's folder with the item selected, as a press on it there would; a double
// press opens the item.
function void Prog_MillerSelect(Prog_State *state, u32 slot, u64 row, b32 open)
{
    if (!state->panel.millerColumns || slot >= Prog_MillerSlots || row >= state->panel.millerColumns->v[slot].count || state->files.renaming) return;
    const Prog_MillerColumn *column = &state->panel.millerColumns->v[slot];
    const Prog_Entry *entry = &column->items[row];
    String path = Prog_JoinPath(&state->frameArena, column->path, entry->file.name), name = StrCopy(&state->frameArena, entry->file.name);
    String folder = StrCopy(&state->frameArena, column->path);
    b32 opensAsFolder = entry->file.kind == P_FileKind_Directory || (Prog_IsArchiveName(name) && !P_OpensInApp(path));
    if (open && opensAsFolder) {
        Prog_RequestDirectory(state, path, true, 0);
    } else if (open) {
        Prog_AddRecent(state, path, true, entry->file.hidden);
        Prog_OpenFile(state, path);
    } else if (Prog_SelectNext(state, name)) {
        Prog_RequestDirectory(state, folder, true, 0);
    }
}

// A Miller column: the items of `column`'s folder by name, with `lit`, the one on the way to the panel's folder, marked as selected.
function void Prog__MillerColumnUI(Prog_State *state, Prog_MillerColumn *column, String lit, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    u32 slot = (u32)(column - state->panel.millerColumns->v);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, floorf(4.8f * m->scale + 0.5f), m->inset, 0 });
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "Miller/%S", column->path)), UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_Scrollable);
    if (!column->listed) {
        UI_Parent(list) Prog_Label(Tr("Loading..."), UI_Flex(), m->row, m->gap, theme->textDim, 0);
        return;
    }
    u64 litRow = UINT64_MAX;
    for (u64 i = 0; lit.length && i < column->count && litRow == UINT64_MAX; ++i) if (StrIsEqual(column->items[i].file.name, lit)) litRow = i;
    f32 pitch = m->row, height = MaxF32(0, list->rect.y1 - list->rect.y0);
    // The lit row is brought into sight the first time the column has room to show it.
    if (!column->revealed && height > 0) {
        if (litRow != UINT64_MAX && (f32)(litRow + 1) * pitch > height) list->scrollOffset.y = list->scrollShown.y = MaxF32(0, (f32)litRow * pitch + pitch * 0.5f - height * 0.5f);
        column->revealed = true;
    }
    // Only the rows near the view get blocks.
    UI_LimitScrollEase(list);
    u64 first = (u64)(MaxF32(0, MinF32(list->scrollOffset.y, list->scrollShown.y)) / pitch), end = column->count;
    first = first > 2 ? first - 2 : 0;
    end = Min(end, first + (u64)((height + fabsf(list->scrollOffset.y - list->scrollShown.y)) / pitch) + 6);
    UI_Parent(list) {
        if (first) Prog_Spacer(UI_Flex(), UI_Pixels((f32)first * pitch));
        for (u64 row = Min(first, column->count); row < end; ++row) {
            const Prog_Entry *entry = &column->items[row];
            UI_Key key = UI_KeyFromStr(list->key, entry->file.name);
            b32 hot = UI->hotKey == key, folder = entry->file.kind == P_FileKind_Directory;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(pitch));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *line = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable);
            UI_Interaction press = UI_InteractionFromBlock(line);
            String path = Prog_JoinPath(frame, column->path, entry->file.name);
            // A click goes to its folder with it selected, on the release, as the columns move along then; a drag takes it out as the
            // list's items are, and a right press opens its own menu.
            if (press.clicked && press.button == MouseButton_Left) Prog_QueueCommand(state, Prog_CommandKind_MillerSelect, row, press.pressCount, press.clickOrder)->target = slot;
            if (press.active && press.isDragging && press.button == MouseButton_Left && !state->files.dragging && !state->files.dragRequested) {
                state->drop.from = StrCopy(&state->drop.placeArena, path);
                state->files.dragRequested = true;
            }
            if (press.pressed && press.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_MillerMenu, row, 0, press.pressOrder)->target = slot;
            if (hot) state->browser.hoverMenuPath = path;
            // Under a drag, a folder takes it in, lit, as the list's folders do.
            b32 dropping = folder && P_DropPending() && UI_Contains(line->rect, UI->mouse);
            if (dropping) state->drop.place = StrCopy(&state->drop.placeArena, path);
            UI_Parent(line) {
                Prog__ItemBox(Prog_ItemLookOf(row == litRow || dropping, hot, false), UI_Percent(1), m);
                const Prog_Icon *icon = entry->file.ownIcon ? Prog_FolderIcon(state, path) : Prog_PathIcon(state, path, entry->file.kind);
                f32 size = (f32)state->icons.size;
                if (icon) {
                    UI_SetNextPrefWidth(UI_Pixels(m->iconSlot - m->gap));
                    UI_SetNextPrefHeight(UI_Pixels(pitch));
                    UI_SetNextTextAlignment((UI_Vec2){ 1, 0.5f });
                    UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ size, size }, (R_Color){ 1, 1, 1, entry->file.hidden ? theme->hiddenAmount.r : 1 });
                    UI_AddBlock(UI_Flag_DrawImage);
                } else {
                    Prog_IconBlock(folder ? Icon_FolderFilled : Icon_File, m->iconSlot - m->gap, pitch, theme->icon, 1, m);
                }
                Prog_Label(entry->file.name, UI_Flex(), pitch, m->gap, entry->file.hidden ? theme->textDim : theme->text, 0);
                // A folder goes on into another column.
                if (folder) Prog_IconBlock(Icon_ChevronRight, m->iconSlot - m->gap, pitch, theme->iconDisabled, 0.5f, m);
            }
        }
        if (end < column->count) Prog_Spacer(UI_Flex(), UI_Pixels((f32)(column->count - end) * pitch));
    }
}

// Miller columns: the shown folder's parents left of its list and the focused folder's items right of it, as many as fit at a column's
// width, which they share. The focus on a file leaves the right column empty, as its preview is the inspector's.
function void Prog__MillerView(Prog_State *state, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    u32 fit = (u32)MaxF32(1, floorf(width / floorf(240.0f * m->scale + 0.5f)));
    String parents[Prog_MillerSlots] = {0};
    u32 parentCount = 0;
    for (String at = state->tab.directory.path; fit >= 3 && parentCount < Min(fit - 2, (u32)Prog_MillerSlots - 2);) {
        String up = Prog_UpPath(at);
        if (!up.length || StrIsEqual(up, at) || StrIsEqual(up, Prog_ThisPC)) break;
        parents[parentCount++] = up;
        at = up;
    }
    String next = {0};
    if (fit >= 2 && !state->panel.loading && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count) {
        const Prog_Entry *entry = &state->tab.directory.entries[state->tab.focusedRow];
        if (entry->file.kind == P_FileKind_Directory || Prog_PreviewsArchive(state, entry)) next = Prog_JoinPath(frame, state->tab.directory.path, entry->file.name);
    }
    u32 count = parentCount + 1 + (fit >= 2 ? 1 : 0);
    f32 share = floorf((width - (f32)(count - 1) * m->separator) / (f32)count), own = width - (f32)(count - 1) * (share + m->separator);
    for (u32 i = parentCount; i-- > 0;) {
        String below = i ? parents[i - 1] : state->tab.directory.path;
        Prog__MillerColumnUI(state, Prog_MillerList(state, parents[i]), Prog_FolderName(below), share, m);
        Prog_Box(UI_Pixels(m->separator), UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
    }
    UI_Block *middle = Prog_Box(UI_Pixels(own), UI_Flex(), UI_Layout_Vertical, theme->background, 0);
    UI_Parent(middle) {
        Prog_Columns columns = Prog_ColumnsFor(state, m->scale, own - 2 * m->inset - (state->panel.listScrolls ? Prog_ScrollGutter(m) : 0));
        Prog_List(state, &columns, m);
    }
    if (fit < 2) return;
    Prog_Box(UI_Pixels(m->separator), UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
    if (next.length) Prog__MillerColumnUI(state, Prog_MillerList(state, next), (String){0}, share, m);
    else Prog_Box(UI_Pixels(share), UI_Flex(), UI_Layout_Vertical, theme->background, 0);
}

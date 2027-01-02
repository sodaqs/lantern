// What a row shows of its item: the name, the values in the columns, and their colors.

// The bytes from `start` to `end` of `name`, those a filter matched, flagged in `marks` when not NULL, in the match color.
function void Prog__NameRuns(String name, u64 start, u64 end, const u8 *marks, R_Color color, R_Color matched, const R_Font *font, f32 height, const Prog_Metrics *m)
{
    for (u64 at = start; at < end; start = at) {
        b32 match = marks && marks[at];
        while (at < end && (marks && marks[at]) == match) ++at;
        if (font) UI_SetNextFont(font);
        Prog_Label(StrFromTo(name, start, (i64)at), UI_TextContent(), height, 0, match ? matched : color, 0);
    }
}

// A name whose first `prefix` bytes are the folder it is in, in an expanded listing: the item's own name, then a chevron and that folder, smaller and dimmed.
// It is the row's `height`, without the line under it, so that the name sits where the other columns' text does.
function void Prog__NameLabel(String name, u64 prefix, const u8 *marks, UI_Size width, f32 height, R_Color color, R_Color dim, R_Color matched, const Prog_Metrics *m)
{
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, m->gap, 0 });
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *cell = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(cell) {
        Prog__NameRuns(name, prefix, name.length, marks, color, matched, NULL, height, m);
        if (prefix > 1) {
            Prog_IconBlock(Icon_ChevronRight, floorf(24.0f * m->scale + 0.5f), height, dim, 0.6f, m);
            Prog__NameRuns(name, 0, prefix - 1, marks, dim, matched, m->detail, height, m);
        }
    }
}

// The totals counted so far of the shown folder's subfolder `entry` while it is being measured; `complete` once its tree is all counted.
function b32 Prog__LiveTotals(const Prog_State *state, const Prog_Entry *entry, P_DirectoryTotals *totals)
{
    const Prog__MeasureInput *input = state->panel.measureJob ? state->panel.measureJob->input : NULL;
    if (!input || input->listing != state->panel.listing || entry < state->tab.directory.entries || entry >= state->tab.directory.entries + state->tab.directory.count) return false;
    // The rows measured are in listing order.
    u64 row = (u64)(entry - state->tab.directory.entries), low = 0, high = input->count;
    while (low < high) {
        u64 middle = (low + high) / 2;
        if (input->rows[middle] < row) low = middle + 1;
        else high = middle;
    }
    if (low >= input->count || input->rows[low] != row) return false;
    Prog_TreeTotals *tree = &input->trees[low];
    *totals = (P_DirectoryTotals){ atomic_load(&tree->folders), atomic_load(&tree->files), atomic_load(&tree->bytes), atomic_load(&tree->pending) == 0 };
    return true;
}

// The name an entry shows: a drive's or a binned item's own, and a file's without its extension when the settings ask.
function String Prog_EntryName(const Prog_State *state, const Prog_Entry *entry)
{
    // A drive goes by the sidebar's name for it, which is the latest, and which a drive spinning up a disc keeps from before.
    const P_Place *drive = entry->drive ? Prog_PathDrive(state, entry->file.name) : NULL;
    if (drive && drive->name.length && StrIsEqual(drive->path, entry->file.name)) return drive->name;
    if (entry->label.length) return entry->label;
    String name = entry->file.name;
    if (state->options.hideExtensions && entry->file.kind != P_FileKind_Directory) {
        Index dot = StrIndexChar(name, '.', SSF_SearchBackwards);
        Index slash = StrIndexChar(name, '/', SSF_SearchBackwards);
        u64 start = slash.exists ? slash.value + 1 : 0;
        if (dot.exists && dot.value > start) name = StrFromTo(name, 0, (i64)dot.value);
    }
    return name;
}

function void Prog__EntryValues(Prog_State *state, const Prog_Entry *entry, String *values)
{
    Arena *frame = &state->frameArena;
    if (entry->drive) {
        for (u32 i = 0; i < Prog_ColumnId_Count; ++i) values[i] = (String){0};
        u64 total = entry->file.size, used = total - Min(entry->freeBytes, total);
        values[Prog_ColumnId_Name] = Prog_EntryName(state, entry);
        values[Prog_ColumnId_Type] = Prog_Tr(entry->type);
        values[Prog_ColumnId_FileSystem] = entry->fileSystem;
        if (total) {
            values[Prog_ColumnId_Size] = Prog_FormatSize(frame, total);
            values[Prog_ColumnId_FreeSpace] = Prog_FormatSize(frame, entry->freeBytes);
            values[Prog_ColumnId_PercentFull] = StrFormat(frame, "%.1f%%", (f64)used * 100.0 / (f64)total);
        }
        return;
    }
    String none = S("--");
    String folders = none, files = none, size = {0};
    P_DirectoryTotals live = {0};
    if (entry->file.kind == P_FileKind_Directory) {
        // Counts read short, as "172.5K"; a folder being measured shows what has been counted so far.
        b32 counting = !entry->measured && Prog__LiveTotals(state, entry, &live);
        u64 folderCount = counting ? live.folders : entry->folders, fileCount = counting ? live.files : entry->files, bytes = counting ? live.bytes : entry->bytes;
        if (entry->measured || counting) {
            if (folderCount) folders = Prog_FormatCount(frame, folderCount);
            if (fileCount) files = Prog_FormatCount(frame, fileCount);
            size = fileCount ? Prog_FormatSize(frame, bytes) : none;
        } else if (Prog_Distant(state)) {
            // An archive's folders are not measured, so their totals stay unknown.
            size = none;
        } else {
            folders = files = (String){0};
        }
    } else if (entry->file.metadataValid) {
        size = Prog_FormatSize(frame, entry->file.size);
    }
    // The share of the folder's or the drive's bytes, as a whole percent.
    u64 bytes = entry->file.kind == P_FileKind_Directory ? (entry->measured ? entry->bytes : 0) : entry->file.size;
    String folderUsage = {0}, volumeUsage = {0};
    if (state->browser.listBytes && (entry->file.kind != P_FileKind_Directory || entry->measured)) folderUsage = StrFormat(frame, "%u%%", (u32)((f64)bytes * 100.0 / (f64)state->browser.listBytes + 0.5));
    if (state->browser.volumeBytes && (entry->file.kind != P_FileKind_Directory || entry->measured)) volumeUsage = StrFormat(frame, "%u%%", (u32)((f64)bytes * 100.0 / (f64)state->browser.volumeBytes + 0.5));
    String created = entry->file.metadataValid && entry->file.createdTimeUnix ? P_FormatFileTime(frame, entry->file.createdTimeUnix) : (String){0};
    String accessed = entry->file.metadataValid && entry->file.accessedTimeUnix ? P_FormatFileTime(frame, entry->file.accessedTimeUnix) : (String){0};
    String result[Prog_ColumnId_Count] = { entry->file.name, Prog_Tr(entry->type), Prog_EntryModified(frame, entry), folders, files, size, created, accessed, folderUsage, volumeUsage };
    for (u32 i = 0; i < Prog_ColumnId_Count; ++i) values[i] = result[i];
    values[Prog_ColumnId_Name] = Prog_EntryName(state, entry);
    // A binned item shows where it came from and when it went.
    if (entry->original.length) values[Prog_ColumnId_OriginalLocation] = P_NativePath(frame, entry->original);
    if (entry->deletedTimeUnix) values[Prog_ColumnId_DateDeleted] = P_FormatFileTime(frame, entry->deletedTimeUnix);
    // A repository's branch and changes, with room at its front for the branch icon, for sizing the column to fit.
    const Prog_Repo *repo = state->gitPanel.repos.header.count && entry->file.kind == P_FileKind_Directory ? MapsGetPtrNull(state->gitPanel.repos, entry->file.name) : NULL;
    if (repo) values[Prog_ColumnId_Git] = repo->changes > 0 ? StrFormat(frame, "     %S  ~%d", repo->branch, repo->changes) : StrFormat(frame, "     %S", repo->branch);
}

// The color of a name git marks, as code editors show them: new in green, changed in amber and conflicting in red, darker on a light
// scheme.
function R_Color Prog_GitInk(Prog_GitMark mark)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // By the text, as a see-through window's background is clear whatever the theme.
    b32 light = theme->text.r + theme->text.g + theme->text.b < 1.5f;
    local_persist const u32 dark[Prog_GitMark_Count] = { 0, 0x73C991, 0x81B88B, 0xE2C08D, 0xE4676B };
    local_persist const u32 bright[Prog_GitMark_Count] = { 0, 0x2F8F3A, 0x3C7D45, 0x9A6B00, 0xC03030 };
    return Prog_HexColor((light ? bright : dark)[mark]);
}

function b32 Prog__EntryCut(const Prog_State *state, const Prog_Entry *entry);
function b32 Prog__EntryFaded(const Prog_Entry *entry);

// The color of an item's text: the content colors while it is selected or under the pointer, else its name's by its kind, and the
// secondary one for its other values and a hidden item's name; and the color of the letters a filter matched in it.
function R_Color Prog__ItemInk(const Prog_State *state, const Prog_Entry *entry, b32 hot, b32 name)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    if (entry->selected) return theme->contentSelection;
    if (hot) return theme->contentHover;
    if (!name || Prog__EntryFaded(entry) || Prog__EntryCut(state, entry)) return theme->textDim;
    Prog_GitMark mark = state->gitPanel.status.marks.header.count ? (Prog_GitMark)MapsGet(state->gitPanel.status.marks, u8, entry->file.name) : Prog_GitMark_None;
    if (mark) return Prog_GitInk(mark);
    // A file anyone may run, where the system says, in the scheme's green, its code strings' color, as terminals color them.
    if (entry->file.kind == P_FileKind_File && (entry->file.mode & 0111)) return theme->codeString;
    return entry->file.kind == P_FileKind_Directory ? theme->folder : theme->file;
}

function R_Color Prog__ItemMatch(const Prog_Entry *entry, b32 hot)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    return entry->selected ? theme->matchSelection : hot ? theme->matchHover : theme->textMatch;
}

function Prog_ItemLook Prog_ItemLookOf(b32 selected, b32 hot, b32 focused)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_ItemLook result = { .fill = theme->selection, .border = hot ? theme->selection : theme->focus };
    if (!selected || !(focused || hot)) result.fill.a *= theme->hoverAmount.r;
    if (selected || hot) result.flags |= UI_Flag_DrawBackground;
    if (!selected && (hot || focused)) result.flags |= UI_Flag_DrawBorder;
    return result;
}

// The line under each row of the list.
function f32 Prog__RowLine(const Prog_Metrics *m) { return m->separator; }

// A line-height item's box behind what comes after it in the current block, `width` wide, with the line under it.
function void Prog__ItemBox(Prog_ItemLook look, UI_Size width, const Prog_Metrics *m)
{
    f32 line = Prog__RowLine(m);
    if (look.flags) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(width);
        UI_SetNextPrefHeight(UI_Pixels(m->row - line));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .background = look.fill, .border = look.border });
        UI_AddBlock(UI_Flag_Floating | look.flags);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ 0, m->row - line });
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(line));
    UI_SetNextColors((UI_Colors){ .background = Prog_DropWashed(Prog_CurrentTheme()->separator, look.wash) });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// Whether the item is among the files cut to the clipboard, which are dimmed as hidden ones are until they are pasted.
function b32 Prog__EntryCut(const Prog_State *state, const Prog_Entry *entry)
{
    if (!state->files.cutPaths.header.count) return false;
    Scratch scratch = GetScratch();
    b32 result = MapsGet(state->files.cutPaths, b32, Prog_JoinPath(scratch.arena, state->tab.directory.path, entry->file.name));
    ReleaseScratch(scratch);
    return result;
}

// Hidden and dot-named items are faded whether or not the OS marks them hidden, and so is a link whose target is gone.
function b32 Prog__EntryFaded(const Prog_Entry *entry)
{
    return entry->file.hidden || (entry->file.name.length && entry->file.name.value[0] == '.') || Prog_EntryBrokenLink(entry);
}

// How much room the pencil of a file opened from its server takes after its name; 0 for one that is not.
function f32 Prog__PencilRoom(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    return Prog_OpenedMark(state, entry) ? floorf(24.0f * m->scale + 0.5f) : 0;
}

// That pencil, `at` from the left inside the padding of the name's block, the last one made: dim, and amber while something saved is not on
// the server.
function void Prog__Pencil(Prog_State *state, const Prog_Entry *entry, f32 at, f32 height, const Prog_Metrics *m)
{
    u32 mark = Prog_OpenedMark(state, entry);
    if (!mark) return;
    UI_Parent(UI->parent->last) {
        UI_SetNextFloatingOffset((UI_Vec2){ at, 0 });
        UI_SetNextPrefWidth(UI_Pixels(Prog__PencilRoom(state, entry, m)));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextFont(m->iconsSmall);
        UI_SetNextColors((UI_Colors){ .text = mark == 2 ? Prog_GitInk(Prog_GitMark_Modified) : Prog_CurrentTheme()->textDim });
        UI_SetNextText(Icon_Pencil);
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
    }
}

// The item's system icon drawn at `size` in a `width` x `height` slot, or a glyph while it loads or when it has none.
// Above the list icon size it is the item's thumbnail, with its type's icon at that size while the thumbnail loads, since a stretched list icon would blur.
// Where the lists' icons start in their slot.
function f32 Prog__ListIconInset(const Prog_Metrics *m) { return floorf(7.2f * m->scale + 0.5f); }

// The picture sits `inset` from the slot's left when that is not 0, else as `alignX` places it, as the fallback glyph always does.
function void Prog__ItemIcon(Prog_State *state, const Prog_Entry *entry, f32 size, f32 width, f32 height, f32 alignX, f32 inset, b32 highlighted, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 faded = Prog__EntryFaded(entry) || Prog__EntryCut(state, entry);
    b32 thumbnail = size > (f32)state->icons.size;
    // A drive spinning up a disc shows a spinner until it answers.
    const P_Place *drive = entry->drive ? Prog_PathDrive(state, entry->file.name) : NULL;
    const Prog_Icon *spinner = drive && drive->busy ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
    if (spinner) UI_KeepAnimating();
    const Prog_Icon *icon = spinner ? spinner : !thumbnail ? Prog_FileIcon(state, state->tab.directory.path, entry)
                          : Prog_ShowsThumbnails(state) ? Prog_ThumbnailIcon(state, state->tab.directory.path, entry, (i32)size) : NULL;
    if (thumbnail && !icon) icon = Prog_ThumbnailStandIn(state, state->tab.directory.path, entry, (i32)size);
    if (!thumbnail) Prog_WarmThumbnail(state, state->tab.directory.path, entry);
    if (thumbnail && !icon) {
        Prog_Spacer(UI_Pixels(width), UI_Pixels(height));
    } else if (icon) {
        // A wide picture takes the room its cell has across, as long as it stays no taller than the icon size and its pixels go.
        R_Rect uv = icon->uv;
        UI_Vec2 drawn = { size, size };
        if (thumbnail && !spinner && icon->aspect > 1) {
            f32 room = width - 2 * floorf(8.0f * m->scale + 0.5f);
            drawn.x = floorf(MaxF32(size, MinF32(MinF32(room, size * icon->aspect), (f32)Prog_ThumbnailTier((i32)size))));
            drawn.y = floorf(drawn.x / icon->aspect + 0.5f);
            uv = icon->pictureUv;
        }
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextTextAlignment((UI_Vec2){ inset > 0 ? 0 : alignX, 0.5f });
        if (inset > 0) UI_SetNextChildrenPadding((UI_Padding){ inset, 0, 0, 0 });
        UI_SetNextImage(icon->texture, uv, drawn, spinner ? theme->icon : (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
        UI_AddBlock(UI_Flag_DrawImage);
    } else {
        Prog_IconBlock(entry->file.kind == P_FileKind_Directory ? Icon_FolderFilled : Icon_File, width, height,
                       highlighted ? theme->text : faded ? theme->iconDisabled : theme->icon, alignX, m);
    }
}

// A repository's cell in the Git column, from `x` to `limit`: the branch icon, the branch cut to fit, and the tracked files it has changed
// in the color of a changed file.
function void Prog__RepoTag(Prog_State *state, const Prog_Repo *repo, UI_Block *cell, f32 x, f32 limit, f32 height, R_Color ink, const Prog_Metrics *m)
{
    // After the branch: the tracked files changed, then the commits to push and to pull, each an arrow and a count, as the path bar shows them.
    Arena *frame = &state->frameArena;
    String count = repo->changes > 0 ? StrFormat(frame, "~%d", repo->changes) : (String){0};
    String ahead = repo->ahead > 0 ? StrFormat(frame, "%d", repo->ahead) : (String){0}, behind = repo->behind > 0 ? StrFormat(frame, "%d", repo->behind) : (String){0};
    String texts[7] = { Icon_GitBranch, repo->branch, count, ahead.length ? Icon_ArrowUp : (String){0}, ahead, behind.length ? Icon_ArrowDown : (String){0}, behind };
    const R_Font *fonts[7] = { m->iconsSmall, m->detail, m->detail, m->iconsSmall, m->detail, m->iconsSmall, m->detail };
    R_Color match = Prog_CurrentTheme()->textMatch;
    R_Color inks[7] = { ink, ink, Prog_GitInk(Prog_GitMark_Modified), match, match, match, match };
    f32 snug = floorf(3.2f * m->scale + 0.5f), apart = floorf(6.4f * m->scale + 0.5f);
    f32 befores[7] = { 0, snug, apart, apart, 0, apart, 0 }, widths[7], others = 0;
    for (u32 i = 0; i < 7; ++i) {
        widths[i] = texts[i].length ? R_TextWidth(fonts[i], texts[i]) : 0;
        if (i != 1 && texts[i].length) others += befores[i] + widths[i];
    }
    f32 room = limit - x - others - befores[1];
    if (!repo->branch.length || room <= 0) return;
    if (widths[1] > room) {
        texts[1] = Prog_Ellipsize(frame, m->detail, texts[1], room);
        widths[1] = R_TextWidth(m->detail, texts[1]);
    }
    UI_Parent(cell) {
        for (u32 i = 0; i < 7; ++i) {
            if (!texts[i].length) continue;
            x += befores[i];
            UI_SetNextFloatingOffset((UI_Vec2){ x, 0 });
            UI_SetNextPrefWidth(UI_Pixels(widths[i]));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_SetNextFont(fonts[i]);
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextColors((UI_Colors){ .text = inks[i] });
            UI_SetNextText(texts[i]);
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            x += widths[i];
        }
    }
}

// What every view does with an item under the pointer: a right press opens the menu, presses select, and drags move the files.
// A drag that began away from the item's icon and name (`onName` false) instead asks, through the result, for a box selection.
function b32 Prog__ItemInput(Prog_State *state, u64 index, UI_Block *block, UI_Key key, b32 onName, b32 renaming)
{
    Prog_Entry *entry = &state->tab.directory.entries[index];
    if (state->tab.hasFocus && state->tab.focusedRow == index) state->panel.focusedRowRect = block->rect;
    if (UI->hotKey == key && !state->panel.loading && Prog_PanelId(state) != state->browser.closingPanel) {
        state->browser.hoverRow = index;
        state->browser.hoverPanel = Prog_PanelId(state);
        state->browser.hasHoverRow = true;
    }
    UI_Interaction interaction = UI_InteractionFromBlock(block);
    // A plain press inside a multi-selection keeps it so that it can be dragged; the click narrows it, unless the press became a box selection.
    if (interaction.pressed && state->panel.marqueeKey == key) state->panel.marqueeKey = 0;
    b32 keepSelection = entry->selected && state->tab.selectedCount > 1 && !interaction.mods && interaction.pressCount == 1;
    b32 result = false;
    // A plain click on the name of the item that alone is selected and focused renames it once the double-click time passes without another
    // press, as in Explorer; a drag or a double click does not.
    if (interaction.pressed) {
        b32 slow = interaction.button == MouseButton_Left && interaction.pressCount == 1 && !interaction.mods && onName && !renaming && !state->options.singleClick && !state->options.noClickRename &&
                   entry->selected && state->tab.selectedCount == 1 && state->tab.hasFocus && state->tab.focusedRow == index;
        state->browser.listSlowRow = slow ? index + 1 : 0;
    }
    if (interaction.clicked && interaction.button == MouseButton_Left && state->browser.listSlowRow == index + 1 && state->panel.marqueeKey != key) {
        state->browser.listRenameAt = UI->nowMicroseconds + (UI->doubleClickMicroseconds ? UI->doubleClickMicroseconds : UINT64_C(500000));
        state->browser.listRenamePress = UI->lastPressTime;
        state->browser.listRenamePanel = Prog_PanelId(state);
        state->browser.listRenameListing = state->panel.listing;
        state->browser.listRenameRow = index;
        state->browser.listSlowRow = 0;
    }
    // Clicks inside the name being edited stay in the box instead of reopening or dragging the item.
    if (renaming && UI_Contains(state->files.renameRect, UI->mouse)) {
    } else if (!state->panel.loading && interaction.pressed && interaction.button == MouseButton_Right) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuAt, index, interaction.pressCount, interaction.pressOrder);
    } else if (!state->panel.loading && state->options.singleClick && interaction.clicked && interaction.button == MouseButton_Left && !interaction.mods &&
               state->panel.marqueeKey != key && (!state->options.singleClickFoldersOnly || entry->file.kind == P_FileKind_Directory)) {
        // A single click opens it, as a double click would.
        Prog_QueueCommand(state, Prog_CommandKind_SelectRow, index, 2, interaction.clickOrder);
    } else if (!state->panel.loading && (((state->options.actOnRelease ? interaction.clicked : interaction.pressed) && !keepSelection) ||
                                   (interaction.clicked && keepSelection && interaction.button == MouseButton_Left && state->panel.marqueeKey != key))) {
        b32 onPress = interaction.pressed && !state->options.actOnRelease;
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SelectRow, index, interaction.pressCount, onPress ? interaction.pressOrder : interaction.clickOrder);
        command->mods = interaction.mods;
    } else if (!state->panel.loading && state->options.hoverToSelect && UI->hotKey == key && !UI->activeKey && !entry->selected && !state->panel.marquee) {
        Prog_QueueCommand(state, Prog_CommandKind_SelectRow, index, 1, 0);
    }
    if (!state->panel.loading && !renaming && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left) {
        if (!onName) result = !state->panel.marquee;
        else if (entry->selected) Prog_QueueCommand(state, Prog_CommandKind_DragSelection, index, 0, 0);
    }
    return result;
}

function b32 Prog__ItemRenaming(const Prog_State *state, const Prog_Entry *entry)
{
    return state->files.renaming && StrIsEqual(entry->file.name, StrMake((const char *)state->files.renameFrom, state->files.renameFromLength));
}

// A usage column's cell: a thin bar filled to the percent `value` holds, and the percent after it.
function void Prog_UsageBarCell(String value, f32 width, f32 height, f32 left, f32 right, R_Color color, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 percent = 0;
    for (u64 i = 0; i < value.length && value.value[i] >= '0' && value.value[i] <= '9'; ++i) percent = percent * 10 + (f32)(value.value[i] - '0');
    f32 text = R_TextWidth(m->detail, S("100%")), gap = floorf(4.8f * m->scale + 0.5f);
    f32 bar = MaxF32(0, width - left - right - text - gap), thick = floorf(4.0f * m->scale + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
    UI_Block *cell = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(cell) {
        if (value.length && bar > 0) {
            UI_SetNextPrefWidth(UI_Pixels(bar));
            UI_SetNextPrefHeight(UI_Pixels(thick));
            UI_SetNextCornerRadius(thick * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->track });
            UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground);
            UI_Parent(track) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                UI_SetNextPrefWidth(UI_Pixels(MaxF32(thick, floorf(bar * MinF32(percent, 100) / 100.0f))));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                if (percent > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(height));
        }
        UI_SetNextFont(m->detail);
        Prog_LabelPadded(value, UI_Flex(), height, 0, 0, color, 1);
    }
}

// A drive's fullness in This PC: an outlined bar as wide as the column, filled to the percent `value` holds, with the percent at the fill's end.
function void Prog_FullnessCell(String value, f32 width, f32 height, f32 left, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 percent = 0, fraction = 0;
    for (u64 i = 0; i < value.length; ++i) {
        char c = value.value[i];
        if (c == '.') fraction = 0.1f;
        else if (c < '0' || c > '9') break;
        else if (fraction > 0) { percent += (f32)(c - '0') * fraction; fraction *= 0.1f; }
        else percent = percent * 10 + (f32)(c - '0');
    }
    f32 tall = floorf(17.6f * m->scale + 0.5f), bar = MaxF32(0, width - left - floorf(8.0f * m->scale + 0.5f));
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ left, 0, 0, 0 });
    UI_Block *cell = UI_AddBlock(0);
    if (!value.length) return;
    UI_Parent(cell) {
        // Rounded as the status bar's zoom bar is; the fill is the bar's rounded shape cut off where it ends, so that its end is straight.
        f32 radius = floorf(4.0f * m->scale + 0.5f), fill = floorf(bar * MinF32(percent, 100) / 100.0f);
        UI_SetNextPrefWidth(UI_Pixels(bar));
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * m->scale + 0.5f)));
        UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->outline });
        UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip);
        UI_Parent(track) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(fill));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_Block *cut = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_Parent(cut) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                UI_SetNextPrefWidth(UI_Pixels(bar));
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_SetNextCornerRadius(radius);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            // The percent at the fill's end, inside it where it fits and just past it where it does not.
            f32 pad = floorf(6.4f * m->scale + 0.5f);
            b32 inside = fill >= R_TextWidth(m->detail, value) + 2 * pad;
            UI_SetNextFloatingOffset((UI_Vec2){ inside ? 0 : fill, 0 });
            UI_SetNextPrefWidth(UI_Pixels(inside ? fill : MaxF32(0, bar - fill)));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ inside ? 1.0f : 0.0f, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ inside ? 0 : pad, 0, inside ? pad : 0, 0 });
            UI_Block *end = UI_AddBlock(UI_Flag_Floating);
            UI_Parent(end) {
                UI_SetNextFont(m->detail);
                Prog_LabelPadded(value, UI_TextContent(), tall, 0, 0, inside ? Prog_OnAccent() : theme->text, 1);
            }
        }
    }
}

// In place of a selected item's icon while several are selected, when asked: a checked box that takes it out of the selection.
function b32 Prog__ItemCheckbox(Prog_State *state, u64 index, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Entry *entry = &state->tab.directory.entries[index];
    if (!state->options.showCheckboxes || !entry->selected || state->tab.selectedCount < 2 || state->panels[state->currentPanel].inspectorOf) return false;
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 box = floorf(16.0f * m->scale + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenAlignment((UI_Vec2){ 1, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Check/%S", entry->file.name));
        UI_SetNextPrefWidth(UI_Pixels(box));
        UI_SetNextPrefHeight(UI_Pixels(box));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextFont(m->icons);
        UI_SetNextColors((UI_Colors){ .border = theme->text, .text = theme->text });
        UI_SetNextText(Icon_Check);
        UI_Block *check = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_DrawBorder | UI_Flag_DrawText);
        UI_Interaction toggle = UI_InteractionFromBlock(check);
        if (toggle.clicked && !state->panel.loading) Prog_QueueCommand(state, Prog_CommandKind_SelectRow, index, 1, toggle.clickOrder)->mods = KeyMod_Control;
    }
    return true;
}

// A Details or List row; List shows only the icon and the name.
function b32 Prog__Row(Prog_State *state, u64 index, u64 position, UI_Key key, const Prog_Columns *columns, b32 nameOnly, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_Entry *entry = &state->tab.directory.entries[index];
    b32 focused = state->tab.hasFocus && state->tab.focusedRow == index;
    b32 hot = UI->hotKey == key && !state->panel.loading && !state->browser.tabDrag;
    b32 highlighted = entry->selected || hot;
    f32 height = m->row - Prog__RowLine(m);
    // Every other row tinted, when asked.
    b32 tinted = state->options.alternatingRows && (position & 1);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextColors((UI_Colors){ .background = Prog_DropWashed(theme->alternateRow, state->browser.listWash) });
    UI_Block *row = UI_AddBlockFromKey(key, (tinted ? UI_Flag_DrawBackground : 0) | (!state->panel.loading ? UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable : 0));
    b32 renaming = Prog__ItemRenaming(state, entry);
    // A tree's item stands in by its depth, after an arrow that unfolds a folder; the name shows without the folders it is in.
    b32 tree = state->tab.directory.tree;
    u64 depth = 0;
    for (u64 c = 0; tree && c < entry->file.name.length; ++c) depth += entry->file.name.value[c] == '/';
    f32 arrow = tree ? floorf(16.0f * m->scale + 0.5f) : 0, treeIndent = tree ? (f32)depth * floorf(16.0f * m->scale + 0.5f) + arrow : 0;
    // Presses on the icon and the name drag the files; elsewhere on the row they draw a selection box, as in Explorer.
    b32 onName = UI->pressOrigin.x < row->rect.x0 + (Prog__MarksRecents(state) ? Prog__RecentGutter(m->scale) : 0) + treeIndent + m->iconSlot +
                                     R_TextWidth(m->font, tree ? Prog_EntryLeaf(entry->file.name) : entry->file.name) + m->gap;
    b32 result = Prog__ItemInput(state, index, row, key, onName, renaming);
    String values[Prog_ColumnId_Count];
    Prog__EntryValues(state, entry, values);
    if (tree) values[Prog_ColumnId_Name] = Prog_EntryLeaf(values[Prog_ColumnId_Name]);
    P_DirectoryTotals live;
    b32 counting = entry->file.kind == P_FileKind_Directory && !entry->measured && Prog__LiveTotals(state, entry, &live) && !live.complete;
    UI_Parent(row) {
        Prog_ItemLook look = Prog_ItemLookOf(entry->selected, hot, focused);
        look.wash = state->browser.listWash;
        Prog__ItemBox(look, UI_Percent(1), m);
        // Paths copied flash the items they came from.
        if (entry->selected) Prog_CopyFlash(state->panel.itemsFlashTime, Prog_CurrentTheme()->text, 0.25f, (UI_Vec2){ 0, 0 }, UI_Percent(1), UI_Pixels(m->row - Prog__RowLine(m)), m->radius);
        if (Prog__MarksRecents(state) && entry->recent) Prog_IconBlock(Icon_Clock, Prog__RecentGutter(m->scale), height, theme->text, 0.5f, m);
        else if (Prog__MarksRecents(state)) Prog_Spacer(UI_Pixels(Prog__RecentGutter(m->scale)), UI_Pixels(height));
        if (tree) {
            // A line down from each folder it is in, under that folder's arrow, so that where a folder's items end shows.
            f32 gutter = Prog__MarksRecents(state) ? Prog__RecentGutter(m->scale) : 0, step = floorf(16.0f * m->scale + 0.5f);
            for (u64 d = 0; d < depth; ++d) {
                UI_SetNextFloatingOffset((UI_Vec2){ gutter + (f32)d * step + floorf((arrow - m->separator) * 0.5f), 0 });
                UI_SetNextPrefWidth(UI_Pixels(m->separator));
                UI_SetNextPrefHeight(UI_Pixels(m->row));
                UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog_Spacer(UI_Pixels(treeIndent - arrow), UI_Pixels(height));
            if (entry->file.kind == P_FileKind_Directory) {
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "TreeArrow/%S", entry->file.name));
                UI_SetNextPrefWidth(UI_Pixels(arrow));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .text = UI->hotKey == key ? theme->text : theme->icon });
                UI_SetNextText(Prog_FoldGlyph(key, Prog_TreeIsOpen(state, entry->file.name)));
                UI_Interaction unfold = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                if (unfold.clicked) Prog_QueueCommand(state, Prog_CommandKind_TreeToggle, index, 0, unfold.clickOrder);
            } else {
                Prog_Spacer(UI_Pixels(arrow), UI_Pixels(height));
            }
        }
        if (!Prog__ItemCheckbox(state, index, m->iconSlot - m->gap, height, m)) Prog__ItemIcon(state, entry, (f32)state->icons.size, m->iconSlot - m->gap, height, 1, Prog__ListIconInset(m), highlighted, m);
        for (u32 c = 0; c < (nameOnly ? 1u : columns->count); ++c) {
            const Prog_Column *column = &columns->v[c];
            u32 i = nameOnly ? (u32)Prog_ColumnId_Name : column->id;
            // A column left out for room has no width, which would otherwise take what is left.
            if (columns->narrowed && !nameOnly && i != Prog_ColumnId_Name && column->width <= 0) continue;
            // The icon before the name is inside Name's width, as the header counts it, and so is a tree's depth.
            f32 columnWidth = i == Prog_ColumnId_Name ? MaxF32(0, column->width - (m->iconSlot - m->gap) - treeIndent) : column->width;
            UI_Size width = column->width > 0 && !nameOnly ? UI_Pixels(columnWidth) : UI_Flex();
            if (i == Prog_ColumnId_Name && renaming) {
                Prog_RenameBox(state, width, false, m);
                continue;
            }
            R_Color color = Prog__ItemInk(state, entry, hot, i == Prog_ColumnId_Name);
            if (i == Prog_ColumnId_Name && (state->tab.filter.length || state->tab.directory.expanded)) {
                String leaf = Prog_EntryLeaf(entry->file.name);
                u64 prefix = entry->file.name.length - leaf.length;
                u8 *marks = state->tab.filter.length ? ArenaPushArrayNoZero(&state->frameArena, Max(entry->file.name.length, (u64)1), u8) : NULL;
                if (marks) Prog_EntryScore(entry->file.name, Prog_ShownFilter(state, &state->frameArena), marks);
                // A tree shows where an item is by its depth instead.
                f32 after = R_TextWidth(m->font, leaf) + (!tree && prefix > 1 ? floorf(24.0f * m->scale + 0.5f) + R_TextWidth(m->detail, StrFromTo(entry->file.name, 0, (i64)prefix - 1)) : 0);
                if (tree) Prog__NameLabel(leaf, 0, marks ? marks + prefix : NULL, width, height, color, theme->textDim, Prog__ItemMatch(entry, hot), m);
                else Prog__NameLabel(entry->file.name, prefix, marks, width, height, color, theme->textDim, Prog__ItemMatch(entry, hot), m);
                Prog__Pencil(state, entry, after, height, m);
                continue;
            }
            // Values too wide for a fixed column end in an ellipsis.
            f32 left = Prog__ColumnLeft(i, m), right = Prog__ColumnRight(i, m);
            // Right-aligned values may run into the space before them.
            if (column->alignX > 0) left = m->gap;
            String value = values[i];
            // A date too wide for its column drops its time before it is cut.
            b32 date = i == Prog_ColumnId_Modified || i == Prog_ColumnId_Created || i == Prog_ColumnId_Accessed;
            Index space = StrIndexChar(value, ' ', SSF_None);
            if (date && column->width > 0 && space.exists && R_TextWidth(m->detail, value) > columnWidth - left - right) value = StrFromTo(value, 0, (i64)space.value);
            f32 pencil = i == Prog_ColumnId_Name ? Prog__PencilRoom(state, entry, m) : 0;
            if (column->width > 0 && !nameOnly) value = Prog_Ellipsize(&state->frameArena, i == Prog_ColumnId_Name ? m->font : m->detail, value, MaxF32(0, columnWidth - left - right - pencil));
            if (i != Prog_ColumnId_Name) UI_SetNextFont(m->detail);
            // A usage is a bar filled to its share, before the percent; a drive's fullness is a tall bar with the percent in it.
            if (i == Prog_ColumnId_FolderUsage || i == Prog_ColumnId_VolumeUsage) {
                Prog_UsageBarCell(value, column->width, height, left, right, color, m);
                continue;
            }
            if (i == Prog_ColumnId_PercentFull) {
                Prog_FullnessCell(values[i], column->width, height, Prog__ColumnLeft(i, m), m);
                continue;
            }
            if (i == Prog_ColumnId_Git) {
                Prog_LabelPadded((String){0}, width, height, left, right, color, 0);
                const Prog_Repo *repo = state->gitPanel.repos.header.count && entry->file.kind == P_FileKind_Directory ? MapsGetPtrNull(state->gitPanel.repos, entry->file.name) : NULL;
                if (repo) Prog__RepoTag(state, repo, UI->parent->last, 0, columnWidth - left - right, height, color, m);
                continue;
            }
            Prog_LabelPadded(value, width, height, left, right, color, column->alignX);
            if (pencil > 0) Prog__Pencil(state, entry, R_TextWidth(m->font, value), height, m);
            // In single-click mode names are links: underlined under the pointer, or all of them when asked.
            if (i == Prog_ColumnId_Name && state->options.singleClick && (hot || state->options.underlineAlways) &&
                (!state->options.singleClickFoldersOnly || entry->file.kind == P_FileKind_Directory)) {
                UI_Block *cell = UI->parent->last;
                f32 thick = MaxF32(1, floorf(0.8f * m->scale + 0.5f));
                UI_Parent(cell) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((height + m->font->lineHeight) * 0.5f) });
                    UI_SetNextPrefWidth(UI_Pixels(R_TextWidth(m->font, value)));
                    UI_SetNextPrefHeight(UI_Pixels(thick));
                    UI_SetNextColors((UI_Colors){ .background = color });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
            }
            // Totals still being counted are underlined.
            b32 total = i == Prog_ColumnId_Folders || i == Prog_ColumnId_Files || i == Prog_ColumnId_Size;
            if (counting && total && value.length && !StrIsEqual(value, S("--"))) {
                UI_Block *cell = UI->parent->last;
                f32 textWidth = R_TextWidth(m->detail, value), cellWidth = column->width, thick = MaxF32(1, floorf(0.8f * m->scale + 0.5f));
                UI_Parent(cell) {
                    // Offsets count from inside the cell's padding.
                    UI_SetNextFloatingOffset((UI_Vec2){ column->alignX > 0 ? cellWidth - left - right - textWidth : 0, floorf((height + m->detail->lineHeight) * 0.5f) });
                    UI_SetNextPrefWidth(UI_Pixels(textWidth));
                    UI_SetNextPrefHeight(UI_Pixels(thick));
                    UI_SetNextColors((UI_Colors){ .background = color });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
            }
        }
    }
    return result;
}

// A Columns cell: a row-height item, its icon and name, on a background that alternates by line.
function b32 Prog__ColumnCell(Prog_State *state, u64 index, u64 line, UI_Key key, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_Entry *entry = &state->tab.directory.entries[index];
    b32 focused = state->tab.hasFocus && state->tab.focusedRow == index;
    b32 hot = UI->hotKey == key && !state->panel.loading && !state->browser.tabDrag;
    b32 highlighted = entry->selected || hot;
    f32 height = m->row - Prog__RowLine(m);
    b32 tinted = state->options.alternatingRows && (line & 1);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextColors((UI_Colors){ .background = Prog_DropWashed(theme->alternateRow, state->browser.listWash) });
    UI_Block *cell = UI_AddBlockFromKey(key, (tinted ? UI_Flag_DrawBackground : 0) | (!state->panel.loading ? UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable : 0));
    b32 renaming = Prog__ItemRenaming(state, entry);
    b32 onName = UI->pressOrigin.x < cell->rect.x0 + m->iconSlot + R_TextWidth(m->font, entry->file.name) + m->gap;
    b32 result = Prog__ItemInput(state, index, cell, key, onName, renaming);
    UI_Parent(cell) {
        Prog_ItemLook look = Prog_ItemLookOf(entry->selected, hot, focused);
        look.wash = state->browser.listWash;
        Prog__ItemBox(look, UI_Pixels(width), m);
        if (entry->selected) Prog_CopyFlash(state->panel.itemsFlashTime, Prog_CurrentTheme()->text, 0.25f, (UI_Vec2){ 0, 0 }, UI_Pixels(width), UI_Pixels(m->row - Prog__RowLine(m)), m->radius);
        if (!Prog__ItemCheckbox(state, index, m->iconSlot - m->gap, height, m)) Prog__ItemIcon(state, entry, (f32)state->icons.size, m->iconSlot - m->gap, height, 1, Prog__ListIconInset(m), highlighted, m);
        if (renaming) Prog_RenameBox(state, UI_Flex(), false, m);
        else Prog_Label(Prog_EntryName(state, entry), UI_Flex(), height, m->gap, Prog__ItemInk(state, entry, hot, true), 0);
        if (!renaming) Prog__Pencil(state, entry, R_TextWidth(m->font, Prog_EntryName(state, entry)), height, m);
    }
    return result;
}

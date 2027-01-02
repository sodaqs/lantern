// A folder's disk usage in the inspector: the treemap and the rows of the kinds of file.

// Where a line up or down from view position `position` goes in a grouped grid: the same column in the line above or below, which may be the
// last line of the group before or the first of the one after, or its last item when that line is shorter.
function u64 Prog_GroupedLineStep(const Prog_State *state, u64 position, u64 step, b32 down)
{
    u32 at = Prog_GroupAt(state, position);
    const Prog_ListGroup *group = &state->tab.groups[at];
    u64 within = position - group->start, column = within % step;
    if (!down && within >= step) return position - step;
    if (down && group->count && within / step < (group->count - 1) / step) return Min(position + step, group->start + group->count - 1);
    for (u32 next = at; down ? ++next < state->tab.groupCount : next-- > 0;) {
        const Prog_ListGroup *other = &state->tab.groups[next];
        if (!other->count) continue;
        u64 line = down ? other->start : other->start + (other->count - 1) / step * step;
        return Min(line + column, other->start + other->count - 1);
    }
    return position;
}

// The item the inspector's disk usage chose, a file or a folder below the one scanned, while the last press was on it or with `any`; empty otherwise, and for the folder scanned itself, which the list has.
function b32 Prog_UsageHasChoice(const Prog_State *state)
{
    const Prog_Usage *usage = &state->usage.scan;
    return state->usage.shown && usage->folderCount && state->usage.press && state->usage.selected < usage->folderCount && (state->usage.selected || state->usage.file != UINT32_MAX);
}

function String Prog_UsageChosen(Prog_State *state, Arena *arena, b32 any)
{
    Prog_Usage *usage = &state->usage.scan;
    if (!Prog_UsageHasChoice(state) || (!any && state->usage.press != UI->lastPressTime)) return (String){0};
    String path = Prog_UsageFolderPath(arena, usage, state->usage.selected);
    if (state->usage.file < usage->fileCount) path = Prog_JoinPath(arena, path, usage->files[state->usage.file].name);
    return path;
}

// A treemap cell's color by its file's type: the twenty largest types each a hue of their own, the others and a folder's smaller files gray.
function R_Color Prog__UsageColor(u32 type)
{
    if (type >= 20) return (R_Color){ 0.42f, 0.42f, 0.44f, 1 };
    return Prog_HsbToRgb(fmodf(0.08f + (f32)type * 0.618034f, 1.0f), 0.62f, 0.86f, 1);
}

// The path of the usage's folder `index` as the view shows it: from the folder scanned, by its name, in the system's separators, cut at its start to `width` so that its end shows.
function String Prog__UsageShownPath(Prog_State *state, String path, const R_Font *font, f32 width)
{
    Arena *frame = &state->frameArena;
    String root = state->usage.scan.path, text = Prog_PathName(state, root);
    if (path.length > root.length) text = StrFormat(frame, "%S/%S", text, StrFrom(path, root.length + (root.value[root.length - 1] == '/' ? 0 : 1)));
    text = P_NativePath(frame, text);
    if (R_TextWidth(font, text) <= width) return text;
    String dots = S("...");
    f32 room = width - R_TextWidth(font, dots);
    u64 from = text.length;
    // ponytail: measures every suffix, as Prog_Ellipsize does every prefix; a path is short enough for that.
    while (from > 0) {
        u64 at = from - 1;
        while (at > 0 && (text.value[at] & 0xC0) == 0x80) --at;
        if (R_TextWidth(font, StrFrom(text, at)) > room) break;
        from = at;
    }
    return StrFormat(frame, "%S%S", dots, StrFrom(text, from));
}

// The tree's rows: each folder, and while it is open its folders, largest first, then a row for its files (marked by the top bit), up to `most`.
function void Prog__UsageRows(const Prog_Usage *usage, const b8 *open, u32 index, u32 depth, u32 *rows, u8 *depths, u32 *count, u32 most)
{
    if (*count >= most) return;
    rows[*count] = index;
    depths[(*count)++] = (u8)Min(depth, 255u);
    if (!open[index]) return;
    const Prog_UsageFolder *folder = &usage->folders[index];
    for (u32 child = folder->firstChild; child != UINT32_MAX && *count < most; child = usage->folders[child].nextSibling) {
        Prog__UsageRows(usage, open, child, depth + 1, rows, depths, count, most);
    }
    if ((folder->fileCount || folder->restFiles) && *count < most) {
        rows[*count] = index | 0x80000000u;
        depths[(*count)++] = (u8)Min(depth + 1, 255u);
    }
}

// A cell's shaded square: lighter at its top left, darker at its bottom right, as a cushion lit from above.
function UI_Quad Prog__UsageQuad(R_Rect rect, R_Color color)
{
    R_Color light = { MinF32(1, color.r * 1.22f), MinF32(1, color.g * 1.22f), MinF32(1, color.b * 1.22f), color.a };
    R_Color dark = { color.r * 0.55f, color.g * 0.55f, color.b * 0.55f, color.a };
    return (UI_Quad){ rect, { light, color, color, dark } };
}

// A percent of the whole, as the Percent Full column shows a drive's fullness.
function void Prog__UsagePercent(Arena *frame, u64 part, u64 whole, f32 width, f32 height, const Prog_Metrics *m)
{
    f32 fraction = whole ? (f32)((f64)part / (f64)whole) : 0;
    Prog_FullnessCell(StrFormat(frame, "%.1f%%", (f64)fraction * 100), width, height, 0, m);
}

// The columns of both lists, which those that do not fit the `width` are left out of.
typedef struct Prog__UsageColumns {
    f32 width;
    f32 percentWidth, sizeWidth, countWidth, dateWidth;
    f32 chevron, indent;   // of the tree's arrows, and by how much each level is set in
    b32 counts, dates;
} Prog__UsageColumns;

// A line of either list as it is drawn.
typedef struct Prog__UsageLine {
    u32 index;             // of its folder or its kind of file
    b32 files;             // the files in the folder, rather than the folder
    u32 depth;
    f32 width;
    UI_Key key;
    UI_Block *block;
    UI_Interaction act;
    b32 picked;
    R_Color ink, dim;      // the colors of its text
} Prog__UsageLine;

// What the folder holds in all, or what the scan has found so far, which the next frames bring up to date.
function void Prog__UsageSummary(Prog_State *state, const Prog_Usage *usage, b32 shown, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    Prog_UsageInput *scanning = state->usage.job ? state->usage.job->input : NULL;
    UI_Block *summary = Prog_Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(summary) {
        String text;
        if (scanning) {
            u64 folders = atomic_load(&scanning->found.folders), files = atomic_load(&scanning->found.files), bytes = atomic_load(&scanning->found.bytes);
            text = StrFormat(frame, TrF("Scanning... %S, %S, %S"), StrFormat(frame, TrN(files, "%S file", "%S files"), Prog_FormatCount(frame, files)),
                             StrFormat(frame, TrN(folders, "%S folder", "%S folders"), Prog_FormatCount(frame, folders)), Prog_FormatSize(frame, bytes));
            Prog_WakeAt(state, UI->nowMicroseconds + Prog_Microseconds(Prog_Wait_ClockFrame));
        } else if (shown) {
            const Prog_UsageFolder *root = &usage->folders[0];
            text = StrFormat(frame, TrF("%S in %S and %S, scanned in %S"), Prog_FormatSize(frame, root->bytes),
                             StrFormat(frame, TrN(root->files, "%S file", "%S files"), Prog_FormatCount(frame, root->files)),
                             StrFormat(frame, TrN(root->folders, "%S folder", "%S folders"), Prog_FormatCount(frame, root->folders)),
                             StrFormat(frame, TrF("%.1f s"), (f64)usage->microseconds / 1e6));
        } else {
            text = Tr("Scanning...");
        }
        UI_SetNextFont(m->detail);
        Prog_Label(Prog_Ellipsize(frame, m->detail, text, MaxF32(0, width - Prog_ToolbarButtonWidth(m))), UI_Flex(), m->bar, 0, theme->textDim, 0);
        if (shown || scanning) Prog__ToolbarRowButton(state, S("UsageRescan"), Icon_RotateCcw, Prog_CommandKind_InspectorUsageRescan, 0, (String){0}, m);
    }
}

// The treemap's cells as they are drawn: each dimmed but for the type chosen, then the chosen folder's outline and that of the cell `hover`, the
// pointer's.
function void Prog__UsageMapQuads(Prog_State *state, u32 hover, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    u32 count = state->usage.cellCount;
    UI_Quad *quads = ArenaPushArray(frame, count + 8, UI_Quad);
    u32 quadCount = 0;
    R_Rect chosen = {0};
    for (u32 i = 0; i < count; ++i) {
        const Prog_UsageCell *cell = &state->usage.cells[i];
        if (cell->frame) {
            R_Color edge = theme->background;
            quads[quadCount++] = (UI_Quad){ cell->rect, { edge, edge, edge, edge } };
            if (cell->folder == state->usage.selected && cell->folder && state->usage.file == UINT32_MAX) chosen = cell->rect;
            continue;
        }
        if (cell->folder == state->usage.selected && !cell->rest && cell->file == state->usage.file) chosen = cell->rect;
        R_Color color = Prog__UsageColor(cell->type);
        if (state->usage.type != UINT32_MAX && cell->type != state->usage.type) color = (R_Color){ color.r * 0.3f, color.g * 0.3f, color.b * 0.3f, 1 };
        quads[quadCount++] = Prog__UsageQuad(cell->rect, color);
    }
    R_Rect outlines[2] = { chosen, hover != UINT32_MAX ? state->usage.cells[hover].rect : (R_Rect){0} };
    R_Color outlineColors[2] = { theme->accent, theme->text };
    for (u32 o = 0; o < 2; ++o) {
        R_Rect r = outlines[o];
        if (r.x1 <= r.x0) continue;
        f32 t = o ? 1 : MaxF32(2, floorf(1.6f * s + 0.5f));
        R_Color c = outlineColors[o];
        R_Rect sides[4] = { { r.x0, r.y0, r.x1, r.y0 + t }, { r.x0, r.y1 - t, r.x1, r.y1 }, { r.x0, r.y0, r.x0 + t, r.y1 }, { r.x1 - t, r.y0, r.x1, r.y1 } };
        for (u32 k = 0; k < 4; ++k) quads[quadCount++] = (UI_Quad){ sides[k], { c, c, c, c } };
    }
    UI_SetNextQuads(quads, quadCount);
}

// The treemap, `width` by `height`, and the cell the pointer is over, or UINT32_MAX.
function u32 Prog__UsageMap(Prog_State *state, const Prog_Usage *usage, f32 width, f32 height, const Prog_Metrics *m)
{
    // Laid out again only when its size or the usage changes.
    R_Rect wanted = { 0, 0, floorf(width), height };
    if (wanted.x1 != state->usage.cellsFor.x1 || wanted.y1 != state->usage.cellsFor.y1) {
        ArenaClear(&state->usage.cellsArena);
        state->usage.cellCount = Prog_UsageLayout(&state->usage.cellsArena, usage, 0, wanted, &state->usage.cells);
        state->usage.cellsFor = wanted;
        state->usage.hover = UINT32_MAX;
    }
    // The cell the pointer was over in the last frame, which this one brings up to date.
    u32 hover = state->usage.hover < state->usage.cellCount ? state->usage.hover : UINT32_MAX;
    Prog__UsageMapQuads(state, hover, m);
    UI_SetNextPrefWidth(UI_Pixels(wanted.x1));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Block *map = UI_AddBlockFromKey(UI_KeyFromStr(0, S("UsageMap")), UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable | UI_Flag_Clip);
    UI_Interaction pick = UI_InteractionFromBlock(map);
    u32 over = UINT32_MAX;
    if ((pick.hot || pick.active) && UI_Contains(map->rect, UI->mouse)) {
        f32 x = UI->mouse.x - map->rect.x0, y = UI->mouse.y - map->rect.y0;
        for (u32 i = state->usage.cellCount; i-- > 0 && over == UINT32_MAX;) {
            R_Rect r = state->usage.cells[i].rect;
            if (!state->usage.cells[i].frame && x >= r.x0 && x < r.x1 && y >= r.y0 && y < r.y1) over = i;
        }
    }
    if (over != state->usage.hover) {
        state->usage.hover = over;
        UI_KeepAnimating();
    }
    hover = over;
    // A press chooses what it is on, a file or its folder, whose rows in the tree open to it, and the keys that trash and delete act on it; a
    // double one shows it in its folder, and the right button opens its menu.
    if (pick.pressed && hover != UINT32_MAX) {
        const Prog_UsageCell *cell = &state->usage.cells[hover];
        state->usage.selected = cell->folder;
        state->usage.file = cell->file;
        state->usage.press = UI->lastPressTime;
        state->usage.reveal = true;
        for (u32 at = usage->folders[cell->folder].parent; at != UINT32_MAX; at = usage->folders[at].parent) state->usage.open[at] = true;
        if (pick.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageMenu, 0, 0, pick.pressOrder)->at = UI->mouse;
        else if (pick.pressCount == 2) Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageShowInFolder, 0, 0, pick.pressOrder);
    }
    return hover;
}

// What the pointer is over in the treemap, its cell `hover`, or the folder chosen, with its size after its path.
function void Prog__UsageStatus(Prog_State *state, const Prog_Usage *usage, u32 hover, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 row = m->row;
    String about, size;
    if (hover != UINT32_MAX) {
        const Prog_UsageCell *cell = &state->usage.cells[hover];
        const Prog_UsageFolder *at = &usage->folders[cell->folder];
        about = Prog_UsageFolderPath(frame, usage, cell->folder);
        if (cell->file != UINT32_MAX) {
            about = Prog_JoinPath(frame, about, usage->files[cell->file].name);
            size = Prog_FormatSize(frame, usage->files[cell->file].bytes);
        } else if (cell->rest) {
            size = StrFormat(frame, TrN(at->restFiles, "%S smaller file, %S", "%S smaller files, %S"), Prog_FormatCount(frame, at->restFiles), Prog_FormatSize(frame, at->restBytes));
        } else {
            size = Prog_FormatSize(frame, at->bytes);
        }
    } else {
        about = Prog_UsageFolderPath(frame, usage, state->usage.selected);
        size = Prog_FormatSize(frame, usage->folders[state->usage.selected].bytes);
    }
    UI_Block *status = Prog_Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(status) {
        f32 sizeShown = R_TextWidth(m->detail, size) + m->gap;
        UI_SetNextFont(m->detail);
        Prog_Label(Prog__UsageShownPath(state, about, m->detail, MaxF32(0, width - sizeShown)), UI_Flex(), row, 0, hover != UINT32_MAX ? theme->text : theme->textDim, 0);
        UI_SetNextFont(m->detail);
        Prog_Label(size, UI_TextContent(), row, 0, theme->textDim, 1);
    }
}

// The titles of the columns of the folders, or of the kinds of file (`types`).
function void Prog__UsageTitles(const Prog__UsageColumns *columns, b32 types, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, row = m->row;
    UI_Block *titles = Prog_Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(titles) {
        if (types) Prog_Spacer(UI_Pixels(floorf(10.4f * s + 0.5f) + m->gap), UI_Pixels(row));
        else Prog_Spacer(UI_Pixels(columns->chevron), UI_Pixels(row));
        UI_SetNextFont(m->detail);
        Prog_LabelPadded(types ? Tr("Type") : Tr("Folder"), UI_Flex(), row, floorf(m->gap * 0.5f), 0, theme->textDim, 0);
        UI_SetNextFont(m->detail);
        Prog_LabelPadded(Tr("Percent"), UI_Pixels(columns->percentWidth), row, 0, floorf(6.4f * s + 0.5f), theme->textDim, 1);
        UI_SetNextFont(m->detail);
        Prog_Label(Tr("Size"), UI_Pixels(columns->sizeWidth), row, 0, theme->textDim, 1);
        if (columns->counts) {
            UI_SetNextFont(m->detail);
            Prog_Label(Tr("Files"), UI_Pixels(columns->countWidth), row, 0, theme->textDim, 1);
        }
        if (columns->counts && !types) {
            UI_SetNextFont(m->detail);
            Prog_Label(Tr("Folders"), UI_Pixels(columns->countWidth), row, 0, theme->textDim, 1);
        }
        if (columns->dates && !types) {
            UI_SetNextFont(m->detail);
            Prog_LabelPadded(Tr("Modified"), UI_Pixels(columns->dateWidth), row, m->gap, 0, theme->textDim, 0);
        }
    }
}

// What the line of a kind of file shows, which a press dims all the others for.
function void Prog__UsageTypeLine(Prog_State *state, const Prog_Usage *usage, const Prog__UsageColumns *columns, const Prog__UsageLine *at, const Prog_Metrics *m)
{
    Arena *frame = &state->frameArena;
    f32 s = m->scale, row = m->row;
    const Prog_UsageType *type = &usage->types[at->index];
    if (at->act.clicked) state->usage.type = at->picked ? UINT32_MAX : at->index;
    f32 swatch = floorf(10.4f * s + 0.5f), top = floorf((row - swatch) * 0.5f);
    UI_Quad *mark = ArenaPushStruct(frame, UI_Quad);
    *mark = Prog__UsageQuad((R_Rect){ 0, top, swatch, top + swatch }, Prog__UsageColor(at->index));
    UI_SetNextQuads(mark, 1);
    Prog_Spacer(UI_Pixels(swatch + m->gap), UI_Pixels(row));
    String name = type->extension.length ? StrFormat(frame, ".%S", type->extension) : Tr("(No extension)");
    if (type->name.length) name = StrFormat(frame, "%S  %S", name, type->name);
    f32 fixed = swatch + m->gap + columns->percentWidth + columns->sizeWidth + (columns->counts ? columns->countWidth : 0);
    Prog_LabelPadded(Prog_Ellipsize(frame, m->font, name, MaxF32(0, at->width - fixed - m->gap)), UI_Flex(), row, floorf(m->gap * 0.5f), 0, at->ink, 0);
    Prog__UsagePercent(frame, type->bytes, usage->folders[0].bytes, columns->percentWidth, row, m);
    UI_SetNextFont(m->detail);
    Prog_Label(Prog_FormatSize(frame, type->bytes), UI_Pixels(columns->sizeWidth), row, 0, at->ink, 1);
    if (columns->counts) {
        UI_SetNextFont(m->detail);
        Prog_Label(Prog_FormatCount(frame, type->files), UI_Pixels(columns->countWidth), row, 0, at->dim, 1);
    }
}

// What the line of a folder shows, or that of the files in it, which its folders leave of its size. A press chooses the folder, and opens or
// closes it once chosen.
function void Prog__UsageFolderLine(Prog_State *state, const Prog_Usage *usage, const Prog__UsageColumns *columns, const Prog__UsageLine *at, const Prog_Metrics *m)
{
    Arena *frame = &state->frameArena;
    f32 row = m->row;
    const Prog_UsageFolder *folder = &usage->folders[at->index];
    u64 parentBytes = folder->parent != UINT32_MAX ? usage->folders[folder->parent].bytes : folder->bytes;
    u64 bytes = folder->bytes, files = folder->files, folders = folder->folders;
    String name = at->index ? folder->name : Prog_PathName(state, folder->name);
    if (at->files) {
        u64 below = 0;
        for (u32 child = folder->firstChild; child != UINT32_MAX; child = usage->folders[child].nextSibling) below += usage->folders[child].bytes;
        parentBytes = bytes, bytes -= below, files = folder->fileCount + folder->restFiles, folders = 0;
        name = StrFormat(frame, TrN(files, "[%S file]", "[%S files]"), Prog_FormatCount(frame, files));
    } else if (at->act.pressed && at->act.button == MouseButton_Right) {
        // The right button chooses it and opens its menu.
        state->usage.selected = at->index, state->usage.file = UINT32_MAX, state->usage.press = UI->lastPressTime;
        Prog_QueueCommand(state, Prog_CommandKind_InspectorUsageMenu, 0, 0, at->act.pressOrder)->at = UI->mouse;
    } else if (at->act.clicked && at->act.button == MouseButton_Left) {
        // One on the chosen folder, a double one, or one on its arrow opens or closes it.
        f32 arrowEnd = at->block->rect.x0 + (f32)at->depth * columns->indent + columns->chevron;
        if ((at->picked && state->usage.file == UINT32_MAX) || at->act.pressCount == 2 || UI->mouse.x < arrowEnd) state->usage.open[at->index] = !state->usage.open[at->index];
        state->usage.selected = at->index, state->usage.file = UINT32_MAX, state->usage.press = UI->lastPressTime;
    }
    Prog_Spacer(UI_Pixels((f32)at->depth * columns->indent), UI_Pixels(row));
    b32 opens = !at->files && (folder->firstChild != UINT32_MAX || folder->fileCount || folder->restFiles);
    if (opens) Prog_SmallIcon(Prog_FoldGlyph(at->key, state->usage.open[at->index]), columns->chevron, row, at->dim, 0.5f, m);
    else Prog_Spacer(UI_Pixels(columns->chevron), UI_Pixels(row));
    R_Color nameColor = at->files || folder->hidden || folder->system || folder->unreadable ? at->dim : at->ink;
    f32 fixed = (f32)at->depth * columns->indent + columns->chevron + columns->percentWidth + columns->sizeWidth + (columns->counts ? 2 * columns->countWidth : 0) + (columns->dates ? columns->dateWidth : 0);
    Prog_LabelPadded(Prog_Ellipsize(frame, m->font, name, MaxF32(0, at->width - fixed - m->gap)), UI_Flex(), row, floorf(m->gap * 0.5f), 0, nameColor, 0);
    Prog__UsagePercent(frame, bytes, parentBytes, columns->percentWidth, row, m);
    UI_SetNextFont(m->detail);
    Prog_Label(Prog_FormatSize(frame, bytes), UI_Pixels(columns->sizeWidth), row, 0, at->ink, 1);
    if (columns->counts) {
        UI_SetNextFont(m->detail);
        Prog_Label(Prog_FormatCount(frame, files), UI_Pixels(columns->countWidth), row, 0, at->dim, 1);
        UI_SetNextFont(m->detail);
        Prog_Label(at->files ? (String){0} : Prog_FormatCount(frame, folders), UI_Pixels(columns->countWidth), row, 0, at->dim, 1);
    }
    if (columns->dates) {
        UI_SetNextFont(m->detail);
        Prog_LabelPadded(!at->files && folder->modified ? P_FormatFileTime(frame, folder->modified) : (String){0}, UI_Pixels(columns->dateWidth), row, m->gap, 0, at->dim, 0);
    }
}

// The folders as a tree, or the kinds of file (`types`), as a list `listHeight` tall, of which the lines in sight get blocks.
function void Prog__UsageList(Prog_State *state, const Prog_Usage *usage, const Prog__UsageColumns *columns, b32 types, f32 listHeight, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 row = m->row;
    u32 most = types ? usage->typeCount : Min(usage->folderCount * 2 + 1, 20000u);
    u32 *rows = types ? NULL : ArenaPushArray(frame, most + 1, u32), rowCount = types ? usage->typeCount : 0;
    u8 *depths = types ? NULL : ArenaPushArray(frame, most + 1, u8);
    if (!types) Prog__UsageRows(usage, state->usage.open, 0, 0, rows, depths, &rowCount, most);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(listHeight));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    b32 scrolls = (f32)rowCount * row > listHeight;
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, types ? S("UsageTypes") : S("UsageTree")), UI_Flag_Clip | (scrolls ? UI_Flag_Scrollable : 0));
    // The folder the treemap chose scrolls into sight.
    if (!types && state->usage.reveal) {
        for (u32 i = 0; i < rowCount; ++i) {
            if (rows[i] != state->usage.selected) continue;
            f32 top = (f32)i * row;
            if (top < view->scrollOffset.y) view->scrollOffset.y = top;
            if (top + row > view->scrollOffset.y + listHeight) view->scrollOffset.y = top + row - listHeight;
        }
        state->usage.reveal = false;
    }
    f32 rowWidth = columns->width - (scrolls ? Prog_ScrollGutter(m) : 0), scrolled = view->scrollShown.y;
    u32 first = (u32)MinF32((f32)rowCount, MaxF32(0, floorf(scrolled / row))), last = Min(rowCount, first + (u32)(listHeight / row) + 2);
    UI_Parent(view) {
        for (u32 i = first; i < last; ++i) {
            Prog__UsageLine made = { .index = types ? i : rows[i] & 0x7FFFFFFFu, .files = !types && (rows[i] & 0x80000000u), .depth = types ? 0 : depths[i], .width = rowWidth }, *at = &made;
            at->key = UI_KeyFromStr(0, StrFormat(frame, types ? "UsageType/%u" : at->files ? "UsageFiles/%u" : "UsageFolder/%u", at->index));
            at->picked = types ? state->usage.type == at->index : !at->files && state->usage.selected == at->index;
            UI_SetNextFloatingOffset((UI_Vec2){ 0, (f32)i * row - scrolled });
            UI_SetNextPrefWidth(UI_Pixels(rowWidth));
            UI_SetNextPrefHeight(UI_Pixels(row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(m->radius);
            // Lit and outlined as the list's rows are, with their text in the colors that read on that: the selection's while chosen, the pointer's under it.
            b32 hot = UI->hotKey == at->key;
            Prog_ItemLook look = Prog_ItemLookOf(at->picked, hot, false);
            at->ink = at->picked ? theme->contentSelection : hot ? theme->contentHover : theme->text;
            at->dim = at->picked || hot ? at->ink : theme->textDim;
            UI_SetNextColors((UI_Colors){ .background = look.fill, .border = look.border });
            at->block = UI_AddBlockFromKey(at->key, UI_Flag_Floating | UI_Flag_LeftMouseClickable | (types ? 0 : UI_Flag_RightMouseClickable) |
                                                 look.flags);
            at->act = UI_InteractionFromBlock(at->block);
            UI_Parent(at->block) {
                if (types) Prog__UsageTypeLine(state, usage, columns, at, m);
                else Prog__UsageFolderLine(state, usage, columns, at, m);
            }
        }
        // The rows float, so the list scrolls by a stand-in as tall as they are.
        Prog_Spacer(UI_Pixels(rowWidth), UI_Pixels((f32)rowCount * row));
    }
    if (scrolls) Prog_ScrollBar(view, row, types ? S("UsageTypes") : S("UsageTree"), 1, m);
}

// The inspector's disk usage view of the folder it shows: what it holds in all, a treemap of everything in it by size, its folders as a tree and
// its kinds of file, with what the pointer is over in a line under the treemap.
function void Prog__InspectorUsage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, row = m->row, line = m->separator;
    Prog_Usage *usage = &state->usage.scan;
    b32 shown = usage->folderCount && StrIsEqual(usage->path, state->preview.path);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
    UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorUsageView")), UI_Flag_Clip);
    f32 width = MaxF32(0, body->rect.x1 - body->rect.x0 - 2 * m->inset), height = body->rect.y1 - body->rect.y0;
    UI_Parent(body) {
        Prog__UsageSummary(state, usage, shown, width, m);
        if (!shown) continue;

        f32 mapHeight = floorf(MaxF32(MinF32(height * 0.45f, width), floorf(96.0f * s + 0.5f)));
        u32 hover = Prog__UsageMap(state, usage, width, mapHeight, m);
        Prog__UsageStatus(state, usage, hover, width, m);
        // The folders, as a tree, and the kinds of file, each a list under its column titles; the details that do not fit the width are left out.
        Prog__UsageColumns made = {
            .width = width, .percentWidth = floorf(68.0f * s + 0.5f), .sizeWidth = floorf(76.0f * s + 0.5f), .countWidth = floorf(68.0f * s + 0.5f), .dateWidth = floorf(132.0f * s + 0.5f),
            .chevron = floorf(16.0f * s + 0.5f), .indent = floorf(12.8f * s + 0.5f), .counts = width >= floorf(380.0f * s + 0.5f), .dates = width >= floorf(600.0f * s + 0.5f),
        }, *columns = &made;
        f32 listsHeight = MaxF32(0, height - m->bar - mapHeight - row - 2 * line - 2 * row);
        f32 treeHeight = floorf(listsHeight * 0.6f), typesHeight = listsHeight - treeHeight;
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__UsageTitles(columns, false, m);
        Prog__UsageList(state, usage, columns, false, treeHeight, m);
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__UsageTitles(columns, true, m);
        Prog__UsageList(state, usage, columns, true, typesHeight, m);
    }
}

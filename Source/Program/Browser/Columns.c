// The columns of Details: which show, in what order and how wide.

// The panel's columns: its own once it changes them, else the defaults; This PC has its own, for drives.
function Prog_ColumnSet Prog_PanelColumns(const Prog_State *state)
{
    if (StrIsEqual(state->tab.directory.path, Prog_ThisPC)) {
        return (Prog_ColumnSet){ .count = 6, .kinds = { Prog_ColumnKind_Name, Prog_ColumnKind_Type, Prog_ColumnKind_FileSystem, Prog_ColumnKind_FreeSpace, Prog_ColumnKind_Size,
                                                        Prog_ColumnKind_PercentFull }, .shares = { 0, 0.09f, 0.09f, 0.09f, 0.09f, 0.36f } };
    }
    if (P_IsTrashFolder(state->tab.directory.path)) {
        return (Prog_ColumnSet){ .count = 5, .kinds = { Prog_ColumnKind_Name, Prog_ColumnKind_OriginalLocation, Prog_ColumnKind_Type, Prog_ColumnKind_Size, Prog_ColumnKind_DateDeleted },
                                 .shares = { 0, 0.4f, 0.1f, 0.1f, 0.15f } };
    }
    if (state->tab.columnSet.count) return state->tab.columnSet;
    return (Prog_ColumnSet){ .count = 5, .kinds = { Prog_ColumnKind_Name, Prog_ColumnKind_Type, Prog_ColumnKind_Modified, Prog_ColumnKind_Items, Prog_ColumnKind_Size } };
}

// A kind's share of the row until it is resized; Name takes what the others leave.
function f32 Prog_ColumnShare(Prog_ColumnKind kind)
{
    switch (kind) {
        case Prog_ColumnKind_Name: return 0;
        case Prog_ColumnKind_Size:
        case Prog_ColumnKind_VolumeUsage:
        case Prog_ColumnKind_FolderUsage: return 0.1f;
        default: return 0.15f;
    }
}

// The header menu's changes to the panel's columns: `column` is a place among them, or for ColumnToggle a Prog_ColumnKind;
// a resize carries the new share of the row in millionths as `value`, and a shift its direction.
function void Prog_EditColumns(Prog_State *state, Prog_CommandKind kind, u64 column, u64 value)
{
    if (StrIsEqual(state->tab.directory.path, Prog_ThisPC) || P_IsTrashFolder(state->tab.directory.path)) return;
    Prog_ColumnSet set = Prog_PanelColumns(state);
    Prog_ViewSettings before = Prog_CurrentView(state), kept;
    switch (kind) {
        case Prog_CommandKind_ColumnShiftLeft:
        case Prog_CommandKind_ColumnShiftRight: {
            u64 other = kind == Prog_CommandKind_ColumnShiftLeft ? column - 1 : column + 1;
            if (column >= set.count || other >= set.count) return;
            u8 k = set.kinds[column];
            f32 share = set.shares[column];
            set.kinds[column] = set.kinds[other], set.shares[column] = set.shares[other];
            set.kinds[other] = k, set.shares[other] = share;
        } break;
        case Prog_CommandKind_ColumnMove: {
            if (column >= set.count || value >= set.count || column == value) return;
            u8 k = set.kinds[column];
            f32 share = set.shares[column];
            for (u32 i = (u32)column; i + 1 < set.count; ++i) set.kinds[i] = set.kinds[i + 1], set.shares[i] = set.shares[i + 1];
            for (u32 i = set.count - 1; i > value; --i) set.kinds[i] = set.kinds[i - 1], set.shares[i] = set.shares[i - 1];
            set.kinds[value] = k, set.shares[value] = share;
        } break;
        case Prog_CommandKind_ColumnClose: {
            // Name stays.
            if (column >= set.count || set.kinds[column] == Prog_ColumnKind_Name) return;
            for (u32 i = (u32)column; i + 1 < set.count; ++i) set.kinds[i] = set.kinds[i + 1], set.shares[i] = set.shares[i + 1];
            --set.count;
        } break;
        case Prog_CommandKind_ColumnToggle: {
            if (column >= Prog_FolderColumnKinds || column == Prog_ColumnKind_Name) return;
            u32 at = set.count;
            for (u32 i = 0; i < set.count; ++i) if (set.kinds[i] == column) at = i;
            if (at < set.count) {
                Prog_EditColumns(state, Prog_CommandKind_ColumnClose, at, 0);
                return;
            }
            set.kinds[set.count] = (u8)column;
            set.shares[set.count++] = 0;
        } break;
        case Prog_CommandKind_ColumnResize: {
            if (column >= set.count) return;
            set.shares[column] = UI_Clamp((f32)value / 1e6f, Prog_ColumnShareMin, Prog_ColumnShareMax);
        } break;
        case Prog_CommandKind_ColumnsRestore: set = (Prog_ColumnSet){0}; break;
        default: return;
    }
    state->tab.columnSet = set;
    // A column added from the menu is kept for the folder, which locks its view, while the panel's own view stays as it was.
    if (state->tab.directory.path.length && kind == Prog_CommandKind_ColumnToggle && !Prog_FolderView(state, state->tab.directory.path, &kept)) {
        kept = before;
        kept.columns = set;
        Prog__SetFolderView(state, state->tab.directory.path, &kept);
        Prog__ApplyFolderView(state, state->tab.directory.path);
        state->tab.ownSettings = before;
    }
    if (Prog_ShowsGit(state) && !state->gitPanel.repos.header.count && !state->gitPanel.reposJob) Prog_RequestRepos(state);
}

// The columns' names in the files that keep them.
global const String Prog_ColumnWords[Prog_ColumnKind_Count] = {
    SInit("name"), SInit("type"), SInit("size"), SInit("items"), SInit("created"), SInit("modified"), SInit("accessed"), SInit("volume"), SInit("folder"), SInit("git"), SInit("filesystem"), SInit("free"), SInit("full"), SInit("original"), SInit("deleted"),
};

// `set` as one word: its columns' names, those resized with their share of the row after a colon, between commas; "-" for the defaults.
function String Prog_ColumnsText(Arena *arena, Prog_ColumnSet set)
{
    if (!set.count) return S("-");
    StrBuilder text = {0};
    for (u32 i = 0; i < set.count; ++i) {
        if (i) StrBuildChar(arena, &text, ',');
        StrBuildStr(arena, &text, Prog_ColumnWords[set.kinds[i]]);
        if (set.shares[i] > 0) StrBuildStr(arena, &text, StrFormat(arena, ":%u", (u32)(set.shares[i] * 1e6f + 0.5f)));
    }
    return text.buffer;
}

// The columns of a word Prog_ColumnsText wrote; false, leaving `set` alone, when it is not one.
function b32 Prog_ParseColumns(String word, Prog_ColumnSet *set)
{
    Prog_ColumnSet result = {0};
    if (StrIsEqual(word, S("-"))) {
        *set = result;
        return true;
    }
    for (u64 at = 0; at < word.length;) {
        Index comma = StrIndexChar(StrFrom(word, at), ',', SSF_CountOnFail);
        String part = StrFromTo(word, at, (i64)(at + comma.value));
        at += comma.value + 1;
        Index colon = StrIndexChar(part, ':', SSF_CountOnFail);
        String name = StrFromTo(part, 0, (i64)colon.value), share = StrFrom(part, Min(colon.value + 1, part.length));
        u32 kind = Prog_ColumnKind_Count;
        for (u32 k = 0; k < Prog_ColumnKind_Count; ++k) if (StrIsEqual(name, Prog_ColumnWords[k])) kind = k;
        u64 millionths = 0;
        if (kind == Prog_ColumnKind_Count || result.count >= Prog_ColumnKind_Count || (colon.exists && !Prog_TakeNumber(&share, &millionths))) return false;
        for (u32 i = 0; i < result.count; ++i) if (result.kinds[i] == kind) return false;
        result.kinds[result.count] = (u8)kind;
        result.shares[result.count++] = UI_Clamp((f32)millionths / 1e6f, 0, 0.8f);
    }
    // Name is always there.
    b32 name = false;
    for (u32 i = 0; i < result.count; ++i) name |= result.kinds[i] == Prog_ColumnKind_Name;
    if (!name) return false;
    *set = result;
    return true;
}

function b32 Prog__SameColumns(Prog_ColumnSet a, Prog_ColumnSet b)
{
    if (a.count != b.count) return false;
    for (u32 i = 0; i < a.count; ++i) if (a.kinds[i] != b.kinds[i] || a.shares[i] != b.shares[i]) return false;
    return true;
}

// The sort a column's title selects; the usage columns sort by size, and Git by nothing (Prog_Sort_Count).
global const Prog_Sort Prog_ColumnSort[Prog_ColumnId_Count] = {
    Prog_Sort_Name, Prog_Sort_Type, Prog_Sort_Modified, Prog_Sort_Folders, Prog_Sort_Files, Prog_Sort_Size, Prog_Sort_Created, Prog_Sort_Accessed, Prog_Sort_Size, Prog_Sort_Size,
    Prog_Sort_FileSystem, Prog_Sort_FreeSpace, Prog_Sort_PercentFull, Prog_Sort_Original, Prog_Sort_Deleted, Prog_Sort_Count,
};

global const String Prog_ColumnTitles[Prog_ColumnId_Count] = {
    TrInit("Name"), TrInit("Type"), TrInit("Date Modified"), TrInit("Folders"), TrInit("Files"), TrInit("Size"), TrInit("Date Created"), TrInit("Date Accessed"), TrInit("Folder Usage"), TrInit("Volume Usage"),
    TrInit("File System"), TrInit("Free Space"), TrInit("Percent Full"), TrInit("Original Location"), TrInit("Date Deleted"), TrInit("Git"),
};

// The column before the rows' icons that marks the recents, there only while the folder holds any.
function f32 Prog__RecentGutter(f32 scale) { return floorf(19.2f * scale + 0.5f); }
function b32 Prog__MarksRecents(const Prog_State *state) { return state->options.showRecents && state->tab.directory.recentCount; }

// The panel's columns laid out for rows `room` wide: each its share of it, however narrow,
// Name what the others leave of it rounded down, and the last column the pixels left over.
function Prog_Columns Prog_ColumnsFor(const Prog_State *state, f32 scale, f32 room)
{
    local_persist const Prog_ColumnId ids[Prog_ColumnKind_Count] = {
        Prog_ColumnId_Name, Prog_ColumnId_Type, Prog_ColumnId_Size, Prog_ColumnId_Folders, Prog_ColumnId_Created, Prog_ColumnId_Modified, Prog_ColumnId_Accessed,
        Prog_ColumnId_VolumeUsage, Prog_ColumnId_FolderUsage, Prog_ColumnId_Git, Prog_ColumnId_FileSystem, Prog_ColumnId_FreeSpace, Prog_ColumnId_PercentFull,
        Prog_ColumnId_OriginalLocation, Prog_ColumnId_DateDeleted,
    };
    // This PC's values read from the left, its size too.
    b32 drives = StrIsEqual(state->tab.directory.path, Prog_ThisPC);
    if (room <= 0) room = 918.0f * scale;
    // The shares are of the rows inside their outlines.
    room -= floorf(1.6f * scale + 0.5f);
    if (Prog__MarksRecents(state)) room -= Prog__RecentGutter(scale);
    Prog_ColumnSet set = Prog_PanelColumns(state);
    Prog_Columns result = { .room = room };
    // Shares that add up to more than nine tenths shrink together, so that Name keeps a tenth.
    f32 others = 0;
    for (u32 i = 0; i < set.count; ++i) if (set.kinds[i] != Prog_ColumnKind_Name) others += set.shares[i] > 0 ? set.shares[i] : Prog_ColumnShare((Prog_ColumnKind)set.kinds[i]);
    f32 shrink = others > 0.9f ? 0.9f / others : 1;
    result.shrink = shrink;
    // Too narrow for their values, the least telling columns go first, as none, the others taking their room, until the rest fit theirs;
    // a value cut down to its first characters says nothing.
    local_persist const f32 least[Prog_ColumnKind_Count] = {
        [Prog_ColumnKind_Type] = 90, [Prog_ColumnKind_Size] = 64, [Prog_ColumnKind_Items] = 72, [Prog_ColumnKind_Created] = 120, [Prog_ColumnKind_Modified] = 120,
        [Prog_ColumnKind_Accessed] = 120, [Prog_ColumnKind_VolumeUsage] = 56, [Prog_ColumnKind_FolderUsage] = 56, [Prog_ColumnKind_Git] = 48,
        [Prog_ColumnKind_FileSystem] = 64, [Prog_ColumnKind_FreeSpace] = 72, [Prog_ColumnKind_PercentFull] = 80, [Prog_ColumnKind_OriginalLocation] = 100,
        [Prog_ColumnKind_DateDeleted] = 120,
    };
    local_persist const u8 keep[Prog_ColumnKind_Count] = {
        [Prog_ColumnKind_Name] = UINT8_MAX, [Prog_ColumnKind_PercentFull] = 10, [Prog_ColumnKind_Size] = 9, [Prog_ColumnKind_Modified] = 8, [Prog_ColumnKind_FreeSpace] = 7,
        [Prog_ColumnKind_DateDeleted] = 7, [Prog_ColumnKind_Type] = 6, [Prog_ColumnKind_OriginalLocation] = 6, [Prog_ColumnKind_Items] = 5,
        [Prog_ColumnKind_FileSystem] = 4, [Prog_ColumnKind_Git] = 4, [Prog_ColumnKind_VolumeUsage] = 3, [Prog_ColumnKind_FolderUsage] = 3,
        [Prog_ColumnKind_Created] = 2, [Prog_ColumnKind_Accessed] = 1,
    };
    b8 hidden[Prog_ColumnKind_Count] = {0};
    f32 grow = 1;
    for (;;) {
        f32 kept = 0;
        for (u32 i = 0; i < set.count; ++i) if (!hidden[i] && set.kinds[i] != Prog_ColumnKind_Name) kept += set.shares[i] > 0 ? set.shares[i] : Prog_ColumnShare((Prog_ColumnKind)set.kinds[i]);
        grow = kept > 0 ? others / kept : 1;
        b32 cramped = false;
        u32 drop = UINT32_MAX;
        for (u32 i = 0; i < set.count; ++i) {
            Prog_ColumnKind kind = (Prog_ColumnKind)set.kinds[i];
            if (hidden[i] || kind == Prog_ColumnKind_Name) continue;
            f32 share = (set.shares[i] > 0 ? set.shares[i] : Prog_ColumnShare(kind)) * shrink * grow;
            cramped |= share * room < least[kind] * scale;
            if (drop == UINT32_MAX || keep[kind] < keep[set.kinds[drop]]) drop = i;
        }
        if (!cramped || drop == UINT32_MAX) break;
        hidden[drop] = true;
        result.narrowed = true;
    }
    u32 last = 0;
    for (u32 i = 0; i < set.count; ++i) if (!hidden[i]) last = i;
    for (u32 i = 0; i < set.count; ++i) {
        Prog_ColumnKind kind = (Prog_ColumnKind)set.kinds[i];
        f32 share = (set.shares[i] > 0 ? set.shares[i] : Prog_ColumnShare(kind)) * shrink * grow;
        u32 parts = kind == Prog_ColumnKind_Items ? 2 : 1;
        f32 slot = hidden[i] ? 0 : floorf(share * room + 0.5f);
        for (u32 part = 0; part < parts; ++part) {
            Prog_ColumnId id = (Prog_ColumnId)((u32)ids[kind] + part);
            // Of the slot they share, Folders takes a little more than half and Files the rest.
            f32 folders = hidden[i] ? 0 : floorf(slot * 0.5f + 4.8f * scale + 0.5f);
            f32 width = id == Prog_ColumnId_Name ? floorf((1 - others * shrink) * room) : parts == 1 ? slot : part == 0 ? folders : slot - folders;
            // The last shown takes what the others leave, so that the rows end where the room does.
            if (i == last && part + 1 == parts) {
                f32 used = 0;
                for (u32 c = 0; c < result.count; ++c) used += result.v[c].width;
                width = MaxF32(0, room - used);
            }
            b32 right = (id == Prog_ColumnId_Size && !drives) || id == Prog_ColumnId_FolderUsage || id == Prog_ColumnId_VolumeUsage;
            result.v[result.count++] = (Prog_Column){ Prog_Tr(Prog_ColumnTitles[id]), width, right ? 1.0f : 0, (u8)id, (u8)i, (b8)(part + 1 == parts && i < last && !hidden[i]) };
        }
    }
    return result;
}

// The space inside a details column before and after its title and values; Files sits close after Folders, and sizes keep clear of the row's end.
function f32 Prog__ColumnLeft(u32 column, const Prog_Metrics *m)
{
    return column == Prog_ColumnId_Name ? m->gap : floorf((column == Prog_ColumnId_Files ? 6.4f : 17.6f) * m->scale + 0.5f);
}

function f32 Prog__ColumnRight(u32 column, const Prog_Metrics *m)
{
    return column == Prog_ColumnId_Size ? floorf(16.0f * m->scale + 0.5f) : column == Prog_ColumnId_Folders ? 0 : m->gap;
}

// Sizes the panel's columns marked by fitColumn to their widest value among the items shown and their title, at most 5000 items in.
// ponytail: the first 5000 items only; measure in a job if huge folders need every one.
function void Prog__FitColumns(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m)
{
    u32 fit = state->browser.fitColumn;
    state->browser.fitColumn = 0;
    // A panel narrowed for room has none to fit its columns to, its shares scaled for the ones it shows.
    if (!fit || columns->room <= 0 || columns->narrowed) return;
    f32 widths[Prog_ColumnKind_Count] = {0};
    u64 rows = Min(state->tab.viewCount, (u64)5000);
    for (u32 c = 0; c < columns->count; ++c) {
        const Prog_Column *column = &columns->v[c];
        if (fit != UINT32_MAX && column->place + 1u != fit) continue;
        f32 widest = R_TextWidth(m->font, column->title) + floorf(m->line * 0.6f);
        for (u64 r = 0; r < rows; ++r) {
            String values[Prog_ColumnId_Count];
            Prog__EntryValues(state, &state->tab.directory.entries[state->tab.view[r]], values);
            widest = MaxF32(widest, R_TextWidth(m->detail, values[column->id]));
        }
        widths[column->place] += widest + Prog__ColumnLeft(column->id, m) + Prog__ColumnRight(column->id, m) + (column->lineAfter ? m->separator : 0);
    }
    Prog_ColumnSet set = Prog_PanelColumns(state);
    for (u32 i = 0; i < set.count; ++i) {
        if (widths[i] <= 0 || set.kinds[i] == Prog_ColumnKind_Name) continue;
        Prog_QueueCommand(state, Prog_CommandKind_ColumnResize, i, 0, 0)->target = (u64)(widths[i] / columns->room * 1e6f);
    }
}

// The header as it is laid out. A title dragged along it takes its column with it, as a tab along the strip: the others slide aside to make room
// where it would go, and close up behind it; let go, it goes there. A place is a column, Folders and Files together, and Name stays where it is.
typedef struct Prog__HeaderLayout {
    const Prog_Columns *columns;
    UI_Block *header;
    f32 base;                                        // the room before the first, for the recents' marks
    u32 places;
    f32 placeWidth[Prog_ColumnKind_Count];
    f32 target[Prog_ColumnKind_Count];               // where each place starts, or is to while a title is dragged
    f32 inside[Prog_ColumnKind_Count];               // how far into its place the next column built in it starts
    b32 fixed;                                       // every column has a width of its own
    u32 dragged;                                     // the place dragged, UINT32_MAX without one
    f32 dragX;                                       // where it is held
    b32 dropped;                                     // let go just now
    b32 sliding;                                     // the cells float, on their way to their targets
    u32 sizeArrow;                                   // the column with the arrow of a sort by size
    f32 ends[Prog_ColumnKind_Count + 1], x0;         // where each column ended in the last layout, and where the first started
} Prog__HeaderLayout;

// Where the title being dragged is held, `layout->dragX`, and where the others go meanwhile. Let go, it goes to its place.
function void Prog__HeaderDrag(Prog_State *state, Prog__HeaderLayout *layout, const Prog_Metrics *m)
{
    // Where it is held, kept off the header's ends, and the place among the others its middle is nearest.
    f32 total = 0;
    for (u32 p = 0; p < layout->places; ++p) total += layout->placeWidth[p];
    layout->dragX = UI_Clamp(UI->mouse.x - layout->header->rect.x0 - m->inset - layout->base - state->panel.columnGrab, 0, MaxF32(0, total - layout->placeWidth[layout->dragged]));
    f32 middle = layout->dragX + layout->placeWidth[layout->dragged] * 0.5f, x = 0;
    u32 at = 0;
    for (u32 p = 0; p < layout->places; ++p) {
        if (p == layout->dragged) continue;
        if (x + layout->placeWidth[p] * 0.5f < middle) ++at;
        x += layout->placeWidth[p];
    }
    state->panel.columnDropAt = at;
    x = 0;
    u32 other = 0;
    for (u32 p = 0; p < layout->places; ++p) {
        if (p == layout->dragged) continue;
        if (other++ == at) layout->target[layout->dragged] = x, x += layout->placeWidth[layout->dragged];
        layout->target[p] = x;
        x += layout->placeWidth[p];
    }
    if (at == other) layout->target[layout->dragged] = x;
    // Let go: it slides there from where it was held.
    if (UI->activeKey != state->panel.columnDragKey) {
        if (at != layout->dragged) Prog_QueueCommand(state, Prog_CommandKind_ColumnMove, layout->dragged, 0, 0)->target = at;
        state->panel.columnDrag = 0;
        state->panel.columnSlideUntil = UI->nowMicroseconds + Prog_Microseconds(Prog_Motion_ColumnSlide);
        layout->dragX = layout->target[layout->dragged];
        layout->dropped = true;
    }
}

// The box over the icons' column, which selects everything and is checked once everything is.
function void Prog__HeaderSelectAll(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 box = floorf(16.0f * m->scale + 0.5f);
    b32 all = state->tab.viewCount && state->tab.selectedCount == state->tab.viewCount;
    UI_Key boxKey = UI_KeyFromStr(0, S("Header/SelectAll"));
    b32 boxHot = UI->hotKey == boxKey;
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(7.2f * m->scale + 0.5f), floorf((m->row - box) * 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(box));
    UI_SetNextPrefHeight(UI_Pixels(box));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextFont(m->icons);
    UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = all ? theme->text : boxHot ? theme->textDim : theme->tabBorder, .text = theme->text });
    UI_SetNextText(Icon_Check);
    UI_Block *selectAll = UI_AddBlockFromKey(boxKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_DrawBorder | (all ? UI_Flag_DrawBackground | UI_Flag_DrawText : 0));
    UI_Interaction toggle = UI_InteractionFromBlock(selectAll);
    if (toggle.clicked && !state->panel.loading) Prog_QueueCommand(state, Prog_CommandKind_ToggleSelectAll, 0, 0, toggle.clickOrder);
}

// A column's title in its `cell`, with its sort arrow where the list is `sorted` by it, the Type column's funnel, and the line after it. `hot`, the
// pointer is over it.
function void Prog__HeaderTitle(Prog_State *state, const Prog_Column *column, UI_Block *cell, b32 sorted, b32 hot, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 id = column->id;
    b32 name = id == Prog_ColumnId_Name;
    f32 left = Prog__ColumnLeft(id, m), right = Prog__ColumnRight(id, m), line = column->lineAfter ? m->separator : 0;
    if (name) {
        Prog_Spacer(UI_Pixels(m->iconSlot - m->gap), UI_Pixels(m->row));
    }
    // Over the icons' column, but not in the inspector's list.
    if (name && !state->panels[state->currentPanel].inspectorOf) Prog__HeaderSelectAll(state, m);
    R_Color color = sorted || hot ? theme->text : theme->textDim;
    // Titles start at the left even over right-aligned values, and end in an ellipsis where the column is too narrow; the sort arrow sits at the column's end.
    // The Type column's funnel opens the Types popup, at the column's end after any sort arrow.
    b32 funnel = id == Prog_ColumnId_Type && !state->panels[state->currentPanel].inspectorOf;
    f32 arrow = sorted ? floorf(m->line * 0.6f) : 0, funnelSlot = funnel ? floorf(24.0f * m->scale + 0.5f) : 0, funnelGap = funnel ? floorf(8.8f * m->scale + 0.5f) : 0;
    f32 room = column->width > 0 ? column->width - left - right - line - arrow - funnelSlot - funnelGap : 0;
    Prog_LabelPadded(room > 0 ? Prog_Ellipsize(&state->frameArena, m->font, column->title, room) : column->title, UI_Flex(), m->row, left, sorted || funnel ? 0 : right, color, 0);
    if (sorted) Prog_SortArrow(state->tab.descending, arrow, m->row, theme->textDim, m);
    if (sorted && !funnel) Prog_Spacer(UI_Pixels(MaxF32(right, floorf(12.0f * m->scale + 0.5f))), UI_Pixels(m->row));
    if (funnel) {
        Prog__TypesFunnel(state, funnelSlot, m);
        Prog_Spacer(UI_Pixels(funnelGap), UI_Pixels(m->row));
        if (state->currentPanel == state->activePanel) state->browser.typesAnchor = cell->rect;
    }
    // The line starts the next column, so that it sits on the boundary.
    if (line > 0) {
        f32 tall = floorf(m->line * 1.15f + 0.5f);
        UI_SetNextFloatingOffset((UI_Vec2){ column->width > 0 ? column->width : cell->rect.x1 - cell->rect.x0, floorf((m->row - tall) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(line));
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextCornerRadius(line * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    // While folder totals are being counted, the columns they fill show a spinner at their right end.
    const Prog_Icon *spinner = state->panel.measureJob && (id == Prog_ColumnId_Files || id == Prog_ColumnId_Size) ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
    if (spinner) {
        f32 slot = m->line + m->gap;
        UI_SetNextFloatingOffset((UI_Vec2){ cell->rect.x1 - cell->rect.x0 - slot - (column->lineAfter ? m->separator + m->gap : 0), 0 });
        UI_SetNextPrefWidth(UI_Pixels(slot));
        UI_SetNextPrefHeight(UI_Pixels(m->row));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextImage(spinner->texture, spinner->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, theme->icon);
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
    }
}

// The cell of the column `c`, `held` while its title is dragged: a click sorts by it, a drag moves it, a right click opens its menu and a middle one
// closes it.
function void Prog__HeaderCell(Prog_State *state, Prog__HeaderLayout *layout, u32 c, b32 held, const Prog_Metrics *m)
{
    const Prog_Column *column = &layout->columns->v[c];
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 id = column->id;
    Prog_Sort sort = Prog_ColumnSort[id];
    b32 sorted = sort < Prog_Sort_Count && state->tab.sort == sort && (sort != Prog_Sort_Size || id == layout->sizeArrow);
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Header/%S", column->title));
    b32 sortable = sort < Prog_Sort_Count && !state->panel.loading;
    // Not while an edge or another title is dragged across it.
    b32 hot = UI->hotKey == key && sortable && (!UI->activeKey || UI->activeKey == key);
    b32 movable = id != Prog_ColumnId_Name && layout->fixed && !layout->columns->narrowed;
    UI_SetNextPrefWidth(column->width > 0 ? UI_Pixels(column->width) : UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    if (layout->sliding) {
        f32 x = held ? layout->dragX : UI_Slide(UI_KeyFromStr(0, StrFormat(&state->frameArena, "HeaderSlide/%" PRIu64 "/%S", Prog_PanelId(state), column->title)), layout->target[column->place],
                                       Prog_SlideCap(m) * 4);
        // The held one keeps its slide where it is held, for the slide to its place once let go.
        if (held) UI_Slide(UI_KeyFromStr(0, StrFormat(&state->frameArena, "HeaderSlide/%" PRIu64 "/%S", Prog_PanelId(state), column->title)), layout->dragX, 1e9f);
        UI_SetNextFloatingOffset((UI_Vec2){ floorf(layout->base + x + layout->inside[column->place] + 0.5f), 0 });
        layout->inside[column->place] += column->width;
    }
    if (held) {
        // Washed as a hovered tab, but solid, so that the titles it passes over do not show through.
        R_Color under = theme->background, wash = theme->selection;
        f32 a = wash.a * theme->hoverAmount.r;
        R_Color solid = { under.r + (wash.r - under.r) * a, under.g + (wash.g - under.g) * a, under.b + (wash.b - under.b) * a, 1 };
        UI_SetNextCornerRadius(floorf(4.0f * m->scale + 0.5f));
        UI_SetNextColors((UI_Colors){ .background = under.a >= 1 ? solid : wash });
    }
    UI_Block *cell = UI_AddBlockFromKey(key, UI_Flag_RightMouseClickable | UI_Flag_MiddleMouseClickable | (sortable || movable ? UI_Flag_LeftMouseClickable : 0) |
                                                 (layout->sliding ? UI_Flag_Floating : 0) | (held ? UI_Flag_DrawBackground : 0));
    layout->ends[c] = cell->rect.x1;
    if (c == 0) layout->x0 = cell->rect.x0;
    UI_Interaction interaction = UI_InteractionFromBlock(cell);
    if (movable && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->panel.columnDrag) {
        state->panel.columnDrag = column->place + 1;
        state->panel.columnDragKey = key;
        f32 placeX = 0;
        for (u32 p = 0; p < column->place; ++p) placeX += layout->placeWidth[p];
        state->panel.columnGrab = UI->mouse.x - layout->header->rect.x0 - m->inset - layout->base - placeX;
        state->panel.columnDropAt = column->place;
    }
    if (interaction.clicked && interaction.button == MouseButton_Left && sortable && !layout->dropped && !state->panel.columnDrag) {
        Prog_QueueCommand(state, Prog_CommandKind_Sort, (u64)sort, 0, interaction.clickOrder);
    }
    // A right click opens the header's menu for the column; a middle click closes it.
    // It opens at the pointer across, and down from the header's top whatever the pointer's height.
    if (interaction.pressed && interaction.button == MouseButton_Right) {
        Prog_QueueCommand(state, Prog_CommandKind_ColumnMenu, column->place, 0, interaction.pressOrder)->at = (UI_Vec2){ UI->mouse.x, cell->rect.y0 + floorf(4.8f * m->scale + 0.5f) };
    }
    if (interaction.clicked && interaction.button == MouseButton_Middle) Prog_QueueCommand(state, Prog_CommandKind_ColumnClose, column->place, 0, interaction.clickOrder);
    UI_Parent(cell) Prog__HeaderTitle(state, column, cell, sorted, hot, m);
}

// Follows the pointer with the edge after the column `c`: the columns on either side of it trade width, so that the rest stay where they are, and
// after Name the column after it alone changes, Name taking what is left as always.
function void Prog__HeaderResize(Prog_State *state, const Prog__HeaderLayout *layout, u32 c, const Prog_Metrics *m)
{
    const Prog_Column *column = &layout->columns->v[c];
    u32 before = column->place, after = column->place + 1u;
    b32 afterName = column->id == Prog_ColumnId_Name;
    // From where this frame's widths put the edge, which last frame's layout does not know of while a resize is under way.
    f32 edgeX = layout->x0;
    for (u32 k = 0; k <= c; ++k) edgeX += layout->columns->v[k].width;
    f32 delta = UI->mouse.x - edgeX;
    // Each keeps a little width and at most the most a share may be, the limits a resize keeps it to, so that the two trade
    // exactly; and Name, which gives what the column after it takes, room for a name.
    f32 scale = layout->columns->room * (layout->columns->shrink > 0 ? layout->columns->shrink : 1);
    // A column keeps room for its title, and Items for both of its, of which Folders takes a little more than half.
    f32 titled[2] = {0};
    u32 sides[2] = { before, after };
    for (u32 side = 0; side < 2; ++side) {
        f32 widest = 0;
        u32 parts = 0;
        for (u32 k = 0; k < layout->columns->count; ++k) {
            if (layout->columns->v[k].place != sides[side]) continue;
            u32 id = layout->columns->v[k].id;
            widest = MaxF32(widest, Prog__ColumnLeft(id, m) + Prog__ColumnRight(id, m) + R_TextWidth(m->font, layout->columns->v[k].title));
            ++parts;
        }
        titled[side] = parts > 1 ? (widest + floorf(4.8f * m->scale + 0.5f)) * (f32)parts : widest;
    }
    f32 low = MaxF32(floorf(24.0f * m->scale + 0.5f), ceilf(Prog_ColumnShareMin * scale)), high = floorf(Prog_ColumnShareMax * scale);
    f32 lowBefore = MaxF32(low, ceilf(titled[0])), lowAfter = MaxF32(low, ceilf(titled[1]));
    f32 nameWidth = 0;
    for (u32 k = 0; k < layout->columns->count; ++k) if (layout->columns->v[k].id == Prog_ColumnId_Name) nameWidth = layout->columns->v[k].width;
    // A column narrower than that already, as one sized before, may grow but not shrink further.
    f32 shrinkBefore = afterName ? nameWidth - floorf(160.0f * m->scale + 0.5f) : layout->placeWidth[before] - lowBefore;
    f32 lower = MaxF32(layout->placeWidth[after] - high, -MaxF32(0, shrinkBefore)), upper = MaxF32(0, layout->placeWidth[after] - lowAfter);
    if (!afterName) upper = MinF32(upper, high - layout->placeWidth[before]);
    delta = upper >= lower ? UI_Clamp(delta, lower, upper) : 0;
    // The shares trade what the edge moved, so that their sum, which places the rest, stays as it was; the last column's width is
    // what is left over rather than its share, so widths would not keep it.
    Prog_ColumnSet set = Prog_PanelColumns(state);
    f32 moved = delta / scale;
    for (u32 side = afterName ? 1 : 0; side < 2; ++side) {
        u32 place = side ? after : before;
        if (place >= set.count) continue;
        f32 share = set.shares[place] > 0 ? set.shares[place] : Prog_ColumnShare((Prog_ColumnKind)set.kinds[place]);
        Prog_QueueCommand(state, Prog_CommandKind_ColumnResize, place, 0, 0)->target = (u64)((side ? share - moved : share + moved) * 1e6f + 0.5f);
    }
}

function void Prog_Header(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m)
{
    Prog__HeaderLayout made = { .columns = columns, .fixed = true }, *layout = &made;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__FitColumns(state, columns, m);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
    layout->header = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, theme->background, 0);
    state->panels[state->currentPanel].listHeader = m->row;
    layout->base = Prog__MarksRecents(state) ? Prog__RecentGutter(m->scale) : 0;
    for (u32 c = 0; c < columns->count; ++c) {
        layout->places = Max(layout->places, columns->v[c].place + 1u);
        layout->placeWidth[columns->v[c].place] += columns->v[c].width;
        layout->fixed &= columns->v[c].width > 0;
    }
    layout->dragged = state->panel.columnDrag && layout->fixed ? state->panel.columnDrag - 1 : UINT32_MAX;
    if (layout->dragged >= layout->places) layout->dragged = UINT32_MAX, state->panel.columnDrag = 0;
    if (layout->dragged != UINT32_MAX) {
        Prog__HeaderDrag(state, layout, m);
    } else {
        for (u32 p = 1; p < layout->places; ++p) layout->target[p] = layout->target[p - 1] + layout->placeWidth[p - 1];
    }
    layout->sliding = layout->fixed && (state->panel.columnDrag || UI->nowMicroseconds < state->panel.columnSlideUntil);
    // A sort by size shows its arrow on the Size column, else on the first usage column shown, which sort the same.
    layout->sizeArrow = Prog_ColumnId_Count;
    for (u32 c = 0; c < columns->count; ++c) {
        u32 id = columns->v[c].id;
        if (id == Prog_ColumnId_Size || (layout->sizeArrow == Prog_ColumnId_Count && Prog_ColumnSort[id] == Prog_Sort_Size)) layout->sizeArrow = id;
    }
    UI_Parent(layout->header) {
        if (Prog__MarksRecents(state)) Prog_Spacer(UI_Pixels(layout->base), UI_Pixels(m->row));
        // The held column is built last, over the others.
        for (u32 pass = 0; pass < 2; ++pass) for (u32 c = 0; c < columns->count; ++c) {
            const Prog_Column *column = &columns->v[c];
            b32 held = state->panel.columnDrag && column->place == layout->dragged;
            if (held != (pass == 1) || (columns->narrowed && column->id != Prog_ColumnId_Name && column->width <= 0)) continue;
            Prog__HeaderCell(state, layout, c, held, m);
        }
        // The edges between columns drag to resize them.
        f32 grip = floorf(8.0f * m->scale + 0.5f);
        for (u32 c = 0; c + 1 < columns->count && !layout->sliding && !columns->narrowed; ++c) {
            const Prog_Column *column = &columns->v[c];
            if (!column->lineAfter || layout->ends[c] <= layout->x0) continue;
            UI_SetNextFloatingOffset((UI_Vec2){ layout->ends[c] - layout->x0 - grip * 0.5f, 0 });
            UI_SetNextPrefWidth(UI_Pixels(grip));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_Block *edge = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "HeaderEdge/%u", c)), UI_Flag_Floating | UI_Flag_LeftMouseClickable);
            UI_Interaction drag = UI_InteractionFromBlock(edge);
            if (drag.hot || drag.active) state->cursor = PlatformCursor_ResizeHorizontal;
            if (!drag.active || !drag.isDragging) continue;
            Prog__HeaderResize(state, layout, c, m);
        }
    }
}

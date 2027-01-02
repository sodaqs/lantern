// The listing as rows and as lines of names, with its groups' headings.

// A grouped list's heading: its name and how many items it has, before a line, which a press folds the group away or shows again.
function void Prog__GroupHeading(Prog_State *state, UI_Key seed, u32 index, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_ListGroup *group = &state->tab.groups[index];
    UI_Key key = UI_KeyFromStr(seed, group->label);
    b32 hot = UI->hotKey == key && !state->panel.loading && !state->browser.tabDrag;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, m->gap, 0 });
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextColors((UI_Colors){ .background = theme->alternateRow });
    UI_Block *heading = UI_AddBlockFromKey(key, (!state->panel.loading ? UI_Flag_LeftMouseClickable : 0) | (hot ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(heading);
    if (interaction.clicked && interaction.button == MouseButton_Left) Prog_QueueCommand(state, Prog_CommandKind_GroupToggle, index, 0, interaction.clickOrder);
    UI_Parent(heading) {
        R_Color color = hot ? theme->text : theme->textHeading;
        // Folded as soon as it is clicked, while its items ease shut.
        Prog_IconBlock(Prog_FoldGlyph(key, !Prog__GroupFolded(state, group->label) || !group->total), m->iconSlot, height, color, 0.5f, m);
        Prog_Label(Prog_Tr(group->label), UI_TextContent(), height, 0, color, 0);
        Prog_Label(StrFormat(&state->frameArena, "%" PRIu64, group->total), UI_TextContent(), height, m->gap, theme->textDim, 0);
        UI_Block *rule = Prog_Box(UI_Flex(), UI_Pixels(height), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(rule) {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->stroke));
            UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
            UI_AddBlock(UI_Flag_DrawBackground);
        }
    }
}

// A list as it is laid out: the grid its items are in, where its groups go, and the part of its content near the viewport, which alone gets
// blocks. Heights are from the top of its content.
typedef struct Prog__ListLayout {
    const Prog_Columns *columns;
    UI_Block *list;
    Prog_View view;
    f32 width, inner;       // the list's, and that without the room at its sides
    u64 perLine;
    UI_Vec2 pitch;          // from one cell, or line, to the next
    R_Rect item;            // where the item is in its cell
    f32 iconSize;
    b32 gliding;            // items ease to their places in a new layout
    Prog_ListGroup *groups;
    u32 groupCount;
    Prog_ListGroup whole;   // the only one of a list without groups
    f32 heading, contentHeight;
    u32 easeGroup;          // the group easing open or shut, or UINT32_MAX, and how tall it shows
    f32 easeShown;
    f32 viewFrom, viewTo;
    u64 treeRow, treeNew;   // the tree's folder easing open or shut, or UINT64_MAX, and how many items under it are in its clip
    f32 treeShift, treeOpen;
    b32 folding;
    UI_Key directoryKey;
    UI_Key marqueeFrom;     // the item whose drag starts a box
    f32 drawn;              // how far down the blocks so far reach; spacers fill what they skip
} Prog__ListLayout;

// The rename a slow click asked for, unless another press came, the listing changed or the item is no longer the one focused.
function void Prog__ListRename(Prog_State *state)
{
    if (state->browser.listRenameAt && state->browser.listRenamePanel == Prog_PanelId(state)) {
        b32 stale = UI->lastPressTime != state->browser.listRenamePress || state->panel.listing != state->browser.listRenameListing || state->files.renaming ||
                    !state->tab.hasFocus || state->tab.focusedRow != state->browser.listRenameRow;
        if (stale) {
            state->browser.listRenameAt = 0;
        } else if (UI->nowMicroseconds >= state->browser.listRenameAt) {
            Prog_QueueCommand(state, Prog_CommandKind_Rename, 0, 0, 0);
            state->browser.listRenameAt = 0;
        } else {
            UI_KeepAnimating();
        }
    }
}

// What presses on `list` do beside its items.
function void Prog__ListPresses(Prog_State *state, const UI_Block *list, UI_Interaction interaction)
{
    // A box drawn from the empty space leaves it the marquee's block, which only that drag's release is kept from clicking.
    if (interaction.pressed && state->panel.marqueeKey == list->key) state->panel.marqueeKey = 0;
    if (interaction.pressed && interaction.button == MouseButton_Right) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuAt, UINT64_MAX, interaction.pressCount, interaction.pressOrder);
    }
    // A plain click on the empty space around the items clears the selection.
    if (state->options.doubleClickToParent && interaction.clicked && interaction.button == MouseButton_Left && interaction.pressCount == 2) {
        Prog_QueueCommand(state, Prog_CommandKind_Up, 0, 0, interaction.clickOrder);
    }
    if (interaction.clicked && interaction.button == MouseButton_Left && !interaction.mods && state->panel.marqueeKey != list->key) {
        state->panel.marqueeBox = (R_Rect){0};
        Prog_QueueCommand(state, Prog_CommandKind_MarqueeStart, 0, 0, interaction.clickOrder);
        Prog_QueueCommand(state, Prog_CommandKind_MarqueeSelect, 0, 0, interaction.clickOrder);
    }
    if (state->panel.marquee && UI->activeKey != state->panel.marqueeKey) state->panel.marquee = false;
}

// The grid: one item per line in Details and List, and as many cells as fit across in Columns and the icon views, stretched to fill the line.
// Miller columns list the panel's folder by name.
function void Prog__ListGrid(Prog_State *state, Prog__ListLayout *layout, const Prog_Metrics *m)
{
    layout->view = state->panel.miller ? Prog_View_List : Prog_ZoomView(state->tab.zoom);
    layout->width = MaxF32(1, layout->list->rect.x1 - layout->list->rect.x0);
    layout->inner = MaxF32(1, layout->width - 2 * m->inset - (state->panel.listScrolls ? Prog_ScrollGutter(m) : 0));
    layout->perLine = 1;
    layout->pitch = (UI_Vec2){ layout->width, m->row };
    layout->item = (R_Rect){ 0, 0, layout->width, m->row };
    if (layout->view == Prog_View_Columns) {
        layout->perLine = Max((u64)1, (u64)(layout->inner / floorf(m->line * 25.0f)));
        layout->pitch.x = floorf(layout->inner / (f32)layout->perLine);
        f32 top = floorf(4.8f * m->scale + 0.5f);
        layout->item = (R_Rect){ m->inset, top, m->inset + layout->pitch.x - floorf(21.6f * m->scale + 0.5f), top + m->row };
    } else if (layout->view == Prog_View_Icons) {
        layout->iconSize = Prog__ZoomIconSize(state->tab.zoom, m->scale);
        layout->perLine = Max((u64)1, (u64)(layout->inner / (layout->iconSize + floorf(30.0f * m->scale))));
        // This PC's drives are taller, for their fullness bars, and the other items for the lines of a long name past the first.
        b32 drives = StrIsEqual(state->tab.directory.path, Prog_ThisPC);
        f32 extra = drives ? Prog__DriveCellExtra(layout->iconSize, m) : (Prog_IconNameLines - 1) * m->line;
        layout->pitch = (UI_Vec2){ floorf(layout->inner / (f32)layout->perLine), layout->iconSize + floorf(77.0f * m->scale) + extra };
        // Each cell starts at its slot's left edge.
        f32 gap = floorf(7.0f * m->scale), top = floorf(4.8f * m->scale + 0.5f);
        layout->item = (R_Rect){ m->inset, top, m->inset + layout->pitch.x - 2 * gap, floorf(8.0f * m->scale) + layout->iconSize + floorf(53.0f * m->scale) + extra };
    }
    // A new layout, from a zoom step or a narrower panel, lets the items glide from where they were for a moment.
    if (layout->perLine != state->panel.gridColumns || layout->pitch.x != state->panel.gridPitch.x || layout->pitch.y != state->panel.gridPitch.y) state->browser.gridMoveTime = UI->nowMicroseconds;
    layout->gliding = UI->animate && UI->nowMicroseconds - Min(state->browser.gridMoveTime, UI->nowMicroseconds) < 500000;
    state->panel.gridColumns = layout->perLine;
    state->panel.gridPitch = layout->pitch;
    state->panel.gridItem = layout->item;
}

// Places the groups: a grouped list runs them one after another, each a heading and then the lines of its items; a list without groups is one
// group without a heading.
function void Prog__ListGroups(Prog_State *state, Prog__ListLayout *layout, const Prog_Metrics *m)
{
    layout->whole = (Prog_ListGroup){ .count = state->tab.viewCount, .total = state->tab.viewCount };
    layout->groups = state->tab.groupCount ? state->tab.groups : &layout->whole;
    layout->groupCount = Max(state->tab.groupCount, 1u);
    layout->heading = state->tab.groupCount ? floorf(m->row * 1.4f + 0.5f) : 0, layout->contentHeight = 0;
    state->panel.groupHeading = layout->heading;
    // A group whose heading was clicked eases its items open or shut, as the sidebar's groups do: `easeShown` of their height shows, in a
    // clip, and the groups after it move up by what is hidden. A long one eases over no more than the list's height.
    layout->easeGroup = UINT32_MAX;
    if (state->browser.groupEaseStart && state->browser.groupEasePanel == Prog_PanelId(state)) {
        b32 shutting = state->browser.groupEaseFolding;
        f32 since = (f32)(UI->nowMicroseconds - Min(state->browser.groupEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        if (!UI->animate || state->browser.groupEaseIndex >= state->tab.groupCount) eased = 1;
        if (eased > 0.999f) {
            eased = 1;
            // One folded up stays shut until the view without its items comes.
            if (shutting && !state->browser.groupEaseSettling) Prog_QueueCommand(state, Prog_CommandKind_GroupFoldSettle, 0, 0, 0);
            state->browser.groupEaseSettling = true;
            if (!shutting) state->browser.groupEaseStart = 0;
        } else {
            UI_KeepAnimating();
        }
        if (state->browser.groupEaseStart && state->browser.groupEaseIndex < layout->groupCount) {
            layout->easeGroup = state->browser.groupEaseIndex;
            f32 body = (f32)((layout->groups[layout->easeGroup].count + layout->perLine - 1) / layout->perLine) * layout->pitch.y;
            f32 eases = MinF32(body, layout->list->rect.y1 - layout->list->rect.y0 + layout->pitch.y);
            layout->easeShown = floorf(eases * (shutting ? 1 - eased : eased) + 0.5f);
        }
    }
    for (u32 g = 0; g < layout->groupCount; ++g) {
        layout->groups[g].top = layout->contentHeight;
        layout->contentHeight += layout->heading + (g == layout->easeGroup ? layout->easeShown : (f32)((layout->groups[g].count + layout->perLine - 1) / layout->perLine) * layout->pitch.y);
    }
}

// Scrolls to the focused item where that was asked for, and finds the part of the content near the viewport, which alone gets blocks.
function void Prog__ListScroll(Prog_State *state, Prog__ListLayout *layout, b32 snap)
{
    state->panel.pageRows = (u64)(Max(0.0f, layout->list->rect.y1 - layout->list->rect.y0) / layout->pitch.y);
    // Before its first layout the list has no height to reveal anything in. A reveal goes on while the list's height changes after it, as an
    // inspector opening below it shrinks it, which the last layout's height does not know of yet.
    f32 listHeight = Max(0.0f, layout->list->rect.y1 - layout->list->rect.y0);
    b32 resized = state->panel.revealHeight > 0 && state->panel.revealHeight != listHeight;
    if ((state->panel.revealFocus || resized) && state->tab.hasFocus && listHeight > 0) {
        u64 position = Prog_ViewPosition(state, state->tab.focusedRow);
        if (position == UINT64_MAX) position = 0;
        // An item in its group's first line comes into sight with the heading.
        const Prog_ListGroup *group = &layout->groups[state->tab.groupCount ? Prog_GroupAt(state, position) : 0];
        u64 line = (position - Min(position, group->start)) / layout->perLine;
        f32 bottom = group->top + layout->heading + (f32)(line + 1) * layout->pitch.y, top = line ? bottom - layout->pitch.y : group->top;
        // Center Camera puts its line in the middle.
        if (state->panel.centerFocus) layout->list->scrollOffset.y = Max(0.0f, bottom - layout->pitch.y * 0.5f - listHeight * 0.5f);
        else if (top < layout->list->scrollOffset.y) layout->list->scrollOffset.y = top;
        else if (bottom > layout->list->scrollOffset.y + listHeight) layout->list->scrollOffset.y = Max(0.0f, bottom - listHeight);
        state->panel.revealFocus = state->panel.centerFocus = false;
        state->panel.revealHeight = listHeight;
        UI_KeepAnimating();
    } else {
        state->panel.revealHeight = 0;
    }
    if (snap || !UI->animate) layout->list->scrollShown = layout->list->scrollOffset;
    UI_LimitScrollEase(layout->list);
    // Only lines near the viewport get blocks; spacers stand in for the rest. While scrolling eases, both ends of the way are covered.
    f32 scrollFrom = MinF32(layout->list->scrollOffset.y, layout->list->scrollShown.y), scrollTo = MaxF32(layout->list->scrollOffset.y, layout->list->scrollShown.y);
    f32 visibleHeight = Max(layout->pitch.y, UI->root->rect.y1 - UI->root->rect.y0) + (scrollTo - scrollFrom);
    layout->viewFrom = MaxF32(0, scrollFrom) - 2 * layout->pitch.y;
    layout->viewTo = MaxF32(0, scrollFrom) + visibleHeight + 4 * layout->pitch.y;
}

// A tree's folder unfolding opens as the sidebar's groups do, easing: a clip under it grows over its items, pushing the rows after them
// down; one folding up lets the rows after it rise into its place. The rows after it are drawn `treeShift` from their places, and the
// clip is `treeOpen` tall. A long one eases over no more than the list's height, past which the rows after it are out of sight anyway.
function void Prog__ListTreeEase(Prog_State *state, Prog__ListLayout *layout)
{
    layout->treeRow = UINT64_MAX;
    layout->folding = state->browser.treeEaseFolding && state->browser.treeEasePanel == Prog_PanelId(state);
    if (state->browser.treeEaseStart && state->browser.treeEasePanel == Prog_PanelId(state) && (layout->perLine != 1 || layout->view == Prog_View_Columns || layout->heading > 0 || !UI->animate ||
                                                                                   state->browser.treeEaseRow >= state->tab.viewCount)) {
        state->browser.treeEaseStart = 0;
        if (layout->folding && !state->browser.treeEaseRelisted) Prog_QueueCommand(state, Prog_CommandKind_Refresh, 0, 0, 0);
        state->browser.treeEaseFolding = false;
    } else if (state->browser.treeEaseStart && state->browser.treeEasePanel == Prog_PanelId(state)) {
        f32 since = (f32)(UI->nowMicroseconds - Min(state->browser.treeEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        // A folder folded up is listed again once its rows are shut, and stays shut until that listing comes.
        if (layout->folding && eased > 0.999f) {
            eased = 1;
            if (!state->browser.treeEaseRelisted) Prog_QueueCommand(state, Prog_CommandKind_Refresh, 0, 0, 0);
            state->browser.treeEaseRelisted = true;
        }
        if (!layout->folding && eased > 0.999f) {
            state->browser.treeEaseStart = 0;
        } else {
            if (eased < 1) UI_KeepAnimating();
            layout->treeRow = state->browser.treeEaseRow;
            layout->treeNew = state->browser.treeEaseOpening || layout->folding ? Min(state->browser.treeEaseRows, state->tab.viewCount - layout->treeRow - 1) : 0;
            f32 total = (f32)state->browser.treeEaseRows * layout->pitch.y, eases = MinF32(total, layout->list->rect.y1 - layout->list->rect.y0 + layout->pitch.y);
            layout->treeOpen = floorf(eases * (layout->folding ? 1 - eased : eased) + 0.5f);
            layout->treeShift = state->browser.treeEaseOpening || layout->folding ? layout->treeOpen - total : floorf(eases * (1 - eased) + 0.5f);
        }
    }
}

// The new items of a tree's folder unfolding, in a clip from its bottom edge, `top`, as tall as they have come out.
function void Prog__ListTreeItems(Prog_State *state, const Prog__ListLayout *layout, f32 top, const Prog_Metrics *m)
{
    u64 shownFrom = (u64)MaxF32(0, (layout->viewFrom - top) / layout->pitch.y);
    u64 shownTo = Min(layout->treeNew, (u64)MaxF32(0, (MinF32(layout->viewTo, top + layout->treeOpen) - top) / layout->pitch.y) + 1);
    UI_SetNextFloatingOffset((UI_Vec2){ 0, top - layout->list->scrollShown.y });
    UI_SetNextPrefWidth(UI_Pixels(layout->inner));
    UI_SetNextPrefHeight(UI_Pixels(layout->treeOpen));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, (f32)shownFrom * layout->pitch.y, 0, 0 });
    UI_Block *opening = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(opening) for (u64 n = shownFrom; n < shownTo; ++n) {
        u64 at = layout->treeRow + 1 + n, nested = state->tab.view[at];
        Prog__Row(state, nested, at, UI_KeyFromStr(layout->directoryKey, state->tab.directory.entries[nested].file.name), layout->columns, layout->view == Prog_View_List, m);
    }
}

// A line of cells `y` down the content: the items from `from` up to `to` of the view.
function void Prog__ListCells(Prog_State *state, Prog__ListLayout *layout, u64 line, f32 y, u64 from, u64 to, const Prog_Metrics *m)
{
    UI_Block *cells = Prog_Box(UI_Flex(), UI_Pixels(layout->pitch.y), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(cells) {
        for (u64 at = from; at < to; ++at) {
            u64 row = state->tab.view[at];
            Prog_Entry *entry = &state->tab.directory.entries[row];
            UI_Key key = UI_KeyFromStr(layout->directoryKey, entry->file.name);
            // An item drawn in the last frame eases from where it was to its place in a new layout; others
            // start in place.
            f32 placeX = (f32)(at - from) * layout->pitch.x, placeY = y;
            if (layout->gliding && entry->shownFrame + 1 == UI->frameIndex) {
                entry->shownX = UI_Approach(entry->shownX, placeX, 0.5f);
                entry->shownY = UI_Approach(entry->shownY, placeY, 0.5f);
            } else {
                entry->shownX = placeX;
                entry->shownY = placeY;
            }
            entry->shownFrame = UI->frameIndex;
            // Each cell is a slot of the pitch, with the item inside it where the grid puts it.
            UI_SetNextPrefWidth(UI_Pixels(layout->pitch.x));
            UI_SetNextPrefHeight(UI_Pixels(layout->pitch.y));
            UI_SetNextChildrenPadding((UI_Padding){ layout->item.x0 - m->inset + floorf(entry->shownX - placeX + 0.5f), layout->item.y0 + floorf(entry->shownY - placeY + 0.5f), 0, 0 });
            UI_Block *slot = UI_AddBlock(0);
            UI_Parent(slot) {
                if (layout->view == Prog_View_Columns) {
                    if (Prog__ColumnCell(state, row, line, key, layout->item.x1 - layout->item.x0, m)) layout->marqueeFrom = key;
                } else {
                    Prog__IconCell(state, row, key, layout->item.x1 - layout->item.x0, layout->item.y1 - layout->item.y0, layout->iconSize, m);
                }
            }
        }
    }
}

// Group `g` of the list, with the lines of it that are near the viewport.
function void Prog__ListGroup(Prog_State *state, Prog__ListLayout *layout, u32 g, const Prog_Metrics *m)
{
    const Prog_ListGroup *group = &layout->groups[g];
    f32 below = group->top + layout->heading;
    if (layout->heading > 0 && below > layout->viewFrom) {
        if (group->top > layout->drawn) Prog_Spacer(UI_Flex(), UI_Pixels(group->top - layout->drawn));
        Prog__GroupHeading(state, UI_KeyFromStr(layout->directoryKey, S("Group")), g, layout->heading, m);
        layout->drawn = below;
    }
    u64 lines = (group->count + layout->perLine - 1) / layout->perLine;
    u64 first = layout->viewFrom > below ? (u64)((layout->viewFrom - below) / layout->pitch.y) : 0;
    u64 end = layout->viewTo > below ? Min(lines, (u64)((layout->viewTo - below) / layout->pitch.y) + 1) : 0;
    // The group easing open or shut has its lines in a clip as tall as it shows.
    UI_Block *easing = NULL, *outside = NULL;
    if (g == layout->easeGroup) {
        end = Min(end, (u64)ceilf(layout->easeShown / layout->pitch.y));
        if (below > layout->drawn) Prog_Spacer(UI_Flex(), UI_Pixels(below - layout->drawn));
        easing = Prog_Box(UI_Flex(), UI_Pixels(layout->easeShown), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        outside = UI_PushParent(easing);
        layout->drawn = below;
    }
    // The rows after a tree's folder easing come into sight from further away.
    if (layout->treeShift > 0) first = first > state->browser.treeEaseRows ? first - state->browser.treeEaseRows : 0;
    if (layout->treeShift < 0) end = Min(lines, end + state->browser.treeEaseRows);
    for (u64 line = first; line < end; ++line) {
        f32 y = below + (f32)line * layout->pitch.y;
        if (layout->treeRow != UINT64_MAX && line > layout->treeRow) {
            if (line <= layout->treeRow + layout->treeNew) continue;
            y += layout->treeShift;
            if (y + layout->pitch.y < layout->viewFrom || y > layout->viewTo) continue;
        }
        if (y > layout->drawn) Prog_Spacer(UI_Flex(), UI_Pixels(y - layout->drawn));
        layout->drawn = y + layout->pitch.y;
        u64 from = group->start + line * layout->perLine, to = Min(group->start + group->count, from + layout->perLine);
        // Columns and the icon views keep their cells when only one fits across.
        if (layout->view == Prog_View_Details || layout->view == Prog_View_List) {
            u64 row = state->tab.view[from];
            UI_Key key = UI_KeyFromStr(layout->directoryKey, state->tab.directory.entries[row].file.name);
            // Rows after a folder folding up are striped as they will be once its items are gone.
            u64 position = layout->folding && layout->treeRow != UINT64_MAX && line > layout->treeRow ? from - layout->treeNew : from;
            if (Prog__Row(state, row, position, key, layout->columns, layout->view == Prog_View_List, m)) layout->marqueeFrom = key;
            if (line == layout->treeRow && layout->treeNew) Prog__ListTreeItems(state, layout, y + layout->pitch.y, m);
            continue;
        }
        Prog__ListCells(state, layout, line, y, from, to, m);
    }
    if (easing) {
        UI_PopParent(outside);
        layout->drawn = below + layout->easeShown;
    }
}

// The box being drawn over the items. Its anchor is kept in content coordinates, so that it stays on its items while the list scrolls.
function void Prog__ListMarquee(Prog_State *state, const Prog__ListLayout *layout, const Prog_Metrics *m)
{
    if (layout->marqueeFrom) {
        state->panel.marquee = true;
        state->panel.marqueeKey = layout->marqueeFrom;
        state->panel.marqueeAnchor = (UI_Vec2){ UI->pressOrigin.x - layout->list->rect.x0, UI->pressOrigin.y - layout->list->rect.y0 + layout->list->scrollShown.y };
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_MarqueeStart, 0, 0, 0);
        command->mods = UI->activeMods;
    }
    if (state->panel.marquee) {
        // Holding the pointer past the top or bottom edge scrolls, faster the further out it is.
        f32 over = UI->mouse.y < layout->list->rect.y0 ? UI->mouse.y - layout->list->rect.y0 : UI->mouse.y > layout->list->rect.y1 ? UI->mouse.y - layout->list->rect.y1 : 0;
        layout->list->scrollOffset.y = MaxF32(0, layout->list->scrollOffset.y + over * 0.25f);
        UI_Vec2 anchor = state->panel.marqueeAnchor;
        UI_Vec2 point = { UI_Clamp(UI->mouse.x - layout->list->rect.x0, 0, layout->width), UI->mouse.y - layout->list->rect.y0 + layout->list->scrollShown.y };
        point.y = UI_Clamp(point.y, 0, MaxF32(layout->list->contentSize.y, layout->list->rect.y1 - layout->list->rect.y0 + layout->list->scrollShown.y));
        R_Rect box = { MinF32(anchor.x, point.x), MinF32(anchor.y, point.y), MaxF32(anchor.x, point.x), MaxF32(anchor.y, point.y) };
        state->panel.marqueeBox = box;
        Prog_QueueCommand(state, Prog_CommandKind_MarqueeSelect, 0, point.y >= anchor.y, 0);
        Prog__Marquee((R_Rect){ box.x0 - m->inset, box.y0 - layout->list->scrollShown.y, box.x1 - m->inset, box.y1 - layout->list->scrollShown.y }, m);
    }
}

// The room after the last item drawn, or what an empty folder says.
function void Prog__ListEnd(Prog_State *state, Prog__ListLayout *layout, const Prog_Metrics *m)
{
    // A tree's folder easing open or shut takes as much room as it shows, so that the scroll bar comes and goes with it.
    if (layout->treeRow != UINT64_MAX) layout->contentHeight = MaxF32(layout->drawn, layout->contentHeight + layout->treeShift);
    if (layout->contentHeight > layout->drawn) Prog_Spacer(UI_Flex(), UI_Pixels(layout->contentHeight - layout->drawn));
    // Cells that sit lower in their slot, as Columns' do, reach past the last one.
    if (state->tab.viewCount && layout->item.y1 > layout->pitch.y) Prog_Spacer(UI_Flex(), UI_Pixels(layout->item.y1 - layout->pitch.y));
    // A list longer than its view scrolls on by half the view, so that its last line stops just above the middle.
    f32 viewHeight = layout->list->rect.y1 - layout->list->rect.y0;
    if (!state->options.noOverscroll && layout->contentHeight > viewHeight && viewHeight > 2 * layout->pitch.y) Prog_Spacer(UI_Flex(), UI_Pixels(floorf(viewHeight * 0.5f)));
    if (!state->tab.viewCount && !state->tab.groupCount && !state->panel.loading && !state->tab.directory.offline) {
        // Centered a little below the top.
        String empty = state->tab.directory.count ? Tr("All items are currently hidden by view settings.") : Tr("This folder is empty.");
        Prog_Spacer(UI_Flex(), UI_Pixels(floorf(m->row * 0.65f)));
        Prog_Label(empty, UI_Flex(), m->row, 0, Prog_CurrentTheme()->textDim, 0.5f);
    }
}

function void Prog_List(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__ListLayout made = { .columns = columns }, *layout = &made;
    Prog__ListRename(state);
    // The usage columns' totals, while one of them shows: the measured items' bytes, and the size of the drive the folder is on.
    state->browser.listBytes = state->browser.volumeBytes = 0;
    b32 usage = false;
    for (u32 c = 0; c < columns->count; ++c) usage |= columns->v[c].id == Prog_ColumnId_FolderUsage || columns->v[c].id == Prog_ColumnId_VolumeUsage;
    if (usage) state->browser.listBytes = Prog_ListBytes(state), state->browser.volumeBytes = Prog_VolumeBytes(state);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    // While the items run past the bottom, the rows leave room on the right for the scroll bar.
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset + (state->panel.listScrolls ? Prog_ScrollGutter(m) : 0), 0 });
    // While a drag over the window would drop into the panel's folder, the list fades into the selection color's wash, as a hovered row's.
    f32 dropping = UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "DropWash/%" PRIu64, Prog_PanelId(state))), state->drop.panel == Prog_PanelId(state) ? 1.0f : 0.0f, 0);
    // The tinted rows take the same wash, so that they stay a shade off the list rather than show as dark bands over it.
    state->browser.listWash = theme->hoverAmount.r * theme->selection.a * dropping;
    R_Color background = Prog_DropWashed(theme->background, state->browser.listWash);
    UI_SetNextColors((UI_Colors){ .background = background });
    UI_SetNextEdgeFade(floorf(m->row * 0.75f));
    // What a server had shows dimmed until it is connected again.
    if (state->tab.directory.offline) UI_SetNextOpacity(0.45f);
    UI_Block *list = layout->list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Files")), UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_Scrollable |
                                                       (!state->panel.loading ? UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable : 0));
    UI_Interaction listInteraction = UI_InteractionFromBlock(list);
    u32 listPanel = Prog_PanelIndex(state, Prog_PanelId(state));
    if (listPanel != UINT32_MAX) state->panels[listPanel].listRect = list->rect;
    if (UI->hotKey == list->key && !state->panel.loading) state->browser.hoverSpacePanel = Prog_PanelId(state);
    Prog__ListPresses(state, list, listInteraction);
    // A new folder starts where it is shown, without easing there from the last one.
    b32 snapScroll = state->panel.resetScroll;
    if (state->panel.resetScroll) {
        // A moved tab starts scrolled where it was.
        list->scrollOffset = list->scrollShown = (UI_Vec2){ 0, state->panel.pickScrollSet ? state->panel.pickScroll : 0 };
        state->panel.resetScroll = state->panel.pickScrollSet = false;
    }
    Prog__ListGrid(state, layout, m);
    Prog__ListGroups(state, layout, m);
    Prog__ListScroll(state, layout, snapScroll);
    Prog__ListTreeEase(state, layout);
    UI_Parent(list) {
        layout->directoryKey = UI_KeyFromStr(list->key, state->tab.directory.path);
        for (u32 g = 0; g < layout->groupCount && layout->groups[g].top < layout->viewTo; ++g) {
            Prog__ListGroup(state, layout, g, m);
        }
        if (!state->panel.loading && !state->panel.marquee && listInteraction.active && listInteraction.isDragging && listInteraction.button == MouseButton_Left) layout->marqueeFrom = list->key;
        Prog__ListMarquee(state, layout, m);
        Prog__ListEnd(state, layout, m);
    }
    // The scroll bar sits in the window's coordinates, since the boxes around the list have no layout of their own yet.
    state->panel.listScrolls = list->contentSize.y > list->rect.y1 - list->rect.y0 + 0.5f && list->rect.y1 > list->rect.y0;
    UI_Parent(UI->root) Prog_ScrollBar(list, layout->pitch.y, NoTr("Files"), 1, m);
}

// The listing as rows and as lines of names, with its groups' headings.

// A grouped list's heading: its name and how many items it has, before a line, which a press folds the group away or shows again.
function void Prog__GroupHeading(Prog_State *state, UI_Key seed, u32 index, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_ListGroup *group = &state->groups[index];
    UI_Key key = UI_KeyFromStr(seed, group->label);
    b32 hot = UI->hotKey == key && !state->loading && !state->tabDrag;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, m->gap, 0 });
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextColors((UI_Colors){ .background = theme->alternateRow });
    UI_Block *heading = UI_AddBlockFromKey(key, (!state->loading ? UI_Flag_LeftMouseClickable : 0) | (hot ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(heading);
    if (interaction.clicked && interaction.button == MouseButton_Left) Prog_QueueCommand(state, Prog_CommandKind_GroupToggle, index, 0, interaction.clickOrder);
    UI_Parent(heading) {
        R_Color color = hot ? theme->text : theme->textHeading;
        // Folded as soon as it is clicked, while its items ease shut.
        Prog__Icon(Prog__FoldGlyph(key, !Prog__GroupFolded(state, group->label) || !group->total), m->iconSlot, height, color, 0.5f, m);
        Prog__Label(Prog_Tr(group->label), UI_TextContent(), height, 0, color, 0);
        Prog__Label(StrFormat(&state->frameArena, "%" PRIu64, group->total), UI_TextContent(), height, m->gap, theme->textDim, 0);
        UI_Block *rule = Prog__Box(UI_Flex(), UI_Pixels(height), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(rule) {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->stroke));
            UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
            UI_AddBlock(UI_Flag_DrawBackground);
        }
    }
}

function void Prog__List(Prog_State *state, const Prog_Columns *columns, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The rename a slow click asked for, unless another press came, the listing changed or the item is no longer the one focused.
    if (state->listRenameAt && state->listRenamePanel == Prog__PanelId(state)) {
        b32 stale = UI->lastPressTime != state->listRenamePress || state->listing != state->listRenameListing || state->renaming ||
                    !state->hasFocus || state->focusedRow != state->listRenameRow;
        if (stale) {
            state->listRenameAt = 0;
        } else if (UI->nowMicroseconds >= state->listRenameAt) {
            Prog_QueueCommand(state, Prog_CommandKind_Rename, 0, 0, 0);
            state->listRenameAt = 0;
        } else {
            UI_KeepAnimating();
        }
    }
    // The usage columns' totals, while one of them shows: the measured items' bytes, and the size of the drive the folder is on.
    state->listBytes = state->volumeBytes = 0;
    b32 usage = false;
    for (u32 c = 0; c < columns->count; ++c) usage |= columns->v[c].id == Prog_ColumnId_FolderUsage || columns->v[c].id == Prog_ColumnId_VolumeUsage;
    if (usage) state->listBytes = Prog_ListBytes(state), state->volumeBytes = Prog_VolumeBytes(state);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    // While the items run past the bottom, the rows leave room on the right for the scroll bar.
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset + (state->listScrolls ? Prog__ScrollGutter(m) : 0), 0 });
    // While a drag over the window would drop into the panel's folder, the list fades into the selection color's wash, as a hovered row's.
    f32 dropping = UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "DropWash/%" PRIu64, Prog__PanelId(state))), state->dropPanel == Prog__PanelId(state) ? 1.0f : 0.0f, 0);
    // The tinted rows take the same wash, so that they stay a shade off the list rather than show as dark bands over it.
    state->listWash = theme->hoverAmount.r * theme->selection.a * dropping;
    R_Color background = Prog__DropWashed(theme->background, state->listWash);
    UI_SetNextColors((UI_Colors){ .background = background });
    UI_SetNextEdgeFade(floorf(m->row * 0.75f));
    // What a server had shows dimmed until it is connected again.
    if (state->directory.offline) UI_SetNextOpacity(0.45f);
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Files")), UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_Scrollable |
                                        (!state->loading ? UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable : 0));
    UI_Interaction listInteraction = UI_InteractionFromBlock(list);
    u32 listPanel = Prog_PanelIndex(state, Prog__PanelId(state));
    if (listPanel != UINT32_MAX) state->panels[listPanel].listRect = list->rect;
    if (UI->hotKey == list->key && !state->loading) state->hoverSpacePanel = Prog__PanelId(state);
    // A box drawn from the empty space leaves it the marquee's block, which only that drag's release is kept from clicking.
    if (listInteraction.pressed && state->marqueeKey == list->key) state->marqueeKey = 0;
    if (listInteraction.pressed && listInteraction.button == MouseButton_Right) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuAt, UINT64_MAX, listInteraction.pressCount, listInteraction.pressOrder);
    }
    // A plain click on the empty space around the items clears the selection.
    if (state->doubleClickToParent && listInteraction.clicked && listInteraction.button == MouseButton_Left && listInteraction.pressCount == 2) {
        Prog_QueueCommand(state, Prog_CommandKind_Up, 0, 0, listInteraction.clickOrder);
    }
    if (listInteraction.clicked && listInteraction.button == MouseButton_Left && !listInteraction.mods && state->marqueeKey != list->key) {
        state->marqueeBox = (R_Rect){0};
        Prog_QueueCommand(state, Prog_CommandKind_MarqueeStart, 0, 0, listInteraction.clickOrder);
        Prog_QueueCommand(state, Prog_CommandKind_MarqueeSelect, 0, 0, listInteraction.clickOrder);
    }
    if (state->marquee && UI->activeKey != state->marqueeKey) state->marquee = false;
    // A new folder starts where it is shown, without easing there from the last one.
    b32 snapScroll = state->resetScroll;
    if (state->resetScroll) {
        // A moved tab starts scrolled where it was.
        list->scrollOffset = list->scrollShown = (UI_Vec2){ 0, state->pickScrollSet ? state->pickScroll : 0 };
        state->resetScroll = state->pickScrollSet = false;
    }

    // The grid: one item per line in Details and List, and as many cells as fit across in Columns and the icon views, stretched to fill the line.
    // Miller columns list the panel's folder by name.
    Prog_View view = state->miller ? Prog_View_List : Prog_ZoomView(state->zoom);
    f32 width = MaxF32(1, list->rect.x1 - list->rect.x0), inner = MaxF32(1, width - 2 * m->inset - (state->listScrolls ? Prog__ScrollGutter(m) : 0));
    u64 perLine = 1;
    UI_Vec2 pitch = { width, m->row };
    R_Rect item = { 0, 0, width, m->row };
    f32 iconSize = 0;
    if (view == Prog_View_Columns) {
        perLine = Max((u64)1, (u64)(inner / floorf(m->line * 25.0f)));
        pitch.x = floorf(inner / (f32)perLine);
        f32 top = floorf(4.8f * m->scale + 0.5f);
        item = (R_Rect){ m->inset, top, m->inset + pitch.x - floorf(21.6f * m->scale + 0.5f), top + m->row };
    } else if (view == Prog_View_Icons) {
        iconSize = Prog__ZoomIconSize(state->zoom, m->scale);
        perLine = Max((u64)1, (u64)(inner / (iconSize + floorf(30.0f * m->scale))));
        // This PC's drives are taller, for their fullness bars, and the other items for the lines of a long name past the first.
        b32 drives = StrIsEqual(state->directory.path, Prog_ThisPC);
        f32 extra = drives ? Prog__DriveCellExtra(iconSize, m) : (Prog_IconNameLines - 1) * m->line;
        pitch = (UI_Vec2){ floorf(inner / (f32)perLine), iconSize + floorf(77.0f * m->scale) + extra };
        // Each cell starts at its slot's left edge.
        f32 gap = floorf(7.0f * m->scale), top = floorf(4.8f * m->scale + 0.5f);
        item = (R_Rect){ m->inset, top, m->inset + pitch.x - 2 * gap, floorf(8.0f * m->scale) + iconSize + floorf(53.0f * m->scale) + extra };
    }
    // A new layout, from a zoom step or a narrower panel, lets the items glide from where they were for a moment.
    if (perLine != state->gridColumns || pitch.x != state->gridPitch.x || pitch.y != state->gridPitch.y) state->gridMoveTime = UI->nowMicroseconds;
    b32 gliding = UI->animate && UI->nowMicroseconds - Min(state->gridMoveTime, UI->nowMicroseconds) < 500000;
    state->gridColumns = perLine;
    state->gridPitch = pitch;
    state->gridItem = item;
    // A grouped list runs its groups one after another, each a heading and then the lines of its items; a list without groups is one group
    // without a heading.
    Prog_ListGroup whole = { .count = state->viewCount, .total = state->viewCount };
    Prog_ListGroup *groups = state->groupCount ? state->groups : &whole;
    u32 groupCount = Max(state->groupCount, 1u);
    f32 heading = state->groupCount ? floorf(m->row * 1.4f + 0.5f) : 0, contentHeight = 0;
    state->groupHeading = heading;
    // A group whose heading was clicked eases its items open or shut, as the sidebar's groups do: `easeShown` of their height shows, in a
    // clip, and the groups after it move up by what is hidden. A long one eases over no more than the list's height.
    u32 easeGroup = UINT32_MAX;
    f32 easeShown = 0;
    if (state->groupEaseStart && state->groupEasePanel == Prog__PanelId(state)) {
        b32 folding = state->groupEaseFolding;
        f32 since = (f32)(UI->nowMicroseconds - Min(state->groupEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        if (!UI->animate || state->groupEaseIndex >= state->groupCount) eased = 1;
        if (eased > 0.999f) {
            eased = 1;
            // One folded up stays shut until the view without its items comes.
            if (folding && !state->groupEaseSettling) Prog_QueueCommand(state, Prog_CommandKind_GroupFoldSettle, 0, 0, 0);
            state->groupEaseSettling = true;
            if (!folding) state->groupEaseStart = 0;
        } else {
            UI_KeepAnimating();
        }
        if (state->groupEaseStart && state->groupEaseIndex < groupCount) {
            easeGroup = state->groupEaseIndex;
            f32 body = (f32)((groups[easeGroup].count + perLine - 1) / perLine) * pitch.y, eases = MinF32(body, list->rect.y1 - list->rect.y0 + pitch.y);
            easeShown = floorf(eases * (folding ? 1 - eased : eased) + 0.5f);
        }
    }
    for (u32 g = 0; g < groupCount; ++g) {
        groups[g].top = contentHeight;
        contentHeight += heading + (g == easeGroup ? easeShown : (f32)((groups[g].count + perLine - 1) / perLine) * pitch.y);
    }

    state->pageRows = (u64)(Max(0.0f, list->rect.y1 - list->rect.y0) / pitch.y);
    // Before its first layout the list has no height to reveal anything in. A reveal goes on while the list's height changes after it, as an
    // inspector opening below it shrinks it, which the last layout's height does not know of yet.
    f32 listHeight = Max(0.0f, list->rect.y1 - list->rect.y0);
    b32 resized = state->revealHeight > 0 && state->revealHeight != listHeight;
    if ((state->revealFocus || resized) && state->hasFocus && listHeight > 0) {
        u64 position = Prog_ViewPosition(state, state->focusedRow);
        if (position == UINT64_MAX) position = 0;
        // An item in its group's first line comes into sight with the heading.
        const Prog_ListGroup *group = &groups[state->groupCount ? Prog_GroupAt(state, position) : 0];
        u64 line = (position - Min(position, group->start)) / perLine;
        f32 bottom = group->top + heading + (f32)(line + 1) * pitch.y, top = line ? bottom - pitch.y : group->top;
        // Center Camera puts its line in the middle.
        if (state->centerFocus) list->scrollOffset.y = Max(0.0f, bottom - pitch.y * 0.5f - listHeight * 0.5f);
        else if (top < list->scrollOffset.y) list->scrollOffset.y = top;
        else if (bottom > list->scrollOffset.y + listHeight) list->scrollOffset.y = Max(0.0f, bottom - listHeight);
        state->revealFocus = state->centerFocus = false;
        state->revealHeight = listHeight;
        UI_KeepAnimating();
    } else {
        state->revealHeight = 0;
    }
    if (snapScroll || !UI->animate) list->scrollShown = list->scrollOffset;
    UI_LimitScrollEase(list);
    // Only lines near the viewport get blocks; spacers stand in for the rest. While scrolling eases, both ends of the way are covered.
    f32 scrollFrom = MinF32(list->scrollOffset.y, list->scrollShown.y), scrollTo = MaxF32(list->scrollOffset.y, list->scrollShown.y);
    f32 visibleHeight = Max(pitch.y, UI->root->rect.y1 - UI->root->rect.y0) + (scrollTo - scrollFrom);
    f32 viewFrom = MaxF32(0, scrollFrom) - 2 * pitch.y, viewTo = MaxF32(0, scrollFrom) + visibleHeight + 4 * pitch.y;
    // A tree's folder unfolding opens as the sidebar's groups do, easing: a clip under it grows over its items, pushing the rows after them
    // down; one folding up lets the rows after it rise into its place. The rows after it are drawn `treeShift` from their places, and the
    // clip is `treeOpen` tall. A long one eases over no more than the list's height, past which the rows after it are out of sight anyway.
    f32 treeShift = 0, treeOpen = 0;
    u64 treeRow = UINT64_MAX, treeNew = 0;
    b32 folding = state->treeEaseFolding && state->treeEasePanel == Prog__PanelId(state);
    if (state->treeEaseStart && state->treeEasePanel == Prog__PanelId(state) && (perLine != 1 || view == Prog_View_Columns || heading > 0 || !UI->animate ||
                                                                                   state->treeEaseRow >= state->viewCount)) {
        state->treeEaseStart = 0;
        if (folding && !state->treeEaseRelisted) Prog_QueueCommand(state, Prog_CommandKind_Refresh, 0, 0, 0);
        state->treeEaseFolding = false;
    } else if (state->treeEaseStart && state->treeEasePanel == Prog__PanelId(state)) {
        f32 since = (f32)(UI->nowMicroseconds - Min(state->treeEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        // A folder folded up is listed again once its rows are shut, and stays shut until that listing comes.
        if (folding && eased > 0.999f) {
            eased = 1;
            if (!state->treeEaseRelisted) Prog_QueueCommand(state, Prog_CommandKind_Refresh, 0, 0, 0);
            state->treeEaseRelisted = true;
        }
        if (!folding && eased > 0.999f) {
            state->treeEaseStart = 0;
        } else {
            if (eased < 1) UI_KeepAnimating();
            treeRow = state->treeEaseRow;
            treeNew = state->treeEaseOpening || folding ? Min(state->treeEaseRows, state->viewCount - treeRow - 1) : 0;
            f32 total = (f32)state->treeEaseRows * pitch.y, eases = MinF32(total, list->rect.y1 - list->rect.y0 + pitch.y);
            treeOpen = floorf(eases * (folding ? 1 - eased : eased) + 0.5f);
            treeShift = state->treeEaseOpening || folding ? treeOpen - total : floorf(eases * (1 - eased) + 0.5f);
        }
    }
    UI_Parent(list) {
        UI_Key directoryKey = UI_KeyFromStr(list->key, state->directory.path), groupKey = UI_KeyFromStr(directoryKey, S("Group"));
        UI_Key marqueeFrom = 0;
        // How far down the blocks so far reach; spacers fill what they skip.
        f32 drawn = 0;
        for (u32 g = 0; g < groupCount && groups[g].top < viewTo; ++g) {
            const Prog_ListGroup *group = &groups[g];
            f32 below = group->top + heading;
            if (heading > 0 && below > viewFrom) {
                if (group->top > drawn) Prog__Spacer(UI_Flex(), UI_Pixels(group->top - drawn));
                Prog__GroupHeading(state, groupKey, g, heading, m);
                drawn = below;
            }
            u64 lines = (group->count + perLine - 1) / perLine;
            u64 first = viewFrom > below ? (u64)((viewFrom - below) / pitch.y) : 0, end = viewTo > below ? Min(lines, (u64)((viewTo - below) / pitch.y) + 1) : 0;
            // The group easing open or shut has its lines in a clip as tall as it shows.
            UI_Block *easing = NULL, *outside = NULL;
            if (g == easeGroup) {
                end = Min(end, (u64)ceilf(easeShown / pitch.y));
                if (below > drawn) Prog__Spacer(UI_Flex(), UI_Pixels(below - drawn));
                easing = Prog__Box(UI_Flex(), UI_Pixels(easeShown), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
                outside = UI_PushParent(easing);
                drawn = below;
            }
            // The rows after a tree's folder easing come into sight from further away.
            if (treeShift > 0) first = first > state->treeEaseRows ? first - state->treeEaseRows : 0;
            if (treeShift < 0) end = Min(lines, end + state->treeEaseRows);
            for (u64 line = first; line < end; ++line) {
                f32 y = below + (f32)line * pitch.y;
                if (treeRow != UINT64_MAX && line > treeRow) {
                    if (line <= treeRow + treeNew) continue;
                    y += treeShift;
                    if (y + pitch.y < viewFrom || y > viewTo) continue;
                }
                if (y > drawn) Prog__Spacer(UI_Flex(), UI_Pixels(y - drawn));
                drawn = y + pitch.y;
                u64 from = group->start + line * perLine, to = Min(group->start + group->count, from + perLine);
                // Columns and the icon views keep their cells when only one fits across.
                if (view == Prog_View_Details || view == Prog_View_List) {
                    u64 row = state->view[from];
                    UI_Key key = UI_KeyFromStr(directoryKey, state->directory.entries[row].file.name);
                    // Rows after a folder folding up are striped as they will be once its items are gone.
                    u64 position = folding && treeRow != UINT64_MAX && line > treeRow ? from - treeNew : from;
                    if (Prog__Row(state, row, position, key, columns, view == Prog_View_List, m)) marqueeFrom = key;
                    // The folder's new items, in a clip from its bottom edge as tall as they have come out.
                    if (line == treeRow && treeNew) {
                        f32 top = y + pitch.y;
                        u64 shownFrom = (u64)MaxF32(0, (viewFrom - top) / pitch.y), shownTo = Min(treeNew, (u64)MaxF32(0, (MinF32(viewTo, top + treeOpen) - top) / pitch.y) + 1);
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, top - list->scrollShown.y });
                        UI_SetNextPrefWidth(UI_Pixels(inner));
                        UI_SetNextPrefHeight(UI_Pixels(treeOpen));
                        UI_SetNextChildrenLayout(UI_Layout_Vertical);
                        UI_SetNextChildrenPadding((UI_Padding){ 0, (f32)shownFrom * pitch.y, 0, 0 });
                        UI_Block *opening = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
                        UI_Parent(opening) for (u64 n = shownFrom; n < shownTo; ++n) {
                            u64 at = treeRow + 1 + n, nested = state->view[at];
                            Prog__Row(state, nested, at, UI_KeyFromStr(directoryKey, state->directory.entries[nested].file.name), columns, view == Prog_View_List, m);
                        }
                    }
                    continue;
                }
                UI_Block *cells = Prog__Box(UI_Flex(), UI_Pixels(pitch.y), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(cells) {
                    for (u64 at = from; at < to; ++at) {
                        u64 row = state->view[at];
                        Prog_Entry *entry = &state->directory.entries[row];
                        UI_Key key = UI_KeyFromStr(directoryKey, entry->file.name);
                        // An item drawn in the last frame eases from where it was to its place in a new layout; others
                        // start in place.
                        f32 placeX = (f32)(at - from) * pitch.x, placeY = y;
                        if (gliding && entry->shownFrame + 1 == UI->frameIndex) {
                            entry->shownX = UI_Approach(entry->shownX, placeX, 0.5f);
                            entry->shownY = UI_Approach(entry->shownY, placeY, 0.5f);
                        } else {
                            entry->shownX = placeX;
                            entry->shownY = placeY;
                        }
                        entry->shownFrame = UI->frameIndex;
                        // Each cell is a slot of the pitch, with the item inside it where the grid puts it.
                        UI_SetNextPrefWidth(UI_Pixels(pitch.x));
                        UI_SetNextPrefHeight(UI_Pixels(pitch.y));
                        UI_SetNextChildrenPadding((UI_Padding){ item.x0 - m->inset + floorf(entry->shownX - placeX + 0.5f), item.y0 + floorf(entry->shownY - placeY + 0.5f), 0, 0 });
                        UI_Block *slot = UI_AddBlock(0);
                        UI_Parent(slot) {
                            if (view == Prog_View_Columns) {
                                if (Prog__ColumnCell(state, row, line, key, item.x1 - item.x0, m)) marqueeFrom = key;
                            } else {
                                Prog__IconCell(state, row, key, item.x1 - item.x0, item.y1 - item.y0, iconSize, m);
                            }
                        }
                    }
                }
            }
            if (easing) {
                UI_PopParent(outside);
                drawn = below + easeShown;
            }
        }
        if (!state->loading && !state->marquee && listInteraction.active && listInteraction.isDragging && listInteraction.button == MouseButton_Left) marqueeFrom = list->key;
        // The anchor is kept in content coordinates, so that the box stays on its items while the list scrolls.
        if (marqueeFrom) {
            state->marquee = true;
            state->marqueeKey = marqueeFrom;
            state->marqueeAnchor = (UI_Vec2){ UI->pressOrigin.x - list->rect.x0, UI->pressOrigin.y - list->rect.y0 + list->scrollShown.y };
            Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_MarqueeStart, 0, 0, 0);
            command->mods = UI->activeMods;
        }
        if (state->marquee) {
            // Holding the pointer past the top or bottom edge scrolls, faster the further out it is.
            f32 over = UI->mouse.y < list->rect.y0 ? UI->mouse.y - list->rect.y0 : UI->mouse.y > list->rect.y1 ? UI->mouse.y - list->rect.y1 : 0;
            list->scrollOffset.y = MaxF32(0, list->scrollOffset.y + over * 0.25f);
            UI_Vec2 anchor = state->marqueeAnchor;
            UI_Vec2 point = { UI__Clamp(UI->mouse.x - list->rect.x0, 0, width), UI->mouse.y - list->rect.y0 + list->scrollShown.y };
            point.y = UI__Clamp(point.y, 0, MaxF32(list->contentSize.y, list->rect.y1 - list->rect.y0 + list->scrollShown.y));
            R_Rect box = { MinF32(anchor.x, point.x), MinF32(anchor.y, point.y), MaxF32(anchor.x, point.x), MaxF32(anchor.y, point.y) };
            state->marqueeBox = box;
            Prog_QueueCommand(state, Prog_CommandKind_MarqueeSelect, 0, point.y >= anchor.y, 0);
            Prog__Marquee((R_Rect){ box.x0 - m->inset, box.y0 - list->scrollShown.y, box.x1 - m->inset, box.y1 - list->scrollShown.y }, m);
        }
        // A tree's folder easing open or shut takes as much room as it shows, so that the scroll bar comes and goes with it.
        if (treeRow != UINT64_MAX) contentHeight = MaxF32(drawn, contentHeight + treeShift);
        if (contentHeight > drawn) Prog__Spacer(UI_Flex(), UI_Pixels(contentHeight - drawn));
        // Cells that sit lower in their slot, as Columns' do, reach past the last one.
        if (state->viewCount && item.y1 > pitch.y) Prog__Spacer(UI_Flex(), UI_Pixels(item.y1 - pitch.y));
        // A list longer than its view scrolls on by half the view, so that its last line stops just above the middle.
        f32 viewHeight = list->rect.y1 - list->rect.y0;
        if (!state->noOverscroll && contentHeight > viewHeight && viewHeight > 2 * pitch.y) Prog__Spacer(UI_Flex(), UI_Pixels(floorf(viewHeight * 0.5f)));
        if (!state->viewCount && !state->groupCount && !state->loading && !state->directory.offline) {
            // Centered a little below the top.
            String empty = state->directory.count ? Tr("All items are currently hidden by view settings.") : Tr("This folder is empty.");
            Prog__Spacer(UI_Flex(), UI_Pixels(floorf(m->row * 0.65f)));
            Prog__Label(empty, UI_Flex(), m->row, 0, theme->textDim, 0.5f);
        }
    }
    // The scroll bar sits in the window's coordinates, since the boxes around the list have no layout of their own yet.
    state->listScrolls = list->contentSize.y > list->rect.y1 - list->rect.y0 + 0.5f && list->rect.y1 > list->rect.y0;
    UI_Parent(UI->root) Prog__ScrollBar(list, pitch.y, NoTr("Files"), 1, m);
}

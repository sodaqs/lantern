// A row of the sidebar, and a group's title.

// The box a sidebar name is edited in, in place of its text in a group's title or a folder's row, as the list's rename box looks: as wide
// as its text up to the room there, with the text where it was. A press anywhere else keeps the name, as Enter does.
function void Prog__SidebarNameBox(Prog_State *state, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 pad = floorf(m->gap * 0.5f), tall = m->line + pad, above = floorf((tall - m->line) * 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ -pad, 0, 0, 0 });
    UI_Block *cell = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SidebarNameCell")), 0);
    f32 room = cell->rect.x1 - cell->rect.x0 + pad, wide = R_TextWidth(m->font, Prog_EditText(&state->browser.layoutName)) + 2 * pad + Prog_CaretWidth(m);
    UI_Key key = UI_KeyFromStr(0, S("SidebarNameBox"));
    UI_Parent(cell) {
        UI_SetNextPrefWidth(UI_Pixels(room > pad ? MinF32(wide, room) : wide));
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->outlineSelection });
        UI_Block *box = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        UI_Parent(box) Prog_EditContents(&state->browser.layoutName, pad, above, true, m);
    }
    state->sidebar.nameShown = true;
    // The sidebar scrolls to keep it in sight.
    UI_Block *sidebar = UI_Find(UI_KeyFromStr(0, S("Sidebar")));
    if (sidebar && cell->rect.y1 > cell->rect.y0) {
        f32 top = cell->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (cell->rect.y1 - cell->rect.y0);
        sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->gap - (sidebar->rect.y1 - sidebar->rect.y0)), top);
    }
    if (UI->lastPressTime != state->sidebar.nameSince && UI->lastPressKey != key) {
        state->sidebar.nameSince = UI->lastPressTime;
        Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, 0);
    }
}

// A slow second click's rename of `group`'s row `index`, which starts once the double-click time passes without another press.
function void Prog__AskSidebarRename(Prog_State *state, Prog_Group group, u64 index)
{
    if (state->options.noClickRename) return;
    state->sidebar.renameGroup = (u32)group + 1;
    state->sidebar.renameIndex = index;
    state->sidebar.renameAt = UI->nowMicroseconds + (UI->doubleClickMicroseconds ? UI->doubleClickMicroseconds : UINT64_C(500000));
    state->sidebar.renamePress = UI->lastPressTime;
}

function b32 Prog__SidebarKeyed(const Prog_State *state, u32 group, b32 title, String path);
function b32 Prog__SidebarStop(Prog_State *state, Prog_SidebarStop stop, UI_Block *row, const Prog_Metrics *m);

// The button at the right of Storage's title, which connects to a server: a plus set as the arrow beside it is, so that the two are level, over a
// circle as a tab's close button has, an odd number of pixels wide, as the plus is, which so is in its middle.
function void Prog__ConnectButton(Prog_State *state, UI_Key key, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_Feel feel = Prog_FeelOf(key, UI->hotKey == key, UI->activeKey == key);
    f32 ring = 2 * floorf(10.0f * m->scale) + 1;
    UI_SetNextPrefWidth(UI_Pixels(ring));
    UI_SetNextPrefHeight(UI_Pixels(height));
    Prog_SetNextGive(feel);
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
    UI_Interaction connect = UI_InteractionFromBlock(button);
    if (connect.clicked) Prog_QueueCommand(state, Prog_CommandKind_ConnectToServer, 0, 0, connect.clickOrder);
    Prog_NoteTooltip(state, Prog_CommandKind_ConnectToServer, (String){0});
    UI_Parent(button) {
        R_Color wash = Prog_Wash(feel);
        if (wash.a > 0) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((height - ring) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(ring));
            UI_SetNextPrefHeight(UI_Pixels(ring));
            UI_SetNextCornerRadius(ring * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = wash });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_SetNextFont(m->iconsSmall);
        Prog_Label(Icon_Plus, UI_Pixels(ring), height, 0, Prog_Mix(theme->textDim, theme->text, feel.hover), 0.5f);
    }
}

// A section's title, as Sonora's sidebar sets them: its name in small dim letters where the rows' icons start, a small control tall and a pad
// below what is over it, with the arrow that folds it at its right.
function void Prog__GroupTitle(Prog_State *state, Prog_Group group, String title, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Group/%S", title));
    b32 keyed = Prog__SidebarKeyed(state, (u32)group, true, (String){0});
    UI_Key connectKey = UI_KeyFromStr(0, S("GroupConnect"));
    b32 connects = group == Prog_Group_Storage && UI->hotKey == connectKey, hot = UI->hotKey == key || connects || state->sidebar.groupDrag == (u32)group + 1 || keyed;
    f32 height = Prog_ToolbarButtonHeight(m);
    Prog_Spacer(UI_Flex(), UI_Pixels(floorf(8.0f * m->scale + 0.5f)));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    // Its arrow is over what the rows have at that end, their buttons and a server's dot.
    UI_SetNextChildrenPadding((UI_Padding){ Prog_SidebarIndent(m), 0, floorf(2.0f * m->scale + 0.5f), 0 });
    UI_SetNextCornerRadius(Prog_ButtonRadius(m));
    // The keyboard's row is lit as the items' are.
    R_Color wash = Prog_RowWash(key, keyed, hot);
    UI_SetNextColors((UI_Colors){ .background = wash });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable | (wash.a > 0 ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    Prog__SidebarStop(state, (Prog_SidebarStop){ .group = (u32)group, .title = true, .node = UINT32_MAX }, row, m);
    if ((u32)group < Prog_SidebarGroupMax) state->sidebar.groupTops[group] = row->rect.y0;
    // Dragged, it moves among the groups, before the one the line the sidebar draws is at; the click its release makes folds nothing.
    b32 moved = false;
    if (interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->sidebar.filter.length) state->sidebar.groupDrag = (u32)group + 1;
    if (interaction.released && state->sidebar.groupDrag == (u32)group + 1) {
        if (state->sidebar.groupGap) Prog_QueueCommand(state, Prog_CommandKind_GroupMove, (u64)group, 0, interaction.clickOrder)->target = state->sidebar.groupGap - 1;
        state->sidebar.groupDrag = state->sidebar.groupGap = 0;
        moved = true;
    }
    if (interaction.clicked && interaction.button == MouseButton_Left && !moved) Prog_QueueCommand(state, Prog_CommandKind_ToggleGroup, (u64)group, 0, interaction.clickOrder);
    // A right click opens the group's menu.
    if (interaction.pressed && interaction.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_GroupMenu, (u64)group, 0, interaction.pressOrder)->at = UI->mouse;
    UI_Parent(row) {
        R_Color color = hot ? theme->text : theme->textDim;
        if (state->browser.layoutSaving && state->sidebar.nameFor == 1 && (u32)group == Prog_Group_Count + state->sidebar.nameGroup) {
            Prog__SidebarNameBox(state, height, m);
        } else {
            UI_SetNextFont(m->section);
            Prog_Label(title, UI_Flex(), height, 0, color, 0);
        }
        // Under the pointer the drives' title has a button that connects to a server.
        if (group == Prog_Group_Storage && hot) Prog__ConnectButton(state, connectKey, height, m);
        UI_SetNextFont(m->iconsSmall);
        Prog_Label(Prog_FoldGlyph(key, Prog_GroupShown(state, group)), UI_Pixels(height), height, 0, color, 0.5f);
    }
}

// Whether the keyboard is on the sidebar's row of `group`, its title or its item of the folder `path`.
function b32 Prog__SidebarKeyed(const Prog_State *state, u32 group, b32 title, String path)
{
    return state->sidebar.keys && group == state->sidebar.atGroup && title == state->sidebar.atTitle && (title || StrIsEqual(path, state->sidebar.atPath));
}

// Notes a row of the sidebar the keyboard can go to, and brings it into sight once when the keyboard is on it.
function b32 Prog__SidebarStop(Prog_State *state, Prog_SidebarStop stop, UI_Block *row, const Prog_Metrics *m)
{
    if (state->sidebar.stopCount == state->sidebar.stopRoom) {
        u32 room = Max(state->sidebar.stopRoom * 2, 64u);
        Prog_SidebarStop *grown = ArenaPushArrayNoZero(&state->sidebar.stopArena, room, Prog_SidebarStop);
        if (state->sidebar.stopCount) MemCopy(grown, state->sidebar.stops, state->sidebar.stopCount * sizeof(Prog_SidebarStop));
        state->sidebar.stops = grown;
        state->sidebar.stopRoom = room;
    }
    stop.path = StrCopy(&state->sidebar.stopArena, stop.path);
    stop.rect = row->rect;
    state->sidebar.stops[state->sidebar.stopCount++] = stop;
    // A press on a row while the keyboard is in the sidebar moves the keyboard there.
    if (state->sidebar.keys && UI_InteractionFromBlock(row).pressed) Prog__SidebarHold(state, state->sidebar.stopCount - 1);
    b32 result = Prog__SidebarKeyed(state, stop.group, stop.title, stop.path);
    // The row the keyboard went to as it came into the sidebar flashes, as a copied item does.
    // Over the whole row, as its light is, rather than inside its padding, from the row's last layout; a row new this frame has none yet.
    UI_Padding pad = row->props.childrenPadding;
    if (result && row->rect.x1 > row->rect.x0) UI_Parent(row) Prog_CopyFlash(state->sidebar.keysTime, Prog_CurrentTheme()->text, 0.25f, (UI_Vec2){ -pad.left, -pad.top }, UI_Pixels(row->rect.x1 - row->rect.x0), UI_Pixels(row->rect.y1 - row->rect.y0), m->radius);
    if (result && state->sidebar.reveal && row->rect.y1 > row->rect.y0) {
        UI_Block *sidebar = UI_Find(UI_KeyFromStr(0, S("Sidebar")));
        if (sidebar) {
            f32 top = row->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (row->rect.y1 - row->rect.y0);
            sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->row - (sidebar->rect.y1 - sidebar->rect.y0)), MaxF32(0, top - m->row));
        }
        state->sidebar.reveal = false;
    }
    return result;
}

// How the connection to a server is, at the right end of its row: a green dot once connected, an amber one when it was lost, a ring while it is
// not connected, and a spinner while it is being connected to.
function void Prog__ServerDot(Prog_State *state, const Prog_Server *server, P_ServerState connection, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 asking = state->servers.ask && state->servers.ask != Prog_ServerAsk_Edit && StrIsEqual(state->servers.asked, server->root);
    const Prog_Icon *spinner = connection == P_ServerState_Connecting || asking ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
    f32 slot = floorf(m->line * 1.3f), dot = floorf(5.6f * m->scale + 0.5f), size = spinner ? floorf(11.2f * m->scale + 0.5f) : dot;
    UI_SetNextPrefWidth(UI_Pixels(slot));
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_SetNextPrefWidth(UI_Pixels(size));
        UI_SetNextPrefHeight(UI_Pixels(size));
        if (spinner) {
            UI_KeepAnimating();
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(spinner->texture, spinner->uv, (UI_Vec2){ size, size }, theme->icon);
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            b32 off = connection == P_ServerState_Off;
            R_Color color = off ? theme->textDim : Prog_GitInk(connection == P_ServerState_Lost ? Prog_GitMark_Modified : Prog_GitMark_Untracked);
            UI_SetNextCornerRadius(size * 0.5f);
            UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * m->scale + 0.5f)));
            UI_SetNextColors((UI_Colors){ .background = color, .border = color });
            UI_AddBlock(off ? UI_Flag_DrawBorder : UI_Flag_DrawBackground);
        }
    }
}

// The room between two of the sidebar's rows, which its rows' slots are taller by.
function f32 Prog__SidebarRowGap(const Prog_Metrics *m) { return floorf(3.0f * m->scale + 0.5f); }

function void Prog__SidebarRow(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // A tree's row is known by its depth and its folder, rather than its node, which a copy of the tree down to what it shows numbers anew.
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Place/%u/%" PRIu64 "/%S", group, group == Prog_Group_Tree ? index >> 32 : index, path));
    UI_Key removeKey = UI_KeyFromStr(key, S("Remove")), arrowKey = UI_KeyFromStr(key, S("TreeArrow"));
    // A server's row stands after the drives' and the shares', and is known by the server, whose path changes as it is connected to.
    u64 beforeServers = state->sidebar.drives.header.count + state->sidebar.shares.header.count;
    const Prog_Server *server = group == Prog_Group_Storage && index >= beforeServers ? Prog_SavedServer(state, index - beforeServers) : NULL;
    if (server) key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Server/%S", server->root));
    // The sidebar's tree unfolds the drives and the shares, and its own folders, by an arrow before the icon, its rows a step in at each depth.
    u32 node = UINT32_MAX, depth = 0;
    if (group == Prog_Group_Tree) node = (u32)index, depth = (u32)(index >> 32);
    else if (state->options.sidebarTree && group == Prog_Group_Storage && !server && Prog_TreeFolder(path)) node = Prog_TreeNodeOf(state, path, true);
    f32 arrow = node != UINT32_MAX ? floorf(16.0f * m->scale + 0.5f) : 0, indent = (f32)depth * floorf(12.8f * m->scale + 0.5f);
    // Not lit under a drag, which would hide the line where it goes; a place dragged stays lit.
    b32 keyed = Prog__SidebarKeyed(state, (u32)group, false, path);
    b32 hot = ((UI->hotKey == key || UI->hotKey == removeKey || UI->hotKey == arrowKey) && !P_DropPending() &&
               (!state->sidebar.drag || (state->sidebar.dragGroup == (u32)group + 1 && state->sidebar.drag == index + 1))) || keyed;
    b32 own = (u32)group >= Prog_Group_Count && group != Prog_Group_Tree;
    // Lit while it is shown, which none is by the Settings tab, or its menu is open; not under a drag, which lights only where a drop would go.
    b32 folders = !state->browser.settingsTab.shown, here = folders && StrIsEqual(path, state->tab.directory.path);
    b32 current = !P_DropPending() && (here || (state->menu.open && StrIsEqual(path, state->menu.target)));
    // A server's is lit in all of its folders, as nothing under it in the sidebar shows them.
    P_ServerState connection = server ? Prog_ServerStateOf(state, server) : P_ServerState_Off;
    const P_Place *mounted = server ? Prog_ServerMount(state, server) : NULL;
    b32 onServer = folders && server && (mounted ? Prog_IsUnder(state->tab.directory.path, mounted->path) : P_IsServerPath(state->tab.directory.path) && StrIsEqual(Prog_ServerRoot(state->tab.directory.path), server->root));
    current |= onServer && !P_DropPending();
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    // The bookmarks on either side of where a drag would put its folder move apart, easing, to open a gap there; the row keeps its place.
    f32 shift = 0;
    if (group == Prog_Group_Bookmarks) {
        UI_Key shiftKey = UI_KeyFromStr(key, S("Shift"));
        f32 apart = floorf(6.4f * m->scale + 0.5f);
        f32 target = !state->sidebar.bookmarkGap ? 0 : index + 1 == state->sidebar.bookmarkGap ? apart : index + 2 == state->sidebar.bookmarkGap ? -apart : 0;
        if (target != 0 || UI_Kept(shiftKey) != 0) shift = floorf(UI_Animate(shiftKey, target, 0) + 0.5f);
    }
    UI_SetNextChildrenPadding((UI_Padding){ MaxF32(0, Prog_SidebarIndent(m) - arrow) + indent, shift, floorf(m->gap * 0.5f), -shift });
    UI_SetNextCornerRadius(Prog_ButtonRadius(m));
    // While the keyboard is in the sidebar, the row it is on is lit fully and the folder shown dimly, as the list lights its focus and its selection.
    R_Color fill = Prog_RowWash(key, keyed || (current && !state->sidebar.keys), hot || current);
    UI_SetNextColors((UI_Colors){ .background = fill });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_MiddleMouseClickable | UI_Flag_RightMouseClickable | (fill.a > 0 ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    Prog__SidebarStop(state, (Prog_SidebarStop){ .group = (u32)group, .index = index, .node = node, .depth = 1 + depth, .path = path }, row, m);
    // The folder the tree unfolded down to scrolls into sight once it is laid out.
    if (state->sidebar.treeReveal && group == Prog_Group_Tree && Prog_PathsEqual(path, state->tab.directory.path) && row->rect.y1 > row->rect.y0) {
        UI_Block *sidebar = UI_Find(UI_KeyFromStr(0, S("Sidebar")));
        if (sidebar) {
            f32 top = row->rect.y0 - sidebar->rect.y0 + sidebar->scrollShown.y, bottom = top + (row->rect.y1 - row->rect.y0);
            sidebar->scrollOffset.y = MinF32(MaxF32(sidebar->scrollOffset.y, bottom + m->row - (sidebar->rect.y1 - sidebar->rect.y0)), MaxF32(0, top - m->row));
        }
        state->sidebar.treeReveal = false;
    }
    if (UI->hotKey == key && path.length && !server) Prog_HoverItem(state, path);
    // Under a drag the middle of a row takes it into its folder, lit; a bookmark's edges put it between the bookmarks instead. A server takes
    // it once its folder is known.
    if (P_DropPending() && path.length && (!server || (connection == P_ServerState_On && server->home.length)) && !StrIsEqual(path, Prog_ThisPC) && UI_Contains(row->rect, UI->mouse)) {
        f32 edge = group == Prog_Group_Bookmarks || own ? (row->rect.y1 - row->rect.y0) * 0.25f : 0;
        if (UI->mouse.y >= row->rect.y0 + edge && UI->mouse.y < row->rect.y1 - edge) {
            Prog_DropInto(state, path);
            row->props.colors.background = Prog_Fade(theme->accent, 0.24f);
            row->flags |= UI_Flag_DrawBackground;
        }
    }
    // A bookmark dragged away is dragged as its folder, which the bookmarks' edges take to move it among them.
    if (group == Prog_Group_Bookmarks && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->files.dragging && !state->drop.asked) Prog_AskDrag(state, path);
    if (interaction.pressed && interaction.button == MouseButton_Right) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarMenu, (u64)group, 0, interaction.pressOrder);
        command->target = index;
    }
    // A place, or a folder in a group of the user's, dragged moves among its group's, before the one the line the list draws is at; the click
    // its release makes opens nothing.
    b32 moved = false, draggable = group == Prog_Group_Places || own;
    if (draggable && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left) {
        state->sidebar.drag = index + 1;
        state->sidebar.dragGroup = (u32)group + 1;
    }
    if (draggable && interaction.released && state->sidebar.drag == index + 1 && state->sidebar.dragGroup == (u32)group + 1) {
        if (state->sidebar.gap && group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceMove, index, 0, interaction.clickOrder)->target = state->sidebar.gap - 1;
        if (state->sidebar.gap && group != Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_GroupItemMove, (u64)group, 0, interaction.clickOrder)->target = index | ((state->sidebar.gap - 1) << 32);
        state->sidebar.drag = state->sidebar.gap = 0;
        state->sidebar.dragGroup = 0;
        moved = true;
    }
    // Ctrl opens it in a new tab, as the middle button does.
    b32 inTab = interaction.button == MouseButton_Middle || (interaction.button == MouseButton_Left && (UI->mods & KeyMod_Control));
    if (interaction.clicked && interaction.button == MouseButton_Left && !inTab && !moved) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarOpen, (u64)group, 0, interaction.clickOrder);
        command->target = index;
        // One on the folder shown that is no double click's renames it, once the double-click time shows it is none, as in Explorer.
        if (interaction.pressCount == 1 && here && Prog_SidebarRenamable(group, path) && !Prog_PinnedRow(state, group, index)) Prog__AskSidebarRename(state, group, index);
    }
    if (path.length && !StrIsEqual(path, Prog_ThisPC)) Prog_PathTooltip(state, row, path);
    if (interaction.clicked && inTab) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_SidebarOpenInTab, (u64)group, 0, interaction.clickOrder);
        command->target = index;
    }
    UI_Parent(row) {
        // A folder listed without subfolders it would show has no arrow, nor has the bin, which opens as a list of its own.
        if (node != UINT32_MAX && ((state->sidebar.treeNodes.v[node].listed && !Prog__TreeHasRows(state, node)) || P_IsTrashFolder(path))) {
            Prog_Spacer(UI_Pixels(arrow), UI_Pixels(m->row));
        } else if (node != UINT32_MAX) {
            UI_SetNextPrefWidth(UI_Pixels(arrow));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->iconsSmall);
            UI_SetNextColors((UI_Colors){ .text = UI->hotKey == arrowKey ? theme->text : theme->icon });
            UI_SetNextText(Prog_FoldGlyph(arrowKey, state->sidebar.treeNodes.v[node].open));
            UI_Interaction unfold = UI_InteractionFromBlock(UI_AddBlockFromKey(arrowKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
            if (unfold.clicked) Prog_QueueCommand(state, Prog_CommandKind_SidebarTreeToggle, node, 0, unfold.clickOrder);
        }
        f32 slot = (f32)state->icons.size + Prog_SidebarIconGap(m);
        // A drive spinning up a disc shows a spinner until it answers.
        const Prog_Icon *spinner = drive && drive->busy ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
        if (spinner) UI_KeepAnimating();
        // The last run's device is not known to the shell yet, whose icon it gets once it is.
        b32 remembered = drive && drive->device && state->sidebar.devicesRemembered;
        const Prog_Icon *icon = spinner ? spinner : remembered || server ? NULL : drive ? Prog_PathIcon(state, path, P_FileKind_Drive) : Prog_FolderIcon(state, path);
        if (remembered) {
            Prog_Spacer(UI_Pixels(slot), UI_Pixels(m->row));
        } else if (icon) {
            UI_SetNextPrefWidth(UI_Pixels(slot));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, spinner ? theme->icon : (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            Prog_IconBlock(server ? Icon_Server : drive ? Icon_HardDrive : StrIsEqual(path, Prog_ThisPC) ? Icon_Monitor : Icon_FolderFilled, slot, m->row, faded ? theme->iconDisabled : theme->icon, 0, m);
        }
        // Names are dim, as Sonora's sidebar has them, brighter under the pointer, and in the text's color for the folder shown; one whose
        // folder is gone, or a recent the list fades, is dimmer still. What the sidebar's filter found is in the match color.
        here |= onServer;
        R_Color color = Prog_Mix(theme->textDim, theme->text, here ? 1 : 0.6f * Prog_Lit(UI_KeyFromStr(key, S("Ink")), hot, Prog_Motion_Hover));
        if (faded && !here) color.a *= 0.6f;
        u8 *marks = state->sidebar.filter.length ? ArenaPushArray(&state->frameArena, name.length + 1, u8) : NULL;
        if (marks && !Prog_FilterMatchEither(name, Prog_EditText(&state->sidebar.filter), marks)) marks = NULL;
        if (drive && drive->totalBytes) {
            // The name sits a little high to leave room for the bar under it.
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_Block *stack = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(stack) {
                f32 bar = MaxF32(2.0f, floorf(4.0f * m->scale + 0.5f));
                f32 width = floorf(76.8f * m->scale);
                f32 used = floorf(width * (f32)(drive->totalBytes - Min(drive->freeBytes, drive->totalBytes)) / (f32)drive->totalBytes);
                f32 top = floorf((m->row - m->line - bar * 2) * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top });
                UI_SetNextPrefWidth(UI_Percent(1));
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_Block *named = UI_AddBlock(UI_Flag_Floating);
                UI_Parent(named) Prog_MarkedText(name, marks, m->font, m->line, color);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top + m->line + bar });
                UI_SetNextPrefWidth(UI_Pixels(width));
                UI_SetNextPrefHeight(UI_Pixels(bar));
                UI_SetNextCornerRadius(bar * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = Prog_Ink(Prog_Ink_Track) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ 0, top + m->line + bar });
                UI_SetNextPrefWidth(UI_Pixels(used));
                UI_SetNextPrefHeight(UI_Pixels(bar));
                UI_SetNextCornerRadius(bar * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        } else if (state->browser.layoutSaving && state->sidebar.nameFor == 2 && state->sidebar.nameGroup == (u32)group && state->sidebar.nameIndex == index) {
            Prog__SidebarNameBox(state, m->row, m);
        } else {
            // A server's address can be long, and ends in dots before its own dot.
            if (server && !marks && row->rect.x1 > row->rect.x0) {
                f32 taken = Prog_SidebarIndent(m) + slot + floorf(m->line * 1.3f) + floorf(m->gap * 0.5f);
                name = Prog_Ellipsize(&state->frameArena, m->font, name, row->rect.x1 - row->rect.x0 - taken);
            }
            Prog_MarkedText(name, marks, m->font, m->row, color);
        }
        if (server) Prog__ServerDot(state, server, connection, m);
        // A bookmark's x removes it, as a folder's in a group of the user's does; a place's minus hides it, and a hidden one's plus shows it.
        if ((group == Prog_Group_Bookmarks || group == Prog_Group_Places || own) && hot && !state->sidebar.drag && !Prog_PinnedRow(state, group, index)) {
            b32 removeHot = UI->hotKey == removeKey;
            f32 size = floorf(m->line * 1.3f);
            UI_SetNextPrefWidth(UI_Pixels(size));
            UI_SetNextPrefHeight(UI_Pixels(size));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextFont(m->icons);
            UI_SetNextColors((UI_Colors){ .background = Prog_Ink(Prog_Ink_Active), .text = removeHot ? theme->text : theme->icon });
            // An x, as everything that removes or deletes something from a list has.
            UI_SetNextText(group != Prog_Group_Places ? Icon_X : faded ? Icon_Plus : Icon_Minus);
            UI_Block *remove = UI_AddBlockFromKey(removeKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (removeHot ? UI_Flag_DrawBackground : 0));
            UI_Interaction removing = UI_InteractionFromBlock(remove);
            if (removing.clicked && group == Prog_Group_Bookmarks) Prog_QueueCommand(state, Prog_CommandKind_RemoveBookmark, index, 0, removing.clickOrder);
            if (removing.clicked && group == Prog_Group_Places) Prog_QueueCommand(state, Prog_CommandKind_PlaceHiddenToggle, index, 0, removing.clickOrder);
            if (removing.clicked && own) Prog_QueueCommand(state, Prog_CommandKind_GroupItemRemove, (u64)group, 0, removing.clickOrder)->target = index;
        }
    }
}

// A row of the sidebar's in its slot, `m->row` tall: the row a control tall, as Sonora's are, and lit that tall, the rest of the slot the
// room apart from the next.
function void Prog__SidebarItem(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m)
{
    f32 apart = Prog__SidebarRowGap(m), above = floorf(apart * 0.5f);
    Prog_Metrics own = *m;
    own.row = m->row - apart;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, above, 0, apart - above });
    UI_Parent(UI_AddBlock(0)) Prog__SidebarRow(state, group, index, name, path, drive, faded, &own);
}

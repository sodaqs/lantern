// A menu as it is drawn, each submenu in a panel of its own beside the one that opened it.

typedef struct Prog_MenuPlace {
    u32 first, count;
    f32 x, y;
    f32 openerWidth;  // width of the panel that opened this one; 0 for the top level
    b32 leftward;     // the panel that opened this one opened to the left of its own opener
} Prog_MenuPlace;

// The quick actions' icons.
function String Prog_QuickActionIcon(u32 action)
{
    const String icons[Prog_QuickAction_Count] = { Icon_Scissors, Icon_Copy, Icon_TextCursorInput, Icon_Trash2 };
    return action < Prog_QuickAction_Count ? icons[action] : (String){0};
}

// The quick actions' row of the selection's menu, `y` down inside its padding and `width` across: buttons for cut, copy, rename and delete,
// each running the command for the selection and closing the menu, with a line between it and the items under it.
function void Prog__QuickActions(Prog_State *state, f32 y, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 line = m->separator, gap = floorf(4.0f * m->scale + 0.5f), buttonWidth = floorf(MinF32(width / (f32)Max(state->options.quickCount, 1u), Prog_ToolbarButtonWidth(m) * 1.6f));
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Block *row = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(row) {
        for (u32 k = 0; k < state->options.quickCount; ++k) {
            u32 action = state->options.quickOrder[k];
            UI_Interaction press = Prog_TextButton(StrFormat(&state->frameArena, "QuickAction/%u", action), Prog_QuickActionIcon(action), m->icons, UI_Pixels(buttonWidth), height, 0,
                                                   theme->icon, theme->text, theme->iconDisabled, Prog_CommandAvailable(state, Prog_QuickActionCommands[action]), m);
            // Its command's name and hotkeys, drawn over the menu as the tips of a menu's own buttons are.
            Prog_DescribeTooltip(state, Prog_QuickActionCommands[action], (String){0});
            Prog_TooltipAbove(state);
            if (press.clicked) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, press.clickOrder);
                Prog_QueueCommand(state, Prog_QuickActionCommands[action], action == Prog_QuickAction_Copy, 0, press.clickOrder);
            }
        }
    }
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y + height + gap });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(line));
    UI_SetNextColors((UI_Colors){ .background = Prog_PopupLine() });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// A system menu item that runs a Lantern command, as one, so that it shows the command's hotkeys and a choice its ring; NULL for the rest.
function const Prog_MenuCommand *Prog__OwnMenuCommand(const P_MenuItem *item, Prog_MenuCommand *own)
{
    if (item->action != P_MenuAction_Command) return NULL;
    *own = (Prog_MenuCommand){ .kind = (u16)item->id, .label = item->label, .checked = item->isDefault, .toggle = item->choice, .radio = item->choice };
    return own;
}

// The Lantern command that does what a system menu's verb does, whose hotkeys its row shows; None for the rest.
function Prog_CommandKind Prog__VerbCommand(String verb)
{
    if (StrIsEqual(verb, S("cut"))) return Prog_CommandKind_CutSelection;
    if (StrIsEqual(verb, S("copy"))) return Prog_CommandKind_CopySelection;
    if (StrIsEqual(verb, S("paste"))) return Prog_CommandKind_Paste;
    if (StrIsEqual(verb, S("delete"))) return Prog_CommandKind_Trash;
    if (StrIsEqual(verb, S("rename"))) return Prog_CommandKind_Rename;
    return Prog_CommandKind_None;
}

// A menu level as it is put together: its rows, what their columns and the bands over them take, and the panel's place.
typedef struct Prog__MenuOpenLevel {
    u32 index;
    Prog_MenuPlace place;
    b32 search;       // the system menu's top level, with its search field over the items and a star on the highlighted one, which pins it to the top
    b32 quick;        // under the field is a row of buttons for the selection's commonest commands
    b32 flat;         // with inline submenus, the top level holds the open submenus' items too
    // The rows by their items' places in the menu, how deep each is in the open submenus, and the chips of its hotkeys, up to three each.
    u32 *visible;
    u32 shown;
    u8 *depths;
    Prog_HotkeyChip *chips;
    u32 *chipCounts;
    u16 *chipKinds;   // the command the chips are of
    f32 rowWidth;     // the widest row's label and its chips
    f32 itemHeight, line, band, pad, indent, iconLeft, iconColumn, chipGap, box, star, arrow; // `band` is what a line between rows takes
    f32 fieldInset, fieldHeight, searchHeight, quickButton, quickHeight;
    f32 x, y, width, height, gutter; // the panel
    b32 scrolls;
    // Each row's key, its place in the list and where it is on its way there, and inline, the row whose submenu it is in, the row before it
    // that is less deep, or UINT32_MAX.
    UI_Key *keys;
    f32 *placed, *slid;
    u32 *owners;
    f32 rowsHeight, across;
} Prog__MenuOpenLevel;

// Measures the rows of `level` and the bands over them, and finds the rows' hotkeys.
function void Prog__MenuMeasure(Prog_State *state, Prog__MenuOpenLevel *level, const Prog_Metrics *m)
{
    // Rows inset from the panel edge, an icon column that every label lines up after, and hairline separators with a little room around them.
    level->indent = floorf(24.0f * m->scale + 0.5f);
    level->itemHeight = m->row;
    level->line = m->separator, level->band = level->line + 2 * floorf(4.0f * m->scale + 0.5f);
    level->pad = floorf(6.0f * m->scale + 0.5f);
    // Lantern's own menus show each hotkey in a chip and toggles as a box at the end.
    level->chipGap = floorf(3.2f * m->scale + 0.5f);
    level->box = Prog_CheckSize(m);
    level->chips = ArenaPushArray(&state->frameArena, Max(level->shown, 1u) * 3, Prog_HotkeyChip);
    level->chipCounts = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u32);
    level->chipKinds = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u16);
    level->iconLeft = floorf(10.0f * m->scale + 0.5f);
    level->iconColumn = (f32)state->icons.size + floorf(10.0f * m->scale + 0.5f);
    // The search field is a band across the top, over a line and a little room before the items.
    level->fieldInset = ceilf(m->stroke), level->fieldHeight = floorf(38.0f * m->scale + 0.5f);
    level->searchHeight = level->search ? level->fieldInset + level->fieldHeight + level->line : 0;
    level->quickButton = Prog_ToolbarButtonHeight(m);
    level->quickHeight = level->quick ? level->quickButton + level->band : 0;
    // The widest row's label and its chips together, rather than the longest label and the most chips of any rows.
    level->rowWidth = 0, level->height = 2 * level->pad + level->searchHeight + level->quickHeight;
    b32 anySubmenu = false;
    for (u32 i = 0; i < level->shown; ++i) {
        const P_MenuItem *item = Prog_MenuItemAt(state, level->visible[i]);
        level->height += item->separator ? level->band : level->itemHeight;
        f32 labelWidth = R_TextWidth(m->font, item->label) + level->depths[i] * level->indent, hotkeyWidth = 0;
        anySubmenu |= item->childCount != 0;
        if (!item->separator) {
            // A system item shows the hotkeys of the Lantern command that does the same.
            Prog_MenuCommand own;
            const Prog_MenuCommand *command = state->menu.commands ? &state->menu.commands[level->visible[i]] : Prog__OwnMenuCommand(item, &own);
            u32 mouse = command && command->mouse.length ? 1 : 0;
            if (mouse) level->chips[i * 3] = (Prog_HotkeyChip){ .text = command->mouse, .slot = UINT8_MAX };
            Prog_CommandKind kind = command ? (Prog_CommandKind)(command->hotkeysOf ? command->hotkeysOf : command->kind) : Prog__VerbCommand(item->verb);
            level->chipKinds[i] = (u16)kind;
            level->chipCounts[i] = mouse + (kind ? Prog_HotkeyChips(&state->frameArena, state, kind, level->chips + i * 3 + mouse, 3 - mouse) : 0);
            f32 end = command && command->toggle ? level->box + m->gap : 0;
            for (u32 c = 0; c < level->chipCounts[i]; ++c) end += Prog_HotkeyChipWidth(&level->chips[i * 3 + c], m) + level->chipGap;
            if (end > 0) hotkeyWidth = end + m->inset - floorf(5.6f * m->scale + 0.5f);
        }
        level->rowWidth = MaxF32(level->rowWidth, labelWidth + hotkeyWidth);
    }
    level->arrow = anySubmenu ? m->line * 1.5f : 0;
    level->star = level->search ? floorf(24.0f * m->scale + 0.5f) : 0;
}

// Finds where the panel of `level` goes, inside the window, and how large it is as it opens.
function void Prog__MenuPlacePanel(Prog_State *state, Prog__MenuOpenLevel *level, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect;
    // A menu taller than the window fits it and scrolls, with a bar in a gutter on the right; one with inline submenus keeps where it opened, below which
    // it has the room.
    b32 placedBefore = level->flat && state->menu.topSerial == state->menu.serial + 1;
    f32 limit = placedBefore ? view.y1 - state->menu.top : view.y1 - view.y0;
    // The top level of a menu at the pointer opens to its left where it has no room to the right, and up from it where it has none below,
    // so that its first items stay by the pointer; where neither side has the room, it takes the side with more, which it fills and scrolls.
    b32 flips = level->index == 0 && state->menu.flips && state->menu.right <= 0 && !level->flat, upward = false;
    if (flips) {
        f32 roomBelow = view.y1 - level->place.y, roomAbove = state->menu.above - view.y0;
        upward = level->height > roomBelow && roomAbove > roomBelow;
        limit = MinF32(limit, upward ? roomAbove : roomBelow);
    }
    level->scrolls = level->height > limit;
    if (flips) level->height = MinF32(level->height, limit);
    level->gutter = level->scrolls ? Prog_ScrollGutter(m) : 0;
    // Wide enough for the search field's hint beside its two buttons, a little apart from them.
    f32 hintWidth = level->search ? R_TextWidth(m->font, Tr("Select a system command...")) : 0;
    f32 fieldWidth = level->search ? level->iconLeft + level->iconColumn + hintWidth + floorf(8.0f * m->scale + 0.5f) + 2 * Prog_ToolbarButtonWidth(m) + 2 * level->pad : 0;
    // Apart from the panel that opened it, which it is as high as the row of.
    f32 apart = level->place.openerWidth > 0 ? floorf(4.0f * m->scale + 0.5f) : 0;
    level->width = floorf(MinF32(MaxF32(MaxF32(level->rowWidth + level->iconLeft + level->iconColumn + m->inset + level->arrow + level->star + 2 * level->pad, fieldWidth), m->line * 12),
                                 m->line * 36)) + level->gutter;
    if (level->flat) level->width = floorf(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuWidth/%u", state->menu.serial)), level->width, level->width) + 0.5f);
    level->x = level->index == 0 && state->menu.right > 0 ? state->menu.right - level->width : level->place.x;
    level->y = level->place.y;
    // Submenus open to the right of their item, or to the left when there is no room; a menu pushed in from the right edge keeps a margin.
    // A submenu goes on to the side the menus have been opening to while there is room, so that it does not cover the panel before.
    if (flips && level->x + level->width > view.x1 && level->x - level->width >= view.x0) level->x = MinF32(level->x - level->width, view.x1 - level->width);
    else if (level->place.leftward && level->x - level->place.openerWidth - level->width - apart >= view.x0) level->x -= level->place.openerWidth + level->width + apart;
    else if (level->x + level->width + apart > view.x1) level->x = apart > 0 ? level->x - level->place.openerWidth - level->width - apart : view.x1 - level->width - floorf(4.0f * m->scale + 0.5f);
    else level->x += apart;
    if (upward) level->y = state->menu.above - MinF32(level->height, limit);
    if (level->y + level->height > view.y1) level->y = view.y1 - level->height;
    level->x = floorf(MaxF32(view.x0, level->x));
    level->y = floorf(MaxF32(view.y0, level->y));
    level->height = floorf(MinF32(level->height, flips ? limit : view.y1 - view.y0) + 0.5f);
    if (upward) level->y = floorf(MaxF32(view.y0, MinF32(state->menu.above - level->height, view.y1 - level->height)));
    // Inline, the menu grows and shrinks with the submenus opening in it, as its rows slide.
    if (level->flat) {
        // It stays where it opened, and once it reaches the window's bottom its rows scroll.
        if (state->menu.topSerial != state->menu.serial + 1) {
            state->menu.top = level->y;
            state->menu.topSerial = state->menu.serial + 1;
        }
        level->y = state->menu.top;
        level->height = floorf(MinF32(UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuHeight/%u", state->menu.serial)), level->height, level->height), view.y1 - level->y) + 0.5f);
    }
}

// The search field over the system menu's items, with the menu editor's button and the one that closes the menu, and the line under it.
function void Prog__MenuSearchField(Prog_State *state, const Prog__MenuOpenLevel *level, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 bandX = level->fieldInset - level->pad, bandY = level->fieldInset - level->pad, bandWidth = level->width - 2 * level->fieldInset;
    UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY });
    UI_SetNextPrefWidth(UI_Pixels(bandWidth));
    UI_SetNextPrefHeight(UI_Pixels(level->fieldHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ level->pad - level->fieldInset, 0, level->pad - level->fieldInset, 0 });
    UI_Block *field = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(field) {
        Prog_Spacer(UI_Pixels(level->iconLeft), UI_Pixels(level->fieldHeight));
        Prog_SearchIcon(level->iconColumn, level->fieldHeight, theme->textDim, 0, 0, m);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(level->fieldHeight));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            if (!state->menu.search.length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((level->fieldHeight - m->line) * 0.5f) });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Select a system command..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog_EditContents(&state->menu.search, 0, floorf((level->fieldHeight - m->line) * 0.5f), true, m);
        }
        // A pencil opens the menu editor in its place, a little apart from the text; a little smaller than the icons, as it fills more of
        // its square than the cross beside it.
        Prog_Spacer(UI_Pixels(floorf(8.0f * m->scale + 0.5f)), UI_Pixels(level->fieldHeight));
        UI_Interaction pencil = Prog_TextButton(S("MenuEditOpen"), Icon_Pencil, m->iconsMedium, UI_Pixels(Prog_ToolbarButtonWidth(m)), Prog_ToolbarButtonHeight(m), 0, theme->icon, theme->text,
                                                theme->iconDisabled, true, m);
        if (pencil.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuEditOpen, 0, 0, pencil.clickOrder);
        Prog_PopupTooltip(state, Tr("Edit menu: hide items and change their order"));
        // A button at its end closes the menu, in the middle of the field's height and as far from its end as from its top.
        UI_Interaction close = Prog_CloseButton(S("MenuSearchClose"), m);
        if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, close.clickOrder);
        Prog_Spacer(UI_Pixels(MaxF32(0, floorf((level->fieldHeight - Prog_ToolbarButtonHeight(m)) * 0.5f) - (level->pad - level->fieldInset))), UI_Pixels(level->fieldHeight));
    }
    UI_SetNextFloatingOffset((UI_Vec2){ bandX, bandY + level->fieldHeight });
    UI_SetNextPrefWidth(UI_Pixels(bandWidth));
    UI_SetNextPrefHeight(UI_Pixels(level->line));
    UI_SetNextColors((UI_Colors){ .background = Prog_PopupLine() });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    Prog_Spacer(UI_Flex(), UI_Pixels(level->searchHeight));
}

// Finds where each row goes in the list and where it is on its way there.
// Rows are keyed by their item rather than their place and each slides to where it now is, so that one pinned to the top travels up over
// the others while they move down to make room for it.
function void Prog__MenuSlideRows(Prog_State *state, Prog__MenuOpenLevel *level)
{
    level->keys = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), UI_Key);
    level->placed = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), f32);
    level->slid = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), f32);
    // Inline, each row of an open submenu goes by the item it opened under, the row before it one less deep.
    level->owners = ArenaPushArray(&state->frameArena, Max(level->shown, 1u), u32);
    level->rowsHeight = 0, level->across = level->width - 2 * level->pad - level->gutter;
    for (u32 i = 0; i < level->shown; ++i) {
        const P_MenuItem *item = Prog_MenuItemAt(state, level->visible[i]);
        level->owners[i] = UINT32_MAX;
        for (u32 j = i; level->depths[i] && j-- > 0;) if (level->depths[j] < level->depths[i]) { level->owners[i] = j; break; }
        // A line goes by the row above it; a menu may hold one command twice, so each copy has a number of its own.
        u32 copy = 0;
        for (u32 j = 0; j < i; ++j) {
            const P_MenuItem *other = Prog_MenuItemAt(state, level->visible[j]);
            copy += other->id == item->id && StrIsEqual(other->label, item->label);
        }
        String identity = StrFormat(&state->frameArena, "Menu/%u/%u/%S/%u", level->index, item->id, item->label, copy);
        level->keys[i] = item->separator && i ? UI_KeyFromStr(level->keys[i - 1], S("Line")) : UI_KeyFromStr(0, identity);
        level->placed[i] = level->rowsHeight;
        level->rowsHeight += item->separator ? level->band : level->itemHeight;
    }
    for (u32 i = 0; i < level->shown; ++i) {
        // The rows of a submenu that opens start drawn up under its item by all their height, and slide down with the rows after them.
        f32 start = level->placed[i];
        if (level->owners[i] != UINT32_MAX) {
            u32 owner = level->owners[i], end = owner + 1;
            while (end < level->shown && level->depths[end] > level->depths[owner]) ++end;
            start -= (end < level->shown ? level->placed[end] : level->rowsHeight) - level->placed[owner] - level->itemHeight;
        }
        level->slid[i] = UI_Animate(UI_KeyFromStr(level->keys[i], S("Y")), level->placed[i], start);
    }
}

// The line that the row at `rowY` is, in the middle of its room and across the rows.
function void Prog__MenuRowLine(const Prog__MenuOpenLevel *level, f32 rowY)
{
    UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY + floorf((level->band - level->line) * 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(level->across));
    UI_SetNextPrefHeight(UI_Pixels(level->line));
    UI_SetNextColors((UI_Colors){ .background = Prog_PopupLine() });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// What shows at the end of the row `key` whether a toggle is on: a check box, or a ring for one of a few choices. One that cannot be changed is dim.
function void Prog__MenuRowToggle(const Prog__MenuOpenLevel *level, UI_Key key, b32 radio, b32 checked, b32 enabled, b32 highlighted, const Prog_Metrics *m)
{
    UI_SetNextPrefWidth(UI_Pixels(level->box));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    if (!enabled) UI_SetNextOpacity(Prog_DisabledOpacity);
    UI_Block *slot = UI_AddBlock(0);
    UI_Key markKey = UI_KeyFromStr(key, S("Toggle"));
    UI_Parent(slot) {
        if (radio) Prog_RadioMark(markKey, checked, enabled && highlighted, m);
        else Prog_CheckBox(markKey, checked, false, enabled && highlighted, 0, m);
    }
}

// What row `i` shows, from its icon to the arrow of its submenu.
function void Prog__MenuRowContents(Prog_State *state, const Prog__MenuOpenLevel *level, u32 i, b32 enabled, b32 highlighted, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 index = level->visible[i];
    const P_MenuItem *item = Prog_MenuItemAt(state, index);
    // Looked up as it is drawn, as a full icon atlas can give its cell to another.
    const Prog_Icon *icon = Prog_ImageIcon(state, item->icon);
    Prog_MenuCommand own;
    const Prog_MenuCommand *command = state->menu.commands ? &state->menu.commands[index] : Prog__OwnMenuCommand(item, &own);
    R_Color color = !enabled ? theme->textDim : command && command->danger ? theme->danger : theme->text;
    // An open submenu's items sit in from its item's.
    if (level->depths[i]) Prog_Spacer(UI_Pixels(level->depths[i] * level->indent), UI_Pixels(level->itemHeight));
    UI_SetNextPrefWidth(UI_Pixels(level->iconColumn));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
    if (icon) UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, enabled ? (R_Color){ 1, 1, 1, 1 } : (R_Color){ 1, 1, 1, 0.4f });
    // A glyph of its own, or a check for the chosen one of a set.
    String glyph = command && command->icon.length ? command->icon : command && item->isDefault && !command->toggle ? Icon_Check : (String){0};
    if (!icon && glyph.length) {
        UI_SetNextFont(m->icons);
        UI_SetNextColors((UI_Colors){ .text = !enabled ? theme->iconDisabled : command->danger ? color : highlighted || !command->icon.length ? theme->text : theme->icon });
        UI_SetNextText(glyph);
    }
    UI_AddBlock(icon ? UI_Flag_DrawImage : glyph.length ? UI_Flag_DrawText : 0);
    Prog_Label(item->label, UI_Flex(), level->itemHeight, 0, color, 0);
    // The star pins the item to the top of the system's menus, or unpins it; a pinned one shows it lit.
    b32 pinned = level->search && Prog_MenuPinned(state, item->label);
    if (level->search && !item->childCount && (highlighted || pinned)) {
        UI_Interaction pin = Prog_TextButton(StrFormat(&state->frameArena, "MenuPin/%u/%u", item->id ? item->id : index, i), Icon_Star, m->icons, UI_Pixels(level->star), level->itemHeight, 0,
                                             pinned && !highlighted ? theme->textMatch : theme->text, pinned && !highlighted ? theme->textMatch : theme->text, theme->iconDisabled, true, m);
        if (pin.clicked) Prog_QueueCommand(state, Prog_CommandKind_MenuPinToggle, index, 0, pin.clickOrder);
    } else if (level->search) {
        Prog_Spacer(UI_Pixels(level->star), UI_Pixels(level->itemHeight));
    }
    for (u32 c = 0; c < level->chipCounts[i]; ++c) {
        Prog_HotkeyChipButton(state, StrFormat(&state->frameArena, "Menu/%u", index), (Prog_CommandKind)level->chipKinds[i], &level->chips[i * 3 + c], level->itemHeight, highlighted, m);
        Prog_Spacer(UI_Pixels(level->chipGap), UI_Pixels(level->itemHeight));
    }
    if (command && command->toggle) {
        Prog_Spacer(UI_Pixels(m->gap - level->chipGap), UI_Pixels(level->itemHeight));
        Prog__MenuRowToggle(level, level->keys[i], command->radio, item->isDefault, enabled, highlighted, m);
    }
    if (command || level->chipCounts[i]) Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(level->itemHeight));
    if (item->childCount) {
        b32 expanded = level->flat && Prog_MenuIsExpanded(state, index);
        Prog_IconBlock(Prog_FoldGlyph(level->keys[i], expanded), level->arrow, level->itemHeight, highlighted ? theme->text : theme->icon, 0.5f, m);
    }
}

// Row `i` at `rowY` in `list`, an item to choose. True while it has its submenu open, whose place goes to `child`.
function b32 Prog__MenuRow(Prog_State *state, const Prog__MenuOpenLevel *level, UI_Block *list, u32 i, f32 rowY, b32 moving, Prog_MenuPlace *child, const Prog_Metrics *m)
{
    u32 index = level->visible[i];
    const P_MenuItem *item = Prog_MenuItemAt(state, index);
    b32 enabled = !item->disabled || item->childCount;
    UI_Key key = level->keys[i];
    // Moving the mouse onto an item decides the highlight and which submenu is open, as in native menus; the keyboard takes over until the mouse
    // moves to another item.
    // Rows sliding under a still pointer do not take the highlight from the keyboard's or the pinned row's.
    // Inline, pointing only lights an item; a click opens its submenu.
    if (enabled && UI->hotKey == key && state->menu.pointerMoved) {
        state->menu.highlight = index;
        state->menu.depth = level->index;
        if (item->childCount && level->index < CArrayCount(state->menu.path) && !level->flat) {
            state->menu.path[level->index] = index;
            state->menu.depth = level->index + 1;
        }
    }
    b32 open = !level->flat && level->index < state->menu.depth && state->menu.path[level->index] == index;
    // The row on its way covers those it passes in the menu's own color, unlit until it is in place.
    b32 highlighted = enabled && !moving && (open || state->menu.highlight == index);
    R_Color wash = moving ? Prog_ReadableFill() : Prog_RowWash(key, highlighted, false);
    UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY });
    UI_SetNextPrefWidth(UI_Pixels(level->across));
    UI_SetNextPrefHeight(UI_Pixels(level->itemHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ level->iconLeft, 0, 0, 0 });
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextColors((UI_Colors){ .background = wash });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_Floating | (wash.a > 0 ? UI_Flag_DrawBackground : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
    // A highlight the keyboard moved scrolls into sight; the rows' places are the last layout's, in the list's content.
    // A first frame has no layout yet to go by, so it waits for the next.
    if (level->scrolls && state->menu.reveal && state->menu.highlight == index && state->menu.depth == level->index && row->rect.y1 > row->rect.y0 && list->rect.y1 > list->rect.y0) {
        f32 top = row->rect.y0 - list->rect.y0 + list->scrollShown.y, room = list->rect.y1 - list->rect.y0;
        if (top < list->scrollOffset.y) list->scrollOffset.y = top;
        if (top + level->itemHeight > list->scrollOffset.y + room) list->scrollOffset.y = top + level->itemHeight - room;
        state->menu.reveal = false;
    }
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    if (interaction.clicked && !item->childCount) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, index, 0, interaction.clickOrder);
    } else if (interaction.clicked && level->flat) {
        Prog_QueueCommand(state, Prog_CommandKind_ContextMenuExpand, index, 0, interaction.clickOrder);
    }
    UI_Parent(row) {
        Prog__MenuRowContents(state, level, i, enabled, highlighted, m);
    }
    if (open) {
        // The submenu's first row is level with its own.
        f32 top = level->y + level->searchHeight + level->quickHeight + rowY;
        *child = (Prog_MenuPlace){ item->firstChild, item->childCount, level->x + level->width, floorf(top), level->width, level->place.openerWidth > 0 && level->x < level->place.x };
    }
    return open;
}

// The rows of `level`, in a list of their own under the search field, which scrolls when they do not fit. True when one has its submenu open, whose place
// goes to `child`.
function b32 Prog__MenuRows(Prog_State *state, Prog__MenuOpenLevel *level, Prog_MenuPlace *child, const Prog_Metrics *m)
{
    b32 result = false;
    String listName = StrFormat(&state->frameArena, "MenuList/%u/%u/%u", state->menu.serial, level->index, level->place.first);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, level->height - 2 * level->pad - level->searchHeight - level->quickHeight)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, level->gutter, 0 });
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, listName), UI_Flag_Clip | (level->scrolls ? UI_Flag_Scrollable : 0));
    Prog__MenuSlideRows(state, level);
    UI_Parent(list) for (u32 pass = 0; pass < 2; ++pass) for (u32 i = 0; i < level->shown; ++i) {
        // The row just pinned or unpinned is drawn last, over those it passes on its way.
        // Each row goes in the list again, out of the clip the one before may have gone in.
        UI_PopParent(list);
        u32 index = level->visible[i];
        const P_MenuItem *item = Prog_MenuItemAt(state, index);
        b32 moving = level->index == 0 && state->menu.moved.length && StrIsEqual(item->label, state->menu.moved) && fabsf(level->slid[i] - level->placed[i]) > 0.5f;
        if (moving != (pass == 1)) continue;
        // Rounded rather than floored, or a row easing down sits a pixel short through the tail of the ease and then jumps.
        f32 rowY = floorf(level->slid[i] - list->scrollShown.y + 0.5f);
        // A submenu's rows show only below the item they opened under, out of which they slide; each is drawn in a clip from there down.
        if (level->owners[i] != UINT32_MAX) {
            f32 from = floorf(level->slid[level->owners[i]] - list->scrollShown.y + 0.5f) + level->itemHeight;
            UI_SetNextFloatingOffset((UI_Vec2){ 0, from });
            UI_SetNextPrefWidth(UI_Pixels(level->across));
            UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, level->height - from)));
            UI_Block *below = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_PushParent(below);
            rowY -= from;
        }
        if (item->separator) {
            Prog__MenuRowLine(level, rowY);
            continue;
        }
        result |= Prog__MenuRow(state, level, list, i, rowY, moving, child, m);
    }
    // The rows float, so the list scrolls by a stand-in as tall as they are.
    UI_Parent(list) Prog_Spacer(UI_Pixels(level->across), UI_Pixels(level->rowsHeight));
    if (level->scrolls) Prog_ScrollBar(list, level->itemHeight, listName, 1, m);
    return result;
}

// One menu level as a floating panel, kept inside the window.
// Sets `child` when one of its items has its submenu open.
function b32 Prog__MenuPanel(Prog_State *state, u32 index, Prog_MenuPlace place, const Prog_Metrics *m, Prog_MenuPlace *child)
{
    // The system menu's top level has its search field over the items, and stays open with nothing found.
    b32 search = index == 0 && !state->menu.commands;
    Prog__MenuOpenLevel made = { .index = index, .place = place, .search = search, .quick = search && state->menu.quick && state->options.quickCount,
                                 .flat = index == 0 && Prog_MenuInline(state) }, *level = &made;
    u32 room = level->flat ? Prog_MenuInlineRoom(state) : Max(level->place.count, 1u);
    level->visible = ArenaPushArray(&state->frameArena, room, u32);
    level->depths = ArenaPushArray(&state->frameArena, room, u8);
    String filter = Prog_MenuFilter(state, level->index);
    level->shown = level->flat ? Prog_MenuInlineVisible(state, level->visible, level->depths) : Prog_MenuVisible(&state->menu.content, level->place.first, level->place.count, filter, level->visible);
    if (!level->shown && !level->search) return false;
    Prog__MenuMeasure(state, level, m);
    Prog__MenuPlacePanel(state, level, m);
    // Each menu and each submenu comes as a popup does, and goes as one.
    R_Rect view = UI->root->rect;
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuReveal/%u/%u", level->index, level->place.first)), m);
    Prog_Popup popup = { .x = level->x - view.x0, .y = level->y - view.y0, .width = level->width, .height = level->height, .radius = m->panel, .opacity = look.opacity,
                         .scale = look.scale, .lift = look.lift, .edge = m->stroke, .fill = Prog_CurrentTheme()->menu, .padding = { level->pad, level->pad, level->pad, level->pad } };
    // Clickable so that clicks on the padding do not reach the catcher behind it, nor right clicks what is under it.
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, StrFormat(&state->frameArena, "MenuPanel/%u", level->index)), &popup, UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable, m);
    if (level->index < CArrayCount(state->menu.rects)) {
        state->menu.rects[level->index] = panel->rect;
        if (level->index + 1 < CArrayCount(state->menu.rects)) state->menu.rects[level->index + 1] = (R_Rect){0};
    }
    b32 result = false;
    UI_Parent(panel) {
        if (level->search) Prog__MenuSearchField(state, level, m);
        // Always under the search field, whichever way the menu opened, so that the buttons are where the hand expects them.
        if (level->quick) {
            Prog__QuickActions(state, level->searchHeight, level->width - 2 * level->pad, level->quickButton, m);
            Prog_Spacer(UI_Flex(), UI_Pixels(level->quickHeight));
        }
        result = Prog__MenuRows(state, level, child, m);
    }
    return result;
}

function void Prog_ContextMenu(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->menu.open) return;
    // Clicks anywhere else close the menu and go no further; a right click goes on to open the menu of what it is on.
    UI_SetNextPrefWidth(UI_Pixels(UI->root->rect.x1 - UI->root->rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(UI->root->rect.y1 - UI->root->rect.y0));
    // The panels blur what is behind the menu as it was before any of them, with no panel's shadow or tint in another's blur.
    UI_SetNextBlurSource(1);
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("MenuCatcher")), UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_MiddleMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction interaction = UI_InteractionFromBlock(catcher);
    if (interaction.pressed) Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, interaction.pressOrder);
    state->menu.pointerMoved = UI->mouse.x != state->menu.pointer.x || UI->mouse.y != state->menu.pointer.y;
    state->menu.pointer = UI->mouse;
    // Each open level is its own top-level panel, so no panel clips the next.
    Prog_MenuPlace place = { .count = state->menu.content.rootCount, .x = state->menu.at.x, .y = state->menu.at.y };
    for (u32 level = 0; level <= CArrayCount(state->menu.path); ++level) {
        Prog_MenuPlace child = {0};
        if (!Prog__MenuPanel(state, level, place, m, &child)) break;
        place = child;
    }
    UI_SetNextBlurSource(2);
    UI_AddBlock(UI_Flag_Floating);
    state->menu.hot = UI->hotKey;
}

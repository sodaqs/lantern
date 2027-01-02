// The window: its frame, the sidebar, the panels as a sheet beside it, and what is over them.

// The layout tree below `node` filling `rect`, its splits parted by dividers that drag to resize; `area` is the whole tree's rect.
function void Prog__Layout(Prog_State *state, u32 node, R_Rect rect, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_Split *split = &state->splits[node];
    if (split->kind == Prog_SplitKind_Panel) {
        // The zoomed panel is drawn over the others; its place here stays empty.
        if (split->panel == state->browser.zoomShownPanel) {
            state->browser.zoomFrom = rect;
            Prog_Spacer(UI_Pixels(rect.x1 - rect.x0), UI_Pixels(rect.y1 - rect.y0));
            return;
        }
        u32 index = Prog_PanelIndex(state, split->panel);
        if (index != UINT32_MAX) Prog_PanelUI(state, index, rect, area, scale, m);
        return;
    }
    if (split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) return;
    b32 across = split->kind == Prog_SplitKind_Horizontal;
    f32 length = across ? rect.x1 - rect.x0 : rect.y1 - rect.y0, line = m->separator, ratio = split->ratio > 0 ? split->ratio : 0.5f;
    b32 closesFirst = state->browser.closingPanel && state->splits[split->first].kind == Prog_SplitKind_Panel && state->splits[split->first].panel == state->browser.closingPanel;
    b32 closesSecond = state->browser.closingPanel && state->splits[split->second].kind == Prog_SplitKind_Panel && state->splits[split->second].panel == state->browser.closingPanel;
    f32 first = floorf(MaxF32(0, length - line) * ratio + 0.5f);
    if (closesFirst || closesSecond) {
        // The side that stays fills the split at once, with the window's buttons and corners its own, and the closing side slides off over it
        // past its edge, at its own size, uncovering it.
        f32 t = MinF32(1, (f32)(UI->nowMicroseconds - state->browser.closingSince) / (f32)Prog_ClosingMicroseconds), eased = 1 - (1 - t) * (1 - t) * (1 - t);
        UI_KeepAnimating();
        R_Rect gone = rect;
        if (closesSecond) { if (across) gone.x0 = rect.x0 + first + line; else gone.y0 = rect.y0 + first + line; }
        else              { if (across) gone.x1 = rect.x0 + first;        else gone.y1 = rect.y0 + first; }
        f32 size = across ? gone.x1 - gone.x0 : gone.y1 - gone.y0, travel = floorf((size + line) * eased + 0.5f) * (closesSecond ? 1.0f : -1.0f);
        R_Rect moved = across ? (R_Rect){ gone.x0 + travel, gone.y0, gone.x1 + travel, gone.y1 } : (R_Rect){ gone.x0, gone.y0 + travel, gone.x1, gone.y1 + travel };
        UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
        UI_Block *box = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(box) {
            Prog__Layout(state, closesFirst ? split->second : split->first, rect, area, scale, m);
            UI_SetNextFloatingOffset((UI_Vec2){ moved.x0 - rect.x0, moved.y0 - rect.y0 });
            UI_SetNextPrefWidth(UI_Pixels(moved.x1 - moved.x0));
            UI_SetNextPrefHeight(UI_Pixels(moved.y1 - moved.y0));
            UI_Block *sliding = UI_AddBlock(UI_Flag_Floating);
            UI_Parent(sliding) Prog__Layout(state, closesFirst ? split->first : split->second, moved, area, scale, m);
        }
        return;
    }
    R_Rect a = rect, b = rect;
    if (across) { a.x1 = rect.x0 + first; b.x0 = a.x1 + line; }
    else        { a.y1 = rect.y0 + first; b.y0 = a.y1 + line; }
    UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
    UI_SetNextChildrenLayout(across ? UI_Layout_Horizontal : UI_Layout_Vertical);
    UI_Block *box = UI_AddBlock(0);
    UI_Parent(box) {
        Prog__Layout(state, split->first, a, area, scale, m);
        // Keys here are the window's, not the last built panel's.
        UI->keySeed = 0;
        UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Divider/%u", node));
        UI_SetNextPrefWidth(UI_Pixels(across ? line : rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(across ? rect.y1 - rect.y0 : line));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_Block *divider = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable);
        if (UI->hotKey == key || UI->activeKey == key) state->cursor = across ? PlatformCursor_ResizeHorizontal : PlatformCursor_ResizeVertical;
        // Through the title bar it gives way to the bar, under the window's top border, so that the strips on either side meet.
        if (across && rect.y0 <= area.y0) UI_Parent(divider) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, line });
            UI_SetNextPrefWidth(UI_Pixels(line));
            UI_SetNextPrefHeight(UI_Pixels(Prog_TitleStripHeight(m) - line));
            UI_SetNextColors((UI_Colors){ .background = theme->caption });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_Interaction drag = UI_InteractionFromBlock(divider);
        if (drag.active && drag.isDragging && length > line) {
            f32 at = (across ? UI->mouse.x - rect.x0 : UI->mouse.y - rect.y0) / (length - line);
            Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_ResizeSplit, node, 0, 0);
            command->target = (u64)(UI_Clamp(at, 0, 1) * 1e6f);
            command->panel = 0;
        }
        Prog__Layout(state, split->second, b, area, scale, m);
    }
}

// The radius of the sheet the panels lie on where it meets the sidebar, as Sonora rounds its page at its default corners.
function f32 Prog__SheetRadius(const Prog_Metrics *m)
{
    return floorf(9.0f * m->scale + 0.5f);
}

// The sheet's rounded corner at `x`, `y`, the top left of its edge: the chrome's color outside its curve, over what the panel under it draws
// there, and its edge round the curve, which the strip's line and the sidebar's edge run on from. A clear chrome is the window, which the
// sheet's own tint leaves outside its curve.
function void Prog__SheetCorner(f32 x, f32 y, f32 radius, const Prog_Metrics *m)
{
    if (radius <= m->separator) return;
    UI_Vec2 origin = { UI->root->rect.x0, UI->root->rect.y0 };
    R_Rect clip = { x, y, x + radius, y + radius }, box = { x, y, x + 2 * radius, y + 2 * radius };
    R_Color chrome = Prog_CurrentTheme()->caption;
    for (u32 part = chrome.a > 0 ? 0 : 1; part < 2; ++part) {
        UI_Block *holder = Prog_JoinPiece(clip, 0, origin, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(holder) {
            UI_SetNextCornerRadius(radius);
            if (part == 0) {
                UI_SetNextShape(R_Shape_Inverted);
                Prog_JoinPiece(box, 0, (UI_Vec2){ x, y }, chrome, UI_Flag_DrawBackground);
            } else {
                UI_SetNextBorderThickness(m->separator);
                Prog_JoinPiece(box, 0, (UI_Vec2){ x, y }, (R_Color){0}, UI_Flag_DrawBorder);
            }
        }
    }
}

// The panel that has the keyboard when `id` does: its owner for an inspector's.
function u64 Prog__FocusOwner(const Prog_State *state, u64 id)
{
    u32 at = Prog_PanelIndex(state, id);
    return at != UINT32_MAX && state->panels[at].inspectorOf ? state->panels[at].inspectorOf : id;
}

// The window's outline, where no system border draws it, over everything as Windows' border is,
// in the color of the top border the title bar draws, and round where the compositor rounds the window.
function void Prog__WindowBorder(const Prog_Metrics *m)
{
    if (!PlatformWindowNeedsBorder()) return;
    R_Rect view = UI->root->rect;
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextCornerRadius(PlatformWindowGetInfo().cornerRadius);
    UI_SetNextBorderThickness(m->separator);
    UI_SetNextColors((UI_Colors){ .border = Prog_CurrentTheme()->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder | UI_Flag_KeepCorners);
}

#if defined(DEBUG)
// LANTERN_ICON_SHEET=1 covers a debug build's window with every icon glyph at the three sizes drawn, each under its number in Icons.txt, then the icons drawn by hand, so that they can be compared side by side.
function void Prog__IconSheet(Prog_State *state, const Prog_Metrics *m)
{
    local_persist i32 wanted = -1;
    if (wanted < 0) {
        Scratch scratch = GetScratch();
        wanted = P_EnvironmentValue(scratch.arena, S("LANTERN_ICON_SHEET")).length != 0;
        ReleaseScratch(scratch);
    }
    if (!wanted) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 cell = floorf(m->line * 2.6f + 0.5f), line = m->row;
    u32 columns = Max(1u, (u32)((view.x1 - view.x0) / cell));
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *sheet = UI_AddBlockFromKey(UI_KeyFromStr(0, S("IconSheet")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
    const R_Font *faces[3] = { m->icons, m->iconsMedium, m->iconsSmall };
    UI_Parent(sheet) {
        for (u32 i = 0; i <= Icon_Count; ++i) {
            f32 x = (f32)(i % columns) * cell, y = (f32)(i / columns) * (4 * line);
            UI_SetNextFloatingOffset((UI_Vec2){ x, y });
            UI_SetNextPrefWidth(UI_Pixels(cell));
            UI_SetNextPrefHeight(UI_Pixels(4 * line));
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Parent(UI_AddBlock(UI_Flag_Floating)) {
                UI_SetNextFont(m->detail);
                Prog_Label(i < Icon_Count ? StrFormat(frame, "%u", i) : S("hand"), UI_Pixels(cell), line, 0, theme->textDim, 0.5f);
                if (i == Icon_Count) {
                    Prog_SearchIcon(cell, line, theme->icon, 0.5f, 0, m);
                    continue;
                }
                u32 rune = Icon_FirstRune + i;
                char *bytes = ArenaPushArray(frame, 3, char);
                bytes[0] = (char)(0xE0 | (rune >> 12)), bytes[1] = (char)(0x80 | ((rune >> 6) & 0x3F)), bytes[2] = (char)(0x80 | (rune & 0x3F));
                for (u32 f = 0; f < 3; ++f) {
                    UI_SetNextFont(faces[f]);
                    Prog_Label((String){ bytes, 3 }, UI_Pixels(cell), line, 0, theme->icon, 0.5f);
                }
            }
        }
    }
}
#endif
function void Prog_BuildUI(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    state->icons.pending = 0;
    state->hotToolbarCommand = Prog_CommandKind_None;
    state->inspector.permissionsPath = (String){0};
    state->browser.tabGhost = NULL;
    state->browser.foreignOver = false;
    state->browser.hasHoverRow = false;
    state->browser.hoverSpacePanel = 0;
    state->browser.hoverMenuPath = (String){0};
    state->tooltip.key = 0;
    state->tooltip.above = false;
    state->tooltip.path = (String){0};
    state->cursor = PlatformCursor_Arrow;
    for (u32 i = 0; i < state->panelCount; ++i) state->panels[i].inspectorRect = state->panels[i].listRect = (R_Rect){0}, state->panels[i].listHeader = 0;
    state->preview.textRect = (R_Rect){0};
    state->sidebar.bookmarkDropShown = 0;
    state->inspector.coverDropShownLength = 0;
    state->inspector.coverDropBulkShown = false;
    state->sidebar.userGroupDropShown = state->sidebar.userGroupDropShownIn = 0;
    ArenaClear(&state->drop.placeArena);
    state->drop.place = (String){0};
    state->browser.pointerPanel = 0;
    Prog_EnsureTab(state);
    // A dragged tab is let go where the last build found it would go; Ctrl, held now, copies it.
    if (state->browser.tabDrag && UI->activeKey != state->browser.tabDragKey) {
        state->browser.tabDrag = false;
        state->browser.tabDropped = state->browser.tabDrop;
        state->browser.tabDropped.copy = (UI->mods & KeyMod_Control) != 0;
        if (state->browser.tabDropped.kind != Prog_TabDrop_None) Prog_QueueCommand(state, Prog_CommandKind_TabDrop, 0, 0, 0)->panel = 0;
    }
    if (state->browser.tabDragCancelled && UI->activeKey != state->browser.tabDragKey) state->browser.tabDragCancelled = false;
    state->browser.tabDrop.kind = Prog_TabDrop_None;
    Prog_Metrics metrics = Prog_FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->options.squareCorners;
    UI->reverseScroll = state->options.reverseScroll;
    i32 iconSize = (i32)floorf(16.0f * scale + 0.5f);
    // Icons from another theme or the system's updated ones are loaded again in place; a new size's start over.
    b32 iconsChanged = P_IconThemeChanged();
    if (iconSize != state->icons.size) Prog_ResetIcons(state, iconSize);
    else if (iconsChanged) Prog_ReloadIcons(state);
    state->icons.scale = scale;
    const Prog_Metrics *m = &metrics;
    // Maximized or full screen, the screen's top edge is the title bar's: the pointer pressed against it reaches the buttons along it, which
    // sit a little below.
    b32 edge = (PlatformWindowIsMaximized() || PlatformWindowIsFullscreen()) && !state->sidebar.uiHidden;
    state->ui.snapAbove = edge ? m->separator + floorf(Prog_TitleStripHeight(m) * 0.25f) : 0;
    state->ui.snapTo = m->separator + floorf(Prog_TitleStripHeight(m) * 0.5f);

    UI->root->props.childrenPadding = (UI_Padding){0};
    UI->root->props.childrenLayout = UI_Layout_Horizontal;
    R_Rect view = UI->root->rect;
    Prog_VideoAdvance(state);
    if (state->setup.open) {
        Prog_SetupPage(state, m);
        Prog_SetupWindowButtons(state, scale, m);
        Prog_Tooltip(state, m);
        Prog__WindowBorder(m);
        state->settings.hotkeyChipShown = false;
        return;
    }
    // The sidebar springs in and out from the left edge as the inspector does: quickly, a little past its width and back as it opens, settling
    // in about a third of a second, and on a stiffer spring that stops at the edge as it shuts. Its contents move with it rather than squeezing.
    f32 full = m->sidebar + m->separator;
    f32 target = state->sidebar.hidden || state->sidebar.uiHidden ? 0.0f : 1.0f, shown = target;
    UI_Animation *spring = UI_AnimationOf(UI_KeyFromStr(0, S("SidebarSlide")), target);
    if (spring && UI_SpringStep(spring, target, target > 0 ? 0.28f : 0.2f, target > 0 ? 0.76f : 1.0f)) {
        shown = MaxF32(0, spring->value);
        UI_KeepAnimating();
    }
    f32 sidebar = floorf(full * shown + 0.5f);
    // The panels lie on the chrome, the title bar and the sidebar, as a sheet with an edge of its own, rounded where it meets the sidebar and
    // in step with it as it slides, as Sonora's page lies on its chrome.
    f32 sheetTop = view.y0 + Prog_TitleStripHeight(m);
    state->window.sheetCorner = sidebar > 0 && !UI->squareCorners ? floorf(Prog__SheetRadius(m) * MinF32(1, sidebar / full) + 0.5f) : 0;
    if (sidebar > 0) {
        UI_SetNextPrefWidth(UI_Pixels(sidebar));
        UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenPadding((UI_Padding){ MinF32(0, sidebar - full), 0, 0, 0 });
        UI_Block *slide = UI_AddBlock(UI_Flag_Clip);
        // Past its width it stretches, its list as much wider, rather than leaving the window's edge.
        f32 over = MaxF32(0, sidebar - full);
        Prog_Metrics wide = *m;
        wide.sidebar += over;
        UI_Parent(slide) Prog_SidebarColumn(state, full + over, view.y1 - view.y0, scale, &wide);
    }
    R_Rect area = { view.x0 + sidebar, view.y0, view.x1, view.y1 };
    // Over a see-through window the sheet is a tint under the panels, which are clear; the shown tab is tinted as it is.
    R_Color sheet = Prog_SheetTint(state->options.transparent);
    if (sheet.a > 0) {
        f32 top = sheetTop + m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ area.x0 - view.x0, top - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(view.x1 - area.x0));
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, view.y1 - top)));
        UI_SetNextCornerRadius(MaxF32(0, state->window.sheetCorner - m->separator));
        UI_SetNextShape(R_Shape_SquareTopRight | R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextBlur(-1);
        UI_SetNextColors((UI_Colors){ .background = sheet });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    // A zoomed panel grows from its place to the whole area, easing, and shrinks back when unzoomed; the others are not built while it
    // covers them. Moving the keyboard to another panel unzooms it.
    u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    if (state->browser.zoomedPanel && (owner != state->browser.zoomedPanel || Prog_PanelIndex(state, state->browser.zoomedPanel) == UINT32_MAX)) state->browser.zoomedPanel = 0;
    if (state->browser.zoomedPanel) state->browser.zoomShownPanel = state->browser.zoomedPanel;
    f32 zoomed = UI_Animate(UI_KeyFromStr(0, S("PanelZoom")), state->browser.zoomedPanel ? 1.0f : 0.0f, 0);
    u32 zoomIndex = state->browser.zoomShownPanel ? Prog_PanelIndex(state, state->browser.zoomShownPanel) : UINT32_MAX;
    if (zoomIndex == UINT32_MAX || (!state->browser.zoomedPanel && zoomed < 0.001f)) {
        state->browser.zoomShownPanel = 0;
        zoomIndex = UINT32_MAX;
    }
    // The Settings screen takes the panels' place while it shows.
    if (state->settings.open) Prog_SettingsScreen(state, area, scale, m);
    else if (zoomIndex == UINT32_MAX || zoomed < 0.999f) Prog__Layout(state, 0, area, area, scale, m);
    if (zoomIndex != UINT32_MAX && !state->settings.open) {
        R_Rect from = state->browser.zoomFrom, rect = {
            floorf(from.x0 + (area.x0 - from.x0) * zoomed + 0.5f), floorf(from.y0 + (area.y0 - from.y0) * zoomed + 0.5f),
            floorf(from.x1 + (area.x1 - from.x1) * zoomed + 0.5f), floorf(from.y1 + (area.y1 - from.y1) * zoomed + 0.5f),
        };
        UI->keySeed = 0;
        UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - view.x0, rect.y0 - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
        UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
        UI_Parent(holder) Prog_PanelUI(state, zoomIndex, rect, area, scale, m);
    }
    UI->keySeed = 0;
    if (sidebar > 0) {
        Prog_SidebarEdge(state, view.x0 + sidebar - full, view.x0 + sidebar, sheetTop + MaxF32(m->separator, state->window.sheetCorner), view.y1, scale, m);
        Prog__SheetCorner(view.x0 + sidebar - m->separator, sheetTop, state->window.sheetCorner, m);
    }
    // The sidebar's toggle stays at the window's top left corner, as Sonora's does, over the sidebar's title bar or the strip that takes its
    // place, rather than sliding with the sidebar; in the middle of the strip above its line.
    {
        f32 side = Prog_ToolbarButtonHeight(m), band = Prog_TitleStripHeight(m) - m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ Prog_SidebarPad(m), m->separator + floorf((band - side) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(side));
        UI_SetNextPrefHeight(UI_Pixels(side));
        UI_Parent(UI_AddBlock(UI_Flag_Floating)) Prog_SidebarToggle(state, side, m);
    }
    // A name being edited in the sidebar whose row is out of sight, folded away or with the sidebar gone, is dropped; one still sliding in is not.
    if (state->browser.layoutSaving && state->sidebar.nameFor && !state->sidebar.nameShown && (sidebar >= full || state->sidebar.hidden || state->sidebar.uiHidden)) {
        Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, 0)->panel = 0;
    }
    state->sidebar.nameShown = false;
    Prog_UsePanel(state, state->activePanel);
    // Under a moving pointer, the panel it is over takes the keyboard, as a click there would, and one the keyboard switched to keeps it
    // until the pointer moves. A panel's inspector counts as the panel; nothing switches while a press, a text box or a popup has the input.
    b32 moved = UI->mouse.x != state->window.focusMouse.x || UI->mouse.y != state->window.focusMouse.y;
    state->window.focusMouse = UI->mouse;
    if (!state->options.clickToFocus && moved && UI->mouseKnown && state->browser.pointerPanel && !UI->activeKey && !state->browser.tabDrag && !state->files.dragging && !state->files.renaming && !state->panel.filtering &&
        !state->preview.filtering && !state->menu.open && !state->palette.open && !state->browser.typesOpen && !state->browser.zoomShown && !state->files.confirmingDelete && !state->settings.hotkeyKind) {
        u64 under = Prog__FocusOwner(state, state->browser.pointerPanel);
        if (under != Prog__FocusOwner(state, state->panels[state->activePanel].id)) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, 0)->panel = under;
    }
    // The dragged tab's path and traits, for the window it may be dropped on to open.
    b32 outside = state->browser.tabDrag && !UI_Contains(view, UI->mouse);
    String dragged = {0};
    u32 draggedFrom = outside ? Prog_PanelIndex(state, state->browser.tabDrop.fromPanel) : UINT32_MAX;
    if (draggedFrom != UINT32_MAX) {
        Prog_UsePanel(state, draggedFrom);
        if (state->browser.tabDrop.fromSlot < state->panel.tabCount) {
            dragged = StrFormat(&state->frameArena, "%S\t%S", Prog_TabPath(state, state->browser.tabDrop.fromSlot), Prog_TabTraits(state, state->browser.tabDrop.fromSlot));
        }
        Prog_UsePanel(state, state->activePanel);
    }
    PlatformDragHover(outside, dragged);
    if (state->browser.tabDrag) {
        if (!UI_Contains(view, UI->mouse)) state->browser.tabDrop.kind = Prog_TabDrop_Window;
        state->browser.tabDropOther = state->browser.tabDrop.kind == Prog_TabDrop_Window && PlatformOtherWindowAtPointer(S(""));
        Prog_TabGhost(state, scale, m);
    }
    Prog_Notices(state, Prog_Transfers(state, sidebar, m), m);
    Prog_ContextMenu(state, m);
    Prog_MenuEditor(state, m);
    Prog_TypesPopup(state, m);
    Prog_FilesPopup(state, m);
    Prog_ZoomPopup(state, m);
    Prog_Palette(state, m);
    Prog_SchemesDropdown(state, m);
    Prog_MutedDropdown(state, m);
    Prog_BranchesDropdown(state, m);
    Prog_HotkeyQuestion(state, m);
    Prog_Tooltip(state, m);
    Prog_DeleteConfirmation(state, m);
    Prog_ColorPicker(state, m);
    Prog_LayoutSaveBox(state, m);
    Prog_PasswordBox(state, m);
    Prog_ServerDialog(state, m);
    Prog_LayoutQuestion(state, m);
    Prog_OpenedQuestion(state, m);
#if defined(DEBUG)
    Prog__IconSheet(state, m);
#endif
    Prog__WindowBorder(m);
    // A chip being rebound that went out of sight, with its menu or its palette row, stops.
    if (state->settings.hotkeyKind && !state->settings.hotkeyChipShown) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, 0);
    state->settings.hotkeyChipShown = false;
    if (!state->settings.fontPreviewsShown) Prog_ReleaseFontPreviews(state);
    state->settings.fontPreviewsShown = false;
}

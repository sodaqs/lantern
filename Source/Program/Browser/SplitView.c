// The panels where the splits put them, the zoomed one over the rest, and the tab being dragged.

// Forgets what the last frame found under the pointer, for this one to find it again, and lets go of a dragged tab.
function void Prog_BrowserFrameBegin(Prog_State *state)
{
    state->browser.tabGhost = NULL;
    state->browser.foreignOver = false;
    state->browser.hasHoverRow = false;
    state->browser.hoverSpacePanel = 0;
    state->browser.hoverMenuPath = (String){0};
    state->browser.pointerPanel = 0;
    for (u32 i = 0; i < state->panelCount; ++i) state->panels[i].inspectorRect = state->panels[i].listRect = (R_Rect){0}, state->panels[i].listHeader = 0;
    Prog_EnsureTab(state);
    b32 held = UI->activeKey == state->browser.tabDragKey;
    // A dragged tab is let go where the last build found it would go; Ctrl, held now, copies it.
    if (state->browser.tabDrag && !held) {
        state->browser.tabDrag = false;
        state->browser.tabDropped = state->browser.tabDrop;
        state->browser.tabDropped.copy = (UI->mods & KeyMod_Control) != 0;
        if (state->browser.tabDropped.kind != Prog_TabDrop_None) Prog_QueueCommand(state, Prog_CommandKind_TabDrop, 0, 0, 0)->panel = 0;
    }
    if (state->browser.tabDragCancelled && !held) state->browser.tabDragCancelled = false;
    state->browser.tabDrop.kind = Prog_TabDrop_None;
}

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
        f32 t = Prog_Passed(UI_Since(state->browser.closingSince), Prog_Motion_PanelClose), eased = Prog_EaseOut(t);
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

// The panels, filling `area`. A zoomed one grows from its place to the whole area, easing, and shrinks back when unzoomed; the others are not built
// while it covers them. Moving the keyboard to another panel unzooms it, unless it is only in the strip of the Settings tab, to come back.
function void Prog_PanelsView(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect;
    u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    b32 moved = owner != state->browser.zoomedPanel && !state->browser.settingsTab.shown;
    if (state->browser.zoomedPanel && (moved || Prog_PanelIndex(state, state->browser.zoomedPanel) == UINT32_MAX)) state->browser.zoomedPanel = 0;
    if (state->browser.zoomedPanel) state->browser.zoomShownPanel = state->browser.zoomedPanel;
    f32 zoomed = UI_Animate(UI_KeyFromStr(0, S("PanelZoom")), state->browser.zoomedPanel ? 1.0f : 0.0f, 0);
    u32 index = state->browser.zoomShownPanel ? Prog_PanelIndex(state, state->browser.zoomShownPanel) : UINT32_MAX;
    if (index == UINT32_MAX || (!state->browser.zoomedPanel && zoomed < 0.001f)) {
        state->browser.zoomShownPanel = 0;
        index = UINT32_MAX;
    }
    // The Settings screen takes the panels' place while it shows.
    if (state->browser.settingsTab.shown) return;
    if (index == UINT32_MAX || zoomed < 0.999f) Prog__Layout(state, 0, area, area, scale, m);
    if (index == UINT32_MAX) return;
    R_Rect from = state->browser.zoomFrom, rect = {
        floorf(from.x0 + (area.x0 - from.x0) * zoomed + 0.5f), floorf(from.y0 + (area.y0 - from.y0) * zoomed + 0.5f),
        floorf(from.x1 + (area.x1 - from.x1) * zoomed + 0.5f), floorf(from.y1 + (area.y1 - from.y1) * zoomed + 0.5f),
    };
    UI->keySeed = 0;
    UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - view.x0, rect.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
    UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(holder) Prog_PanelUI(state, index, rect, area, scale, m);
}

// The dragged tab under the pointer, and its path and traits for the window it may be dropped on to open.
function void Prog_TabDragView(Prog_State *state, f32 scale, const Prog_Metrics *m)
{
    b32 outside = state->browser.tabDrag && state->browser.tabDrop.fromTab != Prog_SettingsIndex && !UI_Contains(UI->root->rect, UI->mouse);
    String dragged = {0};
    u32 from = outside ? Prog_PanelIndex(state, state->browser.tabDrop.fromPanel) : UINT32_MAX;
    if (from != UINT32_MAX) {
        Prog_UsePanel(state, from);
        if (state->browser.tabDrop.fromTab < state->panel.tabCount) {
            dragged = StrFormat(&state->frameArena, "%S\t%S", Prog_TabPath(state, state->browser.tabDrop.fromTab), Prog_TabTraits(state, state->browser.tabDrop.fromTab));
        }
        Prog_UsePanel(state, state->activePanel);
    }
    PlatformDragHover(outside, dragged);
    if (!state->browser.tabDrag) return;
    if (outside) state->browser.tabDrop.kind = Prog_TabDrop_Window;
    state->browser.tabDropOther = state->browser.tabDrop.kind == Prog_TabDrop_Window && PlatformOtherWindowAtPointer(S(""));
    Prog_TabGhost(state, scale, m);
}

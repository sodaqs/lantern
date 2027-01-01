// The window's look as the settings in `configDirectory` choose it, read before anything else is, so that the window opens so rather than
// turning so with the first frame: see-through over its backdrop, or in its color.
// That color is the scheme's, the system's light one where the settings follow the system, a color.window of their own, or glass.window's
// while the window is see-through.
function void Prog_StartupWindow(String configDirectory, PlatformWindowDesc *desc)
{
    Scratch scratch = GetScratch();
    String text = {0}, theme = {0}, light = {0}, dark = {0};
    b32 system = true, transparent = true, own = false, glassOwn = false;
    u8 backdrop = PlatformBackdrop_Acrylic, opening = Prog_WindowOpening_Standard;
    R_Color glass = {0}, window = {0}, color;
    if (configDirectory.length) P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, S("Settings.conf")), &text);
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    for (u64 l = 0; l < lines.header.count; ++l) {
        String line = lines.v[l];
        while (line.length && (line.value[line.length - 1] == '\r' || line.value[line.length - 1] == ' ')) --line.length;
        while (line.length && line.value[0] == ' ') line = StrFrom(line, 1);
        Index equals = StrIndexChar(line, '=', SSF_None);
        if (!line.length || line.value[0] == '#' || !equals.exists) continue;
        String name = StrFromTo(line, 0, (i64)equals.value), value = StrFrom(line, equals.value + 1);
        while (name.length && name.value[name.length - 1] == ' ') --name.length;
        while (value.length && value.value[0] == ' ') value = StrFrom(value, 1);
        // A theme line replaces the colors set before it; an empty one leaves the theme to the system.
        if (StrIsEqual(name, S("theme")) && value.length) theme = value, own = false, system = false;
        else if (StrIsEqual(name, S("theme.light"))) light = value;
        else if (StrIsEqual(name, S("theme.dark"))) dark = value;
        else if (StrIsEqual(name, S("transparent"))) transparent = Prog__SettingOn(value);
        else if (StrIsEqual(name, S("window.opening"))) {
            for (u32 i = 0; i < Prog_WindowOpening_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionOpenings[i])) opening = (u8)i;
        }
        else if (StrIsEqual(name, S("glass.window")) && Prog__ParseColor(value, &color)) glass = color, glassOwn = true;
        else if (StrIsEqual(name, S("glass.backdrop"))) {
            for (u32 i = 0; i < PlatformBackdrop_Count; ++i) if (Prog__EqualFolded(value, Prog_OptionBackdrops[i])) backdrop = (u8)i;
        }
        else if (StrIsEqual(name, S("color.window")) && Prog__ParseColor(value, &color)) window = color, own = true;
    }
    b32 lightMode = system && !P_PrefersDarkColors();
    String scheme = lightMode ? (light.length ? light : S("light")) : system ? dark : theme;
    u32 groups[Prog_ColorGroupCount];
    if (Prog__BuiltInScheme(scheme, groups) == UINT32_MAX && scheme.length) {
        // A custom one's file, by its name in either case.
        P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, configDirectory, NULL);
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            String file = listing.files.v[i].name, colors = {0};
            if (file.length != scheme.length + Prog_SchemeExtension.length || !Prog__EqualFolded(file, StrFormat(scratch.arena, "%S%S", scheme, Prog_SchemeExtension))) continue;
            if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, configDirectory, file), &colors)) Prog__ReadSchemeText(colors, groups);
            break;
        }
    }
    u32 result = groups[Prog_Option_ColorClear - Prog_Option_ColorClear];
    b32 tinted = transparent && glassOwn;
    R_Color chosen = tinted ? glass : own && !lightMode ? window : (R_Color){0};
    if (tinted || (own && !lightMode)) result = (u32)(chosen.r * 255 + 0.5f) << 16 | (u32)(chosen.g * 255 + 0.5f) << 8 | (u32)(chosen.b * 255 + 0.5f);
    desc->background = result;
    desc->transparent = transparent;
    desc->backdrop = backdrop;
    desc->solid = opening == Prog_WindowOpening_Smooth;
    desc->atOnce = opening == Prog_WindowOpening_Instant;
    ReleaseScratch(scratch);
}

// How much of its glass a see-through window shows at `now`, 0 to 1. While the system eases it in, it draws no blur behind it, so that the window
// would be clear; it is as good as opaque instead until `backdropAt`, and turns to glass over a fifth of a second from then.
function f32 Prog_OpeningGlass(u64 backdropAt, u64 now, b32 animate)
{
    if (now < backdropAt) return 0;
    f32 t = backdropAt && animate ? MinF32((f32)(now - backdropAt) / 200000.0f, 1) : 1;
    return t * t * (3 - 2 * t);
}

// The layout tree below `node` filling `rect`, its splits parted by dividers that drag to resize; `area` is the whole tree's rect.
function void Prog__Layout(Prog_State *state, u32 node, R_Rect rect, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_Split *split = &state->splits[node];
    if (split->kind == Prog_SplitKind_Panel) {
        // The zoomed panel is drawn over the others; its place here stays empty.
        if (split->panel == state->zoomShownPanel) {
            state->zoomFrom = rect;
            Prog__Spacer(UI_Pixels(rect.x1 - rect.x0), UI_Pixels(rect.y1 - rect.y0));
            return;
        }
        u32 index = Prog_PanelIndex(state, split->panel);
        if (index != UINT32_MAX) Prog__PanelUI(state, index, rect, area, scale, m);
        return;
    }
    if (split->kind != Prog_SplitKind_Horizontal && split->kind != Prog_SplitKind_Vertical) return;
    b32 across = split->kind == Prog_SplitKind_Horizontal;
    f32 length = across ? rect.x1 - rect.x0 : rect.y1 - rect.y0, line = m->separator, ratio = split->ratio > 0 ? split->ratio : 0.5f;
    b32 closesFirst = state->closingPanel && state->splits[split->first].kind == Prog_SplitKind_Panel && state->splits[split->first].panel == state->closingPanel;
    b32 closesSecond = state->closingPanel && state->splits[split->second].kind == Prog_SplitKind_Panel && state->splits[split->second].panel == state->closingPanel;
    f32 first = floorf(MaxF32(0, length - line) * ratio + 0.5f);
    if (closesFirst || closesSecond) {
        // The side that stays fills the split at once, with the window's buttons and corners its own, and the closing side slides off over it
        // past its edge, at its own size, uncovering it.
        f32 t = MinF32(1, (f32)(UI->nowMicroseconds - state->closingSince) / (f32)Prog_ClosingMicroseconds), eased = 1 - (1 - t) * (1 - t) * (1 - t);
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
            UI_SetNextPrefHeight(UI_Pixels(Prog__TitleStripHeight(m) - line));
            UI_SetNextColors((UI_Colors){ .background = theme->caption });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_Interaction drag = UI_InteractionFromBlock(divider);
        if (drag.active && drag.isDragging && length > line) {
            f32 at = (across ? UI->mouse.x - rect.x0 : UI->mouse.y - rect.y0) / (length - line);
            Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_ResizeSplit, node, 0, 0);
            command->target = (u64)(UI__Clamp(at, 0, 1) * 1e6f);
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
        UI_Block *holder = Prog__JoinPiece(clip, 0, origin, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(holder) {
            UI_SetNextCornerRadius(radius);
            if (part == 0) {
                UI_SetNextShape(R_Shape_Inverted);
                Prog__JoinPiece(box, 0, (UI_Vec2){ x, y }, chrome, UI_Flag_DrawBackground);
            } else {
                UI_SetNextBorderThickness(m->separator);
                Prog__JoinPiece(box, 0, (UI_Vec2){ x, y }, (R_Color){0}, UI_Flag_DrawBorder);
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
                Prog__Label(i < Icon_Count ? StrFormat(frame, "%u", i) : S("hand"), UI_Pixels(cell), line, 0, theme->textDim, 0.5f);
                if (i == Icon_Count) {
                    Prog__SearchIcon(cell, line, theme->icon, 0.5f, 0, m);
                    continue;
                }
                u32 rune = Icon_FirstRune + i;
                char *bytes = ArenaPushArray(frame, 3, char);
                bytes[0] = (char)(0xE0 | (rune >> 12)), bytes[1] = (char)(0x80 | ((rune >> 6) & 0x3F)), bytes[2] = (char)(0x80 | (rune & 0x3F));
                for (u32 f = 0; f < 3; ++f) {
                    UI_SetNextFont(faces[f]);
                    Prog__Label((String){ bytes, 3 }, UI_Pixels(cell), line, 0, theme->icon, 0.5f);
                }
            }
        }
    }
}
#endif
function void Prog_BuildUI(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    state->iconsPending = 0;
    state->hotToolbarCommand = Prog_CommandKind_None;
    state->permissionsPath = (String){0};
    state->tabGhost = NULL;
    state->foreignOver = false;
    state->hasHoverRow = false;
    state->hoverSpacePanel = 0;
    state->hoverMenuPath = (String){0};
    state->tooltipKey = 0;
    state->tooltipAbove = false;
    state->tooltipPath = (String){0};
    state->cursor = PlatformCursor_Arrow;
    for (u32 i = 0; i < state->panelCount; ++i) state->panels[i].inspectorRect = state->panels[i].listRect = (R_Rect){0}, state->panels[i].listHeader = 0;
    state->inspectorTextRect = (R_Rect){0};
    state->bookmarkDropShown = 0;
    state->coverDropShownLength = 0;
    state->coverDropBulkShown = false;
    state->userGroupDropShown = state->userGroupDropShownIn = 0;
    ArenaClear(&state->dropPlaceArena);
    state->dropPlace = (String){0};
    state->pointerPanel = 0;
    Prog__EnsureTab(state);
    // A dragged tab is let go where the last build found it would go; Ctrl, held now, copies it.
    if (state->tabDrag && UI->activeKey != state->tabDragKey) {
        state->tabDrag = false;
        state->tabDropped = state->tabDrop;
        state->tabDropped.copy = (UI->mods & KeyMod_Control) != 0;
        if (state->tabDropped.kind != Prog_TabDrop_None) Prog_QueueCommand(state, Prog_CommandKind_TabDrop, 0, 0, 0)->panel = 0;
    }
    if (state->tabDragCancelled && UI->activeKey != state->tabDragKey) state->tabDragCancelled = false;
    state->tabDrop.kind = Prog_TabDrop_None;
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->squareCorners;
    UI->reverseScroll = state->reverseScroll;
    i32 iconSize = (i32)floorf(16.0f * scale + 0.5f);
    // Icons from another theme or the system's updated ones are loaded again in place; a new size's start over.
    b32 iconsChanged = P_IconThemeChanged();
    if (iconSize != state->iconSize) Prog__ResetIcons(state, iconSize);
    else if (iconsChanged) Prog_ReloadIcons(state);
    state->iconScale = scale;
    const Prog_Metrics *m = &metrics;
    // Maximized or full screen, the screen's top edge is the title bar's: the pointer pressed against it reaches the buttons along it, which
    // sit a little below.
    b32 edge = (PlatformWindowIsMaximized() || PlatformWindowIsFullscreen()) && !state->uiHidden;
    state->ui.snapAbove = edge ? m->separator + floorf(Prog__TitleStripHeight(m) * 0.25f) : 0;
    state->ui.snapTo = m->separator + floorf(Prog__TitleStripHeight(m) * 0.5f);

    UI->root->props.childrenPadding = (UI_Padding){0};
    UI->root->props.childrenLayout = UI_Layout_Horizontal;
    R_Rect view = UI->root->rect;
    Prog__VideoAdvance(state);
    if (state->setupOpen) {
        Prog__SetupPage(state, m);
        Prog__SetupWindowButtons(state, scale, m);
        Prog__Tooltip(state, m);
        Prog__WindowBorder(m);
        state->hotkeyChipShown = false;
        return;
    }
    // The sidebar springs in and out from the left edge as the inspector does: quickly, a little past its width and back as it opens, settling
    // in about a third of a second, and on a stiffer spring that stops at the edge as it shuts. Its contents move with it rather than squeezing.
    f32 full = m->sidebar + m->separator;
    f32 target = state->sidebarHidden || state->uiHidden ? 0.0f : 1.0f, shown = target;
    UI_Animation *spring = UI__Animation(UI_KeyFromStr(0, S("SidebarSlide")), target);
    if (spring && UI_SpringStep(spring, target, target > 0 ? 0.28f : 0.2f, target > 0 ? 0.76f : 1.0f)) {
        shown = MaxF32(0, spring->value);
        UI_KeepAnimating();
    }
    f32 sidebar = floorf(full * shown + 0.5f);
    // The panels lie on the chrome, the title bar and the sidebar, as a sheet with an edge of its own, rounded where it meets the sidebar and
    // in step with it as it slides, as Sonora's page lies on its chrome.
    f32 sheetTop = view.y0 + Prog__TitleStripHeight(m);
    state->sheetCorner = sidebar > 0 && !UI->squareCorners ? floorf(Prog__SheetRadius(m) * MinF32(1, sidebar / full) + 0.5f) : 0;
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
        UI_Parent(slide) Prog__SidebarColumn(state, full + over, view.y1 - view.y0, scale, &wide);
    }
    R_Rect area = { view.x0 + sidebar, view.y0, view.x1, view.y1 };
    // Over a see-through window the sheet is a tint under the panels, which are clear; the shown tab is tinted as it is.
    R_Color sheet = Prog__SheetTint(state);
    if (sheet.a > 0) {
        f32 top = sheetTop + m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ area.x0 - view.x0, top - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(view.x1 - area.x0));
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, view.y1 - top)));
        UI_SetNextCornerRadius(MaxF32(0, state->sheetCorner - m->separator));
        UI_SetNextShape(R_Shape_SquareTopRight | R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextBlur(-1);
        UI_SetNextColors((UI_Colors){ .background = sheet });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    // A zoomed panel grows from its place to the whole area, easing, and shrinks back when unzoomed; the others are not built while it
    // covers them. Moving the keyboard to another panel unzooms it.
    u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
    if (state->zoomedPanel && (owner != state->zoomedPanel || Prog_PanelIndex(state, state->zoomedPanel) == UINT32_MAX)) state->zoomedPanel = 0;
    if (state->zoomedPanel) state->zoomShownPanel = state->zoomedPanel;
    f32 zoomed = UI_Animate(UI_KeyFromStr(0, S("PanelZoom")), state->zoomedPanel ? 1.0f : 0.0f, 0);
    u32 zoomIndex = state->zoomShownPanel ? Prog_PanelIndex(state, state->zoomShownPanel) : UINT32_MAX;
    if (zoomIndex == UINT32_MAX || (!state->zoomedPanel && zoomed < 0.001f)) {
        state->zoomShownPanel = 0;
        zoomIndex = UINT32_MAX;
    }
    // The Settings screen takes the panels' place while it shows.
    if (state->settingsOpen) Prog__SettingsScreen(state, area, scale, m);
    else if (zoomIndex == UINT32_MAX || zoomed < 0.999f) Prog__Layout(state, 0, area, area, scale, m);
    if (zoomIndex != UINT32_MAX && !state->settingsOpen) {
        R_Rect from = state->zoomFrom, rect = {
            floorf(from.x0 + (area.x0 - from.x0) * zoomed + 0.5f), floorf(from.y0 + (area.y0 - from.y0) * zoomed + 0.5f),
            floorf(from.x1 + (area.x1 - from.x1) * zoomed + 0.5f), floorf(from.y1 + (area.y1 - from.y1) * zoomed + 0.5f),
        };
        UI->keySeed = 0;
        UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - view.x0, rect.y0 - view.y0 });
        UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
        UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
        UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
        UI_Parent(holder) Prog__PanelUI(state, zoomIndex, rect, area, scale, m);
    }
    UI->keySeed = 0;
    if (sidebar > 0) {
        Prog__SidebarEdge(state, view.x0 + sidebar - full, view.x0 + sidebar, sheetTop + MaxF32(m->separator, state->sheetCorner), view.y1, scale, m);
        Prog__SheetCorner(view.x0 + sidebar - m->separator, sheetTop, state->sheetCorner, m);
    }
    // The sidebar's toggle stays at the window's top left corner, as Sonora's does, over the sidebar's title bar or the strip that takes its
    // place, rather than sliding with the sidebar; in the middle of the strip above its line.
    {
        f32 side = Prog__ToolbarButtonHeight(m), band = Prog__TitleStripHeight(m) - m->separator;
        UI_SetNextFloatingOffset((UI_Vec2){ Prog__SidebarPad(m), m->separator + floorf((band - side) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(side));
        UI_SetNextPrefHeight(UI_Pixels(side));
        UI_Parent(UI_AddBlock(UI_Flag_Floating)) Prog__SidebarToggle(state, side, m);
    }
    // A name being edited in the sidebar whose row is out of sight, folded away or with the sidebar gone, is dropped; one still sliding in is not.
    if (state->layoutSaving && state->nameFor && !state->nameShown && (sidebar >= full || state->sidebarHidden || state->uiHidden)) {
        Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, 0)->panel = 0;
    }
    state->nameShown = false;
    Prog__UsePanel(state, state->activePanel);
    // Under a moving pointer, the panel it is over takes the keyboard, as a click there would, and one the keyboard switched to keeps it
    // until the pointer moves. A panel's inspector counts as the panel; nothing switches while a press, a text box or a popup has the input.
    b32 moved = UI->mouse.x != state->focusMouse.x || UI->mouse.y != state->focusMouse.y;
    state->focusMouse = UI->mouse;
    if (!state->clickToFocus && moved && UI->mouseKnown && state->pointerPanel && !UI->activeKey && !state->tabDrag && !state->dragging && !state->renaming && !state->filtering &&
        !state->inspectorFiltering && !state->menuOpen && !state->paletteOpen && !state->typesOpen && !state->zoomShown && !state->confirmingDelete && !state->hotkeyKind) {
        u64 under = Prog__FocusOwner(state, state->pointerPanel);
        if (under != Prog__FocusOwner(state, state->panels[state->activePanel].id)) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, 0)->panel = under;
    }
    // The dragged tab's path and traits, for the window it may be dropped on to open.
    b32 outside = state->tabDrag && !UI__Contains(view, UI->mouse);
    String dragged = {0};
    u32 draggedFrom = outside ? Prog_PanelIndex(state, state->tabDrop.fromPanel) : UINT32_MAX;
    if (draggedFrom != UINT32_MAX) {
        Prog__UsePanel(state, draggedFrom);
        if (state->tabDrop.fromSlot < state->tabCount) {
            dragged = StrFormat(&state->frameArena, "%S\t%S", Prog_TabPath(state, state->tabDrop.fromSlot), Prog__TabTraits(state, state->tabDrop.fromSlot));
        }
        Prog__UsePanel(state, state->activePanel);
    }
    PlatformDragHover(outside, dragged);
    if (state->tabDrag) {
        if (!UI__Contains(view, UI->mouse)) state->tabDrop.kind = Prog_TabDrop_Window;
        state->tabDropOther = state->tabDrop.kind == Prog_TabDrop_Window && PlatformOtherWindowAtPointer(S(""));
        Prog__TabGhost(state, scale, m);
    }
    Prog__Notices(state, Prog__Transfers(state, sidebar, m), m);
    Prog__ContextMenu(state, m);
    Prog__MenuEditor(state, m);
    Prog__TypesPopup(state, m);
    Prog__FilesPopup(state, m);
    Prog__ZoomPopup(state, m);
    Prog__Palette(state, m);
    Prog__SchemesDropdown(state, m);
    Prog__MutedDropdown(state, m);
    Prog__BranchesDropdown(state, m);
    Prog__HotkeyQuestion(state, m);
    Prog__Tooltip(state, m);
    Prog__DeleteConfirmation(state, m);
    Prog__ColorPicker(state, m);
    Prog__LayoutSaveBox(state, m);
    Prog__PasswordBox(state, m);
    Prog__ServerDialog(state, m);
    Prog__LayoutQuestion(state, m);
    Prog__OpenedQuestion(state, m);
#if defined(DEBUG)
    Prog__IconSheet(state, m);
#endif
    Prog__WindowBorder(m);
    // A chip being rebound that went out of sight, with its menu or its palette row, stops.
    if (state->hotkeyKind && !state->hotkeyChipShown) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, 0);
    state->hotkeyChipShown = false;
    if (!state->fontPreviewsShown) Prog__ReleaseFontPreviews(state);
    state->fontPreviewsShown = false;
}

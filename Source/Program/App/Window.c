// The window: its frame, the sidebar, the panels as a sheet beside it, and what is over them.

// The radius of the sheet the panels lie on where it meets the sidebar, as Sonora rounds its page at its default corners.
function f32 Prog__SheetRadius(const Prog_Metrics *m)
{
    return floorf(9.0f * m->scale + 0.5f);
}

// A block at `rect` in root coordinates, inside a parent whose contents start at `origin`.
function UI_Block *Prog__CornerPiece(R_Rect rect, UI_Vec2 origin, R_Color background, UI_Flags flags)
{
    UI_SetNextFloatingOffset((UI_Vec2){ rect.x0 - origin.x, rect.y0 - origin.y });
    UI_SetNextPrefWidth(UI_Pixels(rect.x1 - rect.x0));
    UI_SetNextPrefHeight(UI_Pixels(rect.y1 - rect.y0));
    UI_SetNextColors((UI_Colors){ .background = background, .border = Prog_CurrentTheme()->tabBorder });
    return UI_AddBlock(UI_Flag_Floating | flags);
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
        UI_Block *holder = Prog__CornerPiece(clip, origin, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(holder) {
            UI_SetNextCornerRadius(radius);
            if (part == 0) {
                UI_SetNextShape(R_Shape_Inverted);
                Prog__CornerPiece(box, (UI_Vec2){ x, y }, chrome, UI_Flag_DrawBackground);
            } else {
                UI_SetNextBorderThickness(m->separator);
                Prog__CornerPiece(box, (UI_Vec2){ x, y }, (R_Color){0}, UI_Flag_DrawBorder);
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
// Whether the environment asks for a sheet, looked up once and kept in `wanted`, which starts at -1.
function b32 Prog__SheetWanted(String variable, i32 *wanted)
{
    if (*wanted < 0) {
        Scratch scratch = GetScratch();
        *wanted = P_EnvironmentValue(scratch.arena, variable).length != 0;
        ReleaseScratch(scratch);
    }
    return *wanted;
}

// LANTERN_ICON_SHEET=1 covers a debug build's window with every icon glyph at the three sizes drawn, each under its number in Icons.txt, then the icons drawn by hand, so that they can be compared side by side.
function void Prog__IconSheet(Prog_State *state, const Prog_Metrics *m)
{
    local_persist i32 wanted = -1;
    if (!Prog__SheetWanted(S("LANTERN_ICON_SHEET"), &wanted)) return;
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
    state->hotToolbarCommand = Prog_CommandKind_None;
    state->cursor = PlatformCursor_Arrow;
    Prog_IconsFrameBegin(state, scale);
    Prog_TooltipFrameBegin(state);
    Prog_DragFrameBegin(state);
    Prog_InspectorFrameBegin(state);
    Prog_SidebarFrameBegin(state);
    Prog_SettingsFrameBegin(state);
    Prog_BrowserFrameBegin(state);
    Prog_Metrics metrics = Prog_FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->options.squareCorners;
    UI->reverseScroll = state->options.reverseScroll;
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
        return;
    }
    // The sidebar springs in and out from the left edge as the inspector does: quickly, settling in about a third of a second as it opens and
    // sooner as it shuts. Its contents move with it rather than squeezing.
    f32 full = m->sidebar + m->separator;
    f32 target = state->sidebar.hidden || state->sidebar.uiHidden ? 0.0f : 1.0f;
    f32 shown = UI_Clamp(Prog_SpringTo(UI_KeyFromStr(0, S("SidebarSlide")), target, target, target > 0 ? Prog_Spring_SideOpen : Prog_Spring_SideShut), 0, 1);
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
        UI_Parent(slide) Prog_SidebarColumn(state, full, view.y1 - view.y0, scale, m);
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
    // The Settings screen takes the panels' place while it shows.
    Prog_PanelsView(state, area, scale, m);
    if (state->browser.settingsTab.shown) Prog_SettingsScreen(state, area, scale, m);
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
    Prog_CheckSidebarName(state, sidebar < full);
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
    Prog_TabDragView(state, scale, m);
    Prog_ToastsPlace notices = Prog_NoticesPlace(state, area, m);
    Prog_Notices(state, notices, Prog_Transfers(state, sidebar, notices.x, notices.x + notices.width, m), m);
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
    local_persist i32 widgets = -1;
    if (Prog__SheetWanted(S("LANTERN_WIDGET_SHEET"), &widgets)) Prog_WidgetSheet(&state->frameArena, m);
#endif
    Prog__WindowBorder(m);
    Prog_SettingsFrameEnd(state);
}

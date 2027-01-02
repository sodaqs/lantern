// The line over a listing: back and forward, git's state, and the folder's menu.

// The Type column header's button for the Types popup: a funnel, solid while some types are picked.
function void Prog__TypesFunnel(Prog_State *state, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, S("Header/Types"));
    b32 solid = state->tab.types.length != 0;
    R_Color color = UI->hotKey == key || (state->browser.typesOpen && state->currentPanel == state->activePanel) ? theme->text : theme->icon;
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextFont(m->icons);
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(solid ? Icon_FunnelFilled : Icon_Funnel);
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_DrawText);
    UI_Interaction interaction = UI_InteractionFromBlock(button);
    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_TypesPopupOpen, 0, 0, interaction.clickOrder);
    Prog_DescribeTooltip(state, Prog_CommandKind_TypesPopupOpen, Prog_Commands[Prog_CommandKind_TypesPopupOpen].tooltip);
}

// Toolbar button that opens one of Lantern's menus below it, lit in the selection color while that menu is open, `height` tall or the
// toolbar's at 0. A button in the window's right half lines its menu up with its right edge.
function void Prog_MenuButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 tabs = kind == Prog_CommandKind_TabList;
    b32 lit = tabs ? state->palette.open && state->palette.mode == Prog_PaletteMode_Tabs : state->menu.open && state->menu.opener == kind;
    UI_Key key = UI_KeyFromStr(0, identity);
    b32 hot = enabled && UI->hotKey == key, pressed = enabled && UI->activeKey == key;
    R_Color wash = Prog_ButtonWash(key, hot, pressed, theme->selection);
    // The tab list's, in the title bar, is a square with rounded corners, washed in a square of its own in the middle of its height, which in
    // a maximized window reaches the screen's edge to take presses there.
    b32 square = tabs;
    height = height > 0 ? height : Prog_ToolbarButtonHeight(m);
    f32 side = MinF32(height, Prog_ToolbarButtonHeight(m));
    f32 width = square ? side : Prog_ToolbarButtonWidth(m);
    R_Color ink = !enabled ? theme->iconDisabled : hot || lit || pressed ? theme->text : square ? Prog_CaptionInk(theme) : theme->icon;
    R_Color face = lit ? theme->selection : wash;
    b32 washed = lit || wash.a > 0;
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextCornerRadius(Prog_ButtonRadius(m));
    UI_SetNextColors((UI_Colors){ .background = face, .text = ink });
    UI_SetNextText(icon);
    UI_SetNextFont(m->icons);
    UI_Block *block = UI_AddBlockFromKey(key, (square ? 0 : UI_Flag_DrawText) | (washed && !square ? UI_Flag_DrawBackground : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
    // A square's wash goes under its glyph, so the glyph is a child drawn after it.
    if (square) UI_Parent(block) {
        if (washed) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((height - side) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(side));
            UI_SetNextPrefHeight(UI_Pixels(side));
            UI_SetNextCornerRadius(Prog_ButtonRadius(m));
            UI_SetNextColors((UI_Colors){ .background = face });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextColors((UI_Colors){ .text = ink });
            UI_SetNextText(icon);
            UI_SetNextFont(m->icons);
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
    }
    // These open menus rather than run commands, so they name themselves; the tab list runs Search Tabs.
    String tip = kind == Prog_CommandKind_PanelMenu ? Tr("Panel Menu") : kind == Prog_CommandKind_HistoryMenu ? Tr("History") : kind == Prog_CommandKind_InspectorLayoutMenu ? Tr("Inspector Layout")
               : kind == Prog_CommandKind_InspectorMenu ? Tr("Inspector Menu") : tabs ? (String){0} : Tr("View");
    if (enabled && !lit) Prog_NoteTooltip(state, kind, tip);
    UI_Interaction interaction = UI_InteractionFromBlock(block);
    R_Rect rect = block->rect;
    UI_Vec2 at = { rect.x0, rect.y1 + floorf(4.0f * m->scale + 0.5f) };
    if (enabled && interaction.clicked) {
        Prog_Command *command = Prog_QueueCommand(state, kind, 0, 0, interaction.clickOrder);
        command->at = at;
        if (rect.x0 > (UI->root->rect.x0 + UI->root->rect.x1) * 0.5f) command->atRight = rect.x1;
    }
}

// The expand button's glyph, two folders each with a dash at its side; no icon in the font has its shape.
function void Prog__ExpandButton(Prog_State *state, b32 on, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 width = Prog_ToolbarButtonWidth(m);
    Prog_PillButton(state, S("FilterExpand"), S(""), Prog_CommandKind_ToggleExpandFolder, on, m);
    UI_Block *button = UI->parent->last;
    // Its pixels at 125%: "#" is ink, and "+" and "-" the softer pixels of its smoothed edges. Expanded, the second folder hangs off the
    // first, as in a tree; the pointer over it, not its state, lights it.
    local_persist const char *const flat[] = {
        ".......+++++-.......",
        "......+######-......",
        "......+#+--+#######.",
        "......+#+...-######-",
        "-++++-+#+........+#-",
        "######+#+........+#-",
        "-++++-+#+........+#-",
        "......+#+........+#-",
        "......+############-",
        ".......++++++++++++.",
        "....................",
        ".......+++++-.......",
        "......+######-......",
        "......+#+..-#######-",
        "......+#+...-++++##-",
        "-++++-+#+........+#-",
        "######+#+........+#-",
        ".----.+#+........+#-",
        "......+#+--------+#-",
        "......+############-",
        ".......++++++++++++.",
    };
    local_persist const char *const tree[] = {
        ".....-++++-..........",
        ".....######+.........",
        ".....#+---#######+...",
        ".....#+...-######+...",
        "-++-.#+........-#+...",
        "####-#+........-#+...",
        "-++-.#+........-#+...",
        ".....#+........-#+...",
        ".....############+...",
        ".....++++++++++++-...",
        ".....................",
        ".+-....-+++++........",
        "-#+....+######.......",
        "-#+....+#-..+#######.",
        "-#+....+#-...-++++##.",
        "-#++++-+#-........+#.",
        "-#####++#-........+#.",
        "..----.+#-........+#.",
        ".......+#---------+#.",
        ".......+############.",
        "........+++++++++++-.",
    };
    static_assert(CArrayCount(flat) == CArrayCount(tree));
    const char *const *pixels = on ? tree : flat;
    f32 unit = m->scale / 1.25f;
    R_Color ink = UI->hotKey == button->key ? theme->text : theme->icon;
    // On whole pixels from where the button and the filter's pill were laid out last, since they can sit between them: a pixel right of the
    // button's middle and a pixel above the pill's, which keeps it in place while the button moves as the filter opens, as there.
    f32 x = floorf(button->rect.x0 + (width - 20 * unit) * 0.5f + unit) - button->rect.x0;
    f32 y = floorf(state->panel.filterRect.y0 + (m->pill - 21 * unit) * 0.5f - unit + 0.5f) - button->rect.y0;
    UI_Parent(button) {
        for (u32 row = 0; row < CArrayCount(flat); ++row) {
            for (u32 at = 0; pixels[row][at];) {
                char level = pixels[row][at];
                u32 from = at;
                while (pixels[row][at] == level) ++at;
                if (level == '.') continue;
                f32 left = floorf((f32)from * unit + 0.5f), top = floorf((f32)row * unit + 0.5f);
                R_Color color = ink;
                color.a *= level == '#' ? 1.0f : level == '+' ? 0.45f : 0.2f;
                UI_SetNextFloatingOffset((UI_Vec2){ x + left, y + top });
                UI_SetNextPrefWidth(UI_Pixels(MaxF32(1, floorf((f32)at * unit + 0.5f) - left)));
                UI_SetNextPrefHeight(UI_Pixels(MaxF32(1, floorf((f32)(row + 1) * unit + 0.5f) - top)));
                UI_SetNextColors((UI_Colors){ .background = color });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
    }
}

// `color` softened toward the secondary text, as the git status's counts take it beside the plain branch name.
function R_Color Prog__Muted(R_Color color)
{
    R_Color dim = Prog_CurrentTheme()->textDim;
    return (R_Color){ color.r + (dim.r - color.r) * 0.45f, color.g + (dim.g - color.g) * 0.45f, color.b + (dim.b - color.b) * 0.45f, color.a };
}

// The branch of the git repository the shown folder is in, in the path's font: the commits to push and to pull beside it, then the changes
// not yet committed by kind, each in the color its files take in the list.
function void Prog__GitStatus(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->gitPanel.status.branch.length) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 bar = Prog_StripHeight(m), gap = floorf(8.0f * m->scale + 0.5f), close = floorf(3.2f * m->scale + 0.5f), pad = floorf(6.4f * m->scale + 0.5f);
    // Its parts' texts first, for the width of the button they make, which opens the dropdown of the repository's branches.
    String counts[2] = {0}, changes[Prog_GitMark_Count] = {0};
    local_persist const char *const signs[Prog_GitMark_Count] = { 0, "?", "+", "~", "!" };
    f32 width = 2 * pad + R_TextWidth(m->icons, Icon_GitBranch) + close + R_TextWidth(m->font, state->gitPanel.status.branch);
    for (u32 side = 0; side < 2; ++side) {
        i32 count = side ? state->gitPanel.status.behind : state->gitPanel.status.ahead;
        if (count <= 0) continue;
        counts[side] = StrFormat(frame, "%d", count);
        width += gap + R_TextWidth(m->iconsSmall, side ? Icon_ArrowDown : Icon_ArrowUp) + R_TextWidth(m->font, counts[side]);
    }
    for (u32 mark = Prog_GitMark_Untracked; mark < Prog_GitMark_Count; ++mark) {
        if (!state->gitPanel.status.counts[mark]) continue;
        changes[mark] = StrFormat(frame, "%s%u", signs[mark], state->gitPanel.status.counts[mark]);
        width += gap + R_TextWidth(m->font, changes[mark]);
    }
    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "GitStatus/%" PRIu64, Prog_PanelId(state)));
    b32 open = state->git.branchesOpen && state->git.branchesPanel == Prog_PanelId(state), hot = UI->hotKey == key;
    // The panel's keys are its own, so the dropdown, built over everything, finds the button by the key it had.
    if (open) Prog_HangBranches(state, key);
    R_Color washed = theme->selection;
    washed.a *= theme->hoverAmount.r;
    Prog_Spacer(UI_Pixels(m->gap - pad), UI_Pixels(bar));
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(Prog_ToolbarButtonHeight(m)));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(floorf(4.0f * m->scale + 0.5f));
    UI_SetNextColors((UI_Colors){ .background = open ? theme->selection : washed });
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | ((open || hot) ? UI_Flag_DrawBackground : 0));
    UI_Interaction press = UI_InteractionFromBlock(button);
    if (press.clicked) Prog_QueueCommand(state, Prog_CommandKind_GitBranchesOpen, 0, 0, press.clickOrder);
    Prog_PopupTooltip(state, Tr("Switch branch."));
    UI_Parent(button) {
        f32 inner = Prog_ToolbarButtonHeight(m);
        Prog_IconBlock(Icon_GitBranch, 0, inner, theme->icon, 0.5f, m);
        Prog_Spacer(UI_Pixels(close), UI_Pixels(inner));
        Prog_Label(state->gitPanel.status.branch, UI_TextContent(), inner, 0, open ? theme->contentSelection : theme->text, 0);
        for (u32 side = 0; side < 2; ++side) {
            if (!counts[side].length) continue;
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(inner));
            Prog_SmallIcon(side ? Icon_ArrowDown : Icon_ArrowUp, 0, inner, Prog__Muted(theme->codeHeading), 0.5f, m);
            Prog_Label(counts[side], UI_TextContent(), inner, 0, Prog__Muted(theme->codeHeading), 0);
        }
        for (u32 mark = Prog_GitMark_Untracked; mark < Prog_GitMark_Count; ++mark) {
            if (!changes[mark].length) continue;
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(inner));
            Prog_Label(changes[mark], UI_TextContent(), inner, 0, Prog__Muted(Prog_GitInk((Prog_GitMark)mark)), 0);
        }
    }
    // Commits to pull are pulled by the button beside it, shown only where git can bring them in without merging or touching a change not committed.
    if (state->gitPanel.status.pullable) {
        UI_Interaction pull = Prog_TextButton(StrFormat(frame, "GitPull/%" PRIu64, Prog_PanelId(state)), Icon_Download, m->icons, UI_Pixels(Prog_ToolbarButtonWidth(m)),
                                              Prog_ToolbarButtonHeight(m), 0, theme->icon, theme->text, theme->iconDisabled, Prog_CommandAvailable(state, Prog_CommandKind_GitPull), m);
        Prog_NoteTooltip(state, Prog_CommandKind_GitPull, (String){0});
        if (pull.clicked && Prog_CommandAvailable(state, Prog_CommandKind_GitPull)) Prog_QueueCommand(state, Prog_CommandKind_GitPull, 0, 0, pull.clickOrder);
    }
    Prog_Spacer(UI_Pixels(m->gap - pad), UI_Pixels(bar));
}

// A copy's flash since `start` over the current block: `color` washes in and out, to `amount` of its opacity.
function void Prog_CopyFlash(u64 start, R_Color color, f32 amount, UI_Vec2 offset, UI_Size width, UI_Size height, f32 radius)
{
    u64 since = UI_Since(start);
    if (!start || since >= Prog_Microseconds(Prog_Motion_CopyFlash)) return;
    R_Color flash = color;
    flash.a *= amount * (UI->animate ? sinf(3.14159265f * Prog_Passed(since, Prog_Motion_CopyFlash)) : 1);
    UI_SetNextFloatingOffset(offset);
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(height);
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = flash });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    UI_KeepAnimating();
}

// Flashes the path in the path bar, or the selected items, as what was just copied.
function void Prog_FlashCopied(Prog_State *state, b32 items)
{
    u64 now = PlatformNowMicroseconds();
    if (items) state->panel.itemsFlashTime = now;
    else state->panel.pathFlashTime = now;
}

// A button that goes to `to`, which its tip says; `able` while there is somewhere to go.
function void Prog__GoButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 able, String to, const Prog_Metrics *m)
{
    Prog_ToolbarButton(state, identity, icon, kind, able, m);
    if (to.length) Prog_DetailTooltip(state, P_NativePath(&state->frameArena, to));
}

function void Prog__Toolbar(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 bar = Prog_StripHeight(m);
    UI_Block *toolbar = Prog_Box(UI_Flex(), UI_Pixels(bar), UI_Layout_Horizontal, theme->background, 0);
    UI_Parent(toolbar) {
        Prog_Spacer(UI_Pixels(floorf(4.8f * m->scale + 0.5f)), UI_Pixels(bar));
        String back = Prog_BackPath(state), up = Prog_UpPath(state->tab.directory.path);
        b32 forward = state->tab.historyAt + 1 < state->tab.history.header.count;
        Prog__GoButton(state, NoTr("Back"), Icon_ArrowLeft, Prog_CommandKind_Back, back.length != 0, back, m);
        Prog__GoButton(state, NoTr("Forward"), Icon_ArrowRight, Prog_CommandKind_Forward, forward, forward ? state->tab.history.v[state->tab.historyAt + 1] : (String){0}, m);
        Prog__GoButton(state, S("Up"), Icon_ArrowUp, Prog_CommandKind_Up, up.length != 0, up, m);
        Prog_MenuButton(state, S("HistoryMenu"), Icon_ChevronDown, Prog_CommandKind_HistoryMenu, state->tab.history.header.count > 1, 0, m);
        // The folder's bookmark and its kept view are in the panel menu, not here.
        Prog_Spacer(UI_Pixels(floorf(6.4f * m->scale + 0.5f)), UI_Pixels(bar));
        Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog_Spacer(UI_Pixels(floorf(7.2f * m->scale + 0.5f)), UI_Pixels(bar));
        // A path wider than the room shows its end, cut off at the left.
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(bar));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextScrollOffset((UI_Vec2){ 1e9f, 0 });
        UI_Block *crumbs = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "Breadcrumbs/%" PRIu64, Prog_PanelId(state))), UI_Flag_Clip | UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable);
        // A right click opens the path's menu for the crumb under the pointer, or the shown folder away from the crumbs; a left click away from them edits the path.
        UI_Interaction strip = UI_InteractionFromBlock(crumbs);
        u64 hovered = UINT64_MAX;
        if (state->currentPanel == state->activePanel) state->browser.pathMenuAt = (UI_Vec2){ crumbs->rect.x0, crumbs->rect.y1 };
        UI_Parent(crumbs) {
            b32 fromStart = false;
            hovered = Prog__Breadcrumbs(state, crumbs->rect.x1 - crumbs->rect.x0, &fromStart, m);
            if (fromStart) crumbs->scrollOffset.x = crumbs->scrollShown.x = 0;
            // A path copied flashes the path bar.
            if (crumbs->rect.x1 > crumbs->rect.x0) {
                f32 inset = floorf(3.2f * m->scale + 0.5f);
                Prog_CopyFlash(state->panel.pathFlashTime, theme->selection, 0.45f, (UI_Vec2){ 0, inset }, UI_Pixels(crumbs->rect.x1 - crumbs->rect.x0), UI_Pixels(bar - 2 * inset), floorf(4.0f * m->scale + 0.5f));
            }
        }
        if (strip.pressed && strip.button == MouseButton_Right) {
            u64 shownEnd = 0;
            Prog_CrumbsPath(state, &shownEnd);
            Prog_QueueCommand(state, Prog_CommandKind_PathMenu, hovered != UINT64_MAX ? hovered : shownEnd, 0, strip.pressOrder)->at = UI->mouse;
        }
        if (strip.clicked && strip.button == MouseButton_Left && hovered == UINT64_MAX) Prog_QueueCommand(state, Prog_CommandKind_EditPath, 0, 0, strip.clickOrder);
        Prog__GitStatus(state, m);
        Prog_MenuButton(state, S("PanelMenu"), Icon_EllipsisVertical, Prog_CommandKind_PanelMenu, true, 0, m);
        Prog_Spacer(UI_Pixels(m->inset * 0.4f), UI_Pixels(bar));
    }
}

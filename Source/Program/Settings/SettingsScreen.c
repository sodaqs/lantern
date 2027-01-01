// The Settings screen, in place of the panels, as Sonora's settings are a page of its own: a search box and the tabs over a column of
// groups, each named at its left over its rows, a row's name with an (i) whose tip describes it, and its control at the right.
// Its measures are Sonora's: rows at least 40 tall, controls 32 (Prog_RowHeight) and switches 22, pickers 190 wide or 260 for a family or
// a language, the column at most 640 wide and 24 from the sheet's sides, its groups' names in its first 124, and groups 18 from the lines
// between them.

// The Settings screen's tabs by their names, and each group's tab and name.
global const String Prog_SettingsTabNames[Prog_SettingsTab_Count] = {
    TrInit("General"), TrInit("Appearance"), TrInit("Files"), TrInit("Mouse and Keys"), TrInit("Inspector and Media"), TrInit("Shortcuts"),
};

// The rows the shown tab has, each in its group, and where each starts on its page and how tall it is, with the page's height: the tab's
// title, then its groups, a line between each two, each group's name in the column at its left, or over its rows where the page is narrow.
typedef struct Prog__SettingsLayout {
    u32 count;
    u32 *rows;
    u8 *groups;
    f32 *ys, *heights;
    f32 height;
    f32 column, x, rowsX, rowsWidth;
    b32 stacked;
} Prog__SettingsLayout;

function Prog__SettingsLayout Prog__SettingsLayOut(Prog_State *state, f32 pageWidth, const Prog_Metrics *m)
{
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    Prog__SettingsLayout result = {0};
    result.rows = ArenaPushArray(frame, Prog_SettingsMaxRows, u32);
    result.groups = ArenaPushArray(frame, Prog_SettingsMaxRows, u8);
    result.count = Prog_SettingsTabRows(state, state->settingsTab, result.rows, result.groups);
    result.ys = ArenaPushArray(frame, result.count + 1, f32);
    result.heights = ArenaPushArray(frame, result.count + 1, f32);
    f32 margin = floorf(24.0f * s + 0.5f);
    result.column = MinF32(floorf(640.0f * s + 0.5f), MaxF32(0, pageWidth - 2 * margin));
    result.x = floorf((pageWidth - result.column) * 0.5f);
    result.stacked = result.column < 520.0f * s;
    f32 label = result.stacked ? 0 : floorf(124.0f * s + 0.5f) + floorf(16.0f * s + 0.5f);
    result.rowsX = result.x + label;
    result.rowsWidth = result.column - label;
    f32 groupPad = floorf(18.0f * s + 0.5f), y = floorf(10.0f * s + 0.5f) + m->title->lineHeight + floorf(14.0f * s + 0.5f);
    for (u32 i = 0; i < result.count; ++i) {
        b32 first = i == 0 || result.groups[i] != result.groups[i - 1];
        if (first) {
            if (i) y += groupPad + MaxF32(1, floorf(s + 0.5f));
            y += groupPad;
            if (result.stacked) y += floorf(m->detail->lineHeight * 1.8f + 0.5f);
        }
        result.ys[i] = y;
        result.heights[i] = Prog__SettingsRowSize(state, result.rows[i], result.rowsWidth, m);
        y += result.heights[i];
    }
    result.height = y + groupPad + floorf(120.0f * s + 0.5f);
    return result;
}

// The search box's results under it: each row's tab's icon, its name with what was typed lit, and where it is, its tab and its group.
function void Prog__SettingsResults(Prog_State *state, f32 x, f32 y, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, pad = floorf(5.0f * s + 0.5f), rowHeight = Prog__Roomy(m->font, 34.0f, 2.3f, s), radius = floorf(10.0f * s + 0.5f);
    u32 found[6];
    u32 count = Prog_SettingsFind(state, found, CArrayCount(found));
    state->settingsHighlight = count ? Min(state->settingsHighlight, count - 1) : 0;
    f32 height = 2 * pad + (count ? (f32)count * rowHeight : rowHeight);
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("SettingsResults")));
    // In the page, which its offsets are from.
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SettingsResults")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    state->settingsSearchRect.y1 = MaxF32(state->settingsSearchRect.y1, box->rect.y1);
    UI_Parent(box) {
        if (!count) Prog__Label(Tr("No settings found"), UI_Flex(), rowHeight, floorf(10.0f * s + 0.5f), theme->textDim, 0);
        String typed = Prog_EditText(&state->settingsSearch), other = Prog_OtherLayout(frame, typed);
        for (u32 i = 0; i < count; ++i) {
            u32 row = found[i], group = 0, tab = Prog_SettingsRowTab(row, &group);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SettingsResult/%u", row));
            b32 lit = i == state->settingsHighlight || UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(rowHeight));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ floorf(10.0f * s + 0.5f), 0, floorf(10.0f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(6.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->selection });
            UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (lit ? UI_Flag_DrawBackground : 0));
            UI_Interaction go = UI_InteractionFromBlock(entry);
            if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_SettingsGo, row, 0, go.clickOrder);
            UI_Parent(entry) {
                Prog__Icon(Prog_SettingsTabIcon(tab), floorf(26.0f * s + 0.5f), rowHeight, lit ? theme->text : theme->icon, 0, m);
                String label, tooltip;
                Prog_SettingsRowText(row, false, &label, &tooltip);
                String where = StrFormat(frame, "%S  \xE2\x80\xBA  %S", Prog_Tr(Prog_SettingsTabNames[tab]), Prog_SettingsGroupName(group));
                f32 whereWidth = MinF32(ceilf(R_TextWidth(m->detail, where)) + 1, floorf(width * 0.45f));
                u8 *marks = ArenaPushArray(frame, label.length + 1, u8);
                Prog_PaletteScore(label, tooltip, typed, other, marks, NULL);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(rowHeight));
                UI_SetNextChildrenLayout(UI_Layout_Vertical);
                UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((rowHeight - m->line) * 0.5f), 0, 0 });
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) Prog__MarkedText(label, marks, m->font, m->line, lit ? theme->contentSelection : theme->text);
                UI_SetNextFont(m->detail);
                Prog__Label(Prog__Ellipsize(frame, m->detail, where, whereWidth), UI_Pixels(whereWidth), rowHeight, 0, lit ? theme->text : theme->textDim, 1);
            }
        }
    }
}

// The Settings screen in `area`, the room right of the sidebar: the active panel's tab strip with the Settings tab shown, and under it
// the page, its header with the search box and the tabs over the shown tab's rows, which scroll under it.
function void Prog__SettingsScreen(Prog_State *state, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 s = scale, width = area.x1 - area.x0;
    UI->keySeed = 0;
    Prog__UsePanel(state, state->activePanel);
    state->optionHovered = 0;
    f32 pageTop = area.y0 + m->separator + Prog__TitleStripHeight(m), pageHeight = MaxF32(0, area.y1 - pageTop);
    UI_SetNextFloatingOffset((UI_Vec2){ area.x0 - view.x0, area.y0 - view.y0 });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(area.y1 - area.y0));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *holder = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(holder) {
        // The window's top border over the strip, which keeps clear of the sidebar's toggle at the window's left edge.
        Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__TabStrip(state, width, true, MaxF32(0, Prog__ToggleRoom(m) - (area.x0 - view.x0)), true, state->sheetCorner, scale, m);
        // The page is the sheet, in the background color; over a see-through window the sheet's tint is under it already.
        b32 tinted = Prog__SheetTint(state).a > 0;
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(pageHeight));
        UI_SetNextColors((UI_Colors){ .background = theme->background });
        UI_Block *page = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SettingsPage")), UI_Flag_Clip | (tinted ? 0 : UI_Flag_DrawBackground));
        UI_Parent(page) {
            // The header: the search box, then the tabs in a pill, centered.
            f32 field = Prog__Roomy(m->font, 36.0f, 2.4f, s), tabHeight = Prog__Roomy(m->detail, 28.0f, 2.0f, s), pillPad = floorf(3.0f * s + 0.5f);
            f32 line = MaxF32(1, floorf(s + 0.5f)), pill = tabHeight + 2 * (pillPad + line);
            f32 headTop = floorf(24.0f * s + 0.5f), headGap = floorf(10.0f * s + 0.5f), header = headTop + field + headGap + pill + floorf(14.0f * s + 0.5f);
            Prog__SettingsLayout layout = Prog__SettingsLayOut(state, width, m);
            f32 contentHeight = MaxF32(0, pageHeight - header);
            state->settingsScrollMax = MaxF32(0, layout.height - contentHeight);
            // A row a search went to comes into the middle of what shows of the page.
            for (u32 i = 0; state->settingsJump && i < layout.count; ++i) {
                if (layout.rows[i] != state->settingsJump - 1) continue;
                state->settingsScroll = floorf(layout.ys[i] + layout.heights[i] * 0.5f - contentHeight * 0.5f);
                break;
            }
            state->settingsJump = 0;
            state->settingsScroll = UI__Clamp(state->settingsScroll, 0, state->settingsScrollMax);
            f32 scroll = floorf(UI_Animate(UI_KeyFromStr(0, StrFormat(frame, "SettingsScroll/%u", (u32)state->settingsTab)), state->settingsScroll, state->settingsScroll) + 0.5f);
            // The rows, under the header.
            UI_SetNextFloatingOffset((UI_Vec2){ 0, header });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(contentHeight));
            UI_Block *content = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            state->settingsPageRect = (R_Rect){ area.x0, pageTop + header, area.x1, area.y1 };
            u64 now = UI->nowMicroseconds;
            f32 since = state->settingsMarked ? (f32)(now - Min(state->settingsMarkedAt, now)) / 1e6f : 10;
            f32 lit = since < 1.4f ? 1 : MaxF32(0, 1 - (since - 1.4f) / 0.9f);
            if (state->settingsMarked && lit <= 0) state->settingsMarked = 0;
            if (lit > 0) UI_KeepAnimating();
            UI_Parent(content) {
                // The tab's title.
                String title = Prog_Tr(Prog_SettingsTabNames[state->settingsTab]);
                UI_SetNextFloatingOffset((UI_Vec2){ layout.x, floorf(10.0f * s + 0.5f) - scroll });
                UI_SetNextPrefWidth(UI_Pixels(layout.column));
                UI_SetNextPrefHeight(UI_Pixels(m->title->lineHeight));
                UI_SetNextFont(m->title);
                UI_SetNextColors((UI_Colors){ .text = theme->text });
                UI_SetNextText(title);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                f32 groupPad = floorf(18.0f * s + 0.5f);
                for (u32 i = 0; i < layout.count; ++i) {
                    f32 y = layout.ys[i] - scroll, h = layout.heights[i];
                    b32 first = i == 0 || layout.groups[i] != layout.groups[i - 1];
                    if (first) {
                        // The line over the group, and its name, beside its first row or over it.
                        if (i) {
                            UI_SetNextFloatingOffset((UI_Vec2){ layout.x, y - groupPad - line - (layout.stacked ? floorf(m->detail->lineHeight * 1.8f + 0.5f) : 0) });
                            UI_SetNextPrefWidth(UI_Pixels(layout.column));
                            UI_SetNextPrefHeight(UI_Pixels(line));
                            UI_SetNextColors((UI_Colors){ .background = theme->separator });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                        f32 firstHeight = layout.rows[i] >= Prog_SettingsRow_Command ? h : MinF32(h, Prog__SettingsRowHeight(m) * 2);
                        f32 nameY = layout.stacked ? y - floorf(m->detail->lineHeight * 1.8f + 0.5f) : y + floorf((firstHeight - m->detail->lineHeight) * 0.5f);
                        if (layout.rows[i] == Prog_SettingsRow_Themes) nameY = y + floorf(6.0f * s + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ layout.x, nameY });
                        UI_SetNextPrefWidth(UI_Pixels(layout.stacked ? layout.column : floorf(124.0f * s + 0.5f)));
                        UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
                        UI_SetNextFont(m->detail);
                        UI_SetNextColors((UI_Colors){ .text = theme->textHeading });
                        UI_SetNextText(Prog_SettingsGroupName(layout.groups[i]));
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText | UI_Flag_Clip);
                    }
                    // Only the rows in sight, and a little past it.
                    if (y + h < -h || y > contentHeight + h) continue;
                    f32 rowLit = state->settingsMarked == layout.rows[i] + 1 ? lit : 0;
                    Prog__SettingsRow(state, layout.rows[i], layout.rowsX, y, layout.rowsWidth, h, rowLit, m);
                }
            }
            // The scroll bar: a thumb as long as the share of the page shown, where it is, which drags the page.
            if (state->settingsScrollMax > 0) {
                f32 bar = floorf(6.0f * s + 0.5f), track = contentHeight - 2 * bar, thumb = MaxF32(floorf(track * contentHeight / layout.height), floorf(32.0f * s + 0.5f));
                UI_Key key = UI_KeyFromStr(0, S("SettingsThumb"));
                b32 active = UI->activeKey == key;
                // It shows while the page scrolls, and while the pointer is at the page's right edge.
                R_Rect lane = state->settingsPageRect;
                lane.x0 = lane.x1 - 2 * bar;
                b32 reached = active || UI->hotKey == key || (!UI->activeKey && !UI->hotKey && UI->mouseKnown && UI__Contains(lane, UI->mouse));
                UI_SetNextOpacity(UI_ScrollBarShown(key, scroll, layout.height, reached));
                UI_SetNextFloatingOffset((UI_Vec2){ width - 2 * bar, header + bar + floorf((track - thumb) * scroll / state->settingsScrollMax) });
                UI_SetNextPrefWidth(UI_Pixels(bar));
                UI_SetNextPrefHeight(UI_Pixels(thumb));
                UI_SetNextCornerRadius(bar * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = active || UI->hotKey == key ? theme->textDim : theme->track });
                UI_Interaction drag = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable));
                if (drag.pressed) state->settingsGrab = state->settingsScroll;
                if (drag.active && track > thumb) {
                    state->settingsScroll = UI__Clamp(state->settingsGrab + (UI->mouse.y - UI->pressOrigin.y) * state->settingsScrollMax / (track - thumb), 0, state->settingsScrollMax);
                }
            }
            // The header, over the rows' room: the search box, which a press types in, Ctrl+F's chip in it, and the tabs under it.
            f32 boxWidth = layout.column, boxX = layout.x;
            UI_Key boxKey = UI_KeyFromStr(0, S("SettingsSearch"));
            UI_SetNextFloatingOffset((UI_Vec2){ boxX, headTop });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ floorf(10.0f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
            UI_SetNextCornerRadius(floorf(8.0f * s + 0.5f));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = state->settingsTyping ? theme->outlineSelection : UI->hotKey == boxKey ? theme->textDim : theme->outline });
            UI_Block *box = UI_AddBlockFromKey(boxKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
            state->settingsSearchRect = box->rect;
            UI_Interaction typeIn = UI_InteractionFromBlock(box);
            if (typeIn.pressed) Prog_QueueCommand(state, Prog_CommandKind_SettingsType, 1, 0, typeIn.pressOrder);
            UI_Parent(box) {
                Prog__SearchIcon(floorf(24.0f * s + 0.5f), field, theme->textDim, 0, 0, m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(field));
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                    if (!state->settingsSearch.length) {
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                        UI_SetNextPrefHeight(UI_Pixels(m->line));
                        UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                        UI_SetNextText(Tr("Search settings"));
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                    }
                    Prog__EditContents(&state->settingsSearch, 0, floorf((field - m->line) * 0.5f + 0.5f), state->settingsTyping, m);
                }
                Prog__Chip(NoTr("Ctrl F"), field, false, false, m);
            }
            // The tabs, each its icon and name, the shown one lit; where they do not fit, the others keep only their icons.
            f32 iconWidth = floorf(22.0f * s + 0.5f), tabPad = floorf(11.0f * s + 0.5f), gap = floorf(2.0f * s + 0.5f);
            f32 widths[Prog_SettingsTab_Count], total = 0;
            for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) widths[t] = iconWidth + ceilf(R_TextWidth(m->detail, Prog_Tr(Prog_SettingsTabNames[t]))) + 2 * tabPad;
            for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) total += widths[t] + (t ? gap : 0);
            b32 compact = total + 2 * (pillPad + line) > width - 2 * floorf(12.0f * s + 0.5f);
            if (compact) {
                total = 0;
                for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) {
                    if (t != state->settingsTab) widths[t] = iconWidth + 2 * floorf(6.0f * s + 0.5f);
                    total += widths[t] + (t ? gap : 0);
                }
            }
            f32 pillWidth = total + 2 * (pillPad + line);
            UI_SetNextFloatingOffset((UI_Vec2){ floorf((width - pillWidth) * 0.5f), headTop + field + headGap });
            UI_SetNextPrefWidth(UI_Pixels(pillWidth));
            UI_SetNextPrefHeight(UI_Pixels(pill));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ pillPad + line, 0, pillPad + line, 0 });
            UI_SetNextCornerRadius(floorf(10.0f * s + 0.5f));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = theme->caption, .border = theme->outline });
            UI_Block *tabs = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(tabs) for (u32 t = 0; t < Prog_SettingsTab_Count; ++t) {
                if (t) Prog__Spacer(UI_Pixels(gap), UI_Pixels(tabHeight));
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SettingsTab/%u", t));
                b32 shown = t == state->settingsTab, hot = UI->hotKey == key;
                UI_SetNextPrefWidth(UI_Pixels(widths[t]));
                UI_SetNextPrefHeight(UI_Pixels(tabHeight));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ compact && !shown ? floorf(6.0f * s + 0.5f) : tabPad - floorf(2.0f * s + 0.5f), 0, 0, 0 });
                UI_SetNextCornerRadius(floorf(7.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->selection });
                UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (shown ? UI_Flag_DrawBackground : 0));
                UI_Interaction pick = UI_InteractionFromBlock(button);
                if (pick.clicked && !shown) Prog_QueueCommand(state, Prog_CommandKind_SettingsTab, t, 0, pick.clickOrder);
                R_Color ink = shown ? theme->contentSelection : hot ? theme->text : theme->textDim;
                UI_Parent(button) {
                    UI_SetNextFont(m->iconsMedium);
                    Prog__Label(Prog_SettingsTabIcon(t), UI_Pixels(iconWidth), tabHeight, 0, ink, 0);
                    if (!compact || shown) {
                        UI_SetNextFont(m->detail);
                        Prog__Label(Prog_Tr(Prog_SettingsTabNames[t]), UI_Flex(), tabHeight, 0, ink, 0);
                    }
                }
                if (compact && !shown) Prog__DescribeTooltip(state, Prog_CommandKind_None, Prog_Tr(Prog_SettingsTabNames[t]));
            }
            // What the search finds, over the rest, while it is typed in.
            if (state->settingsTyping && state->settingsSearch.length) Prog__SettingsResults(state, boxX, headTop + field + floorf(4.0f * s + 0.5f), boxWidth, m);
        }
    }
}

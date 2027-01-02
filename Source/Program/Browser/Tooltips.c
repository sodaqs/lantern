// The tips: of a command, with its hotkeys, and of a folder, with what is in it.

// The tip of a sidebar folder, beside its row: its name over its path, when it was made, what it holds once that is counted, and the click that opens it in a tab.
function void Prog__FolderTip(Prog_State *state, f32 opacity, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String path = state->tooltip.path;
    // A drive's tip is its room, which is known, rather than what it holds, which would walk all of it.
    const P_Place *drive = NULL;
    for (u64 i = 0; i < state->sidebar.drives.header.count && !drive; ++i) if (Prog_PathsEqual(state->sidebar.drives.v[i].path, path)) drive = &state->sidebar.drives.v[i];
    // A folder on a server is not walked either, over its connection, for a tip: it says whose it is and whether that is connected.
    b32 server = !drive && P_IsServerPath(path);
    if (!drive && !server) Prog_InspectFolder(state, path);
    f32 s = m->scale, pad = floorf(12.0f * s + 0.5f), side = floorf(8.8f * s + 0.5f), row = floorf(21.6f * s + 0.5f), margin = floorf(6.4f * s + 0.5f);
    Arena *frame = &state->frameArena;
    b32 known = state->inspector.tipKnown;
    String waiting = S("...");
    String labels[] = { Prog_PathName(state, path), Tr("Created:"), Tr("Subfolders:"), Tr("Subfiles:"), Tr("Size:"), Tr("Cmd:") };
    String values[] = {
        Prog__CrumbPath(state, path),
        known && state->inspector.tip.created ? P_FormatFileTime(frame, state->inspector.tip.created) : known ? S("--") : waiting,
        known ? Prog_FormatCount(frame, state->inspector.tip.totals.folders) : waiting,
        known ? Prog_FormatCount(frame, state->inspector.tip.totals.files) : waiting,
        known ? Prog_FormatSize(frame, state->inspector.tip.totals.bytes) : waiting,
        Tr("Open In New Tab"),
    };
    if (drive) {
        labels[1] = Tr("Type:"), labels[2] = Tr("File System:"), labels[3] = Tr("Free:");
        values[0] = P_NativePath(frame, path);
        values[1] = drive->type.length ? Prog_Tr(drive->type) : S("--");
        values[2] = drive->fileSystem.length ? drive->fileSystem : S("--");
        values[3] = drive->totalBytes ? Prog_FormatSize(frame, drive->freeBytes) : S("--");
        values[4] = drive->totalBytes ? Prog_FormatSize(frame, drive->totalBytes) : S("--");
    }
    // The first line is its name, the last what a click does; those between are as many as are known.
    u32 shown = CArrayCount(labels);
    if (server) {
        shown = 3;
        labels[1] = Tr("Connection:");
        values[0] = path;
        values[1] = P_ServerStateOf(path) == P_ServerState_On ? Tr("Connected") : Tr("Not connected");
        labels[2] = labels[CArrayCount(labels) - 1], values[2] = values[CArrayCount(values) - 1];
    }
    String chips[] = { Tr("Ctrl+Click"), Tr("Middle Click") };
    f32 column = 0, valueWidth = 0, chipGap = floorf(4.8f * s + 0.5f), chipPad = floorf(4.8f * s + 0.5f);
    for (u32 i = 0; i < shown; ++i) column = MaxF32(column, R_TextWidth(m->font, labels[i]));
    column += floorf(13.6f * s + 0.5f);
    for (u32 i = 0; i < shown; ++i) valueWidth = MaxF32(valueWidth, R_TextWidth(m->detail, values[i]));
    f32 commandWidth = R_TextWidth(m->detail, values[shown - 1]);
    for (u32 i = 0; i < CArrayCount(chips); ++i) commandWidth += chipGap + R_TextWidth(m->detail, chips[i]) + 2 * chipPad;
    f32 width = 2 * side + column + MaxF32(valueWidth, commandWidth);
    f32 height = 2 * pad + (f32)shown * row;
    R_Rect view = UI->root->rect, item = state->tooltip.rect;
    // Right of the row and level with it.
    f32 x = item.x1, y = floorf((item.y0 + item.y1 - height) * 0.5f);
    x = floorf(MaxF32(view.x0 + margin, MinF32(x, view.x1 - margin - width)));
    y = floorf(MaxF32(view.y0 + margin, MinF32(y, view.y1 - margin - height)));
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x - view.x0, y - view.y0 });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ side, pad, side, pad });
    UI_SetNextCornerRadius(floorf(8.0f * s + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *tip = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    UI_Parent(tip) for (u32 i = 0; i < shown; ++i) {
        UI_Block *line = Prog_Box(UI_Fill(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(line) {
            Prog_Label(labels[i], UI_Pixels(column), row, 0, theme->text, 0);
            UI_SetNextFont(m->detail);
            Prog_Label(values[i], UI_TextContent(), row, 0, theme->textDim, 0);
            for (u32 c = 0; i + 1 == shown && c < CArrayCount(chips); ++c) {
                Prog_Spacer(UI_Pixels(chipGap), UI_Pixels(row));
                Prog_Chip(chips[c], row, false, false, m);
            }
        }
    }
}

function void Prog_Tooltip(Prog_State *state, const Prog_Metrics *m)
{
    // A folder's tip gone, or another's shown, as a drive's, what it was counting stops, as a big folder's walk would go on to its end for nothing.
    // A press hides the tip only while it is held, which keeps the count.
    if (state->inspector.tipJob && !StrIsEqual(state->tooltip.path, state->inspector.tipPath) && (state->tooltip.path.length || !UI->activeKey)) {
        P_RequestCancel(&state->inspector.tipJob->cancelToken);
        state->inspector.tipJob = NULL;
        state->inspector.tipPath = (String){0};
        state->inspector.tipKnown = false;
    }
    if (state->options.noTooltips || !state->tooltip.key || ((state->menu.open || state->palette.open) && !state->tooltip.above)) return;
    // None while something is dragged.
    if (state->browser.tabDrag || state->files.dragging || P_DropPending()) return;
    u64 waited = UI_TimeSince(UI_KeyFromStr(state->tooltip.key, S("TooltipWait")));
    if (waited < 700000) {
        UI_WakeAt(UI->nowMicroseconds + 700000 - waited);
        return;
    }
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, opacity = UI_Animate(UI_KeyFromStr(state->tooltip.key, S("TooltipShown")), 1, 0);
    if (state->tooltip.path.length) {
        Prog__FolderTip(state, opacity, m);
        return;
    }
    String label = state->tooltip.label.length ? state->tooltip.label : Prog_CommandLabel((Prog_CommandKind)state->tooltip.kind);
    // A tip with a place to go shows it over the command and leaves the hotkeys out.
    // A described button's words go over its command a line each, with its hotkeys or "Blank"; a tip of no command is only its words.
    String detail = state->tooltip.detail;
    b32 plain = state->tooltip.kind == Prog_CommandKind_None, described = state->tooltip.describes || plain;
    String hotkeys[3];
    b8 idle[3] = {0};
    u32 hotkeyCount = plain || (detail.length && !described) ? 0 : Prog_HotkeyTexts(&state->frameArena, state, (Prog_CommandKind)state->tooltip.kind, hotkeys, idle, 3);
    if (described && !plain && !hotkeyCount) hotkeys[hotkeyCount++] = Tr("Blank");
    ArrayStr lines = detail.length ? StrSplit(&state->frameArena, detail, '\n') : (ArrayStr){0};
    f32 pad = floorf(9.6f * s + 0.5f), gap = floorf(4.8f * s + 0.5f), chipGap = floorf(8.0f * s + 0.5f), lineHeight = floorf(37.6f * s + 0.5f);
    f32 margin = floorf(6.4f * s + 0.5f);
    // The rows of a described tip, and of the others its words and its command, as tall as each other.
    f32 top = described ? floorf(8.0f * s + 0.5f) : 0, pitch = described ? floorf(18.4f * s + 0.5f) : floorf(m->line * 1.6f + 0.5f);
    f32 commandRow = plain ? 0 : described ? floorf(32.0f * s + 0.5f) : detail.length ? pitch : lineHeight;
    f32 bottom = described ? floorf((plain ? 8.8f : 4.8f) * s + 0.5f) : 0;
    f32 height = top + (f32)lines.header.count * pitch + commandRow + bottom;
    String lead = Tr("Cmd:");
    f32 width = plain ? 0 : R_TextWidth(m->font, lead) + gap + R_TextWidth(m->font, label);
    for (u32 i = 0; i < hotkeyCount; ++i) width += chipGap + MaxF32(R_TextWidth(m->detail, hotkeys[i]) + 2 * floorf(4.8f * s + 0.5f), floorf(30.4f * s + 0.5f));
    for (u64 i = 0; i < lines.header.count; ++i) width = MaxF32(width, R_TextWidth(m->font, lines.v[i]));
    width += 2 * pad;
    R_Rect view = UI->root->rect, button = state->tooltip.rect;
    // Centered under the button and kept a little inside the window.
    f32 x = floorf((button.x0 + button.x1 - width) * 0.5f);
    f32 y = button.y1 + margin;
    if (y + height > view.y1) y = button.y0 - height - margin;
    x = floorf(MaxF32(view.x0 + margin, MinF32(x, view.x1 - margin - width)));
    f32 radius = floorf(8.0f * s + 0.5f);
    Prog_DropShadow(x - view.x0, floorf(y) - view.y0, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x - view.x0, floorf(y) - view.y0 });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0 });
    UI_SetNextChildrenPadding((UI_Padding){ pad, top, pad, bottom });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *tip = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    UI_Parent(tip) {
        for (u64 i = 0; i < lines.header.count; ++i) Prog_Label(lines.v[i], UI_TextContent(), pitch, 0, theme->text, 0.5f);
        if (!plain) {
            UI_SetNextPrefWidth(UI_Fill());
            UI_SetNextPrefHeight(UI_Pixels(commandRow));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *command = UI_AddBlock(0);
            UI_Parent(command) {
                Prog_Label(lead, UI_TextContent(), commandRow, 0, theme->text, 0);
                Prog_Spacer(UI_Pixels(gap), UI_Pixels(commandRow));
                Prog_Label(label, UI_TextContent(), commandRow, 0, theme->textDim, 0);
                for (u32 i = 0; i < hotkeyCount; ++i) {
                    Prog_Spacer(UI_Pixels(chipGap), UI_Pixels(commandRow));
                    Prog_Chip(hotkeys[i], commandRow, false, idle[i], m);
                }
            }
        }
    }
}

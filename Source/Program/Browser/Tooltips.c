// The tips: of a command, with its hotkeys, and of a folder, with what is in it.

// The tip of a sidebar folder, beside its row: its name over its path, when it was made, what it holds once that is counted, and the click that opens it in a tab.
function void Prog__FolderTip(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String path = state->tooltip.path;
    // A drive's tip is its room, which is known, rather than what it holds, which would walk all of it.
    const P_Place *drive = NULL;
    for (u64 i = 0; i < state->sidebar.drives.header.count && !drive; ++i) if (Prog_PathsEqual(state->sidebar.drives.v[i].path, path)) drive = &state->sidebar.drives.v[i];
    // A folder on a server is not walked either, over its connection, for a tip: it says whose it is and whether that is connected.
    b32 server = !drive && P_IsServerPath(path);
    if (!drive && !server) Prog_InspectFolder(state, path);
    f32 s = m->scale, pad = floorf(10.0f * s + 0.5f), side = floorf(14.0f * s + 0.5f), row = floorf(21.6f * s + 0.5f), margin = floorf(6.4f * s + 0.5f);
    Arena *frame = &state->frameArena;
    b32 known = state->inspector.tipKnown;
    String waiting = S("...");
    String labels[] = { Prog_PathName(state, path), Tr("Created:"), Tr("Subfolders:"), Tr("Subfiles:"), Tr("Size:"), Tr("Open In New Tab") };
    String values[] = {
        Prog__CrumbPath(state, path),
        known && state->inspector.tip.created ? P_FormatFileTime(frame, state->inspector.tip.created) : known ? S("--") : waiting,
        known ? Prog_FormatCount(frame, state->inspector.tip.totals.folders) : waiting,
        known ? Prog_FormatCount(frame, state->inspector.tip.totals.files) : waiting,
        known ? Prog_FormatSize(frame, state->inspector.tip.totals.bytes) : waiting,
        {0},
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
    f32 column = 0, valueWidth = 0, chipGap = floorf(4.8f * s + 0.5f);
    for (u32 i = 0; i + 1 < shown; ++i) column = MaxF32(column, R_TextWidth(m->font, labels[i]));
    column += floorf(13.6f * s + 0.5f);
    for (u32 i = 0; i + 1 < shown; ++i) valueWidth = MaxF32(valueWidth, R_TextWidth(m->detail, values[i]));
    f32 commandWidth = ceilf(R_TextWidth(m->font, labels[shown - 1])) + floorf(13.6f * s + 0.5f);
    for (u32 i = 0; i < CArrayCount(chips); ++i) commandWidth += chipGap + Prog_ChipWidth(chips[i], m);
    f32 width = 2 * side + MaxF32(column + valueWidth, commandWidth);
    f32 height = 2 * pad + (f32)shown * row;
    R_Rect view = UI->root->rect, item = state->tooltip.rect;
    // Right of the row and level with it.
    f32 x = item.x1, y = floorf((item.y0 + item.y1 - height) * 0.5f);
    x = floorf(MaxF32(view.x0 + margin, MinF32(x, view.x1 - margin - width)));
    y = floorf(MaxF32(view.y0 + margin, MinF32(y, view.y1 - margin - height)));
    // One box for all of them, which comes anew for each folder.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(state->tooltip.key, S("FolderTipReveal")), m);
    Prog_Popup popup = { .x = x - view.x0, .y = y - view.y0, .width = width, .height = height, .radius = m->panel, .opacity = look.opacity, .scale = look.scale, .lift = look.lift,
                         .edge = m->stroke, .padding = { side, pad, side, pad }, .fill = theme->menu };
    UI_Block *tip = Prog_PopupBox(UI_KeyFromStr(0, S("FolderTip")), &popup, 0, m);
    UI_Parent(tip) for (u32 i = 0; i < shown; ++i) {
        UI_Block *line = Prog_Box(UI_Fill(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(line) {
            b32 last = i + 1 == shown;
            Prog_Label(labels[i], last ? UI_Flex() : UI_Pixels(column), row, 0, i ? theme->textDim : theme->text, 0);
            UI_SetNextFont(m->detail);
            if (!last) Prog_Label(values[i], UI_TextContent(), row, 0, i ? theme->text : theme->textDim, 0);
            for (u32 c = 0; last && c < CArrayCount(chips); ++c) {
                Prog_Spacer(UI_Pixels(chipGap), UI_Pixels(row));
                Prog_Chip(chips[c], row, false, false, m);
            }
        }
    }
}

// A key in a tip, a cap of the tip's own ink; `idle` for one that does nothing now.
function void Prog__TipKey(String text, f32 height, R_Color ink, b32 idle, const Prog_Metrics *m)
{
    f32 tall = floorf(m->detail->lineHeight + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(MaxF32(tall, ceilf(R_TextWidth(m->detail, text)) + 2 * floorf(4.0f * m->scale + 0.5f))));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    if (idle) UI_SetNextOpacity(0.5f);
    UI_Parent(UI_AddBlock(0)) {
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(4.0f * m->scale + 0.5f));
        UI_SetNextFont(m->detail);
        UI_SetNextColors((UI_Colors){ .background = Prog_Fade(ink, 0.14f), .text = Prog_Fade(ink, 0.8f) });
        UI_SetNextText(text);
        UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
    }
}

// What a tip says: its words a line each, broken where they are wide, and for a command its name before them with its hotkeys.
typedef struct Prog__TipText {
    String title;
    String hotkeys[3];
    b8 idle[3];
    u32 hotkeyCount;
    String lines[12];
    u32 lineCount;
} Prog__TipText;

function Prog__TipText Prog__TipWords(Prog_State *state, f32 most, const Prog_Metrics *m)
{
    Prog__TipText result = {0};
    if (state->tooltip.kind != Prog_CommandKind_None) {
        result.title = state->tooltip.label.length ? state->tooltip.label : Prog_CommandLabel((Prog_CommandKind)state->tooltip.kind);
        result.hotkeyCount = Prog_HotkeyTexts(&state->frameArena, state, (Prog_CommandKind)state->tooltip.kind, result.hotkeys, result.idle, CArrayCount(result.hotkeys));
    }
    ArrayStr lines = state->tooltip.detail.length ? StrSplit(&state->frameArena, state->tooltip.detail, '\n') : (ArrayStr){0};
    for (u64 i = 0; i < lines.header.count && result.lineCount < CArrayCount(result.lines); ++i) {
        result.lineCount += Prog_WrapLines(&state->frameArena, m->detail, lines.v[i], most, most, result.lines + result.lineCount, CArrayCount(result.lines) - result.lineCount);
    }
    return result;
}

// The tip of what the pointer rests on, in the text's color with the background's for its ink, so that it stands out from all it can be over. Once
// one shows, the next button's comes at once, and the box goes over to it rather than blink.
function void Prog_Tooltip(Prog_State *state, const Prog_Metrics *m)
{
    Prog_KeepFolderTip(state, state->tooltip.path);
    b32 none = state->options.noTooltips || !state->tooltip.key || ((state->menu.open || state->palette.open) && !state->tooltip.above) ||
               // None while something is dragged.
               state->browser.tabDrag || state->files.dragging || P_DropPending();
    // Where the last tip was is kept for a moment after it goes, by when the pointer is on the next button or on none.
    UI_Key liveKey = UI_KeyFromStr(0, S("TipLive")), xKey = UI_KeyFromStr(0, S("TipX")), yKey = UI_KeyFromStr(0, S("TipY")), comeKey = UI_KeyFromStr(0, S("TipCome"));
    b32 live = UI->animate && UI_Kept(liveKey) > 0;
    if (none || state->tooltip.path.length) {
        if (live && Prog_Steady(liveKey, 0, Prog_Wait_TipNext) > 0) UI_AnimationOf(xKey, 0), UI_AnimationOf(yKey, 0), UI_AnimationOf(comeKey, 0);
        if (none) return;
    }
    u64 waited = UI_TimeSince(UI_KeyFromStr(state->tooltip.key, S("TooltipWait")));
    if (waited < Prog_Microseconds(Prog_Wait_Tooltip) && (!live || state->tooltip.path.length)) {
        UI_WakeAt(UI->nowMicroseconds + Prog_Microseconds(Prog_Wait_Tooltip) - waited);
        return;
    }
    if (state->tooltip.path.length) {
        Prog__FolderTip(state, m);
        return;
    }
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, pad = floorf(9.0f * s + 0.5f), side = floorf(5.0f * s + 0.5f), gap = floorf(6.0f * s + 0.5f), margin = floorf(6.0f * s + 0.5f), line = floorf(m->detail->lineHeight * 1.2f + 0.5f);
    Prog__TipText words = Prog__TipWords(state, floorf(320.0f * s), m);
    f32 width = 0;
    for (u32 i = 0; i < words.hotkeyCount; ++i) width += (i ? floorf(4.0f * s + 0.5f) : gap) + MaxF32(floorf(m->detail->lineHeight + 0.5f), ceilf(R_TextWidth(m->detail, words.hotkeys[i])) + 2 * floorf(4.0f * s + 0.5f));
    if (words.title.length) width += ceilf(R_TextWidth(m->detail, words.title));
    for (u32 i = 0; i < words.lineCount; ++i) width = MaxF32(width, ceilf(R_TextWidth(m->detail, words.lines[i])));
    width += 2 * pad;
    f32 height = 2 * side + line * (f32)(words.lineCount + (words.title.length ? 1 : 0));
    R_Rect view = UI->root->rect, button = state->tooltip.rect;
    // Centered under the button and kept a little inside the window.
    f32 x = floorf((button.x0 + button.x1 - width) * 0.5f), y = button.y1 + margin;
    if (y + height > view.y1) y = button.y0 - height - margin;
    x = floorf(MaxF32(view.x0 + margin, MinF32(x, view.x1 - margin - width))) - view.x0, y = floorf(y) - view.y0;
    // It goes over to a button nearby; farther off it comes anew.
    UI_Animation *fromX = UI_AnimationOf(xKey, x), *fromY = UI_AnimationOf(yKey, y), *come = UI_AnimationOf(comeKey, 0);
    f32 close = 160.0f * s;
    if (!live || !fromX || !fromY || fabsf(fromX->value - x) > close || fabsf(fromY->value - y) > close * 0.25f) {
        if (fromX) *fromX = (UI_Animation){ .value = x, .startMicroseconds = fromX->startMicroseconds };
        if (fromY) *fromY = (UI_Animation){ .value = y, .startMicroseconds = fromY->startMicroseconds };
        if (come) *come = (UI_Animation){ .startMicroseconds = come->startMicroseconds };
    }
    UI_Animation *alive = UI_AnimationOf(liveKey, 1);
    if (alive) alive->value = 1;
    x = floorf(Prog_SpringTo(xKey, x, x, Prog_Spring_TipMove) + 0.5f), y = floorf(Prog_SpringTo(yKey, y, y, Prog_Spring_TipMove) + 0.5f);
    f32 in = UI->animate ? Prog_SpringTo(comeKey, 1, 0, Prog_Spring_TipCome) : 1;
    R_Color fill = theme->text, ink = theme->background.a > 0 ? theme->background : theme->menu;
    fill.a = ink.a = 1;
    Prog_PopupLook look = { .scale = 0.96f + 0.04f * in, .opacity = MinF32(1, in * 1.25f), .lift = 3 * s * (1 - in) };
    UI_Leave leave = { .seconds = Prog_Leave_Tip, .scale = 0.98f };
    Prog_DropShadow(UI_KeyFromStr(0, S("TipShadow")), x, y, width, height, m->radius, look, leave, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, side, pad, side });
    UI_SetNextCornerRadius(m->radius);
    UI_SetNextOpacity(look.opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextLift(look.lift);
    UI_SetNextLeave(leave);
    UI_SetNextColors((UI_Colors){ .background = fill });
    UI_Block *tip = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Tip")), UI_Flag_Floating | UI_Flag_DrawBackground);
    UI_Parent(tip) {
        if (words.title.length) {
            UI_Block *row = Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(row) {
                UI_SetNextFont(m->detail);
                Prog_Label(words.title, UI_Flex(), line, 0, ink, 0);
                for (u32 i = 0; i < words.hotkeyCount; ++i) {
                    Prog_Spacer(UI_Pixels(i ? floorf(4.0f * s + 0.5f) : gap), UI_Pixels(line));
                    Prog__TipKey(words.hotkeys[i], line, ink, words.idle[i], m);
                }
            }
        }
        for (u32 i = 0; i < words.lineCount; ++i) {
            UI_SetNextFont(m->detail);
            Prog_Label(words.lines[i], UI_Flex(), line, 0, words.title.length ? Prog_Fade(ink, 0.7f) : ink, 0);
        }
    }
}

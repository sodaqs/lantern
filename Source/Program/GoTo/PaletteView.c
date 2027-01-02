// The palette as it is drawn, for commands, tabs, layouts and fonts.

// The palette's groups by their names and icons, which Shortcuts names its groups by too.
global const String Prog_CommandGroupNames[Prog_CommandGroup_Count] = {
    TrInit("Quick"), TrInit("Folder"), TrInit("View"), TrInit("Sort"), TrInit("Inspector"), TrInit("Panels"), TrInit("Tabs"), TrInit("Go To"), TrInit("Misc"),
    TrInit("Options"), TrInit("Rename"), TrInit("Text"), TrInit("Scroll"),
};

// The width of the palette and Go To in a window `view` wide: half of it, from 720 to 960 units,
// inside the margins.
function f32 Prog_PaletteWidth(f32 view, f32 margin, f32 s)
{
    return MinF32(view - 2 * margin, UI_Clamp(view * 0.5f, 720.0f * s, 960.0f * s));
}

// The keys that work a palette, in its footer: each key's chip, then what it does.
function void Prog_PaletteHints(const char *const *keys, const String *words, u32 count, f32 height, R_Color background, f32 radius, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_Block *hints = Prog_Box(UI_Flex(), UI_Pixels(height), UI_Layout_Horizontal, background, 0);
    hints->props.childrenAlignment = (UI_Vec2){ 0.5f, 0.5f };
    // At the box's bottom, round along its corners, which its clip alone would leave square.
    hints->props.cornerRadius = radius;
    hints->props.shape = R_Shape_SquareTopLeft | R_Shape_SquareTopRight;
    // The keys sit in quiet chips, flatter than the menus' hotkey chips.
    f32 chipPad = floorf(7.2f * s + 0.5f), chipHeight = floorf(16.0f * s + 0.5f);
    UI_Parent(hints) for (u32 i = 0; i < count; ++i) {
        if (keys[i]) {
            String key = StrFromCStr(keys[i]);
            UI_SetNextPrefWidth(UI_Pixels(MaxF32(R_TextWidth(m->detail, key) + 2 * chipPad, floorf(31.2f * s + 0.5f))));
            UI_SetNextPrefHeight(UI_Pixels(chipHeight));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(floorf(6.4f * s + 0.5f));
            UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * s + 0.5f)));
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder, .text = theme->textDim });
            UI_SetNextText(key);
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText);
            Prog_Spacer(UI_Pixels(floorf(1.6f * s + 0.5f)), UI_Pixels(height));
        } else {
            UI_SetNextFont(m->detail);
            Prog_LabelPadded(Prog_Tr(words[i]), UI_TextContent(), height, floorf(2.4f * s + 0.5f), floorf(12.8f * s + 0.5f), theme->textDim, 0);
        }
    }
}

function void Prog__PaletteBody(Prog_State *state, const Prog_Metrics *m);

// The palette, Go To, Search Tabs or Options while open, and for a moment after they close as they fade out.
function void Prog_Palette(Prog_State *state, const Prog_Metrics *m)
{
    if (state->palette.open) {
        state->palette.shown = true;
        state->palette.fade = 1;
        Prog__PaletteBody(state, m);
        return;
    }
    if (state->palette.shown) {
        state->palette.shown = false;
        state->palette.closedAt = UI->animate ? UI->nowMicroseconds : 0;
    }
    if (!state->palette.closedAt) return;
    // Gone in 120 ms, quickly at first (Sonora's quick motion, ease-out-quint).
    f32 since = (f32)(UI->nowMicroseconds - Min(state->palette.closedAt, UI->nowMicroseconds)) / 120000.0f;
    state->palette.fade = 1 - Prog_Bezier(since, 0.22f, 1, 0.36f, 1);
    if (since >= 1 || state->palette.fade < 0.01f) {
        state->palette.closedAt = 0;
        return;
    }
    UI_KeepAnimating();
    UI_NoInput() Prog__PaletteBody(state, m);
}

// The palette as it is laid out: what was found, and which of its rows show.
typedef struct Prog__PaletteLayout {
    const Prog_PaletteRow *rows;
    u32 count;
    String typed, other;   // what is typed, and that on the other keyboard layout
    b32 searching;
    // The `easeRows` rows of a group opening or closing, from `easeFirst`, `easeBody` tall, show `easeShown` of it, which leaves `easeHidden`.
    b32 easing;
    u32 easeRows, easeFirst;
    f32 easeShown, easeBody, easeHidden;
    f32 field, pad, width, radius;
    f32 row;               // a row's height, with the line under it
    u32 visible;           // the rows that fit
    u32 first, shown;
    // The rows are `total` tall, of which `inner` shows, from `pixel` on, `most` at most, `lag` past where the first row drawn starts.
    f32 total, inner, most, pixel, lag, listHeight;
    f32 groupWidth;        // of the groups' names in front of found commands
} Prog__PaletteLayout;

// A group opened or closed eases its rows into sight or out of it, as a list's groups do: `easeShown` of their height shows, in a clip, and
// the rows after it move by what is hidden.
function void Prog__PaletteEase(Prog_State *state, Prog__PaletteLayout *layout)
{
    layout->easeFirst = UINT32_MAX;
    if (state->palette.easeStart && !layout->searching) {
        // Eased in and out, cubic, over 180 ms, which starts and lands softly where a decay would leap off at once.
        f32 since = (f32)(UI->nowMicroseconds - Min(state->palette.easeStart, UI->nowMicroseconds)) / 1e6f, t = UI->animate ? MinF32(since / 0.18f, 1) : 1;
        f32 eased = t < 0.5f ? 4 * t * t * t : 1 - (2 - 2 * t) * (2 - 2 * t) * (2 - 2 * t) * 0.5f;
        for (u32 i = 0; i < layout->count; ++i) {
            if (layout->rows[i].kind == Prog_CommandKind_None || layout->rows[i].group != state->palette.easeGroup) continue;
            if (layout->easeFirst == UINT32_MAX) layout->easeFirst = i;
            ++layout->easeRows;
        }
        // One shut drops its rows once it has, the last frame showing none of them.
        layout->easing = layout->easeRows > 0;
        layout->easeShown = state->palette.easeFolding ? 1 - eased : eased;
        if (t >= 1) {
            state->palette.easeStart = 0;
            layout->easeShown = state->palette.easeFolding ? 0 : 1;
            layout->easing = layout->easing && state->palette.easeFolding;
        } else {
            UI_KeepAnimating();
        }
    }
}

// The field typed in, the descriptions' switch and the close button.
function void Prog__PaletteField(Prog_State *state, const Prog__PaletteLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextChildrenPadding((UI_Padding){ floorf(12.8f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
    UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(layout->field), UI_Layout_Horizontal, theme->inner, 0);
    // Round along the box's top corners, which its clip alone would leave square.
    box->props.cornerRadius = layout->radius;
    box->props.shape = R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight;
    UI_Parent(box) {
        Prog_SearchIcon(floorf(22.4f * s + 0.5f), layout->field, theme->textDim, 0, 0, m);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(layout->field));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            if (!state->palette.text.length) {
                // Placed as the edit's own text is.
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((layout->field - m->line) * 0.5f + 0.5f) });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Select a command..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog_EditContents(&state->palette.text, 0, floorf((layout->field - m->line) * 0.5f + 0.5f), true, m);
        }
        // The descriptions' switch, lit while they are hidden, then a line before the close button.
        UI_Key detailsKey = UI_KeyFromStr(0, S("PaletteDetailsButton"));
        b32 lit = state->palette.compact || UI->hotKey == detailsKey;
        R_Color wash = theme->selection;
        wash.a *= theme->hoverAmount.r;
        UI_SetNextPrefWidth(UI_Pixels(Prog_ToolbarButtonWidth(m)));
        UI_SetNextPrefHeight(UI_Pixels(Prog_ToolbarButtonHeight(m)));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
        UI_SetNextColors((UI_Colors){ .background = wash, .text = lit ? theme->text : theme->icon });
        UI_SetNextFont(m->icons);
        UI_SetNextText(state->palette.compact ? Icon_FileX : Icon_FileText);
        UI_Block *details = UI_AddBlockFromKey(detailsKey, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (lit ? UI_Flag_DrawBackground : 0));
        Prog_NoteTooltip(state, Prog_CommandKind_PaletteToggleDetails, Tr("Toggle Extra Details"));
        // Over the palette, which keeps the window's other tips out.
        Prog_TooltipAbove(state);
        UI_Interaction toggle = UI_InteractionFromBlock(details);
        if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteToggleDetails, 0, 0, toggle.clickOrder);
        f32 apart = floorf(6.4f * s + 0.5f);
        Prog_Spacer(UI_Pixels(apart), UI_Pixels(layout->field));
        Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog_Spacer(UI_Pixels(apart), UI_Pixels(layout->field));
        UI_Interaction close = Prog_CloseButton(S("PaletteCloseButton"), m);
        if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
    }
}

// The highlighted row's buttons star its command into Quick or out of it, bring back its default hotkeys once they changed and add a new one.
function void Prog__PaletteButtons(Prog_State *state, Prog_CommandKind kind, f32 slot, f32 face, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 quick = Prog_IsQuick(state, kind);
    UI_Interaction star = Prog_TextButton(StrFormat(&state->frameArena, "PaletteQuick/%u", (u32)kind), quick ? Icon_StarFilled : Icon_Star, m->icons,
                                          UI_Pixels(slot), face, 0, theme->text, theme->text, theme->iconDisabled, true, m);
    if (star.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteQuickToggle, (u64)kind, 0, star.clickOrder);
    Prog_PopupTooltip(state, quick ? Tr("Remove from Quick.") : Tr("Add to Quick."));
    if (Prog_HotkeysChanged(state, kind)) {
        UI_Interaction restore = Prog_TextButton(StrFormat(&state->frameArena, "PaletteRestore/%u", (u32)kind), Icon_RotateCcw, m->icons, UI_Pixels(slot), face, 0,
                                                 theme->text, theme->text, theme->iconDisabled, true, m);
        if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRestore, (u64)kind, 0, restore.clickOrder);
        Prog_PopupTooltip(state, Tr("Restore default hotkeys."));
    }
    UI_Interaction add = Prog_TextButton(StrFormat(&state->frameArena, "PaletteAdd/%u", (u32)kind), Icon_Plus, m->icons, UI_Pixels(slot), face, 0,
                                         theme->text, theme->text, theme->iconDisabled, true, m);
    if (add.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, (u64)kind, 0, add.clickOrder)->target = Prog_NewHotkeySlot;
    Prog_PopupTooltip(state, Tr("Assign new hotkey."));
}

// What the row of command `at` shows, which would do nothing now unless it is `able`.
function void Prog__PaletteCommand(Prog_State *state, const Prog__PaletteLayout *layout, Prog_PaletteRow at, b32 highlighted, b32 able, R_Color icon, f32 face, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, slot = floorf(21.6f * s + 0.5f);
    R_Color named = able || highlighted ? theme->text : theme->textDim;
    String label = Prog_CommandLabel((Prog_CommandKind)at.kind), tooltip = Prog_CommandTooltip((Prog_CommandKind)at.kind);
    if (layout->searching) {
        // A command found by searching shows its group in front of it, and a check in place of its icon while it is on.
        Prog_IconBlock(Prog_CommandChecked(state, (Prog_CommandKind)at.kind) ? Icon_Check : Prog_CommandGroupIcon(at.group), slot, face, icon, 0, m);
        Prog_Label(Prog_Tr(Prog_CommandGroupNames[at.group]), UI_Pixels(layout->groupWidth), face, 0, named, 0);
        Prog_IconBlock(Icon_ChevronRight, floorf(20.8f * s + 0.5f), face, icon, 0, m);
    } else if (Prog_CommandChecked(state, (Prog_CommandKind)at.kind)) {
        // A check, as the menus have, for the view, the sort and the grouping shown now.
        Prog_IconBlock(Icon_Check, slot + floorf(1.6f * s + 0.5f), face, icon, 0, m);
    } else {
        Prog_Spacer(UI_Pixels(slot + floorf(1.6f * s + 0.5f)), UI_Pixels(face));
    }
    // What was typed shows in the match color, in the label and in the description.
    u8 *labelMarks = layout->searching ? ArenaPushArray(&state->frameArena, label.length + 1, u8) : NULL;
    u8 *tooltipMarks = layout->searching ? ArenaPushArray(&state->frameArena, tooltip.length + 1, u8) : NULL;
    if (layout->searching) Prog_PaletteScore(label, tooltip, layout->typed, layout->other, labelMarks, tooltipMarks);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(face));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, state->palette.compact ? floorf((face - m->line) * 0.5f) : floorf(4.8f * s + 0.5f), 0, 0 });
    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(texts) {
        Prog_MarkedText(label, labelMarks, m->font, m->line, named);
        if (!state->palette.compact) {
            Prog_Spacer(UI_Flex(), UI_Pixels(floorf(2.4f * s + 0.5f)));
            R_Color described = theme->textDim;
            if (!able && !highlighted) described.a *= 0.6f;
            Prog_MarkedText(tooltip, tooltipMarks, m->detail, m->detail->lineHeight, highlighted ? theme->text : described);
        }
    }
    if (highlighted) Prog__PaletteButtons(state, (Prog_CommandKind)at.kind, slot, face, m);
    // Its hotkeys' chips, which a click rebinds.
    Prog_HotkeyChip chips[4];
    u32 chipCount = Prog_HotkeyChips(&state->frameArena, state, (Prog_CommandKind)at.kind, chips, CArrayCount(chips));
    for (u32 c = 0; c < chipCount; ++c) {
        Prog_Spacer(UI_Pixels(floorf(3.2f * s + 0.5f)), UI_Pixels(face));
        Prog_HotkeyChipButton(state, NoTr("Palette"), (Prog_CommandKind)at.kind, &chips[c], face, highlighted, m);
    }
}

// Row `i`: a group's title, which opens and closes it, or a command, which a click runs.
function void Prog__PaletteEntry(Prog_State *state, const Prog__PaletteLayout *layout, u32 i, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    Prog_PaletteRow at = layout->rows[i];
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Palette/%u/%u", (u32)at.group, (u32)at.kind));
    b32 highlighted = i == state->palette.highlight, hot = UI->hotKey == key && !highlighted;
    f32 face = layout->row - m->separator, slot = floorf(21.6f * s + 0.5f);
    // The pointer's row is the highlight's color washed out, inside its outline; a command that would do nothing now is dimmed,
    // and highlighted in that washed-out color.
    R_Color washed = theme->selection;
    washed.a *= theme->hoverAmount.r;
    b32 able = at.kind == Prog_CommandKind_None || Prog_CommandAvailable(state, (Prog_CommandKind)at.kind);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(face));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(12.0f * s + 0.5f), 0 });
    UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = highlighted && able ? theme->selection : washed, .border = theme->selection });
    UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0) | (hot ? UI_Flag_DrawBorder : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(entry);
    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
    UI_Parent(entry) {
        // The highlight shows a row that would do nothing in full, on its washed-out color.
        R_Color icon = highlighted ? theme->text : able ? theme->icon : theme->iconDisabled;
        if (at.kind == Prog_CommandKind_None) {
            // A group's title, which opens and closes it.
            b32 open = !(state->palette.folded & (1u << at.group));
            Prog_IconBlock(Prog_CommandGroupIcon(at.group), slot, face, icon, 0, m);
            Prog_Label(Prog_Tr(Prog_CommandGroupNames[at.group]), UI_Flex(), face, 0, theme->text, 0);
            Prog_IconBlock(Prog_FoldGlyph(key, open), floorf(m->line * 1.2f), face, icon, 0.5f, m);
        } else {
            Prog__PaletteCommand(state, layout, at, highlighted, able, icon, face, m);
        }
    }
}

// The scroll bar: a thumb as long as the share of the rows shown, where they are among all of them. It sits in the list's padding, `gutter` wide,
// which moves up with the rows while they slide part of a row, so it is moved back down by as much. Dragged, the list scrolls to the row
// nearest where it is taken, and stays there rather than following the highlight.
function void Prog__PaletteScrollBar(Prog_State *state, const Prog__PaletteLayout *layout, f32 side, f32 gutter, const Prog_Metrics *m)
{
    f32 bar = floorf(6.4f * m->scale + 0.5f), track = layout->listHeight - 2 * layout->pad, thumb = MaxF32(floorf(track * layout->inner / layout->total), layout->row);
    f32 wanted = Prog_ListScrollBar(&state->palette.scrollGrab, S("PaletteScrollBar"), layout->width - side - gutter, floorf(layout->lag), gutter, bar, track, thumb,
                                    floorf((track - thumb) * layout->pixel / layout->most), layout->pixel, layout->total);
    if (wanted >= 0) {
        f32 to = wanted / MaxF32(1, track - thumb) * layout->most;
        state->palette.scroll = Min((u32)floorf(to / layout->row + 0.5f), layout->count - layout->visible);
        state->palette.wheeled = true;
    }
}

// The rows in sight, and the scroll bar at their side.
function void Prog__PaletteList(Prog_State *state, Prog__PaletteLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, line = m->separator;
    // The groups in front of found commands are as wide as the widest name, as some languages' are long.
    layout->groupWidth = floorf(63.2f * s + 0.5f);
    for (u32 g = 0; g < Prog_CommandGroup_Count; ++g) layout->groupWidth = MaxF32(layout->groupWidth, ceilf(R_TextWidth(m->font, Prog_Tr(Prog_CommandGroupNames[g])) + m->gap));
    // Room on the right for the scroll bar while there is one.
    f32 side = floorf(6.4f * s + 0.5f), gutter = layout->most > 0.5f ? floorf(19.2f * s + 0.5f) : side;
    UI_SetNextChildrenPadding((UI_Padding){ side, layout->pad - floorf(layout->lag), gutter, layout->pad + floorf(layout->lag) });
    UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels(layout->listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
    UI_Parent(list) {
        UI_Block *easeBlock = NULL, *easeParent = NULL;
        for (u32 i = layout->first; i < layout->first + layout->shown; ++i) {
            // The easing group's rows go in a clip as tall as what shows of them below the scroll.
            b32 eases = layout->easing && layout->rows[i].kind != Prog_CommandKind_None && layout->rows[i].group == state->palette.easeGroup;
            if (eases && !easeBlock) {
                f32 above = (f32)(i - layout->easeFirst) * layout->row, inSight = (f32)(Min(layout->easeFirst + layout->easeRows, layout->first + layout->shown) - i) * layout->row;
                easeBlock = Prog_Box(UI_Flex(), UI_Pixels(MinF32(MaxF32(0, layout->easeBody - layout->easeHidden - above), inSight)), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
                easeParent = UI_PushParent(easeBlock);
            }
            if (!eases && easeBlock) {
                UI_PopParent(easeParent);
                easeBlock = NULL;
            }
            Prog__PaletteEntry(state, layout, i, m);
            if (i + 1 < layout->first + layout->shown) Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
        }
        if (easeBlock) UI_PopParent(easeParent);
        if (layout->most > 0.5f) Prog__PaletteScrollBar(state, layout, side, gutter, m);
    }
}

// The command palette under the toolbar: the text typed in a field at the top, the commands it finds in two-line rows with what
// each does and its hotkeys, and the keys that work it at the bottom.
function void Prog__PaletteBody(Prog_State *state, const Prog_Metrics *m)
{
    if (state->palette.mode == Prog_PaletteMode_GoTo) {
        Prog__GoTo(state, m);
        return;
    }
    if (state->palette.mode == Prog_PaletteMode_Tabs) {
        Prog_TabSearch(state, m);
        return;
    }
    if (state->palette.mode == Prog_PaletteMode_Layouts) {
        Prog_LayoutsPicker(state, m);
        return;
    }
    // The font dropdown opens over the Settings screen, under its button.
    if (state->palette.mode == Prog_PaletteMode_Fonts) {
        Prog_FontsDropdown(state, m);
        return;
    }
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("PaletteCatcher"), Prog_CommandKind_PaletteClose, 0);
    Prog__PaletteLayout made = {0}, *layout = &made;
    Prog_PaletteRow matches[Prog_MaxPaletteRows];
    layout->rows = matches;
    layout->count = Prog_PaletteMatches(state, matches);
    Prog_LightRow(state, state->palette.highlight, layout->count);
    layout->typed = Prog_EditText(&state->palette.text);
    layout->other = Prog_OtherLayout(&state->frameArena, layout->typed);
    layout->searching = layout->typed.length > 0;
    Prog__PaletteEase(state, layout);
    f32 s = m->scale, line = m->separator;
    f32 footer = floorf(31.2f * s + 0.5f);
    layout->field = floorf(39.2f * s + 0.5f), layout->pad = floorf(4.0f * s + 0.5f);
    layout->row = floorf((state->palette.compact ? 24.0f : 40.8f) * s + 0.5f) + line;
    // A font taller than the reference's grows the rows rather than cutting off the description under the label.
    if (!state->palette.compact) layout->row = MaxF32(layout->row, floorf(4.8f * s + 0.5f) + m->line + floorf(2.4f * s + 0.5f) + m->detail->lineHeight + line);
    f32 top = 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f), bottom = floorf(60.0f * s + 0.5f);
    // The box reaches down to the bottom margin, with as many rows as fit and the next one cut off under them, with lines between them.
    // The list scrolls only as far as keeps the highlight wholly in sight, unless the wheel scrolled it.
    f32 room = view.y1 - view.y0 - top - bottom - layout->field - 2 * line - footer - 2 * layout->pad;
    layout->visible = (u32)MaxF32(floorf((room + line) / layout->row), 1.0f);
    Prog_RevealLit(state, layout->count, layout->visible);
    // Of the easing rows' height, what is hidden, which the box gives up while no rows below fill it.
    layout->easeBody = (f32)layout->easeRows * layout->row, layout->easeHidden = layout->easing ? floorf(layout->easeBody * (1 - layout->easeShown) + 0.5f) : 0;
    // The list is as tall as its rows, or the room while they overflow it, whatever its scroll: at the end the last row lines up with its
    // bottom. The rows slide to where the scroll stops rather than jump, a pixel offset from the row the scroll is on.
    layout->total = (f32)layout->count * layout->row - line - layout->easeHidden;
    layout->inner = MinF32(layout->total, room);
    layout->most = MaxF32(0, layout->total - layout->inner);
    f32 scrolled = layout->count > layout->visible ? UI_Animate(UI_KeyFromStr(0, S("PaletteScroll")), (f32)state->palette.scroll, (f32)state->palette.scroll) : 0;
    layout->pixel = MinF32(scrolled * layout->row, layout->most);
    layout->first = Min((u32)(layout->pixel / layout->row), layout->count ? layout->count - 1 : 0);
    layout->shown = Min(layout->count - layout->first, layout->visible + 2 + (layout->easing ? layout->easeRows : 0));
    layout->lag = layout->pixel - (f32)layout->first * layout->row;
    layout->width = floorf(Prog_PaletteWidth(view.x1 - view.x0, margin, s));
    layout->listHeight = layout->inner + 2 * layout->pad;
    f32 height = layout->field + line + layout->listHeight + line + footer;
    // It rises into place as it opens and fades as it closes, at its own size throughout.
    Prog_PopupLook look = Prog_PaletteLook(state->palette.fade, UI_KeyFromStr(0, S("PaletteReveal")));
    layout->radius = floorf(8.0f * s + 0.5f);
    f32 x = floorf((view.x1 - view.x0 - layout->width) * 0.5f);
    Prog_Popup popup = { .x = x, .y = top, .width = layout->width, .height = height, .radius = layout->radius, .opacity = look.opacity, .scale = look.scale, .fill = Prog_FloatingFill() };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Palette")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        Prog__PaletteField(state, layout, m);
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__PaletteList(state, layout, m);
        // The keys that work the palette.
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "Up", "Down", 0, "Enter", 0, "Escape", 0 };
        local_persist const String words[] = { {0}, {0}, TrInit("to navigate"), {0}, TrInit("to use"), {0}, TrInit("to dismiss") };
        // In its own band, unless the box is already in the menus' color, which a second coat would darken.
        Prog_PaletteHints(keys, words, CArrayCount(keys), footer, theme->background.a < 1 ? (R_Color){0} : theme->menu, layout->radius, m);
    }
    // The outline over everything inside, so that rows do not cover it.
    Prog_PopupEdge(&popup, m);
}

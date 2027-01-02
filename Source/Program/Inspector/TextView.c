// Text in the inspector: its rows, wrapped or not, highlighted, selected and searched.

// Where each match of `needle` in `text` starts, apart from case, one after another without overlapping, into `out` when given; returns how many.
function u32 Prog_FindMatches(String text, String needle, u64 *out)
{
    u32 count = 0;
    // A first letter of ASCII rules out most places at a glance.
    u8 lead = needle.length && (u8)needle.value[0] < 0x80 ? Prog_FoldAscii((u8)needle.value[0]) : 0;
    for (u64 at = 0; needle.length && at + needle.length <= text.length && count < UINT32_MAX;) {
        b32 may = lead ? Prog_FoldAscii((u8)text.value[at]) == lead : ((u8)text.value[at] & 0xC0) != 0x80;
        if (may && Prog_StartsFolded(StrFrom(text, at), needle)) {
            if (out) out[count] = at;
            ++count;
            at += needle.length;
        } else {
            ++at;
        }
    }
    return count;
}

// Selects the inspector's next match after the selection, or with `back` the one before it, round from the end to the start, and scrolls to it.
function void Prog__InspectorFindStep(Prog_State *state, b32 back)
{
    if (!state->preview.findCount || !state->preview.findMatches) return;
    u64 at = state->preview.anchor;
    u32 pick = back ? state->preview.findCount - 1 : 0;
    for (u32 i = 0; i < state->preview.findCount; ++i) {
        u32 k = back ? state->preview.findCount - 1 - i : i;
        if (back ? state->preview.findMatches[k] < at : state->preview.findMatches[k] > at) {
            pick = k;
            break;
        }
    }
    state->preview.anchor = state->preview.findMatches[pick];
    state->preview.caret = state->preview.anchor + Prog_EditText(&state->preview.filter).length;
    state->preview.findJump = true;
}

// The character cells `text` takes, with tabs to the next stop of four.
function u32 Prog__TextCells(String text)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length;) {
        u32 width = 0;
        rune c = StrDecodeCells(text, &i, &width);
        cells += c == '\t' ? 4 - cells % 4 : width;
    }
    return cells;
}

// The same, but no more than about `most`, however long the text goes on.
function u32 Prog__TextCellsWithin(String text, u32 most)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length && cells < most;) {
        u32 width = 0;
        rune c = StrDecodeCells(text, &i, &width);
        cells += c == '\t' ? 4 - cells % 4 : width;
    }
    return cells;
}

// The offset in `text`, one row of the inspector, nearest to `cell` cells from its start, between its characters.
function u64 Prog__OffsetAtCell(String text, f32 cell)
{
    u32 cells = 0;
    for (u64 i = 0; i < text.length;) {
        u64 next = i;
        u32 width = 0;
        rune c = StrDecodeCells(text, &next, &width);
        if (c == '\t') width = 4 - cells % 4;
        if (width && cell < (f32)cells + (f32)width * 0.5f) return i;
        cells += width;
        i = next;
    }
    return text.length;
}

// Letters, digits and underscores, and any byte of a character past ASCII, which a double click selects runs of.
function b32 Prog__WordByte(u8 c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c >= 0x80;
}

// The rows `line` takes wrapped at `columns` cells: a space that does not fit starts the next row, and a word that does not is moved to it whole,
// unless it is the row's only one. `starts`, when not NULL, gets where each of the first `room` rows starts.
function u32 Prog__WrapLine(String line, u32 columns, u32 *starts, u32 room)
{
    u32 rows = 1, cells = 0;
    u64 rowStart = 0, breakAt = 0;
    if (starts && room) starts[0] = 0;
    for (u64 i = 0; i < line.length;) {
        u8 c = (u8)line.value[i];
        u64 next = i;
        u32 characterCells = 0;
        StrDecodeCells(line, &next, &characterCells);
        u32 width = c == '\t' ? 4 - cells % 4 : characterCells;
        if (cells && cells + width > columns) {
            u64 at = c != ' ' && c != '	' && breakAt > rowStart ? breakAt : i;
            if (starts && rows < room) starts[rows] = (u32)at;
            ++rows;
            rowStart = breakAt = at;
            cells = Prog__TextCells(StrFromTo(line, at, (i64)i));
            width = c == '\t' ? 4 - cells % 4 : characterCells;
        }
        cells += width;
        if (c == ' ' || c == '\t') breakAt = next;
        i = next;
    }
    return rows;
}

// A code token's color: lighter hues on a dark theme and deeper ones on a light one, told apart by how bright its text is.
function R_Color Prog__TokenColor(const Prog_Theme *theme, u8 kind)
{
    switch (kind) {
        case Prog_Token_Keyword: return theme->codeKeyword;
        case Prog_Token_String: return theme->codeString;
        case Prog_Token_Comment: return theme->textDim;
        case Prog_Token_Number: return theme->codeNumber;
        case Prog_Token_Heading: return theme->codeHeading;
        default: return theme->text;
    }
}

// One row of the inspector's text in `font`, `cell` wide per character: tabs to their stops, with `marks` spaces as dots and tabs as dashes,
// and the bytes flagged in `matched`, when not NULL, in the match color.
// Nothing is made for what is past `most` cells, the row's right edge, as a line not wrapped may be megabytes long.
function void Prog__InspectorRow(Prog_State *state, String text, const u8 *matched, const u8 *tokens, const R_Font *font, f32 cell, u32 most, f32 height, b32 marks, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 cells = 0;
    for (u64 start = 0; start < text.length && cells < most;) {
        u8 c = (u8)text.value[start];
        if (c == '\t') {
            u32 width = 4 - cells % 4;
            cells += width;
            ++start;
            UI_SetNextPrefWidth(UI_Pixels((f32)width * cell));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_Block *tab = UI_AddBlock(0);
            if (marks) UI_Parent(tab) {
                // A dash from the tab's first cell, short of the next stop.
                f32 thick = MaxF32(1, floorf(1.6f * m->scale + 0.5f));
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((height - thick + 1) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels((f32)width * cell - floorf(cell * 0.67f)));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextColors((UI_Colors){ .background = theme->textDim });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            continue;
        }
        // A run of spaces, as dots when marked, or of everything else up to the next tab or space, or to where the filter's letters start or stop.
        b32 spaces = c == ' ', match = matched && matched[start];
        u8 token = tokens ? tokens[start] : 0;
        u64 end = start;
        u32 runCells = 0;
        while (end < text.length && cells + runCells < most && text.value[end] != '\t' && (text.value[end] == ' ') == spaces && (matched && matched[end]) == match &&
               (tokens ? tokens[end] : 0) == token) {
            u32 width = 0;
            StrDecodeCells(text, &end, &width);
            runCells += width;
        }
        String run = StrFromTo(text, start, (i64)end);
        cells += runCells;
        start = end;
        if (spaces && !marks) {
            Prog_Spacer(UI_Pixels((f32)runCells * cell), UI_Pixels(height));
            continue;
        }
        StrBuilder dots = {0};
        if (spaces) for (u64 i = 0; i < run.length; ++i) StrBuildStr(&state->frameArena, &dots, S("·"));
        UI_SetNextFont(font);
        Prog_Label(spaces ? dots.buffer : run, UI_Pixels((f32)runCells * cell), height, 0, spaces ? theme->textDim : match ? theme->textMatch : Prog__TokenColor(theme, token), 0);
    }
}

// Which of the inspector text's shown lines holds `row`: the row itself without wrapping, else found among the lines' first rows.
function u32 Prog__TextRowLine(const Prog_State *state, u32 row, u32 columns, u32 shownCount)
{
    if (!columns) return row;
    u32 low = 0, high = shownCount;
    while (low + 1 < high) {
        u32 middle = (low + high) / 2;
        if (state->preview.rows[middle] <= row) low = middle;
        else high = middle;
    }
    return low;
}

// A big text file's scroll bar, for the whole file rather than the window it holds: the thumb sits where the top line is in the file, by its
// bytes, and let go elsewhere, the view goes there, in the window when it holds that place, else at the count's step there once counted.
function void Prog__TextScrollBar(Prog_State *state, UI_Block *view, f32 pitch, u32 top, u32 columns, u32 shownCount, const Prog_Metrics *m)
{
    u32 count = state->preview.lineCount;
    String text = state->preview.text;
    f32 viewHeight = view->rect.y1 - view->rect.y0;
    if (viewHeight <= 0 || !state->preview.size || !count) return;
    u64 at = state->preview.offset + state->preview.lines[Min(top, count - 1)];
    f64 lines = state->preview.textIndex.done ? (f64)state->preview.textIndex.lines : (f64)state->preview.size * (f64)count / (f64)Max(text.length, (u64)1);
    f32 target = 0;
    if (!Prog__WholeScrollBar(view, (f32)((f64)at / (f64)state->preview.size), (f32)MinF64(1, (f64)viewHeight / (lines * (f64)pitch)), S("InspectorText"), &target, m)) return;
    u64 place = (u64)((f64)target * (f64)state->preview.size);
    if (place >= state->preview.offset && place < state->preview.offset + text.length) {
        u32 low = 0, high = count;
        while (low + 1 < high) {
            u32 middle = (low + high) / 2;
            if (state->preview.offset + state->preview.lines[middle] <= place) low = middle;
            else high = middle;
        }
        // The view's rows are the lines kept by a filter, so the line found becomes the last kept one at or above it.
        u32 kept = 0;
        high = shownCount;
        while (kept + 1 < high) {
            u32 middle = (kept + high) / 2;
            if (state->preview.kept[middle] <= low) kept = middle;
            else high = middle;
        }
        view->scrollOffset.y = view->scrollShown.y = (f32)(columns && state->preview.rows ? state->preview.rows[kept] : kept) * pitch;
    } else if (state->preview.textIndex.done && state->preview.textIndex.count) {
        u64 step = Min(place / Prog_TextStep, state->preview.textIndex.count - 1);
        Prog_RequestTextWindow(state, state->preview.textIndex.offsets[step], state->preview.textIndex.numbers[step], state->preview.textIndex.states[step], true);
    }
}

function void Prog__WrapLook(Arena *arena, Prog_LineLook *look, String whole, u32 columns, u32 room)
{
    look->starts = ArenaPushArrayNoZero(arena, room, u32);
    look->starts[0] = 0;
    look->rows = columns ? Min(Prog__WrapLine(whole, columns, look->starts, room), room) : 1;
}

// The look of the line `whole`, the text's line `line`, wrapped into `room` rows of `columns` cells unless that is 0, with what `filter` or, when
// `found` is what it finds, that marks. A long line's is kept while it shows, the others' are made in the frame arena.
function Prog_LineLook Prog__LookAtLine(Prog_State *state, String whole, u32 line, String filter, String found, u32 columns, u32 room)
{
    Arena *arena = &state->frameArena;
    Prog_LongLine *kept = NULL;
    if (whole.length >= Prog_LongLineBytes) {
        Prog_LongLine wanted = { .text = whole.value, .length = whole.length, .textVersion = state->inspector.textVersion, .filterVersion = state->preview.filter.version,
                                 .columns = columns, .finding = (b8)(state->preview.finding != 0), .plain = (b8)(state->options.noHighlight != 0) };
        for (u32 i = 0; i < Prog_LongLines; ++i) {
            Prog_LongLine *slot = &state->inspector.longLines[i];
            if (slot->text == wanted.text && slot->length == wanted.length && slot->textVersion == wanted.textVersion && slot->filterVersion == wanted.filterVersion &&
                slot->finding == wanted.finding && slot->plain == wanted.plain) {
                slot->drawn = UI->frameIndex;
                if (slot->columns != columns) {
                    slot->columns = columns;
                    ArenaPopTo(&slot->arena, slot->wrapAt);
                    Prog__WrapLook(&slot->arena, &slot->look, whole, columns, room);
                }
                return slot->look;
            }
            if (!kept || slot->drawn < kept->drawn) kept = slot;
        }
        ArenaReset(&kept->arena, Prog_IdleArenaBytes);
        wanted.arena = kept->arena;
        wanted.drawn = UI->frameIndex;
        *kept = wanted;
        arena = &kept->arena;
    }
    Prog_LineLook look = {0};
    if (filter.length || found.length) look.matched = ArenaPushArray(arena, whole.length + 1, u8);
    if (filter.length) {
        Prog_FilterMatch(whole, filter, look.matched);
    } else if (found.length) {
        // What it finds is lit where it is, each match whole; the first that reaches into the line is looked for by halves.
        u64 from = state->preview.lines[line], to = from + whole.length;
        u32 low = 0, high = state->preview.findCount;
        while (low < high) {
            u32 middle = low + (high - low) / 2;
            if (state->preview.findMatches[middle] + found.length <= from) low = middle + 1;
            else high = middle;
        }
        for (u32 k = low; k < state->preview.findCount && state->preview.findMatches[k] < to; ++k) {
            for (u64 b = Max(state->preview.findMatches[k], from); b < Min(state->preview.findMatches[k] + found.length, to); ++b) look.matched[b - from] = 1;
        }
    }
    if (state->preview.lineStates && !state->options.noHighlight) {
        look.tokens = ArenaPushArrayNoZero(arena, whole.length + 1, u8);
        Prog_SyntaxLine(state->preview.syntax, whole, state->preview.lineStates[line], look.tokens);
    }
    if (kept) kept->wrapAt = ArenaPos(arena);
    Prog__WrapLook(arena, &look, whole, columns, room);
    if (kept) kept->look = look;
    return look;
}

// The inspector's text as it is laid out.
typedef struct Prog__TextLayout {
    UI_Block *view;
    const R_Font *font;
    String text;
    Arena *arena;            // what is worked out of the text is made in
    String found;            // what is typed in the filter's box
    String filter;           // that, unless it finds, which keeps every line
    u32 lineCount;           // the text's lines
    u32 shownCount;          // those the filter keeps
    u32 rowCount;            // the rows those are wrapped into
    f32 pitch, cell;         // a row's height, and a character's width
    b32 numbered;
    f32 left, gap;           // where the text starts, and the room between the numbers and it
    u32 columns;             // the characters a row holds, or 0 where lines are not wrapped
    u32 first, last;         // the rows in sight
    u32 across;              // the characters up to the view's right edge
    u64 selectFrom, selectTo;
    u32 hitRow, hitLine;     // the row and the line under the pointer, and the character there, `pointerCell` into the row
    f32 pointerCell;
    u64 hit;
} Prog__TextLayout;

// A big file's filter looks through the whole file in a job, whose lines show in place of the window once found; until then, the window's that it
// keeps. A filter changed or cleared puts the window back where it was.
function void Prog__TextFilterFile(Prog_State *state, Prog__TextLayout *layout)
{
    u32 version = state->preview.filter.version;
    if (state->preview.textFound && (!layout->filter.length || state->preview.textFind.version != version)) {
        Prog_ShowTextWindow(state);
        layout->view->scrollOffset.y = layout->view->scrollShown.y = state->preview.textSavedScroll;
    }
    if (layout->filter.length && state->preview.textFindAsked != version) Prog_RequestTextFind(state);
    if (layout->filter.length && !state->preview.textFound && state->preview.textFind.done && state->preview.textFind.version == version) {
        state->preview.textSaved = (Prog_FoundLines){ .text = state->preview.text, .lines = state->preview.lines, .states = state->preview.lineStates, .count = state->preview.lineCount };
        state->preview.textSavedScroll = layout->view->scrollOffset.y;
        ++state->inspector.textVersion;
        state->preview.text = state->preview.textFind.text;
        state->preview.lines = state->preview.textFind.lines;
        state->preview.lineStates = state->preview.textFind.states;
        state->preview.lineCount = state->preview.textFind.count;
        state->preview.numbers = state->preview.textFind.numbers;
        state->preview.kept = state->preview.rows = NULL;
        state->preview.anchor = state->preview.caret = 0;
        state->preview.textFound = true;
        layout->view->scrollOffset.y = layout->view->scrollShown.y = 0;
    }
}

// The lines the filter keeps, picked again when it changes; the rows are then worked out again too.
function void Prog__TextKeep(Prog_State *state, Prog__TextLayout *layout)
{
    // Only what it finds typed anew picks a match, not a big file's window moving on.
    if (state->preview.keptVersion != state->preview.filter.version && state->preview.finding && layout->found.length) state->preview.findPick = true;
    if (!state->preview.kept || state->preview.keptVersion != state->preview.filter.version) {
        state->preview.kept = ArenaPushArray(layout->arena, layout->lineCount + 1, u32);
        // The rows' starts, made once wrapping needs them, are refilled in place as the width changes, which a divider's drag or the inspector's
        // opening does every frame.
        state->preview.rows = NULL;
        u32 kept = 0;
        for (u32 i = 0; i < layout->lineCount; ++i) {
            if (!layout->filter.length || Prog_FilterMatch(StrFromTo(layout->text, state->preview.lines[i], (i64)state->preview.lines[i + 1]), layout->filter, NULL)) state->preview.kept[kept++] = i;
        }
        state->preview.keptCount = kept;
        state->preview.keptVersion = state->preview.filter.version;
        state->preview.rowColumns = 0;
        // ponytail: a big file finds only in the window it holds; finding across the whole of it would go through a job, as filtering does.
        state->preview.findCount = state->preview.finding ? Prog_FindMatches(layout->text, layout->found, NULL) : 0;
        state->preview.findMatches = state->preview.findCount ? ArenaPushArrayNoZero(layout->arena, state->preview.findCount, u64) : NULL;
        if (state->preview.findCount) Prog_FindMatches(layout->text, layout->found, state->preview.findMatches);
    }
}

// Goes to the match picked or stepped to. Typing more of what it finds stays on the match it was on, or goes on to the next.
function void Prog__TextPick(Prog_State *state, Prog__TextLayout *layout)
{
    if (state->preview.findPick) {
        state->preview.findPick = false;
        if (state->preview.findCount) {
            u64 at = Min(state->preview.anchor, state->preview.caret);
            u32 pick = 0;
            while (pick < state->preview.findCount && state->preview.findMatches[pick] < at) ++pick;
            state->preview.anchor = state->preview.findMatches[pick < state->preview.findCount ? pick : 0];
            state->preview.caret = state->preview.anchor + layout->found.length;
            state->preview.findJump = true;
        }
    }
    for (; state->preview.findSteps > 0; --state->preview.findSteps) Prog__InspectorFindStep(state, false);
    for (; state->preview.findSteps < 0; ++state->preview.findSteps) Prog__InspectorFindStep(state, true);
}

// How wide the numbers are and how many characters fit beside them, and the rows the lines kept are wrapped into.
function void Prog__TextMeasure(Prog_State *state, Prog__TextLayout *layout, f32 margin, const Prog_Metrics *m)
{
    f32 s = m->scale;
    layout->shownCount = state->preview.keptCount;
    // The numbers sit in a gutter that grows for long files; the text starts closer to the edge without them.
    u32 digits = 1;
    u64 total = !state->preview.windowed ? layout->lineCount : state->preview.textIndex.done ? state->preview.textIndex.lines : state->preview.firstLine + layout->lineCount;
    for (u64 n = total; n >= 10; n /= 10) ++digits;
    f32 digitWidth = R_TextWidth(m->detail, S("0")), numbers = (f32)digits * digitWidth;
    // A hex dump has its offsets for numbers and an archive's listing its sizes, and their lines are not wrapped.
    layout->numbered = !state->inspector.hideNumbers && !state->preview.hex && !state->preview.archive;
    layout->gap = floorf(10.4f * s + 0.5f);
    layout->left = !layout->numbered ? floorf(9.6f * s + 0.5f) : MaxF32(floorf(52.0f * s + 0.5f), floorf(26.4f * s + 0.5f) + numbers + layout->gap);
    f32 room = MaxF32(layout->cell, layout->view->rect.x1 - layout->view->rect.x0 - layout->left - margin);
    b32 wrap = state->preview.document ? !state->inspector.documentUnwrapped : state->inspector.wrap;
    layout->columns = wrap && !state->preview.hex && !state->preview.archive ? Max((u32)(room / layout->cell), 1u) : 0;
    // Each line's first row, worked out again when the width in characters changes.
    if (layout->columns && (state->preview.rowColumns != layout->columns || !state->preview.rows)) {
        if (!state->preview.rows) state->preview.rows = ArenaPushArray(layout->arena, layout->lineCount + 1, u32);
        u32 rows = 0;
        for (u32 i = 0; i < layout->shownCount; ++i) {
            u32 line = state->preview.kept[i];
            state->preview.rows[i] = rows;
            rows += Prog__WrapLine(StrFromTo(layout->text, state->preview.lines[line], (i64)state->preview.lines[line + 1]), layout->columns, NULL, 0);
        }
        state->preview.rows[layout->shownCount] = rows;
        state->preview.rowColumns = layout->columns;
    }
    layout->rowCount = layout->columns ? state->preview.rows[layout->shownCount] : layout->shownCount;
}

// A match gone to is brought into sight, in the middle when it was out of it; finding keeps every line, so the shown ones are the lines.
function void Prog__TextShowMatch(Prog_State *state, Prog__TextLayout *layout)
{
    state->preview.findJump = false;
    u64 at = state->preview.anchor;
    u32 low = 0, high = layout->lineCount - 1;
    while (low < high) {
        u32 mid = (low + high + 1) / 2;
        if (state->preview.lines[mid] <= at) low = mid;
        else high = mid - 1;
    }
    u32 row = low;
    if (layout->columns) {
        // As many row starts as the line wraps into, however long it is.
        u32 room = Max(state->preview.rows[low + 1] - state->preview.rows[low], 1u);
        u32 *starts = ArenaPushArrayNoZero(&state->frameArena, room, u32);
        String whole = StrFromTo(layout->text, state->preview.lines[low], (i64)state->preview.lines[low + 1]);
        u32 rows = Min(Prog__WrapLine(whole, layout->columns, starts, room), room), r = 0;
        while (r + 1 < rows && starts[r + 1] <= at - state->preview.lines[low]) ++r;
        row = state->preview.rows[low] + r;
    }
    f32 y = (f32)row * layout->pitch, tall = layout->view->rect.y1 - layout->view->rect.y0;
    if (y < layout->view->scrollOffset.y || y + layout->pitch > layout->view->scrollOffset.y + tall) layout->view->scrollOffset.y = MaxF32(0, y - floorf((tall - layout->pitch) * 0.5f));
}

// A big file's window: a new one keeps the line that was at the top there, and the line at the top now is noted for the next.
function void Prog__TextKeepTop(Prog_State *state, Prog__TextLayout *layout)
{
    if (state->preview.textKeepTop) {
        u64 at = state->preview.textTopLine >= state->preview.firstLine ? state->preview.textTopLine - state->preview.firstLine : 0;
        u32 shown = (u32)Min(at, (u64)layout->shownCount - 1);
        f32 y = (f32)(layout->columns ? state->preview.rows[shown] : shown) * layout->pitch + state->preview.textTopPart, moved = y - layout->view->scrollOffset.y;
        layout->view->scrollOffset.y = MaxF32(0, y);
        layout->view->scrollShown.y = MaxF32(0, layout->view->scrollShown.y + moved);
        state->preview.textKeepTop = false;
    }
    u32 top = Min(Prog__TextRowLine(state, (u32)MaxF32(0, floorf(layout->view->scrollOffset.y / layout->pitch)), layout->columns, layout->shownCount), layout->shownCount - 1);
    state->preview.textTopLine = state->preview.firstLine + state->preview.kept[top];
    state->preview.textTopPart = layout->view->scrollOffset.y - (f32)(layout->columns ? state->preview.rows[top] : top) * layout->pitch;
}

// A big file's window moves on as the view nears either of its ends: ahead from a line it holds, back to a step of the count, once the whole
// file has been counted.
function void Prog__TextMoveOn(Prog_State *state, Prog__TextLayout *layout)
{
    u32 reach = 2000, top = Min(Prog__TextRowLine(state, layout->first, layout->columns, layout->shownCount), layout->lineCount - 1), bottom = Prog__TextRowLine(state, layout->last, layout->columns, layout->shownCount);
    if (bottom + reach >= layout->lineCount && state->preview.offset + layout->text.length < state->preview.size && top > 0) {
        u32 from = top > reach ? top - reach : top;
        Prog_RequestTextWindow(state, state->preview.offset + state->preview.lines[from], state->preview.firstLine + from, state->preview.lineStates ? state->preview.lineStates[from] : 0, false);
    } else if (top < reach && state->preview.offset > 0 && state->preview.textIndex.done && state->preview.textIndex.count) {
        u64 at = state->preview.offset + state->preview.lines[top], back = at > Prog_TextWindow / 2 ? at - Prog_TextWindow / 2 : 0;
        u64 step = Min(back / Prog_TextStep, state->preview.textIndex.count - 1);
        while (step > 0 && state->preview.textIndex.offsets[step] >= state->preview.offset) --step;
        if (state->preview.textIndex.offsets[step] < state->preview.offset) {
            Prog_RequestTextWindow(state, state->preview.textIndex.offsets[step], state->preview.textIndex.numbers[step], state->preview.textIndex.states[step], false);
        }
    }
}

// Row `row` of the text, which is row `r` of its line `line`, `whole`, as `look` says it is drawn.
function void Prog__TextRow(Prog_State *state, Prog__TextLayout *layout, u32 row, u32 r, u32 line, String whole, const Prog_LineLook *look, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u64 end = r + 1 < look->rows ? look->starts[r + 1] : whole.length;
    u64 lineStart = state->preview.lines[line], rowFrom = lineStart + look->starts[r], rowTo = lineStart + end;
    if (row == layout->hitRow) {
        // Below the last row, its end.
        layout->hit = layout->pointerCell >= 1e9f ? rowTo : rowFrom + Prog__OffsetAtCell(StrFromTo(whole, look->starts[r], (i64)end), layout->pointerCell);
        layout->hitLine = line;
    }
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(layout->pitch));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *rowBlock = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(rowBlock) {
        // What of the row is selected, behind its text, and a cell more for the line break when the selection goes on past it.
        if (layout->selectFrom < layout->selectTo && layout->selectTo > rowFrom && layout->selectFrom <= rowTo) {
            u64 a = Max(layout->selectFrom, rowFrom), b = Min(layout->selectTo, rowTo);
            f32 x0 = (f32)Prog__TextCellsWithin(StrFromTo(whole, look->starts[r], (i64)(a - lineStart)), layout->across) * layout->cell;
            f32 x1 = (f32)Prog__TextCellsWithin(StrFromTo(whole, look->starts[r], (i64)(b - lineStart)), layout->across) * layout->cell + (layout->selectTo > rowTo && r + 1 == look->rows ? layout->cell : 0);
            if (x1 > x0) {
                UI_SetNextFloatingOffset((UI_Vec2){ layout->left + x0, 0 });
                UI_SetNextPrefWidth(UI_Pixels(x1 - x0));
                UI_SetNextPrefHeight(UI_Pixels(layout->pitch));
                UI_SetNextColors((UI_Colors){ .background = Prog_TextSelection() });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
        // The number shows on a line's first row, right-aligned against the gap before the text.
        if (layout->numbered && r == 0) {
            UI_SetNextFont(m->detail);
            u64 number = state->preview.numbers ? state->preview.numbers[line] : state->preview.firstLine + line;
            Prog_Label(StrFormat(&state->frameArena, "%llu", (unsigned long long)(number + 1)), UI_Pixels(layout->left - layout->gap), layout->pitch, 0, theme->textDim, 1);
            Prog_Spacer(UI_Pixels(layout->gap), UI_Pixels(layout->pitch));
        } else {
            Prog_Spacer(UI_Pixels(layout->left), UI_Pixels(layout->pitch));
        }
        Prog__InspectorRow(state, StrFromTo(whole, look->starts[r], (i64)end), look->matched ? look->matched + look->starts[r] : NULL, look->tokens ? look->tokens + look->starts[r] : NULL,
                           layout->font, layout->cell, layout->across, layout->pitch, state->inspector.whitespace, m);
    }
}

// The rows in sight, with spacers for the rest.
function void Prog__TextRows(Prog_State *state, Prog__TextLayout *layout, const Prog_Metrics *m)
{
    UI_Parent(layout->view) {
        Prog_Spacer(UI_Flex(), UI_Pixels((f32)layout->first * layout->pitch));
        // The shown line holding the first row in sight.
        u32 shown = Prog__TextRowLine(state, layout->first, layout->columns, layout->shownCount);
        for (u32 row = layout->first; row < layout->last && shown < layout->shownCount; ++shown) {
            u32 line = state->preview.kept[shown];
            String whole = StrFromTo(layout->text, state->preview.lines[line], (i64)state->preview.lines[line + 1]);
            if (whole.length && whole.value[whole.length - 1] == '\n') --whole.length;
            if (whole.length && whole.value[whole.length - 1] == '\r') --whole.length;
            u32 room = layout->columns ? Max(state->preview.rows[shown + 1] - state->preview.rows[shown], 1u) : 1;
            Prog_LineLook look = Prog__LookAtLine(state, whole, line, layout->filter, state->preview.finding ? layout->found : (String){0}, layout->columns, room);
            u32 lineRow = layout->columns ? state->preview.rows[shown] : shown;
            for (u32 r = row - lineRow; r < look.rows && row < layout->last; ++r, ++row) Prog__TextRow(state, layout, row, r, line, whole, &look, m);
        }
        Prog_Spacer(UI_Flex(), UI_Pixels((f32)(layout->rowCount - layout->last) * layout->pitch));
    }
}

// A press on the text and a drag from it select what they reach.
function void Prog__TextSelect(Prog_State *state, Prog__TextLayout *layout, UI_Interaction press, b32 dragging)
{
    if (layout->hit != UINT64_MAX && press.pressed) {
        state->preview.anchor = state->preview.caret = layout->hit;
        state->preview.clicks = press.pressCount;
        state->preview.textFocus = true;
        if (press.pressCount == 2) {
            while (state->preview.anchor > 0 && Prog__WordByte((u8)layout->text.value[state->preview.anchor - 1])) --state->preview.anchor;
            while (state->preview.caret < layout->text.length && Prog__WordByte((u8)layout->text.value[state->preview.caret])) ++state->preview.caret;
        } else if (press.pressCount >= 3) {
            state->preview.anchor = state->preview.lines[layout->hitLine];
            state->preview.caret = state->preview.lines[layout->hitLine + 1];
        }
    } else if (layout->hit != UINT64_MAX && dragging && state->preview.clicks < 2) {
        state->preview.caret = layout->hit;
        // Holding the pointer past the top or bottom edge scrolls, faster the further out it is, as the lists' boxes do.
        f32 over = UI->mouse.y < layout->view->rect.y0 ? UI->mouse.y - layout->view->rect.y0 : UI->mouse.y > layout->view->rect.y1 ? UI->mouse.y - layout->view->rect.y1 : 0;
        if (over != 0) {
            layout->view->scrollOffset.y = MaxF32(0, layout->view->scrollOffset.y + over * 0.25f);
            UI_KeepAnimating();
        }
    }
}

// The inspector's text: its lines in the monospace font, numbered in a gutter unless hidden, wrapped to the width when asked.
// Only the rows in sight get blocks, with spacers for the rest.
function void Prog__InspectorText(Prog_State *state, const Prog_Metrics *m)
{
    Prog__TextLayout made = {0}, *layout = &made;
    layout->font = state->monoFont ? state->monoFont : m->font;
    f32 s = m->scale, size = (f32)(state->inspector.fontSize ? state->inspector.fontSize : Prog_InspectorFontSize);
    layout->pitch = floorf((size + 6.8f) * s + 0.5f), layout->cell = R_TextWidth(layout->font, S("M"));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    // The text stops short of the right edge, leaving the scroll bar room.
    f32 margin = floorf(32.8f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf(13.6f * s + 0.5f), margin, floorf(4.0f * s + 0.5f) });
    // Its text is selected by dragging over it, a word by a double click and a line by a third.
    layout->view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorText")), UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(layout->view);
    b32 dragging = UI->activeKey == layout->view->key;
    state->preview.textRect = layout->view->rect;
    if (UI->hotKey == layout->view->key || dragging) state->cursor = PlatformCursor_Text;
    if (state->preview.resetScroll) {
        layout->view->scrollOffset = layout->view->scrollShown = (UI_Vec2){0};
        state->preview.resetScroll = false;
    }
    if (!UI->animate) layout->view->scrollShown = layout->view->scrollOffset;
    UI_LimitScrollEase(layout->view);
    if (layout->view->rect.y1 <= layout->view->rect.y0) UI_KeepAnimating();
    layout->found = Prog_EditText(&state->preview.filter);
    // Finding keeps every line, with what it finds lit.
    layout->filter = state->preview.finding ? (String){0} : layout->found;
    if (state->preview.windowed) Prog__TextFilterFile(state, layout);
    layout->text = state->preview.text;
    // What is worked out of a big file's window goes with it.
    layout->arena = state->preview.windowed ? &state->preview.textWindowArena : &state->preview.arena;
    layout->selectFrom = Min(state->preview.anchor, state->preview.caret);
    layout->selectTo = Max(state->preview.anchor, state->preview.caret);
    layout->lineCount = state->preview.lineCount;
    Prog__TextKeep(state, layout);
    Prog__TextPick(state, layout);
    Prog__TextMeasure(state, layout, margin, m);
    if (state->preview.findJump && state->preview.finding && layout->lineCount && layout->shownCount == layout->lineCount) Prog__TextShowMatch(state, layout);
    if (state->preview.windowed && !state->preview.textFound && layout->shownCount) Prog__TextKeepTop(state, layout);
    f32 from = MinF32(layout->view->scrollOffset.y, layout->view->scrollShown.y);
    f32 to = MaxF32(layout->view->scrollOffset.y, layout->view->scrollShown.y) + (layout->view->rect.y1 - layout->view->rect.y0);
    layout->first = Min((u32)MaxF32(0, floorf(from / layout->pitch)), layout->rowCount);
    layout->last = Min((u32)MaxF32(0, ceilf(to / layout->pitch)) + 1, layout->rowCount);
    // The row and cell under the pointer, among the rows in sight; above them it is the first one's start, and below the last one's end.
    f32 pointerRow = floorf((UI->mouse.y - layout->view->rect.y0 - floorf(13.6f * s + 0.5f) + layout->view->scrollShown.y) / layout->pitch);
    layout->pointerCell = (UI->mouse.x - layout->view->rect.x0 - layout->left) / layout->cell;
    if (pointerRow < (f32)layout->first) layout->pointerCell = -1;
    if (pointerRow >= (f32)layout->last) layout->pointerCell = 1e9f;
    layout->hitRow = layout->last > layout->first ? (u32)MinF32(MaxF32(pointerRow, (f32)layout->first), (f32)(layout->last - 1)) : UINT32_MAX;
    layout->hit = UINT64_MAX;
    if (state->preview.windowed && !layout->filter.length && layout->lineCount) Prog__TextMoveOn(state, layout);
    // How many cells there are up to the view's right edge, and one more for the one it cuts.
    layout->across = (u32)(MaxF32(0, layout->view->rect.x1 - layout->view->rect.x0 - layout->left) / layout->cell) + 2;
    Prog__TextRows(state, layout, m);
    Prog__TextSelect(state, layout, press, dragging);
    if (state->preview.windowed && !state->preview.textFound) {
        u32 top = layout->shownCount ? state->preview.kept[Min(Prog__TextRowLine(state, layout->first, layout->columns, layout->shownCount), layout->shownCount - 1)] : 0;
        Prog__TextScrollBar(state, layout->view, layout->pitch, top, layout->columns, layout->shownCount, m);
    } else {
        Prog_ScrollBar(layout->view, layout->pitch, S("InspectorText"), 1, m);
    }
}

// Selects all of the inspector's text, after a press on it; false where the keyboard is not in its text.
function b32 Prog_SelectAllText(Prog_State *state)
{
    if (!state->preview.textFocus || !state->preview.shown || state->preview.hex || !state->preview.text.length) return false;
    state->preview.anchor = 0;
    state->preview.caret = state->preview.text.length;
    return true;
}

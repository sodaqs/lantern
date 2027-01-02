// A file as hex, read a page at a time.

// A hex row: the offset in `places` hex digits and two spaces, three characters a byte with one more space after the eighth, then the
// bytes as characters, printable ones as they are and others as dots.
function u64 Prog_HexByteColumn(u32 places, u64 i)
{
    return places + 2 + i * 3 + (i >= 8 ? 1 : 0);
}

function u64 Prog_HexCharColumn(u32 places, u32 perLine, u64 i)
{
    return places + 2 + (u64)perLine * 3 + Max(perLine / 8, 1u) + i;
}

// As few hex digits as the last offset of a file of `size` needs, but at least four.
function u32 Prog_HexPlaces(u64 size)
{
    u32 places = 4;
    while (places < 16 && (size ? size - 1 : 0) >> (4 * places)) ++places;
    return places;
}

// The most bytes a row holds, 16, 8 or 4, that fit in `cells` characters.
function u32 Prog_HexPerLine(u32 places, f32 cells)
{
    for (u32 perLine = 16; perLine > 4; perLine /= 2) {
        if ((f32)Prog_HexCharColumn(places, perLine, perLine) <= cells) return perLine;
    }
    return 4;
}

// The byte of a row at character `column`, by the hex column or the character it is in, else the nearest.
function u32 Prog_HexByteAt(u32 places, u32 perLine, f32 column)
{
    f32 chars = (f32)Prog_HexCharColumn(places, perLine, 0);
    if (column >= chars - 1) return (u32)MinF32(MaxF32(floorf(column - chars), 0), (f32)(perLine - 1));
    u32 result = 0;
    for (u32 i = 0; i < perLine; ++i) if ((f32)Prog_HexByteColumn(places, i) <= column + 0.5f) result = i;
    return result;
}

// The bytes a hex view's find looks for: those of `query` written as hex, two digits each with or without spaces between them, else its own.
function String Prog_HexQuery(Arena *arena, String query)
{
    u8 *bytes = ArenaPushArrayNoZero(arena, Max(query.length, (u64)1), u8);
    u64 count = 0, digits = 0;
    u32 high = 0;
    b32 hex = query.length != 0;
    for (u64 i = 0; i < query.length && hex; ++i) {
        u8 c = (u8)query.value[i];
        u32 value = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 16;
        if (c == ' ' && digits % 2 == 0) continue;
        if (value == 16) hex = false;
        else if (digits++ % 2 == 0) high = value;
        else bytes[count++] = (u8)(high << 4 | value);
    }
    if (hex && count && digits % 2 == 0) return StrMake((const char *)bytes, count);
    return query;
}

// The row of the `count` bytes at `bytes`, which start `offset` bytes into the file.
function String Prog_HexRowText(Arena *arena, const u8 *bytes, u64 count, u64 offset, u32 perLine, u32 places)
{
    local_persist const char digits[] = "0123456789ABCDEF";
    u64 length = Prog_HexCharColumn(places, perLine, count);
    char *text = ArenaPushArrayNoZero(arena, Max(length, (u64)1), char);
    for (u64 i = 0; i < length; ++i) text[i] = ' ';
    for (u32 i = 0; i < places; ++i) text[i] = digits[(offset >> (4 * (places - 1 - i))) & 15];
    for (u64 i = 0; i < count; ++i) {
        u64 column = Prog_HexByteColumn(places, i);
        text[column] = digits[bytes[i] >> 4];
        text[column + 1] = digits[bytes[i] & 15];
        text[Prog_HexCharColumn(places, perLine, i)] = bytes[i] >= 0x20 && bytes[i] < 0x7F ? (char)bytes[i] : '.';
    }
    return StrMake(text, length);
}

// Takes in page `page` of the hex view's file: into a free slot, else the one whose page is farthest from it, whose page goes.
function void Prog__KeepHexPage(Prog_State *state, u64 page, String bytes)
{
    if (page >= state->preview.hexPageCount || state->preview.hexPages[page]) return;
    if (!state->preview.hexSlots) {
        state->preview.hexSlots = ArenaPushArray(&state->preview.arena, Prog_HexSlots, u8 *);
        state->preview.hexSlotPage = ArenaPushArrayNoZero(&state->preview.arena, Prog_HexSlots, u64);
        for (u32 i = 0; i < Prog_HexSlots; ++i) state->preview.hexSlotPage[i] = UINT64_MAX;
    }
    u32 slot = 0;
    u64 farthest = 0;
    for (u32 i = 0; i < Prog_HexSlots; ++i) {
        u64 at = state->preview.hexSlotPage[i];
        if (at == UINT64_MAX) {
            slot = i;
            break;
        }
        u64 distance = at > page ? at - page : page - at;
        if (distance > farthest) farthest = distance, slot = i;
    }
    if (state->preview.hexSlotPage[slot] != UINT64_MAX) state->preview.hexPages[state->preview.hexSlotPage[slot]] = NULL;
    if (!state->preview.hexSlots[slot]) state->preview.hexSlots[slot] = ArenaPushArrayNoZero(&state->preview.arena, Prog_HexPageBytes, u8);
    MemCopy(state->preview.hexSlots[slot], bytes.value, Min(bytes.length, (u64)Prog_HexPageBytes));
    state->preview.hexSlotPage[slot] = page;
    state->preview.hexPages[page] = state->preview.hexSlots[slot];
}

// A page of a file's bytes, or a find in them.
typedef struct Prog__HexInput {
    String path;
    String copy;    // where `path`, a server's file, is on disk
    u64 offset;     // where the page starts, or the find
    u64 size;       // a find: the file's
    String typed;   // what is looked for, as it was typed
    String bytes;   // and as the bytes it stands for
} Prog__HexInput;

function void Prog__HexPageRun(P_Job *job)
{
    const Prog__HexInput *input = job->input;
    String *bytes = job->result = ArenaPushStruct(&job->arena, String), copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken);
    if (!P_ReadFileAt(&job->arena, copy.length ? copy : input->path, input->offset, Prog_HexPageBytes, bytes)) *bytes = (String){0};
}

// A hex view's find: the first place from `offset` to the end, and from the start back to it, that holds the bytes, read a page and
// as much more as they are long at a time, so that one across two pages is found.
function void Prog__HexFindRun(P_Job *job)
{
    const Prog__HexInput *input = job->input;
    u64 *found = job->result = ArenaPushStruct(&job->arena, u64);
    *found = UINT64_MAX;
    String copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken), path = copy.length ? copy : input->path, pattern = input->bytes;
    Scratch scratch = GetScratchEx(&job->arena);
    for (u32 pass = 0; pattern.length && pass < 2 && *found == UINT64_MAX && !P_IsCancelled(&job->cancelToken); ++pass) {
        u64 at = pass ? 0 : input->offset, end = pass ? Min(input->offset + pattern.length - 1, input->size) : input->size;
        while (at + pattern.length <= end && *found == UINT64_MAX && !P_IsCancelled(&job->cancelToken)) {
            ArenaMark mark = ArenaGetMark(scratch.arena);
            String chunk = {0};
            if (!P_ReadFileAt(scratch.arena, path, at, Prog_HexPageBytes + pattern.length - 1, &chunk) || chunk.length < pattern.length) break;
            Index hit = StrIndexStr(chunk, pattern, SSF_None);
            if (hit.exists && at + hit.value + pattern.length <= end) *found = at + hit.value;
            ArenaRestore(mark);
            at += Prog_HexPageBytes;
        }
    }
    ReleaseScratch(scratch);
}

function b32 Prog__HexPageDone(Prog_State *state, P_Job *job)
{
    const Prog__HexInput *input = job->input;
    if (state->preview.hexPageJob == job) state->preview.hexPageJob = NULL;
    const String *bytes = job->result;
    u64 page = input->offset / Prog_HexPageBytes;
    if (bytes && state->preview.hex && StrIsEqual(input->path, state->preview.path)) Prog__KeepHexPage(state, page, *bytes);
    return true;
}

// What it found is selected and gone to; nothing found says so. One a tab switch stopped says nothing, as a stopped look finds nothing.
function b32 Prog__HexFindDone(Prog_State *state, P_Job *job)
{
    const Prog__HexInput *input = job->input;
    b32 latest = state->preview.hexFindJob == job;
    if (latest) state->preview.hexFindJob = NULL;
    const u64 *found = job->result;
    if (!latest || !found || !state->preview.hex || !StrIsEqual(input->path, state->preview.path)) return false;
    if (*found != UINT64_MAX) {
        state->preview.anchor = *found;
        state->preview.caret = *found + input->bytes.length;
        state->preview.hexJumpTo = *found;
        state->preview.textFocus = true;
    } else {
        Prog_Notify(state, Prog_NoticeKind_Info, S("hex.notfound"), Tr("Not found"), StrFormat(&state->frameArena, TrF("Nothing in it matches \"%S\"."), input->typed));
    }
    return true;
}

global const Prog_JobType Prog_HexPageJob = { .name = "HexPage", .queue = Prog_Queue_Quick, .run = Prog__HexPageRun, .done = Prog__HexPageDone };
global const Prog_JobType Prog_HexFindJob = { .name = "HexFind", .queue = Prog_Queue_Quick, .run = Prog__HexFindRun, .done = Prog__HexFindDone };

// Finds what the hex view's find box holds, as hex bytes or as text, from the byte after the selection's start, round to it again.
function void Prog_FindHex(Prog_State *state)
{
    String query = Prog_EditText(&state->preview.filter);
    if (!state->preview.hex || !query.length || state->preview.hexFindJob) return;
    P_Job *job = Prog_JobCreate(state, &Prog_HexFindJob, Prog_PanelId(state));
    Prog__HexInput *input = job->input = ArenaPushStruct(&job->arena, Prog__HexInput);
    input->path = StrCopy(&job->arena, state->preview.path);
    input->copy = StrCopy(&job->arena, state->preview.copy);
    input->typed = StrCopy(&job->arena, query);
    input->bytes = StrCopy(&job->arena, Prog_HexQuery(&job->arena, query));
    input->size = state->preview.hexSize;
    input->offset = state->preview.anchor < state->preview.caret ? Min(state->preview.anchor + 1, state->preview.hexSize) : 0;
    state->preview.hexFindJob = job;
    P_JobSubmit(job);
}

function void Prog__RequestHexPage(Prog_State *state, u64 offset)
{
    P_Job *job = Prog_JobCreate(state, &Prog_HexPageJob, Prog_PanelId(state));
    Prog__HexInput *input = job->input = ArenaPushStruct(&job->arena, Prog__HexInput);
    input->path = StrCopy(&job->arena, state->preview.path);
    input->copy = StrCopy(&job->arena, state->preview.copy);
    input->offset = offset;
    state->preview.hexPageJob = job;
    P_JobSubmit(job);
}

// How a byte of the hex view looks: its kind, zero, a printable character or neither, and how bright its value makes it, in four steps.
function u32 Prog__HexLook(u8 byte)
{
    return byte == 0 ? 0 : (byte >= 0x20 && byte < 0x7F ? 8u : 16u) + 1u + (byte >> 6);
}

function R_Color Prog__HexInk(const Prog_Theme *theme, u32 look)
{
    R_Color color = look == 0 ? theme->textDim : look < 16 ? theme->text : theme->textMatch;
    color.a *= look == 0 ? 0.5f : 0.55f + 0.15f * (f32)((look & 7) - 1);
    return color;
}

// A scroll bar for more than the view's block holds, as a big file's: the thumb `share` of the way down its track and `visible` of it long;
// true once it is let go after a drag, with where it was left in `target`, as a share of the way.
function b32 Prog__WholeScrollBar(UI_Block *view, f32 share, f32 visible, String name, f32 *target, const Prog_Metrics *m)
{
    f32 s = m->scale, viewHeight = view->rect.y1 - view->rect.y0;
    if (viewHeight <= 0 || visible >= 1) return false;
    f32 margin = Prog_ScrollMargin(s), track = MaxF32(0, viewHeight - margin * 2);
    f32 thumb = MinF32(track, MaxF32(floorf(track * visible), floorf(24.0f * s + 0.5f)));
    // Where the thumb was taken, and where it is dragged to while it is, of the bar dragged.
    local_persist f32 grab, held = -1;
    local_persist UI_Key heldKey;
    UI_Key key = UI_KeyFromStr(0, StrFormat(UI->frameArena, "%S/ScrollThumb", name));
    b32 holding = held >= 0 && heldKey == key;
    f32 place = floorf((track - thumb) * MinF32(MaxF32(holding ? held : share, 0), 1));
    f32 x = view->rect.x1 - UI->parent->rect.x0, y = view->rect.y0 - UI->parent->rect.y0;
    // By the view's own scroll, as a big file's moves the thumb by less than a pixel.
    f32 shown = UI_ScrollBarShown(key, view->scrollShown.y, 1, holding || Prog_ScrollBarNear(key, view, s));
    UI_Block *bar = Prog_ScrollThumb(key, x, y + margin + place, thumb, shown, s);
    UI_Interaction drag = UI_InteractionFromBlock(bar);
    if (drag.pressed) grab = UI->mouse.y - (view->rect.y0 + margin + place);
    if (drag.active && track > thumb) {
        held = MinF32(MaxF32((UI->mouse.y - grab - view->rect.y0 - margin) / (track - thumb), 0), 1);
        heldKey = key;
    }
    if (drag.released && holding) {
        *target = held;
        held = -1;
        return true;
    }
    return false;
}

// The inspector's hex view: the file's bytes in rows, as many to a row as fit, each colored by its kind and brighter the higher its value,
// zeros at half strength, from pages read as they come into sight. It holds up to Prog_HexRows rows from hexBase at a time, moved along as
// the view nears either end, with a scroll bar for the whole file. Dragging over either column selects bytes, which Copy takes as hex, and
// the peek bar under the rows reads those from the selection's start as numbers.
function void Prog__InspectorHex(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const R_Font *font = state->monoFont ? state->monoFont : m->font;
    f32 s = m->scale, size = (f32)(state->inspector.fontSize ? state->inspector.fontSize : Prog_InspectorFontSize);
    f32 pitch = floorf((size + 6.8f) * s + 0.5f), cell = R_TextWidth(font, S("M"));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    f32 margin = floorf(32.8f * s + 0.5f), left = floorf(9.6f * s + 0.5f), above = floorf(13.6f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ 0, above, margin, floorf(4.0f * s + 0.5f) });
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorText")), UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(view);
    b32 dragging = UI->activeKey == view->key;
    if (UI->hotKey == view->key || dragging) state->cursor = PlatformCursor_Text;
    if (state->preview.resetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->preview.hexBase = 0;
        state->preview.resetScroll = false;
    }
    if (!UI->animate) view->scrollShown = view->scrollOffset;
    UI_LimitScrollEase(view);
    // A view new this frame has no size yet, so its rows in sight come in the next.
    if (view->rect.y1 <= view->rect.y0) UI_KeepAnimating();
    u64 total = state->preview.hexSize;
    u32 places = Prog_HexPlaces(total);
    u32 perLine = Prog_HexPerLine(places, (view->rect.x1 - view->rect.x0 - left - margin) / cell);
    u64 totalRows = (total + perLine - 1) / perLine, span = Prog_HexRows, lastBase = totalRows > span ? totalRows - span : 0;
    u64 baseRow = Min(state->preview.hexBase / perLine, lastBase);
    f32 height = MaxF32(0, view->rect.y1 - view->rect.y0);
    u64 seen = (u64)(height / pitch) + 1;
    // A find's match, or a place the scroll bar was let go at, comes to the view's middle.
    if (state->preview.hexJumpTo != UINT64_MAX) {
        u64 row = Min(state->preview.hexJumpTo / perLine, totalRows), top = row > seen / 2 ? row - seen / 2 : 0;
        baseRow = Min(top > span / 2 ? top - span / 2 : 0, lastBase);
        view->scrollOffset.y = view->scrollShown.y = (f32)(top - baseRow) * pitch;
        state->preview.hexJumpTo = UINT64_MAX;
    }
    // Near either end of the rows it holds, the window moves to have the top row in its middle, and the scroll back by as many rows.
    u64 topRow = baseRow + (u64)MaxF32(0, floorf(view->scrollShown.y / pitch)), reach = span / 8, windowRows = Min(totalRows - baseRow, span);
    if ((baseRow > 0 && topRow < baseRow + reach) || (baseRow < lastBase && topRow + seen + reach > baseRow + windowRows)) {
        u64 rebased = Min(topRow > span / 2 ? topRow - span / 2 : 0, lastBase);
        f32 shift = (f32)((i64)baseRow - (i64)rebased) * pitch;
        view->scrollOffset.y = MaxF32(0, view->scrollOffset.y + shift);
        view->scrollShown.y = MaxF32(0, view->scrollShown.y + shift);
        baseRow = rebased;
        windowRows = Min(totalRows - baseRow, span);
    }
    state->preview.hexBase = baseRow * perLine;
    f32 from = MinF32(view->scrollOffset.y, view->scrollShown.y), to = MaxF32(view->scrollOffset.y, view->scrollShown.y) + height;
    u64 first = Min((u64)MaxF32(0, floorf(from / pitch)), windowRows), last = Min((u64)MaxF32(0, ceilf(to / pitch)) + 1, windowRows);
    // The byte under the pointer, of the rows in sight, and the one it was pressed on: a press selects that, and a drag from there the bytes
    // up to the one it is over.
    u64 hit = UINT64_MAX, pressedOn = UINT64_MAX;
    for (u32 which = 0; which < 2 && last > first && total; ++which) {
        UI_Vec2 at = which ? UI->pressOrigin : UI->mouse;
        f32 pointerRow = floorf((at.y - view->rect.y0 - above + view->scrollShown.y) / pitch);
        u64 pointed = baseRow + (u64)MinF32(MaxF32(pointerRow, (f32)first), (f32)(last - 1));
        u64 byte = Min(pointed * perLine + Prog_HexByteAt(places, perLine, (at.x - view->rect.x0 - left) / cell), total - 1);
        if (which) pressedOn = byte;
        else hit = byte;
    }
    if (pressedOn != UINT64_MAX && press.pressed) {
        state->preview.hexPress = hit = pressedOn;
        state->preview.anchor = hit;
        state->preview.caret = hit + 1;
        state->preview.textFocus = true;
    } else if (hit != UINT64_MAX && dragging) {
        state->preview.anchor = Min(state->preview.hexPress, hit);
        state->preview.caret = Max(state->preview.hexPress, hit) + 1;
        f32 over = UI->mouse.y < view->rect.y0 ? UI->mouse.y - view->rect.y0 : UI->mouse.y > view->rect.y1 ? UI->mouse.y - view->rect.y1 : 0;
        if (over != 0) {
            view->scrollOffset.y = MaxF32(0, view->scrollOffset.y + over * 0.25f);
            UI_KeepAnimating();
        }
    }
    u64 selectFrom = Min(state->preview.anchor, state->preview.caret), selectTo = Min(Max(state->preview.anchor, state->preview.caret), total);
    Arena *frame = &state->frameArena;
    UI_Parent(view) {
        Prog_Spacer(UI_Flex(), UI_Pixels((f32)first * pitch));
        for (u64 row = first; row < last; ++row) {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(pitch));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_Block *rowBlock = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(rowBlock) {
                Prog_Spacer(UI_Pixels(left), UI_Pixels(pitch));
                u64 offset = (baseRow + row) * perLine, count = Min((u64)perLine, total - offset);
                const u8 *page = state->preview.hexPages[offset / Prog_HexPageBytes];
                // A page not read yet is asked for, one at a time, and its rows stay empty until it comes.
                if (!page) {
                    if (!state->preview.hexPageJob) Prog__RequestHexPage(state, offset / Prog_HexPageBytes * Prog_HexPageBytes);
                    continue;
                }
                const u8 *bytes = page + offset % Prog_HexPageBytes;
                // The selected bytes of the row, behind their hex and their characters.
                u64 a = Max(selectFrom, offset), b = Min(selectTo, offset + count);
                if (a < b) {
                    u64 spans[2][2] = { { Prog_HexByteColumn(places, a - offset), Prog_HexByteColumn(places, b - 1 - offset) + 2 },
                                        { Prog_HexCharColumn(places, perLine, a - offset), Prog_HexCharColumn(places, perLine, b - offset) } };
                    for (u32 part = 0; part < 2; ++part) {
                        UI_SetNextFloatingOffset((UI_Vec2){ left + (f32)spans[part][0] * cell, 0 });
                        UI_SetNextPrefWidth(UI_Pixels((f32)(spans[part][1] - spans[part][0]) * cell));
                        UI_SetNextPrefHeight(UI_Pixels(pitch));
                        UI_SetNextColors((UI_Colors){ .background = Prog_TextSelection() });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
                String text = Prog_HexRowText(frame, bytes, count, offset, perLine, places);
                UI_SetNextFont(font);
                Prog_Label(StrFromTo(text, 0, places), UI_Pixels((f32)(places + 2) * cell), pitch, 0, theme->textDim, 0);
                // Runs of bytes that look alike share a label, in the hex columns and then in the characters.
                for (u32 part = 0; part < 2; ++part) {
                    for (u64 at = 0; at < count;) {
                        u32 look = Prog__HexLook(bytes[at]);
                        u64 end = at + 1;
                        while (end < count && Prog__HexLook(bytes[end]) == look) ++end;
                        u64 start = part ? Prog_HexCharColumn(places, perLine, at) : Prog_HexByteColumn(places, at);
                        // The last hex run takes the spaces up to the characters, which keeps a short last row's characters under those above.
                        u64 stop = part ? Prog_HexCharColumn(places, perLine, end) : end == count ? Prog_HexCharColumn(places, perLine, 0) : Prog_HexByteColumn(places, end);
                        UI_SetNextFont(font);
                        Prog_Label(StrFromTo(text, start, (i64)stop), UI_Pixels((f32)(stop - start) * cell), pitch, 0, Prog__HexInk(theme, look), 0);
                        at = end;
                    }
                }
            }
        }
        Prog_Spacer(UI_Flex(), UI_Pixels((f32)(windowRows - last) * pitch));
    }
    // A file of more rows than the view holds has a scroll bar for all of them.
    if (totalRows > span) {
        f32 target = 0, share = (f32)((f64)(baseRow + (u64)(view->scrollShown.y / pitch)) / (f64)Max(totalRows > seen ? totalRows - seen : 0, (u64)1));
        if (Prog__WholeScrollBar(view, share, (f32)((f64)seen / (f64)totalRows), S("InspectorText"), &target, m)) {
            state->preview.hexJumpTo = ((u64)((f64)target * (f64)(totalRows > seen ? totalRows - seen : 0)) + seen / 2) * perLine;
        }
    } else {
        Prog_ScrollBar(view, pitch, S("InspectorText"), 1, m);
    }
    // The peek bar: the bytes from the selection's start as numbers, little-endian, as many of them as there are, and else how to get them.
    StrBuilder peek = {0};
    u8 held[8] = {0};
    u32 have = 0;
    for (; selectFrom < selectTo && have < 8 && selectFrom + have < total; ++have) {
        const u8 *page = state->preview.hexPages[(selectFrom + have) / Prog_HexPageBytes];
        if (!page) break;
        held[have] = page[(selectFrom + have) % Prog_HexPageBytes];
    }
    if (have) {
        u64 value = 0;
        for (u32 i = 0; i < have; ++i) value |= (u64)held[i] << (8 * i);
        StrBuildStr(frame, &peek, StrFormat(frame, "%llX", (unsigned long long)selectFrom));
        for (u32 width = 1; width <= 8 && width <= have; width *= 2) {
            u64 part = width == 8 ? value : value & ((UINT64_C(1) << (8 * width)) - 1);
            StrBuildStr(frame, &peek, StrFormat(frame, "    u%u %llu", width * 8, (unsigned long long)part));
        }
        f32 single = 0;
        f64 twice = 0;
        if (have >= 4) MemCopy(&single, held, 4), StrBuildStr(frame, &peek, StrFormat(frame, "    f32 %g", (f64)single));
        if (have >= 8) MemCopy(&twice, held, 8), StrBuildStr(frame, &peek, StrFormat(frame, "    f64 %g", twice));
    }
    UI_SetNextChildrenPadding((UI_Padding){ left, 0, margin, 0 });
    UI_Block *bar = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
    UI_Parent(bar) {
        UI_SetNextFont(have ? font : m->detail);
        Prog_Label(have ? peek.buffer : Tr("Select bytes to read them as numbers"), UI_Flex(), m->row, 0, theme->textDim, 0);
    }
}

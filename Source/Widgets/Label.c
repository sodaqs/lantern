// Text that has to fit: cut short with an ellipsis, wrapped, or with the letters a search found marked.

function u32 Prog_WrapName(Arena *arena, const R_Font *font, String text, f32 width, String *lines, u32 most)
{
    u32 count = 0;
    for (u64 start = 0; start < text.length && count < most;) {
        String rest = StrFrom(text, start);
        if (count + 1 == most) {
            lines[count++] = Prog_Ellipsize(arena, font, rest, width);
            break;
        }
        u64 fit = 0, broken = 0;
        f32 taken = 0;
        for (u64 at = 0; at < rest.length;) {
            u64 next = at;
            StrDecodeUtf8(rest, &next);
            taken += R_TextWidth(font, StrFromTo(rest, at, (i64)next));
            if (taken > width) break;
            char c = rest.value[at];
            if (c == ' ' || c == '-' || c == '.' || c == '_') broken = next;
            fit = at = next;
        }
        if (fit == rest.length) {
            lines[count++] = rest;
            break;
        }
        // Not even one character fits, and then one goes on the line whole, not a byte of it.
        u64 whole = 0;
        StrDecodeUtf8(rest, &whole);
        u64 take = broken ? broken : fit ? fit : Max(whole, (u64)1);
        String line = StrFromTo(rest, 0, (i64)take);
        while (line.length && line.value[line.length - 1] == ' ') --line.length;
        lines[count++] = line;
        start += take;
        while (start < text.length && text.value[start] == ' ') ++start;
    }
    return count;
}

function String Prog_Ellipsize(Arena *arena, const R_Font *font, String text, f32 width)
{
    if (R_TextWidth(font, text) <= width) return text;
    String dots = S("...");
    f32 room = width - R_TextWidth(font, dots);
    u64 fit = 0;
    // ponytail: measures every prefix; names are short, so this stays cheap.
    for (u64 at = 0; at < text.length;) {
        u64 next = at + 1;
        while (next < text.length && (text.value[next] & 0xC0) == 0x80) ++next;
        if (R_TextWidth(font, StrMake(text.value, next)) > room) break;
        fit = at = next;
    }
    return StrFormat(arena, "%S%S", StrMake(text.value, fit), dots);
}

// `text` cut to `width` in its middle, keeping its start and more of its end, as a path's last folders say most about it.
function String Prog_EllipsizeMiddle(Arena *arena, const R_Font *font, String text, f32 width)
{
    if (R_TextWidth(font, text) <= width) return text;
    String dots = S("...");
    f32 room = width - R_TextWidth(font, dots);
    // The end takes up to two thirds of the room, the start what is left.
    u64 from = text.length;
    while (from > 0) {
        u64 at = from - 1;
        while (at > 0 && (text.value[at] & 0xC0) == 0x80) --at;
        if (R_TextWidth(font, StrFrom(text, at)) > room * (2.0f / 3.0f)) break;
        from = at;
    }
    String tail = StrFrom(text, from);
    String head = Prog_Ellipsize(arena, font, StrMake(text.value, from), room - R_TextWidth(font, tail) + R_TextWidth(font, dots));
    return StrFormat(arena, "%S%S", head, tail);
}

// `text` in `color` with the bytes flagged in `marks`, when not NULL, in the match color.
function void Prog_MarkedText(String text, const u8 *marks, const R_Font *font, f32 height, R_Color color)
{
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *line = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(line) {
        for (u64 start = 0, end = 0; start < text.length; start = end) {
            b32 match = marks && marks[start];
            while (end < text.length && (marks && marks[end]) == match) ++end;
            UI_SetNextFont(font);
            Prog_Label(StrFromTo(text, start, (i64)end), UI_TextContent(), height, 0, match ? Prog_CurrentTheme()->textMatch : color, 0);
        }
    }
}

// `text` in `color` with what `search` finds in it in the match color, faded with the text when `faded` is set: the first place it appears
// whole, else its letters in order. On a highlighted row the match color goes to its full blue, which stands out from the highlight's.
function void Prog_MarkedLabel(Arena *frame, String text, String search, const R_Font *font, f32 height, R_Color color, b32 faded, b32 lit, const Prog_Metrics *m)
{
    R_Color match = Prog_CurrentTheme()->textMatch;
    if (lit) match.b = 1.0f;
    if (faded) match.a *= 0.5f;
    u8 *marks = search.length ? ArenaPushArray(frame, Max(text.length, (u64)1), u8) : NULL;
    b32 whole = false;
    for (u64 start = 0; marks && !whole && start + search.length <= text.length; ++start) {
        if (!Prog_ContainsFolded(StrFromTo(text, start, (i64)(start + search.length)), search)) continue;
        for (u64 i = 0; i < search.length; ++i) marks[start + i] = 1;
        whole = true;
    }
    if (marks && !whole && !Prog_FilterMatchEither(text, search, marks)) marks = NULL;
    for (u64 start = 0, end = 0; start < text.length; start = end) {
        b32 isMatch = marks && marks[start];
        while (end < text.length && (marks && marks[end]) == isMatch) ++end;
        R_Color matched = isMatch ? match : color;
        UI_SetNextFont(font);
        Prog_Label(StrFromTo(text, start, (i64)end), UI_TextContent(), height, 0, matched, 0);
    }
}

// `text` broken at its spaces into lines no wider than `width`, the first no wider than `first`, at most `most`, the last one cut with an ellipsis
// when more is left. A word wider than a line, as a path is or a text in a language without spaces, breaks where the line ends.
function u32 Prog_WrapLines(Arena *arena, const R_Font *font, String text, f32 first, f32 width, String *lines, u32 most)
{
    u32 count = 0;
    u64 at = 0;
    f32 full = width;
    while (at < text.length && count < most) {
        width = count ? full : first;
        while (at < text.length && text.value[at] == ' ') ++at;
        if (at >= text.length) break;
        if (count + 1 == most) {
            lines[count++] = Prog_Ellipsize(arena, font, StrFrom(text, at), width);
            break;
        }
        // As many words as fit, and the letters that do of one too long for a line of its own; one letter at least.
        u64 end = at, fit = at;
        while (end < text.length) {
            u64 next = end;
            while (next < text.length && text.value[next] == ' ') ++next;
            u64 word = next;
            while (next < text.length && text.value[next] != ' ') ++next;
            if (R_TextWidth(font, StrFromTo(text, at, (i64)next)) > width) {
                if (fit > at && R_TextWidth(font, StrFromTo(text, word, (i64)next)) <= full) break;
                while (word < next) {
                    StrDecodeUtf8(text, &word);
                    if (fit > at && R_TextWidth(font, StrFromTo(text, at, (i64)word)) > width) break;
                    fit = word;
                }
                break;
            }
            fit = end = next;
        }
        lines[count++] = StrFromTo(text, at, (i64)fit);
        at = fit;
    }
    return count;
}

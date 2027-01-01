// A single-line text field's text: its caret, its selection, its undo and the clipboard.

function String Prog_EditText(const Prog_TextEdit *edit)
{
    return StrMake((const char *)edit->text, edit->length);
}

// The next codepoint boundary before (`step` < 0) or after `at`.
function u32 Prog_EditStep(const Prog_TextEdit *edit, u32 at, i32 step)
{
    if (step < 0) {
        if (at) --at;
        while (at && (edit->text[at] & 0xC0) == 0x80) --at;
    } else if (at < edit->length) {
        ++at;
        while (at < edit->length && (edit->text[at] & 0xC0) == 0x80) ++at;
    }
    return at;
}

// Replaces the selection with `bytes`; `typed` joins it to the typing before it as one step of undo.
function void Prog__EditReplaceTyped(Prog_TextEdit *edit, const u8 *bytes, u32 count, b32 typed)
{
    u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
    u32 length = edit->length - (to - from) + count;
    if (length >= sizeof(edit->text) || (from == to && !count)) return;
    if (!typed || !edit->typing || edit->undone) {
        MemCopy(edit->other, edit->text, edit->length);
        edit->otherLength = edit->length;
        edit->otherCursor = edit->cursor;
        edit->undoable = true;
    }
    edit->typing = (b8)typed;
    edit->undone = false;
    MemMove(edit->text + from + count, edit->text + to, edit->length - to);
    MemCopy(edit->text + from, bytes, count);
    edit->length = length;
    edit->cursor = edit->anchor = from + count;
    ++edit->version;
}

function void Prog_EditReplace(Prog_TextEdit *edit, const u8 *bytes, u32 count)
{
    Prog__EditReplaceTyped(edit, bytes, count, false);
}

// Undo swaps in the text before the last change, and Redo swaps it back.
function void Prog_EditSwap(Prog_TextEdit *edit, b32 redo)
{
    if (!edit->undoable || edit->undone != redo) return;
    u8 text[sizeof(edit->text)];
    u32 length = edit->length, cursor = edit->cursor;
    MemCopy(text, edit->text, length);
    MemCopy(edit->text, edit->other, edit->otherLength);
    edit->length = edit->otherLength;
    edit->cursor = edit->anchor = Min(edit->otherCursor, edit->length);
    MemCopy(edit->other, text, length);
    edit->otherLength = length;
    edit->otherCursor = cursor;
    edit->undone = (b8)!redo;
    edit->typing = false;
    ++edit->version;
}

function void Prog_EditInsert(Prog_TextEdit *edit, rune c)
{
    u8 bytes[4];
    u32 count = StrEncodeUtf8(c, bytes);
    Prog__EditReplaceTyped(edit, bytes, count, true);
}

// Whether `c` is a word's: a letter, a digit, or a byte of a character past ASCII.
function b32 Prog_IsWordByte(u8 c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}

// Places the caret at byte `at` from a click.
// Shift or a drag extends the selection, and a double click selects the word.
function void Prog_EditClick(Prog_TextEdit *edit, u32 at, KeyMods mods, u32 pressCount)
{
    at = Min(at, edit->length);
    while (at && at < edit->length && (edit->text[at] & 0xC0) == 0x80) --at;
    if (pressCount == 2 && !(mods & KeyMod_Shift)) {
        u32 from = at, to = at;
        while (from && Prog_IsWordByte(edit->text[from - 1])) --from;
        while (to < edit->length && Prog_IsWordByte(edit->text[to])) ++to;
        edit->anchor = from;
        edit->cursor = to;
        return;
    }
    edit->cursor = at;
    if (!(mods & KeyMod_Shift)) edit->anchor = at;
}

// Pastes the clipboard over the selection.
// Names are one line, so line breaks and other control characters are dropped, and text that does not fit is cut at a codepoint.
function void Prog_EditPaste(Prog_TextEdit *edit)
{
    Scratch scratch = GetScratch();
    String text = PlatformClipboardGetText(scratch.arena);
    u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
    u32 room = (u32)sizeof(edit->text) - 1 - (edit->length - (to - from));
    u8 *bytes = ArenaPushArrayNoZero(scratch.arena, Max(text.length, (u64)1), u8);
    u32 count = 0;
    u64 at = 0;
    for (; at < text.length && count < room; ++at) {
        u8 c = (u8)text.value[at];
        if (c >= 0x20 && c != 0x7F) bytes[count++] = c;
    }
    if (at < text.length && count) {
        // Drops a last sequence that lost its tail.
        u32 lead = count - 1;
        while (lead && (bytes[lead] & 0xC0) == 0x80) --lead;
        u8 c = bytes[lead];
        u32 size = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : 2;
        if (lead + size > count) count = lead;
    }
    Prog_EditReplace(edit, bytes, count);
    ReleaseScratch(scratch);
}

// The byte where the next word starts toward `step` from `at`: past any separators, then past the word.
function u32 Prog_EditWordStep(const Prog_TextEdit *edit, u32 at, i32 step)
{
    if (step < 0) {
        while (at && !Prog_IsWordByte(edit->text[at - 1])) --at;
        while (at && Prog_IsWordByte(edit->text[at - 1])) --at;
    } else {
        while (at < edit->length && !Prog_IsWordByte(edit->text[at])) ++at;
        while (at < edit->length && Prog_IsWordByte(edit->text[at])) ++at;
    }
    return at;
}

// A single-line text field's text: its caret, its selection, its undo and the clipboard.

function String Prog_EditText(const Prog_TextEdit *edit)
{
    return StrMake((const char *)edit->text, edit->length);
}

// The next codepoint boundary before (`step` < 0) or after `at`.
// Whether `c` parts a path or a name for Ctrl+W: spaces, slashes, dots and the punctuation a command line parts words with.
function b32 Prog__PathSeparator(u8 c)
{
    return c == ' ' || c == '/' || c == '\\' || c == '.' || c == ':' || c == '@' || c == '=' || c == ',' || c == ';' || c == '|' || c == '{' || c == '}' || c == '\'' || c == '"';
}

function u32 Prog__EditStep(const Prog_TextEdit *edit, u32 at, i32 step)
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

// Replaces the selection with `bytes`.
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

function void Prog__EditReplace(Prog_TextEdit *edit, const u8 *bytes, u32 count)
{
    Prog__EditReplaceTyped(edit, bytes, count, false);
}

// Undo swaps in the text before the last change, and Redo swaps it back.
function void Prog__EditSwap(Prog_TextEdit *edit, b32 redo)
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

function void Prog__EditInsert(Prog_TextEdit *edit, rune c)
{
    u8 bytes[4];
    u32 count = StrEncodeUtf8(c, bytes);
    Prog__EditReplaceTyped(edit, bytes, count, true);
}

function b32 Prog__IsWordByte(u8 c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80;
}

// Places the caret at byte `at` from a click.
// Shift or a drag extends the selection, and a double click selects the word.
function void Prog__EditClick(Prog_TextEdit *edit, u32 at, KeyMods mods, u32 pressCount)
{
    at = Min(at, edit->length);
    while (at && at < edit->length && (edit->text[at] & 0xC0) == 0x80) --at;
    if (pressCount == 2 && !(mods & KeyMod_Shift)) {
        u32 from = at, to = at;
        while (from && Prog__IsWordByte(edit->text[from - 1])) --from;
        while (to < edit->length && Prog__IsWordByte(edit->text[to])) ++to;
        edit->anchor = from;
        edit->cursor = to;
        return;
    }
    edit->cursor = at;
    if (!(mods & KeyMod_Shift)) edit->anchor = at;
}

// Pastes the clipboard over the selection.
// Names are one line, so line breaks and other control characters are dropped, and text that does not fit is cut at a codepoint.
function void Prog__EditPaste(Prog_TextEdit *edit)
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
    Prog__EditReplace(edit, bytes, count);
    ReleaseScratch(scratch);
}

// Caret movement, deletion, Ctrl+A and the clipboard.
// Returns false for keys the field does not use.
// The byte where the next word starts toward `step` from `at`: past any separators, then past the word.
function u32 Prog__EditWordStep(const Prog_TextEdit *edit, u32 at, i32 step)
{
    if (step < 0) {
        while (at && !Prog__IsWordByte(edit->text[at - 1])) --at;
        while (at && Prog__IsWordByte(edit->text[at - 1])) --at;
    } else {
        while (at < edit->length && !Prog__IsWordByte(edit->text[at])) ++at;
        while (at < edit->length && Prog__IsWordByte(edit->text[at])) ++at;
    }
    return at;
}

// Ctrl moves and deletes by word.
// Runs text command `kind` on `edit`: a caret move, a deletion, the clipboard, case or undo. False for the other commands, Autocomplete among
// them, which is the box's own to do.
function b32 Prog__EditCommand(Prog_TextEdit *edit, Prog_CommandKind kind)
{
    u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
    switch (kind) {
        case Prog_CommandKind_TextMoveLeft: case Prog_CommandKind_TextExtendLeft: case Prog_CommandKind_TextMoveRight: case Prog_CommandKind_TextExtendRight:
        case Prog_CommandKind_TextMoveLeftWord: case Prog_CommandKind_TextExtendLeftWord: case Prog_CommandKind_TextMoveRightWord:
        case Prog_CommandKind_TextExtendRightWord: {
            i32 step = kind == Prog_CommandKind_TextMoveLeft || kind == Prog_CommandKind_TextExtendLeft || kind == Prog_CommandKind_TextMoveLeftWord ||
                       kind == Prog_CommandKind_TextExtendLeftWord ? -1 : 1;
            b32 extend = kind == Prog_CommandKind_TextExtendLeft || kind == Prog_CommandKind_TextExtendRight || kind == Prog_CommandKind_TextExtendLeftWord ||
                         kind == Prog_CommandKind_TextExtendRightWord;
            b32 word = kind >= Prog_CommandKind_TextMoveLeftWord && kind <= Prog_CommandKind_TextExtendRightWord;
            // A plain move from a selection goes to its end on that side.
            if (!extend && !word && from != to) edit->cursor = step < 0 ? from : to;
            else edit->cursor = word ? Prog__EditWordStep(edit, edit->cursor, step) : Prog__EditStep(edit, edit->cursor, step);
            if (!extend) edit->anchor = edit->cursor;
            edit->typing = false;
        } return true;
        case Prog_CommandKind_TextMoveHome: case Prog_CommandKind_TextExtendHome: case Prog_CommandKind_TextMoveEnd: case Prog_CommandKind_TextExtendEnd: {
            edit->cursor = kind == Prog_CommandKind_TextMoveHome || kind == Prog_CommandKind_TextExtendHome ? 0 : edit->length;
            if (kind == Prog_CommandKind_TextMoveHome || kind == Prog_CommandKind_TextMoveEnd) edit->anchor = edit->cursor;
            edit->typing = false;
        } return true;
        case Prog_CommandKind_TextDeleteLeft: case Prog_CommandKind_TextDeleteLeftWord: case Prog_CommandKind_TextDeleteRight:
        case Prog_CommandKind_TextDeleteRightWord: {
            i32 step = kind == Prog_CommandKind_TextDeleteLeft || kind == Prog_CommandKind_TextDeleteLeftWord ? -1 : 1;
            b32 word = kind == Prog_CommandKind_TextDeleteLeftWord || kind == Prog_CommandKind_TextDeleteRightWord;
            if (from == to) edit->anchor = word ? Prog__EditWordStep(edit, edit->cursor, step) : Prog__EditStep(edit, edit->cursor, step);
            Prog__EditReplace(edit, NULL, 0);
        } return true;
        case Prog_CommandKind_TextSelectAll: {
            edit->anchor = 0;
            edit->cursor = edit->length;
        } return true;
        case Prog_CommandKind_TextCopySelection: case Prog_CommandKind_TextCutSelection: {
            if (from != to) {
                PlatformClipboardSetText(StrMake((const char *)edit->text + from, to - from));
                if (kind == Prog_CommandKind_TextCutSelection) Prog__EditReplace(edit, NULL, 0);
            }
        } return true;
        case Prog_CommandKind_TextPaste: Prog__EditPaste(edit); return true;
        // ponytail: ASCII letters only; fold the rest too once names in other scripts need it.
        case Prog_CommandKind_TextUppercase: case Prog_CommandKind_TextLowercase: {
            if (from == to) return true;
            u8 bytes[sizeof(edit->text)];
            for (u32 i = from; i < to; ++i) {
                u8 c = edit->text[i];
                if (kind == Prog_CommandKind_TextUppercase && c >= 'a' && c <= 'z') c = (u8)(c - 'a' + 'A');
                if (kind == Prog_CommandKind_TextLowercase && c >= 'A' && c <= 'Z') c = (u8)(c - 'A' + 'a');
                bytes[i - from] = c;
            }
            if (!MemCompare(bytes, edit->text + from, to - from)) return true;
            b32 forward = edit->cursor >= edit->anchor;
            Prog__EditReplace(edit, bytes, to - from);
            edit->anchor = forward ? from : to;
            edit->cursor = forward ? to : from;
        } return true;
        case Prog_CommandKind_TextUndo: case Prog_CommandKind_TextRedo: Prog__EditSwap(edit, kind == Prog_CommandKind_TextRedo); return true;
        // The terminal's: back over spaces and then to the space before, as Ctrl+W does there, and to either end of the line.
        case Prog_CommandKind_TextDeleteLeftToSpace: case Prog_CommandKind_TextDeleteToStart: case Prog_CommandKind_TextDeleteToEnd: {
            if (kind == Prog_CommandKind_TextDeleteToStart) edit->anchor = 0;
            else if (kind == Prog_CommandKind_TextDeleteToEnd) edit->anchor = edit->length;
            else if (from == to) {
                // Back over the separators before the caret, then to the one before them, as fish's Ctrl+W takes a path's last part, or
                // the "png" off a file name.
                u32 at = edit->cursor;
                while (at && Prog__PathSeparator(edit->text[at - 1])) --at;
                while (at && !Prog__PathSeparator(edit->text[at - 1])) --at;
                edit->anchor = at;
            }
            if (edit->anchor != edit->cursor) Prog__EditReplace(edit, NULL, 0);
        } return true;
        // The character before the caret with the one after it, or the last two at the end, and the caret on past them.
        case Prog_CommandKind_TextSwapCharacters: {
            u32 at = edit->cursor == edit->length ? Prog__EditStep(edit, edit->cursor, -1) : edit->cursor;
            u32 before = Prog__EditStep(edit, at, -1), after = Prog__EditStep(edit, at, 1);
            if (before == at || after == at) return true;
            // A character can be more than four bytes long here, as a broken one's stray bytes count with it.
            u8 bytes[sizeof(edit->text)];
            MemCopy(bytes, edit->text + at, after - at);
            MemCopy(bytes + (after - at), edit->text + before, at - before);
            edit->anchor = before;
            edit->cursor = after;
            Prog__EditReplace(edit, bytes, after - before);
        } return true;
        // The word before the caret with the one at or after it, or the last two at the end, and the caret after them.
        case Prog_CommandKind_TextSwapWords: {
            u32 secondEnd = Prog__EditWordStep(edit, edit->cursor, 1), second = Prog__EditWordStep(edit, secondEnd, -1);
            u32 first = Prog__EditWordStep(edit, second, -1), firstEnd = first;
            while (firstEnd < second && Prog__IsWordByte(edit->text[firstEnd])) ++firstEnd;
            if (first == second || firstEnd == first || secondEnd == second) return true;
            u8 bytes[sizeof(edit->text)];
            u32 count = 0;
            MemCopy(bytes + count, edit->text + second, secondEnd - second), count += secondEnd - second;
            MemCopy(bytes + count, edit->text + firstEnd, second - firstEnd), count += second - firstEnd;
            MemCopy(bytes + count, edit->text + first, firstEnd - first), count += firstEnd - first;
            edit->anchor = first;
            edit->cursor = secondEnd;
            Prog__EditReplace(edit, bytes, count);
        } return true;
        // From the caret to the end of its word, or of the next one, the caret going there.
        case Prog_CommandKind_TextUppercaseWord: case Prog_CommandKind_TextLowercaseWord: case Prog_CommandKind_TextCapitalizeWord: {
            u32 at = edit->cursor, end = Prog__EditWordStep(edit, at, 1);
            u8 bytes[sizeof(edit->text)];
            b32 first = true;
            for (u32 i = at; i < end; ++i) {
                u8 c = edit->text[i];
                if (Prog__IsWordByte(c)) {
                    b32 upper = kind == Prog_CommandKind_TextUppercaseWord || (kind == Prog_CommandKind_TextCapitalizeWord && first);
                    if (upper && c >= 'a' && c <= 'z') c = (u8)(c - 'a' + 'A');
                    if (!upper && c >= 'A' && c <= 'Z') c = (u8)(c - 'A' + 'a');
                    first = false;
                }
                bytes[i - at] = c;
            }
            edit->anchor = at;
            edit->cursor = end;
            if (MemCompare(bytes, edit->text + at, end - at)) Prog__EditReplace(edit, bytes, end - at);
            else edit->anchor = end;
        } return true;
        default: return false;
    }
}

// Runs the text box hotkey `event` presses on `edit`; false for keys the box does not use, which go on to the hotkeys of where it is. A box
// over the list, as the filter is, leaves it the keys that delete to either end, which page and move its cursor there.
function b32 Prog__EditKeyOver(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event, b32 overList)
{
    const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
    if (hotkey && overList && (hotkey->command == Prog_CommandKind_TextDeleteToStart || hotkey->command == Prog_CommandKind_TextDeleteToEnd)) return false;
    return hotkey && Prog__EditCommand(edit, (Prog_CommandKind)hotkey->command);
}

function b32 Prog__EditKey(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event)
{
    return Prog__EditKeyOver(state, edit, event, false);
}

// The list's cursor key `event` is, if any: -1 for the previous item, 1 for the next.
function i32 Prog__ListCursorKey(const Prog_State *state, const PlatformEvent *event)
{
    const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
    return !hotkey || !(event->mods & KeyMod_Control) ? 0 : hotkey->command == Prog_CommandKind_ScrollMoveCursorPrev ? -1 : hotkey->command == Prog_CommandKind_ScrollMoveCursorNext ? 1 : 0;
}

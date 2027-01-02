// The keys and the commands that edit the text of a box.

// Whether `c` parts a path or a name for Ctrl+W: spaces, slashes, dots and the punctuation a command line parts words with.
function b32 Prog__PathSeparator(u8 c)
{
    return c == ' ' || c == '/' || c == '\\' || c == '.' || c == ':' || c == '@' || c == '=' || c == ',' || c == ';' || c == '|' || c == '{' || c == '}' || c == '\'' || c == '"';
}

// Runs text command `kind` on `edit`: a caret move, a deletion, the clipboard, case or undo. False for the other commands, Autocomplete among
// them, which is the box's own to do.
function b32 Prog_EditCommand(Prog_TextEdit *edit, Prog_CommandKind kind)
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
            else edit->cursor = word ? Prog_EditWordStep(edit, edit->cursor, step) : Prog_EditStep(edit, edit->cursor, step);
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
            if (from == to) edit->anchor = word ? Prog_EditWordStep(edit, edit->cursor, step) : Prog_EditStep(edit, edit->cursor, step);
            Prog_EditReplace(edit, NULL, 0);
        } return true;
        case Prog_CommandKind_TextSelectAll: {
            edit->anchor = 0;
            edit->cursor = edit->length;
        } return true;
        case Prog_CommandKind_TextCopySelection: case Prog_CommandKind_TextCutSelection: {
            if (from != to) {
                PlatformClipboardSetText(StrMake((const char *)edit->text + from, to - from));
                if (kind == Prog_CommandKind_TextCutSelection) Prog_EditReplace(edit, NULL, 0);
            }
        } return true;
        case Prog_CommandKind_TextPaste: Prog_EditPaste(edit); return true;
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
            Prog_EditReplace(edit, bytes, to - from);
            edit->anchor = forward ? from : to;
            edit->cursor = forward ? to : from;
        } return true;
        case Prog_CommandKind_TextUndo: case Prog_CommandKind_TextRedo: Prog_EditSwap(edit, kind == Prog_CommandKind_TextRedo); return true;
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
            if (edit->anchor != edit->cursor) Prog_EditReplace(edit, NULL, 0);
        } return true;
        // The character before the caret with the one after it, or the last two at the end, and the caret on past them.
        case Prog_CommandKind_TextSwapCharacters: {
            u32 at = edit->cursor == edit->length ? Prog_EditStep(edit, edit->cursor, -1) : edit->cursor;
            u32 before = Prog_EditStep(edit, at, -1), after = Prog_EditStep(edit, at, 1);
            if (before == at || after == at) return true;
            // A character can be more than four bytes long here, as a broken one's stray bytes count with it.
            u8 bytes[sizeof(edit->text)];
            MemCopy(bytes, edit->text + at, after - at);
            MemCopy(bytes + (after - at), edit->text + before, at - before);
            edit->anchor = before;
            edit->cursor = after;
            Prog_EditReplace(edit, bytes, after - before);
        } return true;
        // The word before the caret with the one at or after it, or the last two at the end, and the caret after them.
        case Prog_CommandKind_TextSwapWords: {
            u32 secondEnd = Prog_EditWordStep(edit, edit->cursor, 1), second = Prog_EditWordStep(edit, secondEnd, -1);
            u32 first = Prog_EditWordStep(edit, second, -1), firstEnd = first;
            while (firstEnd < second && Prog_IsWordByte(edit->text[firstEnd])) ++firstEnd;
            if (first == second || firstEnd == first || secondEnd == second) return true;
            u8 bytes[sizeof(edit->text)];
            u32 count = 0;
            MemCopy(bytes + count, edit->text + second, secondEnd - second), count += secondEnd - second;
            MemCopy(bytes + count, edit->text + firstEnd, second - firstEnd), count += second - firstEnd;
            MemCopy(bytes + count, edit->text + first, firstEnd - first), count += firstEnd - first;
            edit->anchor = first;
            edit->cursor = secondEnd;
            Prog_EditReplace(edit, bytes, count);
        } return true;
        // From the caret to the end of its word, or of the next one, the caret going there.
        case Prog_CommandKind_TextUppercaseWord: case Prog_CommandKind_TextLowercaseWord: case Prog_CommandKind_TextCapitalizeWord: {
            u32 at = edit->cursor, end = Prog_EditWordStep(edit, at, 1);
            u8 bytes[sizeof(edit->text)];
            b32 first = true;
            for (u32 i = at; i < end; ++i) {
                u8 c = edit->text[i];
                if (Prog_IsWordByte(c)) {
                    b32 upper = kind == Prog_CommandKind_TextUppercaseWord || (kind == Prog_CommandKind_TextCapitalizeWord && first);
                    if (upper && c >= 'a' && c <= 'z') c = (u8)(c - 'a' + 'A');
                    if (!upper && c >= 'A' && c <= 'Z') c = (u8)(c - 'A' + 'a');
                    first = false;
                }
                bytes[i - at] = c;
            }
            edit->anchor = at;
            edit->cursor = end;
            if (MemCompare(bytes, edit->text + at, end - at)) Prog_EditReplace(edit, bytes, end - at);
            else edit->anchor = end;
        } return true;
        default: return false;
    }
}

// Runs the text box hotkey `event` presses on `edit`; false for keys the box does not use, which go on to the hotkeys of where it is. A box
// over the list, as the filter is, leaves it the keys that delete to either end, which page and move its cursor there.
function b32 Prog_EditKeyOver(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event, b32 overList)
{
    const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
    if (hotkey && overList && (hotkey->command == Prog_CommandKind_TextDeleteToStart || hotkey->command == Prog_CommandKind_TextDeleteToEnd)) return false;
    return hotkey && Prog_EditCommand(edit, (Prog_CommandKind)hotkey->command);
}

function b32 Prog_EditKey(const Prog_State *state, Prog_TextEdit *edit, const PlatformEvent *event)
{
    return Prog_EditKeyOver(state, edit, event, false);
}

// Whether `event` is a key, or what one typed.
function b32 Prog_IsKeyboard(const PlatformEvent *event) { return event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown; }

// The list's cursor key `event` is, if any: -1 for the previous item, 1 for the next.
function i32 Prog_ListCursorKey(const Prog_State *state, const PlatformEvent *event)
{
    const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
    return !hotkey || !(event->mods & KeyMod_Control) ? 0 : hotkey->command == Prog_CommandKind_ScrollMoveCursorPrev ? -1 : hotkey->command == Prog_CommandKind_ScrollMoveCursorNext ? 1 : 0;
}

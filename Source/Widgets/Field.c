// A single-line text field as it is drawn: its caret, what is scrolled out of it, and the pointer in it.

// The caret blinks once every 1.05 s: lit for 325 ms, fading from 90% to almost nothing over 340 ms and back over 385 ms.
// A change starts it 150 ms into the lit part, so that it stays lit a moment after every keystroke.
function f32 Prog__CaretOpacity(const Prog_TextEdit *edit)
{
    UI_Key key = UI_KeyFromStr(0, StrFormat(UI->frameArena, "Caret/%p/%u/%u/%llu", (const void *)edit, edit->cursor, edit->anchor, (unsigned long long)Prog_EditText(edit).length));
    u64 since = (UI_TimeSince(key) + 150000) % 1050000;
    if (!UI->animate) return 1;
    // It holds still while lit, and its fade is drawn at about 30 frames a second rather than at the display's rate, which would keep the GPU busy for a blink.
    if (since < 325000) {
        UI_WakeAt(UI->nowMicroseconds + 325000 - since);
        return 1;
    }
    UI_WakeAt(UI->nowMicroseconds + 33000);
    f32 high = 0.9f, low = 0.04f;
    if (since < 665000) return high + (low - high) * (f32)(since - 325000) / 340000.0f;
    return low + (high - low) * (f32)(since - 665000) / 385000.0f;
}

// The text of `edit` with its selection and, when `caret` is set, its caret, floating at `x`, `y` in the current parent.
// How far the text of `edit` is scrolled left in its box, which keeps the caret in sight once the text is wider than the box.
function UI_Key Prog__EditScrollKey(const Prog_TextEdit *edit) { return UI_KeyFromStr(1, StrFormat(UI->frameArena, "EditScroll/%p", (const void *)edit)); }
function f32 Prog__EditScroll(const Prog_TextEdit *edit) { return UI_Kept(Prog__EditScrollKey(edit)); }

function void Prog__EditContents(const Prog_TextEdit *edit, f32 x, f32 y, b32 caret, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String text = Prog_EditText(edit);
    // A text wider than its box scrolls as far as keeps the caret in sight, and back once it fits; the box keeps the inset the text starts
    // at on its other side too. The box is measured by a block of its own across it, as the boxes holding the texts have no keys of theirs.
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Percent(1));
    UI_SetNextPrefHeight(UI_Pixels(1));
    // A box given its width in pixels, as the rename box growing with its text is, has this frame's width to go by rather than the last's,
    // which would scroll the text for a frame as each letter widens it.
    UI_Block *box = UI->parent;
    // Keyed by the box it is in too, as two boxes drawn from the same text in a frame keep apart.
    UI_Block *owner = box;
    while (owner && !owner->key) owner = owner->parent;
    UI_Block *across = UI_AddBlockFromKey(UI_KeyFromStr(owner ? owner->key : 1, StrFormat(UI->frameArena, "EditBox/%p", (const void *)edit)), UI_Flag_Floating);
    f32 boxWidth = box->props.width.kind == UI_SizeKind_Pixels ? box->props.width.value : across->rect.x1 - across->rect.x0;
    f32 room = boxWidth - x - MaxF32(x, Prog__CaretWidth(m)), scroll = 0;
    if (room > 0) {
        f32 caretAt = R_TextWidth(m->font, StrMake(text.value, edit->cursor));
        scroll = Prog__EditScroll(edit);
        if (caretAt - scroll > room) scroll = caretAt - room;
        if (caretAt < scroll) scroll = caretAt;
        scroll = MaxF32(0, floorf(MinF32(scroll, MaxF32(0, R_TextWidth(m->font, text) - room))));
    }
    UI_Slide(Prog__EditScrollKey(edit), scroll, 1e9f);
    x -= scroll;
    u32 from = Min(edit->cursor, edit->anchor), to = Max(edit->cursor, edit->anchor);
    f32 x0 = floorf(x + R_TextWidth(m->font, StrMake(text.value, from)) + 0.5f);
    f32 target = floorf(R_TextWidth(m->font, StrMake(text.value, to)) - R_TextWidth(m->font, StrMake(text.value, from)) + 0.5f);
    // The caret jumps where it goes, but the selection's width eases, so that clearing the text draws the selection back to its start;
    // the caret waits for that. Typed over, it goes at once, rather than sliding back over the text after what was typed.
    UI_Key selection = UI_KeyFromStr(0, StrFormat(UI->frameArena, "EditSelection/%p", (const void *)edit));
    f32 width = floorf((edit->typing ? UI_Slide(selection, target, 0) : UI_Animate(selection, target, target)) + 0.5f);
    f32 x1 = x0 + width;
    b32 collapsing = to == from && width > 0;
    f32 caretX = edit->cursor == from ? x0 : x0 + target;
    if (caret && width > 0) {
        UI_SetNextFloatingOffset((UI_Vec2){ x0, y });
        UI_SetNextPrefWidth(UI_Pixels(x1 - x0));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextColors((UI_Colors){ .background = theme->selection });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefHeight(UI_Pixels(m->line));
    UI_SetNextColors((UI_Colors){ .text = theme->text });
    UI_SetNextText(text);
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
    if (caret && !collapsing) {
        UI_SetNextFloatingOffset((UI_Vec2){ caretX, y });
        UI_SetNextPrefWidth(UI_Pixels(Prog__CaretWidth(m)));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextColors((UI_Colors){ .background = theme->text });
        UI_SetNextOpacity(Prog__CaretOpacity(edit));
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// The caret position in `edit` nearest to `x`, measured from where its text starts.
function u32 Prog__EditOffsetAt(const Prog_TextEdit *edit, const R_Font *font, f32 x)
{
    String text = Prog_EditText(edit);
    u32 result = 0;
    f32 previous = 0;
    for (u64 at = 0; at < text.length;) {
        u64 next = at;
        StrDecodeUtf8(text, &next);
        f32 width = R_TextWidth(font, StrMake(text.value, next));
        if (x < (previous + width) * 0.5f) break;
        result = (u32)next;
        previous = width;
        at = next;
    }
    return result;
}

// Clicks and drags in `block`, where the text of `edit` starts `x` in, become `kind` commands that move the caret.
function Prog_Command *Prog__EditMouse(Prog_State *state, UI_Block *block, const Prog_TextEdit *edit, f32 x, Prog_CommandKind kind, const Prog_Metrics *m)
{
    UI_Interaction interaction = UI_InteractionFromBlock(block);
    // A drag once the pointer moves; held still, as between a double click's press and its release, the word it selected stays selected.
    b32 drag = interaction.active && !interaction.pressed && interaction.isDragging;
    if (interaction.button != MouseButton_Left || (!interaction.pressed && !drag)) return NULL;
    u32 at = Prog__EditOffsetAt(edit, m->font, UI->mouse.x - block->rect.x0 - x + Prog__EditScroll(edit));
    Prog_Command *command = Prog_QueueCommand(state, kind, at, interaction.pressCount, interaction.pressed ? interaction.pressOrder : 0);
    command->mods = interaction.mods | (drag ? KeyMod_Shift : 0);
    return command;
}

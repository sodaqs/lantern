// The presses and keys that go to the inspector.

// A press anywhere but on the inspector's text drops what is selected in it, and gives Select All back to the files.
// A press on the find box keeps the match it is on, which its buttons step from.
function void Prog_InspectorPress(Prog_State *state, const PlatformEvent *event)
{
    UI_Vec2 at = { event->x, event->y };
    b32 onFind = state->preview.finding && UI_Contains(state->preview.filterRect, at);
    if (event->kind != PlatformEventKind_MouseDown || UI_Contains(state->preview.textRect, at) || onFind) return;
    state->preview.anchor = state->preview.caret;
    state->preview.textFocus = false;
}

// A tag of the inspector's audio file being typed in takes the keyboard; Enter or a press anywhere saves it, Escape leaves it, and Tab
// saves it and goes on to the next tag, Shift+Tab to the one before. It ends as another item shows.
// An item read again after a save has no path for a moment, which keeps it typing.
function b32 Prog_TagInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (state->inspector.tagField && state->preview.path.length && !StrIsEqual(state->preview.path, StrMake((const char *)state->inspector.tagPath, state->inspector.tagPathLength))) state->inspector.tagField = 0;
    if (state->inspector.tagField && event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->inspector.tagFieldRect, (UI_Vec2){ event->x, event->y })) Prog_EndTagEdit(state, true);
    if (!state->inspector.tagField || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_Text) {
        if (event->codepoint >= ' ' && event->codepoint != 0x7F) Prog_EditInsert(&state->inspector.tagEdit, event->codepoint);
    } else if (event->key == Key_Escape || event->key == Key_Enter) {
        Prog_EndTagEdit(state, event->key == Key_Enter);
        state->swallowText = true;
    } else if (event->key == Key_Tab) {
        // Within the file's tags or the shared ones; the folder's field has no next.
        // The shared ones leave out the title and the track, which are not shown.
        u32 field = state->inspector.tagField, first = field >= Prog_TagFieldBulk ? Prog_TagFieldBulk : 1, next = field;
        // Nor those too long to edit, all of which leave nothing to go on to.
        u32 tries = 0;
        do next = first + (next - first + ((event->mods & KeyMod_Shift) ? Prog_AudioTagCount - 1 : 1)) % Prog_AudioTagCount;
        while (++tries < Prog_AudioTagCount && (Prog_TagFieldLocked(state, next) ||
               (first == Prog_TagFieldBulk && (StrIsEqual(Prog_AudioTagKeys[next - first], S("title")) || StrIsEqual(Prog_AudioTagKeys[next - first], S("track"))))));
        if (tries >= Prog_AudioTagCount) next = field;
        Prog_EndTagEdit(state, true);
        if (field != Prog_TagFieldFolder && next != field) Prog_QueueCommand(state, Prog_CommandKind_InspectorTagEdit, next - 1, 0, order);
        state->swallowText = true;
    } else {
        Prog_EditKey(state, &state->inspector.tagEdit, event);
    }
    return true;
}

// The inspector's filter box takes the keyboard while it is in it: Enter keeps what it holds, Escape clears it.
function b32 Prog_InspectorFilterInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->preview.filtering || state->menu.open) return false;
    if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->preview.filter, event->codepoint);
        return true;
    }
    if (event->kind == PlatformEventKind_KeyDown) {
        // Keys the box does not use, such as Up and Down, still reach the list; what types a character is typed.
        b32 used = true;
        if (event->key == Key_Enter && state->preview.finding && !state->preview.hex && (event->mods & KeyMod_Shift)) Prog_QueueCommand(state, Prog_CommandKind_InspectorFindPrev, 0, 0, order);
        else if (event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_InspectorApplyFilter, 0, 0, order);
        else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_InspectorRemoveFilter, 0, 0, order);
        else used = Prog_EditKey(state, &state->preview.filter, event) || Prog_TypesInBox(event->key, event->mods) ||
                    (event->key == Key_Space && !(event->mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Super)));
        if (used) return true;
    }
    return false;
}

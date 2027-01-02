// The keys, and the presses, that go to the open folder: its filter, the boxes and popups over it, and a tab being dragged.

// Another window's tab dragged over this one, or off it.
function void Prog_TabHover(Prog_State *state, const PlatformEvent *event)
{
    state->browser.foreignDrag = event->focused;
    state->browser.foreignPoint = (UI_Vec2){ event->x, event->y };
}

// Escape leaves a tab being dragged where it was.
function b32 Prog_TabDragInput(Prog_State *state, const PlatformEvent *event)
{
    if (!state->browser.tabDrag || event->kind != PlatformEventKind_KeyDown || event->key != Key_Escape) return false;
    state->browser.tabDrag = false;
    state->browser.tabDragCancelled = true;
    return true;
}

// What the layouts ask takes the keyboard, Enter going ahead and Escape not.
function b32 Prog_LayoutAskInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->browser.layoutAsk || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 1, 0, order);
    else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 0, 0, order);
    return true;
}

// The box that takes a name, a layout's or one of the sidebar's, takes typing, with Enter saving and Escape closing it.
function b32 Prog_LayoutNameInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->browser.layoutSaving || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_Text) Prog_EditInsert(&state->browser.layoutName, event->codepoint);
    else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, order);
    else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, order);
    else Prog_EditKey(state, &state->browser.layoutName, event);
    return true;
}

// The Types popup takes the keyboard: typing finds types, Up and Down pick one, Enter toggles it and closes, and Escape or its own hotkey close.
function b32 Prog_TypesInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->browser.typesOpen || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->browser.typesSearch, event->codepoint);
        state->browser.typesHighlight = 0;
        return true;
    }
    KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
    const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
    u32 *rows = ArenaPushArray(&state->frameArena, Max(state->browser.typeCount, 1u), u32);
    u32 count = Prog_TypeMatches(state, rows), version = state->browser.typesSearch.version;
    if (event->key == Key_Escape || (own && own->command == Prog_CommandKind_TypesPopupOpen && !event->isRepeat)) {
        Prog_QueueCommand(state, Prog_CommandKind_TypesPopupClose, 0, 0, order);
        state->swallowText = true;
    } else if (event->key == Key_Enter && !event->isRepeat) {
        if (state->browser.typesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_TypesToggle, rows[state->browser.typesHighlight], 0, order)->target = 1;
    } else if (event->key == Key_Up && count) {
        state->browser.typesHighlight = state->browser.typesHighlight ? state->browser.typesHighlight - 1 : count - 1;
    } else if (event->key == Key_Down && count) {
        state->browser.typesHighlight = state->browser.typesHighlight + 1 < count ? state->browser.typesHighlight + 1 : 0;
    } else {
        Prog_EditKey(state, &state->browser.typesSearch, event);
        if (state->browser.typesSearch.version != version) state->browser.typesHighlight = 0;
    }
    return true;
}

// The folder dropdown takes the keyboard: typing finds in it, Up and Down move the highlight, Enter goes to or opens what it lights, its own
// hotkeys move it to the crumbs beside, and Escape or the hotkey that opened it close it.
function b32 Prog_FilesPopupInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->browser.filesOpen || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->browser.filesSearch, event->codepoint);
        state->browser.filesHighlight = 0;
        state->browser.filesLit = state->browser.filesReveal = true;
        return true;
    }
    KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
    const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Files, Key_None, event->key, held);
    const Prog_Hotkey *browser = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
    u32 *rows = ArenaPushArray(&state->frameArena, Max(state->browser.filesCount, (u64)1), u32);
    u32 count = Prog_FilesMatches(state, rows), version = state->browser.filesSearch.version;
    if (own) {
        Prog_QueueCommand(state, own->command, 0, 0, order);
    } else if (event->key == Key_Escape || (browser && browser->command == Prog_CommandKind_FilesPopupOpen && !event->isRepeat)) {
        Prog_QueueCommand(state, Prog_CommandKind_FilesPopupClose, 0, 0, order);
        state->swallowText = true;
    } else if (event->key == Key_Enter && !event->isRepeat) {
        if (count) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupActivate, UINT64_MAX, 0, order);
    } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
        u32 at = Min(state->browser.filesHighlight, count - 1);
        state->browser.filesHighlight = event->key == Key_Up ? (at ? at - 1 : count - 1) : (at + 1 < count ? at + 1 : 0);
        state->browser.filesLit = state->browser.filesReveal = true;
    } else {
        Prog_EditKey(state, &state->browser.filesSearch, event);
        if (state->browser.filesSearch.version != version) {
            state->browser.filesHighlight = 0;
            state->browser.filesLit = state->browser.filesReveal = true;
        }
    }
    return true;
}

// A press outside the filter box gives the keyboard back to the list and keeps the filter.
function void Prog_FilterPress(Prog_State *state, const PlatformEvent *event)
{
    if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->panel.filterRect, (UI_Vec2){ event->x, event->y })) state->panel.filtering = false;
}

// Typing anywhere in the browser filters it, or with Select Typed Item selects what starts with it; Trigger Hotkey leaves it to the hotkeys.
function b32 Prog_TypedInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (event->kind != PlatformEventKind_Text) return false;
    u32 version = state->tab.filter.version;
    // '/' outside the box only puts the keyboard in it, like Ctrl+F.
    b32 opens = !state->panel.filtering && event->codepoint == '/';
    if (!state->panel.filtering && !opens && state->options.characterKeys == Prog_CharacterKeys_TriggerHotkey) return true;
    if (!state->panel.filtering && !opens && state->options.characterKeys == Prog_CharacterKeys_SelectTypedItem) {
        Prog_TypeToSelect(state, event->codepoint, order);
        return true;
    }
    state->panel.filtering = true;
    if (!opens) Prog_EditInsert(&state->tab.filter, event->codepoint);
    if (state->tab.filter.version != version) Prog_ApplyFilter(state, true);
    return true;
}

// Keys edit the filter while its box has the keyboard, and Escape removes it. Keys the box does not use still reach the list: Up and Down move
// through it and Enter opens the focused item. What types a character is typed.
function b32 Prog_FilterInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (event->kind != PlatformEventKind_KeyDown) return false;
    if (event->key == Key_Escape && (state->panel.filtering || state->tab.filter.length)) {
        Prog_QueueCommand(state, Prog_CommandKind_RemoveFilter, 0, 0, order);
        return true;
    }
    if (!state->panel.filtering) return false;
    u32 version = state->tab.filter.version;
    if (Prog_EditKeyOver(state, &state->tab.filter, event, true)) {
        if (state->tab.filter.version != version) Prog_ApplyFilter(state, true);
        return true;
    }
    return Prog_TypesInBox(event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
}

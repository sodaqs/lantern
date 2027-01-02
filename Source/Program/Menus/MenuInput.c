// The presses and keys that go to an open menu, and to the menu editor.

// A right click outside the open menu closes it before what it is on opens its own, or anywhere without one of its own.
function void Prog_MenuPress(Prog_State *state, const PlatformEvent *event)
{
    if (!state->menu.open || event->kind != PlatformEventKind_MouseDown || event->button != MouseButton_Right) return;
    for (u32 i = 0; i < CArrayCount(state->menu.rects); ++i) if (UI_Contains(state->menu.rects[i], (UI_Vec2){ event->x, event->y })) return;
    Prog_CloseMenu(state);
}

// The menu editor takes the keyboard: Enter and Escape close it.
function b32 Prog_MenuEditorInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->menu.editing || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Escape || event->key == Key_Enter)) {
        Prog_QueueCommand(state, Prog_CommandKind_MenuEditClose, 0, 0, order);
        state->swallowText = true;
    }
    return true;
}

// Searches the menu for what is typed by now, from its first match on.
function void Prog__SearchMenu(Prog_State *state)
{
    state->menu.depth = 0;
    state->menu.highlight = UINT32_MAX;
    Prog_MenuMove(state, 1);
}

// An open menu takes the keyboard, and keeps the rest from what is under it. Typing in a system menu searches it.
function b32 Prog_MenuInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->menu.open) return false;
    if (event->kind == PlatformEventKind_Text && !state->menu.commands) {
        Prog_EditInsert(&state->menu.search, event->codepoint);
        Prog__SearchMenu(state);
    }
    if (event->kind != PlatformEventKind_KeyDown) return true;
    // Inline, Right and Enter open a submenu under its item and Left closes it, or goes up to the item it is under.
    if (Prog_MenuInline(state) && (event->key == Key_Left || event->key == Key_Right || event->key == Key_Enter)) {
        u32 at = state->menu.highlight;
        b32 parent = at < state->menu.content.count && state->menu.content.items[at].childCount;
        if (event->key == Key_Left) {
            if (parent && Prog_MenuIsExpanded(state, at)) Prog_MenuToggleExpanded(state, at);
            else if (Prog_MenuOwner(state, at) != UINT32_MAX) state->menu.highlight = Prog_MenuOwner(state, at), state->menu.reveal = true;
        } else if (parent && (event->key == Key_Enter || !Prog_MenuIsExpanded(state, at))) {
            Prog_MenuToggleExpanded(state, at);
        } else if (parent) {
            Prog_MenuMove(state, 1);
        } else if (event->key == Key_Enter && at < state->menu.content.count) {
            Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, at, 0, order);
        }
        return true;
    }
    switch (event->key) {
        case Key_Escape: {
            if (state->menu.depth) state->menu.highlight = state->menu.path[--state->menu.depth];
            else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, order);
        } break;
        case Key_Up: Prog_MenuMove(state, -1); break;
        case Key_Down: Prog_MenuMove(state, 1); break;
        case Key_Left: if (state->menu.depth) state->menu.highlight = state->menu.path[--state->menu.depth]; break;
        case Key_Right: {
            if (state->menu.highlight < state->menu.content.count && state->menu.content.items[state->menu.highlight].childCount) Prog_MenuEnter(state);
        } break;
        case Key_Enter: {
            if (state->menu.highlight >= state->menu.content.count) break;
            if (state->menu.content.items[state->menu.highlight].childCount) Prog_MenuEnter(state);
            else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, state->menu.highlight, 0, order);
        } break;
        default: {
            u32 version = state->menu.search.version;
            if (!state->menu.commands && Prog_EditKey(state, &state->menu.search, event) && state->menu.search.version != version) {
                Prog__SearchMenu(state);
            }
        } break;
    }
    return true;
}

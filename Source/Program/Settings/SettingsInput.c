// The keys and the wheel that go to the Settings screen, what opens over it and Lantern Setup.

// A chip being rebound takes the next key with its modifiers, which run nothing; Escape stops it, and stops the delete question.
function b32 Prog_RebindInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if ((!state->settings.hotkeyKind && !state->settings.hotkeyAsking) || event->kind != PlatformEventKind_KeyDown) return false;
    b32 modifier = event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
    if (event->key == Key_Escape) {
        Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, order);
    } else if (!modifier && !state->settings.hotkeyAsking && !event->isRepeat && Prog_KeyBinds((Prog_CommandKind)state->settings.hotkeyKind, event->mods)) {
        Prog_Command *bind = Prog_QueueCommand(state, Prog_CommandKind_HotkeyBind, state->settings.hotkeyKind, 0, order);
        bind->target = state->settings.hotkeySlot;
        bind->pressCount = event->key;
        bind->mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
        // Only one key binds, however many come in this batch.
        state->settings.hotkeyKind = Prog_CommandKind_None;
    }
    if (!modifier) state->swallowText = true;
    return true;
}

// Lantern Setup takes the keyboard while it shows, and Escape goes back to the panels.
function b32 Prog_SetupInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->setup.open || !Prog_IsKeyboard(event)) return false;
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_SetupBack, 0, 0, order);
    return true;
}

// The schemes' dropdown takes the keyboard: Up and Down move its highlight, Enter shows that scheme and Escape closes it.
function b32 Prog_SchemesInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->settings.schemesOpen || !Prog_IsKeyboard(event)) return false;
    u32 count = 0;
    Prog_OptionChoices(state, (Prog_Option)(state->settings.schemesOpen - 1), &state->frameArena, &count);
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->settings.schemesOpen = 0;
    else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_SchemesPick, state->settings.schemesHighlight, 0, order);
    // Up and Down go by the order shown; Prog_ChoiceAt is its own inverse.
    else if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Up || event->key == Key_Down) && count) {
        Prog_Option option = (Prog_Option)(state->settings.schemesOpen - 1);
        u32 place = Prog_ChoiceAt(option, state->settings.schemesHighlight);
        state->settings.schemesHighlight = Prog_ChoiceAt(option, (place + (event->key == Key_Up ? count - 1 : 1)) % count);
    }
    return true;
}

// A color group's hex box being typed in takes hex digits, six at most; Enter or a press anywhere sets the color, and Escape leaves it.
function b32 Prog_HexInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (state->settings.hexOption && !state->browser.settingsTab.shown) state->settings.hexOption = 0;
    if (state->settings.hexOption && event->kind == PlatformEventKind_MouseDown) Prog_EndHexEdit(state, true);
    if (!state->settings.hexOption || !Prog_IsKeyboard(event)) return false;
    Prog_TextEdit *hex = &state->settings.hexEdit;
    if (event->kind == PlatformEventKind_Text) {
        rune c = event->codepoint;
        u32 selected = hex->cursor > hex->anchor ? hex->cursor - hex->anchor : hex->anchor - hex->cursor;
        b32 digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
        if (digit && hex->length - selected < 6) Prog_EditInsert(hex, c >= 'a' ? c - 32 : c);
    } else if (event->key == Key_Escape || event->key == Key_Enter) {
        Prog_EndHexEdit(state, event->key == Key_Enter);
        state->swallowText = true;
    } else {
        Prog_EditKey(state, hex, event);
    }
    return true;
}

// A slider being typed in takes the keyboard; Enter or a press anywhere sets it to what was typed, worked out, and Escape leaves it.
// Enter on what does not read keeps it typing, outlined; a press elsewhere then leaves it.
function b32 Prog_SliderInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (state->settings.sliderOption && !state->browser.settingsTab.shown) Prog_EndSliderEdit(state, false);
    if (state->settings.sliderOption && event->kind == PlatformEventKind_MouseDown && !Prog_EndSliderEdit(state, true)) Prog_EndSliderEdit(state, false);
    if (!state->settings.sliderOption || !Prog_IsKeyboard(event)) return false;
    Prog_TextEdit *typed = &state->settings.sliderEdit;
    if (event->kind == PlatformEventKind_Text) {
        if (typed->length < 64) Prog_EditInsert(typed, event->codepoint);
        state->settings.sliderInvalid = false;
    } else if (event->key == Key_Escape || event->key == Key_Enter) {
        Prog_EndSliderEdit(state, event->key == Key_Enter);
        state->swallowText = true;
    } else {
        u32 version = typed->version;
        Prog_EditKey(state, typed, event);
        if (typed->version != version) state->settings.sliderInvalid = false;
    }
    return true;
}

// The color picker takes the keyboard: a number box being typed in takes digits, or the hex box hex digits, and changes the color as
// they come; Tab goes to the next box, and Enter or Escape stop typing. Otherwise Enter keeps the color and Escape puts it back.
function b32 Prog_ColorPickerInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->settings.colorPicking || !Prog_IsKeyboard(event)) return false;
    if (state->settings.pickerField) {
        b32 hex = state->settings.pickerField == 7;
        if (event->kind == PlatformEventKind_Text) {
            rune c = event->codepoint;
            b32 digit = (c >= '0' && c <= '9') || (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
            u32 selected = state->settings.pickerEdit.cursor > state->settings.pickerEdit.anchor ? state->settings.pickerEdit.cursor - state->settings.pickerEdit.anchor : state->settings.pickerEdit.anchor - state->settings.pickerEdit.cursor;
            if (digit && state->settings.pickerEdit.length - selected < (hex ? 6u : 3u)) {
                Prog_EditInsert(&state->settings.pickerEdit, hex && c >= 'a' ? c - 32 : c);
                Prog_PickerTyped(state);
            }
        } else if (event->key == Key_Tab) {
            Prog_QueueCommand(state, Prog_CommandKind_ColorPickerEdit, (u64)(state->settings.pickerField % 7 + 1), 0, order);
        } else if (event->key == Key_Escape || event->key == Key_Enter) {
            state->settings.pickerField = 0;
            state->swallowText = true;
        } else if (Prog_EditKey(state, &state->settings.pickerEdit, event)) {
            Prog_PickerTyped(state);
        }
        return true;
    }
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerCancel, 0, 0, order);
    if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerClose, 0, 0, order);
    return true;
}

// The Settings screen takes the keyboard while it shows, and the wheel over its page. Typing goes into its search box, which Ctrl+F or /
// also starts; Up and Down go through what it finds, Enter goes to one, and Escape clears the box, then leaves it, then goes back to the
// panels. Left and Right go through its pages, Page Up, Page Down, Home and End scroll it, Backspace sets the option under the pointer back
// to its default, and the window's own hotkeys work, as the palette's, the sidebar's and the tabs'.
function b32 Prog_SettingsInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->browser.settingsTab.shown) return false;
    UI_Vec2 at = { event->x, event->y };
    if (event->kind == PlatformEventKind_MouseDown && state->settings.typing && !UI_Contains(state->settings.searchRect, at)) state->settings.typing = false;
    f32 page = MaxF32(0, state->settings.pageRect.y1 - state->settings.pageRect.y0), notch = floorf(120.0f * (state->icons.scale > 0 ? state->icons.scale : 1.0f));
    if (event->kind == PlatformEventKind_MouseWheel && UI_Contains(state->settings.pageRect, at) && !(event->mods & KeyMod_Control)) {
        // A slider under the pointer takes the wheel.
        UI_Block *hot = UI ? UI_Find(UI->hotKey) : NULL;
        if (hot && FlagExists(hot->flags, UI_Flag_TakesWheel) && !FlagExists(hot->flags, UI_Flag_Floating)) return true;
        f32 turn = state->options.reverseScroll ? -1.0f : 1.0f;
        state->settings.scroll = UI_Clamp(state->settings.scroll - event->wheelY * turn * notch, 0, state->settings.scrollMax);
        return true;
    }
    // The list that Ctrl with the wheel zooms is out of sight.
    if (event->kind == PlatformEventKind_MouseWheel && (event->mods & KeyMod_Control)) return true;
    if (event->kind == PlatformEventKind_Text) {
        // A key that ran something types nothing; / starts typing as Sonora's does, and other text types into the box.
        if (!state->settings.typing) {
            state->settings.typing = true;
            Prog_CloseDropdowns(state);
            if (event->codepoint == '/') return true;
        }
        Prog_EditInsert(&state->settings.search, event->codepoint);
        state->settings.highlight = 0;
        return true;
    }
    if (event->kind == PlatformEventKind_KeyDown) {
        KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
        b32 modifier = event->key == Key_None || event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
        if (modifier) return true;
        if (event->key == Key_F && held == KeyMod_Control) {
            state->settings.typing = true;
            state->settings.search.anchor = 0;
            state->settings.search.cursor = state->settings.search.length;
            state->swallowText = true;
            return true;
        }
        if (state->settings.typing) {
            u32 found[6];
            u32 count = Prog_SettingsFind(state, found, CArrayCount(found));
            if (event->key == Key_Escape) {
                if (state->settings.search.length) state->settings.search = (Prog_TextEdit){0};
                else state->settings.typing = false;
                state->swallowText = true;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (state->settings.highlight < count) Prog_QueueCommand(state, Prog_CommandKind_SettingsGo, found[state->settings.highlight], 0, order);
                state->swallowText = true;
            } else if ((event->key == Key_Up || Prog_ListCursorKey(state, event) < 0) && count) {
                state->settings.highlight = (state->settings.highlight + count - 1) % count;
            } else if ((event->key == Key_Down || Prog_ListCursorKey(state, event) > 0) && count) {
                state->settings.highlight = (state->settings.highlight + 1) % count;
            } else {
                // The window's hotkeys with Ctrl or Alt, as Ctrl+Comma's, work while it types; the rest edit the box.
                const Prog_Hotkey *window = (held & (KeyMod_Control | KeyMod_Alt)) ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held) : NULL;
                if (window && Prog_SettingsHotkey(window->command) && !Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, held)) {
                    if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
                    state->swallowText = true;
                } else if (Prog_EditKey(state, &state->settings.search, event)) {
                    state->settings.highlight = 0;
                }
            }
            return true;
        }
        if (event->key == Key_Escape) {
            if (state->settings.search.length) state->settings.search = (Prog_TextEdit){0};
            else Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, order);
            state->swallowText = true;
            return true;
        }
        if (event->key == Key_Backspace && !held) {
            if (state->settings.optionHovered) Prog_QueueCommand(state, Prog_CommandKind_OptionRestore, state->settings.optionHovered - 1u, 0, order);
            return true;
        }
        if (!held && (event->key == Key_Left || event->key == Key_Right)) {
            u32 tab = (state->settings.tab + (event->key == Key_Left ? Prog_SettingsTab_Count - 1 : 1)) % Prog_SettingsTab_Count;
            Prog_QueueCommand(state, Prog_CommandKind_SettingsTab, tab, 0, order);
            return true;
        }
        if (!held && (event->key == Key_PageUp || event->key == Key_PageDown || event->key == Key_Home || event->key == Key_End || event->key == Key_Up || event->key == Key_Down)) {
            f32 step = event->key == Key_PageUp ? -page * 0.9f : event->key == Key_PageDown ? page * 0.9f : event->key == Key_Up ? -notch / 3 : event->key == Key_Down ? notch / 3 : 0;
            f32 to = event->key == Key_Home ? 0 : event->key == Key_End ? state->settings.scrollMax : state->settings.scroll + step;
            state->settings.scroll = UI_Clamp(to, 0, state->settings.scrollMax);
            return true;
        }
        const Prog_Hotkey *window = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
        if (window && Prog_SettingsHotkey(window->command)) {
            if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
            state->swallowText = true;
        }
        return true;
    }
    // Presses, and the wheel elsewhere, go on to what is beside the page.
    return false;
}

// The hotkeys: parsed, matched with what is pressed, and shown as people write them.

// Key names as Commands.txt and the settings spell them, and the ones chips show, with symbols for punctuation.
global const char *Prog_KeyNames[Key_Count] = {
    [Key_Escape] = "Escape", [Key_Enter] = "Enter", [Key_Tab] = "Tab", [Key_Backspace] = "Backspace", [Key_Delete] = "Delete", [Key_Insert] = "Insert",
    [Key_Space] = "Space", [Key_Left] = "Left", [Key_Right] = "Right", [Key_Up] = "Up", [Key_Down] = "Down", [Key_Home] = "Home", [Key_End] = "End",
    [Key_PageUp] = "PageUp", [Key_PageDown] = "PageDown", [Key_ContextMenu] = "ContextMenu", [Key_Comma] = "Comma",
    [Key_Equals] = "Equals", [Key_Minus] = "Minus", [Key_Slash] = "Slash", [Key_MouseX1] = "MouseX1", [Key_MouseX2] = "MouseX2",
    [Key_Keypad0] = "Keypad0", [Key_Keypad1] = "Keypad1", [Key_Keypad2] = "Keypad2", [Key_Keypad3] = "Keypad3", [Key_Keypad4] = "Keypad4",
    [Key_Keypad5] = "Keypad5", [Key_Keypad6] = "Keypad6", [Key_Keypad7] = "Keypad7", [Key_Keypad8] = "Keypad8", [Key_Keypad9] = "Keypad9",
};
global const char *Prog_KeyShortNames[Key_Count] = {
    [Key_Escape] = "Escape", [Key_Enter] = "Enter", [Key_Tab] = "Tab", [Key_Backspace] = "Backspace", [Key_Delete] = "Delete", [Key_Insert] = "Insert",
    [Key_Space] = "Space", [Key_Left] = "Left", [Key_Right] = "Right", [Key_Up] = "Up", [Key_Down] = "Down", [Key_Home] = "Home", [Key_End] = "End",
    [Key_PageUp] = "PageUp", [Key_PageDown] = "PageDown", [Key_ContextMenu] = "Menu", [Key_Comma] = ",",
    [Key_Equals] = "=", [Key_Minus] = "-", [Key_Slash] = "/", [Key_MouseX1] = "MouseX1", [Key_MouseX2] = "MouseX2",
    [Key_Keypad0] = "Keypad0", [Key_Keypad1] = "Keypad1", [Key_Keypad2] = "Keypad2", [Key_Keypad3] = "Keypad3", [Key_Keypad4] = "Keypad4",
    [Key_Keypad5] = "Keypad5", [Key_Keypad6] = "Keypad6", [Key_Keypad7] = "Keypad7", [Key_Keypad8] = "Keypad8", [Key_Keypad9] = "Keypad9",
};

// The hotkey in `scope` that `key` with `mods` runs after `lead`, or Key_None for a key on its own: the settings' own first, then the defaults of the
// commands they leave alone.
function const Prog_Hotkey *Prog_FindHotkey(const Prog_State *state, Prog_HotkeyScope scope, Key lead, Key key, KeyMods mods)
{
    for (u64 i = 0; i < state->hotkeys.userCount + CArrayCount(Prog_DefaultHotkeys); ++i) {
        b32 user = i < state->hotkeys.userCount;
        const Prog_Hotkey *hotkey = user ? &state->hotkeys.user[i] : &Prog_DefaultHotkeys[i - state->hotkeys.userCount];
        if (hotkey->key == key && hotkey->mods == mods && hotkey->lead == lead && Prog_Commands[hotkey->command].scope == scope && (user || !state->hotkeys.overridden[hotkey->command])) {
            return hotkey;
        }
    }
    return NULL;
}

// Whether `key` starts a sequence in `scope`, such as the first G of "G G".
function b32 Prog_HotkeyLeads(const Prog_State *state, Prog_HotkeyScope scope, Key key)
{
    for (u64 i = 0; i < state->hotkeys.userCount + CArrayCount(Prog_DefaultHotkeys); ++i) {
        b32 user = i < state->hotkeys.userCount;
        const Prog_Hotkey *hotkey = user ? &state->hotkeys.user[i] : &Prog_DefaultHotkeys[i - state->hotkeys.userCount];
        if (hotkey->lead == key && Prog_Commands[hotkey->command].scope == scope && (user || !state->hotkeys.overridden[hotkey->command])) return true;
    }
    return false;
}

// A key that types a character, without modifiers but Shift: letters, digits and punctuation. Space and '/' are left out, since their
// hotkeys run however Character Key Action is set.
function b32 Prog_IsCharacterKey(Key key, KeyMods mods)
{
    b32 typed = (key >= Key_A && key <= Key_Z) || (key >= Key_0 && key <= Key_9) || (key >= Key_Keypad0 && key <= Key_Keypad9) ||
                key == Key_Comma || key == Key_Equals || key == Key_Minus;
    return typed && !(mods & ~(KeyMods)KeyMod_Shift);
}

// "Ctrl+Shift+S", modifiers in any order and case, or a sequence of two keys such as "G G"; false when it names no key.
function b32 Prog_ParseHotkey(String text, Prog_Hotkey *hotkey)
{
    hotkey->key = hotkey->lead = Key_None;
    hotkey->mods = 0;
    while (text.length && text.value[0] == ' ') text = StrFrom(text, 1);
    while (text.length && text.value[text.length - 1] == ' ') --text.length;
    // A space between two keys, rather than beside a '+', splits a sequence.
    for (u64 i = 1; i + 1 < text.length; ++i) {
        if (text.value[i] != ' ' || text.value[i - 1] == '+' || text.value[i - 1] == ' ' || text.value[i + 1] == '+' || text.value[i + 1] == ' ') continue;
        Prog_Hotkey lead = {0};
        if (!Prog_ParseHotkey(StrFromTo(text, 0, (i64)i), &lead) || lead.mods || lead.lead) return false;
        b32 parsed = Prog_ParseHotkey(StrFrom(text, i + 1), hotkey);
        hotkey->lead = lead.key;
        return parsed && !hotkey->mods;
    }
    Key *key = &hotkey->key;
    KeyMods *mods = &hotkey->mods;
    for (u64 at = 0; at <= text.length;) {
        Index plus = StrIndexChar(StrFrom(text, at), '+', SSF_CountOnFail);
        String part = StrFromTo(text, at, (i64)(at + plus.value));
        while (part.length && part.value[0] == ' ') part = StrFrom(part, 1);
        while (part.length && part.value[part.length - 1] == ' ') --part.length;
        at += plus.value + 1;
        b32 last = at > text.length;
        if (!part.length) return false;
        if (!last) {
            if (Prog_EqualFolded(part, S("Ctrl")) || Prog_EqualFolded(part, S("Control"))) *mods |= KeyMod_Control;
            else if (Prog_EqualFolded(part, S("Shift"))) *mods |= KeyMod_Shift;
            else if (Prog_EqualFolded(part, S("Alt"))) *mods |= KeyMod_Alt;
            else if (Prog_EqualFolded(part, S("Super")) || Prog_EqualFolded(part, S("Win")) || Prog_EqualFolded(part, S("Meta"))) *mods |= KeyMod_Super;
            else return false;
            continue;
        }
        u8 c = Prog_FoldAscii((u8)part.value[0]);
        if (part.length == 1 && c >= 'a' && c <= 'z') *key = (Key)(Key_A + (c - 'a'));
        else if (part.length == 1 && c >= '0' && c <= '9') *key = (Key)(Key_0 + (c - '0'));
        else if (part.length >= 2 && c == 'f' && part.value[1] >= '1' && part.value[1] <= '9') {
            u32 number = (u32)(part.value[1] - '0');
            if (part.length == 3 && part.value[2] >= '0' && part.value[2] <= '9') number = number * 10 + (u32)(part.value[2] - '0');
            if (part.length <= 3 && number >= 1 && number <= 12) *key = (Key)(Key_F1 + number - 1);
        } else {
            for (u32 k = 0; k < Key_Count && *key == Key_None; ++k) {
                if ((Prog_KeyNames[k] && Prog_EqualFolded(part, StrFromCStr(Prog_KeyNames[k]))) || (Prog_KeyShortNames[k] && Prog_EqualFolded(part, StrFromCStr(Prog_KeyShortNames[k])))) *key = (Key)k;
            }
        }
    }
    return *key != Key_None;
}

// A key's name: "A", "F5", and the symbols such as "," and "=" for showing, or the names Settings.conf reads back, such as "Comma" and "Equals".
function String Prog__KeyName(Arena *arena, Key key, b32 spelled)
{
    if (key >= Key_A && key <= Key_Z) return StrFormat(arena, "%c", 'A' + (i32)(key - Key_A));
    if (key >= Key_0 && key <= Key_9) return StrFormat(arena, "%c", '0' + (i32)(key - Key_0));
    if (key >= Key_F1 && key <= Key_F12) return StrFormat(arena, "F%u", (u32)(key - Key_F1) + 1);
    const char *name = key < Key_Count ? (spelled ? Prog_KeyNames : Prog_KeyShortNames)[key] : NULL;
    return name ? StrFromCStr(name) : (String){0};
}

// "Ctrl+Shift+S", or "G G" for a sequence; empty for a key without a name.
function String Prog_HotkeyString(Arena *arena, const Prog_Hotkey *hotkey, b32 spelled)
{
    String name = Prog__KeyName(arena, hotkey->key, spelled), lead = Prog__KeyName(arena, hotkey->lead, spelled);
    if (!name.length) return name;
    b32 super = (hotkey->mods & KeyMod_Super) != 0;
    return StrFormat(arena, "%S%s%S%s%s%s%s%S", lead, lead.length ? " " : "", super ? spelled ? NoTr("Super") : P_SuperKeyName() : (String){0}, super ? "+" : "",
                     (hotkey->mods & KeyMod_Control) ? "Ctrl+" : "", (hotkey->mods & KeyMod_Alt) ? "Alt+" : "", (hotkey->mods & KeyMod_Shift) ? "Shift+" : "", name);
}

// The hotkeys `kind` has, up to `max` of them, in the order they are looked up: the settings' own, or else its defaults; returns how many.
function u32 Prog_CommandHotkeys(const Prog_State *state, Prog_CommandKind kind, const Prog_Hotkey **out, u32 max)
{
    u32 count = 0;
    for (u64 i = 0; i < state->hotkeys.userCount + CArrayCount(Prog_DefaultHotkeys) && count < max; ++i) {
        b32 user = i < state->hotkeys.userCount;
        const Prog_Hotkey *hotkey = user ? &state->hotkeys.user[i] : &Prog_DefaultHotkeys[i - state->hotkeys.userCount];
        if (hotkey->command == kind && (user || !state->hotkeys.overridden[kind])) out[count++] = hotkey;
    }
    return count;
}

// Whether `key` with `mods` can be taken from every other program: a key they would miss, as a letter or F5 alone, cannot.
function b32 Prog_GlobalKeyFits(KeyMods mods) { return (mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Super)) != 0; }

// Whether `hotkey` does nothing now, being a character key that types while Character Key Action is not Trigger Hotkey, or one no program can
// take from the others.
function b32 Prog_HotkeyIdle(const Prog_State *state, const Prog_Hotkey *hotkey)
{
    if (Prog_Commands[hotkey->command].scope == Prog_HotkeyScope_Global) return !Prog_GlobalKeyFits(hotkey->mods) || hotkey->lead;
    b32 character = Prog_IsCharacterKey(hotkey->key, hotkey->mods) || Prog_IsCharacterKey(hotkey->lead, 0);
    return character && Prog_Commands[hotkey->command].scope == Prog_HotkeyScope_Browser && state->options.characterKeys != Prog_CharacterKeys_TriggerHotkey;
}

// Every hotkey of `kind` as "Ctrl+Shift+S", up to `max` of them, in the order they are looked up, and into `idle`, when given, whether each
// does nothing now; returns how many.
function u32 Prog_HotkeyTexts(Arena *arena, const Prog_State *state, Prog_CommandKind kind, String *out, b8 *idle, u32 max)
{
    const Prog_Hotkey *hotkeys[16];
    u32 found = Prog_CommandHotkeys(state, kind, hotkeys, Min(max, (u32)CArrayCount(hotkeys))), count = 0;
    for (u32 i = 0; i < found; ++i) {
        String text = Prog_HotkeyString(arena, hotkeys[i], false);
        if (!text.length) continue;
        if (idle) idle[count] = (b8)Prog_HotkeyIdle(state, hotkeys[i]);
        out[count++] = text;
    }
    return count;
}

// `hotkeys` as a hotkey.<Command> line of Settings.conf takes them, "Ctrl+Comma, F6", or "none".
function String Prog_HotkeyListSetting(Arena *arena, const Prog_Hotkey *hotkeys, u32 count)
{
    StrBuilder out = {0};
    for (u32 i = 0; i < count; ++i) {
        String text = Prog_HotkeyString(arena, &hotkeys[i], true);
        if (!text.length) continue;
        if (out.buffer.length) StrBuildStr(arena, &out, S(", "));
        StrBuildStr(arena, &out, text);
    }
    return out.buffer.length ? out.buffer : S("none");
}

function String Prog_HotkeysSetting(Arena *arena, const Prog_State *state, Prog_CommandKind kind)
{
    const Prog_Hotkey *found[16];
    Prog_Hotkey hotkeys[16];
    u32 count = Prog_CommandHotkeys(state, kind, found, CArrayCount(found));
    for (u32 i = 0; i < count; ++i) hotkeys[i] = *found[i];
    return Prog_HotkeyListSetting(arena, hotkeys, count);
}

// `kind`'s default hotkeys, up to `max` of them, in Commands.txt's order; returns how many.
function u32 Prog_DefaultHotkeysOf(Prog_CommandKind kind, Prog_Hotkey *out, u32 max)
{
    u32 count = 0;
    for (u64 i = 0; i < CArrayCount(Prog_DefaultHotkeys) && count < max; ++i) {
        if (Prog_DefaultHotkeys[i].command == kind) out[count++] = Prog_DefaultHotkeys[i];
    }
    return count;
}

// Whether `kind`'s hotkeys differ from its defaults, which the palette's reset button brings back.
function b32 Prog_HotkeysChanged(const Prog_State *state, Prog_CommandKind kind)
{
    if (!state->hotkeys.overridden[kind]) return false;
    const Prog_Hotkey *now[16];
    Prog_Hotkey defaults[16];
    u32 count = Prog_CommandHotkeys(state, kind, now, CArrayCount(now)), expected = Prog_DefaultHotkeysOf(kind, defaults, CArrayCount(defaults));
    if (count != expected) return true;
    for (u32 i = 0; i < count; ++i) {
        if (now[i]->key != defaults[i].key || now[i]->mods != defaults[i].mods || now[i]->lead != defaults[i].lead) return true;
    }
    return false;
}

// Whether another command has `hotkey`'s key where it works, so that one of them never runs from it.
function b32 Prog_HotkeyConflicts(const Prog_State *state, const Prog_Hotkey *hotkey)
{
    for (u64 i = 0; i < state->hotkeys.userCount + CArrayCount(Prog_DefaultHotkeys); ++i) {
        b32 user = i < state->hotkeys.userCount;
        const Prog_Hotkey *other = user ? &state->hotkeys.user[i] : &Prog_DefaultHotkeys[i - state->hotkeys.userCount];
        if (other->command == hotkey->command || (!user && state->hotkeys.overridden[other->command])) continue;
        if (other->key == hotkey->key && other->mods == hotkey->mods && other->lead == hotkey->lead &&
            Prog_Commands[other->command].scope == Prog_Commands[hotkey->command].scope) {
            return true;
        }
    }
    return false;
}

// Whether a key with `mods` can be a hotkey of `kind`, whose chip waits for another when it cannot.
function b32 Prog_KeyBinds(Prog_CommandKind kind, KeyMods mods) { return Prog_Commands[kind].scope != Prog_HotkeyScope_Global || Prog_GlobalKeyFits(mods); }

// Whether another program has hotkey `slot` of `kind`, a global one.
function b32 Prog_HotkeyTaken(const Prog_State *state, Prog_CommandKind kind, u32 slot)
{
    return kind == Prog_CommandKind_GoToAnywhere && slot < PlatformHotkeySlots && (state->hotkeys.globalKeysTaken & (1u << slot));
}

// The main window holds Go To From Any Program's hotkeys, but while a chip is being rebound, whose key they would take.
function void Prog_HoldGlobalKeys(Prog_State *state)
{
    const Prog_Hotkey *hotkeys[PlatformHotkeySlots];
    u32 count = state->window.separateWindow || state->settings.hotkeyKind || !PlatformHasPanel() ? 0 : Prog_CommandHotkeys(state, Prog_CommandKind_GoToAnywhere, hotkeys, CArrayCount(hotkeys));
    u64 held = 0;
    for (u32 i = 0; i < count; ++i) held = (held * 1024 + hotkeys[i]->key) * 16 + hotkeys[i]->mods + 1;
    if (held == state->hotkeys.globalKeys) return;
    state->hotkeys.globalKeys = held;
    state->hotkeys.globalKeysTaken = 0;
    PlatformHotkeysRelease();
    for (u32 i = 0; i < count; ++i) {
        if (!Prog_HotkeyIdle(state, hotkeys[i]) && !PlatformHotkeyHold(i, hotkeys[i]->key, hotkeys[i]->mods)) state->hotkeys.globalKeysTaken |= 1u << i;
    }
}

// The chips of `kind`'s hotkeys, up to `max` of them: the one being rebound as "Press A Key", and a new one after them while one is being added.
// Returns how many.
function u32 Prog_HotkeyChips(Arena *arena, const Prog_State *state, Prog_CommandKind kind, Prog_HotkeyChip *out, u32 max)
{
    const Prog_Hotkey *hotkeys[16];
    u32 found = Prog_CommandHotkeys(state, kind, hotkeys, CArrayCount(hotkeys)), count = 0;
    b32 recording = kind && state->settings.hotkeyKind == kind && !state->settings.hotkeyAsking;
    for (u32 i = 0; i < found && count < max; ++i) {
        String text = Prog_HotkeyString(arena, hotkeys[i], false);
        if (!text.length) continue;
        b32 here = recording && state->settings.hotkeySlot == i;
        out[count++] = (Prog_HotkeyChip){ .text = here ? Tr("Press A Key") : text, .slot = (u8)i, .recording = (b8)here,
                                          .idle = (b8)(!here && Prog_HotkeyIdle(state, hotkeys[i])), .conflict = (b8)(!here && (Prog_HotkeyConflicts(state, hotkeys[i]) || Prog_HotkeyTaken(state, kind, i))) };
    }
    if (recording && state->settings.hotkeySlot >= found && count < max) out[count++] = (Prog_HotkeyChip){ .text = Tr("Press A Key"), .slot = state->settings.hotkeySlot, .recording = true, .adds = true };
    return count;
}

function String Prog_HotkeyText(Arena *arena, const Prog_State *state, Prog_CommandKind kind)
{
    String result = {0};
    Prog_HotkeyTexts(arena, state, kind, &result, NULL, 1);
    return result;
}

// The commands that work over the Settings screen, from their hotkeys and the palette: the window's own, rather than the panels' it hides.
function b32 Prog_SettingsHotkey(Prog_CommandKind kind)
{
    switch (kind) {
        case Prog_CommandKind_OpenOptions: case Prog_CommandKind_CommandPalette: case Prog_CommandKind_QuickCommandsOpen: case Prog_CommandKind_ToggleQuickAccess:
        case Prog_CommandKind_NewWindow: case Prog_CommandKind_WindowClose: case Prog_CommandKind_WindowMinimize: case Prog_CommandKind_ToggleFullscreen:
        case Prog_CommandKind_IncreaseFontSize: case Prog_CommandKind_DecreaseFontSize: case Prog_CommandKind_ResetFontSize: case Prog_CommandKind_OpenSettings:
        case Prog_CommandKind_TabNew: case Prog_CommandKind_GoTo: case Prog_CommandKind_TabList: case Prog_CommandKind_TabMenu: case Prog_CommandKind_TabReopen:
        case Prog_CommandKind_TabCloseOthers: case Prog_CommandKind_TabCloseLeftTabs: case Prog_CommandKind_TabCloseRightTabs: case Prog_CommandKind_TabCloseAll:
        case Prog_CommandKind_TabClose: case Prog_CommandKind_TabShiftLeft: case Prog_CommandKind_TabShiftRight: case Prog_CommandKind_TabSelectNext:
        case Prog_CommandKind_TabSelectPrev: case Prog_CommandKind_TabSelectLast: case Prog_CommandKind_TabSelect1: case Prog_CommandKind_TabSelect2:
        case Prog_CommandKind_TabSelect3: case Prog_CommandKind_TabSelect4: case Prog_CommandKind_TabSelect5: case Prog_CommandKind_TabSelect6:
        case Prog_CommandKind_TabSelect7: case Prog_CommandKind_TabSelect8:
            return true;
        default: return false;
    }
}

// Leaves every command its default hotkeys.
function void Prog_ForgetHotkeys(Prog_State *state)
{
    state->hotkeys.userCount = 0;
    MemZero(state->hotkeys.overridden, sizeof(state->hotkeys.overridden));
}

// The command's default hotkeys give way to those Prog_AddHotkey gives it, or to none.
function void Prog_ReplaceHotkeys(Prog_State *state, Prog_CommandKind kind) { state->hotkeys.overridden[kind] = true; }

function void Prog_AddHotkey(Prog_State *state, Prog_Hotkey hotkey)
{
    if (state->hotkeys.userCount < CArrayCount(state->hotkeys.user)) state->hotkeys.user[state->hotkeys.userCount++] = hotkey;
}

// Runs the browser's hotkey that the press `event` is, which then types nothing. A character key types unless Character Key Action runs its hotkey.
// A sequence such as "G G" runs on its second key; a key that only starts one waits for the next.
function void Prog_PressHotkey(Prog_State *state, const PlatformEvent *event, u64 order)
{
    KeyMods mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
    Key lead = state->hotkeys.lead;
    state->hotkeys.lead = Key_None;
    if (state->options.characterKeys != Prog_CharacterKeys_TriggerHotkey && Prog_IsCharacterKey(event->key, mods)) return;
    const Prog_Hotkey *hotkey = lead && !event->isRepeat ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, lead, event->key, mods) : NULL;
    if (!hotkey) hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, mods);
    if (!hotkey && !mods && !event->isRepeat && Prog_HotkeyLeads(state, Prog_HotkeyScope_Browser, event->key)) {
        state->hotkeys.lead = event->key;
        state->swallowText = true;
        return;
    }
    if (!hotkey) return;
    state->swallowText = true;
    if (!event->isRepeat || !Prog_Commands[hotkey->command].noRepeat) Prog_QueueCommand(state, hotkey->command, 0, 0, order)->mods = event->mods;
}

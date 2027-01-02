// The chips of a command's hotkeys, and the question when one is taken.

// How wide Prog_HotkeyChipButton draws `chip`.
function f32 Prog_HotkeyChipWidth(const Prog_HotkeyChip *chip, const Prog_Metrics *m)
{
    f32 pad = floorf(6.0f * m->scale + 0.5f), height = Prog_ChipHeight(m);
    return MaxF32(ceilf(R_TextWidth(m->detail, chip->text)) + 2 * pad, height) + (chip->recording && !chip->adds ? height : 0);
}

// The commands other than `kind` that hotkey `slot` of `kind` also runs, a line each, after the words that say so.
function String Prog__ConflictText(Arena *arena, const Prog_State *state, Prog_CommandKind kind, u32 slot)
{
    const Prog_Hotkey *hotkeys[16];
    u32 count = Prog_CommandHotkeys(state, kind, hotkeys, CArrayCount(hotkeys));
    StrBuilder out = {0};
    StrBuildStr(arena, &out, Tr("Conflicts with commands:"));
    if (slot >= count) return out.buffer;
    if (Prog_HotkeyTaken(state, kind, slot)) return Tr("Another program has this key.");
    const Prog_Hotkey *hotkey = hotkeys[slot];
    for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
        if (k == (u32)kind || Prog_Commands[k].scope != Prog_Commands[kind].scope) continue;
        const Prog_Hotkey *others[16];
        u32 found = Prog_CommandHotkeys(state, (Prog_CommandKind)k, others, CArrayCount(others));
        for (u32 i = 0; i < found; ++i) {
            if (others[i]->key != hotkey->key || others[i]->mods != hotkey->mods || others[i]->lead != hotkey->lead) continue;
            StrBuildChar(arena, &out, '\n');
            StrBuildStr(arena, &out, Prog_Commands[k].label.length ? Prog_CommandLabel((Prog_CommandKind)k) : Prog_Commands[k].name);
            break;
        }
    }
    return out.buffer;
}

// A chip of `kind`'s hotkeys, as Prog_Chip draws one, that a click rebinds: in the danger color while another command has its key, and dim while
// it does nothing; while it is recording, "Press A Key" edged in the danger color with a button that deletes the hotkey, or for a new one edged
// in the accent. `identity` tells apart the rows that show the same command's chips.
function void Prog_HotkeyChipButton(Prog_State *state, String identity, Prog_CommandKind kind, const Prog_HotkeyChip *chip, f32 slotHeight, b32 lit, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 height = Prog_ChipHeight(m), radius = floorf(5.0f * m->scale + 0.5f);
    b32 mouse = chip->slot == UINT8_MAX, cross = chip->recording && !chip->adds;
    if (kind == state->settings.hotkeyKind && chip->slot == state->settings.hotkeySlot) state->settings.hotkeyChipShown = true;
    UI_SetNextPrefWidth(UI_Pixels(Prog_HotkeyChipWidth(chip, m)));
    UI_SetNextPrefHeight(UI_Pixels(slotHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) {
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Hotkey/%S/%u/%u", identity, (u32)kind, (u32)chip->slot));
        b32 hot = !mouse && UI->hotKey == key;
        f32 over = Prog_Lit(UI_KeyFromStr(key, S("Hover")), hot, Prog_Motion_Hover);
        R_Color background = chip->conflict ? Prog_Fade(theme->danger, 0.2f) : Prog_Ink(Prog_Ink_Well + 0.07f * over);
        R_Color border = cross || chip->conflict ? theme->danger : chip->adds ? theme->accent : (R_Color){0};
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness(MaxF32(1, floorf(m->scale + 0.5f)));
        // A key that does nothing now is faded, its tip saying why, rather than edged as an error.
        if (chip->idle && !hot && !chip->recording) UI_SetNextOpacity(0.45f);
        UI_SetNextColors((UI_Colors){ .background = background, .border = border });
        UI_Block *face = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | (border.a > 0 ? UI_Flag_DrawBorder : 0) | UI_Flag_Clip | (mouse ? 0 : UI_Flag_LeftMouseClickable));
        UI_Interaction interaction = UI_InteractionFromBlock(face);
        if (interaction.clicked && !chip->recording) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, (u64)kind, 0, interaction.clickOrder)->target = chip->slot;
        UI_Parent(face) {
            UI_SetNextFont(m->detail);
            Prog_Label(chip->text, UI_Flex(), height, 0, lit || hot || chip->conflict || chip->recording ? theme->text : theme->textDim, 0.5f);
            if (cross) {
                UI_Key crossKey = UI_KeyFromStr(key, S("Delete"));
                R_Color fill = theme->danger;
                if (UI->hotKey != crossKey) fill.a *= 0.85f;
                UI_SetNextPrefWidth(UI_Pixels(height));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextCornerRadius(radius);
                UI_SetNextShape(R_Shape_SquareTopLeft | R_Shape_SquareBottomLeft);
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = fill, .text = Prog_InkOn(theme->danger) });
                UI_SetNextText(Icon_X);
                UI_Block *remove = UI_AddBlockFromKey(crossKey, UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
                UI_Interaction removing = UI_InteractionFromBlock(remove);
                if (removing.clicked) {
                    Prog_Command *ask = Prog_QueueCommand(state, Prog_CommandKind_HotkeyDeleteAsk, (u64)kind, 0, removing.clickOrder);
                    ask->target = chip->slot;
                    ask->at = (UI_Vec2){ remove->rect.x0, remove->rect.y1 + floorf(4.0f * m->scale + 0.5f) };
                }
                Prog_PopupTooltip(state, Tr("Delete hotkey."));
            }
        }
        String tip = mouse ? Tr("Mouse hotkeys cannot be changed.") : chip->conflict ? Prog__ConflictText(frame, state, kind, chip->slot)
                   : chip->idle && Prog_Commands[kind].scope == Prog_HotkeyScope_Global ? Tr("A key for any program needs Ctrl, Alt or Win.")
                   : chip->idle ? Tr("Character Key Action not set to Trigger Hotkey.") : Tr("Press to set or remove hotkey.");
        if (!chip->recording) Prog_PopupTooltip(state, tip);
    }
}

// Asks before the delete button of a chip being rebound deletes its hotkey, in a box under the button; a click anywhere else keeps it.
function void Prog_HotkeyQuestion(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->settings.hotkeyAsking) return;
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("HotkeyQuestionCatcher"), Prog_CommandKind_HotkeyCancel, 0);
    String title = Tr("Delete assigned hotkey?");
    f32 gap = Prog_DialogButtonGap(m), pad = floorf(12.0f * m->scale + 0.5f), tall = Prog_DialogButtonHeight(m);
    f32 buttons = Prog_DialogButtonWidth(Tr("Cancel"), m) + gap + Prog_DialogButtonWidth(Tr("Delete"), m);
    f32 width = MaxF32(ceilf(R_TextWidth(m->font, title)), buttons) + 2 * pad, height = m->row + tall + 3 * pad;
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("HotkeyQuestionReveal")), m);
    f32 x = MinF32(state->settings.hotkeyAskAt.x, view.x1 - width - m->inset), y = MinF32(state->settings.hotkeyAskAt.y, view.y1 - height - m->inset);
    Prog_Popup popup = { .x = floorf(MaxF32(x, view.x0) - view.x0), .y = floorf(MaxF32(y, view.y0) - view.y0), .width = floorf(width), .height = floorf(height),
                         .radius = m->panel, .opacity = look.opacity, .scale = look.scale, .lift = look.lift, .edge = m->stroke, .padding = { pad, pad, pad, pad },
                         .fill = Prog_CurrentTheme()->menu };
    UI_Block *box = Prog_PopupBox(UI_KeyFromStr(0, S("HotkeyQuestion")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(box) {
        Prog_Label(title, UI_Flex(), m->row, 0, Prog_CurrentTheme()->text, 0);
        UI_Parent(Prog_DialogFoot(m)) {
            Prog_Spacer(UI_Flex(), UI_Flex());
            UI_Interaction keep = Prog_DialogButton(UI_KeyFromStr(0, S("HotkeyQuestionCancel")), Tr("Cancel"), Prog_ButtonKind_Outline, true, m);
            Prog_Spacer(UI_Pixels(gap), UI_Flex());
            UI_Interaction remove = Prog_DialogButton(UI_KeyFromStr(0, S("HotkeyQuestionDelete")), Tr("Delete"), Prog_ButtonKind_Danger, true, m);
            if (keep.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, keep.clickOrder);
            if (remove.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyDelete, state->settings.hotkeyKind, 0, remove.clickOrder)->target = state->settings.hotkeySlot;
        }
    }
}

// The widget sheet: every widget in each of its states side by side, to see what a change to one, or to a theme, does to them all. A debug build
// shows it over the window with LANTERN_WIDGET_SHEET=1, and the tests draw it in a dark theme and in a light one. A dialog's box, which takes the
// whole window, is among the tests' screens instead.

typedef enum Prog__SheetState {
    Prog__SheetState_Rest,
    Prog__SheetState_Hovered,
    Prog__SheetState_Pressed,
    Prog__SheetState_Disabled,
    Prog__SheetState_Count,
} Prog__SheetState;

#define Prog__SheetColumn 130.0f
#define Prog__SheetMargin 28.0f

// A place on the sheet, in logical pixels from its corner, for what is built in it.
function UI_Block *Prog__SheetCell(f32 x, f32 y, f32 width, f32 height, const Prog_Metrics *m)
{
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(x * m->scale), floorf(y * m->scale) });
    UI_SetNextPrefWidth(UI_Pixels(floorf(width * m->scale)));
    UI_SetNextPrefHeight(UI_Pixels(floorf(height * m->scale)));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    return UI_AddBlock(UI_Flag_Floating);
}

function void Prog__SheetWords(f32 x, f32 y, f32 width, String words, const Prog_Metrics *m)
{
    UI_Parent(Prog__SheetCell(x, y, width, 34, m)) {
        UI_SetNextFont(m->section);
        Prog_Label(words, UI_Flex(), floorf(34.0f * m->scale), 0, Prog_CurrentTheme()->textDim, 0);
    }
}

// The pointer as the widget built in the body would have it in `state`, and as it is again after it.
#define Prog__SheetHeld(key, state) \
    for (UI_Key hot__ = UI->hotKey, active__ = UI->activeKey, once__ = Prog__SheetHold(key, state); once__; once__ = 0, UI->hotKey = hot__, UI->activeKey = active__)
function UI_Key Prog__SheetHold(UI_Key key, u32 state)
{
    if (state == Prog__SheetState_Hovered || state == Prog__SheetState_Pressed) UI->hotKey = key;
    if (state == Prog__SheetState_Pressed) UI->activeKey = key;
    return 1;
}

// The buttons, a line for each kind.
function f32 Prog__SheetButtons(Arena *frame, f32 y, const Prog_Metrics *m)
{
    local_persist const String kinds[] = { NoTrInit("Ghost"), NoTrInit("Outline"), NoTrInit("Soft"), NoTrInit("Primary"), NoTrInit("Danger") };
    local_persist const String others[] = { NoTrInit("Small"), NoTrInit("With an icon"), NoTrInit("Icon, close") };
    for (u32 row = 0; row < CArrayCount(kinds) + CArrayCount(others); ++row, y += 42) {
        u32 other = row - CArrayCount(kinds);
        Prog__SheetWords(Prog__SheetMargin, y, Prog__SheetColumn, row < CArrayCount(kinds) ? kinds[row] : others[other], m);
        for (u32 state = 0; state < Prog__SheetState_Count; ++state) {
            String name = StrFormat(frame, "sheet/%u/%u", row, state), second = StrFormat(frame, "sheet/close/%u", state);
            UI_Key key = UI_KeyFromStr(0, name);
            b32 enabled = state != Prog__SheetState_Disabled;
            UI_Parent(Prog__SheetCell(Prog__SheetMargin + (f32)(state + 1) * Prog__SheetColumn, y, Prog__SheetColumn, 34, m)) {
                Prog__SheetHeld(key, state) {
                    if (row < CArrayCount(kinds)) Prog_DialogButton(key, NoTr("Button"), (Prog_ButtonKind)row, enabled, m);
                    else if (other == 0) Prog_ActionButton(name, NoTr("Button"), enabled, m);
                    else if (other == 1) Prog_SettingsButton(name, NoTr("Button"), Icon_Folder, enabled, m);
                    else Prog_IconButton(name, Icon_Folder, Prog_CurrentTheme()->icon, enabled, m);
                }
                if (row < CArrayCount(kinds) || other != 2 || !enabled) continue;
                Prog__SheetHeld(UI_KeyFromStr(0, second), state) Prog_CloseButton(second, m);
            }
        }
    }
    return y;
}

// What is switched, ticked and chosen, off and on in each state that takes a press.
function f32 Prog__SheetToggles(Arena *frame, f32 y, const Prog_Metrics *m)
{
    local_persist const String names[] = { NoTrInit("Switch"), NoTrInit("Check box"), NoTrInit("Choice"), NoTrInit("Slider") };
    for (u32 row = 0; row < CArrayCount(names); ++row, y += 42) {
        Prog__SheetWords(Prog__SheetMargin, y, Prog__SheetColumn, names[row], m);
        for (u32 state = 0; state < Prog__SheetState_Disabled; ++state) {
            UI_Parent(Prog__SheetCell(Prog__SheetMargin + (f32)(state + 1) * Prog__SheetColumn, y, Prog__SheetColumn, 34, m)) {
                for (u32 on = 0; on < (row == 3 ? 1u : row == 1 ? 3u : 2u); ++on) {
                    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "sheet/toggle/%u/%u/%u", row, state, on));
                    Prog__SheetHeld(key, state) {
                        if (row == 0) Prog_Switch(key, on != 0, m);
                        if (row == 1) Prog_CheckBox(key, on == 1, on == 2, false, 0, m);
                        if (row == 2) Prog_RadioMark(key, on != 0, state != Prog__SheetState_Rest, m);
                        if (row == 3) Prog_SliderBar(0, floorf(100.0f * m->scale), floorf(34.0f * m->scale), 0.6f, Prog_FeelOf(key, state != 0, state == Prog__SheetState_Pressed), m);
                    }
                    Prog_Spacer(UI_Pixels(floorf(10.0f * m->scale)), UI_Pixels(1));
                }
            }
        }
    }
    local_persist const String keys[] = { SInit("sheet/one"), SInit("sheet/two"), SInit("sheet/three") };
    const String labels[] = { NoTr("Details"), NoTr("List"), NoTr("Icons") };
    const R_Font *const fonts[] = { m->font, m->font, m->font };
    Prog__SheetWords(Prog__SheetMargin, y, Prog__SheetColumn, NoTr("Side by side"), m);
    UI_Parent(Prog__SheetCell(Prog__SheetMargin + Prog__SheetColumn, y, 3 * Prog__SheetColumn, 34, m)) Prog_ChoiceGroup(keys, labels, fonts, CArrayCount(keys), 1, m);
    return y + 42;
}

// The fields and the pickers, one under another from `x`.
function f32 Prog__SheetFields(Arena *frame, f32 x, f32 y, const Prog_Metrics *m)
{
    local_persist const String names[] = { NoTrInit("Empty field"), NoTrInit("Filled"), NoTrInit("Typed in"), NoTrInit("Wrong") };
    local_persist Prog_TextEdit edits[CArrayCount(names)];
    const String typed = NoTr("Holiday 2026");
    for (u32 i = 0; i < CArrayCount(names); ++i, y += 42) {
        Prog_TextEdit *edit = &edits[i];
        if (i && !edit->length) Prog_EditReplace(edit, (const u8 *)typed.value, (u32)typed.length);
        if (i == 2) edit->anchor = 8, edit->cursor = edit->length;
        Prog__SheetWords(x, y, Prog__SheetColumn, names[i], m);
        UI_Parent(Prog__SheetCell(x + Prog__SheetColumn, y, 240, 34, m)) {
            UI_Block *box = Prog_FieldBox(UI_KeyFromStr(0, StrFormat(frame, "sheet/field/%u", i)), UI_Flex(), Prog_FieldHeight(m), i == 2, i == 3, 0, m);
            UI_Parent(box) Prog_FieldText(edit, NoTr("Folder name..."), Prog_FieldHeight(m), i == 2, m);
        }
    }
    for (u32 state = 0; state < Prog__SheetState_Pressed; ++state, y += 42) {
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "sheet/picker/%u", state));
        Prog__SheetWords(x, y, Prog__SheetColumn, state ? NoTr("Hovered") : NoTr("Picker"), m);
        UI_Parent(Prog__SheetCell(x + Prog__SheetColumn, y, 240, 34, m)) {
            Prog__SheetHeld(key, state) Prog_SettingsPicker(frame, key, NoTr("Last Session"), false, floorf(240.0f * m->scale), m);
        }
    }
    return y;
}

// What floats and what lies in it: a menu with its rows and the keys' chips, a bar and a notice, which goes at `x`, `y` itself.
function void Prog__SheetPopups(Arena *frame, f32 x, f32 y, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    local_persist const String names[] = { NoTrInit("A row"), NoTrInit("Under the pointer"), NoTrInit("Chosen") };
    f32 s = m->scale, inset = floorf(6.0f * s + 0.5f), width = floorf(280.0f * s);
    Prog_Popup popup = { .x = floorf(x * s), .y = floorf(y * s), .width = width, .height = 3 * m->row + 2 * inset, .radius = m->panel, .opacity = 1, .scale = 1, .edge = m->stroke,
                         .fill = theme->menu, .padding = { inset, inset, inset, inset } };
    UI_Parent(Prog_PopupBox(UI_KeyFromStr(0, S("sheet/menu")), &popup, 0, m)) {
        for (u32 i = 0; i < CArrayCount(names); ++i) {
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "sheet/row/%u", i));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s), 0, floorf(8.0f * s), 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextColors((UI_Colors){ .background = Prog_RowWash(key, i == 2, i == 1) });
            UI_Parent(UI_AddBlockFromKey(key, UI_Flag_DrawBackground)) {
                Prog_IconBlock(Icon_Folder, floorf(26.0f * s), m->row, theme->icon, 0, m);
                Prog_Label(names[i], UI_Flex(), m->row, 0, theme->text, 0);
                Prog_Chip(NoTr("Ctrl+C"), m->row, i == 1, i == 2, m);
            }
        }
    }
    y += 130;
    UI_Parent(Prog__SheetCell(x, y, 280, 34, m)) Prog_FillBar(NoTr("60%"), 0.6f, m);
    y += 50;
    const Prog_Toast toast = { .id = UINT64_MAX, .icon = Icon_Info, .tint = theme->accent, .title = NoTr("Copied 12 items"), .message = NoTr("They are in Documents."), .action = NoTr("Undo"), .mutes = true };
    f32 wide = floorf(360.0f * s);
    Prog_ToastsPlace place = { .x = floorf(x * s), .top = floorf(y * s), .bottom = floorf((y + 110) * s), .width = wide };
    // The window's own stack may be up too.
    UI_Key seed = UI->keySeed;
    UI->keySeed = UI_KeyFromStr(0, S("WidgetSheet"));
    Prog_Toasts(frame, &toast, 1, place, false, m);
    UI->keySeed = seed;
}

function void Prog_WidgetSheet(Arena *frame, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect;
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    R_Color under = Prog_ReadableFill();
    under.a = 1;
    UI_SetNextColors((UI_Colors){ .background = under });
    UI_Parent(UI_AddBlockFromKey(UI_KeyFromStr(0, S("WidgetSheet")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable)) {
        local_persist const String states[] = { NoTrInit("At rest"), NoTrInit("Hovered"), NoTrInit("Pressed"), NoTrInit("Disabled") };
        for (u32 i = 0; i < CArrayCount(states); ++i) Prog__SheetWords(Prog__SheetMargin + (f32)(i + 1) * Prog__SheetColumn, 16, Prog__SheetColumn, states[i], m);
        Prog__SheetToggles(frame, Prog__SheetButtons(frame, 52, m), m);
        f32 right = 2 * Prog__SheetMargin + 5 * Prog__SheetColumn, end = Prog__SheetFields(frame, right, 52, m);
        Prog__SheetPopups(frame, right, end + 16, m);
    }
}

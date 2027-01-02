// The button that shows an option's choice and opens the list of them.

// A picker's button: outlined as a field is, its value at the left and two small arrows at the right, its edge stronger under the pointer and
// while its list is open.
function UI_Interaction Prog_SettingsPicker(Arena *frame, UI_Key key, String label, b32 open, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, height = Prog_RowHeight(m->font, s), pad = floorf(12.0f * s + 0.5f), arrows = floorf(16.0f * s + 0.5f);
    Prog_Feel feel = Prog_FeelOf(key, UI->hotKey == key || open, UI->activeKey == key);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, floorf(8.0f * s + 0.5f), 0 });
    UI_SetNextCornerRadius(m->control);
    UI_SetNextBorderThickness(MaxF32(1, floorf(s + 0.5f)));
    UI_SetNextColors((UI_Colors){ .background = Prog_Wash(feel), .border = Prog_ControlEdge(feel.hover) });
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip);
    UI_Parent(button) {
        Prog_Label(Prog_Ellipsize(frame, m->font, label, width - pad - arrows - floorf(16.0f * s + 0.5f)), UI_Flex(), height, 0, theme->text, 0);
        UI_SetNextFont(m->iconsMedium);
        Prog_Label(Icon_ChevronsUpDown, UI_Pixels(arrows), height, 0, Prog_Mix(theme->textDim, theme->text, 0.6f * feel.hover), 0.5f);
    }
    return UI_InteractionFromBlock(button);
}

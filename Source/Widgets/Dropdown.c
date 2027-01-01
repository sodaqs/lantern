// The button that shows an option's choice and opens the list of them.

// A picker's button, Sonora's: outlined, its value at the left and a chevron at the right, lit while its list is open.
function UI_Interaction Prog__SettingsPicker(Arena *frame, UI_Key key, String label, b32 open, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, height = Prog_RowHeight(m->font, s), pad = floorf(12.0f * s + 0.5f), chevron = floorf(16.0f * s + 0.5f);
    R_Color wash = Prog__ButtonWash(key, UI->hotKey == key, UI->activeKey == key, theme->selection);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, floorf(8.0f * s + 0.5f), 0 });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    UI_SetNextBorderThickness(MaxF32(1, floorf(s + 0.5f)));
    UI_SetNextColors((UI_Colors){ .background = open ? theme->selection : wash, .border = open ? theme->selection : theme->outline });
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip);
    UI_Parent(button) {
        Prog__Label(Prog__Ellipsize(frame, m->font, label, width - pad - chevron - floorf(16.0f * s + 0.5f)), UI_Flex(), height, 0, open ? theme->contentSelection : theme->text, 0);
        UI_SetNextFont(m->iconsMedium);
        Prog__Label(Icon_ChevronDown, UI_Pixels(chevron), height, 0, open ? theme->contentSelection : theme->icon, 0.5f);
    }
    return UI_InteractionFromBlock(button);
}

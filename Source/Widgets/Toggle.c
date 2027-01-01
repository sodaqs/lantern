// A switch, and a choice of a few side by side.

// A switch `wide` by `tall` with a knob `inset` from its edges, on while `on`, which reports its clicks.
function UI_Interaction Prog__Switch(UI_Key key, b32 on, f32 wide, f32 tall, f32 inset, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 knob = tall - 2 * inset;
    UI_SetNextPrefWidth(UI_Pixels(wide));
    UI_SetNextPrefHeight(UI_Pixels(tall));
    UI_SetNextCornerRadius(tall * 0.5f);
    UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * m->scale + 0.5f)));
    // On, it fills with the accent, as the bars do, which stands apart from the track on a light scheme as well as a dark one.
    UI_SetNextColors((UI_Colors){ .background = on ? theme->accent : theme->track, .border = theme->outline });
    UI_Block *toggle = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable | (on ? 0 : UI_Flag_DrawBorder));
    UI_Interaction result = UI_InteractionFromBlock(toggle);
    // The knob slides across, easing; the color changes at once.
    f32 knobX = UI_Animate(UI_KeyFromStr(key, S("Knob")), on ? wide - inset - knob : inset, on ? wide - inset - knob : inset);
    UI_Parent(toggle) {
        UI_SetNextFloatingOffset((UI_Vec2){ floorf(knobX + 0.5f), inset });
        UI_SetNextPrefWidth(UI_Pixels(knob));
        UI_SetNextPrefHeight(UI_Pixels(knob));
        UI_SetNextCornerRadius(knob * 0.5f);
        // The knob's side and the track's color say whether it is on, without a check on it.
        UI_SetNextColors((UI_Colors){ .background = on ? Prog__OnAccent() : theme->textDim });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    return result;
}

// A row of buttons in a dashed outline, the chosen one lit, each running `kind` with its place in the row;
// their tips say what each does over the command `tipKind`. A NULL font is the icon font's. A button is a toolbar button's square, or as
// wide as its words and a little room beside them where they would not fit in it, as a codec's name.
function void Prog__ChoiceGroup(Prog_State *state, const String *keys, const String *labels, const R_Font *const *fonts, const String *tips, u32 count, u32 chosen,
                                Prog_CommandKind kind, Prog_CommandKind tipKind, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = Prog__StripHeight(m), pad = floorf(4.0f * s + 0.5f), gap = floorf(6.4f * s + 0.5f), side = floorf(6.0f * s + 0.5f);
    f32 widths[8], width = (f32)(count - 1) * gap + 2 * pad, height = floorf(29.6f * s + 0.5f);
    Assert(count <= CArrayCount(widths));
    for (u32 i = 0; i < count; ++i) {
        f32 words = fonts && fonts[i] ? ceilf(R_TextWidth(fonts[i], labels[i])) + 2 * side : 0;
        widths[i] = MaxF32(Prog__ToolbarButtonWidth(m), words);
        width += widths[i];
    }
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *group = Prog__Box(UI_Pixels(width), UI_Pixels(bar), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(group) {
        R_Color wash = theme->selection;
        wash.a *= theme->hoverAmount.r;
        for (u32 i = 0; i < count; ++i) {
            if (i) Prog__Spacer(UI_Pixels(gap), UI_Pixels(bar));
            UI_Key key = UI_KeyFromStr(0, keys[i]);
            b32 lit = chosen == i || UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Pixels(widths[i]));
            UI_SetNextPrefHeight(UI_Pixels(Prog__ToolbarButtonHeight(m)));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = wash, .text = lit ? theme->text : theme->icon });
            UI_SetNextFont(fonts && fonts[i] ? fonts[i] : m->icons);
            UI_SetNextText(labels[i]);
            UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (lit ? UI_Flag_DrawBackground : 0));
            Prog__DescribeTooltip(state, tipKind, Prog_Tr(tips[i]));
            UI_Interaction interaction = UI_InteractionFromBlock(button);
            if (interaction.clicked) Prog_QueueCommand(state, kind, i, 0, interaction.clickOrder);
        }
        // From the group's edge, which floating blocks count from inside its padding.
        Prog__RoundDashedOutline(-pad, floorf((bar - height) * 0.5f), width, height, floorf(8.0f * s + 0.5f), MaxF32(1, floorf(1.2f * s + 0.5f)),
                                 floorf(4.8f * s + 0.5f), floorf(2.4f * s + 0.5f), theme->outline);
    }
}

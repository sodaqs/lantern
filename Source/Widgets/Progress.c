// The bar that says how full a drive is.

// A bar filled to `fraction` with `label` over it, as the zoom shows in the status bar.
function void Prog_FillBar(String label, f32 fraction, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 barWidth = floorf(40.8f * m->scale + 0.5f), barHeight = floorf(m->line * 1.2f), radius = floorf(5.0f * m->scale + 0.5f);
    f32 filled = floorf(barWidth * fraction);
    UI_SetNextPrefWidth(UI_Pixels(barWidth));
    UI_SetNextPrefHeight(UI_Pixels(barHeight));
    UI_Block *bar = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(bar) {
        // The fill and the track are each the bar's rounded shape cut off where the fill ends, so that the fill's end is straight and
        // neither one's smoothed corners show through the other's.
        f32 from[2] = { 0, filled }, to[2] = { filled, barWidth };
        R_Color colors[2] = { theme->accent, Prog_Ink(Prog_Ink_Track) };
        for (u32 i = 0; i < 2; ++i) {
            if (to[i] <= from[i]) continue;
            UI_SetNextFloatingOffset((UI_Vec2){ from[i], 0 });
            UI_SetNextPrefWidth(UI_Pixels(to[i] - from[i]));
            UI_SetNextPrefHeight(UI_Pixels(barHeight));
            UI_Block *cut = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
            UI_Parent(cut) {
                UI_SetNextFloatingOffset((UI_Vec2){ -from[i], 0 });
                UI_SetNextPrefWidth(UI_Pixels(barWidth));
                UI_SetNextPrefHeight(UI_Pixels(barHeight));
                UI_SetNextCornerRadius(radius);
                UI_SetNextColors((UI_Colors){ .background = colors[i] });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                // The label is cut with them, the part over the fill in its contrast and the rest in the text's color.
                UI_SetNextFloatingOffset((UI_Vec2){ -from[i], 0 });
                UI_SetNextPrefWidth(UI_Pixels(barWidth));
                UI_SetNextPrefHeight(UI_Pixels(barHeight));
                UI_Parent(UI_AddBlock(UI_Flag_Floating)) Prog_Label(label, UI_Pixels(barWidth), barHeight, 0, i ? theme->text : Prog_OnAccent(), 0.5f);
            }
        }
    }
}

// The rows of the Settings screen, each with its control, and the themes' cards.

// The icon of the Settings screen's tab `tab`.
function String Prog_SettingsTabIcon(u32 tab)
{
    const String icons[] = { Icon_Settings, Icon_Palette, Icon_Folder, Icon_MousePointerClick, Icon_ScanEye, Icon_Keyboard };
    static_assert(CArrayCount(icons) == Prog_SettingsTab_Count, "an icon for every tab");
    return tab < CArrayCount(icons) ? icons[tab] : Icon_Settings;
}

// The name of group `group`: one of the screen's own, or past them a command group of Shortcuts.
function String Prog_SettingsGroupName(u32 group)
{
    return Prog_Tr(group < Prog_SettingsGroup_Count ? Prog_SettingsGroups[group].name : Prog_CommandGroupNames[Min(group - Prog_SettingsGroup_Count, (u32)Prog_CommandGroup_Count - 1)]);
}

function f32 Prog__SettingsRowHeight(const Prog_Metrics *m) { return Prog_Roomy(m->font, 40.0f, 2.6f, m->scale); }

// The themes' cards: Follow the System, then the built-in themes and the custom ones.
function u32 Prog__ThemeCardCount(const Prog_State *state) { return 1 + Prog_BuiltInSchemes + (u32)state->settings.schemeNames.header.count; }

// How many cards go across a line of them `width` wide, and how wide and tall each is with its name under it.
function u32 Prog__ThemeCardsAcross(f32 width, const Prog_Metrics *m) { return width < 400.0f * m->scale ? 2 : 3; }

function void Prog__ThemeCardSize(f32 width, const Prog_Metrics *m, f32 *cardWidth, f32 *pictureHeight, f32 *cardHeight)
{
    u32 across = Prog__ThemeCardsAcross(width, m);
    f32 gap = floorf(12.0f * m->scale + 0.5f);
    *cardWidth = floorf((width - (f32)(across - 1) * gap) / (f32)across);
    *pictureHeight = floorf(*cardWidth * 0.62f + 0.5f);
    *cardHeight = *pictureHeight + floorf(7.0f * m->scale + 0.5f) + m->detail->lineHeight;
}

// How tall `row` is in a column of rows `width` wide.
function f32 Prog__SettingsRowSize(Prog_State *state, u32 row, f32 width, const Prog_Metrics *m)
{
    f32 s = m->scale;
    if (row == Prog_SettingsRow_Themes) {
        u32 across = Prog__ThemeCardsAcross(width, m), lines = (Prog__ThemeCardCount(state) + across - 1) / across;
        f32 cardWidth, picture, card;
        Prog__ThemeCardSize(width, m, &cardWidth, &picture, &card);
        return (f32)lines * card + (f32)(lines - 1) * floorf(14.0f * s + 0.5f) + floorf(14.0f * s + 0.5f);
    }
    if (row == Prog_SettingsRow_About) return Prog_Roomy(m->font, 76.0f, 5.0f, s);
    if (row >= Prog_SettingsRow_Command) return Prog_Roomy(m->font, 38.0f, 2.5f, s);
    if (row < Prog_Option_Count && Prog_Options[row].control == Prog_OptionControl_Color) return Prog_Roomy(m->font, 34.0f, 2.3f, s);
    return Prog__SettingsRowHeight(m);
}

// The width of the picker of `option`.
function f32 Prog__SettingsPickerWidth(Prog_Option option, const Prog_Metrics *m)
{
    b32 wide = option == Prog_Option_Language || option == Prog_Option_Font || option == Prog_Option_InspectorFont || option == Prog_Option_LoadOnStartup ||
               option == Prog_Option_CharacterKeyAction || option == Prog_Option_Notices;
    return floorf((wide ? 260.0f : 190.0f) * m->scale + 0.5f);
}

// Whether a choice `option` has is shown as segments, Sonora's tab bar of a few short choices, rather than a picker: while they fit in 300.
function b32 Prog__SettingsSegmented(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    if (Prog_Options[option].control != Prog_OptionControl_Choice || option == Prog_Option_Language || option == Prog_Option_LoadOnStartup ||
        option == Prog_Option_ColorScheme || option == Prog_Option_LightScheme || option == Prog_Option_DarkScheme) {
        return false;
    }
    Scratch scratch = GetScratch();
    u32 count = 0;
    const String *choices = Prog_OptionChoices(state, option, scratch.arena, &count);
    f32 width = 0, pad = floorf(10.0f * m->scale + 0.5f);
    for (u32 i = 0; i < count; ++i) width += ceilf(R_TextWidth(m->detail, Prog__OptionName(scratch.arena, option, choices[i]))) + 2 * pad;
    ReleaseScratch(scratch);
    return count >= 2 && count <= 5 && width <= 300.0f * m->scale;
}

// How wide the control of `option` is, for its name to keep clear of it.
function f32 Prog__SettingsControlWidth(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    f32 s = m->scale;
    switch (Prog_Options[option].control) {
        case Prog_OptionControl_Switch: return floorf(floorf(Prog_Roomy(m->font, 26.0f, 1.7f, s) * 0.85f + 0.5f) * 1.75f + 0.5f);
        case Prog_OptionControl_Stepper: return 2 * floorf(30.0f * s + 0.5f) + floorf(40.0f * s + 0.5f);
        case Prog_OptionControl_Slider: return floorf(150.0f * s + 0.5f) + floorf(16.0f * s + 0.5f) + floorf(10.0f * s + 0.5f) + floorf(48.0f * s + 0.5f);
        case Prog_OptionControl_Color: return floorf(84.0f * s + 0.5f) + floorf(6.0f * s + 0.5f) + floorf(26.0f * s + 0.5f);
        case Prog_OptionControl_Expand: return floorf(150.0f * s + 0.5f);
        case Prog_OptionControl_Choice: {
            if (!Prog__SettingsSegmented(state, option, m)) return Prog__SettingsPickerWidth(option, m);
            Scratch scratch = GetScratch();
            u32 count = 0;
            const String *choices = Prog_OptionChoices(state, option, scratch.arena, &count);
            f32 width = 2 * (floorf(2.0f * s + 0.5f) + MaxF32(1, floorf(s + 0.5f))), pad = floorf(10.0f * s + 0.5f);
            for (u32 i = 0; i < count; ++i) width += ceilf(R_TextWidth(m->detail, Prog__OptionName(scratch.arena, option, choices[i]))) + 2 * pad;
            ReleaseScratch(scratch);
            return width;
        }
        default: return Prog__SettingsPickerWidth(option, m);
    }
}

// The control at the right of `option`'s row.
function void Prog__SettingsControl(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_OptionDesc *desc = &Prog_Options[option];
    Arena *frame = &state->frameArena;
    f32 s = m->scale, height = Prog_RowHeight(m->font, s), line = MaxF32(1, floorf(s + 0.5f)), radius = Prog_ButtonRadius(m);
    i32 value = Prog_OptionValue(state, option);
    switch (desc->control) {
        case Prog_OptionControl_Switch: {
            // Sonora's: 85% of a small control tall, 1.75 times as wide, its knob 3 from its edges.
            f32 tall = floorf(Prog_Roomy(m->font, 26.0f, 1.7f, s) * 0.85f + 0.5f), wide = floorf(tall * 1.75f + 0.5f);
            UI_Interaction flip = Prog_Switch(UI_KeyFromStr(0, StrFormat(frame, "OptionSwitch/%u", (u32)option)), value, wide, tall, floorf(3.0f * s + 0.5f), m);
            if (flip.clicked) Prog__QueueOption(state, option, !value, flip.clickOrder, false);
        } break;
        case Prog_OptionControl_Stepper: {
            // Its value between - and +, in an outline.
            f32 cell = floorf(30.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(2 * cell + floorf(40.0f * s + 0.5f)));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->outline });
            UI_Block *box = UI_AddBlock(UI_Flag_DrawBorder | UI_Flag_Clip);
            UI_Parent(box) {
                for (u32 side = 0; side < 2; ++side) {
                    if (side) Prog_Label(StrFormat(frame, "%d", value), UI_Flex(), height, 0, theme->text, 0.5f);
                    b32 up = side == 1, enabled = up ? value < desc->most : value > desc->least;
                    UI_Interaction step = Prog_TextButton(StrFormat(frame, "OptionStep/%u/%u", (u32)option, side), up ? Icon_Plus : Icon_Minus, m->iconsMedium, UI_Pixels(cell), height,
                                                          0, theme->icon, theme->text, theme->iconDisabled, enabled, m);
                    if (step.clicked) Prog__QueueOption(state, option, value + (up ? 1 : -1), step.clickOrder, false);
                }
            }
        } break;
        case Prog_OptionControl_Slider: {
            // A track filled up to the value with a knob there, dragged or pressed along to set it, and the value beside it, which a click
            // types in, arithmetic too.
            f32 range = (f32)Max(desc->most - desc->least, 1), at = (f32)(value - desc->least) / range;
            f32 knob = floorf(16.0f * s + 0.5f), valueWidth = floorf(48.0f * s + 0.5f), gap = floorf(10.0f * s + 0.5f), trackWidth = floorf(150.0f * s + 0.5f);
            f32 thick = MaxF32(2, floorf(4.0f * s + 0.5f));
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionSlider/%u", (u32)option));
            UI_SetNextPrefWidth(UI_Pixels(trackWidth + knob));
            UI_SetNextPrefHeight(UI_Pixels(height));
            UI_Block *slider = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
            UI_Interaction drag = UI_InteractionFromBlock(slider);
            // The wheel over it steps it, a notch a step.
            i32 notches = Prog_WheelNotches(slider);
            if (notches) Prog__QueueOption(state, option, Max(desc->least, Min(desc->most, value + notches)), 0, false);
            if (drag.active) {
                f32 along = UI_Clamp((UI->mouse.x - slider->rect.x0 - knob * 0.5f) / MaxF32(1, trackWidth), 0, 1);
                i32 wanted = desc->least + (i32)floorf(along * range + 0.5f);
                if (wanted != value) Prog__QueueOption(state, option, wanted, drag.pressOrder, true);
            }
            // Saved once, where it is let go.
            if (drag.released) Prog__QueueOption(state, option, value, drag.pressOrder, false);
            UI_Parent(slider) {
                f32 middle = floorf((height - thick) * 0.5f), x = floorf(at * trackWidth + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ knob * 0.5f, middle });
                UI_SetNextPrefWidth(UI_Pixels(trackWidth));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->track });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ knob * 0.5f, middle });
                UI_SetNextPrefWidth(UI_Pixels(x));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                UI_SetNextFloatingOffset((UI_Vec2){ x, floorf((height - knob) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(knob));
                UI_SetNextPrefHeight(UI_Pixels(knob));
                UI_SetNextCornerRadius(knob * 0.5f);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = theme->text, .border = UI->hotKey == key || drag.active ? theme->accent : theme->outline });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            }
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(height));
            UI_Key valueKey = UI_KeyFromStr(0, StrFormat(frame, "OptionSliderValue/%u", (u32)option));
            b32 typing = state->settings.sliderOption == option + 1, hot = UI->hotKey == valueKey;
            f32 box = floorf(26.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(valueWidth));
            UI_SetNextPrefHeight(UI_Pixels(box));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = typing ? theme->inner : (R_Color){0}, .border = typing ? (state->settings.sliderInvalid ? theme->danger : theme->outlineSelection) : hot ? theme->outline : (R_Color){0} });
            UI_Block *number = UI_AddBlockFromKey(valueKey, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
            UI_Interaction edit = UI_InteractionFromBlock(number);
            if (edit.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_OptionSliderEdit, (u64)option, 0, edit.pressOrder);
            if (typing && state->settings.sliderInvalid) Prog_PopupTooltip(state, Tr("Not a number or a sum that makes one."));
            UI_Parent(number) {
                if (typing) {
                    f32 typedWidth = R_TextWidth(m->font, Prog_EditText(&state->settings.sliderEdit)) + Prog_CaretWidth(m);
                    Prog_EditContents(&state->settings.sliderEdit, MaxF32(floorf(4.0f * s + 0.5f), floorf((valueWidth - typedWidth) * 0.5f)), floorf((box - m->line) * 0.5f), true, m);
                } else {
                    // Opacities are percentages.
                    b32 percent = option == Prog_Option_InactiveOpacity || option == Prog_Option_WindowOpacity || option == Prog_Option_PopupOpacity;
                    Prog_Label(StrFormat(frame, percent ? "%d%%" : "%d", value), UI_Flex(), box, 0, hot ? theme->text : theme->textDim, 0.5f);
                }
            }
        } break;
        case Prog_OptionControl_Expand: {
            // A built-in theme is copied to change its colors; a custom one's open under it.
            u32 shown = Prog_ShownScheme(state, NULL);
            if (shown < Prog_BuiltInSchemes) {
                UI_Interaction copy = Prog_SettingsButton(S("ThemeCopy"), Tr("Copy to Edit"), Icon_Copy, true, m);
                if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeFork, shown, 0, copy.clickOrder);
                Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Create an editable copy of this theme."));
            } else {
                UI_Interaction open = Prog_SettingsPicker(frame, UI_KeyFromStr(0, S("ThemeColors")), state->settings.colorsExpanded ? Tr("Hide Colors") : Tr("Edit Colors"),
                                                          false, floorf(150.0f * s + 0.5f), m);
                if (open.clicked) Prog__QueueOption(state, option, 0, open.clickOrder, false);
            }
        } break;
        case Prog_OptionControl_Color: {
            // The color's hex digits in a field, which a press types in, and a swatch of it beside them, which a click opens the picker for.
            R_Color color = Prog_OptionColor(state, option);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionColor/%u", (u32)option));
            b32 hot = UI->hotKey == key, typing = state->settings.hexOption == option;
            f32 field = floorf(84.0f * s + 0.5f), gap = floorf(6.0f * s + 0.5f), swatch = floorf(26.0f * s + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(field));
            UI_SetNextPrefHeight(UI_Pixels(swatch));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = typing ? theme->outlineSelection : theme->outline, .text = theme->text });
            if (!typing) UI_SetNextText(StrFormat(frame, "#%06X", state->settings.schemeGroups[option - Prog_Option_ColorClear]));
            UI_Block *hex = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "OptionHex/%u", (u32)option)),
                                               UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip | (typing ? 0 : UI_Flag_DrawText));
            UI_Interaction press = UI_InteractionFromBlock(hex);
            if (press.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_ColorHexEdit, (u64)option, 0, press.pressOrder);
            if (typing) UI_Parent(hex) Prog_EditContents(&state->settings.hexEdit, floorf(6.0f * s + 0.5f), floorf((swatch - m->line) * 0.5f), true, m);
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(swatch));
            UI_SetNextPrefWidth(UI_Pixels(swatch));
            UI_SetNextPrefHeight(UI_Pixels(swatch));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .background = color, .border = hot ? theme->text : theme->outline });
            UI_Interaction interaction = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable));
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Muted: {
            // How many kinds are muted, which a click lists.
            String label = StrFormat(frame, TrF("%u muted"), (u32)state->muted.kinds.header.count);
            UI_Interaction interaction = Prog_SettingsPicker(frame, UI_KeyFromStr(0, S("OptionMuted")), label, state->muted.open, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_MutedNoticesOpen, 0, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Font: {
            // The family's name, which a click lets be chosen from the installed ones.
            b32 open = state->palette.open && state->palette.mode == Prog_PaletteMode_Fonts && state->settings.fontOption == option;
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionFont/%u", (u32)option));
            UI_Interaction interaction = Prog_SettingsPicker(frame, key, Prog__FontChosen(state, option), open, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_FontPickerOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        case Prog_OptionControl_Choice: {
            u32 choiceCount = 0;
            const String *choices = Prog_OptionChoices(state, option, frame, &choiceCount);
            if (!choiceCount) break;
            if (Prog__SettingsSegmented(state, option, m)) {
                // Sonora's tab bar: the choices side by side in an outline, the chosen one lit.
                f32 pad = floorf(10.0f * s + 0.5f), inset = floorf(2.0f * s + 0.5f), segment = height - 2 * (inset + line);
                UI_SetNextPrefWidth(UI_Pixels(Prog__SettingsControlWidth(state, option, m)));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ inset + line, 0, inset + line, 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = theme->track, .border = theme->outline });
                UI_Block *bar = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                UI_Parent(bar) for (u32 place = 0; place < choiceCount; ++place) {
                    u32 i = Prog_ChoiceAt(option, place);
                    String label = Prog__OptionName(frame, option, choices[i]);
                    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionSegment/%u/%u", (u32)option, i));
                    b32 chosen = (u32)value == i, hot = UI->hotKey == key;
                    UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(m->detail, label)) + 2 * pad));
                    UI_SetNextPrefHeight(UI_Pixels(segment));
                    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                    UI_SetNextCornerRadius(MaxF32(0, radius - inset));
                    UI_SetNextFont(m->detail);
                    UI_SetNextColors((UI_Colors){ .background = theme->selection, .text = chosen ? theme->contentSelection : hot ? theme->text : theme->textDim });
                    UI_SetNextText(label);
                    UI_Interaction pick = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable | (chosen ? UI_Flag_DrawBackground : 0)));
                    if (pick.clicked && !chosen) Prog__QueueOption(state, option, (i32)i, pick.clickOrder, false);
                }
                break;
            }
            String label = Prog__OptionName(frame, option, choices[Min((u32)value, choiceCount - 1)]);
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "OptionChoice/%u", (u32)option));
            UI_Interaction interaction = Prog_SettingsPicker(frame, key, label, state->settings.schemesOpen == option + 1, Prog__SettingsPickerWidth(option, m), m);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemesOpen, (u64)option, 0, interaction.clickOrder);
        } break;
        default: break;
    }
}

// The name of a row and its (i), whose tip is the row's description, in `width` at most.
function void Prog__SettingsRowName(Prog_State *state, String identity, String label, String tooltip, f32 width, f32 height, b32 dim, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, info = floorf(20.0f * s + 0.5f), gap = floorf(4.0f * s + 0.5f);
    String shown = Prog_Ellipsize(&state->frameArena, m->font, label, MaxF32(0, width - info - gap));
    Prog_Label(shown, UI_Pixels(ceilf(R_TextWidth(m->font, shown)) + 1), height, 0, dim ? theme->textDim : theme->text, 0);
    if (!tooltip.length) return;
    Prog_Spacer(UI_Pixels(gap), UI_Pixels(height));
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "SettingsInfo/%S", identity));
    UI_SetNextPrefWidth(UI_Pixels(info));
    UI_SetNextPrefHeight(UI_Pixels(info));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextFont(m->iconsSmall);
    UI_SetNextColors((UI_Colors){ .text = UI->hotKey == key ? theme->text : theme->iconDisabled });
    UI_SetNextText(Icon_Info);
    UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
    Prog_DescribeTooltip(state, Prog_CommandKind_None, tooltip);
}

// The button that sets `option` back to its default, once it is not, before its control.
function void Prog__SettingsRestore(Prog_State *state, Prog_Option option, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 side = Prog_ToolbarButtonHeight(m);
    if (Prog_OptionIsDefault(state, option) || option == Prog_Option_ColorGroups) return;
    UI_Interaction restore = Prog_TextButton(StrFormat(&state->frameArena, "OptionRestore/%u", (u32)option), Icon_RotateCcw, m->iconsMedium, UI_Pixels(side), side, 0,
                                             theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
    if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_OptionRestore, (u64)option, 0, restore.clickOrder);
    Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Restore default setting"));
    Prog_Spacer(UI_Pixels(floorf(6.0f * m->scale + 0.5f)), UI_Pixels(side));
}

// A picture of Lantern in `groups`' colors, `width` by `height` at `x`, `y` in the block being built: its title bar and sidebar, the sheet on
// them with a tab, and rows of folders, one of them selected.
function void Prog__ThemePicture(const u32 *groups, f32 x, f32 y, f32 width, f32 height, f32 radius, const Prog_Metrics *m)
{
#define Prog__Group(name) Prog_HexColor(groups[Prog_Option_Color##name - Prog_Option_ColorClear])
    f32 s = m->scale, side = floorf(width * 0.27f), top = floorf(height * 0.17f), line = MaxF32(1, floorf(2.0f * s + 0.5f));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = Prog__Group(Caption) });
    UI_Block *picture = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
    UI_Parent(picture) {
        // The sidebar's names, the first lit.
        for (u32 i = 0; i < 4; ++i) {
            UI_SetNextFloatingOffset((UI_Vec2){ floorf(side * 0.22f), top + floorf(height * (0.1f + 0.13f * (f32)i)) });
            UI_SetNextPrefWidth(UI_Pixels(floorf(side * (i ? 0.5f : 0.62f))));
            UI_SetNextPrefHeight(UI_Pixels(line));
            UI_SetNextCornerRadius(line * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = i ? Prog__Group(Secondary) : Prog__Group(Text) });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        // The sheet, rounded where it meets the sidebar, and its tab on the strip over it.
        f32 tabWidth = floorf((width - side) * 0.36f), tabTop = floorf(top * 0.38f);
        UI_SetNextFloatingOffset((UI_Vec2){ side + floorf(width * 0.04f), tabTop });
        UI_SetNextPrefWidth(UI_Pixels(tabWidth));
        UI_SetNextPrefHeight(UI_Pixels(top - tabTop + line));
        UI_SetNextCornerRadius(floorf(3.0f * s + 0.5f));
        UI_SetNextShape(R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextColors((UI_Colors){ .background = Prog__Group(Background) });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        // Round where it meets the sidebar, and at the picture's own corner, which it fills.
        UI_SetNextFloatingOffset((UI_Vec2){ side, top });
        UI_SetNextPrefWidth(UI_Pixels(width - side));
        UI_SetNextPrefHeight(UI_Pixels(height - top));
        UI_SetNextCornerRadius(radius);
        UI_SetNextShape(R_Shape_SquareTopRight | R_Shape_SquareBottomLeft);
        UI_SetNextColors((UI_Colors){ .background = Prog__Group(Background) });
        UI_Block *sheet = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Parent(sheet) {
            f32 pitch = floorf((height - top) / 6.0f), folder = MaxF32(3, floorf(pitch * 0.42f)), left = floorf((width - side) * 0.08f);
            for (u32 i = 0; i < 5; ++i) {
                f32 rowY = floorf(pitch * 0.6f) + (f32)i * pitch;
                if (i == 1) {
                    UI_SetNextFloatingOffset((UI_Vec2){ floorf(left * 0.5f), rowY - floorf((pitch - folder) * 0.35f) });
                    UI_SetNextPrefWidth(UI_Pixels(width - side - left));
                    UI_SetNextPrefHeight(UI_Pixels(folder + 2 * floorf((pitch - folder) * 0.35f)));
                    UI_SetNextCornerRadius(floorf(2.0f * s + 0.5f));
                    UI_SetNextColors((UI_Colors){ .background = Prog__Group(Selection) });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
                UI_SetNextFloatingOffset((UI_Vec2){ left, rowY });
                UI_SetNextPrefWidth(UI_Pixels(folder));
                UI_SetNextPrefHeight(UI_Pixels(folder));
                UI_SetNextCornerRadius(MaxF32(1, floorf(folder * 0.2f)));
                UI_SetNextColors((UI_Colors){ .background = i == 3 ? Prog__Group(File) : Prog__Group(Folder) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                f32 widths[] = { 0.42f, 0.55f, 0.36f, 0.48f, 0.3f };
                UI_SetNextFloatingOffset((UI_Vec2){ left + folder + floorf(left * 0.6f), rowY + floorf((folder - line) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(floorf((width - side) * widths[i])));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextCornerRadius(line * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = i == 1 ? Prog__Group(ContentSelection) : Prog__Group(Text) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                // The details beside the names, dimmer.
                UI_SetNextFloatingOffset((UI_Vec2){ floorf((width - side) * 0.72f), rowY + floorf((folder - line) * 0.5f) });
                UI_SetNextPrefWidth(UI_Pixels(floorf((width - side) * 0.18f)));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextCornerRadius(line * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = Prog__Group(Secondary) });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
    }
#undef Prog__Group
}

// The themes' cards across the column `width` wide at `y` in the page: Follow the System, half its light theme and half its dark one, then
// each theme in a picture of itself with its name under it, the chosen one ringed. A click chooses one; a custom one's cross deletes it.
function void Prog__ThemeCards(Prog_State *state, f32 x, f32 y, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, cardWidth, picture, card, gap = floorf(12.0f * s + 0.5f), lineGap = floorf(14.0f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    Prog__ThemeCardSize(width, m, &cardWidth, &picture, &card);
    u32 across = Prog__ThemeCardsAcross(width, m), count = Prog__ThemeCardCount(state);
    u32 names = 0;
    const String *schemes = Prog_OptionChoices(state, Prog_Option_ColorScheme, frame, &names);
    u32 shown = Prog_ShownScheme(state, NULL);
    f32 ring = MaxF32(1, floorf(2.0f * s + 0.5f)), apart = MaxF32(1, floorf(2.0f * s + 0.5f));
    y += floorf(6.0f * s + 0.5f);
    for (u32 c = 0; c < count; ++c) {
        b32 system = c == 0;
        u32 scheme = c - 1;
        if (!system && scheme >= names) continue;
        f32 cardX = x + (f32)(c % across) * (cardWidth + gap), cardY = y + (f32)(c / across) * (card + lineGap);
        UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "ThemeCard/%u", c));
        UI_Key dropKey = UI_KeyFromStr(key, S("Delete"));
        b32 chosen = system ? state->options.systemScheme : !state->options.systemScheme && scheme == shown, hot = UI->hotKey == key || UI->hotKey == dropKey;
        UI_SetNextFloatingOffset((UI_Vec2){ cardX, cardY });
        UI_SetNextPrefWidth(UI_Pixels(cardWidth));
        UI_SetNextPrefHeight(UI_Pixels(card));
        UI_Block *slot = UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable);
        UI_Interaction pick = UI_InteractionFromBlock(slot);
        if (pick.clicked && !chosen) {
            if (system) Prog__QueueOption(state, Prog_Option_SystemScheme, 1, pick.clickOrder, false);
            else Prog__QueueOption(state, Prog_Option_ColorScheme, (i32)scheme, pick.clickOrder, false);
        }
        UI_Parent(slot) {
            u32 groups[Prog_ColorGroupCount];
            if (system) {
                // Half the light theme's picture and half the dark one's.
                String light = state->settings.lightSchemeName.length ? StrMake(state->settings.lightSchemeName.text, state->settings.lightSchemeName.length) : S("light");
                Prog__UseScheme(state, light, groups);
                Prog__ThemePicture(groups, 0, 0, cardWidth, picture, radius, m);
                String dark = state->settings.darkSchemeName.length ? StrMake(state->settings.darkSchemeName.text, state->settings.darkSchemeName.length) : S(Prog_DefaultScheme);
                Prog__UseScheme(state, dark, groups);
                f32 half = floorf(cardWidth * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ half, 0 });
                UI_SetNextPrefWidth(UI_Pixels(cardWidth - half));
                UI_SetNextPrefHeight(UI_Pixels(picture));
                UI_Parent(UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip)) Prog__ThemePicture(groups, -half, 0, cardWidth, picture, radius, m);
            } else {
                Prog__UseScheme(state, schemes[scheme], groups);
                Prog__ThemePicture(groups, 0, 0, cardWidth, picture, radius, m);
            }
            // Its outline, and the chosen one's ring a little outside it.
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(picture));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(MaxF32(1, floorf(s + 0.5f)));
            UI_SetNextColors((UI_Colors){ .border = hot && !chosen ? theme->textDim : theme->outline });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
            if (chosen) {
                UI_SetNextFloatingOffset((UI_Vec2){ -apart - ring, -apart - ring });
                UI_SetNextPrefWidth(UI_Pixels(cardWidth + 2 * (apart + ring)));
                UI_SetNextPrefHeight(UI_Pixels(picture + 2 * (apart + ring)));
                UI_SetNextCornerRadius(radius + apart + ring);
                UI_SetNextBorderThickness(ring);
                UI_SetNextColors((UI_Colors){ .border = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
            }
            String name = system ? Tr("System") : Prog__OptionName(frame, Prog_Option_ColorScheme, schemes[scheme]);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, picture + floorf(7.0f * s + 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = chosen || hot ? theme->text : theme->textDim });
            UI_SetNextText(Prog_Ellipsize(frame, m->detail, name, cardWidth));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText | UI_Flag_Clip);
            // A custom theme's cross, under the pointer, which asks before deleting it.
            if (!system && scheme >= Prog_BuiltInSchemes && hot) {
                f32 side = floorf(22.0f * s + 0.5f), inset = floorf(5.0f * s + 0.5f);
                R_Color fill = Prog_FloatingFill();
                fill.a = MaxF32(fill.a, 0.85f);
                UI_SetNextFloatingOffset((UI_Vec2){ cardWidth - side - inset, inset });
                UI_SetNextPrefWidth(UI_Pixels(side));
                UI_SetNextPrefHeight(UI_Pixels(side));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextCornerRadius(side * 0.5f);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = fill, .text = UI->hotKey == dropKey ? theme->text : theme->icon });
                UI_SetNextText(Icon_X);
                UI_Interaction drop = UI_InteractionFromBlock(UI_AddBlockFromKey(dropKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_SchemeDelete, scheme, 0, drop.clickOrder);
                Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Delete theme."));
            }
        }
    }
}

// The About rows: the logo, the name and the version, which a click copies, with Check for Updates; a newer version's Update; Lantern
// Setup; the repository.
function void Prog__SettingsAboutRow(Prog_State *state, u32 row, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    if (row == Prog_SettingsRow_About) {
        f32 logo = floorf(52.0f * s + 0.5f);
        if (state->setup.logo.u64[0]) {
            UI_SetNextPrefWidth(UI_Pixels(logo));
            UI_SetNextPrefHeight(UI_Pixels(logo));
            UI_SetNextImage(state->setup.logo, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ logo, logo }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_DrawImage);
            Prog_Spacer(UI_Pixels(floorf(14.0f * s + 0.5f)), UI_Pixels(height));
        }
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((height - m->title->lineHeight - m->detail->lineHeight - floorf(2.0f * s + 0.5f)) * 0.5f), 0, 0 });
        UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
            UI_SetNextFont(m->title);
            Prog_Label(NoTr("Lantern"), UI_Flex(), m->title->lineHeight, 0, theme->text, 0);
            Prog_Spacer(UI_Flex(), UI_Pixels(floorf(2.0f * s + 0.5f)));
            UI_Key key = UI_KeyFromStr(0, S("SettingsVersion"));
            String version = StrFormat(frame, TrF("Version %s"), LANTERN_VERSION);
            UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(m->detail, version)) + 1));
            UI_SetNextPrefHeight(UI_Pixels(m->detail->lineHeight));
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = UI->hotKey == key ? theme->text : theme->textDim });
            UI_SetNextText(version);
            UI_Interaction copy = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
            if (copy.clicked) Prog_QueueCommand(state, Prog_CommandKind_CopyVersion, 0, 0, copy.clickOrder);
            Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Copy the version, as for a bug report."));
        }
        if (Prog_HasRepository) {
            UI_Interaction check = Prog_SettingsButton(S("SettingsCheckUpdates"), Prog_CommandLabel(Prog_CommandKind_CheckForUpdates), Icon_RotateCcw, state->updates.job == NULL, m);
            if (check.clicked) Prog_QueueCommand(state, Prog_CommandKind_CheckForUpdates, 0, 0, check.clickOrder);
        }
        return;
    }
    String label, tooltip;
    Prog_SettingsRowText(row, false, &label, &tooltip);
    f32 room = width - floorf(180.0f * s + 0.5f);
    Prog__SettingsRowName(state, StrFormat(frame, "Row%u", row), label, tooltip, room, height, false, m);
    Prog_Spacer(UI_Flex(), UI_Pixels(height));
    if (row == Prog_SettingsRow_Update) {
        b32 busy = state->updates.job != NULL || state->updates.ready;
        UI_Interaction update = Prog_SettingsButton(S("SettingsUpdate"), StrFormat(frame, TrF("Update to %S"), state->updates.latest.version), Icon_Download, !busy, m);
        if (update.clicked) Prog_QueueCommand(state, Prog_CommandKind_UpdateInstall, 0, 0, update.clickOrder);
    } else if (row == Prog_SettingsRow_Setup) {
        UI_Interaction setup = Prog_SettingsButton(S("SettingsSetup"), Tr("Open Setup"), Icon_HardDriveDownload, true, m);
        if (setup.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupOpen, 0, 0, setup.clickOrder);
    } else if (row == Prog_SettingsRow_Source) {
        UI_Interaction open = Prog_SettingsButton(S("SettingsSource"), NoTr("GitHub"), Icon_Share2, true, m);
        if (open.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupHomepage, 0, 0, open.clickOrder);
        Prog_DescribeTooltip(state, Prog_CommandKind_None, NoTr(Prog_RepositoryUrl));
    }
}

// A command's row on Shortcuts: its name and (i), a button that brings back its default hotkeys once they changed and one that adds a
// hotkey, then its hotkeys' chips, which a click rebinds.
function void Prog__SettingsCommandRow(Prog_State *state, Prog_CommandKind kind, f32 width, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, side = Prog_ToolbarButtonHeight(m), gap = floorf(4.0f * s + 0.5f);
    Prog_HotkeyChip chips[4];
    u32 chipCount = Prog_HotkeyChips(frame, state, kind, chips, CArrayCount(chips));
    f32 chipsWidth = 0;
    for (u32 c = 0; c < chipCount; ++c) chipsWidth += Prog_HotkeyChipWidth(&chips[c], m) + gap;
    b32 changed = Prog_HotkeysChanged(state, kind);
    f32 room = width - chipsWidth - side * (changed ? 2 : 1) - 3 * gap;
    String tooltip = Prog_CommandTooltip(kind);
    Prog__SettingsRowName(state, StrFormat(frame, "Command%u", (u32)kind), Prog_CommandLabel(kind), tooltip, room, height, false, m);
    Prog_Spacer(UI_Flex(), UI_Pixels(height));
    if (changed) {
        UI_Interaction restore = Prog_TextButton(StrFormat(frame, "SettingsHotkeyRestore/%u", (u32)kind), Icon_RotateCcw, m->iconsMedium, UI_Pixels(side), side, 0,
                                                 theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
        if (restore.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRestore, (u64)kind, 0, restore.clickOrder);
        Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Restore default hotkeys."));
    }
    UI_Interaction add = Prog_TextButton(StrFormat(frame, "SettingsHotkeyAdd/%u", (u32)kind), Icon_Plus, m->iconsMedium, UI_Pixels(side), side, 0,
                                         theme->iconDisabled, theme->text, theme->iconDisabled, true, m);
    if (add.clicked) Prog_QueueCommand(state, Prog_CommandKind_HotkeyRecord, (u64)kind, 0, add.clickOrder)->target = Prog_NewHotkeySlot;
    Prog_DescribeTooltip(state, Prog_CommandKind_None, Tr("Assign new hotkey."));
    for (u32 c = 0; c < chipCount; ++c) {
        Prog_Spacer(UI_Pixels(gap), UI_Pixels(height));
        Prog_HotkeyChipButton(state, NoTr("Settings"), kind, &chips[c], height, false, m);
    }
}

// The row `row` of the page, `width` wide and `height` tall in the block being built, lit `lit` after a search went to it.
function void Prog__SettingsRow(Prog_State *state, u32 row, f32 x, f32 y, f32 width, f32 height, f32 lit, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale, pad = floorf(8.0f * s + 0.5f);
    if (row == Prog_SettingsRow_Themes) {
        Prog__ThemeCards(state, x, y, width, m);
        return;
    }
    R_Color mark = theme->selection;
    mark.a *= lit;
    UI_SetNextFloatingOffset((UI_Vec2){ x - pad, y });
    UI_SetNextPrefWidth(UI_Pixels(width + 2 * pad));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(floorf(8.0f * s + 0.5f));
    UI_SetNextColors((UI_Colors){ .background = mark });
    UI_Block *entry = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "SettingsRow/%u", row)), UI_Flag_Floating | UI_Flag_Clip | (lit > 0 ? UI_Flag_DrawBackground : 0));
    R_Rect r = entry->rect;
    b32 under = UI->mouse.x >= r.x0 && UI->mouse.x < r.x1 && UI->mouse.y >= r.y0 && UI->mouse.y < r.y1;
    UI_Parent(entry) {
        if (row >= Prog_SettingsRow_Command) {
            Prog__SettingsCommandRow(state, (Prog_CommandKind)(row - Prog_SettingsRow_Command), width, height, m);
        } else if (row >= Prog_Option_Count) {
            Prog__SettingsAboutRow(state, row, width, height, m);
        } else {
            // Over its own controls too, for Backspace to restore it.
            if (under) state->settings.optionHovered = (u8)(row + 1);
            Prog_Option option = (Prog_Option)row;
            f32 control = Prog__SettingsControlWidth(state, option, m) + (Prog_OptionIsDefault(state, option) ? 0 : Prog_ToolbarButtonHeight(m) + floorf(6.0f * s + 0.5f));
            // The theme's colors sit in under Theme Colors.
            b32 color = Prog_Options[option].control == Prog_OptionControl_Color;
            f32 indent = color ? floorf(12.0f * s + 0.5f) : 0;
            if (indent > 0) Prog_Spacer(UI_Pixels(indent), UI_Pixels(height));
            String label, tooltip;
            Prog_SettingsRowText(row, false, &label, &tooltip);
            Prog__SettingsRowName(state, StrFormat(frame, "Option%u", row), label, tooltip, width - indent - control - floorf(16.0f * s + 0.5f), height, color, m);
            Prog_Spacer(UI_Flex(), UI_Pixels(height));
            Prog__SettingsRestore(state, option, m);
            Prog__SettingsControl(state, option, m);
        }
    }
}

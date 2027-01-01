// The color picker, for the colors of a theme.

// The color the group of `option` has now.
function R_Color Prog_OptionColor(const Prog_State *state, Prog_Option option)
{
    return Prog_HexColor(state->schemeGroups[option - Prog_Option_ColorClear]);
}

function void Prog_RgbToHsb(R_Color color, f32 *hue, f32 *saturation, f32 *brightness)
{
    f32 high = MaxF32(color.r, MaxF32(color.g, color.b)), low = MinF32(color.r, MinF32(color.g, color.b)), span = high - low;
    f32 h = 0;
    if (span > 0 && high == color.r) h = (color.g - color.b) / span;
    else if (span > 0 && high == color.g) h = 2 + (color.b - color.r) / span;
    else if (span > 0) h = 4 + (color.r - color.g) / span;
    h /= 6;
    *hue = h < 0 ? h + 1 : h;
    *saturation = high > 0 ? span / high : 0;
    *brightness = high;
}

function R_Color Prog_HsbToRgb(f32 hue, f32 saturation, f32 brightness, f32 alpha)
{
    f32 h = (hue >= 1 ? 0 : hue) * 6, f = h - floorf(h), p = brightness * (1 - saturation), q = brightness * (1 - saturation * f), t = brightness * (1 - saturation * (1 - f));
    switch ((u32)h) {
        case 0: return (R_Color){ brightness, t, p, alpha };
        case 1: return (R_Color){ q, brightness, p, alpha };
        case 2: return (R_Color){ p, brightness, t, alpha };
        case 3: return (R_Color){ p, q, brightness, alpha };
        case 4: return (R_Color){ t, p, brightness, alpha };
        default: return (R_Color){ brightness, p, q, alpha };
    }
}

// Sets channel `channel` of the picker's color, hue, saturation and brightness then red, green and blue, to `value` from 0 to 1, and shows it.
function void Prog_PickColor(Prog_State *state, u32 channel, f32 value)
{
    u32 *group = &state->schemeGroups[state->colorOption - Prog_Option_ColorClear];
    R_Color color = Prog_HexColor(*group);
    value = UI_Clamp(value, 0, 1);
    if (channel < 3) {
        f32 *hsb[3] = { &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness };
        *hsb[channel] = value;
        color = Prog_HsbToRgb(state->pickerHue, state->pickerSaturation, state->pickerBrightness, 1);
    } else if (channel < 6) {
        f32 *rgb[3] = { &color.r, &color.g, &color.b };
        *rgb[channel - 3] = value;
        // A gray keeps the hue it had, which RGB alone has none of.
        f32 hue = state->pickerHue;
        Prog_RgbToHsb(color, &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness);
        if (state->pickerSaturation == 0) state->pickerHue = hue;
    }
    *group = (u32)(color.r * 255 + 0.5f) << 16 | (u32)(color.g * 255 + 0.5f) << 8 | (u32)(color.b * 255 + 0.5f);
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog_ApplyTheme(&state->ui, state->transparent);
}

// Closes the color picker, writing the scheme it changed once.
function void Prog_CloseColorPicker(Prog_State *state)
{
    String name;
    if (state->colorPicking && Prog_ShownScheme(state, &name) >= Prog_BuiltInSchemes) {
        Scratch scratch = GetScratch();
        Prog_SetScheme(state, StrCopy(scratch.arena, name), Prog_SchemeText(scratch.arena, state->schemeGroups), false);
        ReleaseScratch(scratch);
    }
    state->colorPicking = false;
    state->pickerField = 0;
    R_TextureRelease(state->pickerSquare);
    R_TextureRelease(state->pickerStrip);
    state->pickerSquare = state->pickerStrip = (R_TextureHandle){0};
}

// Sets the picker's color to `rgb`, as 0xRRGGBB, and shows it; a gray keeps the hue it had.
function void Prog_PickHex(Prog_State *state, u32 rgb)
{
    state->schemeGroups[state->colorOption - Prog_Option_ColorClear] = rgb & 0xFFFFFF;
    f32 hue = state->pickerHue;
    Prog_RgbToHsb(Prog_HexColor(rgb), &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness);
    if (state->pickerSaturation == 0) state->pickerHue = hue;
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog_ApplyTheme(&state->ui, state->transparent);
}

// What number box `field` of the picker shows: H, S, B, R, G and B as whole numbers, then the hex.
function String Prog_PickerFieldText(Prog_State *state, Arena *arena, u32 field)
{
    u32 rgb = state->schemeGroups[state->colorOption - Prog_Option_ColorClear];
    switch (field) {
        case 1: return StrFormat(arena, "%d", (i32)(state->pickerHue * 360 + 0.5f));
        case 2: return StrFormat(arena, "%d", (i32)(state->pickerSaturation * 100 + 0.5f));
        case 3: return StrFormat(arena, "%d", (i32)(state->pickerBrightness * 100 + 0.5f));
        case 4: return StrFormat(arena, "%u", (rgb >> 16) & 0xFF);
        case 5: return StrFormat(arena, "%u", (rgb >> 8) & 0xFF);
        case 6: return StrFormat(arena, "%u", rgb & 0xFF);
        case 7: return StrFormat(arena, "%06X", rgb);
        default: return (String){0};
    }
}

// Stops typing in a color group's hex box; `keep` sets the group to its six digits, saved in the shown custom scheme.
function void Prog_EndHexEdit(Prog_State *state, b32 keep)
{
    String text = Prog_EditText(&state->hexEdit), name;
    Prog_Option option = (Prog_Option)state->hexOption;
    state->hexOption = 0;
    if (!keep || text.length != 6 || Prog_ShownScheme(state, &name) < Prog_BuiltInSchemes) return;
    u32 rgb = 0;
    for (u64 i = 0; i < text.length; ++i) {
        u32 digit = (u32)Prog_HexDigit(text.value[i]);
        if (digit > 15) return;
        rgb = rgb * 16 + digit;
    }
    state->schemeGroups[option - Prog_Option_ColorClear] = rgb;
    Prog_ThemeUser = Prog__ThemeFromScheme(state->schemeGroups);
    Prog_ApplyTheme(&state->ui, state->transparent);
    Scratch scratch = GetScratch();
    Prog_SetScheme(state, StrCopy(scratch.arena, name), Prog_SchemeText(scratch.arena, state->schemeGroups), false);
    ReleaseScratch(scratch);
}

// The color picker, its top left where the pointer was as it opened and kept inside the window: the group's name over a square of the
// hue's saturations and brightnesses and a strip of the hues, beside them the color, its hue, saturation, brightness, red, green and blue
// as numbers out of their greatest, its hex, and Ok and Cancel.
function void Prog_ColorPicker(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->colorPicking) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerClose, 0, 0, outside.pressOrder);
    f32 s = m->scale, line = m->stroke;
    // A good deal smaller than the reference's 588 by 396, which is big for picking one color.
    f32 width = floorf(440.0f * s + 0.5f), height = floorf(320.0f * s + 0.5f), radius = floorf(6.4f * s + 0.5f), bevel = floorf(4.0f * s + 0.5f);
    // It fades in as the menus do.
    f32 opacity = Prog_FadeIn(UI_KeyFromStr(0, S("ColorPickerReveal")));
    f32 head = floorf(26.4f * s + 0.5f), pad = floorf(8.0f * s + 0.5f), gap = floorf(8.0f * s + 0.5f), strip = floorf(18.0f * s + 0.5f);
    f32 apart = floorf(8.0f * s + 0.5f), column = floorf(140.0f * s + 0.5f), box = floorf(24.0f * s + 0.5f), rowGap = floorf(5.6f * s + 0.5f);
    f32 below = floorf(8.0f * s + 0.5f), label = floorf(18.4f * s + 0.5f), field = floorf(48.0f * s + 0.5f), slash = floorf(22.4f * s + 0.5f);
    f32 button = floorf(24.0f * s + 0.5f), margin = floorf(4.0f * s + 0.5f), ring = floorf(9.0f * s + 0.5f);
    f32 squareWidth = width - 2 * pad - gap - strip - apart - column, squareHeight = height - head - 2 * pad;
    f32 x = UI_Clamp(floorf(state->pickerAt.x - view.x0), margin, MaxF32(margin, view.x1 - view.x0 - width - margin));
    f32 y = UI_Clamp(floorf(state->pickerAt.y - view.y0), margin, MaxF32(margin, view.y1 - view.y0 - height - margin));
    R_Color color = Prog_OptionColor(state, (Prog_Option)state->colorOption);
    // The square and the strip are bevel pictures drawn smooth at any size; the square is drawn again as the hue changes.
    enum { SquareSide = 128, StripLength = 256 };
    if (!state->pickerStrip.u64[0] || state->pickerSquareHue != state->pickerHue) {
        Scratch scratch = GetScratch();
        u32 *pixels = ArenaPushArrayNoZero(scratch.arena, SquareSide * SquareSide, u32);
        for (u32 py = 0; py < SquareSide; ++py) {
            for (u32 px = 0; px < SquareSide; ++px) {
                R_Color c = Prog_HsbToRgb(state->pickerHue, (f32)px / (SquareSide - 1), 1 - (f32)py / (SquareSide - 1), 1);
                pixels[py * SquareSide + px] = 0xFF000000u | (u32)(c.b * 255 + 0.5f) << 16 | (u32)(c.g * 255 + 0.5f) << 8 | (u32)(c.r * 255 + 0.5f);
            }
        }
        if (state->pickerSquare.u64[0]) {
            R_TextureUpdateRGBA(state->pickerSquare, 0, 0, SquareSide, SquareSide, pixels);
        } else {
            state->pickerSquare = R_TextureCreateRGBA(SquareSide, SquareSide, pixels);
            R_TextureSmooth(state->pickerSquare);
        }
        state->pickerSquareHue = state->pickerHue;
        if (!state->pickerStrip.u64[0]) {
            // Red at both ends, the hues rising from the bottom.
            for (u32 py = 0; py < StripLength; ++py) {
                R_Color c = Prog_HsbToRgb(1 - (f32)py / (StripLength - 1), 1, 1, 1);
                pixels[py] = 0xFF000000u | (u32)(c.b * 255 + 0.5f) << 16 | (u32)(c.g * 255 + 0.5f) << 8 | (u32)(c.r * 255 + 0.5f);
            }
            state->pickerStrip = R_TextureCreateRGBA(1, StripLength, pixels);
            R_TextureSmooth(state->pickerStrip);
        }
        ReleaseScratch(scratch);
    }
    Prog_DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextColors((UI_Colors){ .background = Prog_ReadableFill(), .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPicker")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        // The heading follows the box's rounded top: rounded at all four corners and a radius taller, its lower corners cut off.
        UI_Block *heading = Prog_Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(heading) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(head + radius));
            UI_SetNextCornerRadius(radius);
            UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(head));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextColors((UI_Colors){ .text = theme->text });
            UI_SetNextText(StrFormat(&state->frameArena, TrF("%S color"), Prog_Tr(Prog_Options[state->colorOption].label)));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_Block *body = Prog_Box(UI_Flex(), UI_Flex(), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(body) {
            // Across the square saturation rises, and up it brightness.
            UI_SetNextPrefWidth(UI_Pixels(squareWidth));
            UI_SetNextPrefHeight(UI_Pixels(squareHeight));
            UI_SetNextChildrenPadding((UI_Padding){ line, line, line, line });
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(state->pickerSquare, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ squareWidth - 2 * line, squareHeight - 2 * line }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_Block *square = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerSquare")), UI_Flag_DrawImage | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable);
            UI_Interaction pick = UI_InteractionFromBlock(square);
            if (pick.pressed || (pick.active && pick.isDragging)) {
                f32 across = UI_Clamp((UI->mouse.x - square->rect.x0 - line) / MaxF32(1, squareWidth - 2 * line), 0, 1);
                f32 up = 1 - UI_Clamp((UI->mouse.y - square->rect.y0 - line) / MaxF32(1, squareHeight - 2 * line), 0, 1);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 1, 0, pick.pressOrder)->target = (u64)(across * 1e6f);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 2, 0, pick.pressOrder)->target = (u64)(up * 1e6f);
            }
            UI_Parent(square) {
                // A light ring around a dark one, which shows on either.
                f32 cx = floorf(line + state->pickerSaturation * (squareWidth - 2 * line)), cy = floorf(line + (1 - state->pickerBrightness) * (squareHeight - 2 * line));
                for (u32 r = 0; r < 2; ++r) {
                    f32 size = 2 * (ring + (f32)r * line);
                    UI_SetNextFloatingOffset((UI_Vec2){ cx - size * 0.5f, cy - size * 0.5f });
                    UI_SetNextPrefWidth(UI_Pixels(size));
                    UI_SetNextPrefHeight(UI_Pixels(size));
                    UI_SetNextCornerRadius(size * 0.5f);
                    UI_SetNextBorderThickness(line);
                    UI_SetNextColors((UI_Colors){ .border = r ? (R_Color){ 0, 0, 0, 0.5f } : (R_Color){ 1, 1, 1, 0.9f } });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
                }
            }
            Prog_Spacer(UI_Pixels(gap), UI_Pixels(squareHeight));
            UI_SetNextPrefWidth(UI_Pixels(strip));
            UI_SetNextPrefHeight(UI_Pixels(squareHeight));
            UI_SetNextChildrenPadding((UI_Padding){ line, line, line, line });
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextImage(state->pickerStrip, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ strip - 2 * line, squareHeight - 2 * line }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_Block *hues = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ColorPickerStrip")), UI_Flag_DrawImage | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable);
            UI_Interaction slide = UI_InteractionFromBlock(hues);
            if (slide.pressed || (slide.active && slide.isDragging)) {
                f32 up = 1 - UI_Clamp((UI->mouse.y - hues->rect.y0 - line) / MaxF32(1, squareHeight - 2 * line), 0, 1);
                Prog_QueueCommand(state, Prog_CommandKind_ColorPickerSet, 0, 0, slide.pressOrder)->target = (u64)(up * 1e6f);
            }
            UI_Parent(hues) {
                f32 at = floorf(line + (1 - state->pickerHue) * (squareHeight - 2 * line) - line * 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ -bevel * 0.5f, at });
                UI_SetNextPrefWidth(UI_Pixels(strip + bevel));
                UI_SetNextPrefHeight(UI_Pixels(line));
                UI_SetNextColors((UI_Colors){ .background = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog_Spacer(UI_Pixels(apart), UI_Pixels(squareHeight));
            UI_Block *side = Prog_Box(UI_Pixels(column), UI_Pixels(squareHeight), UI_Layout_Vertical, (R_Color){0}, 0);
            UI_Parent(side) {
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(box));
                UI_SetNextCornerRadius(bevel);
                UI_SetNextBorderThickness(line);
                UI_SetNextColors((UI_Colors){ .background = color, .border = theme->tabBorder });
                UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                Prog_Spacer(UI_Flex(), UI_Pixels(below));
                local_persist const String labels[7] = { SInit("H:"), SInit("S:"), SInit("B:"), SInit("R:"), SInit("G:"), SInit("B:"), SInit("#:") };
                local_persist const String greatest[6] = { SInit("360"), SInit("100%"), SInit("100%"), SInit("255"), SInit("255"), SInit("255") };
                for (u32 f = 1; f <= 7; ++f) {
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *row = Prog_Box(UI_Flex(), UI_Pixels(box), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(row) {
                        Prog_Label(labels[f - 1], UI_Pixels(label), box, 0, theme->text, 0);
                        b32 typing = state->pickerField == f;
                        UI_SetNextPrefWidth(f == 7 ? UI_Flex() : UI_Pixels(field));
                        UI_SetNextPrefHeight(UI_Pixels(box));
                        UI_SetNextCornerRadius(bevel);
                        UI_SetNextBorderThickness(line);
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = typing ? theme->selection : theme->tabBorder, .text = theme->text });
                        if (!typing) UI_SetNextText(Prog_PickerFieldText(state, &state->frameArena, f));
                        UI_Block *number = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "ColorPickerField/%u", f)),
                                                              UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable | UI_Flag_Clip | (typing ? UI_Flag_DrawBackground : UI_Flag_DrawText));
                        UI_Interaction press = UI_InteractionFromBlock(number);
                        if (press.pressed && !typing) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerEdit, f, 0, press.pressOrder);
                        if (typing) {
                            f32 wide = R_TextWidth(m->font, Prog_EditText(&state->pickerEdit));
                            f32 boxWidth = MaxF32(1, number->rect.x1 - number->rect.x0);
                            UI_Parent(number) Prog_EditContents(&state->pickerEdit, floorf((boxWidth - wide) * 0.5f), floorf((box - m->line) * 0.5f), true, m);
                        }
                        if (f < 7) {
                            Prog_Label(S("/"), UI_Pixels(slash), box, 0, theme->text, 0.5f);
                            UI_SetNextPrefWidth(UI_Flex());
                            UI_SetNextPrefHeight(UI_Pixels(box));
                            UI_SetNextCornerRadius(bevel);
                            UI_SetNextBorderThickness(line);
                            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                            UI_SetNextColors((UI_Colors){ .border = theme->separator, .text = theme->textDim });
                            UI_SetNextText(greatest[f - 1]);
                            UI_AddBlock(UI_Flag_DrawBorder | UI_Flag_DrawText);
                        }
                    }
                    Prog_Spacer(UI_Flex(), UI_Pixels(rowGap));
                }
                Prog_Spacer(UI_Flex(), UI_Flex());
                UI_Block *buttons = Prog_Box(UI_Flex(), UI_Pixels(button), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    for (u32 b = 0; b < 2; ++b) {
                        UI_Key key = UI_KeyFromStr(0, b ? S("ColorPickerCancel") : S("ColorPickerOk"));
                        b32 hot = UI->hotKey == key;
                        UI_SetNextPrefWidth(UI_Flex());
                        UI_SetNextPrefHeight(UI_Pixels(button));
                        UI_SetNextCornerRadius(bevel);
                        UI_SetNextBorderThickness(line);
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextColors((UI_Colors){ .background = theme->track, .border = hot ? theme->outlineHover : theme->tabBorder, .text = theme->text });
                        UI_SetNextText(b ? Tr("Cancel") : Tr("Ok"));
                        UI_Interaction click = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                        if (click.clicked) Prog_QueueCommand(state, b ? Prog_CommandKind_ColorPickerCancel : Prog_CommandKind_ColorPickerClose, 0, 0, click.clickOrder);
                        if (!b) Prog_Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(button));
                    }
                }
            }
        }
    }
}

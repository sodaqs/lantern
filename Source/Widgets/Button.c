// Buttons, their sizes and how they light.

// Icon buttons are squares of one size, with one rounding of their corners, throughout the app.
function f32 Prog_ToolbarButtonWidth(const Prog_Metrics *m) { return floorf(28.0f * m->scale + 0.5f); }
function f32 Prog_ButtonRadius(const Prog_Metrics *m) { return m->radius; }
function f32 Prog_ToolbarButtonHeight(const Prog_Metrics *m) { return Prog_ToolbarButtonWidth(m); }
// The sidebar's padding at its sides, Sonora's, where the sidebar's toggle stands off the window's left edge too.
function f32 Prog_SidebarPad(const Prog_Metrics *m) { return floorf(12.0f * m->scale + 0.5f); }
// How far into a sidebar row its icon or its section's title starts, and the room between an icon and its name.
function f32 Prog_SidebarIndent(const Prog_Metrics *m) { return floorf(8.0f * m->scale + 0.5f); }
// The sidebar's foot, its Settings row and the palette's button, 8 below the list and as far above the window's edge as it is from its side.
function f32 Prog_SidebarFooterHeight(const Prog_Metrics *m) { return m->row + floorf(8.0f * m->scale + 0.5f) + Prog_SidebarPad(m); }
function f32 Prog_SidebarIconGap(const Prog_Metrics *m) { return floorf(10.0f * m->scale + 0.5f); }
// The room the sidebar's toggle takes from the window's left edge: its padding, itself and a gap after it.
function f32 Prog_ToggleRoom(const Prog_Metrics *m) { return Prog_SidebarPad(m) + Prog_ToolbarButtonHeight(m) + floorf(8.0f * m->scale + 0.5f); }

// How far the button `key` is lit by the pointer, coming and going evenly, and how far it gives under a press, along a spring. Nothing is kept of
// a button the pointer is not on.
function Prog_Feel Prog_FeelOf(UI_Key key, b32 hot, b32 pressed)
{
    return (Prog_Feel){ Prog_Lit(UI_KeyFromStr(key, S("Hover")), hot || pressed, Prog_Motion_Hover), Prog_Sprung(UI_KeyFromStr(key, S("Press")), pressed, Prog_Spring_Press) };
}

// The layer of the text's color over a button that has none at rest.
function R_Color Prog_Wash(Prog_Feel feel)
{
    R_Color hover = Prog_HoverInk(feel.hover), pressed = Prog_Ink(MaxF32(Prog_Ink_Active, Prog_HoverInk(1).a));
    return Prog_Mix(hover, pressed, UI_Clamp(feel.press, 0, 1));
}

// What lights the row `key` of a list while it is `chosen`, by the keys or a press, and fainter while it is only `hot`, under the pointer: it
// comes and goes quickly, and nothing of it is drawn while it is clear.
function R_Color Prog_RowWash(UI_Key key, b32 chosen, b32 hot)
{
    f32 chose = Prog_Lit(UI_KeyFromStr(key, S("Chosen")), chosen, Prog_Motion_Row), over = Prog_Lit(UI_KeyFromStr(key, S("Hot")), hot, Prog_Motion_Row);
    R_Color chosenInk = Prog_Ink(Prog_Ink_Active * chose), overInk = Prog_HoverInk(over);
    return chosenInk.a > overInk.a ? chosenInk : overInk;
}

// The block added next gives under the press as `feel` has it: 3% smaller, with all that is in it.
function void Prog_SetNextGive(Prog_Feel feel) { UI_SetNextScale(1 - 0.03f * feel.press); }

// Text button that tints its text when hot and greys out when disabled, with a faint layer under the pointer. A NULL font uses the default one.
function UI_Interaction Prog_TextButton(String identity, String text, const R_Font *font, UI_Size width, f32 height, f32 padding,
                                        R_Color color, R_Color hotColor, R_Color disabledColor, b32 enabled, const Prog_Metrics *m)
{
    UI_Key key = UI_KeyFromStr(0, identity);
    Prog_Feel feel = Prog_FeelOf(key, enabled && UI->hotKey == key, enabled && UI->activeKey == key);
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    // The icon font sets its glyphs higher in their line than the text's, so an icon is moved down to center its ink in the wash, as
    // Prog_StatusIcon does in the bottom bar.
    b32 icon = font && (font == m->icons || font == m->iconsSmall);
    UI_SetNextChildrenPadding((UI_Padding){ padding, icon ? 2 * floorf(0.8f * m->scale + 0.5f) : 0, padding, 0 });
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    R_Color wash = Prog_Wash(feel);
    UI_SetNextCornerRadius(Prog_ButtonRadius(m));
    UI_SetNextColors((UI_Colors){ .background = wash, .text = enabled ? Prog_Mix(color, hotColor, feel.hover) : disabledColor });
    UI_SetNextText(text);
    Prog_SetNextGive(feel);
    if (font) UI_SetNextFont(font);
    UI_Block *block = UI_AddBlockFromKey(key, UI_Flag_DrawText | (wash.a > 0 ? UI_Flag_DrawBackground : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
    UI_Interaction result = UI_InteractionFromBlock(block);
    if (!enabled) result.clicked = false;
    return result;
}

function R_Color Prog_Fade(R_Color color, f32 opacity) { color.a *= opacity; return color; }

// `color` taken `into` of the way to the accent, as the list is while a drag would drop into its folder.
function R_Color Prog_DropWashed(R_Color color, f32 into)
{
    R_Color wash = Prog_CurrentTheme()->accent;
    return (R_Color){ color.r + (wash.r - color.r) * into, color.g + (wash.g - color.g) * into, color.b + (wash.b - color.b) * into, color.a + (1 - color.a) * into };
}

// The room at a button's sides, by how tall it is, and the font of its words: a small one's are the details'.
function f32 Prog__WordButtonPad(f32 height, const Prog_Metrics *m) { return floorf((height < 30.0f * m->scale ? 11.0f : 14.0f) * m->scale + 0.5f); }
function const R_Font *Prog__WordButtonFont(f32 height, const Prog_Metrics *m) { return height < 30.0f * m->scale ? m->detail : m->font; }

function f32 Prog_WordButtonWidth(String text, String icon, f32 height, const Prog_Metrics *m)
{
    return ceilf(R_TextWidth(Prog__WordButtonFont(height, m), text)) + 2 * Prog__WordButtonPad(height, m) + (icon.length ? floorf(18.0f * m->scale + 0.5f) : 0);
}

// A button with words, and an `icon` before them where it has one, `height` tall and filled as `kind` says: one of a filled color loses a little
// of it under the pointer, and one of the text's color gains.
function UI_Interaction Prog_WordButton(UI_Key key, String text, String icon, Prog_ButtonKind kind, f32 height, b32 enabled, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const R_Font *font = Prog__WordButtonFont(height, m);
    Prog_Feel feel = Prog_FeelOf(key, enabled && UI->hotKey == key, enabled && UI->activeKey == key);
    f32 pad = Prog__WordButtonPad(height, m), press = UI_Clamp(feel.press, 0, 1);
    R_Color fill = Prog_Wash(feel), ink = theme->text, edge = {0};
    if (kind == Prog_ButtonKind_Primary || kind == Prog_ButtonKind_Danger) {
        fill = kind == Prog_ButtonKind_Danger ? theme->danger : theme->accent;
        ink = Prog_InkOn(fill);
        fill = Prog_Mix(fill, Prog_DarkTheme() ? (R_Color){ 0, 0, 0, 1 } : (R_Color){ 1, 1, 1, 1 }, 0.12f * feel.hover + 0.06f * press);
    } else if (kind == Prog_ButtonKind_Soft) {
        fill = Prog_Ink(Prog_Ink_Soft + 0.035f * feel.hover + 0.03f * press);
    } else if (kind == Prog_ButtonKind_Outline) {
        edge = Prog_ControlEdge(feel.hover);
    }
    UI_SetNextPrefWidth(UI_Pixels(Prog_WordButtonWidth(text, icon, height, m)));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad - (icon.length ? floorf(2.0f * m->scale + 0.5f) : 0), 0, pad, 0 });
    UI_SetNextCornerRadius(height < 30.0f * m->scale ? m->radius : m->control);
    UI_SetNextBorderThickness(MaxF32(1, floorf(m->scale + 0.5f)));
    UI_SetNextColors((UI_Colors){ .background = fill, .border = edge });
    UI_SetNextOpacity(enabled ? 1 : Prog_DisabledOpacity);
    Prog_SetNextGive(feel);
    UI_Block *button = UI_AddBlockFromKey(key, (fill.a > 0 ? UI_Flag_DrawBackground : 0) | (edge.a > 0 ? UI_Flag_DrawBorder : 0) | (enabled ? UI_Flag_LeftMouseClickable : 0));
    UI_Parent(button) {
        if (icon.length) {
            UI_SetNextFont(m->iconsMedium);
            Prog_Label(icon, UI_Pixels(floorf(20.0f * m->scale + 0.5f)), height, 0, kind == Prog_ButtonKind_Primary || kind == Prog_ButtonKind_Danger ? ink : theme->icon, 0);
        }
        UI_SetNextFont(font);
        Prog_Label(text, UI_Flex(), height, 0, ink, 0.5f);
    }
    UI_Interaction result = UI_InteractionFromBlock(button);
    if (!enabled) result.clicked = false;
    return result;
}

// A dialog's answers.
function f32 Prog_DialogButtonHeight(const Prog_Metrics *m) { return Prog_Roomy(m->font, 34.0f, 2.3f, m->scale); }
function f32 Prog_DialogButtonWidth(String text, const Prog_Metrics *m) { return Prog_WordButtonWidth(text, (String){0}, Prog_DialogButtonHeight(m), m); }
function UI_Interaction Prog_DialogButton(UI_Key key, String text, Prog_ButtonKind kind, b32 enabled, const Prog_Metrics *m)
{
    return Prog_WordButton(key, text, (String){0}, kind, Prog_DialogButtonHeight(m), enabled, m);
}

// The button that does what a line of the inspector is for, as Convert.
function f32 Prog__ActionButtonHeight(const Prog_Metrics *m) { return Prog_Roomy(m->detail, 26.0f, 1.8f, m->scale); }
function f32 Prog_ActionButtonWidth(String text, const Prog_Metrics *m) { return Prog_WordButtonWidth(text, (String){0}, Prog__ActionButtonHeight(m), m); }
function UI_Interaction Prog_ActionButton(String identity, String text, b32 enabled, const Prog_Metrics *m)
{
    return Prog_WordButton(UI_KeyFromStr(0, identity), text, (String){0}, Prog_ButtonKind_Soft, Prog__ActionButtonHeight(m), enabled, m);
}

// A button of the Settings screen.
function UI_Interaction Prog_SettingsButton(String identity, String label, String icon, b32 enabled, const Prog_Metrics *m)
{
    return Prog_WordButton(UI_KeyFromStr(0, identity), label, icon, Prog_ButtonKind_Outline, Prog_RowHeight(m->font, m->scale), enabled, m);
}

function f32 Prog_StripHeight(const Prog_Metrics *m) { return m->bar - floorf(0.8f * m->scale + 0.5f); }

// A strip along the window's top: a little shorter while the window is maximized, so that the tabs reach the top edge.
function f32 Prog_TitleStripHeight(const Prog_Metrics *m) { return Prog_StripHeight(m) - (PlatformWindowIsMaximized() ? floorf(1.6f * m->scale + 0.5f) : 0); }

// An icon that is a button, as a toolbar's are, in `color` and lit under the pointer.
function UI_Interaction Prog_IconButton(String identity, String icon, R_Color color, b32 enabled, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    return Prog_TextButton(identity, icon, m->icons, UI_Pixels(Prog_ToolbarButtonWidth(m)), Prog_ToolbarButtonHeight(m), 0, color, theme->text, theme->iconDisabled, enabled, m);
}

// The close button of popups, cards and lists, one size and look everywhere: a toolbar button's, with the icon font's cross.
function UI_Interaction Prog_CloseButton(String identity, const Prog_Metrics *m)
{
    return Prog_IconButton(identity, Icon_X, Prog_CurrentTheme()->icon, true, m);
}

// The middle of the cross Prog_CloseCross draws in a box `width` by `height`.
function UI_Vec2 Prog_CloseCrossMiddle(f32 width, f32 height, const Prog_Metrics *m)
{
    f32 size = floorf(8.0f * m->scale + 0.5f), rows = size + 1;
    return (UI_Vec2){ floorf((width - size) * 0.5f) + size * 0.5f, floorf((height - rows) * 0.5f) + rows * 0.5f };
}

// The tab's close cross, centered in the block being built, `width` by `height`: two crisp diagonal strokes drawn a pixel at a time, each row two
// solid pixels with a faint one on either side, rather than the icon font's softer glyph.
function void Prog_CloseCross(f32 width, f32 height, R_Color color, const Prog_Metrics *m)
{
    f32 s = m->scale, size = floorf(8.0f * s + 0.5f), half = 0.628f * s, reach = 5.6f * s;
    i32 columns = (i32)size, rows = (i32)size + 1;
    f32 left = floorf((width - size) * 0.5f), top = floorf((height - (f32)rows) * 0.5f), cx = size * 0.5f, cy = (f32)rows * 0.5f;
    for (i32 y = 0; y < rows; ++y) {
        for (i32 x = 0; x < columns; ++x) {
            f32 px = (f32)x + 0.5f - cx, py = (f32)y + 0.5f - cy, ink = 0;
            // Each stroke by its distance across from the pixel's middle, faded where it ends.
            for (u32 stroke = 0; stroke < 2; ++stroke) {
                f32 across = fabsf(stroke ? px + py : px - py) * 0.70710678f, along = fabsf(stroke ? px - py : px + py) * 0.70710678f;
                ink += UI_Clamp((half - across) * 1.16f + 0.5f, 0, 1) * UI_Clamp(reach - along, 0, 1);
            }
            if (ink < 0.04f) continue;
            R_Color shade = color;
            shade.a *= MinF32(ink, 1);
            UI_SetNextFloatingOffset((UI_Vec2){ left + (f32)x, top + (f32)y });
            UI_SetNextPrefWidth(UI_Pixels(1));
            UI_SetNextPrefHeight(UI_Pixels(1));
            UI_SetNextColors((UI_Colors){ .background = shade });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
}

// A key as it is on the keyboard, for the tips and the palette, centered in a slot `slotHeight` tall: a faint cap with no edge, as wide as it is
// tall at least. `lit` draws it for a highlighted row, and `idle` fades it for a hotkey that does nothing now, as a key that types while
// letters filter, rather than marking it as an error.
function f32 Prog_ChipHeight(const Prog_Metrics *m) { return floorf(m->line * 1.25f + 0.5f); }
function f32 Prog_ChipWidth(String text, const Prog_Metrics *m)
{
    return MaxF32(ceilf(R_TextWidth(m->detail, text)) + 2 * floorf(6.0f * m->scale + 0.5f), Prog_ChipHeight(m));
}

function void Prog_Chip(String text, f32 slotHeight, b32 lit, b32 idle, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Pixels(Prog_ChipWidth(text, m)));
    UI_SetNextPrefHeight(UI_Pixels(slotHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) {
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(Prog_ChipHeight(m)));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(5.0f * m->scale + 0.5f));
        UI_SetNextFont(m->detail);
        if (idle) UI_SetNextOpacity(Prog_DisabledOpacity);
        UI_SetNextColors((UI_Colors){ .background = Prog_Ink(lit ? 0.13f : 0.08f), .text = lit ? theme->text : theme->textDim });
        UI_SetNextText(text);
        UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
    }
}

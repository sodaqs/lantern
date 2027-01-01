// Buttons, their sizes and how they light.

// Icon buttons are squares of one size, with one rounding of their corners, throughout the app.
// Sonora's small controls: 26 pixels square, rounded by 6.
function f32 Prog__ToolbarButtonWidth(const Prog_Metrics *m) { return floorf(26.0f * m->scale + 0.5f); }
function f32 Prog__ButtonRadius(const Prog_Metrics *m) { return floorf(6.0f * m->scale + 0.5f); }
function f32 Prog__ToolbarButtonHeight(const Prog_Metrics *m) { return floorf(26.0f * m->scale + 0.5f); }
// The sidebar's padding at its sides, Sonora's, where the sidebar's toggle stands off the window's left edge too.
function f32 Prog__SidebarPad(const Prog_Metrics *m) { return floorf(12.0f * m->scale + 0.5f); }
// How far into a sidebar row its icon or its section's title starts, and the room between an icon and its name.
function f32 Prog__SidebarIndent(const Prog_Metrics *m) { return floorf(8.0f * m->scale + 0.5f); }
// The sidebar's foot, its Settings row and the palette's button, 8 below the list and 10 above the window's edge.
function f32 Prog__SidebarFooterHeight(const Prog_Metrics *m) { return m->row + floorf(8.0f * m->scale + 0.5f) + floorf(10.0f * m->scale + 0.5f); }
function f32 Prog__SidebarIconGap(const Prog_Metrics *m) { return floorf(10.0f * m->scale + 0.5f); }
// The room the sidebar's toggle takes from the window's left edge: its padding, itself and a gap after it.
function f32 Prog__ToggleRoom(const Prog_Metrics *m) { return Prog__SidebarPad(m) + Prog__ToolbarButtonHeight(m) + floorf(8.0f * m->scale + 0.5f); }

// A button's wash of `wash`, the selection color for most: faint under the pointer and fading out after it, and solid while pressed,
// easing both ways. Its animations are kept only while there is something to show.
function R_Color Prog__ButtonWash(UI_Key key, b32 hot, b32 pressed, R_Color wash)
{
    UI_Key hoverKey = UI_KeyFromStr(key, S("Hover")), pressKey = UI_KeyFromStr(key, S("Press"));
    f32 hover = hot || pressed || UI_Kept(hoverKey) > 0.01f ? UI_Fall(hoverKey, hot || pressed ? 1.0f : 0.0f) : 0;
    f32 press = pressed || UI_Kept(pressKey) > 0.01f ? UI_Animate(pressKey, pressed ? 1.0f : 0.0f, 0) : 0;
    f32 amount = Prog_CurrentTheme()->hoverAmount.r;
    wash.a *= amount * hover + (1 - amount * hover) * press;
    return wash;
}

// Text button that tints its text when hot and greys out when disabled, washed in `washColor` under the pointer.
// A NULL font uses the default one.
// `clickable` says the buttons that press it, the left one or more.
function UI_Interaction Prog__WashedButtonBy(String identity, String text, const R_Font *font, UI_Size width, f32 height, f32 padding, R_Color color, R_Color hotColor,
                                             R_Color disabledColor, R_Color washColor, b32 enabled, UI_Flags clickable, const Prog_Metrics *m)
{
    UI_Key key = UI_KeyFromStr(0, identity);
    b32 hot = enabled && UI->hotKey == key, pressed = enabled && UI->activeKey == key;
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    // The icon font sets its glyphs higher in their line than the text's, so an icon is moved down to center its ink in the wash, as
    // Prog__StatusIcon does in the bottom bar.
    b32 icon = font && (font == m->icons || font == m->iconsSmall);
    UI_SetNextChildrenPadding((UI_Padding){ padding, icon ? 2 * floorf(0.8f * m->scale + 0.5f) : 0, padding, 0 });
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    R_Color wash = Prog__ButtonWash(key, hot, pressed, washColor);
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    UI_SetNextColors((UI_Colors){ .background = wash, .text = !enabled ? disabledColor : hot || pressed ? hotColor : color });
    UI_SetNextText(text);
    if (font) UI_SetNextFont(font);
    UI_Block *block = UI_AddBlockFromKey(key, UI_Flag_DrawText | (wash.a > 0 ? UI_Flag_DrawBackground : 0) | (enabled ? clickable : 0));
    UI_Interaction result = UI_InteractionFromBlock(block);
    if (!enabled) result.clicked = false;
    return result;
}

function UI_Interaction Prog__WashedButton(String identity, String text, const R_Font *font, UI_Size width, f32 height, f32 padding,
                                           R_Color color, R_Color hotColor, R_Color disabledColor, R_Color washColor, b32 enabled, const Prog_Metrics *m)
{
    return Prog__WashedButtonBy(identity, text, font, width, height, padding, color, hotColor, disabledColor, washColor, enabled, UI_Flag_LeftMouseClickable, m);
}

// Under the pointer, the same wash of the selection color as a hovered row.
function UI_Interaction Prog__TextButton(String identity, String text, const R_Font *font, UI_Size width, f32 height, f32 padding,
                                         R_Color color, R_Color hotColor, R_Color disabledColor, b32 enabled, const Prog_Metrics *m)
{
    return Prog__WashedButton(identity, text, font, width, height, padding, color, hotColor, disabledColor, Prog_CurrentTheme()->selection, enabled, m);
}

function R_Color Prog__Fade(R_Color color, f32 opacity) { color.a *= opacity; return color; }

// `color` taken `into` of the way to the selection color, as the list is while a drag would drop into its folder.
function R_Color Prog__DropWashed(R_Color color, f32 into)
{
    R_Color wash = Prog_CurrentTheme()->selection;
    return (R_Color){ color.r + (wash.r - color.r) * into, color.g + (wash.g - color.g) * into, color.b + (wash.b - color.b) * into, color.a + (1 - color.a) * into };
}

function f32 Prog__DialogButtonWidth(String text, const Prog_Metrics *m) { return MaxF32(R_TextWidth(m->font, text) + 2 * floorf(m->inset * 1.5f), m->line * 5); }

// A dialog's answer: filled with `fill` and outlined in it, the fill stronger under the pointer and when pressed, as wide as a short word at least.
function UI_Interaction Prog__DialogButton(UI_Key key, String text, R_Color color, R_Color fill, const Prog_Metrics *m)
{
    R_Color wash = Prog__ButtonWash(key, UI->hotKey == key, UI->activeKey == key, fill), background = fill, border = fill;
    background.a = MinF32(1, fill.a + wash.a);
    border.a = MinF32(1, fill.a * 2.5f);
    UI_SetNextPrefWidth(UI_Pixels(Prog__DialogButtonWidth(text, m)));
    UI_SetNextPrefHeight(UI_Pixels(floorf(m->bar * 0.9f)));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextCornerRadius(m->radius * 2);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = background, .border = border, .text = color });
    UI_SetNextText(text);
    return UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_LeftMouseClickable));
}

// The button that does what a line of the inspector is for, as Convert: outlined and filled faintly in the text's color, as a dialog's Cancel is,
// the fill stronger under the pointer and when pressed, in the details' font; dim where it cannot be pressed.
function f32 Prog__ActionButtonWidth(String text, const Prog_Metrics *m) { return R_TextWidth(m->detail, text) + 2 * floorf(9.6f * m->scale + 0.5f); }

function UI_Interaction Prog__ActionButton(String identity, String text, b32 enabled, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    R_Color tint = enabled ? theme->text : theme->textDim, fill = Prog__Fade(tint, 0.08f), border = Prog__Fade(tint, 0.22f);
    fill.a = MinF32(1, fill.a + Prog__ButtonWash(key, enabled && UI->hotKey == key, enabled && UI->activeKey == key, fill).a);
    UI_SetNextPrefWidth(UI_Pixels(Prog__ActionButtonWidth(text, m)));
    UI_SetNextPrefHeight(UI_Pixels(floorf(23.2f * m->scale + 0.5f)));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextCornerRadius(floorf(4.8f * m->scale + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = fill, .border = border, .text = enabled ? theme->text : theme->textDim });
    UI_SetNextText(text);
    UI_SetNextFont(m->detail);
    UI_Interaction result = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_DrawText | UI_Flag_DrawBackground | UI_Flag_DrawBorder | (enabled ? UI_Flag_LeftMouseClickable : 0)));
    if (!enabled) result.clicked = false;
    return result;
}

function f32 Prog__StripHeight(const Prog_Metrics *m) { return m->bar - floorf(0.8f * m->scale + 0.5f); }

// A strip along the window's top: a little shorter while the window is maximized, so that the tabs reach the top edge.
function f32 Prog__TitleStripHeight(const Prog_Metrics *m) { return Prog__StripHeight(m) - (PlatformWindowIsMaximized() ? floorf(1.6f * m->scale + 0.5f) : 0); }

function void Prog__ToolbarButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Interaction interaction = Prog__TextButton(identity, icon, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                  theme->icon, theme->text, theme->iconDisabled, enabled, m);
    if (enabled) Prog__NoteTooltip(state, kind, (String){0});
    if (interaction.hot) state->hotToolbarCommand = (u16)kind;
    if (interaction.clicked) Prog_QueueCommand(state, kind, 0, 0, interaction.clickOrder);
}

// The close button of popups, cards and lists, one size and look everywhere: a toolbar button's, with the icon font's cross.
function UI_Interaction Prog__CloseButton(String identity, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    return Prog__TextButton(identity, Icon_X, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0, theme->icon, theme->text, theme->iconDisabled, true, m);
}

// Icon button inside a bottom pill; `on` shows a toggle that is set.
function void Prog__PillButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 on, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Interaction interaction = Prog__TextButton(identity, icon, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                  on ? theme->text : theme->icon, theme->text, theme->iconDisabled, true, m);
    Prog__NoteTooltip(state, kind, (String){0});
    if (interaction.clicked) Prog_QueueCommand(state, kind, 0, 0, interaction.clickOrder);
}

// A panel's tab strip `width` wide: one tab per slot, the shown one filled like the toolbar it joins, the others parted by faint lines.
// Tabs share the strip's width up to a fixed size, and dragging one moves it between the others.
// In the title bar (`caption`) the strip's empty space moves the window; `lead` puts the sidebar button first while the sidebar is hidden, and `controls` the window buttons last.
// The tab's close cross, centered in the block being built, `width` by `height`: two crisp diagonal strokes drawn a pixel at a time, each row two
// solid pixels with a faint one on either side, rather than the icon font's softer glyph.
// The middle of the cross Prog__CloseCross draws in a box `width` by `height`.
function UI_Vec2 Prog__CloseCrossMiddle(f32 width, f32 height, const Prog_Metrics *m)
{
    f32 size = floorf(8.0f * m->scale + 0.5f), rows = size + 1;
    return (UI_Vec2){ floorf((width - size) * 0.5f) + size * 0.5f, floorf((height - rows) * 0.5f) + rows * 0.5f };
}

function void Prog__CloseCross(f32 width, f32 height, R_Color color, const Prog_Metrics *m)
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
                ink += UI__Clamp((half - across) * 1.16f + 0.5f, 0, 1) * UI__Clamp(reach - along, 0, 1);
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

// A key chip as the menus and the palette show hotkeys, centered in a slot `slotHeight` tall; `lit` draws it for a highlighted row, and `idle`
// fades it for a hotkey that does nothing now, as a key that types while letters filter, rather than marking it as an error.
function void Prog__Chip(String text, f32 slotHeight, b32 lit, b32 idle, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 pad = floorf(4.8f * m->scale + 0.5f), height = floorf(m->line * 1.35f + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(MaxF32(R_TextWidth(m->detail, text) + 2 * pad, floorf(30.4f * m->scale + 0.5f))));
    UI_SetNextPrefHeight(UI_Pixels(slotHeight));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *slot = UI_AddBlock(0);
    UI_Parent(slot) {
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(4.0f * m->scale + 0.5f));
        UI_SetNextBorderThickness(0.8f * m->scale);
        UI_SetNextFont(m->detail);
        if (idle) UI_SetNextOpacity(0.45f);
        UI_SetNextColors((UI_Colors){ .background = theme->track, .border = lit ? theme->text : theme->outline, .text = lit ? theme->text : theme->icon });
        UI_SetNextText(text);
        UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_DrawText);
    }
}

// A button of the Settings screen, Sonora's outlined one: 32 tall, rounded as the small buttons are, washed under the pointer.
function UI_Interaction Prog__SettingsButton(String identity, String label, String icon, b32 enabled, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    f32 s = m->scale, height = Prog_RowHeight(m->font, s), pad = floorf(12.0f * s + 0.5f), glyph = icon.length ? floorf(22.0f * s + 0.5f) : 0;
    R_Color wash = Prog__ButtonWash(key, enabled && UI->hotKey == key, enabled && UI->activeKey == key, theme->selection);
    UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(m->font, label)) + 2 * pad + glyph));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad - (glyph > 0 ? floorf(4.0f * s + 0.5f) : 0), 0, pad, 0 });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    UI_SetNextBorderThickness(MaxF32(1, floorf(s + 0.5f)));
    UI_SetNextColors((UI_Colors){ .background = wash, .border = theme->outline });
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | (enabled ? UI_Flag_LeftMouseClickable : 0));
    UI_Parent(button) {
        R_Color ink = enabled ? theme->text : theme->textDim;
        if (glyph > 0) {
            UI_SetNextFont(m->iconsMedium);
            Prog__Label(icon, UI_Pixels(glyph), height, 0, enabled ? theme->icon : theme->iconDisabled, 0);
        }
        Prog__Label(label, UI_Flex(), height, 0, ink, 0);
    }
    UI_Interaction result = UI_InteractionFromBlock(button);
    if (!enabled) result.clicked = false;
    return result;
}

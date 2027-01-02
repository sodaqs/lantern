// The strip of tabs, the window's buttons beside it, and the tab being dragged.

// Windows' caption buttons are 46 pixels wide at 100%.
function f32 Prog_WindowButtonWidth(f32 scale) { return floorf(46.0f * scale + 0.5f); }

// A window button at the strip's right end, as Windows draws its caption buttons: the wash under the pointer fills the button's whole cell,
// square and flush with its neighbors and the window's edges, and the close button turns the solid system red with a white cross.
// The glyphs are drawn as Windows draws its own caption buttons', rather than taken from the icon font: thin one-pixel strokes in a 10 px
// square each, so that the three match one another and the system's other windows.
function void Prog_CaptionButton(Prog_State *state, String identity, Prog_WindowButton kind, Prog_CommandKind command, f32 width, f32 height, f32 scale,
                                 const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    b32 hot = UI->hotKey == key;
    b32 close = kind == Prog_WindowButton_Close;
    R_Color background = theme->selection;
    background.a *= theme->hoverAmount.r;
    R_Color ink = hot ? theme->text : Prog_CaptionInk(theme);
    if (close) {
        background = (R_Color){ 196.0f / 255.0f, 43.0f / 255.0f, 28.0f / 255.0f, 1 };
        if (hot) ink = (R_Color){ 1, 1, 1, 1 };
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
    UI_Interaction interaction = UI_InteractionFromBlock(button);
    if (interaction.clicked) Prog_QueueCommand(state, command, 0, 0, interaction.clickOrder);
    UI_Parent(button) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextColors((UI_Colors){ .background = background });
        UI_Block *face = UI_AddBlock(UI_Flag_Floating | (hot ? UI_Flag_DrawBackground : 0));
        // The glyph's square on whole pixels in the middle of the button.
        f32 glyph = floorf(10.0f * scale + 0.5f), stroke = MaxF32(1, floorf(scale + 0.5f));
        f32 gx = floorf((width - glyph) * 0.5f), gy = floorf((height - glyph) * 0.5f);
        UI_Parent(face) {
            if (kind == Prog_WindowButton_Minimize) {
                Prog_IconRect(gx, gy + floorf((glyph - stroke) * 0.5f), glyph, stroke, ink, 0, 0);
            } else if (kind == Prog_WindowButton_Maximize) {
                Prog_IconRect(gx, gy, glyph, glyph, ink, stroke, 0);
            } else if (kind == Prog_WindowButton_Restore) {
                // A square in front of another, of which only the top and right edges show; lines rather than a covered square, which a
                // translucent theme would show through.
                f32 offset = floorf(2.0f * scale + 0.5f), size = glyph - offset;
                Prog_IconRect(gx, gy + offset, size, size, ink, stroke, 0);
                Prog_IconRect(gx + offset, gy, size, stroke, ink, 0, 0);
                Prog_IconRect(gx + glyph - stroke, gy, stroke, size, ink, 0, 0);
            } else {
                // The cross's two strokes corner to corner, through the corner pixels' middles so that they stay crisp.
                f32 half = stroke * 0.5f;
                for (u32 i = 0; i < 2; ++i) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                    UI_SetNextPrefWidth(UI_Pixels(width));
                    UI_SetNextPrefHeight(UI_Pixels(height));
                    UI_SetNextLine((UI_Vec2){ gx + half, i ? gy + glyph - half : gy + half }, (UI_Vec2){ gx + glyph - half, i ? gy + half : gy + glyph - half }, stroke);
                    UI_SetNextColors((UI_Colors){ .background = ink });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawLine);
                }
            }
        }
    }
}

// The Settings screen's tab follows the panel's, in the slot past them.
function UI_Key Prog__TabKey(Prog_State *state, u32 slot)
{
    if (slot >= state->panel.tabCount) return UI_KeyFromStr(0, S("Tab/Settings"));
    return UI_KeyFromStr(0, StrFormat(&state->frameArena, "Tab/%" PRIu64, state->panel.tabs[slot].id));
}

// Under the pointer, itself or its close button; false past either end of the strip.
function b32 Prog__TabHot(Prog_State *state, i64 slot)
{
    if (slot < 0 || slot >= state->panel.tabCount + (state->settings.open ? 1 : 0)) return false;
    UI_Key key = Prog__TabKey(state, (u32)slot);
    return UI->hotKey == key || UI->hotKey == UI_KeyFromStr(key, S("Close"));
}

// The strip's line under it from `x0` to `x1`, which the shown tab opens into the toolbar; it is as thick as the sidebar's edge it meets.
function void Prog__StripLine(f32 x0, f32 x1, f32 y, const Prog_Metrics *m)
{
    if (x1 <= x0) return;
    UI_SetNextFloatingOffset((UI_Vec2){ x0, y - m->separator });
    UI_SetNextPrefWidth(UI_Pixels(x1 - x0));
    UI_SetNextPrefHeight(UI_Pixels(m->separator));
    UI_SetNextColors((UI_Colors){ .background = Prog_CurrentTheme()->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// Empty title bar space, under everything else on it, which moves the window and maximizes it on a double click.
function void Prog_Caption(Prog_State *state, String identity, f32 width, f32 height, f32 y)
{
    UI_SetNextFloatingOffset((UI_Vec2){ 0, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Interaction caption = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, identity), UI_Flag_Floating | UI_Flag_LeftMouseClickable));
    if (caption.pressed && caption.button == MouseButton_Left) {
        Prog_Command *command = Prog_QueueCommand(state, caption.pressCount == 2 ? Prog_CommandKind_WindowToggleMaximize : Prog_CommandKind_WindowMove, 0, 0, caption.pressOrder);
        command->panel = 0;
    }
}

function void Prog_SidebarToggle(Prog_State *state, f32 button, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The size of the other title bar squares, in the middle of the room it is given across; as tall as itself, so that the strip centers it as
    // it does the main menu's, rather than a pixel lower where a taller box would leave an odd pixel under it.
    f32 side = MinF32(button, Prog_ToolbarButtonHeight(m));
    UI_SetNextPrefWidth(UI_Pixels(button));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_Interaction toggle = Prog_TextButton(S("ToggleQuickAccess"), Icon_PanelLeft, m->icons, UI_Pixels(side), side, 0, Prog_CaptionInk(theme), theme->text, theme->iconDisabled, true, m);
        if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_ToggleQuickAccess, 0, 0, toggle.clickOrder)->panel = 0;
    }
}

// Where a dragged tab would go in a strip, at the floating offset set before: a tab-shaped slot washed in the selection color and outlined with it.
function void Prog__TabPlaceholder(f32 width, f32 height, f32 radius, f32 stroke, f32 hang, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Pixels(width + m->separator));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenPadding((UI_Padding){0});
    UI_Block *slot = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(slot) {
        R_Color fill = theme->selection;
        fill.a *= theme->hoverAmount.r;
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height + hang));
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness(stroke);
        UI_SetNextColors((UI_Colors){ .background = fill, .border = theme->selection });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    }
}

// A tab strip as it is put together: what shows in it, and the sizes its parts share.
typedef struct Prog__Strip {
    UI_Block *block;
    f32 width, scale;
    b32 caption;      // it is the title bar
    b32 atRight;      // at the window's top right, where the menus open that a hotkey opens
    b32 controls;     // with the window's buttons, where the system leaves them to the window
    b32 rounded;      // tabs are rounded rectangles apart from one another rather than classic ones
    b32 settings;     // the Settings screen shows its own tab after the panel's
    R_Color sheet;    // the tint a shown tab has over a see-through window
    f32 bar, top, height, inner, stroke, edge, button, leadWidth, lineStart, controlWidth;
    f32 pillTop, pillPad, pillHeight, pillRadius, pillInset;
    f32 washHeight, addWidth, addLead, plus;
    f32 room;         // what the tabs have of its width
    u64 panelId;
    u32 slotCount;
    u32 dropSlot;     // where a tab dragged over the strip would go, which a placeholder marks
    b32 placeholder;
    f32 slot, slotSlide, tabWidth, tabInset, tabTop, tabRadius, hang, flare;
    f32 shownX;       // where the shown tab is, or -1
} Prog__Strip;

typedef struct Prog__StripTab {
    u32 index;
    b32 own;          // it is the Settings screen's
    b32 shown, hot;
    b32 lit;          // for its menu
    b32 washed;
    String path;
    UI_Key key, closeKey;
} Prog__StripTab;

// Measures `strip`, `lead` and `corner` as Prog_TabStrip says.
function void Prog__StripMeasure(Prog_State *state, Prog__Strip *strip, b32 flush, f32 lead, f32 corner, const Prog_Metrics *m)
{
    // The tab's outline, a little thinner than the strip's line, runs a pixel in from its sides.
    strip->stroke = m->stroke, strip->edge = floorf(0.8f * strip->scale + 0.5f);
    strip->button = floorf(m->bar * 0.75f);
    strip->leadWidth = MaxF32(lead, floorf(6.0f * strip->scale + 0.5f));
    // The line starts past the sheet's corner, and a classic tab's curved side clear of it.
    strip->lineStart = corner > m->separator ? corner - m->separator : 0;
    if (strip->lineStart > 0 && state->options.tabStyle != Prog_TabStyle_Rounded) {
        strip->leadWidth = MaxF32(strip->leadWidth, strip->lineStart + floorf(4.0f * strip->scale + 0.5f) + floorf(m->radius - 0.5f) + strip->stroke);
    }
    // The strip at the window's top right has the window's buttons where the system leaves them to the window, and the menus that a
    // hotkey opens open under it.
    strip->controls = strip->atRight && PlatformWindowHasButtons();
    strip->controlWidth = Prog_WindowButtonWidth(strip->scale);
    // A rounded tab is a pill as far from the strip's line as from its top (from the screen's edge in a maximized window), a few pixels
    // in from its slot's sides: the slots meet, so that the pointer finds a tab anywhere along the strip, while the pills stand apart.
    strip->rounded = state->options.tabStyle == Prog_TabStyle_Rounded;
    // The strip's line is drawn in the last row of the tabs' height, so the gap under a pill counts it in.
    f32 pillGap = flush ? floorf(4.0f * strip->scale + 0.5f) : strip->top;
    strip->pillTop = flush ? pillGap : 0, strip->pillPad = pillGap + m->separator;
    strip->pillHeight = MaxF32(0, strip->bar - strip->top - strip->pillTop - strip->pillPad);
    strip->pillRadius = floorf(8.0f * strip->scale + 0.5f);
    strip->pillInset = MaxF32(1, floorf(1.6f * strip->scale + 0.5f));
    // With rounded tabs the plus is a square as tall as a pill, as far from the last tab as the tabs are from each other; with classic tabs
    // a square as tall as a tab's close button, a couple of pixels past the last tab: level with the close button, its wash stays clear
    // of the shown tab's sides, which curve out only at the strip's line.
    strip->washHeight = floorf(23.2f * strip->scale + 0.5f);
    strip->addWidth = strip->rounded ? strip->pillHeight : strip->washHeight;
    strip->addLead = strip->rounded ? 0 : floorf(2.0f * strip->scale + 0.5f);
    strip->plus = strip->rounded ? strip->pillHeight + 2 * strip->pillInset : strip->addLead + strip->addWidth;
    f32 listWidth = state->options.showTabList ? strip->button : 0;
    strip->room = MaxF32(0, strip->width - strip->leadWidth - strip->plus - listWidth - m->inset - (strip->controls ? strip->controlWidth * 3 : 0));
}

// A tab dragged over the strip goes into the slot nearest the pointer, which a placeholder marks unless it would stay where it is.
function void Prog__StripTakeDrop(Prog_State *state, Prog__Strip *strip, const Prog_Metrics *m)
{
    // Another window's tab makes room the same way, where that window says the pointer is.
    b32 foreign = !state->browser.tabDrag && state->browser.foreignDrag;
    UI_Vec2 pointer = foreign ? state->browser.foreignPoint : UI->mouse;
    b32 dropHere = !strip->settings && (state->browser.tabDrag || foreign) && UI_Contains(strip->block->rect, pointer);
    f32 slotGuess = floorf(MinF32(m->line * 12.25f, strip->room / (f32)(state->panel.tabCount + 1)));
    strip->dropSlot = dropHere && slotGuess > 0 ? (u32)UI_Clamp(floorf((pointer.x - strip->block->rect.x0 - strip->leadWidth) / slotGuess + 0.5f), 0, (f32)state->panel.tabCount) : 0;
    b32 stays = !foreign && state->browser.tabDrop.fromPanel == strip->panelId && (strip->dropSlot == state->browser.tabDrop.fromSlot || strip->dropSlot == state->browser.tabDrop.fromSlot + 1);
    strip->placeholder = dropHere && !stays;
    if (dropHere && foreign) {
        state->browser.foreignOver = true;
        state->browser.foreignPanel = strip->panelId;
        state->browser.foreignSlot = strip->dropSlot;
    } else if (dropHere) {
        state->browser.tabDrop.kind = Prog_TabDrop_Strip;
        state->browser.tabDrop.panel = strip->panelId;
        state->browser.tabDrop.slot = strip->dropSlot;
    }
}

// What a tab under the pointer does: shows, closes, opens its menu or is dragged. True while it is lit for its menu.
function b32 Prog__TabPresses(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab, UI_Block *block)
{
    UI_Interaction interaction = UI_InteractionFromBlock(block);
    // A tab is shown on the left button's release, so that one dragged away, as into a split, leaves the shown tab as it was; the right
    // button's press shows it at once, for its menu, which acts on the shown tab.
    b32 still = UI_DistanceSquared(UI->mouse, UI->pressOrigin) <= 16.0f;
    // The Settings tab's middle click closes the screen; another tab shown leaves it.
    if (tab->own) {
        if (interaction.clicked && interaction.button == MouseButton_Middle) Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, interaction.clickOrder);
    } else {
        if (interaction.clicked && interaction.button == MouseButton_Left && still) Prog_QueueCommand(state, Prog_CommandKind_SelectTab, tab->index, 0, interaction.clickOrder);
        if (interaction.pressed && interaction.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_SelectTab, tab->index, 0, interaction.pressOrder);
        if (interaction.clicked && interaction.button == MouseButton_Middle) Prog_QueueCommand(state, Prog_CommandKind_CloseTabAt, tab->index, 0, interaction.clickOrder);
    }
    // Its menu hangs under it, from a right click or, for the shown tab of the active panel, its hotkey.
    UI_Vec2 menuAt = { block->rect.x0, block->rect.y1 + floorf(4.0f * strip->scale + 0.5f) };
    if (tab->shown && state->currentPanel == state->activePanel) state->browser.tabMenuAt = menuAt;
    if (!tab->own && interaction.clicked && interaction.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_TabMenu, 0, 0, interaction.clickOrder)->at = menuAt;
    b32 result = tab->shown && state->menu.open && state->menu.opener == Prog_CommandKind_TabMenu && state->currentPanel == state->activePanel;
    if (!strip->settings && interaction.active && interaction.isDragging && interaction.button == MouseButton_Left && !state->browser.tabDrag && !state->browser.tabDragCancelled) {
        state->browser.tabDrag = true;
        state->browser.tabDragKey = tab->key;
        state->browser.tabDrop = (Prog_TabDropTarget){ .fromPanel = strip->panelId, .fromSlot = tab->index };
    }
    return result;
}

// What a rounded tab is filled with.
function void Prog__TabPill(const Prog__Strip *strip, const Prog__StripTab *tab)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Color wash = theme->selection;
    wash.a *= theme->hoverAmount.r;
    // Over a see-through window the shown tab is the sheet's tint, filled as the panels are rather than outlined.
    b32 tinted = tab->shown && !tab->lit && strip->sheet.a > 0;
    UI_SetNextFloatingOffset((UI_Vec2){ strip->pillInset - strip->tabInset, 0 });
    UI_SetNextPrefWidth(UI_Pixels(MaxF32(0, strip->slot - 2 * strip->pillInset)));
    UI_SetNextPrefHeight(UI_Pixels(strip->pillHeight));
    UI_SetNextCornerRadius(strip->pillRadius);
    UI_SetNextBorderThickness(strip->stroke);
    if (tinted) UI_SetNextBlur(-1);
    UI_SetNextColors((UI_Colors){ .background = tab->lit ? theme->selection : tinted ? strip->sheet : tab->shown ? theme->background : wash, .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | (tab->shown && !tinted && theme->background.a < 1 ? UI_Flag_DrawBorder : 0));
}

// A classic tab's fill and outline. Floating offsets start inside the padding.
// A hovered tab has the shown tab's shape cut off square above the strip's bottom line.
function void Prog__TabOutline(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Under a clear shown tab nothing covers its sides where they curve out, so they stop where the curves start; a side that stays
    // straight, next to a hovered tab, is drawn on down by itself.
    b32 clear = tab->shown && theme->background.a <= 0;
    // Over a see-through window the shown tab is the sheet's tint down to the sheet, which it joins, under its outline.
    if (clear && strip->sheet.a > 0 && !tab->lit) {
        UI_SetNextFloatingOffset((UI_Vec2){ -strip->tabInset, -strip->tabTop });
        UI_SetNextPrefWidth(UI_Pixels(strip->tabWidth));
        UI_SetNextPrefHeight(UI_Pixels(strip->height));
        UI_Parent(UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip)) {
            UI_SetNextFloatingOffset((UI_Vec2){ strip->edge, 0 });
            UI_SetNextPrefWidth(UI_Pixels(strip->tabWidth - 2 * strip->edge));
            UI_SetNextPrefHeight(UI_Pixels(strip->height + strip->hang));
            UI_SetNextCornerRadius(strip->tabRadius);
            UI_SetNextBlur(-1);
            UI_SetNextColors((UI_Colors){ .background = strip->sheet });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
    UI_SetNextFloatingOffset((UI_Vec2){ -strip->tabInset, -strip->tabTop });
    UI_SetNextPrefWidth(UI_Pixels(strip->tabWidth));
    UI_SetNextPrefHeight(UI_Pixels(clear ? strip->height - strip->flare : tab->shown ? strip->height : strip->height - strip->stroke));
    UI_Block *outline = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    for (u32 side = 0; clear && side < 2; ++side) {
        if (!Prog__TabHot(state, side ? (i64)tab->index + 1 : (i64)tab->index - 1)) continue;
        UI_SetNextFloatingOffset((UI_Vec2){ side ? strip->tabWidth - strip->tabInset - strip->stroke : -strip->tabInset, strip->height - strip->flare - strip->tabTop });
        UI_SetNextPrefWidth(UI_Pixels(strip->stroke));
        UI_SetNextPrefHeight(UI_Pixels(strip->flare));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_Parent(outline) {
        UI_SetNextFloatingOffset((UI_Vec2){ strip->edge, 0 });
        UI_SetNextPrefWidth(UI_Pixels(strip->tabWidth - 2 * strip->edge));
        UI_SetNextPrefHeight(UI_Pixels(strip->height + strip->hang));
        UI_SetNextCornerRadius(strip->tabRadius);
        UI_SetNextBorderThickness(strip->stroke);
        // The shown tab is not washed, which also keeps its curved sides the same color as it.
        UI_SetNextColors((UI_Colors){ .background = tab->lit ? theme->selection : tab->shown || tab->washed ? theme->background : (R_Color){0}, .border = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        // Under the pointer another tab is washed in the selection color, unless the pointer is on its close button.
        if (tab->washed) {
            R_Color wash = theme->selection;
            wash.a *= theme->hoverAmount.r;
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(strip->tabWidth));
            UI_SetNextPrefHeight(UI_Pixels(strip->height + strip->hang));
            UI_SetNextCornerRadius(strip->tabRadius);
            UI_SetNextColors((UI_Colors){ .background = wash });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
}

// The shown tab's sides curve out into the strip's bottom line: a square of the tab's color with a quarter of a strip-colored circle cut from it.
// Each square also covers the tab's own border columns, which the circle's border takes over.
// Next to a hovered tab the side stays straight, so that the curve does not cut into the hovered tab's corner.
function void Prog__TabFlares(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    for (u32 side = 0; side < 2; ++side) {
        if (Prog__TabHot(state, side ? (i64)tab->index + 1 : (i64)tab->index - 1)) continue;
        f32 cover = ceilf(strip->stroke) + strip->edge;
        UI_SetNextFloatingOffset((UI_Vec2){ side ? strip->tabWidth - strip->tabInset - cover : -strip->tabInset - strip->flare, strip->height - strip->flare - strip->tabTop });
        UI_SetNextPrefWidth(UI_Pixels(strip->flare + cover));
        UI_SetNextPrefHeight(UI_Pixels(strip->flare));
        UI_SetNextColors((UI_Colors){ .background = tab->lit ? theme->selection : theme->background });
        UI_Block *corner = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Parent(corner) {
            // Over a see-through window, what lies outside the curve is the sheet's tint, as the tab is.
            if (theme->background.a <= 0 && strip->sheet.a > 0 && !tab->lit) {
                UI_SetNextFloatingOffset((UI_Vec2){ side ? cover - ceilf(strip->stroke) : strip->stroke - strip->flare, -strip->flare });
                UI_SetNextPrefWidth(UI_Pixels(strip->flare * 2));
                UI_SetNextPrefHeight(UI_Pixels(strip->flare * 2));
                UI_SetNextCornerRadius(strip->flare);
                UI_SetNextShape(R_Shape_Inverted);
                UI_SetNextBlur(-1);
                UI_SetNextColors((UI_Colors){ .background = strip->sheet });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            UI_SetNextFloatingOffset((UI_Vec2){ side ? cover - ceilf(strip->stroke) : strip->stroke - strip->flare, -strip->flare });
            UI_SetNextPrefWidth(UI_Pixels(strip->flare * 2));
            UI_SetNextPrefHeight(UI_Pixels(strip->flare * 2));
            UI_SetNextCornerRadius(strip->flare);
            UI_SetNextBorderThickness(strip->stroke);
            // Under a clear tab there is nothing to cut away, and the strip's color drawn again would show.
            UI_SetNextColors((UI_Colors){ .background = theme->background.a > 0 ? theme->caption : (R_Color){0}, .border = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        }
    }
}

// The icon of what a tab shows. A spinner stands in for the folder while the shown tab's listing is on its way, or while its drive spins up a
// disc; for a refresh, as while a download writes into the folder, only once it has taken a second.
function void Prog__TabIcon(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const P_Place *drive = tab->own ? NULL : Prog_PathDrive(state, tab->path);
    u64 listing = !tab->own && tab->shown && state->panel.directoryJob ? UI_Since(state->panel.listStarted) : 0;
    b32 slow = !tab->own && tab->shown && state->panel.directoryJob && (state->panel.loading || listing >= Prog_Microseconds(Prog_Wait_SlowListing));
    if (!tab->own && tab->shown && state->panel.directoryJob && !slow) Prog_WakeAt(state, state->panel.listStarted + Prog_Microseconds(Prog_Wait_SlowListing));
    const Prog_Icon *spinner = slow || (drive && drive->busy) ? Prog_SpinnerIcon(state, UI->nowMicroseconds) : NULL;
    if (spinner) UI_KeepAnimating();
    b32 server = !tab->own && P_IsServerPath(tab->path);
    const Prog_Icon *icon = spinner ? spinner : tab->path.length && !server ? Prog_FolderIcon(state, tab->path) : NULL;
    if (icon) {
        UI_SetNextPrefWidth(UI_Pixels((f32)state->icons.size + floorf(4.8f * strip->scale + 0.5f)));
        UI_SetNextPrefHeight(UI_Pixels(strip->inner));
        UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, spinner ? theme->icon : (R_Color){ 1, 1, 1, 1 });
        UI_AddBlock(UI_Flag_DrawImage);
    } else {
        Prog_IconBlock(tab->own ? Icon_Settings : server ? Icon_Server : StrIsEqual(tab->path, Prog_ThisPC) ? Icon_Monitor : Icon_FolderFilled,
                       (f32)state->icons.size + floorf(4.8f * strip->scale + 0.5f), strip->inner,
                       tab->own ? theme->text : theme->icon, 0, m);
    }
}

// A tab's close button, which shows on the shown and the hovered tab.
function void Prog__TabClose(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // It takes presses over a toolbar button's room, and the pointer lights a circle in its middle a little wider than the cross.
    b32 closeHot = UI->hotKey == tab->closeKey;
    R_Color wash = theme->selection;
    wash.a *= theme->hoverAmount.r;
    f32 closeWidth = Prog_ToolbarButtonWidth(m), closeHeight = floorf(23.2f * strip->scale + 0.5f);
    // In a rounded tab a square inside its pill and clear of its edges.
    if (strip->rounded) closeWidth = closeHeight = MinF32(floorf(20.0f * strip->scale + 0.5f), strip->pillHeight - 2 * floorf(2.0f * strip->scale + 0.5f));
    UI_SetNextPrefWidth(UI_Pixels(closeWidth));
    UI_SetNextPrefHeight(UI_Pixels(closeHeight));
    UI_Block *close = UI_AddBlockFromKey(tab->closeKey, UI_Flag_LeftMouseClickable);
    UI_Interaction closing = UI_InteractionFromBlock(close);
    if (closing.clicked) Prog_QueueCommand(state, tab->own ? Prog_CommandKind_OpenOptions : Prog_CommandKind_CloseTabAt, tab->index, 0, closing.clickOrder);
    UI_Parent(close) {
        if (closeHot) {
            f32 ring = floorf(16.0f * strip->scale + 0.5f);
            UI_Vec2 middle = Prog_CloseCrossMiddle(closeWidth, closeHeight, m);
            UI_SetNextFloatingOffset((UI_Vec2){ middle.x - ring * 0.5f, middle.y - ring * 0.5f });
            UI_SetNextPrefWidth(UI_Pixels(ring));
            UI_SetNextPrefHeight(UI_Pixels(ring));
            UI_SetNextCornerRadius(ring * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = wash });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        Prog_CloseCross(closeWidth, closeHeight, closeHot ? theme->text : theme->icon, m);
    }
}

// The line that parts a tab at `x` from the next where neither is shown or hovered, centered on the tabs.
function void Prog__TabParting(Prog_State *state, const Prog__Strip *strip, const Prog__StripTab *tab, f32 x, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 nextLit = (strip->settings ? tab->index + 1 == state->panel.tabCount : tab->index + 1 == state->panel.activeTab) || Prog__TabHot(state, (i64)tab->index + 1);
    if (!tab->shown && !tab->hot && !nextLit && !(strip->rounded && tab->index + 1 == strip->slotCount)) {
        f32 span = strip->rounded ? strip->pillHeight : strip->height, part = floorf(span * (strip->rounded ? 0.5f : 0.62f));
        UI_SetNextFloatingOffset((UI_Vec2){ strip->rounded ? x + strip->slot - floorf(m->separator * 0.5f) : x + strip->tabWidth,
                                            (strip->rounded ? strip->pillTop : 0) + floorf((span - part) * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(m->separator));
        UI_SetNextPrefHeight(UI_Pixels(part));
        // Rounded tabs' lines are the outlines' color, as plain to see as Brave's.
        UI_SetNextColors((UI_Colors){ .background = strip->rounded ? theme->tabBorder : theme->alternateRow });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// The tab in slot `i`.
function void Prog__Tab(Prog_State *state, Prog__Strip *strip, u32 i, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 own = strip->settings && i == state->panel.tabCount;
    Prog__StripTab made = { .index = i, .own = own, .shown = strip->settings ? own : i == state->panel.activeTab }, *tab = &made;
    tab->path = tab->own ? (String){0} : Prog_TabPath(state, i);
    String name = tab->own ? Prog_CommandLabel(Prog_CommandKind_OpenOptions) : Prog_PathName(state, tab->path);
    if (!tab->own && (tab->shown ? state->tab.expanded : state->panel.tabs[i].tab.expanded)) name = StrFormat(&state->frameArena, "%S [...]", name);
    tab->key = Prog__TabKey(state, i);
    tab->closeKey = UI_KeyFromStr(tab->key, S("Close"));
    tab->hot = Prog__TabHot(state, i);
    f32 at = (f32)(i + (strip->placeholder && i >= strip->dropSlot ? 1 : 0));
    f32 x = floorf(UI_Slide(UI_KeyFromStr(tab->key, S("Slot")), at, strip->slotSlide) * strip->slot);
    if (tab->shown) strip->shownX = x;
    UI_SetNextFloatingOffset((UI_Vec2){ x, 0 });
    UI_SetNextPrefWidth(UI_Pixels(strip->rounded ? strip->slot : strip->tabWidth));
    UI_SetNextPrefHeight(UI_Pixels(strip->height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ strip->tabInset, strip->rounded ? strip->pillTop : strip->tabTop, floorf(5.6f * strip->scale + 0.5f) + (strip->rounded ? strip->pillInset : 0),
                                            strip->rounded ? strip->pillPad : 0 });
    UI_Block *block = UI_AddBlockFromKey(tab->key, UI_Flag_Floating | UI_Flag_MouseClickable);
    tab->lit = Prog__TabPresses(state, strip, tab, block);
    tab->washed = tab->hot && !tab->shown && (strip->rounded || UI->hotKey != tab->closeKey);
    UI_Parent(block) {
        // A rounded tab, flat as Brave's: the shown one filled as the toolbar is, outlined only on a clear theme, another one washed under
        // the pointer as buttons are, its close button included, whose own wash then shows over the tab's. A classic tab is not washed
        // while its close button is.
        // Floating offsets start inside the padding.
        if (strip->rounded && (tab->shown || tab->washed || tab->lit)) Prog__TabPill(strip, tab);
        if (!strip->rounded && (tab->shown || tab->hot)) Prog__TabOutline(state, strip, tab);
        if (tab->shown && !strip->rounded) Prog__TabFlares(state, strip, tab);
        Prog__TabIcon(state, strip, tab, m);
        Prog_Label(name, UI_Flex(), strip->inner, 0, theme->text, 0);
        // The close button shows on the shown and the hovered tab.
        if (tab->shown || tab->hot) Prog__TabClose(state, strip, tab, m);
    }
    Prog__TabParting(state, strip, tab, x, m);
}

// The line under the tabs, but not under the shown tab and its curved sides, which would show it through a translucent theme.
function void Prog__StripBottomLine(Prog_State *state, const Prog__Strip *strip, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 lineY = strip->bar - strip->top;
    if (strip->shownX < 0 || strip->rounded) {
        Prog__StripLine(strip->lineStart, strip->width, lineY, m);
    } else {
        // Under a clear tab nothing covers where the line and a curve meet, so the line stops where the curve's own stroke starts.
        u32 shownSlot = strip->settings ? state->panel.tabCount : state->panel.activeTab;
        b32 leftFlare = !Prog__TabHot(state, (i64)shownSlot - 1), rightFlare = !Prog__TabHot(state, (i64)shownSlot + 1);
        f32 overlap = theme->background.a > 0 ? strip->stroke : 0;
        Prog__StripLine(strip->lineStart, strip->leadWidth + strip->shownX + (leftFlare ? overlap - strip->flare : 0), lineY, m);
        Prog__StripLine(strip->leadWidth + strip->shownX + strip->tabWidth + (rightFlare ? strip->flare - overlap : 0), strip->width, lineY, m);
    }
}

// The button for a new tab, past the last one.
function void Prog__StripPlus(Prog_State *state, const Prog__Strip *strip, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The buttons' washes past the tabs are a tab's close button's height and level with it, clear of the strip's line.
    f32 washGap = strip->rounded ? strip->pillTop : floorf((strip->height - strip->washHeight) * 0.5f + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(strip->plus));
    UI_SetNextPrefHeight(UI_Pixels(strip->height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ strip->rounded ? 0.5f : 0, 0 });
    UI_SetNextChildrenPadding((UI_Padding){ strip->addLead, washGap, 0, 0 });
    UI_Block *plusBox = UI_AddBlock(0);
    UI_Parent(plusBox) {
        // As tall as a tab's close button and level with it.
        f32 addHeight = strip->rounded ? strip->pillHeight : strip->washHeight;
        UI_Interaction add = Prog_TextButton(S("TabNew"), Icon_Plus, m->icons, UI_Pixels(strip->addWidth), addHeight, 0, Prog_CaptionInk(theme), theme->text, theme->iconDisabled,
                                             state->panel.tabCount < Prog_MaxTabs, m);
        if (add.clicked) Prog_QueueCommand(state, Prog_CommandKind_TabNew, 0, 0, add.clickOrder);
    }
}

// The button for the tab list, left of the window buttons; in the title bar level with the tabs and the plus, as tall as the plus. It also says
// where the menus open that a hotkey opens, or Search Tabs while there is no button.
function void Prog__StripTabList(Prog_State *state, const Prog__Strip *strip, const Prog_Metrics *m)
{
    b32 maximized = PlatformWindowIsMaximized();
    // In the title bar it takes presses over the strip's whole height above its line, its square in the middle of that.
    f32 band = strip->bar - m->separator;
    UI_Vec2 listAt = { strip->width - (strip->controls ? strip->controlWidth * 3 : 0) - strip->button - m->gap - floorf((maximized ? 2.4f : 4.8f) * strip->scale + 0.5f),
                       strip->caption ? -strip->top : -floorf(0.8f * strip->scale + 0.5f) };
    // A menu its hotkey opens hangs just under the title bar there, lined up with the right edge of where the tab list's button is.
    if (strip->atRight) {
        state->browser.hotkeyMenuAt = (UI_Vec2){ strip->block->rect.x0 + listAt.x,
                                                 UI->root->rect.y0 + m->separator + Prog_TitleStripHeight(m) + floorf((maximized ? 3.2f : 2.4f) * strip->scale + 0.5f) };
        state->browser.hotkeyMenuRight = strip->block->rect.x0 + listAt.x + strip->button;
    }
    if (state->options.showTabList) {
        UI_SetNextFloatingOffset(listAt);
        UI_SetNextPrefWidth(UI_Pixels(strip->button));
        UI_SetNextPrefHeight(UI_Pixels(strip->caption ? band : strip->height));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, strip->caption ? 0 : 0.5f });
        UI_Block *listBox = UI_AddBlock(UI_Flag_Floating);
        UI_Parent(listBox) {
            Prog_MenuButton(state, S("TabList"), Icon_ChevronDown, Prog_CommandKind_TabList, true, strip->caption ? band : floorf(26.4f * strip->scale + 0.5f), m);
            if (state->currentPanel == state->activePanel) state->browser.tabListRect = listBox->last->rect;
        }
    } else if (state->currentPanel == state->activePanel) {
        // Hidden, Search Tabs still opens its list under where the button would be.
        f32 x0 = strip->block->rect.x0 + listAt.x, y0 = strip->block->rect.y0 + strip->top + listAt.y;
        state->browser.tabListRect = (R_Rect){ x0, y0, x0 + strip->button, y0 + (strip->caption ? band : strip->height) };
    }
}

// The window buttons, which take presses over the strip's full height at its right end, washed as the plus is.
function void Prog__StripWindowButtons(Prog_State *state, const Prog__Strip *strip, const Prog_Metrics *m)
{
    UI_SetNextFloatingOffset((UI_Vec2){ strip->width - strip->controlWidth * 3, -strip->top });
    UI_SetNextPrefWidth(UI_Pixels(strip->controlWidth * 3));
    UI_SetNextPrefHeight(UI_Pixels(strip->bar - m->separator));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *buttons = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(buttons) {
        Prog_WindowButton maximize = PlatformWindowIsMaximized() ? Prog_WindowButton_Restore : Prog_WindowButton_Maximize;
        Prog_CaptionButton(state, S("WindowMinimize"), Prog_WindowButton_Minimize, Prog_CommandKind_WindowMinimize, strip->controlWidth, strip->bar - m->separator, strip->scale, m);
        Prog_CaptionButton(state, S("WindowMaximize"), maximize, Prog_CommandKind_WindowToggleMaximize, strip->controlWidth, strip->bar - m->separator, strip->scale, m);
        Prog_CaptionButton(state, S("WindowClose"), Prog_WindowButton_Close, Prog_CommandKind_WindowClose, strip->controlWidth, strip->bar - m->separator, strip->scale, m);
    }
}

// A panel's tab strip `width` wide: one tab per slot, the shown one filled like the toolbar it joins, the others parted by faint lines.
// Tabs share the strip's width up to a fixed size, and dragging one moves it between the others.
// In the title bar (`caption`) the strip's empty space moves the window, and a strip `atRight` has the window's buttons last.
// `lead` is the room the strip leaves at its left end for the sidebar's toggle over it, and `corner` the radius of the sheet's corner there,
// which its line starts past.
function void Prog_TabStrip(Prog_State *state, f32 width, b32 caption, f32 lead, b32 atRight, f32 corner, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__Strip made = { .width = width, .scale = scale, .caption = caption, .atRight = atRight, .sheet = Prog_SheetTint(state->options.transparent) }, *strip = &made;
    Prog_EnsureTab(state);
    b32 flush = strip->caption && PlatformWindowIsMaximized();
    strip->bar = strip->caption ? Prog_TitleStripHeight(m) : Prog_StripHeight(m);
    strip->top = flush ? 0 : floorf(m->bar * 0.15f) - floorf(0.8f * strip->scale + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ 0, strip->top, 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(strip->width));
    UI_SetNextPrefHeight(UI_Pixels(strip->bar));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    // Children start at the top, so that tabs taller than the strip hang below it.
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
    UI_SetNextColors((UI_Colors){ .background = theme->caption });
    // Keyed, so that its last layout tells whether a dragged tab is over it.
    strip->block = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TabStrip")), UI_Flag_DrawBackground);
    UI_Parent(strip->block) {
        if (strip->caption) Prog_Caption(state, NoTr("Caption"), strip->width, strip->bar, -strip->top);
        Prog__StripMeasure(state, strip, flush, lead, corner, m);
        Prog_Spacer(UI_Pixels(strip->leadWidth), UI_Pixels(strip->bar - strip->top));
        // The Settings screen shows its own tab after the panel's, which no tab is dropped among.
        strip->settings = state->settings.open;
        strip->slotCount = state->panel.tabCount + (strip->settings ? 1 : 0);
        strip->panelId = Prog_PanelId(state);
        Prog__StripTakeDrop(state, strip, m);
        UI_Key stripKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "TabStrip/%" PRIu64, strip->panelId));
        f32 slots = (f32)(strip->slotCount + (strip->placeholder ? 1 : 0));
        f32 slide = Prog_SlideCap(m);
        strip->slot = floorf(UI_Slide(UI_KeyFromStr(stripKey, S("Slot")), MinF32(m->line * 12.25f, strip->room / slots), slide));
        strip->slotSlide = slide / MaxF32(strip->slot, 1);
        strip->tabWidth = MaxF32(0, strip->slot - m->separator);
        strip->tabInset = floorf(14.0f * strip->scale);
        strip->height = strip->bar - strip->top;
        // A rounded tab's contents fill its pill and are centered on it; a classic tab's sit a little below the middle of the strip.
        strip->inner = strip->rounded ? strip->pillHeight : strip->height;
        strip->tabTop = floorf(0.8f * strip->scale + 0.5f);
        // The shown tab is cut off at the strip's bottom, with its lower corners and border past it.
        strip->tabRadius = floorf(9.6f * strip->scale + 0.5f);
        strip->hang = strip->tabRadius + strip->stroke + 1;
        strip->flare = floorf(m->radius - 0.5f) + strip->stroke;
        // Tabs sit at eased slot positions, so that they slide aside for a dragged tab and close up after one leaves.
        UI_SetNextPrefWidth(UI_Pixels(floorf(UI_Slide(UI_KeyFromStr(stripKey, S("Slots")), slots, strip->slotSlide) * strip->slot)));
        UI_SetNextPrefHeight(UI_Pixels(strip->height));
        UI_Block *tabs = UI_AddBlock(0);
        strip->shownX = -1;
        UI_Parent(tabs) for (u32 i = 0; i <= strip->slotCount; ++i) {
            if (strip->placeholder && i == strip->dropSlot) {
                f32 at = UI_Slide(UI_KeyFromStr(stripKey, S("Placeholder")), (f32)strip->dropSlot, strip->slotSlide);
                UI_SetNextFloatingOffset((UI_Vec2){ floorf(at * strip->slot) + (strip->rounded ? strip->pillInset : 0), strip->rounded ? strip->pillTop : 0 });
                if (strip->rounded) Prog__TabPlaceholder(MaxF32(0, strip->slot - 2 * strip->pillInset), strip->pillHeight, strip->pillRadius, strip->stroke, 0, m);
                else Prog__TabPlaceholder(strip->tabWidth, strip->height, strip->tabRadius, strip->stroke, strip->tabRadius, m);
            }
            if (i == strip->slotCount) break;
            Prog__Tab(state, strip, i, m);
        }
        Prog__StripBottomLine(state, strip, m);
        Prog__StripPlus(state, strip, m);
        Prog__StripTabList(state, strip, m);
        if (strip->controls) Prog__StripWindowButtons(state, strip, m);
    }
}

// The dragged tab under the pointer, over what letting go does there.
function void Prog_TabGhost(Prog_State *state, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u32 from = Prog_PanelIndex(state, state->browser.tabDrop.fromPanel);
    if (from == UINT32_MAX) return;
    Prog_UsePanel(state, from);
    String path = state->browser.tabDrop.fromSlot < state->panel.tabCount ? Prog_TabPath(state, state->browser.tabDrop.fromSlot) : (String){0};
    Prog_UsePanel(state, state->activePanel);
    b32 copy = (UI->mods & KeyMod_Control) != 0;
    String action = state->browser.tabDrop.kind == Prog_TabDrop_Window && state->browser.tabDropOther ? (copy ? Tr("Copy to that window") : Tr("Move to that window"))
                  : state->browser.tabDrop.kind == Prog_TabDrop_Window ? (copy ? Tr("Copy to a new window") : Tr("Move to a new window"))
                  : copy ? Tr("Copy") : Tr("Move");
    // While it moves, the key that copies follows in a key chip.
    String key = NoTr("Ctrl"), hint = Tr("to copy");
    f32 chip = floorf(4.8f * m->scale + 0.5f) * 2 + R_TextWidth(m->detail, key);
    f32 words = R_TextWidth(m->font, action) + (copy ? 0 : 2 * m->gap + MaxF32(chip, floorf(30.4f * m->scale + 0.5f)) + R_TextWidth(m->font, hint));
    // Wide enough for what it says, and kept inside the window, which it cannot draw outside of.
    f32 width = MaxF32(floorf(m->line * 12.0f), words + 2 * m->gap), height = floorf(m->bar * 0.85f), radius = floorf(8.0f * scale + 0.5f);
    // A translucent theme's panels would leave it unreadable over the list, so it takes the menus' color there.
    R_Color face = theme->panel.a < 1 ? Prog_ReadableFill() : theme->panel, foot = theme->background.a < 1 ? Prog_ReadableFill() : theme->background;
    R_Rect view = UI->root->rect;
    // Outside the window it is a window of its own over the others, at the window's top left to be drawn on its own, and only the tab.
    b32 outside = !UI_Contains(view, UI->mouse);
    f32 x = UI_Clamp(floorf(UI->mouse.x - view.x0 - width * 0.3f), 0, MaxF32(0, view.x1 - view.x0 - width));
    f32 y = UI_Clamp(floorf(UI->mouse.y - view.y0 + m->gap), 0, MaxF32(0, view.y1 - view.y0 - height - m->row));
    UI_SetNextFloatingOffset(outside ? (UI_Vec2){ 0, 0 } : (UI_Vec2){ x, y });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(outside ? height : height + m->row));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *ghost = UI_AddBlock(UI_Flag_Floating | (outside ? UI_Flag_Detached : 0));
    if (outside) {
        state->browser.tabGhost = ghost;
        state->browser.tabGhostHot = (UI_Vec2){ floorf(width * 0.3f), -m->gap };
    }
    UI_Parent(ghost) {
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextChildrenPadding((UI_Padding){ floorf(14.0f * scale), 0, m->gap, 0 });
        // With what letting go does under it, the two are one card.
        UI_SetNextCornerRadius(radius);
        UI_SetNextShape(outside ? 0 : R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight);
        UI_SetNextBorderThickness(m->separator);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextColors((UI_Colors){ .background = face, .border = theme->tabBorder });
        UI_Block *tab = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        UI_Parent(tab) {
            const Prog_Icon *icon = path.length ? Prog_FolderIcon(state, path) : NULL;
            if (icon) {
                UI_SetNextPrefWidth(UI_Pixels((f32)state->icons.size + m->gap));
                UI_SetNextPrefHeight(UI_Pixels(height));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                Prog_IconBlock(Icon_FolderFilled, (f32)state->icons.size + m->gap, height, theme->icon, 0, m);
            }
            Prog_Label(Prog_PathName(state, path), UI_Flex(), height, 0, theme->text, 0);
        }
        // Outside the window only the tab shows, with nothing to say where it goes.
        if (!outside) {
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(radius);
            UI_SetNextShape(R_Shape_SquareTopLeft | R_Shape_SquareTopRight);
            UI_SetNextBorderThickness(m->separator);
            UI_SetNextColors((UI_Colors){ .background = foot, .border = theme->tabBorder });
            UI_Block *footer = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(footer) {
                Prog_Spacer(UI_Flex(), UI_Pixels(m->row));
                Prog_Label(action, UI_TextContent(), m->row, 0, theme->text, 0);
                if (!copy) {
                    Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(m->row));
                    Prog_Chip(key, m->row, false, false, m);
                    Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(m->row));
                    Prog_Label(hint, UI_TextContent(), m->row, 0, theme->text, 0);
                }
                Prog_Spacer(UI_Flex(), UI_Pixels(m->row));
            }
        }
    }
}

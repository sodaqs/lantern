// The views as steps of one zoom, and the popup that sets it.

function Prog_View Prog_ZoomView(u32 zoom)
{
    return zoom < Prog_ZoomIcons ? (Prog_View)Min(zoom / Prog_ZoomList, (u32)Prog_View_Columns) : Prog_View_Icons;
}

// Zooms the current panel's list a step, keeping the keyboard's item in sight.
function void Prog_StepZoom(Prog_State *state, b32 up)
{
    u32 zoom = Prog_ZoomStepped(state->tab.zoom, up);
    if (zoom == state->tab.zoom) return;
    state->tab.zoom = zoom;
    state->panel.revealFocus = true;
}

// Ctrl+wheel has just zoomed the list: the popup of the views shows for a moment.
function void Prog_ShowZoom(Prog_State *state) { state->browser.zoomWheelTime = PlatformNowMicroseconds(); }

// Zoom as a fraction: 0 for Details up to 1 for XL Icons.
function f32 Prog__ZoomFraction(u32 zoom) { return MinF32(1, (f32)zoom / (f32)Prog_ZoomXL); }

// The view's name, as the status bar and the zoom popup call it.
function String Prog__ZoomName(u32 zoom)
{
    local_persist const String names[Prog_View_Count] = { TrInit("Details"), TrInit("List"), TrInit("Columns"), {0} };
    Prog_View view = Prog_ZoomView(zoom);
    return view != Prog_View_Icons ? Prog_Tr(names[view]) : zoom < Prog_ZoomLarge ? Tr("M Icons") : zoom < Prog_ZoomXL ? Tr("L Icons") : Tr("XL Icons");
}

// Icon views draw their icons from 48 logical pixels at 30% to 205 at 100% and 512 at 200%, in physical pixels.
function f32 Prog__ZoomIconSize(u32 zoom, f32 scale)
{
    f32 t = (Prog__ZoomFraction(zoom) - 0.3f) / 0.7f, beyond = (f32)(Max(zoom, (u32)Prog_ZoomXL) - Prog_ZoomXL) / (Prog_ZoomMax - Prog_ZoomXL);
    return floorf((48.0f + t * (204.8f - 48.0f) + beyond * (512.0f - 204.8f)) * scale + 0.5f);
}

// Ctrl+wheel's popup over the view button: the views from Details up to XL Icons beside a slider at the zoom, the shown view's row lit.
// Details, List, Columns and M Icons are a row apart; the icon sizes above them spread along the slider by their percentage.
function void Prog_ZoomPopup(Prog_State *state, const Prog_Metrics *m)
{
    R_Rect anchor = state->browser.zoomAnchor;
    UI_Key sliderKey = UI_KeyFromStr(0, S("ZoomPopupSlider"));
    // Up while the pointer is over the view button or the popup, while the slider is dragged, and for a moment after each Ctrl+wheel step, Ctrl
    // held or not; then it fades out.
    b32 over = UI_Contains(anchor, UI->mouse) || (state->browser.zoomShown && UI_Contains(state->browser.zoomBox, UI->mouse));
    u64 sinceWheel = UI->nowMicroseconds - Min(state->browser.zoomWheelTime, UI->nowMicroseconds);
    b32 wheeled = state->browser.zoomWheelTime && sinceWheel < 450000;
    // A timer rather than an animation, so it runs with animations off too.
    if (wheeled) UI->animating = true;
    // A drag passing over it, of a tab or of files, does not open it.
    b32 dragging = state->browser.tabDrag || state->files.dragging || state->browser.foreignDrag;
    b32 wanted = anchor.x1 > anchor.x0 && !state->palette.open && !state->menu.open && (wheeled || (over && !dragging) || UI->activeKey == sliderKey);
    f32 shown = UI_Animate(UI_KeyFromStr(0, S("ZoomPopupFade")), wanted ? 1.0f : 0.0f, 0);
    state->browser.zoomShown = wanted || shown > 0.01f;
    if (!state->browser.zoomShown) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 header = floorf(28.0f * s + 0.5f);
    // It opens as the menus do, growing up from its button while it fades in, and fades out as it closes.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("ZoomPopupReveal")));
    f32 width = floorf(166.4f * s * look.scale + 0.5f), height = floorf((237.6f * s + header) * look.scale + 0.5f), radius = floorf(8.0f * s + 0.5f);
    f32 x = anchor.x1 - width, y = anchor.y0 - floorf(1.6f * s + 0.5f) - height;
    // The gap down to the button counts as the popup, so that the pointer can cross it.
    state->browser.zoomBox = (R_Rect){ x, y, x + width, anchor.y0 };
    // Where a zoom's row or thumb sits from the box's top: a row's pitch apart up to M Icons at 30%, then evenly up to XL Icons at 100%.
    f32 pitch = floorf(20.0f * s + 0.5f), bottomRow = height - floorf(21.6f * s + 0.5f), topRow = header + floorf(20.0f * s + 0.5f);
    f32 iconsRow = bottomRow - 3 * pitch;
    #define Prog__ZoomY(fraction) ((fraction) <= 0.3f ? bottomRow - (fraction) * 10 * pitch : iconsRow - ((fraction) - 0.3f) / 0.7f * (iconsRow - topRow))
    Prog_Popup popup = { .x = x, .y = y, .width = width, .height = height, .radius = radius, .opacity = wanted ? look.opacity : shown, .edge = m->stroke, .fill = Prog_FloatingFill() };
    UI_Block *box = Prog_PopupBox(UI_KeyFromStr(0, S("ZoomPopup")), &popup, UI_Flag_LeftMouseClickable, m);
    Prog_View view = Prog_ZoomView(state->tab.zoom);
    u32 lit = view != Prog_View_Icons ? (u32)view : state->tab.zoom < Prog_ZoomLarge ? 3u : state->tab.zoom < Prog_ZoomXL ? 4u : 5u;
    local_persist const String names[] = { TrInit("Details"), TrInit("List"), TrInit("Columns"), TrInit("M Icons"), TrInit("L Icons"), TrInit("XL Icons") };
    const String icons[] = { Icon_List, Icon_Menu, Icon_Columns3, Icon_Image, Icon_Image, Icon_Image };
    f32 places[] = { 0, 0.1f, 0.2f, 0.3f, 0.65f, 1 };
    u32 levels[] = { 0, Prog_ZoomList, Prog_ZoomColumns, Prog_ZoomIcons, Prog_ZoomLarge, Prog_ZoomXL };
    f32 inset = floorf(11.2f * s + 0.5f), rowWidth = floorf(120.0f * s + 0.5f), rowHeight = floorf(17.6f * s + 0.5f);
    UI_Parent(box) {
        // The header: what the slider sets, and where it is.
        UI_SetNextFloatingOffset((UI_Vec2){ inset, 0 });
        UI_SetNextPrefWidth(UI_Pixels(width - 2 * inset));
        UI_SetNextPrefHeight(UI_Pixels(header));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *heading = UI_AddBlock(UI_Flag_Floating);
        UI_Parent(heading) {
            Prog_Label(Tr("Zoom"), UI_Flex(), header, 0, theme->textDim, 0);
            // How far the icons are zoomed, which the views of rows have nothing of.
            if (Prog_ZoomView(state->tab.zoom) == Prog_View_Icons) Prog_Label(StrFormat(&state->frameArena, "%u%%", state->tab.zoom / 10), UI_TextContent(), header, 0, theme->text, 0);
        }
        UI_SetNextFloatingOffset((UI_Vec2){ 0, header });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(m->separator));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        for (u32 i = 0; i < CArrayCount(names); ++i) {
            f32 center = floorf(Prog__ZoomY(places[i]) + 0.5f);
            UI_SetNextPrefWidth(UI_Pixels(rowWidth));
            UI_SetNextPrefHeight(UI_Pixels(rowHeight));
            UI_SetNextFloatingOffset((UI_Vec2){ inset, center - floorf(rowHeight * 0.5f) });
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
            // A row picks its view, and is washed under the pointer.
            UI_Key rowKey = UI_KeyFromStr(0, names[i]);
            R_Color fill = theme->selection;
            if (i != lit) fill.a *= theme->hoverAmount.r;
            UI_SetNextColors((UI_Colors){ .background = fill });
            UI_Block *row = UI_AddBlockFromKey(UI_KeyFromStr(rowKey, S("ZoomPopupRow")),
                                               UI_Flag_Floating | UI_Flag_LeftMouseClickable | (i == lit || UI->hotKey == UI_KeyFromStr(rowKey, S("ZoomPopupRow")) ? UI_Flag_DrawBackground : 0));
            UI_Interaction pick = UI_InteractionFromBlock(row);
            if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_ZoomSet, levels[i], 0, pick.clickOrder);
            UI_Parent(row) {
                Prog_IconBlock(icons[i], floorf(30.4f * s + 0.5f), rowHeight, i == lit ? theme->text : theme->icon, 0.6f, m);
                Prog_Label(Prog_Tr(names[i]), UI_Flex(), rowHeight, 0, theme->text, 0);
            }
            // A line under every row but the last.
            if (i > 0) {
                UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                UI_SetNextPrefHeight(UI_Pixels(m->separator));
                UI_SetNextFloatingOffset((UI_Vec2){ inset, center + floorf(rowHeight * 0.5f) + floorf(0.8f * s) });
                UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
        // The slider: a slim track from XL Icons down to Details, filled below a small knob.
        f32 track = MaxF32(2, floorf(3.2f * s + 0.5f)), knob = floorf(11.2f * s + 0.5f), grab = floorf(20.0f * s + 0.5f);
        f32 trackX = width - floorf(14.4f * s + 0.5f) - track, trackTop = topRow + floorf(1.6f * s + 0.5f), trackBottom = bottomRow - floorf(0.8f * s + 0.5f);
        // The knob eases to a new zoom; it starts where the zoom is when the popup shows, and keeps to its place as the box grows open.
        f32 fraction = Prog__ZoomFraction(state->tab.zoom);
        f32 thumb = floorf(Prog__ZoomY(UI_Animate(UI_KeyFromStr(0, S("ZoomPopupThumb")), fraction, fraction)) + 0.5f);
        // Pressing or dragging along the slider, wider than the track, sets the icon size it points at, or the nearest view below M Icons.
        UI_SetNextPrefWidth(UI_Pixels(grab));
        UI_SetNextPrefHeight(UI_Pixels(trackBottom - trackTop + knob));
        UI_SetNextFloatingOffset((UI_Vec2){ trackX + floorf((track - grab) * 0.5f), trackTop - floorf(knob * 0.5f) });
        UI_Block *slider = UI_AddBlockFromKey(sliderKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
        UI_Interaction drag = UI_InteractionFromBlock(slider);
        // The wheel over it zooms, as Ctrl+wheel does anywhere.
        i32 notches = Prog_WheelNotches(slider);
        if (notches) state->browser.zoomWheelTime = UI->nowMicroseconds;
        for (i32 i = 0; i < (notches < 0 ? -notches : notches); ++i) Prog_QueueCommand(state, notches > 0 ? Prog_CommandKind_ZoomIn : Prog_CommandKind_ZoomOut, 0, 0, 0);
        if (drag.pressed || (drag.active && drag.isDragging)) {
            f32 at = UI->mouse.y - box->rect.y0;
            u32 wanted = Prog_ZoomIcons;
            if (at <= iconsRow) wanted = (u32)MinF32((f32)Prog_ZoomXL, (f32)Prog_ZoomIcons + floorf((iconsRow - at) / MaxF32(1, iconsRow - topRow) * 700.0f + 0.5f));
            else wanted = (u32)MaxF32(0, (f32)Prog_ZoomIcons - floorf((at - iconsRow) / pitch + 0.5f) * Prog_ZoomList);
            if (wanted != state->tab.zoom) Prog_QueueCommand(state, Prog_CommandKind_ZoomSet, wanted, 0, drag.pressOrder);
        }
        UI_SetNextPrefWidth(UI_Pixels(track));
        UI_SetNextPrefHeight(UI_Pixels(trackBottom - trackTop));
        UI_SetNextFloatingOffset((UI_Vec2){ trackX, trackTop });
        UI_SetNextCornerRadius(track * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->track });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        if (trackBottom > thumb) {
            UI_SetNextPrefWidth(UI_Pixels(track));
            UI_SetNextPrefHeight(UI_Pixels(trackBottom - thumb));
            UI_SetNextFloatingOffset((UI_Vec2){ trackX, thumb });
            UI_SetNextCornerRadius(track * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = theme->accent });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_SetNextPrefWidth(UI_Pixels(knob));
        UI_SetNextPrefHeight(UI_Pixels(knob));
        UI_SetNextFloatingOffset((UI_Vec2){ trackX + floorf((track - knob) * 0.5f), thumb - floorf(knob * 0.5f) });
        UI_SetNextCornerRadius(knob * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->text });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    #undef Prog__ZoomY
}

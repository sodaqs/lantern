// Where a tab being dragged can be dropped, drawn over the panels.

// One drop zone at `box` (in the panel's coordinates): a faint frame around a sketch of the panel it would make, one of `parts` across or down,
// the `target`th washed in the accent, and filled with it while the pointer is over the zone.
// Returns whether the pointer is over it.
function b32 Prog__DropZone(R_Rect box, R_Rect panel, u32 parts, b32 across, u32 target, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 width = box.x1 - box.x0, height = box.y1 - box.y0, pad = floorf(7.0f * m->scale + 0.5f), radius = m->panel - pad;
    b32 hot = UI_Contains((R_Rect){ panel.x0 + box.x0, panel.y0 + box.y0, panel.x0 + box.x1, panel.y0 + box.y1 }, UI->mouse);
    // Lifted off the list under it by a menu's shadow.
    Prog_DropShadow(0, box.x0, box.y0, width, height, m->panel, (Prog_PopupLook){ .scale = 1, .opacity = 1 }, (UI_Leave){0}, m);
    UI_SetNextFloatingOffset((UI_Vec2){ box.x0, box.y0 });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(m->panel);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = Prog_ReadableFill(), .border = Prog_PopupLine() });
    UI_Block *frame = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    UI_Parent(frame) {
        f32 innerWidth = width - 2 * pad, innerHeight = height - 2 * pad;
        f32 part = floorf(((across ? innerWidth : innerHeight) - (f32)(parts - 1) * pad) / (f32)parts);
        for (u32 i = 0; i < parts; ++i) {
            f32 lit = i == target ? Prog_Lit(UI_KeyFromStr(0, StrFormat(UI->frameArena, "DropZone/%u/%u/%g/%g", parts, target, (f64)box.x0, (f64)box.y0)), hot, Prog_Motion_Hover) : 0;
            R_Color fill = i == target ? Prog_Fade(theme->accent, 0.18f + 0.62f * lit) : Prog_HoverInk(1);
            UI_SetNextFloatingOffset(across ? (UI_Vec2){ pad + (f32)i * (part + pad), pad } : (UI_Vec2){ pad, pad + (f32)i * (part + pad) });
            UI_SetNextPrefWidth(UI_Pixels(across ? part : innerWidth));
            UI_SetNextPrefHeight(UI_Pixels(across ? innerHeight : part));
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextColors((UI_Colors){ .background = fill, .border = i == target ? theme->accent : Prog_ControlEdge(0) });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        }
    }
    return hot;
}

// While a tab is dragged over a panel, its drop zones: beside it on the left and right with into it between them in the middle, above it at the top and below it at the bottom.
// The tab's own panel has no "into", which would leave it where it is, and none at all while the tab is its only one, which a split would only move.
function void Prog_DropZones(Prog_State *state, R_Rect panel, f32 top, const Prog_Metrics *m)
{
    b32 own = Prog_PanelId(state) == state->browser.tabDrop.fromPanel;
    if (own && state->panel.tabCount <= 1) return;
    f32 s = m->scale, width = panel.x1 - panel.x0, height = panel.y1 - panel.y0;
    f32 side = floorf(70 * s), middle = floorf(96 * s), tall = floorf(94 * s), gap = floorf(12 * s), wide = floorf(118 * s), low = floorf(66 * s);
    f32 cx = floorf(width * 0.5f), cy = floorf(top + (height - top) * 0.5f);
    struct { R_Rect box; u32 parts; b32 across; u32 target; Prog_TabDrop drop; } zones[] = {
        { { cx - middle * 0.5f - gap - side, cy - tall * 0.5f, cx - middle * 0.5f - gap, cy + tall * 0.5f }, 2, true, 0, Prog_TabDrop_Left },
        { { cx - middle * 0.5f, cy - tall * 0.5f, cx + middle * 0.5f, cy + tall * 0.5f }, 1, true, 0, Prog_TabDrop_Into },
        { { cx + middle * 0.5f + gap, cy - tall * 0.5f, cx + middle * 0.5f + gap + side, cy + tall * 0.5f }, 2, true, 1, Prog_TabDrop_Right },
        { { cx - wide * 0.5f, top, cx + wide * 0.5f, top + low }, 2, false, 0, Prog_TabDrop_Top },
        { { cx - wide * 0.5f, height - low - gap, cx + wide * 0.5f, height - gap }, 2, false, 1, Prog_TabDrop_Bottom },
    };
    // The part of the panel the tab would take, washed under the zones while the pointer is over one: the body's half or all of it, and but for the bottom half a tab's height of the strip above it, shaped as a tab.
    for (u32 i = 0; i < CArrayCount(zones); ++i) {
        R_Rect box = zones[i].box;
        if ((own && zones[i].drop == Prog_TabDrop_Into) || !UI_Contains((R_Rect){ panel.x0 + box.x0, panel.y0 + box.y0, panel.x0 + box.x1, panel.y0 + box.y1 }, UI->mouse)) continue;
        Prog_TabDrop drop = zones[i].drop;
        // Over the panel's list and its column titles, its half or all of it, reaching a little up over the path bar's bottom, so that the titles
        // keep room under its edge, and a little in from its sides and the footer; the whole panel where it shows no list.
        u32 index = Prog_PanelIndex(state, Prog_PanelId(state));
        R_Rect list = index != UINT32_MAX ? state->panels[index].listRect : (R_Rect){0};
        if (list.y1 > list.y0) list.y0 -= state->panels[index].listHeader;
        // With the inspector open the split takes the panel as a whole, the inspector moving with the list, so its preview spans both.
        R_Rect inspector = index != UINT32_MAX ? state->panels[index].inspectorRect : (R_Rect){0};
        if (list.x1 > list.x0 && inspector.x1 > inspector.x0 && inspector.y1 > inspector.y0) {
            list = (R_Rect){ MinF32(list.x0, inspector.x0), MinF32(list.y0, inspector.y0), MaxF32(list.x1, inspector.x1), MaxF32(list.y1, inspector.y1) };
        }
        if (list.x1 <= list.x0 || list.y1 <= list.y0) list = panel;
        f32 inset = floorf(6.4f * s + 0.5f);
        f32 x0 = list.x0 - panel.x0 + inset, x1 = list.x1 - panel.x0 - inset, y0 = list.y0 - panel.y0 - inset, y1 = list.y1 - panel.y0 - inset;
        f32 midX = floorf((x0 + x1) * 0.5f), midY = floorf((y0 + y1) * 0.5f);
        if (drop == Prog_TabDrop_Left) x1 = midX;
        if (drop == Prog_TabDrop_Right) x0 = midX;
        if (drop == Prog_TabDrop_Top) y1 = midY;
        if (drop == Prog_TabDrop_Bottom) y0 = midY;
        // It grows out of the zone under the pointer into its place, easing out, afresh for each zone.
        UI_Key growKey = UI_KeyFromStr(UI_KeyFromStr(0, StrFormat(&state->frameArena, "SplitPreview/%" PRIu64, Prog_PanelId(state))), StrFormat(&state->frameArena, "%u", (u32)drop));
        if (UI_KeptOr(growKey, -1) < 0) UI_Animate(growKey, 0, 0);
        f32 grow = Prog_Steady(growKey, 1, Prog_Motion_DropZone), eased = Prog_EaseOut(grow);
        x0 = floorf(box.x0 + (x0 - box.x0) * eased + 0.5f), x1 = floorf(box.x1 + (x1 - box.x1) * eased + 0.5f);
        y0 = floorf(box.y0 + (y0 - box.y0) * eased + 0.5f), y1 = floorf(box.y1 + (y1 - box.y1) * eased + 0.5f);
        const Prog_Theme *theme = Prog_CurrentTheme();
        R_Color fill = Prog_Fade(theme->accent, 0.14f);
        UI_SetNextFloatingOffset((UI_Vec2){ x0, y0 });
        UI_SetNextPrefWidth(UI_Pixels(MaxF32(0, x1 - x0)));
        UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, y1 - y0)));
        UI_SetNextCornerRadius(m->radius);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .background = fill, .border = Prog_Fade(theme->accent, 0.6f) });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        break;
    }
    for (u32 i = 0; i < CArrayCount(zones); ++i) {
        if (own && zones[i].drop == Prog_TabDrop_Into) continue;
        if (Prog__DropZone(zones[i].box, panel, zones[i].parts, zones[i].across, zones[i].target, m)) {
            state->browser.tabDrop.kind = (u8)zones[i].drop;
            state->browser.tabDrop.panel = Prog_PanelId(state);
        }
    }
}

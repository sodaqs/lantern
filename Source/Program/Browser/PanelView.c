// One panel: its strip, its toolbar, its listing and its inspector.

// The key seed of panel `id`'s blocks; a nonzero parent keeps it from depending on the seed in use.
function UI_Key Prog_PanelKeySeed(u64 id)
{
    return UI_KeyFromStr(1, StrMake((const char *)&id, sizeof(id)));
}

// One panel at `rect`: its tab strip over its toolbar, column header and list; only the active panel has the filter and status bar, and the others are dimmed.
function void Prog_PanelUI(Prog_State *state, u32 index, R_Rect rect, R_Rect area, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_UsePanel(state, index);
    // Keys of blocks without a parent start from the panel's, so that panels showing the same folder keep apart.
    UI->keySeed = Prog_PanelKeySeed(state->panels[index].id);
    state->panel.rect = rect;
    if (UI_Contains(rect, UI->mouse) && state->panels[index].id != state->browser.closingPanel) state->browser.pointerPanel = state->panels[index].id;
    f32 width = rect.x1 - rect.x0, height = rect.y1 - rect.y0;
    // A panel whose inspector's list has the keyboard counts as active.
    b32 top = rect.y0 <= area.y0, active = index == state->activePanel || state->panels[state->activePanel].inspectorOf == state->panels[index].id;
    // A panel whose shown tab has its inspector open gives half of itself under the tab strip to it:
    // the right half, or the lower half when the panel is taller than wide or when asked.
    b32 inspecting = state->preview.shown;
    f32 mainHeight = height - (top ? m->separator : 0) - (top ? Prog_TitleStripHeight(m) : Prog_StripHeight(m));
    b32 below = state->inspector.layout == Prog_InspectorLayout_Below || (state->inspector.layout == Prog_InspectorLayout_Auto && mainHeight > width);
    if (inspecting) state->browser.inspectorBelow = below;
    f32 share = state->inspector.share > 0 ? state->inspector.share : 0.5f;
    // The inspector springs open as Apple's panels do: quickly, a little past its width and back, settling in about a third of a second;
    // it shuts on a stiffer spring that stops at the edge without swinging past. The list gives it room as it comes.
    // Each tab springs its own, so that switching to one shows its inspector as it was.
    f32 open = inspecting ? 1.0f : 0.0f;
    u64 tab = state->panel.tabCount ? state->panel.tabs[state->panel.activeTab].id : 0;
    UI_Animation *slide = UI_AnimationOf(UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorSlide/%" PRIu64, tab)), open);
    state->browser.inspectorSliding = false;
    if (slide && UI_SpringStep(slide, open, inspecting ? 0.28f : 0.2f, inspecting ? 0.76f : 1.0f)) {
        open = MaxF32(0, slide->value);
        state->browser.inspectorSliding = true;
        UI_KeepAnimating();
    }
    f32 previewWidth = open > 0 && !below ? floorf((width - m->separator) * share * open) : 0;
    f32 previewHeight = open > 0 && below ? floorf((mainHeight - m->separator) * share * open) : 0;
    f32 listWidth = width - previewWidth;
    Prog_Columns columns = Prog_ColumnsFor(state, scale, listWidth - 2 * m->inset - (state->panel.listScrolls ? Prog_ScrollGutter(m) : 0));
    // A panel a split just made zooms in from 60% of its size about its middle, easing with a 38 ms time constant.
    u64 split = state->panels[index].splitMicroseconds;
    if (split && UI->animate) {
        f32 grown = 1 - expf(-(f32)(UI->nowMicroseconds - Min(split, UI->nowMicroseconds)) / 38000.0f);
        if (grown < 0.995f) {
            UI_SetNextScale(0.6f + 0.4f * grown);
            UI_KeepAnimating();
        } else {
            state->panels[index].splitMicroseconds = 0;
        }
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *panel = UI_AddBlock(UI_Flag_Clip);
    UI_Parent(panel) {
        // The window's top border, over the title bar.
        if (top) Prog_Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        // A panel sliding out leaves the window's buttons and its corner to the panel that takes its place.
        b32 leaving = state->panels[index].id == state->browser.closingPanel;
        // The strip at the window's left edge, or sliding to it with the sidebar, keeps clear of the sidebar's toggle over it.
        f32 lead = top && !leaving && rect.x0 <= area.x0 ? MaxF32(0, Prog_ToggleRoom(m) - (area.x0 - UI->root->rect.x0)) : 0;
        Prog_TabStrip(state, width, top, lead, top && !leaving && rect.x1 >= area.x1, top && rect.x0 <= area.x0 ? state->window.sheetCorner : 0, scale, m);
        // The status bar slides up into the panel that becomes active and down out of the one that stops being it, the first more slowly; the one that stops being it fades to dim, while the new one brightens at once.
        Prog_Panel *own = &state->panels[index];
        if (!own->drawn || own->wasActive != active) {
            // A panel's first frame shows it settled, so the window does not open with a slide.
            if (own->drawn) own->focusMicroseconds = UI->nowMicroseconds;
            own->wasActive = (b8)active;
            own->drawn = true;
        }
        // Hide UI, or the status bar turned off, leaves a panel its status bar only while it filters, as the filter's box is in it.
        f32 shown = active && ((!state->sidebar.uiHidden && state->options.showStatusBar) || state->panel.filtering || state->tab.filter.length) ? 1 : 0, dimmed = active ? 0 : 1;
        if (own->focusMicroseconds && UI->animate) {
            f32 since = (f32)(UI->nowMicroseconds - Min(own->focusMicroseconds, UI->nowMicroseconds));
            if (shown > 0 || !active) shown = active ? 1 - expf(-since / 60000.0f) : expf(-since / 28000.0f);
            if (!active) dimmed = 1 - expf(-since / 25000.0f);
            if (since < 400000) UI_KeepAnimating();
            else own->focusMicroseconds = 0;
        }
        // Dimmed under a layer of the background, or on a see-through window, whose clear background would make that layer a dark slab over it, faded as much.
        f32 dim = (1.0f - (f32)(60 + state->options.inactiveShift) / 100.0f) * dimmed;
        // The fade would take the drop zones drawn inside it too, so it waits out a tab's drag.
        if (state->options.transparent && dim > 0.01f && !state->browser.tabDrag) UI_SetNextOpacity(1 - dim);
        UI_Block *main = Prog_Box(UI_Flex(), UI_Flex(), below ? UI_Layout_Vertical : UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(main) {
            UI_Block *listSide = Prog_Box(below ? UI_Flex() : UI_Pixels(listWidth), below ? UI_Pixels(mainHeight - previewHeight) : UI_Flex(), UI_Layout_Vertical, theme->background, 0);
            UI_Parent(listSide) {
                if (!state->sidebar.uiHidden) Prog__Toolbar(state, m);
                if (state->tab.directory.offline) Prog_ServerBanner(state, m);
                UI_Block *listColumn = Prog_Box(UI_Flex(), UI_Flex(), state->panel.miller ? UI_Layout_Horizontal : UI_Layout_Vertical, theme->background, 0);
                UI_Parent(listColumn) {
                    if (state->panel.miller) {
                        Prog__MillerView(state, below ? width : listWidth, m);
                    } else {
                        if (Prog_ZoomView(state->tab.zoom) == Prog_View_Details) {
                            Prog_Header(state, &columns, m);
                            Prog_Box(UI_Flex(), UI_Pixels(floorf(4.8f * scale + 0.5f)), UI_Layout_Horizontal, theme->background, 0);
                        }
                        Prog_List(state, &columns, m);
                    }
                }
                if (shown > 0.01f) {
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(floorf(m->pill * shown + 0.5f)));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_Block *slide = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(slide) Prog_StatusBar(state, m);
                }
            }
            // Shutting, it is an empty strip behind its divider, as its folder's list goes with it at once.
            if (inspecting) {
                Prog_Inspector(state, below ? previewHeight : previewWidth, below, m);
            } else if (previewWidth > 0 || previewHeight > 0) {
                Prog_Box(below ? UI_Flex() : UI_Pixels(m->separator), below ? UI_Pixels(m->separator) : UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog_Spacer(below ? UI_Flex() : UI_Pixels(MaxF32(0, previewWidth - m->separator)), below ? UI_Pixels(MaxF32(0, previewHeight - m->separator)) : UI_Flex());
            }
            if (!state->options.transparent && dim > 0.01f) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                UI_SetNextPrefWidth(UI_Pixels(width));
                UI_SetNextPrefHeight(UI_Pixels(MaxF32(0, height - m->bar)));
                R_Color layer = theme->background;
                layer.a = dim;
                UI_SetNextColors((UI_Colors){ .background = layer });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            // Every panel shows its zones from the start of a drag, over the dimming so that an inactive panel's show as clearly.
            if (state->browser.tabDrag) Prog_DropZones(state, (R_Rect){ rect.x0, rect.y0 + m->bar, rect.x1, rect.y1 }, 0, m);
        }
    }
}

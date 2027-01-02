// The bar under a listing: the filter, the counts and the view.

function void Prog__FolderSortIcon(Prog_FolderSort sort, R_Color color, f32 width, const Prog_Metrics *m);

// Whether the panel in use shows its status bar: Hide UI, or the bar turned off, leaves it only while the panel filters, as the filter's box is in it.
function b32 Prog_StatusBarShown(const Prog_State *state)
{
    return (!state->sidebar.uiHidden && state->options.showStatusBar) || state->panel.filtering || state->tab.filter.length;
}

function void Prog_StatusBar(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The pills sit in the panel's bottom corners, running past its edges by their corner radius, so that only their inner corners round off.
    f32 radius = floorf(10.4f * m->scale + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ -radius, 0, -radius, 0 });
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->pill));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *bar = UI_AddBlockFromKey(UI_KeyFromStr(0, S("StatusBar")), UI_Flag_DrawBackground);
    UI_Parent(bar) {
        // While filtering, the text sits in a darker field and the box grows to the right for the buttons that work the filter.
        // A narrow panel narrows the box, down to its icon, to keep the counts, the view and the zoom in sight.
        b32 active = state->panel.filtering || state->tab.filter.length;
        f32 inset = floorf(2.4f * m->scale + 0.5f);
        // The buttons' room opens and shuts easing, and snaps the last few pixels.
        f32 extra = active ? 4 * Prog_ToolbarButtonWidth(m) : 0, grown = UI_Animate(UI_KeyFromStr(0, S("FilterGrow")), extra, extra);
        if (fabsf(grown - extra) < floorf(20.0f * m->scale + 0.5f)) grown = extra;
        f32 want = floorf(m->line * 15.3f) + floorf(6.4f * m->scale + 0.5f) + radius + floorf(grown + 0.5f);
        f32 room = bar->rect.x1 - bar->rect.x0 + 2 * radius - state->panel.statusRight;
        if (bar->rect.x1 > bar->rect.x0 && state->panel.statusRight > 0) want = MinF32(want, MaxF32(radius + m->iconSlot + m->gap, room));
        UI_SetNextPrefWidth(UI_Pixels(want));
        UI_SetNextPrefHeight(UI_Pixels(m->pill + radius));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
        UI_SetNextChildrenPadding(active ? (UI_Padding){ radius, inset, m->gap, 0 } : (UI_Padding){ m->gap + radius, 0, m->gap, 0 });
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .background = theme->panel, .border = theme->tabBorder });
        UI_Block *filter = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FilterBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        state->panel.filterRect = filter->rect;
        UI_Interaction interaction = UI_InteractionFromBlock(filter);
        if (interaction.pressed) Prog_QueueCommand(state, Prog_CommandKind_StartFilter, 0, interaction.pressCount, interaction.pressOrder);
        UI_Parent(filter) {
            if (active) {
                f32 tall = m->pill - inset;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(tall + radius));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
                UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, 0, 0 });
                UI_SetNextCornerRadius(floorf(8.0f * m->scale + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->inner });
                UI_Block *well = UI_AddBlock(UI_Flag_DrawBackground);
                UI_Parent(well) {
                    Prog_SearchIcon(m->iconSlot - m->gap, tall, state->tab.filter.length ? theme->text : theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(tall));
                    UI_Block *field = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FilterField")), UI_Flag_Clip | UI_Flag_LeftMouseClickable);
                    Prog_EditMouse(state, field, &state->tab.filter, floorf(m->gap * 0.5f), Prog_CommandKind_FilterCaret, m);
                    UI_Parent(field) Prog_EditContents(&state->tab.filter, floorf(m->gap * 0.5f), floorf((tall - m->line) * 0.5f), state->panel.filtering, m);
                }
                UI_Block *buttons = Prog_Box(UI_Fill(), UI_Pixels(tall), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    Prog__ExpandButton(state, state->tab.expanded, m);
                    Prog_PillButton(state, S("FilterPin"), state->tab.filterSticky ? Icon_Pin : Icon_PinOff, Prog_CommandKind_ToggleFilterPin, state->tab.filterSticky, m);
                    Prog_PillButton(state, S("FilterApply"), Icon_Check, Prog_CommandKind_ApplyFilter, false, m);
                    Prog_PillButton(state, S("FilterOpen"), Icon_CornerDownLeft, Prog_CommandKind_OpenFocused, false, m);
                    Prog_PillButton(state, S("FilterRemove"), Icon_X, Prog_CommandKind_RemoveFilter, false, m);
                }
            } else {
                Prog_SearchIcon(m->iconSlot - m->gap, m->pill, theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                String placeholder = StrFormat(&state->frameArena, TrN(state->tab.directory.count, "Filter %u item...", "Filter %u items..."), (u32)state->tab.directory.count);
                Prog_Label(placeholder, UI_Flex(), m->pill, m->gap * 0.5f, theme->textDim, 0);
                // In the pill's middle, as the buttons of the filter field are in theirs.
                UI_Block *slot = Prog_Box(UI_Pixels(Prog_ToolbarButtonWidth(m)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(slot) Prog__ExpandButton(state, state->tab.expanded, m);
            }
        }

        Prog_Spacer(UI_Flex(), UI_Pixels(m->pill));

        String status = state->panel.error;
        // While a listing walks, what it has found so far: from the start for a new folder, and for the shown one's refresh once it has taken
        // a second, as the clock shows, so that quick refreshes, as while a copy writes into the folder, leave the counts of the rows shown still.
        u64 now = UI->nowMicroseconds;
        b32 counting = state->panel.directoryJob && (state->panel.loading || UI_Since(state->panel.listStarted) >= Prog_Microseconds(Prog_Wait_SlowListing));
        Prog_ListInput *walking = counting ? state->panel.directoryJob->input : NULL;
        u64 found = walking ? atomic_load(&walking->foundFolders) + atomic_load(&walking->foundFiles) : 0;
        if (!status.length && state->panel.loading && !found) {
            status = StrFormat(&state->frameArena, TrF("Loading %S..."), walking->path);
        }
        if (!status.length) {
            // Shown out of everything the folder holds; one number when nothing is left out.
            const Prog_Directory *directory = &state->tab.directory;
            u64 shown[2] = { state->tab.viewFolders, state->tab.viewCount - state->tab.viewFolders };
            u64 total[2] = { directory->totalFolders, directory->totalFiles };
            if (found) {
                shown[0] = atomic_load(&walking->shownFolders);
                shown[1] = atomic_load(&walking->shownFiles);
                total[0] = atomic_load(&walking->foundFolders);
                total[1] = atomic_load(&walking->foundFiles);
            }
            b32 hidden[2] = { state->tab.hideFolders, state->tab.hideFiles };
            String icons[2] = { Icon_FolderFilled, Icon_File };
            String keys[2] = { S("ToggleFolders"), S("ToggleFiles") };
            Prog_CommandKind kinds[2] = { Prog_CommandKind_ToggleFolders, Prog_CommandKind_ToggleFiles };
            UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, floorf(4.8f * m->scale + 0.5f) + radius, 0 });
            UI_SetNextCornerRadius(radius);
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextPrefWidth(UI_Fill());
            UI_SetNextPrefHeight(UI_Pixels(m->pill + radius));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextColors((UI_Colors){ .background = theme->panel });
            UI_Block *counts = UI_AddBlockFromKey(UI_KeyFromStr(0, S("StatusCounts")), UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            state->panel.statusRight = counts->rect.x1 - counts->rect.x0;
            counts->props.colors.border = theme->tabBorder;
            counts->props.childrenAlignment = (UI_Vec2){ 0, 0 };
            UI_Parent(counts) {
                // How long the listing has taken, once that is a second or more: counting while it walks, then kept.
                u64 took = walking ? now - Min(state->panel.listStarted, now) : state->panel.listTook;
                if (took >= Prog_Microseconds(Prog_Wait_SlowListing)) {
                    Prog_StatusIcon(Icon_Clock, 0, m->pill, theme->icon, m);
                    Prog_LabelPadded(StrFormat(&state->frameArena, "%.2f sec", (f64)took / 1e6), UI_TextContent(), m->pill, floorf(7.2f * m->scale + 0.5f), floorf(9.6f * m->scale + 0.5f), theme->text, 0);
                }
                if (counting) UI_KeepAnimating();
                else if (state->panel.directoryJob) Prog_WakeAt(state, state->panel.listStarted + Prog_Microseconds(Prog_Wait_SlowListing));
                for (u32 i = 0; i < 2; ++i) {
                    // Both while a walk counts, so that the text does not jump between one number and two as they meet and part.
                    String text = shown[i] == total[i] && !found ? Prog_FormatCount(&state->frameArena, total[i])
                                                       : StrFormat(&state->frameArena, "%S/%S", Prog_FormatCount(&state->frameArena, shown[i]), Prog_FormatCount(&state->frameArena, total[i]));
                    // Each count toggles whether its kind is listed.
                    UI_SetNextPrefWidth(UI_Fill());
                    UI_SetNextPrefHeight(UI_Pixels(m->pill));
                    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *toggle = UI_AddBlockFromKey(UI_KeyFromStr(0, keys[i]), UI_Flag_LeftMouseClickable);
                    UI_Interaction interaction = UI_InteractionFromBlock(toggle);
                    if (interaction.clicked) Prog_QueueCommand(state, kinds[i], 0, 0, interaction.clickOrder);
                    b32 hot = UI->hotKey == toggle->key;
                    UI_Parent(toggle) {
                        Prog_StatusIcon(icons[i], 0, m->pill, hidden[i] ? theme->iconDisabled : hot ? theme->text : theme->icon, m);
                        Prog_LabelPadded(text, UI_TextContent(), m->pill, floorf(7.2f * m->scale + 0.5f), floorf(9.6f * m->scale + 0.5f), hidden[i] ? theme->textDim : theme->text, 0);
                    }
                }
                // Where folders go among the files, which a click cycles, then a line before the view.
                Prog_Spacer(UI_Pixels(floorf(6.4f * m->scale + 0.5f)), UI_Pixels(m->pill));
                f32 sortWidth = floorf(R_TextWidth(m->icons, Icon_FolderUp) + 0.5f);
                UI_SetNextPrefWidth(UI_Pixels(sortWidth));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_Block *sortButton = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FolderSort")), UI_Flag_LeftMouseClickable);
                local_persist const String sortTips[Prog_FolderSort_Count] = { TrInit("Folders first, then files."), TrInit("Files first, then folders."), TrInit("Folders and files mixed.") };
                Prog_DescribeTooltip(state, Prog_CommandKind_CycleFolderSort, Prog_Tr(sortTips[state->tab.folderSort]));
                UI_Interaction sortClick = UI_InteractionFromBlock(sortButton);
                if (sortClick.clicked) Prog_QueueCommand(state, Prog_CommandKind_CycleFolderSort, 0, 0, sortClick.clickOrder);
                UI_Parent(sortButton) Prog__FolderSortIcon(state->tab.folderSort, UI->hotKey == sortButton->key ? theme->text : theme->icon, sortWidth, m);
                Prog_Spacer(UI_Pixels(floorf(12.8f * m->scale + 0.5f)), UI_Pixels(m->pill));
                // Centered on the icons' line.
                UI_SetNextPrefWidth(UI_Pixels(floorf(1.6f * m->scale + 0.5f)));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Parent(UI_AddBlock(0)) Prog_Box(UI_Pixels(floorf(1.6f * m->scale + 0.5f)), UI_Pixels(floorf(19.2f * m->scale + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog_Spacer(UI_Pixels(floorf(8.8f * m->scale + 0.5f)), UI_Pixels(m->pill));
                // The view and how far it is zoomed, as a bar filled to the zoom's percentage.
                Prog_View view = Prog_ZoomView(state->tab.zoom);
                const String viewIcons[Prog_View_Count] = { Icon_List, Icon_Menu, Icon_Columns3, Icon_Image };
                String name = Prog__ZoomName(state->tab.zoom);
                // The icon views' size after their name, dimmed; the other views are their name alone, the zoom picking the view there.
                String percent = view == Prog_View_Icons ? StrFormat(&state->frameArena, "%u%%", state->tab.zoom / 10) : (String){0};
                // The pointer over the view and its zoom shows the zoom popup.
                f32 nameGap = floorf(8.0f * m->scale + 0.5f), percentGap = percent.length ? floorf(6.4f * m->scale + 0.5f) : 0;
                UI_SetNextPrefWidth(UI_Pixels(R_TextWidth(m->icons, viewIcons[view]) + R_TextWidth(m->font, name) + nameGap + percentGap + R_TextWidth(m->font, percent)));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *viewButton = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ViewMenu")), UI_Flag_LeftMouseClickable);
                if (state->currentPanel == state->activePanel) state->browser.zoomAnchor = viewButton->rect;
                b32 viewHot = UI->hotKey == viewButton->key || (state->browser.zoomShown && state->currentPanel == state->activePanel);
                UI_Parent(viewButton) {
                Prog_StatusIcon(viewIcons[view], 0, m->pill, viewHot ? theme->text : theme->icon, m);
                Prog_LabelPadded(name, UI_TextContent(), m->pill, nameGap, 0, theme->text, 0);
                if (percent.length) Prog_LabelPadded(percent, UI_TextContent(), m->pill, percentGap, 0, theme->textDim, 0);
                }
            }
        } else {
            UI_SetNextPrefWidth(UI_TextContent());
            UI_SetNextPrefHeight(UI_Pixels(m->pill));
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(m->radius * 2);
            UI_SetNextColors((UI_Colors){ .background = theme->panel, .text = state->panel.error.length ? theme->textHeading : theme->text });
            UI_SetNextText(status);
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
        }
    }
}

// Folders first, last or among the files: Lucide's folder-up, folder-down and files, in the middle of the pill.
function void Prog__FolderSortIcon(Prog_FolderSort sort, R_Color color, f32 width, const Prog_Metrics *m)
{
    String icon = sort == Prog_FolderSort_First ? Icon_FolderUp : sort == Prog_FolderSort_Mixed ? Icon_Files : Icon_FolderDown;
    Prog_StatusIcon(icon, width, m->pill, color, m);
}

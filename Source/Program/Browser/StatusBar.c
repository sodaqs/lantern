// The bar under a listing: the filter, the counts and the view.

function void Prog__FolderSortIcon(Prog_FolderSort sort, R_Color color, f32 width, const Prog_Metrics *m);

function void Prog__StatusBar(Prog_State *state, const Prog_Metrics *m)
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
        b32 active = state->filtering || state->filter.length;
        f32 inset = floorf(2.4f * m->scale + 0.5f);
        // The buttons' room opens and shuts easing, and snaps the last few pixels.
        f32 extra = active ? 4 * Prog__ToolbarButtonWidth(m) : 0, grown = UI_Animate(UI_KeyFromStr(0, S("FilterGrow")), extra, extra);
        if (fabsf(grown - extra) < floorf(20.0f * m->scale + 0.5f)) grown = extra;
        f32 want = floorf(m->line * 15.3f) + floorf(6.4f * m->scale + 0.5f) + radius + floorf(grown + 0.5f);
        f32 room = bar->rect.x1 - bar->rect.x0 + 2 * radius - state->statusRight;
        if (bar->rect.x1 > bar->rect.x0 && state->statusRight > 0) want = MinF32(want, MaxF32(radius + m->iconSlot + m->gap, room));
        UI_SetNextPrefWidth(UI_Pixels(want));
        UI_SetNextPrefHeight(UI_Pixels(m->pill + radius));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
        UI_SetNextChildrenPadding(active ? (UI_Padding){ radius, inset, m->gap, 0 } : (UI_Padding){ m->gap + radius, 0, m->gap, 0 });
        UI_SetNextCornerRadius(radius);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextColors((UI_Colors){ .background = theme->panel, .border = theme->tabBorder });
        UI_Block *filter = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FilterBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        state->filterRect = filter->rect;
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
                    Prog__SearchIcon(m->iconSlot - m->gap, tall, state->filter.length ? theme->text : theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(tall));
                    UI_Block *field = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FilterField")), UI_Flag_Clip | UI_Flag_LeftMouseClickable);
                    Prog__EditMouse(state, field, &state->filter, floorf(m->gap * 0.5f), Prog_CommandKind_FilterCaret, m);
                    UI_Parent(field) Prog__EditContents(&state->filter, floorf(m->gap * 0.5f), floorf((tall - m->line) * 0.5f), state->filtering, m);
                }
                UI_Block *buttons = Prog__Box(UI_Fill(), UI_Pixels(tall), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    Prog__ExpandButton(state, state->expanded, m);
                    Prog__PillButton(state, S("FilterPin"), state->filterSticky ? Icon_Pin : Icon_PinOff, Prog_CommandKind_ToggleFilterPin, state->filterSticky, m);
                    Prog__PillButton(state, S("FilterApply"), Icon_Check, Prog_CommandKind_ApplyFilter, false, m);
                    Prog__PillButton(state, S("FilterOpen"), Icon_CornerDownLeft, Prog_CommandKind_OpenFocused, false, m);
                    Prog__PillButton(state, S("FilterRemove"), Icon_X, Prog_CommandKind_RemoveFilter, false, m);
                }
            } else {
                Prog__SearchIcon(m->iconSlot - m->gap, m->pill, theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                String placeholder = StrFormat(&state->frameArena, TrN(state->directory.count, "Filter %u item...", "Filter %u items..."), (u32)state->directory.count);
                Prog__Label(placeholder, UI_Flex(), m->pill, m->gap * 0.5f, theme->textDim, 0);
                // In the pill's middle, as the buttons of the filter field are in theirs.
                UI_Block *slot = Prog__Box(UI_Pixels(Prog__ToolbarButtonWidth(m)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(slot) Prog__ExpandButton(state, state->expanded, m);
            }
        }

        Prog__Spacer(UI_Flex(), UI_Pixels(m->pill));

        String status = state->error;
        // While a listing walks, what it has found so far: from the start for a new folder, and for the shown one's refresh once it has taken
        // a second, as the clock shows, so that quick refreshes, as while a copy writes into the folder, leave the counts of the rows shown still.
        u64 now = UI->nowMicroseconds;
        b32 counting = state->directoryJob && (state->loading || now - Min(state->listStarted, now) >= 1000000);
        Prog_JobInput *walking = counting ? state->directoryJob->input : NULL;
        u64 found = walking ? atomic_load(&walking->foundFolders) + atomic_load(&walking->foundFiles) : 0;
        if (!status.length && state->loading && !found) {
            status = StrFormat(&state->frameArena, TrF("Loading %S..."), walking->path);
        }
        if (!status.length) {
            // Shown out of everything the folder holds; one number when nothing is left out.
            const Prog_Directory *directory = &state->directory;
            u64 shown[2] = { state->viewFolders, state->viewCount - state->viewFolders };
            u64 total[2] = { directory->totalFolders, directory->totalFiles };
            if (found) {
                shown[0] = atomic_load(&walking->shownFolders);
                shown[1] = atomic_load(&walking->shownFiles);
                total[0] = atomic_load(&walking->foundFolders);
                total[1] = atomic_load(&walking->foundFiles);
            }
            b32 hidden[2] = { state->hideFolders, state->hideFiles };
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
            state->statusRight = counts->rect.x1 - counts->rect.x0;
            counts->props.colors.border = theme->tabBorder;
            counts->props.childrenAlignment = (UI_Vec2){ 0, 0 };
            UI_Parent(counts) {
                // How long the listing has taken, once that is a second or more: counting while it walks, then kept.
                u64 took = walking ? now - Min(state->listStarted, now) : state->listTook;
                if (took >= 1000000) {
                    Prog__StatusIcon(Icon_Clock, 0, m->pill, theme->icon, m);
                    Prog__LabelPadded(StrFormat(&state->frameArena, "%.2f sec", (f64)took / 1e6), UI_TextContent(), m->pill, floorf(7.2f * m->scale + 0.5f), floorf(9.6f * m->scale + 0.5f), theme->text, 0);
                }
                if (counting) UI_KeepAnimating();
                else if (state->directoryJob) Prog_WakeAt(state, state->listStarted + 1000000);
                for (u32 i = 0; i < 2; ++i) {
                    // Both while a walk counts, so that the text does not jump between one number and two as they meet and part.
                    String text = shown[i] == total[i] && !found ? Prog__FormatCount(&state->frameArena, total[i])
                                                       : StrFormat(&state->frameArena, "%S/%S", Prog__FormatCount(&state->frameArena, shown[i]), Prog__FormatCount(&state->frameArena, total[i]));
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
                        Prog__StatusIcon(icons[i], 0, m->pill, hidden[i] ? theme->iconDisabled : hot ? theme->text : theme->icon, m);
                        Prog__LabelPadded(text, UI_TextContent(), m->pill, floorf(7.2f * m->scale + 0.5f), floorf(9.6f * m->scale + 0.5f), hidden[i] ? theme->textDim : theme->text, 0);
                    }
                }
                // Where folders go among the files, which a click cycles, then a line before the view.
                Prog__Spacer(UI_Pixels(floorf(6.4f * m->scale + 0.5f)), UI_Pixels(m->pill));
                f32 sortWidth = floorf(R_TextWidth(m->icons, Icon_FolderUp) + 0.5f);
                UI_SetNextPrefWidth(UI_Pixels(sortWidth));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_Block *sortButton = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FolderSort")), UI_Flag_LeftMouseClickable);
                local_persist const String sortTips[Prog_FolderSort_Count] = { TrInit("Folders first, then files."), TrInit("Files first, then folders."), TrInit("Folders and files mixed.") };
                Prog__DescribeTooltip(state, Prog_CommandKind_CycleFolderSort, Prog_Tr(sortTips[state->folderSort]));
                UI_Interaction sortClick = UI_InteractionFromBlock(sortButton);
                if (sortClick.clicked) Prog_QueueCommand(state, Prog_CommandKind_CycleFolderSort, 0, 0, sortClick.clickOrder);
                UI_Parent(sortButton) Prog__FolderSortIcon(state->folderSort, UI->hotKey == sortButton->key ? theme->text : theme->icon, sortWidth, m);
                Prog__Spacer(UI_Pixels(floorf(12.8f * m->scale + 0.5f)), UI_Pixels(m->pill));
                // Centered on the icons' line.
                UI_SetNextPrefWidth(UI_Pixels(floorf(1.6f * m->scale + 0.5f)));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Parent(UI_AddBlock(0)) Prog__Box(UI_Pixels(floorf(1.6f * m->scale + 0.5f)), UI_Pixels(floorf(19.2f * m->scale + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(floorf(8.8f * m->scale + 0.5f)), UI_Pixels(m->pill));
                // The view and how far it is zoomed, as a bar filled to the zoom's percentage.
                Prog_View view = Prog_ZoomView(state->zoom);
                const String viewIcons[Prog_View_Count] = { Icon_List, Icon_Menu, Icon_Columns3, Icon_Image };
                String name = Prog__ZoomName(state->zoom);
                // The icon views' size after their name, dimmed; the other views are their name alone, the zoom picking the view there.
                String percent = view == Prog_View_Icons ? StrFormat(&state->frameArena, "%u%%", state->zoom / 10) : (String){0};
                // The pointer over the view and its zoom shows the zoom popup.
                f32 nameGap = floorf(8.0f * m->scale + 0.5f), percentGap = percent.length ? floorf(6.4f * m->scale + 0.5f) : 0;
                UI_SetNextPrefWidth(UI_Pixels(R_TextWidth(m->icons, viewIcons[view]) + R_TextWidth(m->font, name) + nameGap + percentGap + R_TextWidth(m->font, percent)));
                UI_SetNextPrefHeight(UI_Pixels(m->pill));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *viewButton = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ViewMenu")), UI_Flag_LeftMouseClickable);
                if (state->currentPanel == state->activePanel) state->zoomAnchor = viewButton->rect;
                b32 viewHot = UI->hotKey == viewButton->key || (state->zoomShown && state->currentPanel == state->activePanel);
                UI_Parent(viewButton) {
                Prog__StatusIcon(viewIcons[view], 0, m->pill, viewHot ? theme->text : theme->icon, m);
                Prog__LabelPadded(name, UI_TextContent(), m->pill, nameGap, 0, theme->text, 0);
                if (percent.length) Prog__LabelPadded(percent, UI_TextContent(), m->pill, percentGap, 0, theme->textDim, 0);
                }
            }
        } else {
            UI_SetNextPrefWidth(UI_TextContent());
            UI_SetNextPrefHeight(UI_Pixels(m->pill));
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextCornerRadius(m->radius * 2);
            UI_SetNextColors((UI_Colors){ .background = theme->panel, .text = state->error.length ? theme->textHeading : theme->text });
            UI_SetNextText(status);
            UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawText);
        }
    }
}

// The folder sort's icon in the block being built: the top of a folder over a bar for folders first, of a file for files
// first, and a folder in front of a file for both mixed. `behind` is what it is drawn on, which hides the file behind the folder.
// Folders first, last or among the files: Lucide's folder-up, folder-down and files, in the middle of the pill.
function void Prog__FolderSortIcon(Prog_FolderSort sort, R_Color color, f32 width, const Prog_Metrics *m)
{
    String icon = sort == Prog_FolderSort_First ? Icon_FolderUp : sort == Prog_FolderSort_Mixed ? Icon_Files : Icon_FolderDown;
    Prog__StatusIcon(icon, width, m->pill, color, m);
}

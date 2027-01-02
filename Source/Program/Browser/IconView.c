// The listing as icons and pictures, and the box dragged around items.

// The height of a drive's fullness bar in an icon view, which grows a little with the icons.
function f32 Prog__DriveBarHeight(f32 iconSize, const Prog_Metrics *m)
{
    return floorf((15.2f + 0.045f * (iconSize / m->scale - 48.0f)) * m->scale + 0.5f);
}

// How much taller a drive's icon view cell is than a file's, for the bar between its name and its free space.
function f32 Prog__DriveCellExtra(f32 iconSize, const Prog_Metrics *m)
{
    return floorf(10.4f * m->scale + 0.5f) + Prog__DriveBarHeight(iconSize, m);
}

// An icon view cell: the icon over the name and the size, centered, on a rounded box that shows only when selected, hovered or focused.
// A drive's shows how full it is instead of its size, as a bar over its free space.
function void Prog__IconCell(Prog_State *state, u64 index, UI_Key key, f32 width, f32 height, f32 iconSize, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_Entry *entry = &state->tab.directory.entries[index];
    b32 focused = state->tab.hasFocus && state->tab.focusedRow == index;
    b32 hot = UI->hotKey == key && !state->panel.loading && !state->browser.tabDrag;
    b32 highlighted = entry->selected || hot;
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0 });
    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf(9.0f * m->scale) + floorf(8.0f * m->scale) - floorf(4.8f * m->scale + 0.5f), 0, 0 });
    UI_SetNextCornerRadius(m->radius * 2);
    Prog_ItemLook look = Prog_ItemLookOf(entry->selected, hot, focused);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = look.fill, .border = look.border });
    UI_Block *cell = UI_AddBlockFromKey(key, look.flags | (!state->panel.loading ? UI_Flag_LeftMouseClickable | UI_Flag_RightMouseClickable : 0));
    b32 renaming = Prog__ItemRenaming(state, entry);
    // The whole cell is the item, so presses on it drag the files; the box selection starts from the space between cells.
    Prog__ItemInput(state, index, cell, key, true, renaming);
    String values[Prog_ColumnId_Count];
    Prog__EntryValues(state, entry, values);
    f32 text = width - m->gap;
    UI_Parent(cell) {
        // Over the whole cell, as its light is, rather than inside its padding, from its last layout; a cell new this frame has none yet.
        if (entry->selected && cell->rect.x1 > cell->rect.x0) Prog_CopyFlash(state->panel.itemsFlashTime, Prog_CurrentTheme()->text, 0.25f, (UI_Vec2){ -cell->props.childrenPadding.left, -cell->props.childrenPadding.top },
                                             UI_Pixels(cell->rect.x1 - cell->rect.x0), UI_Pixels(cell->rect.y1 - cell->rect.y0), m->radius * 2);
        Prog__ItemIcon(state, entry, iconSize, width, iconSize, 0.5f, 0, highlighted, m);
        // While several are selected, when asked, a checked box in the cell's corner takes it out of the selection, as the rows' does.
        f32 box = floorf(16.0f * m->scale + 0.5f), corner = floorf(6.4f * m->scale + 0.5f);
        UI_SetNextFloatingOffset((UI_Vec2){ corner, corner });
        UI_SetNextPrefWidth(UI_Pixels(box));
        UI_SetNextPrefHeight(UI_Pixels(box));
        UI_Parent(UI_AddBlock(UI_Flag_Floating)) Prog__ItemCheckbox(state, index, box, box, m);
        // A pencil in the other corner, on a server's file opened in another program.
        if (Prog_OpenedMark(state, entry)) {
            UI_SetNextFloatingOffset((UI_Vec2){ width - corner - Prog__PencilRoom(state, entry, m), corner });
            UI_SetNextPrefWidth(UI_Pixels(Prog__PencilRoom(state, entry, m)));
            UI_SetNextPrefHeight(UI_Pixels(box));
            UI_AddBlock(UI_Flag_Floating);
            Prog__Pencil(state, entry, 0, box, m);
        }
        if (renaming) {
            Prog_RenameBox(state, UI_Pixels(width), true, m);
        } else if (entry->drive) {
            u64 total = entry->file.size;
            Prog_Spacer(UI_Pixels(width), UI_Pixels(floorf(5.6f * m->scale + 0.5f)));
            Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, Prog_EntryName(state, entry), text), UI_Pixels(width), m->line, 0, entry->selected ? theme->contentSelection : hot ? theme->contentHover : theme->text, 0.5f);
            if (total) {
                Prog_Spacer(UI_Pixels(width), UI_Pixels(floorf(4.8f * m->scale + 0.5f)));
                f32 bar = MaxF32(0, width - 2 * floorf(12.8f * m->scale + 0.5f)), tall = Prog__DriveBarHeight(iconSize, m);
                UI_SetNextPrefWidth(UI_Pixels(bar));
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextCornerRadius(floorf(1.6f * m->scale + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->track, .border = theme->outline });
                UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip);
                UI_Parent(track) {
                    u64 used = total - Min(entry->freeBytes, total);
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                    UI_SetNextPrefWidth(UI_Pixels(floorf(bar * (f32)((f64)used / (f64)total))));
                    UI_SetNextPrefHeight(UI_Pixels(tall));
                    UI_SetNextColors((UI_Colors){ .background = theme->accent });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
                Prog_Spacer(UI_Pixels(width), UI_Pixels(floorf(3.2f * m->scale + 0.5f)));
                String free = values[Prog_ColumnId_FileSystem].length
                            ? StrFormat(&state->frameArena, TrF("%S free of %S (%S)"), values[Prog_ColumnId_FreeSpace], values[Prog_ColumnId_Size], values[Prog_ColumnId_FileSystem])
                            : StrFormat(&state->frameArena, TrF("%S free of %S"), values[Prog_ColumnId_FreeSpace], values[Prog_ColumnId_Size]);
                UI_SetNextFont(m->detail);
                Prog_Label(Prog_Ellipsize(&state->frameArena, m->detail, free, text), UI_Pixels(width), m->line, 0, Prog__ItemInk(state, entry, hot, false), 0.5f);
            }
        } else {
            // A long name takes a second line, as in Explorer.
            String lines[Prog_IconNameLines];
            u32 count = Prog_WrapName(&state->frameArena, m->font, Prog_EntryName(state, entry), text, lines, Prog_IconNameLines);
            for (u32 i = 0; i < count; ++i) Prog_Label(lines[i], UI_Pixels(width), m->line, 0, Prog__ItemInk(state, entry, hot, true), 0.5f);
            // The size in the item's ink for what is not its name, as a list row's, which stays readable on the selection.
            Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, values[Prog_ColumnId_Size], text), UI_Pixels(width), m->line, 0, Prog__ItemInk(state, entry, hot, false), 0.5f);
        }
    }
}

// The selection box: a faint fill with a dashed outline, in the list's padded coordinates.
function void Prog__Marquee(R_Rect box, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Color fill = theme->marquee;
    fill.a *= 0.16f;
    f32 width = box.x1 - box.x0, height = box.y1 - box.y0;
    UI_SetNextFloatingOffset((UI_Vec2){ box.x0, box.y0 });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextColors((UI_Colors){ .background = fill });
    UI_Block *area = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    UI_Parent(area) Prog_DashedOutline(width, height, 0, theme->marquee, m);
}

// Go To as it is drawn, over the window or in one of its own.

// The heights of Go To's parts: the field typed in, the footer and what is left between its rows and their edges.
typedef struct Prog__GoToParts { f32 field, footer, pad; } Prog__GoToParts;
function Prog__GoToParts Prog__GoToSizes(f32 s) { return (Prog__GoToParts){ floorf(39.2f * s + 0.5f), floorf(31.2f * s + 0.5f), floorf(4.0f * s + 0.5f) }; }

// A row of Go To: an item, by its place in those found, or, where that is -1, the title of its section.
typedef struct Prog__GoToRow {
    i32 item;
    i32 section;
    b32 ghost;        // one of a section folding up, in `ghosts`
} Prog__GoToRow;

// Go To as it is laid out: what was found, its rows, and which of them show.
typedef struct Prog__GoToLayout {
    b32 apart;        // in a window of its own, which it fills
    Prog_GoToItem *found;
    u32 count;
    String folder;    // the one typed, whose items these are
    b32 searching;
    b32 sections;     // the rows are in sections under titles that fold them
    Prog__GoToRow *rows;
    u32 rowCount, highlightRow;
    f32 field, footer, pad, width, radius;
    f32 room;         // what the rows can have of the window's height
    u32 visible;      // the rows that fit in it
    u32 first, shown;
    // A section easing open or shut has its rows, from `easeFrom` up to `easeTo`, in a clip `easeShown` tall of the `easeFull` they take.
    u32 easeFrom, easeTo;
    f32 easeShown, easeFull;
    Prog_GoToItem *ghosts;
    // The rows are `total` tall, of which `inner` shows, from `pixel` on, `most` at most, `lag` past where the first row drawn starts.
    f32 total, inner, most, pixel, lag, listHeight;
} Prog__GoToLayout;

// The rows in order: each section's title, then its items unless it is folded; a folder typed shows its items alone, as typing without a
// separator does, which searches.
function void Prog__GoToRows(Prog_State *state, Prog__GoToLayout *layout)
{
    layout->searching = !layout->folder.length && state->palette.text.length;
    layout->sections = !layout->folder.length && !layout->searching;
    layout->rows = ArenaPushArray(&state->frameArena, layout->count + Prog_SidebarGroupMax + 1, Prog__GoToRow);
    // A section with nothing in it, folded or not, has no title either.
    u64 shownRecents[Prog_ShownRecentCount];
    u64 sizes[Prog_GoToSection_Folder] = { Prog_ShownRecents(state, shownRecents), state->sidebar.bookmarks.header.count, state->sidebar.drives.header.count + state->servers.count,
                                           state->sidebar.places.header.count };
    for (u32 n = 0; n < (layout->sections ? Prog_SidebarGroupCount(state) : 1u); ++n) {
        u32 section = layout->sections ? Prog_GoToSectionAt(state, n) : 0;
        u64 size = section < Prog_GoToSection_Folder ? sizes[section] : state->sidebar.userGroups[section - Prog_GoToSection_Count].folders.header.count;
        if (layout->sections && !size) continue;
        if (layout->sections) layout->rows[layout->rowCount++] = (Prog__GoToRow){ .item = -1, .section = (i32)section };
        for (u32 i = 0; i < layout->count; ++i) {
            if (layout->sections && layout->found[i].section != section) continue;
            if (i == state->palette.highlight) layout->highlightRow = layout->rowCount;
            layout->rows[layout->rowCount++] = (Prog__GoToRow){ .item = (i32)i, .section = (i32)layout->found[i].section };
        }
    }
}

// Finds the rows that fit under `top` in the window, and scrolls to the highlighted one.
function void Prog__GoToScroll(Prog_State *state, Prog__GoToLayout *layout, f32 top, const Prog_Metrics *m)
{
    f32 s = m->scale, line = m->separator, row = m->row;
    R_Rect view = UI->root->rect;
    f32 bottom = layout->apart ? 0 : floorf(60.0f * s + 0.5f);
    layout->room = view.y1 - view.y0 - top - bottom - layout->field - 2 * line - layout->footer - 2 * layout->pad;
    // As the palette, the box reaches down to the bottom margin with the row after those that fit cut off.
    layout->visible = (u32)MaxF32(floorf((layout->room + line) / row), 1.0f);
    // The list scrolls only as far as keeps the highlight in sight, with the title above it at the top, unless the wheel scrolled it.
    if (!state->palette.wheeled && layout->highlightRow < state->goTo.scroll + 1) state->goTo.scroll = layout->highlightRow ? layout->highlightRow - (layout->sections && layout->rows[layout->highlightRow - 1].item < 0 ? 1 : 0) : 0;
    if (!state->palette.wheeled && layout->highlightRow >= state->goTo.scroll + layout->visible) state->goTo.scroll = layout->highlightRow - layout->visible + 1;
    state->goTo.scroll = layout->rowCount > layout->visible ? Min(state->goTo.scroll, layout->rowCount - layout->visible) : 0;
    layout->first = state->goTo.scroll;
    layout->shown = Min(layout->rowCount - layout->first, layout->visible + 1);
}

// A section folding or unfolding eases while its title is in sight: its items, those it had for one folding up, show in a clip
// `easeShown` tall, the rows after it move with it, and a box that does not fill its room grows or shrinks with it. The rows the list
// scrolls by are the ones it has once the section is done.
function void Prog__GoToEase(Prog_State *state, Prog__GoToLayout *layout, const Prog_Metrics *m)
{
    layout->easeFrom = UINT32_MAX;
    if (state->goTo.easeStart) {
        f32 since = (f32)(UI->nowMicroseconds - Min(state->goTo.easeStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        u32 section = state->goTo.easeSection, title = UINT32_MAX;
        for (u32 r = 0; r < layout->rowCount && title == UINT32_MAX; ++r) if (layout->rows[r].item < 0 && (u32)layout->rows[r].section == section) title = r;
        if (!UI->animate || !layout->sections || eased > 0.999f || title == UINT32_MAX) {
            state->goTo.easeStart = 0;
        } else {
            u32 end = title + 1;
            Prog__GoToRow *easedRows = layout->rows;
            if (state->goTo.easeFolding) {
                // Its items as they were, listed again with it unfolded.
                b32 kept = section < Prog_GoToSection_Folder && state->goTo.folded[section];
                u32 keptGroups = state->goTo.groupsFolded, ghostCount = 0;
                if (section < Prog_GoToSection_Folder) state->goTo.folded[section] = false;
                else state->goTo.groupsFolded &= ~(1u << (section - Prog_GoToSection_Count));
                String ghostFolder = {0};
                Prog_GoToItem *all = Prog_GoToMatches(state, &ghostCount, &ghostFolder);
                if (section < Prog_GoToSection_Folder) state->goTo.folded[section] = kept;
                state->goTo.groupsFolded = keptGroups;
                layout->ghosts = all;
                u32 ghostRows = 0;
                for (u32 i = 0; i < ghostCount; ++i) ghostRows += all[i].section == section;
                easedRows = ArenaPushArray(&state->frameArena, layout->rowCount + ghostRows + 1, Prog__GoToRow);
                MemCopy(easedRows, layout->rows, (title + 1) * sizeof(Prog__GoToRow));
                for (u32 i = 0; i < ghostCount; ++i) if (all[i].section == section) easedRows[end++] = (Prog__GoToRow){ (i32)i, (i32)section, true };
                MemCopy(easedRows + end, layout->rows + title + 1, (layout->rowCount - title - 1) * sizeof(Prog__GoToRow));
                layout->rowCount += end - title - 1;
            } else {
                while (end < layout->rowCount && layout->rows[end].item >= 0) ++end;
            }
            if (title < layout->first || title >= layout->first + layout->visible || end == title + 1) {
                state->goTo.easeStart = 0;
                if (state->goTo.easeFolding) layout->rowCount -= end - title - 1;
            } else {
                UI_KeepAnimating();
                layout->rows = easedRows;
                layout->easeFrom = title + 1;
                layout->easeTo = end;
                layout->easeFull = (f32)(end - title - 1) * m->row - (end == layout->rowCount ? m->separator : 0);
                layout->easeShown = floorf(layout->easeFull * (state->goTo.easeFolding ? 1 - eased : eased) + 0.5f);
                layout->shown = Min(layout->rowCount - layout->first, layout->visible + 1 + (end - title - 1));
            }
        }
    }
}

// The field typed in at the top, with buttons that step back, forward and up through what was typed.
function void Prog__GoToField(Prog_State *state, const Prog__GoToLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
    UI_SetNextPrefWidth(UI_Pixels(layout->width));
    UI_SetNextPrefHeight(UI_Pixels(layout->field));
    UI_Block *fieldClip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
    UI_Parent(fieldClip) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(layout->width));
        UI_SetNextPrefHeight(UI_Pixels(layout->field + layout->radius));
        UI_SetNextCornerRadius(layout->radius);
        UI_SetNextColors((UI_Colors){ .background = theme->inner });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextChildrenPadding((UI_Padding){ floorf(12.0f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
    UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(layout->field), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(box) {
        // The folder typed shows its own icon where the search glass is.
        const Prog_Icon *folderIcon = layout->folder.length ? Prog_FolderIcon(state, layout->folder) : NULL;
        f32 lead = floorf(22.4f * s + 0.5f);
        if (folderIcon) {
            UI_SetNextPrefWidth(UI_Pixels(lead));
            UI_SetNextPrefHeight(UI_Pixels(layout->field));
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextImage(folderIcon->texture, folderIcon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            // The glass sits a pixel further in than the folder's picture.
            f32 inset = floorf(0.8f * s + 0.5f);
            Prog_Spacer(UI_Pixels(inset), UI_Pixels(layout->field));
            Prog_SearchIcon(lead - inset, layout->field, theme->textDim, 0, 0, m);
        }
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(layout->field));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            if (!state->palette.text.length) {
                // A little past the caret.
                UI_SetNextFloatingOffset((UI_Vec2){ floorf(3.2f * s + 0.5f), floorf((layout->field - m->line) * 0.5f + 0.5f) });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Open or expand a folder..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog_EditContents(&state->palette.text, 0, floorf((layout->field - m->line) * 0.5f + 0.5f), true, m);
        }
        struct { String identity; String icon; Prog_CommandKind kind; b32 enabled; } buttons[] = {
            { S("GoToBack"), Icon_ArrowLeft, Prog_CommandKind_GoToBack, state->goTo.historyAt > 0 },
            { S("GoToForward"), Icon_ArrowRight, Prog_CommandKind_GoToForward, state->goTo.historyAt + 1 < state->goTo.history.header.count },
            { S("GoToUp"), Icon_ArrowUp, Prog_CommandKind_GoToUp, layout->folder.length != 0 },
        };
        for (u32 i = 0; i < CArrayCount(buttons); ++i) {
            UI_Interaction button = Prog_IconButton(buttons[i].identity, buttons[i].icon, theme->icon, buttons[i].enabled, m);
            if (button.clicked) Prog_QueueCommand(state, buttons[i].kind, 0, 0, button.clickOrder);
        }
        Prog_Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(layout->field));
        Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog_Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(layout->field));
        UI_Interaction close = Prog_CloseButton(S("GoToClose"), m);
        if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
    }
}

// The title of `section`, which folds it.
function void Prog__GoToTitle(Prog_State *state, i32 section, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, face = m->row - m->separator;
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoToSection/%d", section));
    b32 folded = Prog_GoToFolded(state, (u32)section);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(face));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(12.0f * s + 0.5f), 0 });
    UI_Block *title = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
    UI_Interaction interaction = UI_InteractionFromBlock(title);
    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GoToFold, (u64)section, 0, interaction.clickOrder);
    UI_Parent(title) {
        local_persist const String titles[] = { TrInit("Recents"), TrInit("Bookmarks"), TrInit("Storage"), TrInit("Places") };
        const String icons[] = { Icon_Clock, Icon_Bookmark, Icon_HardDrive, Icon_Folders };
        static_assert(CArrayCount(titles) == Prog_GoToSection_Folder, "a title for every section");
        b32 own = section >= Prog_GoToSection_Count;
        Prog_IconBlock(own ? Icon_FolderFilled : icons[section], (f32)state->icons.size + floorf(7.2f * s + 0.5f), face, theme->icon, 0, m);
        Prog_Label(own ? state->sidebar.userGroups[section - Prog_GoToSection_Count].name : Prog_Tr(titles[section]), UI_Flex(), face, 0, theme->text, 0);
        Prog_IconBlock(Prog_FoldGlyph(key, !folded), floorf(m->line * 1.2f), face, theme->icon, 0.5f, m);
    }
}

// A drive's `name`, with its fill under it as in the sidebar.
function void Prog__GoToDrive(const P_Place *drive, String name, f32 face, b32 highlighted, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 nameWidth = R_TextWidth(m->font, name), fill = MaxF32(2.0f, floorf(4.0f * s + 0.5f));
    f32 used = floorf(nameWidth * (f32)(drive->totalBytes - Min(drive->freeBytes, drive->totalBytes)) / (f32)drive->totalBytes);
    f32 textTop = floorf((face - m->line - fill * 2) * 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(nameWidth));
    UI_SetNextPrefHeight(UI_Pixels(face));
    UI_Block *stack = UI_AddBlock(0);
    UI_Parent(stack) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextColors((UI_Colors){ .text = theme->text });
        UI_SetNextText(name);
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + fill });
        UI_SetNextPrefWidth(UI_Pixels(nameWidth));
        UI_SetNextPrefHeight(UI_Pixels(fill));
        UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->text : theme->track });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + fill });
        UI_SetNextPrefWidth(UI_Pixels(used));
        UI_SetNextPrefHeight(UI_Pixels(fill));
        UI_SetNextColors((UI_Colors){ .background = theme->accent });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// The item of row `at`, which a click goes to.
function void Prog__GoToEntry(Prog_State *state, const Prog__GoToLayout *layout, Prog__GoToRow at, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, face = m->row - m->separator;
    Prog_GoToItem item = at.ghost ? layout->ghosts[at.item] : layout->found[at.item];
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoTo/%d/%S", at.section, item.path));
    b32 highlighted = !at.ghost && (u32)at.item == state->palette.highlight, hot = UI->hotKey == key;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(face));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    // Section items sit in from their title; a folder's items do not.
    UI_SetNextChildrenPadding((UI_Padding){ floorf((layout->sections ? 32.8f : 8.8f) * s + 0.5f), 0, layout->pad, 0 });
    UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = theme->selection });
    UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted ? UI_Flag_DrawBackground : 0) | (hot && !highlighted ? UI_Flag_DrawBorder : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(entry);
    if (interaction.clicked && !at.ghost) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, (u64)at.item, 0, interaction.clickOrder);
    UI_Parent(entry) {
        const Prog_Icon *icon = item.server ? NULL : item.file ? Prog_PathIcon(state, item.path, P_FileKind_File)
                                                    : item.drive ? Prog_PathIcon(state, item.path, P_FileKind_Drive) : Prog_FolderIcon(state, item.path);
        b32 faded = item.hidden && !highlighted;
        f32 slot = (f32)state->icons.size + floorf(7.2f * s + 0.5f);
        if (icon) {
            UI_SetNextPrefWidth(UI_Pixels(slot));
            UI_SetNextPrefHeight(UI_Pixels(face));
            UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->icons.size, (f32)state->icons.size }, (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
            UI_AddBlock(UI_Flag_DrawImage);
        } else {
            Prog_IconBlock(item.server ? Icon_Server : item.file ? Icon_File : item.drive ? Icon_HardDrive : Icon_FolderFilled, slot, face, faded ? theme->iconDisabled : theme->icon, 0, m);
        }
        // What was searched for shows in the match color, in the name and in the path.
        String name = item.name.length ? item.name : Prog_PathName(state, item.path);
        String where = item.server ? Prog_ServerShown(item.path) : Prog_GoToWhere(state, item.path), typed = Prog_EditText(&state->palette.text);
        R_Color dim = highlighted ? theme->text : theme->textDim;
        if (item.drive && item.drive->totalBytes) {
            Prog__GoToDrive(item.drive, name, face, highlighted, m);
        } else {
            Prog_MarkedLabel(&state->frameArena, name, layout->searching ? typed : (String){0}, m->font, face, faded ? theme->textDim : theme->text, faded, highlighted, m);
        }
        if (layout->sections || layout->searching) {
            Prog_Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(face));
            Prog_IconBlock(Icon_ChevronRight, R_TextWidth(m->icons, Icon_ChevronRight) + floorf(4.0f * s + 0.5f), face, dim, 0, m);
            Prog_MarkedLabel(&state->frameArena, where, layout->searching ? typed : (String){0}, m->detail, face, dim, faded, highlighted, m);
        }
    }
}

// The scroll bar: a thumb as long as the share of the rows shown, where they are among all of them. It sits in the list's padding, `gutter` wide,
// which moves up with the rows while they start part of a row in, so it is moved back down by as much. Dragged, as the palette's.
function void Prog__GoToScrollBar(Prog_State *state, const Prog__GoToLayout *layout, f32 gutter, const Prog_Metrics *m)
{
    f32 bar = floorf(6.4f * m->scale + 0.5f), track = layout->listHeight - 2 * layout->pad, thumb = MaxF32(floorf(track * layout->inner / layout->total), m->row);
    f32 wanted = Prog_ListScrollBar(&state->palette.scrollGrab, S("GoToScrollBar"), layout->width - layout->pad - gutter, floorf(layout->lag), gutter, bar, track, thumb,
                                    floorf((track - thumb) * layout->pixel / layout->most), layout->pixel, layout->total);
    if (wanted >= 0 && layout->rowCount > layout->visible) {
        f32 to = wanted / MaxF32(1, track - thumb) * layout->most;
        state->goTo.scroll = Min((u32)floorf(to / m->row + 0.5f), layout->rowCount - layout->visible);
        state->palette.wheeled = true;
    }
}

// The rows, as many as fit, and the scroll bar at their side.
function void Prog__GoToList(Prog_State *state, const Prog__GoToLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, line = m->separator;
    // Room on the right for the scroll bar while there is one.
    // A section easing counts for as much as it shows, so that the scroll bar comes and goes with it.
    f32 gutter = layout->most > 0.5f ? floorf(19.2f * s + 0.5f) : floorf(6.4f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ layout->pad, layout->pad - floorf(layout->lag), gutter, layout->pad + floorf(layout->lag) });
    UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels(layout->listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
    UI_Parent(list) {
        UI_Block *outside = NULL;
        for (u32 r = layout->first; r < layout->first + layout->shown; ++r) {
            Prog__GoToRow at = layout->rows[r];
            // The section easing open or shut has its items in a clip as tall as it shows.
            if (r == layout->easeFrom) outside = UI_PushParent(Prog_Box(UI_Flex(), UI_Pixels(layout->easeShown), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip));
            if (r == layout->easeTo && outside) {
                UI_PopParent(outside);
                outside = NULL;
            }
            if (at.item < 0) {
                Prog__GoToTitle(state, at.section, m);
                Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
                continue;
            }
            Prog__GoToEntry(state, layout, at, m);
            if (r + 1 < layout->first + layout->shown) Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
        }
        if (outside) UI_PopParent(outside);
        if (layout->most > 0.5f) Prog__GoToScrollBar(state, layout, gutter, m);
    }
}

// The keys that work it, in the footer.
function void Prog__GoToHints(Prog_State *state, const Prog__GoToLayout *layout, const Prog_Metrics *m)
{
    local_persist const char *const keys[] = { "Up", "Down", 0, "Tab", 0, "Enter", 0, "Right", 0, "Alt+E", 0, "Ctrl+Enter", 0, "Escape", 0 };
    // Shorter than the other footers' words, as Go To has more keys to name.
    local_persist const String words[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("all drives"), {0},
                                           TrInit("in panel"), {0}, TrInit("dismiss") };
    local_persist const String wordsDrives[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("places only"), {0},
                                                 TrInit("in panel"), {0}, TrInit("dismiss") };
    if (state->goTo.searching) UI_KeepAnimating();
    Prog_PaletteHints(keys, state->goTo.drives ? wordsDrives : words, CArrayCount(keys), layout->footer, Prog_CurrentTheme()->background, layout->radius, m);
}

// The palette's Go To mode: the path typed in a field with buttons that step back, forward and up through what was typed,
// then the recent folders and the bookmarks under titles that fold them, or what is inside the folder typed, and the keys that work it.
// In a window of its own it fills that, whose corners, edge and shadow are the system's, and stays as tall however few its rows.
function void Prog__GoTo(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__GoToLayout made = { .apart = state->goTo.apart }, *layout = &made;
    R_Rect view = UI->root->rect;
    if (!layout->apart) {
        Prog_CloseOutside(state, S("PaletteCatcher"), Prog_CommandKind_PaletteClose, 0);
    }
    layout->found = Prog_GoToMatches(state, &layout->count, &layout->folder);
    if (state->palette.highlight != UINT32_MAX) state->palette.highlight = layout->count ? Min(state->palette.highlight, layout->count - 1) : 0;
    f32 s = m->scale, line = m->separator, row = m->row;
    Prog__GoToParts parts = Prog__GoToSizes(s);
    layout->field = parts.field, layout->footer = parts.footer, layout->pad = parts.pad;
    f32 top = layout->apart ? 0 : 2 * m->bar + floorf(11.2f * s + 0.5f);
    Prog__GoToRows(state, layout);
    Prog__GoToScroll(state, layout, top, m);
    Prog__GoToEase(state, layout, m);
    layout->width = layout->apart ? view.x1 - view.x0 : floorf(Prog_PaletteWidth(view.x1 - view.x0, floorf(32.8f * s + 0.5f), s));
    f32 x = floorf((view.x1 - view.x0 - layout->width) * 0.5f);
    // As the palette's, the list is as tall as its rows, or the room while they overflow it, whatever its scroll: at the end the last row
    // lines up with its bottom, the rows starting a pixel offset into the one the scroll is on.
    layout->total = (f32)layout->rowCount * row - line - (layout->easeFull - layout->easeShown);
    layout->inner = MinF32(layout->total, layout->room);
    layout->most = MaxF32(0, layout->total - layout->inner);
    layout->pixel = MinF32((f32)layout->first * row, layout->most);
    u32 from = Min((u32)(layout->pixel / row), layout->first);
    layout->lag = layout->pixel - (f32)from * row;
    layout->shown = Min(layout->rowCount - from, layout->shown + (layout->first - from) + 1);
    layout->first = from;
    layout->listHeight = (layout->apart ? layout->room : layout->inner) + 2 * layout->pad;
    f32 height = layout->field + line + layout->listHeight + line + layout->footer;
    // It rises into place as it opens and fades as it closes, at its own size throughout. A window of its own is there at once, whole.
    Prog_PopupLook look = layout->apart ? (Prog_PopupLook){ 1, 1 } : Prog_PaletteLook(state->palette.fade, UI_KeyFromStr(0, S("GoToReveal")));
    layout->radius = layout->apart ? 0 : floorf(8.0f * s + 0.5f);
    Prog_Popup popup = { .x = x, .y = top, .width = layout->width, .height = height, .radius = layout->radius, .opacity = look.opacity, .scale = look.scale, .noShadow = layout->apart,
                         .noBlur = layout->apart, .fill = Prog_FloatingFill() };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("GoTo")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        Prog__GoToField(state, layout, m);
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__GoToList(state, layout, m);
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog__GoToHints(state, layout, m);
    }
    if (layout->apart && !PlatformPanelNeedsBorder()) return;
    Prog_PopupEdge(&popup, m);
}

// Go To in its own window, which it fills.
function void Prog_BuildGoTo(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    Prog_Metrics metrics = Prog_FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->options.squareCorners;
    UI->reverseScroll = state->options.reverseScroll;
    UI->root->props.childrenPadding = (UI_Padding){0};
    Prog__GoTo(state, &metrics);
}

// That window's size on a display of `roomWidth` by `roomHeight` pixels: as wide as Go To is in a window over all of it, and two thirds as tall,
// 800 logical pixels at most, less what no whole row fits in.
function void Prog_GoToWindowSize(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale, i32 roomWidth, i32 roomHeight, i32 *width, i32 *height)
{
    Prog_Metrics metrics = Prog_FrameMetrics(state, font, icons, scale);
    Prog__GoToParts parts = Prog__GoToSizes(scale);
    f32 chrome = parts.field + parts.footer + 2 * parts.pad + metrics.separator;
    f32 rows = MaxF32(1, floorf((MinF32((f32)roomHeight * 0.66f, 800.0f * scale) - chrome) / metrics.row));
    *width = (i32)floorf(Prog_PaletteWidth((f32)roomWidth, floorf(32.8f * scale + 0.5f), scale));
    *height = (i32)(chrome + rows * metrics.row);
}

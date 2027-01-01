// Go To as it is drawn, over the window or in one of its own.

// The heights of Go To's parts: the field typed in, the footer and what is left between its rows and their edges.
typedef struct Prog__GoToParts { f32 field, footer, pad; } Prog__GoToParts;
function Prog__GoToParts Prog__GoToSizes(f32 s) { return (Prog__GoToParts){ floorf(39.2f * s + 0.5f), floorf(31.2f * s + 0.5f), floorf(4.0f * s + 0.5f) }; }

// The palette's Go To mode: the path typed in a field with buttons that step back, forward and up through what was typed,
// then the recent folders and the bookmarks under titles that fold them, or what is inside the folder typed, and the keys that work it.
// In a window of its own it fills that, whose corners, edge and shadow are the system's, and stays as tall however few its rows.
function void Prog__GoTo(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 apart = state->gotoApart;
    R_Rect view = UI->root->rect;
    if (!apart) {
        UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
        UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
        UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PaletteCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
        UI_Interaction outside = UI_InteractionFromBlock(catcher);
        if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, outside.pressOrder);
    }
    u32 count;
    String folder;
    Prog_GoToItem *found = Prog_GoToMatches(state, &count, &folder);
    if (state->paletteHighlight != UINT32_MAX) state->paletteHighlight = count ? Min(state->paletteHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, row = m->row;
    Prog__GoToParts parts = Prog__GoToSizes(s);
    f32 field = parts.field, footer = parts.footer, pad = parts.pad;
    f32 top = apart ? 0 : 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f), bottom = apart ? 0 : floorf(60.0f * s + 0.5f);
    // The rows in order: each section's title, then its items unless it is folded; a folder typed shows its items alone.
    typedef struct { i32 item; i32 section; b32 ghost; } Row;
    // Typing without a separator searches, and the rows found are one list too.
    b32 searching = !folder.length && state->palette.length;
    b32 sections = !folder.length && !searching;
    Row *rows = ArenaPushArray(&state->frameArena, count + Prog_SidebarGroupMax + 1, Row);
    u32 rowCount = 0, highlightRow = 0;
    // A section with nothing in it, folded or not, has no title either.
    u64 shownRecents[Prog_ShownRecentCount];
    u64 sizes[Prog_GoToSection_Folder] = { Prog_ShownRecents(state, shownRecents), state->bookmarks.header.count, state->drives.header.count + state->serverCount, state->places.header.count };
    for (u32 n = 0; n < (sections ? Prog_SidebarGroupCount(state) : 1u); ++n) {
        u32 section = sections ? Prog_GoToSectionAt(state, n) : 0;
        u64 size = section < Prog_GoToSection_Folder ? sizes[section] : state->userGroups[section - Prog_GoToSection_Count].folders.header.count;
        if (sections && !size) continue;
        if (sections) rows[rowCount++] = (Row){ .item = -1, .section = (i32)section };
        for (u32 i = 0; i < count; ++i) {
            if (sections && found[i].section != section) continue;
            if (i == state->paletteHighlight) highlightRow = rowCount;
            rows[rowCount++] = (Row){ .item = (i32)i, .section = (i32)found[i].section };
        }
    }
    f32 room = view.y1 - view.y0 - top - bottom - field - 2 * line - footer - 2 * pad;
    // As the palette, the box reaches down to the bottom margin with the row after those that fit cut off.
    u32 visible = (u32)MaxF32(floorf((room + line) / row), 1.0f);
    // The list scrolls only as far as keeps the highlight in sight, with the title above it at the top, unless the wheel scrolled it.
    if (!state->paletteWheeled && highlightRow < state->gotoScroll + 1) state->gotoScroll = highlightRow ? highlightRow - (sections && rows[highlightRow - 1].item < 0 ? 1 : 0) : 0;
    if (!state->paletteWheeled && highlightRow >= state->gotoScroll + visible) state->gotoScroll = highlightRow - visible + 1;
    state->gotoScroll = rowCount > visible ? Min(state->gotoScroll, rowCount - visible) : 0;
    u32 first = state->gotoScroll, shown = Min(rowCount - first, visible + 1);
    // A section folding or unfolding eases while its title is in sight: its items, those it had for one folding up, show in a clip
    // `easeShown` tall, the rows after it move with it, and a box that does not fill its room grows or shrinks with it. The rows the list
    // scrolls by are the ones it has once the section is done.
    u32 easeFrom = UINT32_MAX, easeTo = 0;
    f32 easeShown = 0, easeFull = 0;
    Prog_GoToItem *ghosts = NULL;
    if (state->gotoEaseStart) {
        f32 since = (f32)(UI->nowMicroseconds - Min(state->gotoEaseStart, UI->nowMicroseconds)) / 1e6f, eased = 1 - expf(-34.0f * since);
        u32 section = state->gotoEaseSection, title = UINT32_MAX;
        for (u32 r = 0; r < rowCount && title == UINT32_MAX; ++r) if (rows[r].item < 0 && (u32)rows[r].section == section) title = r;
        if (!UI->animate || !sections || eased > 0.999f || title == UINT32_MAX) {
            state->gotoEaseStart = 0;
        } else {
            u32 end = title + 1;
            Row *easedRows = rows;
            if (state->gotoEaseFolding) {
                // Its items as they were, listed again with it unfolded.
                b32 kept = section < Prog_GoToSection_Folder && state->gotoFolded[section];
                u32 keptGroups = state->gotoGroupsFolded, ghostCount = 0;
                if (section < Prog_GoToSection_Folder) state->gotoFolded[section] = false;
                else state->gotoGroupsFolded &= ~(1u << (section - Prog_GoToSection_Count));
                String ghostFolder = {0};
                Prog_GoToItem *all = Prog_GoToMatches(state, &ghostCount, &ghostFolder);
                if (section < Prog_GoToSection_Folder) state->gotoFolded[section] = kept;
                state->gotoGroupsFolded = keptGroups;
                ghosts = all;
                u32 ghostRows = 0;
                for (u32 i = 0; i < ghostCount; ++i) ghostRows += all[i].section == section;
                easedRows = ArenaPushArray(&state->frameArena, rowCount + ghostRows + 1, Row);
                MemCopy(easedRows, rows, (title + 1) * sizeof(Row));
                for (u32 i = 0; i < ghostCount; ++i) if (all[i].section == section) easedRows[end++] = (Row){ (i32)i, (i32)section, true };
                MemCopy(easedRows + end, rows + title + 1, (rowCount - title - 1) * sizeof(Row));
                rowCount += end - title - 1;
            } else {
                while (end < rowCount && rows[end].item >= 0) ++end;
            }
            if (title < first || title >= first + visible || end == title + 1) {
                state->gotoEaseStart = 0;
                if (state->gotoEaseFolding) rowCount -= end - title - 1;
            } else {
                UI_KeepAnimating();
                rows = easedRows;
                easeFrom = title + 1;
                easeTo = end;
                easeFull = (f32)(end - title - 1) * row - (end == rowCount ? line : 0);
                easeShown = floorf(easeFull * (state->gotoEaseFolding ? 1 - eased : eased) + 0.5f);
                shown = Min(rowCount - first, visible + 1 + (end - title - 1));
            }
        }
    }
    f32 width = apart ? view.x1 - view.x0 : floorf(Prog__PaletteWidth(view.x1 - view.x0, margin, s));
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f);
    // As the palette's, the list is as tall as its rows, or the room while they overflow it, whatever its scroll: at the end the last row
    // lines up with its bottom, the rows starting a pixel offset into the one the scroll is on.
    f32 total = (f32)rowCount * row - line - (easeFull - easeShown), inner = MinF32(total, room), most = MaxF32(0, total - inner);
    f32 pixel = MinF32((f32)first * row, most);
    u32 from = Min((u32)(pixel / row), first);
    f32 lag = pixel - (f32)from * row;
    shown = Min(rowCount - from, shown + (first - from) + 1);
    first = from;
    f32 listHeight = (apart ? room : inner) + 2 * pad;
    f32 height = field + line + listHeight + line + footer;
    // It rises into place as it opens and fades as it closes, at its own size throughout. A window of its own is there at once, whole.
    Prog__PopupLook look = apart ? (Prog__PopupLook){ 1, 1 } : Prog__PaletteLook(state, UI_KeyFromStr(0, S("GoToReveal")));
    f32 opacity = look.opacity;
    f32 radius = apart ? 0 : floorf(8.0f * s + 0.5f);
    UI_SetNextScale(look.scale);
    if (!apart) Prog__DropShadow(x, top, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(apart ? 0 : Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("GoTo")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(field));
        UI_Block *fieldClip = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
        UI_Parent(fieldClip) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(field + radius));
            UI_SetNextCornerRadius(radius);
            UI_SetNextColors((UI_Colors){ .background = theme->inner });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.0f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            // The folder typed shows its own icon where the search glass is.
            const Prog_Icon *folderIcon = folder.length ? Prog_FolderIcon(state, folder) : NULL;
            f32 lead = floorf(22.4f * s + 0.5f);
            if (folderIcon) {
                UI_SetNextPrefWidth(UI_Pixels(lead));
                UI_SetNextPrefHeight(UI_Pixels(field));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextImage(folderIcon->texture, folderIcon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                // The glass sits a pixel further in than the folder's picture.
                f32 inset = floorf(0.8f * s + 0.5f);
                Prog__Spacer(UI_Pixels(inset), UI_Pixels(field));
                Prog__SearchIcon(lead - inset, field, theme->textDim, 0, 0, m);
            }
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.length) {
                    // A little past the caret.
                    UI_SetNextFloatingOffset((UI_Vec2){ floorf(3.2f * s + 0.5f), floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Open or expand a folder..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->palette, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            struct { String identity; String icon; Prog_CommandKind kind; b32 enabled; } buttons[] = {
                { S("GoToBack"), Icon_ArrowLeft, Prog_CommandKind_GoToBack, state->gotoHistoryAt > 0 },
                { S("GoToForward"), Icon_ArrowRight, Prog_CommandKind_GoToForward, state->gotoHistoryAt + 1 < state->gotoHistory.header.count },
                { S("GoToUp"), Icon_ArrowUp, Prog_CommandKind_GoToUp, folder.length != 0 },
            };
            for (u32 i = 0; i < CArrayCount(buttons); ++i) {
                UI_Interaction button = Prog__TextButton(buttons[i].identity, buttons[i].icon, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                         theme->icon, theme->text, theme->iconDisabled, buttons[i].enabled, m);
                if (button.clicked) Prog_QueueCommand(state, buttons[i].kind, 0, 0, button.clickOrder);
            }
            Prog__Spacer(UI_Pixels(floorf(6.4f * s + 0.5f)), UI_Pixels(field));
            Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
            Prog__Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(field));
            UI_Interaction close = Prog__CloseButton(S("GoToClose"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        // Room on the right for the scroll bar while there is one.
        // A section easing counts for as much as it shows, so that the scroll bar comes and goes with it.
        b32 scrolls = most > 0.5f;
        f32 bar = floorf(6.4f * s + 0.5f), gutter = scrolls ? floorf(19.2f * s + 0.5f) : floorf(6.4f * s + 0.5f);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad - floorf(lag), gutter, pad + floorf(lag) });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            UI_Block *outside = NULL;
            for (u32 r = first; r < first + shown; ++r) {
                Row at = rows[r];
                f32 face = row - line;
                // The section easing open or shut has its items in a clip as tall as it shows.
                if (r == easeFrom) outside = UI_PushParent(Prog__Box(UI_Flex(), UI_Pixels(easeShown), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip));
                if (r == easeTo && outside) {
                    UI_PopParent(outside);
                    outside = NULL;
                }
                if (at.item < 0) {
                    // A section's title, which folds it.
                    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoToSection/%d", at.section));
                    b32 folded = Prog_GoToFolded(state, (u32)at.section);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(12.0f * s + 0.5f), 0 });
                    UI_Block *title = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
                    UI_Interaction interaction = UI_InteractionFromBlock(title);
                    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GoToFold, (u64)at.section, 0, interaction.clickOrder);
                    UI_Parent(title) {
                        local_persist const String titles[] = { TrInit("Recents"), TrInit("Bookmarks"), TrInit("Storage"), TrInit("Places") };
                        const String icons[] = { Icon_Clock, Icon_Bookmark, Icon_HardDrive, Icon_Folders };
                        static_assert(CArrayCount(titles) == Prog_GoToSection_Folder, "a title for every section");
                        b32 own = at.section >= Prog_GoToSection_Count;
                        Prog__Icon(own ? Icon_FolderFilled : icons[at.section], (f32)state->iconSize + floorf(7.2f * s + 0.5f), face, theme->icon, 0, m);
                        Prog__Label(own ? state->userGroups[at.section - Prog_GoToSection_Count].name : Prog_Tr(titles[at.section]), UI_Flex(), face, 0, theme->text, 0);
                        Prog__Icon(Prog__FoldGlyph(key, !folded), floorf(m->line * 1.2f), face, theme->icon, 0.5f, m);
                    }
                    Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
                    continue;
                }
                Prog_GoToItem item = at.ghost ? ghosts[at.item] : found[at.item];
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GoTo/%d/%S", at.section, item.path));
                b32 highlighted = !at.ghost && (u32)at.item == state->paletteHighlight, hot = UI->hotKey == key;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                // Section items sit in from their title; a folder's items do not.
                UI_SetNextChildrenPadding((UI_Padding){ floorf((sections ? 32.8f : 8.8f) * s + 0.5f), 0, pad, 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = theme->selection });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted ? UI_Flag_DrawBackground : 0) | (hot && !highlighted ? UI_Flag_DrawBorder : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked && !at.ghost) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, (u64)at.item, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    const Prog_Icon *icon = item.server ? NULL : item.file ? Prog_PathIcon(state, item.path, P_FileKind_File) : item.drive ? Prog_PathIcon(state, item.path, P_FileKind_Drive) : Prog_FolderIcon(state, item.path);
                    b32 faded = item.hidden && !highlighted;
                    f32 slot = (f32)state->iconSize + floorf(7.2f * s + 0.5f);
                    if (icon) {
                        UI_SetNextPrefWidth(UI_Pixels(slot));
                        UI_SetNextPrefHeight(UI_Pixels(face));
                        UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                        UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, (R_Color){ 1, 1, 1, faded ? theme->hiddenAmount.r : 1 });
                        UI_AddBlock(UI_Flag_DrawImage);
                    } else {
                        Prog__Icon(item.server ? Icon_Server : item.file ? Icon_File : item.drive ? Icon_HardDrive : Icon_FolderFilled, slot, face, faded ? theme->iconDisabled : theme->icon, 0, m);
                    }
                    // What was searched for shows in the match color, in the name and in the path.
                    String name = item.name.length ? item.name : Prog_PathName(state, item.path), where = item.server ? Prog_ServerShown(item.path) : Prog__GoToWhere(state, item.path), typed = Prog_EditText(&state->palette);
                    R_Color dim = highlighted ? theme->text : theme->textDim;
                    if (item.drive && item.drive->totalBytes) {
                        // A drive's fill shows under its name, as in the sidebar.
                        f32 nameWidth = R_TextWidth(m->font, name), bar = MaxF32(2.0f, floorf(4.0f * s + 0.5f));
                        f32 used = floorf(nameWidth * (f32)(item.drive->totalBytes - Min(item.drive->freeBytes, item.drive->totalBytes)) / (f32)item.drive->totalBytes);
                        f32 textTop = floorf((face - m->line - bar * 2) * 0.5f);
                        UI_SetNextPrefWidth(UI_Pixels(nameWidth));
                        UI_SetNextPrefHeight(UI_Pixels(face));
                        UI_Block *stack = UI_AddBlock(0);
                        UI_Parent(stack) {
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                            UI_SetNextPrefHeight(UI_Pixels(m->line));
                            UI_SetNextColors((UI_Colors){ .text = theme->text });
                            UI_SetNextText(name);
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + bar });
                            UI_SetNextPrefWidth(UI_Pixels(nameWidth));
                            UI_SetNextPrefHeight(UI_Pixels(bar));
                            UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->text : theme->track });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                            UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop + m->line + bar });
                            UI_SetNextPrefWidth(UI_Pixels(used));
                            UI_SetNextPrefHeight(UI_Pixels(bar));
                            UI_SetNextColors((UI_Colors){ .background = theme->accent });
                            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                        }
                    } else {
                        Prog__MarkedLabel(state, name, searching ? typed : (String){0}, m->font, face, faded ? theme->textDim : theme->text, faded, highlighted, m);
                    }
                    if (sections || searching) {
                        Prog__Spacer(UI_Pixels(floorf(5.6f * s + 0.5f)), UI_Pixels(face));
                        Prog__Icon(Icon_ChevronRight, R_TextWidth(m->icons, Icon_ChevronRight) + floorf(4.0f * s + 0.5f), face, dim, 0, m);
                        Prog__MarkedLabel(state, where, searching ? typed : (String){0}, m->detail, face, dim, faded, highlighted, m);
                    }
                }
                if (r + 1 < first + shown) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
            }
            if (outside) UI_PopParent(outside);
            if (scrolls) {
                // The scroll bar: a thumb as long as the share of the rows shown, where they are among all of them. It sits in the list's
                // padding, which moves up with the rows while they start part of a row in, so it is moved back down by as much. Dragged, as
                // the palette's.
                f32 track = listHeight - 2 * pad, thumb = MaxF32(floorf(track * inner / total), row);
                f32 wanted = Prog__ListScrollBar(state, S("GoToScrollBar"), width - pad - gutter, floorf(lag), gutter, bar, track, thumb, floorf((track - thumb) * pixel / most), pixel, total);
                if (wanted >= 0 && rowCount > visible) {
                    f32 to = wanted / MaxF32(1, track - thumb) * most;
                    state->gotoScroll = Min((u32)floorf(to / row + 0.5f), rowCount - visible);
                    state->paletteWheeled = true;
                }
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "Up", "Down", 0, "Tab", 0, "Enter", 0, "Right", 0, "Alt+E", 0, "Ctrl+Enter", 0, "Escape", 0 };
        // Shorter than the other footers' words, as Go To has more keys to name.
        local_persist const String words[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("all drives"), {0},
                                               TrInit("in panel"), {0}, TrInit("dismiss") };
        local_persist const String wordsDrives[] = { {0}, {0}, TrInit("navigate"), {0}, TrInit("next folder"), {0}, TrInit("open"), {0}, TrInit("expand"), {0}, TrInit("places only"), {0},
                                                     TrInit("in panel"), {0}, TrInit("dismiss") };
        if (state->gotoSearching) UI_KeepAnimating();
        Prog__PaletteHints(keys, state->gotoDrives ? wordsDrives : words, CArrayCount(keys), footer, theme->background, radius, m);
    }
    if (apart && !PlatformPanelNeedsBorder()) return;
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// Go To in its own window, which it fills.
function void Prog_BuildGoTo(Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    UI->squareCorners = state->squareCorners;
    UI->reverseScroll = state->reverseScroll;
    UI->root->props.childrenPadding = (UI_Padding){0};
    Prog__GoTo(state, &metrics);
}

// That window's size on a display of `roomWidth` by `roomHeight` pixels: as wide as Go To is in a window over all of it, and two thirds as tall,
// 800 logical pixels at most, less what no whole row fits in.
function void Prog_GoToWindowSize(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale, i32 roomWidth, i32 roomHeight, i32 *width, i32 *height)
{
    Prog_Metrics metrics = Prog__FrameMetrics(state, font, icons, scale);
    Prog__GoToParts parts = Prog__GoToSizes(scale);
    f32 chrome = parts.field + parts.footer + 2 * parts.pad + metrics.separator;
    f32 rows = MaxF32(1, floorf((MinF32((f32)roomHeight * 0.66f, 800.0f * scale) - chrome) / metrics.row));
    *width = (i32)floorf(Prog__PaletteWidth((f32)roomWidth, floorf(32.8f * scale + 0.5f), scale));
    *height = (i32)(chrome + rows * metrics.row);
}

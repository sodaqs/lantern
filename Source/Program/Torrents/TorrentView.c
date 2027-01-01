// A torrent in the inspector: its files to be ticked.

// A box that ticks a torrent's file `row` to be downloaded, or with UINT64_MAX all of them: filled with a tick when it is, with a dash when some
// of them are. It stays as it is, dimmed, while the download runs.
function void Prog__TorrentCheck(Prog_State *state, UI_Key key, u32 mark, u64 row, b32 fixed, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 box = floorf(16.0f * m->scale + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(box));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        UI_SetNextPrefWidth(UI_Pixels(box));
        UI_SetNextPrefHeight(UI_Pixels(box));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextFont(m->iconsSmall);
        UI_SetNextOpacity(fixed ? 0.5f : 1);
        UI_SetNextColors((UI_Colors){ .background = theme->selection, .border = UI->hotKey == key && !fixed ? theme->text : theme->tabBorder, .text = theme->text });
        UI_SetNextText(mark == 2 ? Icon_Check : Icon_Minus);
        UI_Block *check = UI_AddBlockFromKey(key, (fixed ? 0 : UI_Flag_LeftMouseClickable) | UI_Flag_DrawBorder | (mark ? UI_Flag_DrawBackground | UI_Flag_DrawText : 0));
        UI_Interaction tick = UI_InteractionFromBlock(check);
        if (tick.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTorrentToggle, row, 0, tick.clickOrder);
    }
}

// A torrent's files in the inspector, ticked to be downloaded: a box over them that ticks all of them, with the torrent's name and how many of
// them and of their bytes are ticked, then each file with its folders dimmed and its size. Only the rows in sight are built, and while the
// download runs, what it chose stays as it is.
function void Prog__InspectorTorrent(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_TorrentInfo *torrent = &state->torrent;
    f32 s = m->scale, row = m->row, gutter = Prog__ScrollGutter(m), box = floorf(16.0f * s + 0.5f);
    String path = Prog_JoinPath(frame, state->directory.path, entry->file.name);
    b32 fixed = Prog_TorrentSlot(state, path) != UINT32_MAX || Prog_TorrentWaiting(state, path) != UINT64_MAX;
    // The files shown, which leave out the padding.
    u32 *shown = ArenaPushArray(frame, torrent->fileCount, u32), count = 0, ticked = 0;
    u64 bytes = 0;
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        if (torrent->files[i].pad) continue;
        shown[count++] = i;
        if (!state->torrentSkip[i]) ++ticked, bytes += torrent->files[i].size;
    }
    // Keyed, for its width from the last frame, which the name is cut to; level with the rows' sizes, left of their scroll bar's room.
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset + gutter, 0 });
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *header = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentHeader")), 0);
    UI_Parent(header) {
        Prog__TorrentCheck(state, UI_KeyFromStr(0, S("TorrentAll")), ticked == count ? 2 : ticked ? 1 : 0, UINT64_MAX, fixed, row, m);
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        String summary = StrFormat(frame, "%S \u00B7 %S", StrFormat(frame, TrF("%u of %u"), ticked, count), Prog_FormatSize(frame, bytes));
        f32 room = MaxF32(0, header->rect.x1 - header->rect.x0 - 2 * m->inset - gutter - box - 2 * m->gap - R_TextWidth(m->detail, summary));
        Prog__Label(Prog__Ellipsize(frame, m->font, torrent->name, room), UI_Flex(), row, 0, theme->textHeading, 0);
        UI_SetNextFont(m->detail);
        Prog__LabelPadded(summary, UI_TextContent(), row, m->gap, 0, theme->textDim, 1);
    }
    Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ 0, 0, gutter, 0 });
    UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentFiles")), UI_Flag_Clip | UI_Flag_Scrollable);
    // A new torrent starts at its top.
    if (state->inspectorResetScroll) list->scrollOffset = list->scrollShown = (UI_Vec2){0}, state->inspectorResetScroll = false;
    UI_Parent(list) {
        // The rows in sight, and enough for a first frame that has no height yet.
        f32 view = MaxF32(list->rect.y1 - list->rect.y0, 40 * row);
        u32 first = (u32)Min((u64)MaxF32(0, floorf(list->scrollShown.y / row)), (u64)count);
        u32 last = (u32)Min((u64)first + (u64)ceilf(view / row) + 2, (u64)count);
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)first * row));
        f32 width = list->rect.x1 - list->rect.x0 - gutter - 2 * m->inset - box - m->gap;
        // Columns level from row to row: the widest size in sight, and once how far each is known, a usage bar and its percent in what the
        // widest name in sight leaves, within bounds.
        f32 sizeWidth = 0, nameWidth = 0;
        for (u32 k = first; k < last; ++k) {
            sizeWidth = MaxF32(sizeWidth, R_TextWidth(m->detail, Prog_FormatSize(frame, torrent->files[shown[k]].size)));
            nameWidth = MaxF32(nameWidth, R_TextWidth(m->font, torrent->files[shown[k]].path));
        }
        sizeWidth += m->gap;
        f32 usageWidth = state->torrentDone ? m->gap + floorf(UI__Clamp(width - sizeWidth - nameWidth - 2 * m->gap, 96.0f * s, 240.0f * s)) : 0;
        R_Color washed = theme->selection;
        washed.a *= theme->hoverAmount.r;
        for (u32 k = first; k < last; ++k) {
            u32 index = shown[k];
            const Prog_TorrentFile *file = &torrent->files[index];
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "TorrentFile/%u", index));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextColors((UI_Colors){ .background = washed });
            UI_Block *line = UI_AddBlockFromKey(key, (fixed ? 0 : UI_Flag_LeftMouseClickable) | (UI->hotKey == key && !fixed ? UI_Flag_DrawBackground : 0));
            UI_Interaction pick = UI_InteractionFromBlock(line);
            if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTorrentToggle, index, 0, pick.clickOrder);
            UI_Parent(line) {
                Prog__TorrentCheck(state, UI_KeyFromStr(key, S("Check")), state->torrentSkip[index] ? 0 : 2, index, fixed, row, m);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
                // Its name whole where it fits, its folders cut first.
                String size = Prog_FormatSize(frame, file->size);
                f32 room = MaxF32(0, width - sizeWidth - usageWidth);
                Index slash = StrIndexChar(file->path, '/', SSF_SearchBackwards);
                String folders = slash.exists ? StrFromTo(file->path, 0, (i64)slash.value + 1) : (String){0}, leaf = slash.exists ? StrFrom(file->path, slash.value + 1) : file->path;
                f32 leafWidth = R_TextWidth(m->font, leaf);
                if (folders.length) Prog__Label(Prog__Ellipsize(frame, m->font, folders, MaxF32(0, room - leafWidth)), UI_TextContent(), row, 0, theme->textDim, 0);
                Prog__Label(Prog__Ellipsize(frame, m->font, leaf, room), UI_TextContent(), row, 0, state->torrentSkip[index] ? theme->textDim : theme->text, 0);
                Prog__Spacer(UI_Flex(), UI_Pixels(row));
                // How far it is once that is known: a bar filled that far, then its percent.
                if (state->torrentDone) {
                    f32 share = file->size ? (f32)Min(state->torrentDone[index], file->size) / (f32)file->size : 1;
                    Prog__UsageCell(StrFormat(frame, "%u%%", (u32)floorf(share * 100)), usageWidth, row, m->gap, 0, share >= 1 ? theme->accent : theme->textDim, m);
                }
                UI_SetNextFont(m->detail);
                Prog__LabelPadded(size, UI_Pixels(sizeWidth), row, m->gap, 0, theme->textDim, 1);
            }
        }
        Prog__Spacer(UI_Flex(), UI_Pixels((f32)(count - last) * row));
    }
    Prog__ScrollBar(list, row, S("TorrentFiles"), 1, m);
}

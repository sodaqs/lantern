// The facts of an item, an audio file's tags among them, and the line that converts it.

// The tags' labels, by Prog_AudioTagKeys.
global const String Prog_AudioTagLabels[Prog_AudioTagCount] = {
    TrInit("Title"), TrInit("Artist"), TrInit("Album"), TrInit("Album artist"), TrInit("Year"), TrInit("Track"), TrInit("Genre"), TrInit("Comment"),
};

// The item's permissions where the system has them, as the inspector's toolbar shows them: their letters, owner's, group's and others',
// each turned on and off by a click.
function void Prog__PermissionChips(Prog_State *state, const Prog_Entry *entry, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    u16 mode = entry->file.mode;
    state->permissionsPath = Prog_JoinPath(frame, state->directory.path, entry->file.name);
    local_persist const char letters[3] = { 'r', 'w', 'x' };
    f32 cell = floorf(14.4f * s + 0.5f), apart = floorf(6.4f * s + 0.5f), gap = MaxF32(1, floorf(1.6f * s + 0.5f));
    UI_SetNextPrefWidth(UI_Pixels(9 * cell + 2 * apart + 6 * gap));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Parent(UI_AddBlock(0)) {
        for (u32 bit = 0; bit < 9; ++bit) {
            if (bit && bit % 3 == 0) Prog__Spacer(UI_Pixels(apart), UI_Pixels(height));
            else if (bit) Prog__Spacer(UI_Pixels(gap), UI_Pixels(height));
            u16 flag = (u16)(0400 >> bit);
            b32 on = (mode & flag) != 0;
            UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Permission/%u", bit));
            b32 hot = UI->hotKey == key;
            UI_SetNextPrefWidth(UI_Pixels(cell));
            UI_SetNextPrefHeight(UI_Pixels(cell));
            UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            // As ls and eza color them: read in yellow, write in red and run in green, the scheme's own.
            R_Color ink = bit % 3 == 0 ? theme->codeNumber : bit % 3 == 1 ? theme->danger : theme->codeString;
            UI_SetNextColors((UI_Colors){ .background = hot ? theme->hover : theme->track, .text = on ? ink : theme->textDim });
            UI_SetNextText(on ? StrMake(&letters[bit % 3], 1) : S("-"));
            UI_Block *letter = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable);
            UI_Interaction toggle = UI_InteractionFromBlock(letter);
            if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_PermissionsSet, 0, 0, toggle.clickOrder)->target = (u64)(mode ^ flag);
            local_persist const String tips[9] = {
                TrInit("The owner may read"), TrInit("The owner may write"), TrInit("The owner may run"),
                TrInit("The group may read"), TrInit("The group may write"), TrInit("The group may run"),
                TrInit("Others may read"), TrInit("Others may write"), TrInit("Others may run"),
            };
            if (hot) Prog__PopupTooltip(state, Prog_Tr(tips[bit]));
        }
    }
}

// The value of the audio field `field` in a row of the inspector's details, lit under the pointer, which a press types in, in a field while it
// does; `dim` for one with no value of its own, cut to `room` and aligned at `alignX`; a `locked` one, too long to edit, takes no press.
function void Prog__TagField(Prog_State *state, u32 field, String value, b32 dim, b32 locked, f32 room, f32 row, f32 alignX, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorTag/%u", field));
    b32 typing = state->tagField == field, hot = UI->hotKey == key && !locked;
    // The folder's name has no label beside it saying what it is, as a tag has, so it is always in a box, which shows it can be typed in.
    b32 boxed = field == Prog_TagFieldFolder;
    f32 inset = floorf(4.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextFont(m->detail);
    UI_SetNextTextAlignment((UI_Vec2){ alignX, 0.5f });
    if (boxed && !typing) UI_SetNextChildrenPadding((UI_Padding){ inset, 0, inset, 0 });
    UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = typing ? theme->inner : hot ? theme->hover : (R_Color){0}, .border = typing ? theme->outlineSelection : theme->tabBorder,
                                  .text = dim ? theme->textDim : theme->text });
    if (!typing) UI_SetNextText(Prog__Ellipsize(&state->frameArena, m->detail, value, room - (boxed ? 2 * inset : 0)));
    UI_Block *box = UI_AddBlockFromKey(key, UI_Flag_DrawBackground | (locked ? 0 : UI_Flag_LeftMouseClickable) | UI_Flag_Clip | (typing || boxed ? UI_Flag_DrawBorder : 0) |
                                                (typing ? 0 : UI_Flag_DrawText));
    // The text cursor over it says it can be typed in, as the fill under the pointer does.
    if (hot || (typing && UI__Contains(box->rect, UI->mouse))) state->cursor = PlatformCursor_Text;
    if (typing) state->tagFieldRect = box->rect;
    UI_Interaction press = UI_InteractionFromBlock(box);
    if (press.pressed && !typing && !locked) Prog_QueueCommand(state, Prog_CommandKind_InspectorTagEdit, field - 1u, 0, press.pressOrder);
    if (typing) UI_Parent(box) Prog__EditContents(&state->tagEdit, inset, floorf((row - m->line) * 0.5f), true, m);
}

// The format Convert Audio converts to, `format`, as a button that drops the list of them under it, and its width; with no `row` it is only measured.
function f32 Prog__ConvertFormatButton(Prog_State *state, u32 format, f32 row, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, apart = floorf(6.4f * s + 0.5f), chevron = floorf(m->line * 1.2f);
    String label = Prog_AudioFormatLabels[format];
    f32 width = R_TextWidth(m->detail, label) + 2 * apart + chevron;
    if (row <= 0) return width;
    UI_Key formatKey = UI_KeyFromStr(0, S("InspectorAudioFormat"));
    // Lit while its menu is open, as the other dropdowns' buttons are.
    b32 listed = state->menuOpen && state->menuOpener == Prog_CommandKind_InspectorAudioFormatMenu;
    R_Color wash = listed ? theme->selection : Prog__ButtonWash(formatKey, UI->hotKey == formatKey, UI->activeKey == formatKey, theme->selection);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ apart, 0, apart, 0 });
    UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
    UI_SetNextColors((UI_Colors){ .background = wash });
    UI_Block *button = UI_AddBlockFromKey(formatKey, UI_Flag_LeftMouseClickable | (wash.a > 0 ? UI_Flag_DrawBackground : 0));
    UI_Interaction pick = UI_InteractionFromBlock(button);
    UI_Parent(button) {
        UI_SetNextFont(m->detail);
        Prog__Label(label, UI_TextContent(), row, 0, theme->text, 0);
        Prog__SmallIcon(Icon_ChevronDown, chevron, row, theme->textDim, 0.5f, m);
    }
    if (pick.clicked) {
        Prog_QueueCommand(state, Prog_CommandKind_InspectorAudioFormatMenu, 0, 0, pick.clickOrder)->at = (UI_Vec2){ button->rect.x0, button->rect.y1 + floorf(2.4f * s + 0.5f) };
    }
    if (pick.hot) Prog__PopupTooltip(state, Tr("The format Convert Audio converts to."));
    return width;
}

// Convert Audio on one line, `room` wide, for the inspector's footer or under its list: the format, the folder beside the files it goes into,
// typed in as a tag is, and the button that converts them, last, after everything it takes, which for a folder's or a selection's files says it
// takes all of them. In less room the labels go, the folder's first.
function void Prog__ConvertLine(Prog_State *state, f32 room, f32 height, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, row = floorf(20.8f * s + 0.5f);
    b32 all = state->bulk.count && state->currentPanel == state->activePanel;
    String toLabel = Tr("Convert to"), nameLabel = Tr("Folder name"), convert = all ? Tr("Convert All") : Tr("Convert");
    // Never the format the file is in already.
    u32 format = Prog__InspectorConvertFormat(state);
    f32 toWidth = R_TextWidth(m->detail, toLabel) + m->gap, nameWidth = R_TextWidth(m->detail, nameLabel) + m->gap, button = Prog__ActionButtonWidth(convert, m);
    f32 fixed = Prog__ConvertFormatButton(state, format, 0, m) + m->gap + floorf(64.0f * s + 0.5f) + m->gap + button;
    b32 names = room >= fixed + toWidth + nameWidth, says = room >= fixed + toWidth;
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *line = Prog__Box(UI_Pixels(room), UI_Pixels(height), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(line) {
        if (says) {
            UI_SetNextFont(m->detail);
            Prog__Label(toLabel, UI_Pixels(toWidth), row, 0, theme->textDim, 0);
        }
        f32 used = Prog__ConvertFormatButton(state, format, row, m) + (says ? toWidth : 0) + (names ? nameWidth : 0) + 2 * m->gap + button;
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        if (names) {
            UI_SetNextFont(m->detail);
            Prog__Label(nameLabel, UI_Pixels(nameWidth), row, 0, theme->textDim, 0);
        }
        String into = Prog_AudioFolder(format, StrMake((const char *)state->audioFolder, state->audioFolderLength));
        Prog__TagField(state, Prog_TagFieldFolder, into, false, false, MaxF32(0, room - used), row, 0, m);
        if (UI->hotKey == UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorTag/%u", (u32)Prog_TagFieldFolder))) {
            Prog__PopupTooltip(state, Tr("The folder beside the file that the converted audio goes into."));
        }
        Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
        UI_Interaction go = Prog__ActionButton(S("InspectorConvert"), convert, true, m);
        if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_ConvertAudio, 0, 0, go.clickOrder);
    }
}

function void Prog__InspectorDetails(Prog_State *state, const Prog_Entry *entry, f32 paneWidth, f32 paneHeight, f32 under, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // It opens under the toolbar, whose name and button stay in sight over it, as a menu does: fading in while its rows spread from a little closer together.
    if (!state->inspectorDetails) return;
    UI_Key reveal = UI_KeyFromStr(0, S("InspectorDetailsReveal"));
    f32 opacity = Prog__FadeIn(reveal);
    f32 s = m->scale, row = floorf(20.8f * s * Prog__PopupGrow(reveal) + 0.5f), margin = floorf(9.6f * s + 0.5f);
    f32 width = floorf(MinF32(MaxF32(paneWidth - 2 * margin, 244.0f * s), 358.4f * s) + 0.5f);
    f32 top = floorf(3.2f * s + 0.5f), bottom = floorf(6.4f * s + 0.5f), left = floorf(13.6f * s + 0.5f), right = floorf(12.8f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    Arena *frame = &state->frameArena;
    b32 folder = entry->file.kind == P_FileKind_Directory;
    String path = P_NativePath(frame, Prog_JoinPath(frame, state->directory.path, entry->file.name));
    String none = S("--");
    String size = folder ? (entry->measured ? Prog_FormatSize(frame, entry->bytes) : none) : Prog_FormatSize(frame, entry->file.size);
    String created = entry->file.createdTimeUnix ? P_FormatFileTime(frame, entry->file.createdTimeUnix) : none;
    String labels[24], values[24];
    u8 tags[24] = {0};
    u32 count = 0;
    labels[count] = Tr("Path"), values[count++] = path;
    labels[count] = Tr("Type"), values[count++] = Prog_Tr(entry->type);
    labels[count] = Tr("Size"), values[count++] = size;
    if (folder) {
        labels[count] = Tr("Subfolders"), values[count++] = entry->measured && entry->folders ? StrFormat(frame, "%" PRIu64, entry->folders) : none;
        labels[count] = Tr("Subfiles"), values[count++] = entry->measured && entry->files ? StrFormat(frame, "%" PRIu64, entry->files) : none;
    }
    labels[count] = Tr("Created"), values[count++] = created;
    labels[count] = Tr("Modified"), values[count++] = Prog_EntryModified(frame, entry);
    // A file with more than one name, each a hard link to the same data, once its preview has counted them.
    if (!folder && state->previewLinks > 1 && !Prog_PreviewComing(state)) labels[count] = Tr("Hard links"), values[count++] = StrFormat(frame, "%u", state->previewLinks);
    // A picture's size in pixels, once it is read; a video's is among its details.
    // Not the picture kept up from the item before while this one's is read.
    // A PDF's page has a size in points, not pixels, so it has none.
    b32 pictured = state->previewImage && !Prog_PreviewComing(state) && !state->previewWaveform && !state->pdf.pageCount && !Prog_IsVideo(entry->file.name) && state->previewImageWidth > 0;
    if (pictured) labels[count] = Tr("Dimensions"), values[count++] = StrFormat(frame, "%d \u00D7 %d", state->previewImageWidth, state->previewImageHeight);
    // An audio or video file's details, once its preview has read them.
    for (u64 at = 0; state->previewMedia.length && at < state->previewMedia.length && count < CArrayCount(labels);) {
        Index end = StrIndexChar(StrFrom(state->previewMedia, at), '\n', SSF_CountOnFail);
        String line = StrFromTo(state->previewMedia, at, (i64)(at + end.value));
        at += end.value + 1;
        Index tab = StrIndexChar(line, '\t', SSF_None);
        if (tab.exists) labels[count] = Prog_Tr(StrFromTo(line, 0, (i64)tab.value)), values[count++] = StrFrom(line, tab.value + 1);
    }
    // An audio file's tags, which a click types in where FFmpeg can write them; or those several share, those selected or the folder's, in
    // place of the one file's, with "Mixed" for a tag they differ in, but for the title and the track, which are each file's own.
    b32 tools = Prog__HasFfmpeg(state) && !Prog_Distant(state);
    b32 bulk = tools && state->bulk.count && state->currentPanel == state->activePanel;
    b32 editable = tools && !bulk && state->previewTags.read;
    for (u32 t = 0; editable && t < Prog_AudioTagCount && count < CArrayCount(labels); ++t) {
        tags[count] = (u8)(t + 1);
        labels[count] = Prog_Tr(Prog_AudioTagLabels[t]), values[count++] = state->previewTags.values[t].length ? state->previewTags.values[t] : none;
    }
    String mixed = Tr("Mixed");
    if (bulk && count < CArrayCount(labels)) labels[count] = Tr("Audio files"), values[count++] = StrFormat(frame, "%" PRIu64, state->bulk.count);
    for (u32 t = 0; bulk && t < Prog_AudioTagCount && count < CArrayCount(labels); ++t) {
        if (StrIsEqual(Prog_AudioTagKeys[t], S("title")) || StrIsEqual(Prog_AudioTagKeys[t], S("track"))) continue;
        tags[count] = (u8)(Prog_TagFieldBulk + t);
        labels[count] = Prog_Tr(Prog_AudioTagLabels[t]);
        values[count++] = (state->bulk.mixed & (1u << t)) ? mixed : state->bulk.values[t].length ? state->bulk.values[t] : none;
    }
    // Under them, their shared cover; converting them is under the inspector's list, or in its footer.
    f32 coverSide = 3 * row, extra = bulk ? coverSide + top : 0;
    // In a pane too short for all of it, it stops short of the pane's bottom and scrolls.
    f32 whole = (f32)count * row + extra + top + bottom, height = MinF32(whole, MaxF32(row, paneHeight - under - margin));
    b32 scrolls = height < whole;
    UI_SetNextOpacity(opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ paneWidth - width - margin, under });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorDetails")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable | (scrolls ? UI_Flag_Scrollable : 0));
    UI_Parent(card) {
        {
            Prog__Spacer(UI_Flex(), UI_Pixels(top));
            for (u32 i = 0; i < count; ++i) {
                UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    UI_SetNextFont(m->detail);
                    Prog__Label(labels[i], UI_TextContent(), row, 0, theme->text, 0);
                    Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(row));
                    // A value too long for the card ends in an ellipsis, and the path is cut in its middle, keeping its last folders.
                    f32 room = width - left - right - m->gap - R_TextWidth(m->detail, labels[i]);
                    if (tags[i]) {
                        u32 tag = tags[i] >= Prog_TagFieldBulk ? tags[i] - (u32)Prog_TagFieldBulk : tags[i] - 1u;
                        u32 cut = tags[i] >= Prog_TagFieldBulk ? state->bulk.cut & ~state->bulk.mixed : state->previewTags.cut;
                        Prog__TagField(state, tags[i], values[i], values[i].value == none.value || values[i].value == mixed.value, (cut >> tag) & 1, room, row, 1, m);
                    } else {
                        // A click copies the whole value, the path's too, though it shows cut; it lights under the pointer to say so.
                        String shown = i == 0 ? Prog__EllipsizeMiddle(frame, m->detail, values[i], room) : Prog__Ellipsize(frame, m->detail, values[i], room);
                        UI_Key valueKey = UI_KeyFromStr(0, StrFormat(frame, "InspectorDetail/%u", i));
                        b32 copies = values[i].value != none.value, lit = copies && UI->hotKey == valueKey;
                        // As wide as its text, so that what lights under the pointer is the value, not the row.
                        f32 pad = floorf(4.0f * s + 0.5f);
                        Prog__Spacer(UI_Flex(), UI_Pixels(row));
                        UI_SetNextPrefWidth(UI_Pixels(R_TextWidth(m->detail, shown) + pad));
                        UI_SetNextPrefHeight(UI_Pixels(row));
                        UI_SetNextChildrenPadding((UI_Padding){ pad, 0, 0, 0 });
                        UI_SetNextFont(m->detail);
                        UI_SetNextTextAlignment((UI_Vec2){ 1, 0.5f });
                        UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
                        UI_SetNextColors((UI_Colors){ .background = lit ? theme->hover : (R_Color){0}, .text = lit ? theme->text : theme->textDim });
                        UI_SetNextText(shown);
                        UI_Interaction copy = UI_InteractionFromBlock(UI_AddBlockFromKey(valueKey, UI_Flag_DrawText | UI_Flag_DrawBackground | (copies ? UI_Flag_LeftMouseClickable : 0)));
                        if (copy.clicked && copies) {
                            // One too long for it is cut where a character starts, not inside one.
                            state->detailCopyLength = (u32)Prog_CutUtf8(values[i], sizeof(state->detailCopy)).length;
                            MemCopy(state->detailCopy, values[i].value, state->detailCopyLength);
                            Prog_QueueCommand(state, Prog_CommandKind_InspectorCopyDetail, 0, 0, copy.clickOrder);
                        }
                        if (lit) Prog__PopupTooltip(state, Tr("Click to copy."));
                    }
                }
            }
            // The files' cover, the first one's among them, which a picture dropped on gives to all that take one.
            if (bulk) {
                Prog__Spacer(UI_Flex(), UI_Pixels(top));
                UI_SetNextChildrenPadding((UI_Padding){ left, 0, right, 0 });
                UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(coverSide), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(line) {
                    Prog__InspectorCover(state, state->bulkCover, true, coverSide, m);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(coverSide));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                        UI_SetNextFont(m->detail);
                        Prog__Label(StrFormat(frame, TrF("Covers: %u of %u"), (u32)state->bulk.covered, (u32)state->bulk.count), UI_Flex(), row, 0, theme->text, 0);
                        UI_SetNextFont(m->detail);
                        Prog__Label(state->bulk.coverable ? Tr("Click or drop a picture for all") : Tr("Their format takes no cover"), UI_Flex(), row, 0, theme->textDim, 0);
                    }
                    // Their covers saved as pictures beside them, one for each that differs.
                    if (state->bulk.covered) {
                        line->props.childrenAlignment = (UI_Vec2){ 0, 0.5f };
                        UI_Interaction save = Prog__ActionButton(S("InspectorSaveCovers"), Tr("Save Covers"), true, m);
                        if (save.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorSaveCover, 1, 0, save.clickOrder);
                        if (save.hot) Prog__PopupTooltip(state, Tr("Save the covers as pictures beside the files, one for each cover that differs."));
                    }
                }
            }
        }
    }
    UI_SetNextOpacity(opacity);
    UI_SetNextFloatingOffset((UI_Vec2){ paneWidth - width - margin, under });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// An item's type and size, and a folder's counts once measured, the line under its name in the inspector.
function String Prog__FactsLine(Prog_State *state, const Prog_Entry *entry)
{
    Arena *frame = &state->frameArena;
    String type = Prog_Tr(entry->type);
    return entry->file.kind == P_FileKind_Directory
        ? (entry->measured ? StrFormat(frame, "%S, %S, %S, %S", type, StrFormat(frame, TrN(entry->folders, "%u folder", "%u folders"), (u32)entry->folders),
                                       StrFormat(frame, TrN(entry->files, "%u file", "%u files"), (u32)entry->files), Prog_FormatSize(frame, entry->bytes)) : type)
        : StrFormat(frame, "%S, %S", type, Prog_FormatSize(frame, entry->file.size));
}

// An item's name over its type and size, or a folder's counts, and when it was changed, a line each.
function void Prog__InspectorFacts(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog__Label(entry->file.name, UI_Flex(), m->row, 0, theme->textHeading, 0);
    Prog__Label(Prog__FactsLine(state, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
    Prog__Label(Prog_EntryModified(&state->frameArena, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
}

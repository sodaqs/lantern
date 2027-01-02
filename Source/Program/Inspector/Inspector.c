// The inspector: its toolbar, and the view of the kind of item it shows.

// The index of the panel whose inspector holds the point, or UINT32_MAX.
function u32 Prog_InspectorAt(const Prog_State *state, f32 x, f32 y)
{
    for (u32 i = 0; i < state->panelCount; ++i) {
        R_Rect pane = state->panels[i].inspectorRect;
        if (x >= pane.x0 && x < pane.x1 && y >= pane.y0 && y < pane.y1) return i;
    }
    return UINT32_MAX;
}

// What the inspector of the panel being drawn shows: the focused item, if any, and what kind of view it has.
typedef struct Prog__InspectorShown {
    const Prog_Entry *entry;
    const UI_Block *pane;
    b32 text, pdf, model, image, archive;
    b32 folder;       // a folder, or an archive that shows as one
    b32 measurable;   // a folder or a drive, which can show by what takes its space
} Prog__InspectorShown;

// How an image is scaled, after a line, then its grid and minimap.
function void Prog__InspectorImageTools(Prog_State *state, f32 tight, f32 bar, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    local_persist const String scaleKeys[Prog_ImageScale_Count] = { SInit("InspectorScaleFit"), SInit("InspectorScaleOriginal"), SInit("InspectorScaleCustom") };
    const String scaleLabels[Prog_ImageScale_Count] = { Icon_Minimize2, S("1:1"), Icon_Maximize2 };
    const R_Font *scaleFonts[Prog_ImageScale_Count] = { NULL, m->detail, NULL };
    local_persist const String scaleTips[Prog_ImageScale_Count] = {
        TrInit("Display image scaled to fit within the viewport."), TrInit("Display image at its original source size, no scaling."),
        TrInit("Display image with a custom scale adjustment."),
    };
    Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
    Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
    Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
    Prog__InspectorChoice(state, scaleKeys, scaleLabels, scaleFonts, scaleTips, Prog_ImageScale_Count, state->preview.imageScaleMode, Prog_CommandKind_InspectorSetImageScale,
                          Prog_CommandKind_InspectorToggleImageScale, m);
    Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
    UI_Interaction grid = Prog_IconButton(S("InspectorGrid"), Icon_Hash, state->inspector.imageHideGrid ? theme->iconDisabled : theme->icon, true, m);
    Prog_NoteTooltip(state, Prog_CommandKind_InspectorToggleImageGrid, (String){0});
    if (grid.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorToggleImageGrid, 0, 0, grid.clickOrder);
    Prog_ToolbarButton(state, S("InspectorMinimap"), state->inspector.imageHideMinimap ? Icon_LocateOff : Icon_Locate, Prog_CommandKind_InspectorToggleImageMinimap, true, m);
}

// The text view's switches, after a line.
function void Prog__InspectorTextTools(Prog_State *state, f32 tight, f32 bar, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 apart = floorf(6.4f * s + 0.5f);
    Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
    Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
    Prog_Spacer(UI_Pixels(m->gap - floorf(0.8f * s + 0.5f)), UI_Pixels(bar));
    b32 wraps = state->preview.document ? !state->inspector.documentUnwrapped : state->inspector.wrap;
    Prog_ToolbarButton(state, S("InspectorWrap"), wraps ? Icon_TextWrap : Icon_TextAlignStart, Prog_CommandKind_InspectorToggleWordWrap, true, m);
    Prog_Spacer(UI_Pixels(apart), UI_Pixels(bar));
    Prog_ToolbarButton(state, S("InspectorNumbers"), state->inspector.hideNumbers ? Icon_ListX : Icon_ListOrdered, Prog_CommandKind_InspectorToggleLineNumbers, true, m);
    Prog_Spacer(UI_Pixels(apart), UI_Pixels(bar));
    Prog_ToolbarButton(state, S("InspectorWhitespace"), state->inspector.whitespace ? Icon_Minus : Icon_Space, Prog_CommandKind_InspectorToggleWhitespace, true, m);
}

// The toolbar: what closes the inspector, the tools of the kind of item it shows, the item's name and the three-dot menu.
function void Prog__InspectorToolbar(Prog_State *state, const Prog__InspectorShown *shown, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = Prog_StripHeight(m);
    UI_Block *toolbar = Prog_Box(UI_Flex(), UI_Pixels(bar), UI_Layout_Horizontal, theme->background, 0);
    UI_Parent(toolbar) {
        // The groups sit a little closer to the lines between them than the list toolbar's buttons do.
        f32 tight = m->gap - floorf(1.6f * s + 0.5f);
        Prog_Spacer(UI_Pixels(floorf(3.2f * s + 0.5f)), UI_Pixels(bar));
        Prog_ToolbarButton(state, S("InspectorClose"), Icon_X, Prog_CommandKind_TogglePreview, true, m);
        // Where the inspector goes, its details, a folder's disk usage and the folder's bookmark and kept view are in its three-dot menu.
        // An audio file's waveform and a video's frame leave the zoom to the pictures, for their own tools.
        b32 media = shown->entry && (Prog_IsAudio(shown->entry->file.name) || Prog_IsVideo(shown->entry->file.name));
        if (shown->image && !media) Prog__InspectorImageTools(state, tight, bar, m);
        if (shown->entry && Prog_IsAudio(shown->entry->file.name) && Prog__HasFfmpeg(state)) Prog__InspectorTools(state, shown->entry, tight, false, 0, m);
        if (shown->text) Prog__InspectorTextTools(state, tight, bar, m);
        // The item's permissions, where the system has them, after a line.
        if (shown->entry && shown->entry->file.mode) {
            Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
            Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
            Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
            Prog__PermissionChips(state, shown->entry, bar, m);
        }
        // Where the controls end, which the name is cut to.
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(bar));
        UI_Block *rest = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorToolbarRest")), 0);
        // The item's name, cut to the room the controls leave beside the three-dot menu.
        String name = shown->entry ? shown->entry->file.name : Prog_PathName(state, state->tab.directory.path);
        f32 after = floorf(m->inset * 0.4f), button = m->gap + Prog_ToolbarButtonWidth(m);
        f32 fits = MaxF32(0, shown->pane->rect.x1 - rest->rect.x0 - button - after);
        Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, name, fits), UI_TextContent(), bar, 0, theme->text, 0);
        Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
        Prog_MenuButton(state, S("InspectorMenu"), Icon_EllipsisVertical, Prog_CommandKind_InspectorMenu, true, 0, m);
        Prog_Spacer(UI_Pixels(after), UI_Pixels(bar));
    }
}

// Converting an audio file, or a folder's or a selection's audio files, on a line under the toolbar, the same place for each, and the height
// of that line.
function f32 Prog__InspectorConvert(Prog_State *state, const Prog__InspectorShown *shown, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // A folder's audio files, or a selection's, whatever item is focused among them.
    b32 several = !shown->archive && state->inspector.bulk.count && state->currentPanel == state->activePanel;
    b32 convertLine = shown->entry && !Prog_Distant(state) && (several || (!shown->folder && Prog_IsAudio(shown->entry->file.name))) && Prog__HasFfmpeg(state);
    // It slides open as it comes, as a folder's audio files are counted, and shut as it goes, at an even speed over 120 ms, from wherever it was,
    // moving what is under it along rather than at once.
    Prog_Panel *owner = &state->panels[state->currentPanel];
    if (convertLine != owner->convertOpen) owner->convertOpen = (b8)convertLine, owner->convertFrom = owner->convertShown;
    UI_Key slideKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "InspectorConvertLine/%" PRIu64 "/%u", owner->id, (u32)convertLine));
    f32 slid = UI->animate ? MinF32(1, (f32)UI_TimeSince(slideKey) / 120000.0f) : 1;
    if (slid < 1) UI_KeepAnimating();
    f32 target = convertLine ? m->pill : 0, lineHeight = floorf(owner->convertFrom + (target - owner->convertFrom) * slid + 0.5f);
    owner->convertShown = lineHeight;
    if (lineHeight > 0) {
        UI_SetNextChildrenPadding((UI_Padding){ m->inset, 0, m->inset, 0 });
        UI_SetNextOpacity(lineHeight / m->pill);
        UI_Block *converting = Prog_Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, theme->background, UI_Flag_Clip);
        if (convertLine) UI_Parent(converting) Prog__ConvertLine(state, MaxF32(0, shown->pane->rect.x1 - shown->pane->rect.x0 - 2 * m->inset), m->pill, m);
    }
    return lineHeight;
}

// An audio file's facts, over its waveform. Its cover, or where one goes, comes first, which a picture dropped on replaces.
function void Prog__InspectorAudioFacts(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 coverable = state->preview.cover.u64[0] || (Prog_AudioHoldsCover(entry->file.name) && state->preview.tags.read && !Prog_Distant(state));
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(3 * m->row + m->inset));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, 0 });
    UI_Parent(UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFacts")), UI_Flag_Clip)) {
        if (coverable) Prog__InspectorCover(state, state->preview.cover, false, 3 * m->row, m);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(3 * m->row));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        // Its title, and who it is by and from, as its tags have them, the file's name being in the toolbar; one without them shows as any file does.
        UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
            String title = state->preview.tags.values[0], artist = state->preview.tags.values[1], album = state->preview.tags.values[2];
            String by = artist.length && album.length ? StrFormat(&state->frameArena, "%S · %S", artist, album) : artist.length ? artist : album;
            if (title.length || by.length) {
                Prog_Label(title.length ? title : entry->file.name, UI_Flex(), m->row, 0, theme->textHeading, 0);
                Prog_Label(by.length ? by : Prog__FactsLine(state, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
                Prog_Label(by.length ? Prog__FactsLine(state, entry) : Prog_EntryModified(&state->frameArena, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
            } else {
                Prog__InspectorFacts(state, entry, m);
            }
        }
    }
}

// How far a file inside an archive or on a server is on its way, `room` wide. It is taken out or brought down before it shows, which a large one
// takes a while for.
function void Prog__InspectorTaking(Prog_State *state, f32 room, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    P_Progress *taking = state->preview.job ? ((const Prog_PreviewInput *)state->preview.job->input)->progress : NULL;
    u64 total = taking ? atomic_load(&taking->totalBytes) : 0, done = total ? Min(atomic_load(&taking->doneBytes), total) : 0;
    if (total && UI->nowMicroseconds - Min(state->preview.submitted, UI->nowMicroseconds) >= 400000) {
        f32 part = (f32)((f64)done / (f64)total), barWidth = floorf(MinF32(room, m->line * 16)), barHeight = MaxF32(3, floorf(4 * m->scale));
        Prog_Spacer(UI_Flex(), UI_Pixels(m->inset));
        const char *doing = P_IsServerPath(state->preview.path) ? TrF("Downloading it to preview, %u%%") : TrF("Extracting it from the archive to preview, %u%%");
        Prog_Label(StrFormat(&state->frameArena, doing, (u32)(part * 100)), UI_Flex(), m->row, 0, theme->text, 0);
        UI_SetNextPrefWidth(UI_Pixels(barWidth));
        UI_SetNextPrefHeight(UI_Pixels(barHeight));
        UI_SetNextCornerRadius(barHeight * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->track });
        UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Parent(track) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
            UI_SetNextPrefWidth(UI_Pixels(floorf(barWidth * part)));
            UI_SetNextPrefHeight(UI_Pixels(barHeight));
            UI_SetNextCornerRadius(barHeight * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = theme->accent });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        Prog_Label(StrFormat(&state->frameArena, TrF("%S of %S"), Prog_FormatSize(&state->frameArena, done), Prog_FormatSize(&state->frameArena, total)), UI_Flex(), m->row, 0,
                   theme->textDim, 0);
    }
    if (taking) UI_WakeAt(UI->nowMicroseconds + Prog_ProgressMicroseconds);
}

// An item without a view of its own: its picture or its model, and its facts.
function void Prog__InspectorPlain(Prog_State *state, const Prog__InspectorShown *shown, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
    UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorBody")), UI_Flag_Clip);
    UI_Parent(body) {
        f32 room = (shown->pane->rect.x1 - shown->pane->rect.x0) - 2 * m->inset;
        if (!shown->entry) {
            Prog_Label(Tr("Nothing to preview"), UI_Flex(), m->row, 0, theme->textDim, 0.5f);
        } else {
            // A picture as wide as the pane, but no taller than half of it.
            f32 side = floorf(MinF32(room, MaxF32(0, (body->rect.y1 - body->rect.y0) * 0.5f)));
            // A model takes all the height its details leave, to be turned in.
            f32 belowModel = 3 * m->row + 2 * m->inset;
            if (shown->model && body->rect.y1 - body->rect.y0 > belowModel) {
                Prog__InspectorModel(state, floorf(body->rect.y1 - body->rect.y0 - belowModel), m);
                Prog_Spacer(UI_Flex(), UI_Pixels(m->inset));
            } else if (state->preview.picture && side > 0) {
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(side));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextImage(state->preview.texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ side, side }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
                Prog_Spacer(UI_Flex(), UI_Pixels(m->inset));
            }
            Prog__InspectorFacts(state, shown->entry, m);
            // One on a server that is too large to bring down unasked waits for its button.
            if (state->preview.offered && !state->preview.job) {
                Prog_Spacer(UI_Flex(), UI_Pixels(m->inset));
                UI_Interaction download = Prog_ActionButton(S("InspectorDownload"), Tr("Download and Show"), true, m);
                if (download.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorDownload, 0, 0, download.clickOrder);
            }
            Prog__InspectorTaking(state, room, m);
        }
    }
}

// The view of the kind of item it is.
function void Prog__InspectorView(Prog_State *state, const Prog__InspectorShown *shown, const Prog_Metrics *m)
{
    if (shown->entry && state->torrent.info.fileCount && state->torrent.skip) {
        Prog_InspectorTorrent(state, shown->entry, m);
    } else if (shown->text && state->preview.hex) {
        Prog__InspectorHex(state, m);
    } else if (shown->text) {
        Prog__InspectorText(state, m);
    } else if (shown->pdf) {
        Prog__InspectorPdf(state, m);
    } else if (shown->image && Prog_IsAudio(shown->entry->file.name)) {
        // An audio file's facts over its waveform, which takes the rest.
        Prog__InspectorAudioFacts(state, shown->entry, m);
        Prog__InspectorImage(state, m);
    } else if (shown->image) {
        Prog__InspectorImage(state, m);
    } else if (shown->measurable && state->usage.shown) {
        Prog__InspectorUsage(state, m);
    } else if (shown->folder) {
        if (shown->archive) {
            String summary = state->preview.archiveCounted ? Prog_ArchiveSummary(&state->frameArena, state->preview.archiveTotals, shown->entry->file.size) : Tr("Counting...");
            Prog_Label(summary, UI_Flex(), m->row, m->inset, Prog_CurrentTheme()->textDim, 0);
        }
        Prog__InspectorList(state, m);
    } else {
        Prog__InspectorPlain(state, shown, m);
    }
}

// An image's scale in the footer, filled up to its own size; a waveform, which fills the view, has none.
function void Prog__InspectorScale(Prog_State *state, f32 radius, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 scale = state->preview.imageScaleMode == Prog_ImageScale_Fit ? Prog__FittedScale(state, state->preview.imageFit)
              : state->preview.imageScaleMode == Prog_ImageScale_Original ? 1 : state->preview.imageScale;
    UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_Block *zoom = Prog_Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
    zoom->props.colors.border = theme->tabBorder;
    zoom->props.childrenAlignment = (UI_Vec2){ 0, 0 };
    UI_Parent(zoom) {
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *slot = Prog_Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(slot) Prog_FillBar(StrFormat(&state->frameArena, "%u%%", (u32)(scale * 100.0f + 0.5f)), MinF32(scale, 1), m);
    }
}

// A text's encoding, its line count and its size in points in the footer.
function void Prog__InspectorTextFacts(Prog_State *state, f32 radius, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_Block *facts = Prog_Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
    facts->props.colors.border = theme->tabBorder;
    facts->props.childrenAlignment = (UI_Vec2){ 0, 0 };
    UI_Parent(facts) {
        f32 before = floorf(7.2f * s + 0.5f);
        Prog_LabelPadded(state->preview.hex ? NoTr("Hex") : state->preview.archive ? Tr("Archive") : S("UTF-8"), UI_TextContent(), m->pill, before, floorf(13.6f * s + 0.5f), theme->text, 0);
        Prog_IconBlock(Icon_TextAlignStart, 0, m->pill, theme->icon, 0.5f, m);
        // The lines the filter keeps out of all of them, of a big file's window those it holds until those of the whole file are
        // found, with a plus where there were more than it holds; the whole file's once counted; for hex, the file's size.
        u64 every = state->preview.windowed && state->preview.textIndex.done ? state->preview.textIndex.lines
                  : state->preview.textFound ? state->preview.firstLine + state->preview.textSaved.count : state->preview.lineCount;
        u64 among = state->preview.textFound ? every : state->preview.lineCount;
        // Finding counts its matches and which of them is selected.
        u32 match = 0;
        while (state->preview.finding && match < state->preview.findCount && state->preview.findMatches[match] < state->preview.anchor) ++match;
        b32 onMatch = state->preview.finding && match < state->preview.findCount && state->preview.findMatches && state->preview.findMatches[match] == state->preview.anchor;
        String lines = state->preview.hex ? Prog_FormatSize(&state->frameArena, state->preview.hexSize)
                     : state->preview.finding && state->preview.filter.length ? StrFormat(&state->frameArena, "%u/%u", onMatch ? match + 1 : 0, state->preview.findCount)
                     : state->preview.filter.length ? StrFormat(&state->frameArena, "%u%s/%llu", state->preview.keptCount, state->preview.textFound && state->preview.textFind.cut ? "+" : "",
                                                                (unsigned long long)among)
                     : StrFormat(&state->frameArena, "%llu", (unsigned long long)every);
        Prog_LabelPadded(lines, UI_TextContent(), m->pill, floorf(10.4f * s + 0.5f), floorf(12.0f * s + 0.5f), theme->text, 0);
        // The text's size, filled from the least to the most it can be.
        u32 points = state->inspector.fontSize ? state->inspector.fontSize : Prog_InspectorFontSize;
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *slot = Prog_Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(slot) Prog_FillBar(StrFormat(&state->frameArena, "%u", points), (f32)(points - Prog_InspectorFontMin) / (f32)(Prog_InspectorFontMax - Prog_InspectorFontMin), m);
    }
}

// The footer: the text's filter, then its encoding, its line count and its size in points; a folder's list has its own status bar.
function void Prog__InspectorFooter(Prog_State *state, const Prog__InspectorShown *shown, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 radius = floorf(10.4f * s + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ -radius, 0, -radius, 0 });
    UI_Block *footer = Prog_Box(UI_Flex(), UI_Pixels(m->pill), UI_Layout_Horizontal, theme->background, 0);
    UI_Parent(footer) {
        // In the hex view the box finds bytes, written as hex, or text.
        if (shown->text) {
            u32 lines = state->preview.windowed && state->preview.textIndex.done ? (u32)Min(state->preview.textIndex.lines, (u64)UINT32_MAX) : state->preview.lineCount;
            Prog__InspectorFilterBox(state, state->preview.hex ? Tr("Find bytes or text...") : StrFormat(&state->frameArena, TrF("Filter %u lines..."), lines), m);
        }
        // What is done with a video or a torrent, where a text's filter goes; a video's frame has its scale after them.
        b32 video = shown->entry && Prog_IsVideo(shown->entry->file.name);
        b32 tools = shown->entry && (video || Prog_IsTorrent(shown->entry->file.name));
        if (tools) {
            f32 scaleRoom = shown->image && video ? floorf(m->line * 2.4f) + 2 * radius + m->gap + floorf(9.6f * s + 0.5f) : 0;
            Prog_Spacer(UI_Pixels(radius + m->inset), UI_Pixels(m->pill));
            Prog__InspectorTools(state, shown->entry, 0, true, MaxF32(0, shown->pane->rect.x1 - shown->pane->rect.x0 - 2 * m->inset - scaleRoom), m);
            Prog_Spacer(UI_Flex(), UI_Pixels(m->pill));
        // An image's type, size and date there, the name being in the toolbar, cut short of the scale beside it.
        } else if (shown->image && !Prog_IsAudio(shown->entry->file.name)) {
            String facts = StrFormat(&state->frameArena, "%S, %S", Prog__FactsLine(state, shown->entry), Prog_EntryModified(&state->frameArena, shown->entry));
            if (state->preview.imageWidth > 0 && !Prog_PreviewComing(state) && !state->preview.pdf.pageCount) {
                facts = StrFormat(&state->frameArena, "%d \u00D7 %d, %S", state->preview.imageWidth, state->preview.imageHeight, facts);
            }
            f32 fits = MaxF32(0, shown->pane->rect.x1 - shown->pane->rect.x0 - radius - m->inset - floorf(m->line * 2.4f) - 2 * radius - m->gap - floorf(9.6f * s + 0.5f));
            Prog_LabelPadded(Prog_Ellipsize(&state->frameArena, m->font, facts, fits), UI_Flex(), m->pill, radius + m->inset, 0, theme->textDim, 0);
        } else {
            Prog_Spacer(UI_Flex(), UI_Pixels(m->pill));
        }
        if (shown->pdf) {
            String pages = StrFormat(&state->frameArena, TrN(state->preview.pdf.pageCount, "%u page", "%u pages"), state->preview.pdf.pageCount);
            Prog_LabelPadded(pages, UI_TextContent(), m->pill, 0, radius, theme->textDim, 0);
        }
        if (shown->image && !Prog_IsAudio(shown->entry->file.name)) Prog__InspectorScale(state, radius, m);
        if (shown->text) Prog__InspectorTextFacts(state, radius, m);
    }
}

// The inspector beside the list or below it, `size` wide or tall with its divider:
// a toolbar with its layouts, the text view's switches and the item's name, the focused item's text, picture or folder,
// and a footer with the filter and what the item holds.
function void Prog_Inspector(Prog_State *state, f32 size, b32 below, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Prog_Box(below ? UI_Flex() : UI_Pixels(m->separator), below ? UI_Pixels(m->separator) : UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
    Prog__InspectorShown made = {0}, *shown = &made;
    f32 inner = size - m->separator;
    shown->entry = !state->panel.loading && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count ? &state->tab.directory.entries[state->tab.focusedRow] : NULL;
    shown->text = shown->entry && !state->preview.picture && ((state->preview.text.length && state->preview.lines) || state->preview.hex);
    shown->pdf = shown->entry && state->preview.pdf.pageCount && state->preview.image;
    shown->model = shown->entry && state->preview.model.mesh.u64[0];
    shown->image = shown->entry && state->preview.image && !shown->pdf;
    shown->archive = shown->entry && Prog_PreviewsArchive(state, shown->entry);
    shown->folder = shown->entry && (shown->entry->file.kind == P_FileKind_Directory || shown->archive);
    // A folder or a drive can show by what takes its space.
    shown->measurable = shown->entry && !shown->archive && (shown->entry->file.kind == P_FileKind_Directory || shown->entry->file.kind == P_FileKind_Drive);
    UI_SetNextPrefWidth(below ? UI_Flex() : UI_Pixels(inner));
    UI_SetNextPrefHeight(below ? UI_Pixels(inner) : UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *pane = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Inspector")), UI_Flag_DrawBackground | UI_Flag_Clip);
    state->panels[state->currentPanel].inspectorRect = pane->rect;
    shown->pane = pane;
    UI_Parent(pane) {
        Prog__InspectorToolbar(state, shown, m);
        f32 lineHeight = Prog__InspectorConvert(state, shown, m);
        Prog__InspectorView(state, shown, m);
        if (!shown->folder) Prog__InspectorFooter(state, shown, m);
        // Under the line that converts, where there is one, which it leaves in sight.
        if (shown->entry) Prog__InspectorDetails(state, shown->entry, shown->pane->rect.x1 - shown->pane->rect.x0, shown->pane->rect.y1 - shown->pane->rect.y0, Prog_StripHeight(m) + lineHeight, m);
    }
}

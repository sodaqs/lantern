// The inspector: its toolbar, and the view of the kind of item it shows.

// The index of the panel whose inspector holds the point, or UINT32_MAX.
function u32 Prog__InspectorAt(const Prog_State *state, f32 x, f32 y)
{
    for (u32 i = 0; i < state->panelCount; ++i) {
        R_Rect pane = state->panels[i].inspectorRect;
        if (x >= pane.x0 && x < pane.x1 && y >= pane.y0 && y < pane.y1) return i;
    }
    return UINT32_MAX;
}

// The inspector beside the list or below it, `size` wide or tall with its divider:
// a toolbar with its layouts, the text view's switches and the item's name, the focused item's text, picture or folder,
// and a footer with the filter and what the item holds.
function void Prog__Inspector(Prog_State *state, f32 size, b32 below, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = Prog__StripHeight(m);
    Prog__Box(below ? UI_Flex() : UI_Pixels(m->separator), below ? UI_Pixels(m->separator) : UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
    f32 inner = size - m->separator;
    const Prog_Entry *entry = !state->loading && state->hasFocus && state->focusedRow < state->directory.count ? &state->directory.entries[state->focusedRow] : NULL;
    b32 text = entry && !state->previewPicture && ((state->previewText.length && state->previewLines) || state->previewHex);
    b32 pdf = entry && state->pdf.pageCount && state->previewImage;
    b32 model = entry && state->model.mesh.u64[0];
    b32 image = entry && state->previewImage && !pdf;
    b32 archive = entry && Prog_PreviewsArchive(state, entry);
    b32 folder = entry && (entry->file.kind == P_FileKind_Directory || archive);
    // A folder or a drive can show by what takes its space.
    b32 measurable = entry && !archive && (entry->file.kind == P_FileKind_Directory || entry->file.kind == P_FileKind_Drive);
    UI_SetNextPrefWidth(below ? UI_Flex() : UI_Pixels(inner));
    UI_SetNextPrefHeight(below ? UI_Pixels(inner) : UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *pane = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Inspector")), UI_Flag_DrawBackground | UI_Flag_Clip);
    state->panels[state->currentPanel].inspectorRect = pane->rect;
    UI_Parent(pane) {
        UI_Block *toolbar = Prog__Box(UI_Flex(), UI_Pixels(bar), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(toolbar) {
            // The groups sit a little closer to the lines between them than the list toolbar's buttons do.
            f32 tight = m->gap - floorf(1.6f * s + 0.5f);
            Prog__Spacer(UI_Pixels(floorf(3.2f * s + 0.5f)), UI_Pixels(bar));
            Prog__ToolbarButton(state, S("InspectorClose"), Icon_X, Prog_CommandKind_TogglePreview, true, m);
            // Where the inspector goes, its details, a folder's disk usage and the folder's bookmark and kept view are in its three-dot menu.
            // An audio file's waveform and a video's frame leave the zoom to the pictures, for their own tools.
            b32 media = entry && (Prog_IsAudio(entry->file.name) || Prog_IsVideo(entry->file.name));
            if (image && !media) {
                // An image's scales the same way, then its grid and minimap.
                local_persist const String scaleKeys[Prog_ImageScale_Count] = { SInit("InspectorScaleFit"), SInit("InspectorScaleOriginal"), SInit("InspectorScaleCustom") };
                const String scaleLabels[Prog_ImageScale_Count] = { Icon_Minimize2, S("1:1"), Icon_Maximize2 };
                const R_Font *scaleFonts[Prog_ImageScale_Count] = { NULL, m->detail, NULL };
                local_persist const String scaleTips[Prog_ImageScale_Count] = {
                    TrInit("Display image scaled to fit within the viewport."), TrInit("Display image at its original source size, no scaling."),
                    TrInit("Display image with a custom scale adjustment."),
                };
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__ChoiceGroup(state, scaleKeys, scaleLabels, scaleFonts, scaleTips, Prog_ImageScale_Count, state->imageScaleMode, Prog_CommandKind_InspectorSetImageScale,
                                  Prog_CommandKind_InspectorToggleImageScale, m);
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
                UI_Interaction grid = Prog__TextButton(S("InspectorGrid"), Icon_Hash, m->icons, UI_Pixels(Prog__ToolbarButtonWidth(m)), Prog__ToolbarButtonHeight(m), 0,
                                                       state->imageHideGrid ? theme->iconDisabled : theme->icon, theme->text, theme->iconDisabled, true, m);
                Prog__NoteTooltip(state, Prog_CommandKind_InspectorToggleImageGrid, (String){0});
                if (grid.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorToggleImageGrid, 0, 0, grid.clickOrder);
                Prog__ToolbarButton(state, S("InspectorMinimap"), state->imageHideMinimap ? Icon_LocateOff : Icon_Locate, Prog_CommandKind_InspectorToggleImageMinimap, true, m);
            }
            if (entry && Prog_IsAudio(entry->file.name) && Prog__HasFfmpeg(state)) Prog__InspectorTools(state, entry, tight, false, 0, m);
            if (text) {
                f32 apart = floorf(6.4f * s + 0.5f);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(m->gap - floorf(0.8f * s + 0.5f)), UI_Pixels(bar));
                b32 wraps = state->previewDocument ? !state->documentUnwrapped : state->inspectorWrap;
                Prog__ToolbarButton(state, S("InspectorWrap"), wraps ? Icon_TextWrap : Icon_TextAlignStart, Prog_CommandKind_InspectorToggleWordWrap, true, m);
                Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
                Prog__ToolbarButton(state, S("InspectorNumbers"), state->inspectorHideNumbers ? Icon_ListX : Icon_ListOrdered, Prog_CommandKind_InspectorToggleLineNumbers, true, m);
                Prog__Spacer(UI_Pixels(apart), UI_Pixels(bar));
                Prog__ToolbarButton(state, S("InspectorWhitespace"), state->inspectorWhitespace ? Icon_Minus : Icon_Space, Prog_CommandKind_InspectorToggleWhitespace, true, m);
            }
            // The item's permissions, where the system has them, after a line.
            if (entry && entry->file.mode) {
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
                Prog__Spacer(UI_Pixels(tight), UI_Pixels(bar));
                Prog__PermissionChips(state, entry, bar, m);
            }
            // Where the controls end, which the name is cut to.
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(bar));
            UI_Block *rest = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorToolbarRest")), 0);
            // The item's name, cut to the room the controls leave beside the three-dot menu.
            String name = entry ? entry->file.name : Prog_PathName(state, state->directory.path);
            f32 after = floorf(m->inset * 0.4f), button = m->gap + Prog__ToolbarButtonWidth(m);
            f32 fits = MaxF32(0, pane->rect.x1 - rest->rect.x0 - button - after);
            Prog__Label(Prog__Ellipsize(&state->frameArena, m->font, name, fits), UI_TextContent(), bar, 0, theme->text, 0);
            Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
            Prog__MenuButton(state, S("InspectorMenu"), Icon_EllipsisVertical, Prog_CommandKind_InspectorMenu, true, 0, m);
            Prog__Spacer(UI_Pixels(after), UI_Pixels(bar));
        }
        // Converting an audio file, or a folder's or a selection's audio files, on a line under the toolbar, the same place for each.
        // A folder's audio files, or a selection's, whatever item is focused among them.
        b32 several = !archive && state->bulk.count && state->currentPanel == state->activePanel;
        b32 convertLine = entry && !Prog_Distant(state) && (several || (!folder && Prog_IsAudio(entry->file.name))) && Prog__HasFfmpeg(state);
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
            UI_Block *converting = Prog__Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, theme->background, UI_Flag_Clip);
            if (convertLine) UI_Parent(converting) Prog__ConvertLine(state, MaxF32(0, pane->rect.x1 - pane->rect.x0 - 2 * m->inset), m->pill, m);
        }
        if (entry && state->torrent.fileCount && state->torrentSkip) {
            Prog__InspectorTorrent(state, entry, m);
        } else if (text && state->previewHex) {
            Prog__InspectorHex(state, m);
        } else if (text) {
            Prog__InspectorText(state, m);
        } else if (pdf) {
            Prog__InspectorPdf(state, m);
        } else if (image && Prog_IsAudio(entry->file.name)) {
            // An audio file's facts over its waveform, which takes the rest.
            // Its cover, or where one goes, comes first, which a picture dropped on replaces.
            b32 coverable = state->previewCover.u64[0] || (Prog_AudioHoldsCover(entry->file.name) && state->previewTags.read && !Prog_Distant(state));
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(3 * m->row + m->inset));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, 0 });
            UI_Parent(UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFacts")), UI_Flag_Clip)) {
                if (coverable) Prog__InspectorCover(state, state->previewCover, false, 3 * m->row, m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(3 * m->row));
                UI_SetNextChildrenLayout(UI_Layout_Vertical);
                // Its title, and who it is by and from, as its tags have them, the file's name being in the toolbar; one without them shows as any file does.
                UI_Parent(UI_AddBlock(UI_Flag_Clip)) {
                    String title = state->previewTags.values[0], artist = state->previewTags.values[1], album = state->previewTags.values[2];
                    String by = artist.length && album.length ? StrFormat(&state->frameArena, "%S · %S", artist, album) : artist.length ? artist : album;
                    if (title.length || by.length) {
                        Prog__Label(title.length ? title : entry->file.name, UI_Flex(), m->row, 0, theme->textHeading, 0);
                        Prog__Label(by.length ? by : Prog__FactsLine(state, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
                        Prog__Label(by.length ? Prog__FactsLine(state, entry) : Prog_EntryModified(&state->frameArena, entry), UI_Flex(), m->row, 0, theme->textDim, 0);
                    } else {
                        Prog__InspectorFacts(state, entry, m);
                    }
                }
            }
            Prog__InspectorImage(state, m);
        } else if (image) {
            Prog__InspectorImage(state, m);
        } else if (measurable && state->inspectorUsage) {
            Prog__InspectorUsage(state, m);
        } else if (folder) {
            if (archive) {
                String summary = state->previewArchiveCounted ? Prog_ArchiveSummary(&state->frameArena, state->previewArchiveTotals, entry->file.size) : Tr("Counting...");
                Prog__Label(summary, UI_Flex(), m->row, m->inset, theme->textDim, 0);
            }
            Prog__InspectorList(state, m);
        } else {
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
            UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorBody")), UI_Flag_Clip);
            UI_Parent(body) {
                f32 room = (pane->rect.x1 - pane->rect.x0) - 2 * m->inset;
                if (!entry) {
                    Prog__Label(Tr("Nothing to preview"), UI_Flex(), m->row, 0, theme->textDim, 0.5f);
                } else {
                    // A picture as wide as the pane, but no taller than half of it.
                    f32 side = floorf(MinF32(room, MaxF32(0, (body->rect.y1 - body->rect.y0) * 0.5f)));
                    // A model takes all the height its details leave, to be turned in.
                    f32 belowModel = 3 * m->row + 2 * m->inset;
                    if (model && body->rect.y1 - body->rect.y0 > belowModel) {
                        Prog__InspectorModel(state, floorf(body->rect.y1 - body->rect.y0 - belowModel), m);
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                    } else if (state->previewPicture && side > 0) {
                        UI_SetNextPrefWidth(UI_Flex());
                        UI_SetNextPrefHeight(UI_Pixels(side));
                        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                        UI_SetNextImage(state->previewTexture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ side, side }, (R_Color){ 1, 1, 1, 1 });
                        UI_AddBlock(UI_Flag_DrawImage);
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                    }
                    Prog__InspectorFacts(state, entry, m);
                    // One on a server that is too large to bring down unasked waits for its button.
                    if (state->previewOffered && !state->previewJob) {
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                        UI_Interaction download = Prog__ActionButton(S("InspectorDownload"), Tr("Download and Show"), true, m);
                        if (download.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorDownload, 0, 0, download.clickOrder);
                    }
                    // A file inside an archive is taken out before it shows, which a large one takes a while for.
                    P_Progress *taking = state->previewJob ? ((Prog_JobInput *)state->previewJob->input)->progress : NULL;
                    u64 total = taking ? atomic_load(&taking->totalBytes) : 0, done = total ? Min(atomic_load(&taking->doneBytes), total) : 0;
                    if (total && UI->nowMicroseconds - Min(state->previewSubmitted, UI->nowMicroseconds) >= 400000) {
                        f32 part = (f32)((f64)done / (f64)total), barWidth = floorf(MinF32(room, m->line * 16)), barHeight = MaxF32(3, floorf(4 * m->scale));
                        Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
                        const char *doing = P_IsServerPath(state->previewPath) ? TrF("Downloading it to preview, %u%%") : TrF("Extracting it from the archive to preview, %u%%");
                        Prog__Label(StrFormat(&state->frameArena, doing, (u32)(part * 100)), UI_Flex(), m->row, 0, theme->text, 0);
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
                        Prog__Label(StrFormat(&state->frameArena, TrF("%S of %S"), Prog_FormatSize(&state->frameArena, done), Prog_FormatSize(&state->frameArena, total)), UI_Flex(), m->row, 0,
                                    theme->textDim, 0);
                    }
                    if (taking) UI_WakeAt(UI->nowMicroseconds + Prog_ProgressMicroseconds);
                }
            }
        }
        // The footer: the text's filter, then its encoding, its line count and its size in points; a folder's list has its own status bar.
        f32 radius = floorf(10.4f * s + 0.5f);
        UI_Block *footer = NULL;
        if (!folder) {
            UI_SetNextChildrenPadding((UI_Padding){ -radius, 0, -radius, 0 });
            footer = Prog__Box(UI_Flex(), UI_Pixels(m->pill), UI_Layout_Horizontal, theme->background, 0);
        }
        if (footer) UI_Parent(footer) {
            // In the hex view the box finds bytes, written as hex, or text.
            if (text) Prog__InspectorFilterBox(state, state->previewHex ? Tr("Find bytes or text...") : StrFormat(&state->frameArena, TrF("Filter %u lines..."), state->previewWindowed && state->textIndex.done ? (u32)Min(state->textIndex.lines, (u64)UINT32_MAX) : state->previewLineCount), m);
            // What is done with a video or a torrent, where a text's filter goes; a video's frame has its scale after them.
            b32 video = entry && Prog_IsVideo(entry->file.name);
            b32 tools = entry && (video || Prog_IsTorrent(entry->file.name));
            if (tools) {
                f32 scaleRoom = image && video ? floorf(m->line * 2.4f) + 2 * radius + m->gap + floorf(9.6f * s + 0.5f) : 0;
                Prog__Spacer(UI_Pixels(radius + m->inset), UI_Pixels(m->pill));
                Prog__InspectorTools(state, entry, 0, true, MaxF32(0, pane->rect.x1 - pane->rect.x0 - 2 * m->inset - scaleRoom), m);
                Prog__Spacer(UI_Flex(), UI_Pixels(m->pill));
            // An image's type, size and date there, the name being in the toolbar, cut short of the scale beside it.
            } else if (image && !Prog_IsAudio(entry->file.name)) {
                String facts = StrFormat(&state->frameArena, "%S, %S", Prog__FactsLine(state, entry), Prog_EntryModified(&state->frameArena, entry));
                if (state->previewImageWidth > 0 && !Prog_PreviewComing(state) && !state->pdf.pageCount) facts = StrFormat(&state->frameArena, "%d \u00D7 %d, %S", state->previewImageWidth, state->previewImageHeight, facts);
                f32 fits = MaxF32(0, pane->rect.x1 - pane->rect.x0 - radius - m->inset - floorf(m->line * 2.4f) - 2 * radius - m->gap - floorf(9.6f * s + 0.5f));
                Prog__LabelPadded(Prog__Ellipsize(&state->frameArena, m->font, facts, fits), UI_Flex(), m->pill, radius + m->inset, 0, theme->textDim, 0);
            } else {
                Prog__Spacer(UI_Flex(), UI_Pixels(m->pill));
            }
            if (pdf) {
                String pages = StrFormat(&state->frameArena, TrN(state->pdf.pageCount, "%u page", "%u pages"), state->pdf.pageCount);
                Prog__LabelPadded(pages, UI_TextContent(), m->pill, 0, radius, theme->textDim, 0);
            }
            if (image && !Prog_IsAudio(entry->file.name)) {
                // An image's scale, filled up to its own size; a waveform, which fills the view, has none.
                f32 scale = state->imageScaleMode == Prog_ImageScale_Fit ? Prog__FittedScale(state, state->imageFit) : state->imageScaleMode == Prog_ImageScale_Original ? 1 : state->imageScale;
                UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(m->stroke);
                UI_Block *zoom = Prog__Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
                zoom->props.colors.border = theme->tabBorder;
                zoom->props.childrenAlignment = (UI_Vec2){ 0, 0 };
                UI_Parent(zoom) {
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *slot = Prog__Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(slot) Prog__FillBar(StrFormat(&state->frameArena, "%u%%", (u32)(scale * 100.0f + 0.5f)), MinF32(scale, 1), m);
                }
            }
            if (text) {
                UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, radius + floorf(4.8f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(radius);
                UI_SetNextBorderThickness(m->stroke);
                UI_Block *facts = Prog__Box(UI_Fill(), UI_Pixels(m->pill + radius), UI_Layout_Horizontal, theme->panel, UI_Flag_DrawBorder);
                facts->props.colors.border = theme->tabBorder;
                facts->props.childrenAlignment = (UI_Vec2){ 0, 0 };
                UI_Parent(facts) {
                    f32 before = floorf(7.2f * s + 0.5f);
                    Prog__LabelPadded(state->previewHex ? NoTr("Hex") : state->previewArchive ? Tr("Archive") : S("UTF-8"), UI_TextContent(), m->pill, before, floorf(13.6f * s + 0.5f), theme->text, 0);
                    Prog__Icon(Icon_TextAlignStart, 0, m->pill, theme->icon, 0.5f, m);
                    // The lines the filter keeps out of all of them, of a big file's window those it holds until those of the whole file are
                    // found, with a plus where there were more than it holds; the whole file's once counted; for hex, the file's size.
                    u64 every = state->previewWindowed && state->textIndex.done ? state->textIndex.lines : state->textFound ? state->previewFirstLine + state->textSaved.count : state->previewLineCount;
                    u64 among = state->textFound ? every : state->previewLineCount;
                    // Finding counts its matches and which of them is selected.
                    u32 match = 0;
                    while (state->inspectorFind && match < state->findCount && state->findMatches[match] < state->previewAnchor) ++match;
                    b32 onMatch = state->inspectorFind && match < state->findCount && state->findMatches && state->findMatches[match] == state->previewAnchor;
                    String lines = state->previewHex ? Prog_FormatSize(&state->frameArena, state->hexSize)
                                 : state->inspectorFind && state->inspectorFilter.length ? StrFormat(&state->frameArena, "%u/%u", onMatch ? match + 1 : 0, state->findCount)
                                 : state->inspectorFilter.length ? StrFormat(&state->frameArena, "%u%s/%llu", state->previewKeptCount, state->textFound && state->textFind.cut ? "+" : "", (unsigned long long)among)
                                 : StrFormat(&state->frameArena, "%llu", (unsigned long long)every);
                    Prog__LabelPadded(lines, UI_TextContent(), m->pill, floorf(10.4f * s + 0.5f), floorf(12.0f * s + 0.5f), theme->text, 0);
                    // The text's size, filled from the least to the most it can be.
                    u32 points = state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize;
                    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                    UI_Block *slot = Prog__Box(UI_Pixels(floorf(m->line * 2.4f)), UI_Pixels(m->pill), UI_Layout_Horizontal, (R_Color){0}, 0);
                    UI_Parent(slot) Prog__FillBar(StrFormat(&state->frameArena, "%u", points), (f32)(points - Prog_InspectorFontMin) / (f32)(Prog_InspectorFontMax - Prog_InspectorFontMin), m);
                }
            }
        }
        // Under the line that converts, where there is one, which it leaves in sight.
        if (entry) Prog__InspectorDetails(state, entry, pane->rect.x1 - pane->rect.x0, pane->rect.y1 - pane->rect.y0, bar + lineHeight, m);
    }
}

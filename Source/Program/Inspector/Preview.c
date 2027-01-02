// What the inspector shows of an item: asked for, taken and let go of.

function void Prog__InspectRun(P_Job *job)
{
    const String *path = job->input;
    Prog_Inspected *result = job->result = ArenaPushStruct(&job->arena, Prog_Inspected);
    result->created = P_FileCreatedTime(*path);
    Prog_TreeTotals tree = {0};
    b32 finished = Prog_MeasureTrees(path, 1, &tree, &job->cancelToken);
    result->totals = Prog_TreeTotalsTaken(&tree, finished);
}

function b32 Prog__InspectDone(Prog_State *state, P_Job *job)
{
    const String *path = job->input;
    if (state->inspector.tipJob == job) state->inspector.tipJob = NULL;
    if (!job->result || !StrIsEqual(*path, state->inspector.tipPath) || P_IsCancelled(&job->cancelToken)) return false;
    state->inspector.tip = *(Prog_Inspected *)job->result;
    state->inspector.tipKnown = true;
    return true;
}

global const Prog_JobType Prog_InspectJob = { .name = "Inspect", .queue = Prog_Queue_Quick, .run = Prog__InspectRun, .done = Prog__InspectDone };

// Starts finding out what a sidebar tip shows of `path`, unless that is already under way or known.
function void Prog_InspectFolder(Prog_State *state, String path)
{
    if (StrIsEqual(path, state->inspector.tipPath)) return;
    if (state->inspector.tipJob) P_RequestCancel(&state->inspector.tipJob->cancelToken);
    ArenaClear(&state->inspector.tipArena);
    state->inspector.tipPath = StrCopy(&state->inspector.tipArena, path);
    state->inspector.tipKnown = false;
    P_Job *job = Prog_JobCreate(state, &Prog_InspectJob, Prog_JobOwner_Window);
    String *input = job->input = ArenaPushStruct(&job->arena, String);
    *input = StrCopy(&job->arena, path);
    state->inspector.tipJob = job;
    P_JobSubmit(job);
}

// The tip of the folder `path` shows, or of none: what was being counted for another stops, as a big folder's walk would go on to its end for nothing.
// A press hides the tip only while it is held, which keeps the count.
function void Prog_KeepFolderTip(Prog_State *state, String path)
{
    if (!state->inspector.tipJob || StrIsEqual(path, state->inspector.tipPath) || (!path.length && UI->activeKey)) return;
    P_RequestCancel(&state->inspector.tipJob->cancelToken);
    state->inspector.tipJob = NULL;
    state->inspector.tipPath = (String){0};
    state->inspector.tipKnown = false;
}

// Lets go of a model's mesh, its pictures' textures and its arena's lists of them.
function void Prog_DropModel(Prog_ModelView *model)
{
    R_MeshRelease(model->mesh);
    for (u32 i = 0; i < model->imageCount; ++i) R_TextureRelease(model->images[i]);
    model->mesh = (R_MeshHandle){0};
    model->images = NULL;
    model->parts = NULL;
    model->imageCount = model->partCount = 0;
    model->seeIndices = NULL;
    model->seeMiddles = NULL;
    model->seeTriangles = 0;
    ArenaReset(&model->arena, Prog_IdleArenaBytes);
}

// Lets go of a big text file's window, its line count and the lines found in it, and of their jobs.
function void Prog__ReleaseTextWindow(Prog_InspectorTab *preview)
{
    if (preview->textWindowJob) P_RequestCancel(&preview->textWindowJob->cancelToken);
    if (preview->textIndexJob) P_RequestCancel(&preview->textIndexJob->cancelToken);
    if (preview->textFindJob) P_RequestCancel(&preview->textFindJob->cancelToken);
    ArenaRelease(&preview->textWindowArena);
    ArenaRelease(&preview->textIndexArena);
    ArenaRelease(&preview->textFindArena);
}

// Lets go of a tab's inspector as the tab closes: its jobs, its textures, its model's mesh and its arenas.
function void Prog_ReleasePreview(Prog_InspectorTab *preview)
{
    R_TextureRelease(preview->cover);
    if (preview->job) P_RequestCancel(&preview->job->cancelToken);
    if (preview->hexPageJob) P_RequestCancel(&preview->hexPageJob->cancelToken);
    if (preview->pdf.job) P_RequestCancel(&preview->pdf.job->cancelToken);
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(preview->pdf.drawn[i].texture);
    R_TextureRelease(preview->texture);
    R_TextureRelease(preview->model.texture);
    Prog_DropModel(&preview->model);
    ArenaRelease(&preview->model.arena);
    ArenaRelease(&preview->arena);
    Prog__ReleaseTextWindow(preview);
}

// Keeps the drawn `page` of the inspector's PDF in place of the same page at another width, else of the page in sight least recently.
function void Prog__KeepPdfPage(Prog_State *state, u32 page, P_Image image)
{
    Prog_PdfPage *slot = &state->preview.pdf.drawn[0];
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) {
        Prog_PdfPage *at = &state->preview.pdf.drawn[i];
        if (at->texture.u64[0] && at->page == page) { slot = at; break; }
        if (!at->texture.u64[0] ? slot->texture.u64[0] != 0 : slot->texture.u64[0] && at->used < slot->used) slot = at;
    }
    if (slot->texture.u64[0]) R_TextureRelease(slot->texture);
    *slot = (Prog_PdfPage){ page, image.width, image.height, R_TextureCreateRGBA(image.width, image.height, image.pixels), UI->frameIndex };
    R_TextureSmooth(slot->texture);
}

// Lets go of the inspector's PDF, as another item shows.
function void Prog__DropPdf(Prog_State *state)
{
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(state->preview.pdf.drawn[i].texture);
    MemZero(state->preview.pdf.drawn, sizeof(state->preview.pdf.drawn));
    if (state->preview.pdf.job) P_RequestCancel(&state->preview.pdf.job->cancelToken);
    state->preview.pdf.job = NULL;
    state->preview.pdf.pageCount = 0;
    state->preview.pdf.sizes = NULL;
}

// Puts the picture `preview` brought in the inspector's texture.
function void Prog__KeepPicture(Prog_State *state, const Prog_Preview *preview)
{
    // The texture is made again for a picture of another size.
    if (state->preview.texture.u64[0] && (state->preview.textureWidth != preview->width || state->preview.textureHeight != preview->height)) {
        R_TextureRelease(state->preview.texture);
        state->preview.texture = (R_TextureHandle){0};
    }
    if (!state->preview.texture.u64[0]) state->preview.texture = R_TextureCreateRGBA(preview->width, preview->height, preview->pixels);
    else R_TextureUpdateRGBA(state->preview.texture, 0, 0, preview->width, preview->height, preview->pixels);
    if (state->preview.texture.u64[0]) R_TextureSmooth(state->preview.texture);
    state->preview.textureWidth = preview->width;
    state->preview.textureHeight = preview->height;
    state->preview.picture = state->preview.texture.u64[0] != 0;
    state->preview.image = state->preview.picture && preview->image;
    // What the picture is, kept with it while the next item's preview is read, which draws it as it was drawn.
    state->preview.waveform = state->preview.image && state->preview.seconds > 0 && Prog_IsAudio(state->preview.path);
    state->preview.vector = state->preview.image && Prog_IsSvg(state->preview.path);
    state->preview.held += (u64)preview->width * (u64)preview->height * 4;
    state->preview.imageWidth = preview->sourceWidth;
    state->preview.imageHeight = preview->sourceHeight;
}

// Whether the inspector's item is still being read for the first time, or again after its picture went: read again as it changed, what is known
// of it stands until then.
function b32 Prog_PreviewComing(const Prog_State *state)
{
    return state->preview.job && !state->preview.draft && (state->preview.dropped || !((const Prog_PreviewInput *)state->preview.job->input)->again);
}

// Empties what the inspector's text, bytes, pages and facts are kept in, for those of the item at `path` to take their place; the picture and
// the model shown stay.
function void Prog_ClearPreview(Prog_State *state, String path)
{
    path = StrCopy(&state->frameArena, path);
    ArenaReset(&state->preview.arena, Prog_IdleArenaBytes);
    state->preview.path = StrCopy(&state->preview.arena, path);
    ++state->inspector.textVersion;
    state->preview.text = state->preview.media = (String){0};
    state->preview.links = 0;
    state->preview.offered = false;
    state->preview.copy = (String){0};
    state->preview.seconds = 0;
    state->preview.tags = (Prog_AudioTags){0};
    R_TextureRelease(state->preview.cover);
    state->preview.cover = (R_TextureHandle){0};
    Prog_ForgetTorrent(state);
    state->preview.anchor = state->preview.caret = 0;
    state->preview.textFocus = false;
    state->preview.dropped = state->preview.draft = false;
    state->preview.hex = state->preview.archive = state->preview.archiveCounted = state->preview.document = false;
    state->preview.hexPages = state->preview.hexSlots = NULL;
    state->preview.hexSlotPage = NULL;
    state->preview.hexPageCount = state->preview.hexBase = state->preview.hexPress = 0;
    state->preview.hexJumpTo = UINT64_MAX;
    if (state->preview.hexFindJob) P_RequestCancel(&state->preview.hexFindJob->cancelToken);
    state->preview.hexFindJob = NULL;
    state->preview.hexSize = 0;
    if (state->preview.hexPageJob) P_RequestCancel(&state->preview.hexPageJob->cancelToken);
    state->preview.hexPageJob = NULL;
    Prog__DropPdf(state);
    state->preview.lines = state->preview.rows = state->preview.kept = NULL;
    state->preview.findMatches = NULL;
    state->preview.findCount = 0;
    state->preview.lineStates = NULL;
    state->preview.syntax = Prog_Syntax_None;
    state->preview.lineCount = state->preview.rowColumns = 0;
    Prog__ReleaseTextWindow(&state->preview);
    state->preview.textWindowJob = state->preview.textIndexJob = state->preview.textFindJob = NULL;
    state->preview.textIndex = (Prog_TextIndex){0};
    state->preview.textFind = state->preview.textSaved = (Prog_FoundLines){0};
    state->preview.textFindAsked = UINT32_MAX;
    state->preview.numbers = NULL;
    state->preview.windowed = state->preview.textJump = state->preview.textFound = state->preview.textKeepTop = false;
    state->preview.size = state->preview.offset = state->preview.firstLine = state->preview.textTopLine = 0;
    state->preview.textTopPart = 0;
}

// Opens a tab's inspector, or closes it.
function void Prog_ShowInspector(Prog_InspectorTab *preview, b32 shown) { preview->shown = shown; }

// The current panel's inspector reads the item at `path` again when it is the one it shows.
function void Prog_InspectAgain(Prog_State *state, String path)
{
    if (StrIsEqual(state->preview.path, path)) state->preview.path = (String){0};
}

// The keyboard leaves the inspector's filter box, which keeps what it holds, and its text.
function void Prog_LeaveInspector(Prog_State *state) { state->preview.filtering = state->preview.textFocus = false; }

// Whether what shows now starts at its top, as another item does; said once.
function b32 Prog_TakeScrollReset(Prog_State *state)
{
    b32 result = state->preview.resetScroll;
    state->preview.resetScroll = false;
    return result;
}

// The shown tab is about to be hidden: what its inspector waits for stops.
function void Prog_HoldPreview(Prog_State *state)
{
    // A preview on its way is dropped, and asked for again once it shows; what it already shows stays.
    if (state->preview.job) {
        P_RequestCancel(&state->preview.job->cancelToken);
        state->preview.job = NULL;
        state->preview.path = (String){0};
    }
    if (state->preview.hexPageJob) P_RequestCancel(&state->preview.hexPageJob->cancelToken);
    if (state->preview.pdf.job) P_RequestCancel(&state->preview.pdf.job->cancelToken);
    state->preview.hexPageJob = state->preview.pdf.job = NULL;
    // The text's jobs too, which would otherwise end while the tab is hidden and leave it holding jobs given out again.
    // The count of a big file's lines goes on, as starting it over would throw away what a long count has done; its completion finds it in the tab.
    P_Job *textJobs[] = { state->preview.textWindowJob, state->preview.textFindJob, state->preview.hexFindJob };
    for (u32 i = 0; i < CArrayCount(textJobs); ++i) if (textJobs[i]) P_RequestCancel(&textJobs[i]->cancelToken);
    // The filter's look through the whole file, the window on its way and the hex view's find are asked for again once the tab shows.
    if (state->preview.textFindJob) state->preview.textFindAsked = UINT32_MAX;
    state->preview.textWindowAgain = state->preview.textWindowJob != NULL;
    state->preview.hexFindAgain = state->preview.hexFindJob != NULL;
    state->preview.textWindowJob = state->preview.textFindJob = state->preview.hexFindJob = NULL;
}

// The tab shows again: what stopped as it was hidden is asked for anew. The inspector's views share their blocks across a panel's tabs, so the tab's
// starts at its top.
function void Prog_ResumePreview(Prog_State *state)
{
    // The count of a big file's lines, when none is under way, as after the window changed.
    if (state->preview.windowed && !state->preview.textIndex.done && !state->preview.textIndexJob && state->preview.textReadPath.length) Prog_RequestTextIndex(state);
    if (state->preview.textWindowAgain) {
        state->preview.textWindowAgain = false;
        Prog_RequestTextWindow(state, state->preview.textWindowFrom, state->preview.textWindowLine, state->preview.textWindowOpen, state->preview.textJump);
    }
    if (state->preview.hexFindAgain) {
        state->preview.hexFindAgain = false;
        Prog_FindHex(state);
    }
    state->preview.resetScroll = true;
}

// How large the inspector's text is, in points, and where the inspector sits, as the settings have them.
function void Prog_SetInspectorTextSize(Prog_State *state, u32 points) { state->inspector.fontSize = points; }
function void Prog_SetInspectorLayout(Prog_State *state, u8 layout) { state->inspector.layout = layout; }

// A new frame, which says anew where the text is, whose permissions show and which cover a drag is over.
function void Prog_InspectorFrameBegin(Prog_State *state)
{
    state->inspector.permissionsPath = (String){0};
    state->preview.textRect = (R_Rect){0};
    state->inspector.coverDropShownLength = 0;
    state->inspector.coverDropBulkShown = false;
}

// Whether `path` is named as a picture is that can take a while to read.
function b32 Prog__IsPhoto(String path)
{
    local_persist const String endings[] = {
        SInit(".jpg"), SInit(".jpeg"), SInit(".jpe"), SInit(".jfif"), SInit(".png"), SInit(".bmp"), SInit(".tif"), SInit(".tiff"), SInit(".webp"), SInit(".heic"), SInit(".heif"),
        SInit(".avif"), SInit(".jxl"), SInit(".dng"), SInit(".cr2"), SInit(".cr3"), SInit(".nef"), SInit(".arw"), SInit(".orf"), SInit(".raf"), SInit(".rw2"),
    };
    for (u32 i = 0; i < CArrayCount(endings); ++i) {
        if (path.length > endings[i].length && Prog_EqualFolded(StrFrom(path, path.length - endings[i].length), endings[i])) return true;
    }
    return false;
}

function void Prog__SubmitPreview(Prog_State *state, String path, b32 folder, b32 archive, u64 size, b32 again)
{
    // Until all of a large picture is read, a rough copy of it shows; one that changed keeps showing as it was.
    String within = {0}, inside = {0};
    b32 draft = !folder && !archive && !state->inspector.hex && size >= Prog_DraftBytes && (!again || state->preview.dropped) && Prog__IsPhoto(path) &&
                !P_IsServerPath(path) && !(Prog_ArchiveSplit(path, &within, &inside) && inside.length);
    Prog_SubmitPreviewJob(state, path, folder, archive, size, again, draft, false);
}

// Reads the file the inspector shows again, as it changed: `stamp` and `size` are what the listing says of it now. What it shows stays until
// the new comes, and the view where it is. One that keeps changing, as a log or a download, is read at most every second and for a fifth of
// the time at most; and it waits while the file plays, while it is being read, and while a filter shows lines picked from it.
function void Prog__RefreshPreview(Prog_State *state, String path, u64 stamp, u64 size)
{
    b32 plays = (state->player.job || state->player.videoJob) && state->player.hash == MapHashBytes(path.value, path.length);
    if (plays || state->preview.job || state->preview.textWindowJob || state->preview.textIndexJob || state->preview.textFindJob || state->preview.textFound) return;
    u64 now = PlatformNowMicroseconds(), next = state->preview.submitted + state->preview.took + Max(state->preview.took * 4, (u64)1000000);
    if (now < next) {
        Prog_WakeAt(state, next);
        return;
    }
    state->preview.stamp = stamp;
    if (!state->preview.windowed || size <= Prog_TextWindow || size <= state->preview.offset) {
        Prog__SubmitPreview(state, path, false, false, size, true);
        return;
    }
    // A big text's window is read where it is, and the lines of all of it counted again.
    state->preview.submitted = now;
    state->preview.size = size;
    Prog__ReadTextWindow(state, state->preview.offset, state->preview.firstLine, state->preview.textWindowFrom == state->preview.offset ? state->preview.textWindowOpen : 0, false);
    Prog_RequestTextIndex(state);
}

// Starts loading the preview of the current panel's focused item when it is another than the one shown; a folder is listed in the inspector's panel.
// While the keyboard is in that panel, the item is still its owner's; once the inspector no longer lists a folder, the keyboard goes back to the owner.
function void Prog_UpdatePreview(Prog_State *state)
{
    u64 inner = state->panels[state->currentPanel].inspectorOf ? state->panels[state->currentPanel].id : 0;
    if (inner) {
        Prog_UsePanel(state, Prog_PanelIndex(state, state->panels[state->currentPanel].inspectorOf));
        Prog_UpdatePreview(state);
        u32 at = Prog_PanelIndex(state, inner);
        if (at != UINT32_MAX && state->preview.folder) Prog_UsePanel(state, at);
        else if (at != UINT32_MAX) Prog_ActivatePanel(state, state->currentPanel);
        return;
    }
    if (!state->preview.shown) {
        Prog_DropInspectorPanel(state, state->panels[state->currentPanel].id);
        return;
    }
    String want = {0};
    b32 folder = false, archive = false;
    u64 size = 0, stamp = 0;
    b32 online = false;
    if (!state->panel.loading && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count) {
        const Prog_Entry *entry = &state->tab.directory.entries[state->tab.focusedRow];
        want = Prog_JoinPath(&state->frameArena, state->tab.directory.path, entry->file.name);
        online = entry->file.online;
        folder = entry->file.kind == P_FileKind_Directory;
        archive = Prog_PreviewsArchive(state, entry);
        size = entry->file.size;
        // What a file inside an archive holds changes only with the archive.
        stamp = archive || (!folder && !online && !state->tab.directory.archive) ? entry->file.size ^ (u64)entry->file.modifiedTimeUnix : 0;
    }
    b32 drive = want.length && state->tab.focusedRow < state->tab.directory.count && state->tab.directory.entries[state->tab.focusedRow].file.kind == P_FileKind_Drive;
    if (state->usage.shown && (drive || (folder && !archive))) Prog_RequestUsage(state, want, false);
    if (StrIsEqual(want, state->preview.path)) {
        // Its picture or model went while it was out of sight, and is read again to take its place as it was.
        if (state->preview.dropped && !state->preview.job) {
            state->preview.stamp = stamp;
            Prog__SubmitPreview(state, want, false, false, size, true);
        }
        // A folder whose list went with the inspector closing is listed again as it opens.
        if (state->preview.folder && want.length && Prog_InspectorPanel(state, state->panels[state->currentPanel].id, false) == UINT32_MAX) Prog_ListInInspector(state, want);
        if (stamp == state->preview.stamp) return;
        if (!archive && stamp) {
            Prog__RefreshPreview(state, want, stamp, size);
            return;
        }
        state->preview.stamp = stamp;
        if (!archive) return;
        // An archive that changed, as when files are dropped into it, is counted again; its list stays where it is and its old totals show
        // until the new ones come.
        if (state->preview.job) P_RequestCancel(&state->preview.job->cancelToken);
        Prog__SubmitPreview(state, want, false, true, size, false);
        return;
    }
    state->preview.stamp = stamp;
    if (state->preview.job) P_RequestCancel(&state->preview.job->cancelToken);
    state->preview.job = NULL;
    // A file after a picture or a model keeps that up until its own preview is read, rather than its details showing for a moment between them.
    b32 hold = want.length && !folder && !archive && !online;
    if (!hold) Prog_DropModel(&state->preview.model);
    Prog_ClearPreview(state, want);
    // What played stops once another item is shown, and a video's frame goes with it, for its still to show when it is back.
    u64 wanted = MapHashBytes(want.value, want.length);
    if ((state->player.job || state->player.videoJob) && state->player.hash != wanted) Prog_StopPlayer(state);
    if (state->player.autoplayedHash != wanted) state->player.autoplayedHash = 0;
    if (state->player.videoTexture.u64[0] && state->player.videoHash != wanted) {
        R_TextureRelease(state->player.videoTexture);
        state->player.videoTexture = (R_TextureHandle){0};
        state->player.videoHash = 0;
    }
    if (state->player.strip.hash && state->player.strip.hash != wanted) Prog_DropStrip(state);
    if (!hold || !state->preview.image) state->preview.picture = state->preview.image = state->preview.waveform = state->preview.vector = false;
    state->preview.folder = folder || archive;
    state->preview.imagePan = (UI_Vec2){0};
    state->preview.resetScroll = true;
    if (!want.length) return;
    // A file only in the cloud is not read, which would download it; opening it does.
    if (online && !folder) {
        ++state->inspector.textVersion;
        state->preview.text = StrCopy(&state->preview.arena, Tr("This file is only in the cloud. Open it to download it, and preview it after."));
        return;
    }
    if (folder || archive) Prog_ListInInspector(state, want);
    Prog__SubmitPreview(state, want, folder, archive, size, false);
}

// How large an inspector's picture or model has to be to be let go of once out of sight, as a small one is not worth reading again.
#define Prog_UnseenBytes (UINT64_C(4) << 20)

// Lets go of the picture, the PDF's pages and the model of a preview, in the state, a panel's slot or a tab's, that has been out of sight long enough.
function void Prog__DropUnseenPreview(Prog_State *state, Prog_InspectorTab *preview, b32 seen, u64 now)
{
    b32 pages = false;
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) pages |= preview->pdf.drawn[i].texture.u64[0] != 0;
    if (seen || preview->job || preview->pdf.job || (preview->held <= Prog_UnseenBytes && !pages)) {
        preview->unseen = 0;
        return;
    }
    if (!preview->unseen) preview->unseen = now;
    if (now - preview->unseen < Prog_UnseenMicroseconds) {
        Prog_WakeAt(state, preview->unseen + Prog_UnseenMicroseconds);
        return;
    }
    R_TextureRelease(preview->texture);
    preview->texture = (R_TextureHandle){0};
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(preview->pdf.drawn[i].texture);
    MemZero(preview->pdf.drawn, sizeof(preview->pdf.drawn));
    R_TextureRelease(preview->model.texture);
    preview->model.texture = (R_TextureHandle){0};
    preview->model.textureWidth = preview->model.textureHeight = 0;
    Prog_DropModel(&preview->model);
    preview->held = preview->unseen = 0;
    // A PDF's pages are drawn again as they come in sight, and the rest is read again whole.
    preview->dropped = !preview->pdf.pageCount;
}

// Lets go of the pictures and models of inspectors closed or in the tabs behind the shown ones, and of the long lines worked out for text no longer
// shown, which are read again once they are.
function void Prog_DropUnseen(Prog_State *state)
{
    u64 now = PlatformNowMicroseconds();
    for (u32 i = 0; i < state->panelCount; ++i) {
        // The current panel's fields are in the state, and the shown tab's in its panel's.
        b32 current = i == state->currentPanel;
        Prog_Panel *panel = &state->panels[i];
        Prog_InspectorTab *preview = current ? &state->preview : &panel->preview;
        Prog__DropUnseenPreview(state, preview, preview->shown, now);
        Prog_Tab *tabs = current ? state->panel.tabs : panel->panel.tabs;
        u32 count = current ? state->panel.tabCount : panel->panel.tabCount, shown = current ? state->panel.activeTab : panel->panel.activeTab;
        for (u32 t = 0; t < count; ++t) if (t != shown) Prog__DropUnseenPreview(state, &tabs[t].preview, false, now);
    }
    for (u32 i = 0; i < Prog_LongLines; ++i) {
        Prog_LongLine *line = &state->inspector.longLines[i];
        if (!line->text || line->drawn + 1 >= state->ui.frameIndex) {
            line->unseen = 0;
            continue;
        }
        if (!line->unseen) line->unseen = now;
        if (now - line->unseen < Prog_UnseenMicroseconds) {
            Prog_WakeAt(state, line->unseen + Prog_UnseenMicroseconds);
            continue;
        }
        ArenaRelease(&line->arena);
        *line = (Prog_LongLine){0};
    }
}

// After the commands: what the inspectors show is asked for as the selection has it, and what is not shown any more goes.
function void Prog_InspectorSettle(Prog_State *state)
{
    // Each panel's shown tab previews its own item, or its folder's list's while the keyboard is in that list.
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (state->panels[i].inspectorOf) continue;
        b32 inList = state->panels[state->activePanel].inspectorOf == state->panels[i].id;
        Prog_UsePanel(state, inList ? state->activePanel : i);
        Prog_UpdatePreview(state);
    }
    Prog_UsePanel(state, state->activePanel);
    Prog_DropUnseen(state);
    Prog_UpdateBulk(state);
}

// The scale the inspector's image fits the view at: no larger than its own size, but for a drawing, which has no pixels of its own to keep 1:1.
function f32 Prog__FittedScale(const Prog_State *state, f32 fit)
{
    return state->preview.vector ? fit : MinF32(fit, 1);
}

// Zooms the inspector's image by the ratio a wheel notch does, in or out from the scale it shows, down to no smaller than fitting the view.
// The pan keeps the same middle in sight.
function void Prog_ScaleImage(Prog_State *state, b32 up)
{
    f32 fit = state->preview.imageFit > 0 ? state->preview.imageFit : 1, least = MinF32(fit, 1);
    f32 shown = state->preview.imageScaleMode == Prog_ImageScale_Custom ? state->preview.imageScale : state->preview.imageScaleMode == Prog_ImageScale_Original ? 1 : Prog__FittedScale(state, fit);
    f32 scale = MinF32(MaxF32(up ? shown * 1.2f : shown / 1.2f, least), 32.0f);
    state->preview.imagePan.x *= scale / shown, state->preview.imagePan.y *= scale / shown;
    state->preview.imageScale = scale;
    state->preview.imageScaleMode = Prog_ImageScale_Custom;
}

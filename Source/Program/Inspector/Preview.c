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
    if (state->tipJob == job) state->tipJob = NULL;
    if (!job->result || !StrIsEqual(*path, state->tipPath) || P_IsCancelled(&job->cancelToken)) return false;
    state->tip = *(Prog_Inspected *)job->result;
    state->tipKnown = true;
    return true;
}

global const Prog_JobType Prog_InspectJob = { .name = "Inspect", .queue = Prog_Queue_Quick, .run = Prog__InspectRun, .done = Prog__InspectDone };

// Starts finding out what a sidebar tip shows of `path`, unless that is already under way or known.
function void Prog_InspectFolder(Prog_State *state, String path)
{
    if (StrIsEqual(path, state->tipPath)) return;
    if (state->tipJob) P_RequestCancel(&state->tipJob->cancelToken);
    ArenaClear(&state->tipArena);
    state->tipPath = StrCopy(&state->tipArena, path);
    state->tipKnown = false;
    P_Job *job = Prog_JobCreate(state, &Prog_InspectJob, Prog_JobOwner_Window);
    String *input = job->input = ArenaPushStruct(&job->arena, String);
    *input = StrCopy(&job->arena, path);
    state->tipJob = job;
    P_JobSubmit(job);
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
function void Prog_ReleaseTextWindow(Arena *window, Arena *index, Arena *find, P_Job *windowJob, P_Job *indexJob, P_Job *findJob)
{
    if (windowJob) P_RequestCancel(&windowJob->cancelToken);
    if (indexJob) P_RequestCancel(&indexJob->cancelToken);
    if (findJob) P_RequestCancel(&findJob->cancelToken);
    ArenaRelease(window);
    ArenaRelease(index);
    ArenaRelease(find);
}

// Lets go of an inspector's preview: its jobs, its textures, its model's mesh and its arena.
function void Prog_ReleasePreview(Arena *arena, R_TextureHandle texture, R_TextureHandle cover, Prog_ModelView *model, Prog_PdfView *pdf, P_Job *job, P_Job *hexJob)
{
    R_TextureRelease(cover);
    if (job) P_RequestCancel(&job->cancelToken);
    if (hexJob) P_RequestCancel(&hexJob->cancelToken);
    if (pdf->job) P_RequestCancel(&pdf->job->cancelToken);
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(pdf->drawn[i].texture);
    R_TextureRelease(texture);
    R_TextureRelease(model->texture);
    Prog_DropModel(model);
    ArenaRelease(&model->arena);
    ArenaRelease(arena);
}

// Keeps the drawn `page` of the inspector's PDF in place of the same page at another width, else of the page in sight least recently.
function void Prog__KeepPdfPage(Prog_State *state, u32 page, P_Image image)
{
    Prog_PdfPage *slot = &state->pdf.drawn[0];
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) {
        Prog_PdfPage *at = &state->pdf.drawn[i];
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
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(state->pdf.drawn[i].texture);
    MemZero(state->pdf.drawn, sizeof(state->pdf.drawn));
    if (state->pdf.job) P_RequestCancel(&state->pdf.job->cancelToken);
    state->pdf.job = NULL;
    state->pdf.pageCount = 0;
    state->pdf.sizes = NULL;
}

// Puts the picture `preview` brought in the inspector's texture.
function void Prog__KeepPicture(Prog_State *state, const Prog_Preview *preview)
{
    // The texture is made again for a picture of another size.
    if (state->previewTexture.u64[0] && (state->previewTextureWidth != preview->width || state->previewTextureHeight != preview->height)) {
        R_TextureRelease(state->previewTexture);
        state->previewTexture = (R_TextureHandle){0};
    }
    if (!state->previewTexture.u64[0]) state->previewTexture = R_TextureCreateRGBA(preview->width, preview->height, preview->pixels);
    else R_TextureUpdateRGBA(state->previewTexture, 0, 0, preview->width, preview->height, preview->pixels);
    if (state->previewTexture.u64[0]) R_TextureSmooth(state->previewTexture);
    state->previewTextureWidth = preview->width;
    state->previewTextureHeight = preview->height;
    state->previewPicture = state->previewTexture.u64[0] != 0;
    state->previewImage = state->previewPicture && preview->image;
    // What the picture is, kept with it while the next item's preview is read, which draws it as it was drawn.
    state->previewWaveform = state->previewImage && state->previewSeconds > 0 && Prog_IsAudio(state->previewPath);
    state->previewVector = state->previewImage && Prog_IsSvg(state->previewPath);
    state->previewHeld += (u64)preview->width * (u64)preview->height * 4;
    state->previewImageWidth = preview->sourceWidth;
    state->previewImageHeight = preview->sourceHeight;
}

// Whether the inspector's item is still being read for the first time, or again after its picture went: read again as it changed, what is known
// of it stands until then.
function b32 Prog_PreviewComing(const Prog_State *state)
{
    return state->previewJob && !state->previewDraft && (state->previewDropped || !((const Prog_PreviewInput *)state->previewJob->input)->again);
}

// Empties what the inspector's text, bytes, pages and facts are kept in, for those of the item at `path` to take their place; the picture and
// the model shown stay.
function void Prog_ClearPreview(Prog_State *state, String path)
{
    path = StrCopy(&state->frameArena, path);
    ArenaReset(&state->previewArena, Prog_IdleArenaBytes);
    state->previewPath = StrCopy(&state->previewArena, path);
    ++state->textVersion;
    state->previewText = state->previewMedia = (String){0};
    state->previewLinks = 0;
    state->previewOffered = false;
    state->previewCopy = (String){0};
    state->previewSeconds = 0;
    state->previewTags = (Prog_AudioTags){0};
    R_TextureRelease(state->previewCover);
    state->previewCover = (R_TextureHandle){0};
    state->torrent.info = (Prog_TorrentInfo){0};
    state->torrent.skip = NULL;
    state->torrent.done = NULL;
    state->torrent.read = false;
    state->previewAnchor = state->previewCaret = 0;
    state->previewTextFocus = false;
    state->previewDropped = state->previewDraft = false;
    state->previewHex = state->previewArchive = state->previewArchiveCounted = state->previewDocument = false;
    state->hexPages = state->hexSlots = NULL;
    state->hexSlotPage = NULL;
    state->hexPageCount = state->hexBase = state->hexPress = 0;
    state->hexJumpTo = UINT64_MAX;
    if (state->hexFindJob) P_RequestCancel(&state->hexFindJob->cancelToken);
    state->hexFindJob = NULL;
    state->hexSize = 0;
    if (state->hexPageJob) P_RequestCancel(&state->hexPageJob->cancelToken);
    state->hexPageJob = NULL;
    Prog__DropPdf(state);
    state->previewLines = state->previewRows = state->previewKept = NULL;
    state->findMatches = NULL;
    state->findCount = 0;
    state->previewLineStates = NULL;
    state->previewSyntax = Prog_Syntax_None;
    state->previewLineCount = state->previewRowColumns = 0;
    Prog_ReleaseTextWindow(&state->textWindowArena, &state->textIndexArena, &state->textFindArena, state->textWindowJob, state->textIndexJob, state->textFindJob);
    state->textWindowJob = state->textIndexJob = state->textFindJob = NULL;
    state->textIndex = (Prog_TextIndex){0};
    state->textFind = state->textSaved = (Prog_FoundLines){0};
    state->textFindAsked = UINT32_MAX;
    state->previewNumbers = NULL;
    state->previewWindowed = state->textJump = state->textFound = state->textKeepTop = false;
    state->previewSize = state->previewOffset = state->previewFirstLine = state->textTopLine = 0;
    state->textTopPart = 0;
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
    b32 draft = !folder && !archive && !state->inspectorHex && size >= Prog_DraftBytes && (!again || state->previewDropped) && Prog__IsPhoto(path) &&
                !P_IsServerPath(path) && !(Prog_ArchiveSplit(path, &within, &inside) && inside.length);
    Prog_SubmitPreviewJob(state, path, folder, archive, size, again, draft, false);
}

// Reads the file the inspector shows again, as it changed: `stamp` and `size` are what the listing says of it now. What it shows stays until
// the new comes, and the view where it is. One that keeps changing, as a log or a download, is read at most every second and for a fifth of
// the time at most; and it waits while the file plays, while it is being read, and while a filter shows lines picked from it.
function void Prog__RefreshPreview(Prog_State *state, String path, u64 stamp, u64 size)
{
    b32 plays = (state->playerJob || state->videoJob) && state->playerHash == MapHashBytes(path.value, path.length);
    if (plays || state->previewJob || state->textWindowJob || state->textIndexJob || state->textFindJob || state->textFound) return;
    u64 now = PlatformNowMicroseconds(), next = state->previewSubmitted + state->previewTook + Max(state->previewTook * 4, (u64)1000000);
    if (now < next) {
        Prog_WakeAt(state, next);
        return;
    }
    state->previewStamp = stamp;
    if (!state->previewWindowed || size <= Prog_TextWindow || size <= state->previewOffset) {
        Prog__SubmitPreview(state, path, false, false, size, true);
        return;
    }
    // A big text's window is read where it is, and the lines of all of it counted again.
    state->previewSubmitted = now;
    state->previewSize = size;
    Prog__ReadTextWindow(state, state->previewOffset, state->previewFirstLine, state->textWindowFrom == state->previewOffset ? state->textWindowOpen : 0, false);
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
        if (at != UINT32_MAX && state->previewFolder) Prog_UsePanel(state, at);
        else if (at != UINT32_MAX) Prog_ActivatePanel(state, state->currentPanel);
        return;
    }
    if (!state->previewShown) {
        Prog_DropInspectorPanel(state, state->panels[state->currentPanel].id);
        return;
    }
    String want = {0};
    b32 folder = false, archive = false;
    u64 size = 0, stamp = 0;
    b32 online = false;
    if (!state->loading && state->hasFocus && state->focusedRow < state->directory.count) {
        const Prog_Entry *entry = &state->directory.entries[state->focusedRow];
        want = Prog_JoinPath(&state->frameArena, state->directory.path, entry->file.name);
        online = entry->file.online;
        folder = entry->file.kind == P_FileKind_Directory;
        archive = Prog_PreviewsArchive(state, entry);
        size = entry->file.size;
        // What a file inside an archive holds changes only with the archive.
        stamp = archive || (!folder && !online && !state->directory.archive) ? entry->file.size ^ (u64)entry->file.modifiedTimeUnix : 0;
    }
    b32 drive = want.length && state->focusedRow < state->directory.count && state->directory.entries[state->focusedRow].file.kind == P_FileKind_Drive;
    if (state->inspectorUsage && (drive || (folder && !archive))) Prog_RequestUsage(state, want, false);
    if (StrIsEqual(want, state->previewPath)) {
        // Its picture or model went while it was out of sight, and is read again to take its place as it was.
        if (state->previewDropped && !state->previewJob) {
            state->previewStamp = stamp;
            Prog__SubmitPreview(state, want, false, false, size, true);
        }
        // A folder whose list went with the inspector closing is listed again as it opens.
        if (state->previewFolder && want.length && Prog_InspectorPanel(state, state->panels[state->currentPanel].id, false) == UINT32_MAX) Prog_ListInInspector(state, want);
        if (stamp == state->previewStamp) return;
        if (!archive && stamp) {
            Prog__RefreshPreview(state, want, stamp, size);
            return;
        }
        state->previewStamp = stamp;
        if (!archive) return;
        // An archive that changed, as when files are dropped into it, is counted again; its list stays where it is and its old totals show
        // until the new ones come.
        if (state->previewJob) P_RequestCancel(&state->previewJob->cancelToken);
        Prog__SubmitPreview(state, want, false, true, size, false);
        return;
    }
    state->previewStamp = stamp;
    if (state->previewJob) P_RequestCancel(&state->previewJob->cancelToken);
    state->previewJob = NULL;
    // A file after a picture or a model keeps that up until its own preview is read, rather than its details showing for a moment between them.
    b32 hold = want.length && !folder && !archive && !online;
    if (!hold) Prog_DropModel(&state->model);
    Prog_ClearPreview(state, want);
    // What played stops once another item is shown, and a video's frame goes with it, for its still to show when it is back.
    u64 wanted = MapHashBytes(want.value, want.length);
    if ((state->playerJob || state->videoJob) && state->playerHash != wanted) Prog_StopPlayer(state);
    if (state->autoplayedHash != wanted) state->autoplayedHash = 0;
    if (state->videoTexture.u64[0] && state->videoHash != wanted) {
        R_TextureRelease(state->videoTexture);
        state->videoTexture = (R_TextureHandle){0};
        state->videoHash = 0;
    }
    if (state->strip.hash && state->strip.hash != wanted) Prog_DropStrip(state);
    if (!hold || !state->previewImage) state->previewPicture = state->previewImage = state->previewWaveform = state->previewVector = false;
    state->previewFolder = folder || archive;
    state->imagePan = (UI_Vec2){0};
    state->inspectorResetScroll = true;
    if (!want.length) return;
    // A file only in the cloud is not read, which would download it; opening it does.
    if (online && !folder) {
        ++state->textVersion;
        state->previewText = StrCopy(&state->previewArena, Tr("This file is only in the cloud. Open it to download it, and preview it after."));
        return;
    }
    if (folder || archive) Prog_ListInInspector(state, want);
    Prog__SubmitPreview(state, want, folder, archive, size, false);
}

// How long what is out of sight is kept, so that going back and forth shows it at once, and how large an inspector's picture or model has to be to
// be let go of then, as a small one is not worth reading again.
#define Prog_UnseenMicroseconds Millions(15)
#define Prog_UnseenBytes (UINT64_C(4) << 20)

// A preview's fields, in the state, a panel's slot or a tab's.
typedef struct Prog__Unseen {
    R_TextureHandle *texture;
    Prog_ModelView *model;
    Prog_PdfView *pdf;
    u64 *held, *since;
    b32 *dropped;
    b32 busy;
} Prog__Unseen;
#define Prog__UnseenIn(owner) \
    ((Prog__Unseen){ &(owner)->previewTexture, &(owner)->model, &(owner)->pdf, &(owner)->previewHeld, &(owner)->previewUnseen, &(owner)->previewDropped, \
                     (owner)->previewJob || (owner)->pdf.job })

// Lets go of the picture, the PDF's pages and the model of a preview that has been out of sight long enough.
function void Prog__DropUnseenPreview(Prog_State *state, Prog__Unseen preview, b32 seen, u64 now)
{
    b32 pages = false;
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) pages |= preview.pdf->drawn[i].texture.u64[0] != 0;
    if (seen || preview.busy || (*preview.held <= Prog_UnseenBytes && !pages)) {
        *preview.since = 0;
        return;
    }
    if (!*preview.since) *preview.since = now;
    if (now - *preview.since < Prog_UnseenMicroseconds) {
        Prog_WakeAt(state, *preview.since + Prog_UnseenMicroseconds);
        return;
    }
    R_TextureRelease(*preview.texture);
    *preview.texture = (R_TextureHandle){0};
    for (u32 i = 0; i < Prog_PdfDrawn; ++i) R_TextureRelease(preview.pdf->drawn[i].texture);
    MemZero(preview.pdf->drawn, sizeof(preview.pdf->drawn));
    R_TextureRelease(preview.model->texture);
    preview.model->texture = (R_TextureHandle){0};
    preview.model->textureWidth = preview.model->textureHeight = 0;
    Prog_DropModel(preview.model);
    *preview.held = *preview.since = 0;
    // A PDF's pages are drawn again as they come in sight, and the rest is read again whole.
    *preview.dropped = !preview.pdf->pageCount;
}

// Lets go of the pictures and models of inspectors closed or in the tabs behind the shown ones, and of the thumbnails of sizes no longer shown,
// which are read again once they are.
function void Prog_DropUnseen(Prog_State *state)
{
    u64 now = PlatformNowMicroseconds();
    for (u32 i = 0; i < state->panelCount; ++i) {
        // The current panel's fields are in the state, and the shown tab's in its panel's.
        b32 current = i == state->currentPanel;
        Prog_Panel *panel = &state->panels[i];
        Prog__DropUnseenPreview(state, current ? Prog__UnseenIn(state) : Prog__UnseenIn(panel), current ? state->previewShown : panel->previewShown, now);
        Prog_Tab *tabs = current ? state->tabs : panel->tabs;
        u32 count = current ? state->tabCount : panel->tabCount, shown = current ? state->activeTab : panel->activeTab;
        for (u32 t = 0; t < count; ++t) if (t != shown) Prog__DropUnseenPreview(state, Prog__UnseenIn(&tabs[t]), false, now);
    }
    // Go To's listing of the folder typed goes once it has been closed as long, and is made again as that is typed.
    if (!state->goTo.listed || Prog_GoToShows(state)) {
        state->goTo.unseen = 0;
    } else {
        if (!state->goTo.unseen) state->goTo.unseen = now;
        if (now - state->goTo.unseen < Prog_UnseenMicroseconds) {
            Prog_WakeAt(state, state->goTo.unseen + Prog_UnseenMicroseconds);
        } else {
            ArenaRelease(&state->goTo.arena);
            ArenaRelease(&state->goTo.rowsArena);
            state->goTo.listing = (Prog_GoToListed){0};
            state->goTo.rows = NULL;
            state->goTo.rowsLeaf = (String){0};
            state->goTo.listed = false;
            state->goTo.folderLength = state->goTo.rowCount = 0;
            state->goTo.unseen = 0;
        }
    }
    for (u32 i = 0; i < Prog_LongLines; ++i) {
        Prog_LongLine *line = &state->longLines[i];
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
    for (u32 i = 0; i < Prog_ThumbnailSlots; ++i) {
        Prog_ThumbnailSlot *slot = &state->thumbnailSlots[i];
        if (!slot->atlas.size || slot->drawn + 1 >= state->ui.frameIndex) {
            slot->unseen = 0;
            continue;
        }
        if (!slot->unseen) slot->unseen = now;
        if (now - slot->unseen < Prog_UnseenMicroseconds) {
            Prog_WakeAt(state, slot->unseen + Prog_UnseenMicroseconds);
            continue;
        }
        for (u32 page = 0; page < CArrayCount(slot->atlas.pages); ++page) R_TextureRelease(slot->atlas.pages[page]);
        ArenaRelease(&slot->arena);
        *slot = (Prog_ThumbnailSlot){0};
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
    return state->previewVector ? fit : MinF32(fit, 1);
}

// Zooms the inspector's image by the ratio a wheel notch does, in or out from the scale it shows, down to no smaller than fitting the view.
// The pan keeps the same middle in sight.
function void Prog_ScaleImage(Prog_State *state, b32 up)
{
    f32 fit = state->imageFit > 0 ? state->imageFit : 1, least = MinF32(fit, 1);
    f32 shown = state->imageScaleMode == Prog_ImageScale_Custom ? state->imageScale : state->imageScaleMode == Prog_ImageScale_Original ? 1 : Prog__FittedScale(state, fit);
    f32 scale = MinF32(MaxF32(up ? shown * 1.2f : shown / 1.2f, least), 32.0f);
    state->imagePan.x *= scale / shown, state->imagePan.y *= scale / shown;
    state->imageScale = scale;
    state->imageScaleMode = Prog_ImageScale_Custom;
}

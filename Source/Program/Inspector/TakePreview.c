// Taking what was read of an item into the inspector, and asking for it.

// The picture shows roughly while all of it is read, which is only asked for now, so that going through a folder of photos does not read each of them
// whole.
function b32 Prog__DraftDone(Prog_State *state, P_Job *job)
{
    const Prog_PreviewInput *input = job->input;
    const Prog_Preview *draft = job->result;
    if (job != state->previewJob) return false;
    state->previewJob = NULL;
    b32 result = draft && draft->pixels;
    if (result) {
        Prog_DropModel(&state->model);
        state->previewHeld = 0;
        Prog__KeepPicture(state, draft);
        state->previewDraft = state->previewPicture;
    }
    Prog_SubmitPreviewJob(state, state->previewPath, false, false, input->size, input->again, false, false);
    return result;
}

// The see-through triangles as they came, to be put in order from the farthest as the view turns.
function void Prog__TakeSeeThrough(Prog_State *state, const Prog_ModelShape *shape)
{
    state->model.seeIndices = ArenaPushArrayNoZero(&state->model.arena, Max(state->model.seeTriangles, (u64)1) * 3, u32);
    state->model.seeMiddles = ArenaPushArrayNoZero(&state->model.arena, Max(state->model.seeTriangles, (u64)1) * 3, f32);
    for (u32 i = 0, at = 0; i < shape->partCount; ++i) {
        const Prog_MeshPart *part = &shape->parts[i];
        if (!part->blend) continue;
        for (u64 t = 0; t < part->count / 3; ++t, ++at) {
            const u32 *corner = shape->indices + part->first + t * 3;
            MemCopy(state->model.seeIndices + (u64)at * 3, corner, 12);
            for (u32 k = 0; k < 3; ++k) {
                state->model.seeMiddles[(u64)at * 3 + k] = (shape->positions[(u64)corner[0] * 3 + k] + shape->positions[(u64)corner[1] * 3 + k] +
                                                            shape->positions[(u64)corner[2] * 3 + k]) / 3;
            }
        }
    }
}

function void Prog__TakeModel(Prog_State *state, const Prog_ModelShape *shape)
{
    // A new model starts from the view the fixed previews had: turned 30 degrees and tipped 20.
    state->model.yaw = 0.5235988f, state->model.pitch = 0.3490659f, state->model.zoom = 1;
    state->model.shownZoom = 0;
    state->model.mesh = R_MeshCreate(shape->positions, shape->uvs, shape->colors, shape->vertexCount, shape->indices, shape->indexCount);
    state->model.images = ArenaPushArray(&state->model.arena, Max(shape->imageCount, 1u), R_TextureHandle);
    state->model.imageCount = shape->imageCount;
    for (u32 i = 0; i < shape->imageCount; ++i) {
        state->model.images[i] = R_TextureCreateRGBA(shape->images[i].width, shape->images[i].height, shape->images[i].pixels);
        R_TextureSmooth(state->model.images[i]);
    }
    state->model.parts = ArenaPushArray(&state->model.arena, Max(shape->partCount, 1u), R_MeshPart);
    state->model.partCount = shape->partCount;
    state->model.seeTriangles = 0;
    for (u32 i = 0; i < shape->partCount; ++i) {
        const Prog_MeshPart *part = &shape->parts[i];
        u32 c = part->color;
        state->model.parts[i] = (R_MeshPart){ .first = part->first, .count = part->count, .blend = part->blend,
                                              .color = { (f32)(c & 0xFF) / 255, (f32)((c >> 8) & 0xFF) / 255, (f32)((c >> 16) & 0xFF) / 255,
                                                         part->blend ? (f32)(c >> 24) / 255 : 1 } };
        if (part->image < shape->imageCount) state->model.parts[i].texture = state->model.images[part->image];
        if (part->blend) state->model.seeTriangles += part->count / 3;
    }
    Prog__TakeSeeThrough(state, shape);
    MemCopy(state->model.center, shape->center, sizeof(state->model.center));
    state->model.radius = shape->radius;
    state->model.zUp = shape->zUp;
    state->model.stale = true;
    state->previewHeld += (u64)shape->vertexCount * 24 + shape->indexCount * sizeof(u32) + state->model.seeTriangles * 24;
    for (u32 i = 0; i < shape->imageCount; ++i) state->previewHeld += (u64)shape->images[i].width * (u64)shape->images[i].height * 4;
}

// An audio or a video file's details, tags and cover.
function void Prog__TakeMedia(Prog_State *state, const Prog_Preview *preview)
{
    state->previewMedia = StrCopy(&state->previewArena, preview->media);
    state->previewSeconds = preview->seconds;
    state->previewFps = preview->fps;
    state->previewStart = preview->start;
    state->previewTags = preview->tags;
    for (u32 t = 0; t < Prog_AudioTagCount; ++t) state->previewTags.values[t] = StrCopy(&state->previewArena, preview->tags.values[t]);
    state->previewTags.cover = StrCopy(&state->previewArena, preview->tags.cover);
    R_TextureRelease(state->previewCover);
    state->previewCover = preview->coverPixels ? R_TextureCreateRGBA(preview->coverWidth, preview->coverHeight, preview->coverPixels) : (R_TextureHandle){0};
    if (state->previewCover.u64[0]) R_TextureSmooth(state->previewCover);
}

// A torrent's files, ticked as its download last chose them, or all of them.
function void Prog__TakeTorrent(Prog_State *state, const Prog_TorrentInfo *torrent)
{
    state->torrent.info = (Prog_TorrentInfo){ .name = StrCopy(&state->previewArena, torrent->name), .size = torrent->size, .fileCount = torrent->fileCount };
    state->torrent.info.files = ArenaPushArray(&state->previewArena, torrent->fileCount, Prog_TorrentFile);
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        state->torrent.info.files[i] = torrent->files[i];
        state->torrent.info.files[i].path = StrCopy(&state->previewArena, torrent->files[i].path);
    }
    state->torrent.skip = ArenaPushArray(&state->previewArena, torrent->fileCount, b8);
    Prog_TorrentSkip(Prog_SavedSelection(state, state->previewPath), &state->torrent.info, state->torrent.skip);
}

// The text and where its lines start and, for code, what each starts inside of; the rest of the colors come for the lines in sight as they are
// drawn. A big file's lines are counted in a job of their own.
function void Prog__TakeText(Prog_State *state, const Prog_Preview *preview, u64 size)
{
    // A big file's window goes in an arena of its own, which the next window's replaces.
    ArenaClear(&state->textWindowArena);
    Arena *arena = preview->windowed ? &state->textWindowArena : &state->previewArena;
    u32 lines = preview->lineCount;
    ++state->textVersion;
    state->previewText = StrCopy(arena, preview->text);
    state->previewAnchor = state->previewCaret = 0;
    state->previewTextFocus = false;
    state->previewLines = ArenaPushArray(arena, lines + 1, u32);
    if (preview->lines) MemCopy(state->previewLines, preview->lines, (u64)(lines + 1) * sizeof(u32));
    state->previewLineCount = lines;
    state->previewSyntax = preview->syntax;
    state->previewLineStates = preview->lineStates ? ArenaPushArrayNoZero(arena, lines + 1, u8) : NULL;
    if (preview->lineStates) MemCopy(state->previewLineStates, preview->lineStates, (u64)lines + 1);
    state->previewWindowed = preview->windowed;
    if (!preview->windowed) return;
    state->previewSize = size;
    state->previewOffset = state->previewFirstLine = 0;
    state->textReadPath = StrCopy(&state->previewArena, preview->readPath);
    Prog_RequestTextIndex(state);
}

// Shows what was read in place of what the inspector showed. The texture is made on first use and refilled after, and the last picture, kept up
// while this was read, goes unless it brought one.
function void Prog__ShowPreview(Prog_State *state, const Prog_Preview *preview, u64 size)
{
    state->previewPicture = state->previewImage = state->previewWaveform = state->previewVector = state->previewDropped = state->previewDraft = false;
    Prog_DropModel(&state->model);
    state->previewHeld = 0;
    // The last picture, kept up until now, takes no memory under what is not one.
    if (!preview->pixels) {
        R_TextureRelease(state->previewTexture);
        state->previewTexture = (R_TextureHandle){0};
    }
    state->previewOffered = preview->offered;
    state->previewCopy = StrCopy(&state->previewArena, preview->copy);
    state->previewLinks = preview->links;
    state->previewHex = preview->hex;
    if (preview->hex) {
        // Its first page, and room for the rest as they are read.
        state->hexPageCount = (state->hexSize + Prog_HexPageBytes - 1) / Prog_HexPageBytes;
        state->hexPages = ArenaPushArray(&state->previewArena, Max(state->hexPageCount, (u64)1), u8 *);
        Prog__KeepHexPage(state, 0, preview->text);
        return;
    }
    state->previewArchive = preview->archive;
    state->previewDocument = preview->document;
    state->previewArchiveTotals = preview->archiveTotals;
    state->previewArchiveCounted = preview->archiveCounted;
    Prog__TakeMedia(state, preview);
    if (preview->model.indexCount) Prog__TakeModel(state, &preview->model);
    if (preview->torrent.fileCount) Prog__TakeTorrent(state, &preview->torrent);
    Prog__TakeText(state, preview, size);
    if (!preview->pixels) return;
    Prog__KeepPicture(state, preview);
    if (!preview->pdfPages || !state->previewPicture) return;
    state->pdf.sizes = ArenaPushArray(&state->previewArena, (u64)preview->pdfPages * 2, f32);
    MemCopy(state->pdf.sizes, preview->pdfSizes, (u64)preview->pdfPages * 2 * sizeof(f32));
    state->pdf.pageCount = preview->pdfPages;
}

function b32 Prog__PreviewDone(Prog_State *state, P_Job *job)
{
    // Only the latest one is shown.
    const Prog_PreviewInput *input = job->input;
    const Prog_Preview *preview = job->result;
    if (job != state->previewJob) return false;
    u64 now = PlatformNowMicroseconds(), size = input->size;
    state->previewJob = NULL;
    state->previewTook = now - Min(state->previewSubmitted, now);
    if (!preview) return false;
    if (!input->again) {
        Prog__ShowPreview(state, preview, size);
        return true;
    }
    // One that could not be read, as while another program holds or replaces it, leaves what is shown, and so does one on a server that did not come
    // down, as when it grew too large to unasked.
    if (size && !preview->text.length && !preview->pixels && !preview->model.indexCount && !preview->torrent.fileCount) return false;
    if (!input->folder && P_IsServerPath(input->path) && !preview->copy.length) return false;
    // The item shown, read again as it changed, takes its own place: the bytes in sight, the model's turn and what is selected, while that is
    // still the same, stay.
    Prog_ModelView turned = state->model;
    u64 anchor = state->previewAnchor, caret = state->previewCaret, base = state->hexBase, selected = Max(anchor, caret);
    b32 focused = state->previewTextFocus;
    b32 same = preview->hex ? state->previewHex && selected <= size
                            : selected <= Min(state->previewText.length, preview->text.length) && !MemCompare(state->previewText.value, preview->text.value, selected);
    Prog_ClearPreview(state, state->previewPath);
    state->hexSize = size;
    R_TextureRelease(state->videoTexture);
    state->videoTexture = (R_TextureHandle){0};
    state->videoHash = 0;
    Prog_DropStrip(state);
    Prog__ShowPreview(state, preview, size);
    state->hexBase = Min(base, size);
    if (same) state->previewAnchor = anchor, state->previewCaret = caret, state->previewTextFocus = focused;
    if (turned.zoom > 0 && preview->model.indexCount) state->model.yaw = turned.yaw, state->model.pitch = turned.pitch, state->model.zoom = turned.zoom;
    return true;
}

global const Prog_JobType Prog_DraftJob = { .name = "Draft", .queue = Prog_Queue_Quick, .run = Prog__DraftRun, .done = Prog__DraftDone };
global const Prog_JobType Prog_PreviewJob = { .name = "Preview", .queue = Prog_Queue_Quick, .run = Prog__PreviewRun, .done = Prog__PreviewDone };

// Reads the item at `path` for the inspector, `size` bytes long: with `draft`, only a rough copy of its picture, all of which is asked for once this
// is there. The rest is as Prog_PreviewInput says.
function void Prog_SubmitPreviewJob(Prog_State *state, String path, b32 folder, b32 archive, u64 size, b32 again, b32 draft, b32 whole)
{
    P_Job *job = Prog_JobCreate(state, draft ? &Prog_DraftJob : &Prog_PreviewJob, Prog_PanelId(state));
    Prog_PreviewInput *input = job->input = ArenaPushStruct(&job->arena, Prog_PreviewInput);
    *input = (Prog_PreviewInput){ .path = StrCopy(&job->arena, path), .size = size, .folder = folder, .archive = archive, .hex = state->inspectorHex, .again = again, .whole = whole };
    String within = {0}, inside = {0};
    if (!folder && !archive && (P_IsServerPath(path) || (Prog_ArchiveSplit(path, &within, &inside) && inside.length))) input->progress = ArenaPushStruct(&job->arena, P_Progress);
    // Of the item shown, its bytes stay as they are until the new ones come.
    if (!again) state->hexSize = size;
    state->previewSubmitted = PlatformNowMicroseconds();
    state->previewJob = job;
    P_JobSubmit(job);
}

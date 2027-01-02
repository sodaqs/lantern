// Taking what was read of an item into the inspector, and asking for it.

// The picture shows roughly while all of it is read, which is only asked for now, so that going through a folder of photos does not read each of them
// whole.
function b32 Prog__DraftDone(Prog_State *state, P_Job *job)
{
    const Prog_PreviewInput *input = job->input;
    const Prog_Preview *draft = job->result;
    if (job != state->preview.job) return false;
    state->preview.job = NULL;
    b32 result = draft && draft->pixels;
    if (result) {
        Prog_DropModel(&state->preview.model);
        state->preview.held = 0;
        Prog__KeepPicture(state, draft);
        state->preview.draft = state->preview.picture;
    }
    Prog_SubmitPreviewJob(state, state->preview.path, false, false, input->size, input->again, false, false);
    return result;
}

// The see-through triangles as they came, to be put in order from the farthest as the view turns.
function void Prog__TakeSeeThrough(Prog_State *state, const Prog_ModelShape *shape)
{
    state->preview.model.seeIndices = ArenaPushArrayNoZero(&state->preview.model.arena, Max(state->preview.model.seeTriangles, (u64)1) * 3, u32);
    state->preview.model.seeMiddles = ArenaPushArrayNoZero(&state->preview.model.arena, Max(state->preview.model.seeTriangles, (u64)1) * 3, f32);
    for (u32 i = 0, at = 0; i < shape->partCount; ++i) {
        const Prog_MeshPart *part = &shape->parts[i];
        if (!part->blend) continue;
        for (u64 t = 0; t < part->count / 3; ++t, ++at) {
            const u32 *corner = shape->indices + part->first + t * 3;
            MemCopy(state->preview.model.seeIndices + (u64)at * 3, corner, 12);
            for (u32 k = 0; k < 3; ++k) {
                state->preview.model.seeMiddles[(u64)at * 3 + k] = (shape->positions[(u64)corner[0] * 3 + k] + shape->positions[(u64)corner[1] * 3 + k] +
                                                            shape->positions[(u64)corner[2] * 3 + k]) / 3;
            }
        }
    }
}

function void Prog__TakeModel(Prog_State *state, const Prog_ModelShape *shape)
{
    // A new model starts from the view the fixed previews had: turned 30 degrees and tipped 20.
    state->preview.model.yaw = 0.5235988f, state->preview.model.pitch = 0.3490659f, state->preview.model.zoom = 1;
    state->preview.model.shownZoom = 0;
    state->preview.model.mesh = R_MeshCreate(shape->positions, shape->uvs, shape->colors, shape->vertexCount, shape->indices, shape->indexCount);
    state->preview.model.images = ArenaPushArray(&state->preview.model.arena, Max(shape->imageCount, 1u), R_TextureHandle);
    state->preview.model.imageCount = shape->imageCount;
    for (u32 i = 0; i < shape->imageCount; ++i) {
        state->preview.model.images[i] = R_TextureCreateRGBA(shape->images[i].width, shape->images[i].height, shape->images[i].pixels);
        R_TextureSmooth(state->preview.model.images[i]);
    }
    state->preview.model.parts = ArenaPushArray(&state->preview.model.arena, Max(shape->partCount, 1u), R_MeshPart);
    state->preview.model.partCount = shape->partCount;
    state->preview.model.seeTriangles = 0;
    for (u32 i = 0; i < shape->partCount; ++i) {
        const Prog_MeshPart *part = &shape->parts[i];
        u32 c = part->color;
        state->preview.model.parts[i] = (R_MeshPart){ .first = part->first, .count = part->count, .blend = part->blend,
                                              .color = { (f32)(c & 0xFF) / 255, (f32)((c >> 8) & 0xFF) / 255, (f32)((c >> 16) & 0xFF) / 255,
                                                         part->blend ? (f32)(c >> 24) / 255 : 1 } };
        if (part->image < shape->imageCount) state->preview.model.parts[i].texture = state->preview.model.images[part->image];
        if (part->blend) state->preview.model.seeTriangles += part->count / 3;
    }
    Prog__TakeSeeThrough(state, shape);
    MemCopy(state->preview.model.center, shape->center, sizeof(state->preview.model.center));
    state->preview.model.radius = shape->radius;
    state->preview.model.zUp = shape->zUp;
    state->preview.model.stale = true;
    state->preview.held += (u64)shape->vertexCount * 24 + shape->indexCount * sizeof(u32) + state->preview.model.seeTriangles * 24;
    for (u32 i = 0; i < shape->imageCount; ++i) state->preview.held += (u64)shape->images[i].width * (u64)shape->images[i].height * 4;
}

// An audio or a video file's details, tags and cover.
function void Prog__TakeMedia(Prog_State *state, const Prog_Preview *preview)
{
    state->preview.media = StrCopy(&state->preview.arena, preview->media);
    state->preview.seconds = preview->seconds;
    state->preview.fps = preview->fps;
    state->preview.start = preview->start;
    state->preview.tags = preview->tags;
    for (u32 t = 0; t < Prog_AudioTagCount; ++t) state->preview.tags.values[t] = StrCopy(&state->preview.arena, preview->tags.values[t]);
    state->preview.tags.cover = StrCopy(&state->preview.arena, preview->tags.cover);
    R_TextureRelease(state->preview.cover);
    state->preview.cover = preview->coverPixels ? R_TextureCreateRGBA(preview->coverWidth, preview->coverHeight, preview->coverPixels) : (R_TextureHandle){0};
    if (state->preview.cover.u64[0]) R_TextureSmooth(state->preview.cover);
}

// A torrent's files, ticked as its download last chose them, or all of them.
function void Prog__TakeTorrent(Prog_State *state, const Prog_TorrentInfo *torrent)
{
    state->torrent.info = (Prog_TorrentInfo){ .name = StrCopy(&state->preview.arena, torrent->name), .size = torrent->size, .fileCount = torrent->fileCount };
    state->torrent.info.files = ArenaPushArray(&state->preview.arena, torrent->fileCount, Prog_TorrentFile);
    for (u32 i = 0; i < torrent->fileCount; ++i) {
        state->torrent.info.files[i] = torrent->files[i];
        state->torrent.info.files[i].path = StrCopy(&state->preview.arena, torrent->files[i].path);
    }
    state->torrent.skip = ArenaPushArray(&state->preview.arena, torrent->fileCount, b8);
    Prog_TorrentSkip(Prog_SavedSelection(state, state->preview.path), &state->torrent.info, state->torrent.skip);
}

// The text and where its lines start and, for code, what each starts inside of; the rest of the colors come for the lines in sight as they are
// drawn. A big file's lines are counted in a job of their own.
function void Prog__TakeText(Prog_State *state, const Prog_Preview *preview, u64 size)
{
    // A big file's window goes in an arena of its own, which the next window's replaces.
    ArenaClear(&state->preview.textWindowArena);
    Arena *arena = preview->windowed ? &state->preview.textWindowArena : &state->preview.arena;
    u32 lines = preview->lineCount;
    ++state->inspector.textVersion;
    state->preview.text = StrCopy(arena, preview->text);
    state->preview.anchor = state->preview.caret = 0;
    state->preview.textFocus = false;
    state->preview.lines = ArenaPushArray(arena, lines + 1, u32);
    if (preview->lines) MemCopy(state->preview.lines, preview->lines, (u64)(lines + 1) * sizeof(u32));
    state->preview.lineCount = lines;
    state->preview.syntax = preview->syntax;
    state->preview.lineStates = preview->lineStates ? ArenaPushArrayNoZero(arena, lines + 1, u8) : NULL;
    if (preview->lineStates) MemCopy(state->preview.lineStates, preview->lineStates, (u64)lines + 1);
    state->preview.windowed = preview->windowed;
    if (!preview->windowed) return;
    state->preview.size = size;
    state->preview.offset = state->preview.firstLine = 0;
    state->preview.textReadPath = StrCopy(&state->preview.arena, preview->readPath);
    Prog_RequestTextIndex(state);
}

// Shows what was read in place of what the inspector showed. The texture is made on first use and refilled after, and the last picture, kept up
// while this was read, goes unless it brought one.
function void Prog__ShowPreview(Prog_State *state, const Prog_Preview *preview, u64 size)
{
    state->preview.picture = state->preview.image = state->preview.waveform = state->preview.vector = state->preview.dropped = state->preview.draft = false;
    Prog_DropModel(&state->preview.model);
    state->preview.held = 0;
    // The last picture, kept up until now, takes no memory under what is not one.
    if (!preview->pixels) {
        R_TextureRelease(state->preview.texture);
        state->preview.texture = (R_TextureHandle){0};
    }
    state->preview.offered = preview->offered;
    state->preview.copy = StrCopy(&state->preview.arena, preview->copy);
    state->preview.links = preview->links;
    state->preview.hex = preview->hex;
    if (preview->hex) {
        // Its first page, and room for the rest as they are read.
        state->preview.hexPageCount = (state->preview.hexSize + Prog_HexPageBytes - 1) / Prog_HexPageBytes;
        state->preview.hexPages = ArenaPushArray(&state->preview.arena, Max(state->preview.hexPageCount, (u64)1), u8 *);
        Prog__KeepHexPage(state, 0, preview->text);
        return;
    }
    state->preview.archive = preview->archive;
    state->preview.document = preview->document;
    state->preview.archiveTotals = preview->archiveTotals;
    state->preview.archiveCounted = preview->archiveCounted;
    Prog__TakeMedia(state, preview);
    if (preview->model.indexCount) Prog__TakeModel(state, &preview->model);
    if (preview->torrent.fileCount) Prog__TakeTorrent(state, &preview->torrent);
    Prog__TakeText(state, preview, size);
    if (!preview->pixels) return;
    Prog__KeepPicture(state, preview);
    if (!preview->pdfPages || !state->preview.picture) return;
    state->preview.pdf.sizes = ArenaPushArray(&state->preview.arena, (u64)preview->pdfPages * 2, f32);
    MemCopy(state->preview.pdf.sizes, preview->pdfSizes, (u64)preview->pdfPages * 2 * sizeof(f32));
    state->preview.pdf.pageCount = preview->pdfPages;
}

function b32 Prog__PreviewDone(Prog_State *state, P_Job *job)
{
    // Only the latest one is shown.
    const Prog_PreviewInput *input = job->input;
    const Prog_Preview *preview = job->result;
    if (job != state->preview.job) return false;
    u64 now = PlatformNowMicroseconds(), size = input->size;
    state->preview.job = NULL;
    state->preview.took = now - Min(state->preview.submitted, now);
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
    Prog_ModelView turned = state->preview.model;
    u64 anchor = state->preview.anchor, caret = state->preview.caret, base = state->preview.hexBase, selected = Max(anchor, caret);
    b32 focused = state->preview.textFocus;
    b32 same = preview->hex ? state->preview.hex && selected <= size
                            : selected <= Min(state->preview.text.length, preview->text.length) && !MemCompare(state->preview.text.value, preview->text.value, selected);
    Prog_ClearPreview(state, state->preview.path);
    state->preview.hexSize = size;
    R_TextureRelease(state->player.videoTexture);
    state->player.videoTexture = (R_TextureHandle){0};
    state->player.videoHash = 0;
    Prog_DropStrip(state);
    Prog__ShowPreview(state, preview, size);
    state->preview.hexBase = Min(base, size);
    if (same) state->preview.anchor = anchor, state->preview.caret = caret, state->preview.textFocus = focused;
    if (turned.zoom > 0 && preview->model.indexCount) state->preview.model.yaw = turned.yaw, state->preview.model.pitch = turned.pitch, state->preview.model.zoom = turned.zoom;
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
    *input = (Prog_PreviewInput){ .path = StrCopy(&job->arena, path), .size = size, .folder = folder, .archive = archive, .hex = state->inspector.hex, .again = again, .whole = whole };
    String within = {0}, inside = {0};
    if (!folder && !archive && (P_IsServerPath(path) || (Prog_ArchiveSplit(path, &within, &inside) && inside.length))) input->progress = ArenaPushStruct(&job->arena, P_Progress);
    // Of the item shown, its bytes stay as they are until the new ones come.
    if (!again) state->preview.hexSize = size;
    state->preview.submitted = PlatformNowMicroseconds();
    state->preview.job = job;
    P_JobSubmit(job);
}

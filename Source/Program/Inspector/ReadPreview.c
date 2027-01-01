// Reading what the inspector shows of an item, on a worker.

// The most items of an archive the inspector lists.
#define Prog_PreviewArchiveItems 50000

// A rough copy of a large picture.
function void Prog__DraftRun(P_Job *job)
{
    const Prog_PreviewInput *input = job->input;
    Prog_Preview *result = job->result = ArenaPushStruct(&job->arena, Prog_Preview);
    P_Image image = {0};
    i32 width = 0, height = 0;
    if (!P_IsCancelled(&job->cancelToken) && P_LoadImageDraft(&job->arena, input->path, Prog_DraftSide, &image, &width, &height)) {
        // One of another shape, as a thumbnail turned upright of a photo saved on its side, would jump as the picture comes.
        i64 apart = (i64)image.width * height - (i64)image.height * width;
        if ((apart < 0 ? -apart : apart) <= Max(width, height)) {
            *result = (Prog_Preview){ .pixels = image.pixels, .width = image.width, .height = image.height, .sourceWidth = width, .sourceHeight = height, .image = true };
        }
    }
}

function void Prog__PreviewPicture(Prog_Preview *result, P_Image image)
{
    result->pixels = image.pixels;
    result->width = image.width;
    result->height = image.height;
    result->image = true;
}

function void Prog__PreviewIcon(Arena *arena, Prog_Preview *result, P_Image icon)
{
    result->pixels = Prog_ResizeIcon(arena, icon, Prog_PreviewSize);
    result->width = result->height = Prog_PreviewSize;
}

// Where a file that is not on the disk itself is read from: one inside an archive from its copy taken out, but for one too large to be worth it,
// and one on a server from its copy brought down, but for one too large to be without asking, unless it is there already. Empty for any other.
function String Prog__PreviewCopy(P_Job *job, Prog_Preview *result)
{
    const Prog_PreviewInput *input = job->input;
    if (input->folder) return (String){0};
    if (!P_IsServerPath(input->path)) {
        return input->size <= Prog_ArchivePreviewBytes ? Prog_ArchiveCopy(&job->arena, input->path, input->progress, &job->cancelToken) : (String){0};
    }
    b32 fetch = input->whole || input->size <= Prog_ServerPreviewBytes;
    result->copy = Prog_ServerCopy(&job->arena, input->path, fetch, input->progress, &job->cancelToken);
    result->offered = !result->copy.length && !fetch;
    return result->copy;
}

// An audio or a video file's details; and an audio file's tags to edit, where FFmpeg writes them whole, and its cover, drawn for the inspector
// beside its name.
function void Prog__PreviewMedia(P_Job *job, String path, b32 audio, Prog_Preview *result)
{
    result->media = Prog_MediaDetails(&job->arena, path, &job->cancelToken, &result->seconds, &result->fps, &result->start);
    if (!audio || !Prog_AudioTagsWritable(path) || !Prog_ReadAudioTags(&job->arena, path, &job->cancelToken, &result->tags)) return;
    P_Image cover = {0};
    i32 width = 0, height = 0;
    if (!result->tags.cover.length || P_IsCancelled(&job->cancelToken)) return;
    if (Prog_AudioCover(&job->arena, path, &job->cancelToken, Prog_CoverSide, &cover, &width, &height)) {
        result->coverPixels = cover.pixels, result->coverWidth = cover.width, result->coverHeight = cover.height;
    }
}

// What the item at `path` holds: a 3D model's mesh, else text where the start of the file reads as text, else the system's picture of it. With the
// inspector set to hex, every file's bytes.
function void Prog__PreviewContents(P_Job *job, String path, Prog_Preview *result)
{
    const Prog_PreviewInput *input = job->input;
    String start = {0}, torrent = {0};
    P_Image image = {0};
    P_FileArray items = {0};
    b32 file = !input->hex && !input->folder && !input->archive, audio = file && Prog_IsAudio(path), video = file && Prog_IsVideo(path);
    b32 model = file && Prog_ModelMesh(&job->arena, path, input->size, &job->cancelToken, &result->model);
    if (audio || video) Prog__PreviewMedia(job, path, audio, result);
    if (input->archive) {
        // Counted up to the same limit as a listing; short of it, that is all there is.
        if (!P_IsCancelled(&job->cancelToken)) {
            P_ListArchive(&job->arena, path, Prog_PreviewArchiveItems, &job->cancelToken, &items);
            result->archiveTotals = Prog_ArchiveTotals(&items);
            result->archiveTotals.complete = items.header.count < Prog_PreviewArchiveItems;
            result->archiveCounted = true;
        }
    } else if (input->hex && !input->folder) {
        result->hex = P_ReadFileStart(&job->arena, path, Prog_HexPageBytes, &result->text);
    } else if (!input->folder && Prog_IsArchive(path) && P_ListArchive(&job->arena, path, Prog_PreviewArchiveItems, &job->cancelToken, &items)) {
        result->text = Prog_ArchiveListing(&job->arena, &items, items.header.count >= Prog_PreviewArchiveItems);
        result->archive = true;
    } else if (model) {
        // Before the text, which OBJ and glTF files read as; the mesh goes to the GPU when it arrives.
    } else if (!input->folder && path.length >= 4 && Prog_EqualFolded(StrFrom(path, path.length - 4), S(".pdf")) && !P_IsCancelled(&job->cancelToken) &&
               P_LoadImageFile(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        // Its first page, before the text, which a PDF of plain ASCII would read as, and the sizes of all of them, to scroll through.
        result->pdfPages = P_PdfPages(&job->arena, path, Prog_MaxPdfPages, &result->pdfSizes);
        Prog__PreviewPicture(result, image);
    } else if (audio && !P_IsCancelled(&job->cancelToken) && Prog_MediaWaveform(&job->arena, path, &job->cancelToken, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        Prog__PreviewPicture(result, image);
    } else if (!input->folder && !input->hex && Prog_IsTorrent(path) && P_ReadFile(&job->arena, path, &torrent) && Prog_ReadTorrent(&job->arena, torrent, &result->torrent)) {
        // Its files to choose from, which its bencoded bytes would show as a jumble.
    } else if (video && !P_IsCancelled(&job->cancelToken) && Prog_MediaFrame(&job->arena, path, result->seconds, &job->cancelToken, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        Prog__PreviewPicture(result, image);
    } else if (!input->folder && Prog_IsBlp(path) && Prog_LoadBlp(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        // A game's texture, which the system's pictures do not read.
        Prog__PreviewPicture(result, image);
    } else if (!input->folder && Prog_IsSvg(path) && !P_IsCancelled(&job->cancelToken) &&
               P_LoadImageFile(&job->arena, path, Prog_PreviewSvgSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        // Drawn, before the text its XML would read as.
        Prog__PreviewPicture(result, image);
    } else if (!input->folder && Prog_IsOffice(path) && (result->text = Prog_OfficeText(&job->arena, path, input->size)).length) {
        // A Word document's or a spreadsheet's text, which its zip of XML would otherwise show as bytes. Word's prose wraps; a spreadsheet's
        // columns stay lined up.
        result->document = Prog_EqualFolded(StrFrom(path, path.length - 5), S(".docx")) || Prog_EqualFolded(StrFrom(path, path.length - 5), S(".docm"));
    } else if (!input->folder && P_ReadFileStart(&job->arena, path, Prog_PreviewBytes, &start) && Prog_LooksLikeText(start)) {
        // Whole where it fits, else its first window.
        result->text = start;
        result->readPath = path;
        String more = {0};
        if (input->size > start.length && P_ReadFileStart(&job->arena, path, Prog_TextWindow, &more) && more.length > start.length) {
            result->windowed = input->size > more.length;
            result->text = Prog_WholeLines(more, !result->windowed);
        }
    } else if (!input->folder && !P_IsCancelled(&job->cancelToken) &&
               P_LoadImageFile(&job->arena, path, Prog_PreviewImageSide, &image, &result->sourceWidth, &result->sourceHeight)) {
        Prog__PreviewPicture(result, image);
    } else if (!P_IsCancelled(&job->cancelToken)) {
        // A file without a picture of its own, such as a program or an archive, shows its bytes.
        Scratch scratch = GetScratchEx(&job->arena);
        b32 hex = !input->folder && !P_LoadFileThumbnail(scratch.arena, path, P_FileKind_File, Prog_PreviewSize, true, &job->cancelToken, &image);
        if (hex) {
            result->text = start;
            result->hex = true;
        } else if (image.pixels || P_LoadFileThumbnail(scratch.arena, path, input->folder ? P_FileKind_Directory : P_FileKind_File, Prog_PreviewSize, false, &job->cancelToken, &image)) {
            Prog__PreviewIcon(&job->arena, result, image);
        }
        ReleaseScratch(scratch);
    }
}

function void Prog__PreviewRun(P_Job *job)
{
    const Prog_PreviewInput *input = job->input;
    Prog_Preview *result = job->result = ArenaPushStruct(&job->arena, Prog_Preview);
    String copy = Prog__PreviewCopy(job, result), path = copy.length ? copy : input->path;
    // One that is not here shows as its type's icon beside its details, rather than what reading it would find.
    if (!input->folder && !copy.length && P_IsServerPath(input->path)) {
        P_Image icon = {0};
        Scratch scratch = GetScratchEx(&job->arena);
        if (P_LoadFileThumbnail(scratch.arena, input->path, P_FileKind_File, Prog_PreviewSize, false, &job->cancelToken, &icon)) Prog__PreviewIcon(&job->arena, result, icon);
        ReleaseScratch(scratch);
        return;
    }
    // A folder's count is its subfolders' on Linux, not names it has.
    if (!input->folder && !input->archive && !copy.length) result->links = P_FileLinkCount(path);
    Prog__PreviewContents(job, path, result);
    // Where its lines start and, for code, what each starts inside of, here rather than as it is shown.
    if (result->text.length && !result->hex) {
        result->syntax = (u8)(result->archive ? Prog_Syntax_None : Prog_SyntaxForPath(input->path));
        result->lineCount = Prog_TextLines(&job->arena, result->text, (Prog_Syntax)result->syntax, 0, &result->lines, &result->lineStates);
    }
}

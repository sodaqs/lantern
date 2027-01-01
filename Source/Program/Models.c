// The icon views' picture of the model at `path`, `size` squared, drawn in software on the thumbnail job's thread; NULL when it is no model,
// too large or has nothing to draw.
function u32 *Prog_ModelThumbnail(Arena *arena, String path, i32 size, const P_CancelToken *cancel)
{
    Prog_ModelKind kind = Prog_ModelKindOf(path);
    if (!kind) return NULL;
    Scratch scratch = GetScratchEx(arena);
    String data = {0};
    Prog_Mesh mesh = { .imageSide = Prog_ModelThumbnailImageSide };
    Prog_ModelShape shape = {0};
    u32 *result = NULL;
    // One byte past the most read, to tell a file that is too large from one that fits.
    if (P_ReadFileStart(scratch.arena, path, Prog_ModelMaxBytes + 1, &data) && data.length && data.length <= Prog_ModelMaxBytes && !P_IsCancelled(cancel) &&
        Prog_ReadModel(scratch.arena, kind, path, data, cancel, &mesh) && Prog__ModelShape(scratch.arena, &mesh, &shape)) {
        result = Prog_DrawMesh(arena, &shape, size, cancel);
    }
    ReleaseScratch(scratch);
    return result;
}

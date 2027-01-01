// Which files are 3D models, and the reader each kind has.

function Prog_ModelKind Prog_ModelKindOf(String path)
{
    local_persist const String extensions[Prog_ModelKind_Count] = { {0}, SInit(".obj"), SInit(".stl"), SInit(".ply"), SInit(".gltf"), SInit(".glb"), SInit(".fbx"), SInit(".blend"), SInit(".usd"), SInit(".usdc"), SInit(".usdz"), SInit(".usda"), SInit(".dae"), SInit(".3mf"), SInit(".3ds") };
    // Blender's backups, "scene.blend1" and on, are .blend files too.
    String backup = path;
    while (backup.length > 6 && backup.value[backup.length - 1] >= '0' && backup.value[backup.length - 1] <= '9') --backup.length;
    if (backup.length < path.length && Prog__EqualFolded(StrFrom(backup, backup.length - 6), S(".blend"))) return Prog_ModelKind_Blend;
    for (u32 i = 1; i < Prog_ModelKind_Count; ++i) {
        String tail = path.length >= extensions[i].length ? StrFrom(path, path.length - extensions[i].length) : (String){0};
        if (Prog__EqualFolded(tail, extensions[i])) return (Prog_ModelKind)i;
    }
    return Prog_ModelKind_None;
}

function b32 Prog_IsModel(String path) { return Prog_ModelKindOf(path) != Prog_ModelKind_None; }

function b32 Prog__ReadModelKind(Arena *arena, Prog_ModelKind kind, String path, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    switch (kind) {
        case Prog_ModelKind_Obj: return Prog__ReadObj(arena, data, cancel, mesh);
        case Prog_ModelKind_Stl: return Prog__ReadStl(arena, data, cancel, mesh);
        case Prog_ModelKind_Ply: return Prog__ReadPly(arena, data, cancel, mesh);
        case Prog_ModelKind_Gltf: return Prog__ReadGltf(arena, path, data, false, cancel, mesh);
        case Prog_ModelKind_Glb: return Prog__ReadGltf(arena, path, data, true, cancel, mesh);
        case Prog_ModelKind_Fbx: return Prog__ReadFbx(arena, data, cancel, mesh);
        case Prog_ModelKind_Blend: return Prog__ReadBlend(arena, data, cancel, mesh);
        // A .usd may be binary or text, which its first bytes tell.
        case Prog_ModelKind_Usd:
        case Prog_ModelKind_Usdc:
        case Prog_ModelKind_Usda:
        case Prog_ModelKind_Usdz: return Prog__ReadUsd(arena, path, data, cancel, mesh);
        case Prog_ModelKind_Dae: return Prog__ReadCollada(arena, data, cancel, mesh);
        case Prog_ModelKind_3mf: return Prog__Read3mf(arena, data, cancel, mesh);
        case Prog_ModelKind_3ds: return Prog__Read3ds(arena, data, cancel, mesh);
        default: return false;
    }
}

typedef struct Prog__ModelRead {
    Arena *arena;
    Prog_ModelKind kind;
    String path, data;
    const P_CancelToken *cancel;
    Prog_Mesh *mesh;
    Prog__Pictures pictures;
    b32 result;
} Prog__ModelRead;

// Lane 0 reads the model, then helps with the pictures; the others decode the pictures it queues as it finds them.
function void Prog__ModelReadLane(void *user, u32 lane)
{
    Prog__ModelRead *read = user;
    Prog__Pictures *pictures = &read->pictures;
    if (lane == 0) {
        read->result = Prog__ReadModelKind(read->arena, read->kind, read->path, read->data, read->cancel, read->mesh);
        P_MutexLock(&pictures->mutex);
        pictures->closed = true;
        P_ConditionBroadcast(&pictures->wake);
        P_MutexUnlock(&pictures->mutex);
    }
    for (;;) {
        P_MutexLock(&pictures->mutex);
        while (pictures->next >= pictures->count && !pictures->closed) P_ConditionWait(&pictures->wake, &pictures->mutex);
        u32 at = pictures->next < pictures->count ? pictures->next++ : UINT32_MAX;
        P_MutexUnlock(&pictures->mutex);
        if (at == UINT32_MAX) break;
        Prog__Picture *picture = &pictures->list[at];
        Prog__DecodeImage(&picture->arena, read->path, read->mesh->imageSide, picture->name, picture->bytes, &picture->image);
    }
}

function b32 Prog_ReadModel(Arena *arena, Prog_ModelKind kind, String path, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    mesh->path = path;
    Prog__ModelRead read = { .arena = arena, .kind = kind, .path = path, .data = data, .cancel = cancel, .mesh = mesh };
    if (!mesh->imageSide || !P_MutexInit(&read.pictures.mutex)) return Prog__ReadModelKind(arena, kind, path, data, cancel, mesh);
    if (!P_ConditionInit(&read.pictures.wake)) {
        P_MutexRelease(&read.pictures.mutex);
        return Prog__ReadModelKind(arena, kind, path, data, cancel, mesh);
    }
    mesh->pictures = &read.pictures;
    P_RunLanes(4, Prog__ModelReadLane, &read);
    mesh->pictures = NULL;
    P_ConditionRelease(&read.pictures.wake);
    P_MutexRelease(&read.pictures.mutex);
    // The decoded pictures, copied out of their lanes' arenas.
    for (u32 i = 0; i < read.pictures.count && i < mesh->images.header.count; ++i) {
        Prog__Picture *picture = &read.pictures.list[i];
        P_Image from = picture->image;
        if (from.pixels) {
            u64 count = (u64)from.width * (u64)from.height;
            mesh->images.v[i] = (P_Image){ ArenaPushArrayNoZero(arena, Max(count, (u64)1), u32), from.width, from.height };
            MemCopy(mesh->images.v[i].pixels, from.pixels, count * 4);
        }
        ArenaRelease(&picture->arena);
    }
    return read.result;
}

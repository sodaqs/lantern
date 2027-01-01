// OBJ: "v x y z" lines, with an "r g b" color after them as some programs write, "vt u v" texture coordinates and "f a b c ..." polygons,
// whose corners may carry texture and normal indices after slashes and count from the end when negative. Each corner's vertex and
// texture coordinate together make one vertex of the mesh. "usemtl" picks a material of the .mtl files "mtllib" names, whose "Kd" color
// or "map_Kd" picture its faces are drawn in.

function Prog__Corners Prog__CornersMake(Arena *arena, u64 points, u64 corners)
{
    Prog__Corners result = { ArenaPushArrayNoZero(arena, Max(points, (u64)1), u32), ArenaPushArrayNoZero(arena, Max(corners, (u64)1), u32),
                             ArenaPushArrayNoZero(arena, Max(corners, (u64)1), u32), ArenaPushArrayNoZero(arena, Max(corners, (u64)1), Prog__MeshCorner), 0, corners };
    for (u64 i = 0; i < points; ++i) result.first[i] = UINT32_MAX;
    return result;
}

// The vertex made for `key`, whose point is in range, or UINT32_MAX when there is none yet.
function u32 Prog__CornersFind(const Prog__Corners *corners, Prog__MeshCorner key)
{
    for (u32 at = corners->first[key.point]; at != UINT32_MAX; at = corners->next[at]) {
        if (MemCompare(&corners->keys[at], &key, sizeof(key)) == 0) return corners->vertex[at];
    }
    return UINT32_MAX;
}

function void Prog__CornersAdd(Prog__Corners *corners, Prog__MeshCorner key, u32 vertex)
{
    if (corners->count >= corners->capacity) return;
    u64 at = corners->count++;
    corners->keys[at] = key;
    corners->vertex[at] = vertex;
    corners->next[at] = corners->first[key.point];
    corners->first[key.point] = (u32)at;
}

typedef struct Prog__ObjMaterial { String name; u32 color, image; f32 alpha; } Prog__ObjMaterial;
typedef struct Prog__ArrayObjMaterial { ArrayHeader header; Prog__ObjMaterial *v; } Prog__ArrayObjMaterial;

// The next word on the line at *at, spaces and tabs between words.
function String Prog__Word(const char **at, const char *end)
{
    const char *p = *at;
    while (p < end && Prog__IsSpace(*p)) ++p;
    const char *start = p;
    while (p < end && !Prog__IsSpace(*p) && *p != '\n') ++p;
    *at = p;
    return StrMake(start, (u64)(p - start));
}

// The rest of the line at *at, without its trailing spaces.
function String Prog__LineRest(const char **at, const char *end)
{
    const char *p = *at;
    while (p < end && Prog__IsSpace(*p)) ++p;
    const char *start = p;
    while (p < end && *p != '\n') ++p;
    *at = p;
    const char *last = p;
    while (last > start && Prog__IsSpace(last[-1])) --last;
    return StrMake(start, (u64)(last - start));
}

// The materials of the .mtl file `name`, next to the model.
function void Prog__ReadMtl(Arena *arena, Prog_Mesh *mesh, String name, Prog__ArrayObjMaterial *materials)
{
    String data = {0};
    if (!P_ReadFileStart(arena, Prog_JoinPath(arena, Prog_ParentPath(mesh->path), name), Megabytes(16), &data)) return;
    const char *p = data.value, *end = data.value + data.length;
    Prog__ObjMaterial *material = NULL;
    while (p < end) {
        String word = Prog__Word(&p, end);
        if (StrIsEqual(word, S("newmtl"))) {
            ArrayPush(arena, *materials, ((Prog__ObjMaterial){ .name = Prog__LineRest(&p, end), .image = UINT32_MAX, .alpha = 1 }));
            material = &materials->v[materials->header.count - 1];
        } else if (material && StrIsEqual(word, S("Kd"))) {
            f64 rgb[3] = { 1, 1, 1 };
            for (u32 k = 0; k < 3; ++k) Prog__Number(&p, end, &rgb[k]);
            material->color = Prog__LinearColor((f32)rgb[0], (f32)rgb[1], (f32)rgb[2], 1);
        } else if (material && (StrIsEqual(word, S("d")) || StrIsEqual(word, S("Tr")))) {
            f64 value = 1;
            if (Prog__Number(&p, end, &value)) material->alpha = (f32)(word.length == 1 ? value : 1 - value);
        } else if (material && StrIsEqual(word, S("map_Kd"))) {
            // Options such as "-s 1 1 1" come before the file, which is the rest of the line after them.
            String rest = Prog__LineRest(&p, end);
            while (rest.length && rest.value[0] == '-') {
                const char *q = rest.value, *stop = rest.value + rest.length;
                String option = Prog__Word(&q, stop);
                f64 value;
                for (u32 k = 0; k < 3 && !StrIsEqual(option, S("-clamp")) && !StrIsEqual(option, S("-blendu")) && !StrIsEqual(option, S("-blendv")) && Prog__Number(&q, stop, &value); ++k) {}
                if (StrIsEqual(option, S("-clamp")) || StrIsEqual(option, S("-blendu")) || StrIsEqual(option, S("-blendv")) || StrIsEqual(option, S("-imfchan"))) Prog__Word(&q, stop);
                while (q < stop && Prog__IsSpace(*q)) ++q;
                rest = StrMake(q, (u64)(stop - q));
            }
            material->image = Prog__MeshImage(arena, mesh, rest, (String){0});
        }
        while (p < end && *p != '\n') ++p;
        if (p < end) ++p;
    }
}

// The index at *at as written, counting from 1, or back from the end when negative; false when there is none.
function b32 Prog__ObjIndex(const char **at, const char *end, i64 *index)
{
    const char *p = *at;
    b32 negative = p < end && *p == '-';
    if (negative) ++p;
    const char *digits = p;
    i64 value = 0;
    for (; p < end && (u8)(*p - '0') < 10; ++p) if (value < (INT64_C(1) << 40)) value = value * 10 + (*p - '0');
    *at = p;
    *index = negative ? -value : value;
    return p != digits;
}

// A written index among the `count` so far, from 0; -1 when it is out of range.
function i64 Prog__ObjResolve(i64 written, i64 count)
{
    i64 result = written < 0 ? count + written : written - 1;
    return written != 0 && result >= 0 && result < count ? result : -1;
}

// A face as one lane read it: its corners' written point and texture indices, and how many points and texture coordinates its lane had
// read before it, which the indices that count back from the end count from.
typedef struct Prog__ObjFace { u64 firstCorner; u32 cornerCount, points, textures; } Prog__ObjFace;
typedef struct Prog__ObjCorner { i64 point, texture; b32 textured; } Prog__ObjCorner;

// A line that changes the material, the object or the material files, in the order the faces come in.
typedef enum Prog__ObjEventKind { Prog__ObjMtllib, Prog__ObjObject, Prog__ObjUsemtl } Prog__ObjEventKind;
typedef struct Prog__ObjEvent { Prog__ObjEventKind kind; String rest; u64 face; } Prog__ObjEvent;

typedef struct Prog__ObjChunk {
    const char *from, *to;
    Arena arena;
    Prog_ArrayF32 points, texcoords;
    struct { ArrayHeader header; u64 *v; } colorPoints;  // the points with colors, in the chunk's count, and their colors
    Prog_ArrayU32 colors;
    struct { ArrayHeader header; Prog__ObjFace *v; } faces;
    struct { ArrayHeader header; Prog__ObjCorner *v; } corners;
    struct { ArrayHeader header; Prog__ObjEvent *v; } events;
    b32 cancelled;
} Prog__ObjChunk;

typedef struct Prog__ObjWork {
    Prog__ObjChunk *chunks;
    const P_CancelToken *cancel;
} Prog__ObjWork;

// A lane's lines, read without what the lines before them hold.
function void Prog__ObjLane(void *user, u32 lane)
{
    Prog__ObjWork *work = user;
    Prog__ObjChunk *chunk = &work->chunks[lane];
    Arena *arena = &chunk->arena;
    const char *p = chunk->from, *end = chunk->to;
    for (u64 line = 1; p < end; ++line) {
        if ((line & 0xFFFF) == 0 && P_IsCancelled(work->cancel)) {
            chunk->cancelled = true;
            return;
        }
        while (p < end && Prog__IsSpace(*p)) ++p;
        b32 spaced = end - p > 1 && (p[1] == ' ' || p[1] == '\t');
        if (spaced && p[0] == 'v') {
            p += 2;
            f64 xyz[3] = {0}, rgb[3] = {0};
            for (u32 i = 0; i < 3; ++i) Prog__Number(&p, end, &xyz[i]);
            f32 *v = ArrayAdd(arena, chunk->points, 3);
            v[0] = (f32)xyz[0];
            v[1] = (f32)xyz[1];
            v[2] = (f32)xyz[2];
            if (Prog__Number(&p, end, &rgb[0]) && Prog__Number(&p, end, &rgb[1]) && Prog__Number(&p, end, &rgb[2])) {
                u32 color = 0xFF000000u;
                for (u32 k = 0; k < 3; ++k) color |= (u32)(MinF32(MaxF32((f32)rgb[k], 0), 1) * 255 + 0.5f) << (k * 8);
                ArrayPush(arena, chunk->colorPoints, chunk->points.header.count / 3 - 1);
                ArrayPush(arena, chunk->colors, color);
            }
        } else if (end - p > 2 && p[0] == 'v' && p[1] == 't' && (p[2] == ' ' || p[2] == '\t')) {
            p += 3;
            f64 uv[2] = {0};
            for (u32 i = 0; i < 2; ++i) Prog__Number(&p, end, &uv[i]);
            f32 *t = ArrayAdd(arena, chunk->texcoords, 2);
            t[0] = (f32)uv[0];
            t[1] = 1 - (f32)uv[1];
        } else if (spaced && p[0] == 'f') {
            p += 2;
            Prog__ObjFace face = { chunk->corners.header.count, 0, (u32)(chunk->points.header.count / 3), (u32)(chunk->texcoords.header.count / 2) };
            for (;;) {
                while (p < end && Prog__IsSpace(*p)) ++p;
                Prog__ObjCorner corner = {0};
                if (!Prog__ObjIndex(&p, end, &corner.point)) break;
                if (p < end && *p == '/') ++p, corner.textured = Prog__ObjIndex(&p, end, &corner.texture);
                while (p < end && !Prog__IsSpace(*p) && *p != '\n') ++p;
                ArrayPush(arena, chunk->corners, corner);
                ++face.cornerCount;
            }
            ArrayPush(arena, chunk->faces, face);
        } else if (end - p > 6 && MemCompare(p, "mtllib", 6) == 0 && Prog__IsSpace(p[6])) {
            p += 6;
            ArrayPush(arena, chunk->events, ((Prog__ObjEvent){ Prog__ObjMtllib, Prog__LineRest(&p, end), chunk->faces.header.count }));
        } else if (spaced && p[0] == 'o') {
            ArrayPush(arena, chunk->events, ((Prog__ObjEvent){ Prog__ObjObject, {0}, chunk->faces.header.count }));
        } else if (end - p > 6 && MemCompare(p, "usemtl", 6) == 0 && Prog__IsSpace(p[6])) {
            p += 6;
            ArrayPush(arena, chunk->events, ((Prog__ObjEvent){ Prog__ObjUsemtl, Prog__LineRest(&p, end), chunk->faces.header.count }));
        }
        while (p < end && *p != '\n') ++p;
        if (p < end) ++p;
    }
}

// The file is cut at line ends into a chunk for each lane, whose numbers are read side by side; the faces are then made in order.
function b32 Prog__ReadObj(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    Scratch scratch = GetScratchEx(arena);
    u32 lanes = (u32)Min((u64)Max(1u, Min(P_ProcessorCount(), 8u)), Max(data.length / Megabytes(1), (u64)1));
    Prog__ObjChunk *chunks = ArenaPushArray(scratch.arena, lanes, Prog__ObjChunk);
    const char *at = data.value, *end = data.value + data.length;
    for (u32 i = 0; i < lanes; ++i) {
        const char *to = i + 1 == lanes ? end : data.value + data.length * (i + 1) / lanes;
        if (to < at) to = at;
        while (to < end && to[-1] != '\n') ++to;
        chunks[i].from = at, chunks[i].to = to;
        at = to;
    }
    Prog__ObjWork work = { chunks, cancel };
    P_RunLanes(lanes, Prog__ObjLane, &work);
    b32 cancelled = P_IsCancelled(cancel);
    u64 pointCount = 0, textureCount = 0, cornerCount = 0, colorCount = 0;
    for (u32 i = 0; i < lanes; ++i) {
        cancelled |= chunks[i].cancelled;
        pointCount += chunks[i].points.header.count / 3, textureCount += chunks[i].texcoords.header.count / 2;
        cornerCount += chunks[i].corners.header.count, colorCount += chunks[i].colors.header.count;
    }
    if (!cancelled && pointCount < UINT32_MAX && textureCount < UINT32_MAX) {
        // Every chunk's points, texture coordinates and colors in one place.
        f32 *points = ArenaPushArrayNoZero(scratch.arena, Max(pointCount, (u64)1) * 3, f32), *texcoords = ArenaPushArrayNoZero(scratch.arena, Max(textureCount, (u64)1) * 2, f32);
        u32 *pointColors = colorCount ? ArenaPushArrayNoZero(scratch.arena, pointCount, u32) : NULL;
        for (u64 i = 0; pointColors && i < pointCount; ++i) pointColors[i] = Prog_ModelUnset;
        u64 pointBase = 0, textureBase = 0;
        for (u32 i = 0; i < lanes; ++i) {
            Prog__ObjChunk *chunk = &chunks[i];
            MemCopy(points + pointBase * 3, chunk->points.v, chunk->points.header.count * sizeof(f32));
            MemCopy(texcoords + textureBase * 2, chunk->texcoords.v, chunk->texcoords.header.count * sizeof(f32));
            for (u64 k = 0; k < chunk->colors.header.count; ++k) pointColors[pointBase + chunk->colorPoints.v[k]] = chunk->colors.v[k];
            pointBase += chunk->points.header.count / 3, textureBase += chunk->texcoords.header.count / 2;
        }
        Prog__ArrayObjMaterial materials = {0};
        Prog__Corners made = Prog__CornersMake(scratch.arena, pointCount, cornerCount);
        pointBase = textureBase = 0;
        for (u32 i = 0; i < lanes; ++i) {
            Prog__ObjChunk *chunk = &chunks[i];
            u64 event = 0;
            for (u64 f = 0; f <= chunk->faces.header.count; ++f) {
                for (; event < chunk->events.header.count && chunk->events.v[event].face == f; ++event) {
                    const Prog__ObjEvent *line = &chunk->events.v[event];
                    if (line->kind == Prog__ObjMtllib) {
                        Prog__ReadMtl(arena, mesh, line->rest, &materials);
                    } else if (line->kind == Prog__ObjObject && materials.header.count) {
                        // A new object starts without a material, as Blender reads it.
                        Prog__MeshPart(arena, mesh, 0, UINT32_MAX, 0);
                    } else if (line->kind == Prog__ObjUsemtl) {
                        const Prog__ObjMaterial *material = NULL;
                        for (u64 k = 0; k < materials.header.count && !material; ++k) if (StrIsEqual(materials.v[k].name, line->rest)) material = &materials.v[k];
                        // A picture is drawn as it is, as Blender reads it; its Kd is left out.
                        Prog_MeshPart look = { .color = material && material->image == UINT32_MAX ? material->color : 0, .image = material ? material->image : UINT32_MAX,
                                               .bare = material ? material->color : 0 };
                        if (material) Prog__MeshAlpha(&look, material->alpha);
                        Prog__MeshLook(arena, mesh, &look);
                    }
                }
                if (f == chunk->faces.header.count) break;
                const Prog__ObjFace *face = &chunk->faces.v[f];
                i64 count = (i64)(pointBase + face->points), textures = (i64)(textureBase + face->textures);
                u32 first = 0, previous = 0;
                for (u32 c = 0; c < face->cornerCount; ++c) {
                    const Prog__ObjCorner *written = &chunk->corners.v[face->firstCorner + c];
                    i64 point = Prog__ObjResolve(written->point, count), texture = written->textured ? Prog__ObjResolve(written->texture, textures) : -1;
                    u32 corner = UINT32_MAX;
                    if (point >= 0) {
                        Prog__MeshCorner key = { (u32)point, (u32)(texture + 1), 0, 0 };
                        corner = Prog__CornersFind(&made, key);
                        if (corner == UINT32_MAX && mesh->positions.header.count / 3 < UINT32_MAX) {
                            corner = (u32)(mesh->positions.header.count / 3);
                            MemCopy(ArrayAdd(arena, mesh->positions, 3), points + point * 3, 12);
                            if (texture >= 0) MemCopy(Prog__MeshUvs(arena, mesh) + (u64)corner * 2, texcoords + texture * 2, 8);
                            if (pointColors && pointColors[point] != Prog_ModelUnset) Prog__MeshColors(arena, mesh)[corner] = pointColors[point];
                            Prog__CornersAdd(&made, key, corner);
                        }
                    }
                    if (!c) first = corner;
                    else if (c >= 2) Prog__MeshTriangle(arena, mesh, first, previous, corner);
                    previous = corner;
                }
            }
            pointBase += chunk->points.header.count / 3, textureBase += chunk->texcoords.header.count / 2;
        }
    }
    for (u32 i = 0; i < lanes; ++i) ArenaRelease(&chunks[i].arena);
    ReleaseScratch(scratch);
    return !cancelled && mesh->indices.header.count != 0;
}

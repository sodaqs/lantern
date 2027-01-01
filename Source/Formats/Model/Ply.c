// PLY: a text header naming its elements and their properties, then the elements in text or in little- or big-endian binary. The vertex
// element's x, y and z, its color and texture coordinates, and the face element's index list are read; everything else is stepped over.
// The picture is the one a "comment TextureFile" names. Z is taken to point up, as Blender and the printing tools write it.

enum { Prog__PlyAscii, Prog__PlyLittle, Prog__PlyBig };

typedef struct Prog__PlyProperty {
    u8 type, countType;  // sizes in bytes, 0 for none; floats are told apart by `real`
    b32 real, list;
    // 1, 2 or 3 for x, y and z of a vertex, 4 for a face's corners, 5, 6 and 7 for its red, green and blue, 8 and 9 for its u and v, 10 for
    // its alpha, 11 for a face's corners' u and v, as MeshLab writes them
    u8 role;
} Prog__PlyProperty;

typedef struct Prog__PlyElement {
    u64 count;
    u32 propertyCount;
    b32 vertex, face;
    Prog__PlyProperty properties[32];
} Prog__PlyElement;

function b32 Prog__PlyType(String word, u8 *size, b32 *real)
{
    local_persist const String names[] = {
        SInit("char"), SInit("int8"), SInit("uchar"), SInit("uint8"), SInit("short"), SInit("int16"), SInit("ushort"), SInit("uint16"),
        SInit("int"), SInit("int32"), SInit("uint"), SInit("uint32"), SInit("float"), SInit("float32"), SInit("double"), SInit("float64"),
    };
    local_persist const u8 sizes[] = { 1, 1, 1, 1, 2, 2, 2, 2, 4, 4, 4, 4, 4, 4, 8, 8 };
    for (u32 i = 0; i < CArrayCount(names); ++i) {
        if (StrIsEqual(word, names[i])) {
            *size = sizes[i];
            *real = i >= 12;
            // Signedness is kept in bit 7, read back by Prog__PlyValue.
            if (i < 12 && (i / 2) % 2 == 0) *size = (u8)(*size | 0x80);
            return true;
        }
    }
    return false;
}

function b32 Prog__PlyValue(const char **at, const char *end, u8 type, b32 real, u32 format, f64 *value)
{
    if (format == Prog__PlyAscii) {
        const char *p = *at;
        while (p < end && (Prog__IsSpace(*p) || *p == '\n')) ++p;
        *at = p;
        return Prog__Number(at, end, value);
    }
    u32 size = type & 0x7F;
    if ((u64)(end - *at) < size) return false;
    u8 b[8] = {0};
    for (u32 i = 0; i < size; ++i) b[i] = (u8)(*at)[format == Prog__PlyBig ? size - 1 - i : i];
    *at += size;
    b32 signedType = (type & 0x80) != 0;
    if (real && size == 4) {
        f32 v;
        MemCopy(&v, b, 4);
        *value = v;
    } else if (real) {
        MemCopy(value, b, 8);
    } else {
        u64 v = 0;
        MemCopy(&v, b, size);
        if (signedType && size < 8 && (v >> (size * 8 - 1))) v |= ~UINT64_C(0) << (size * 8);
        *value = signedType ? (f64)(i64)v : (f64)v;
    }
    return true;
}

// Where each of `element`'s rows starts at `p`, with where the next element starts after them; how many there are, fewer than its count in
// a file cut short. A text row is a line.
function u64 Prog__PlyRows(const Prog__PlyElement *element, u32 format, const char *p, const char *end, const char **rows)
{
    u64 fixed = 0;
    b32 lists = false;
    for (u32 k = 0; k < element->propertyCount; ++k) lists |= element->properties[k].list, fixed += element->properties[k].type & 0x7F;
    u64 i = 0;
    for (; i < element->count; ++i) {
        if (format == Prog__PlyAscii) {
            while (p < end && (Prog__IsSpace(*p) || *p == '\n')) ++p;
            if (p >= end) break;
            rows[i] = p;
            Index line = StrIndexChar(StrMake(p, (u64)(end - p)), '\n', 0);
            p = line.exists ? p + line.value + 1 : end;
            continue;
        }
        rows[i] = p;
        if (!lists) {
            if ((u64)(end - p) < fixed) break;
            p += fixed;
            continue;
        }
        b32 whole = true;
        for (u32 k = 0; k < element->propertyCount && whole; ++k) {
            const Prog__PlyProperty *property = &element->properties[k];
            f64 count = 0;
            u64 size = property->type & 0x7F;
            if (!property->list) whole = (u64)(end - p) >= size, p += whole ? size : 0;
            else whole = Prog__PlyValue(&p, end, property->countType, false, format, &count) && count >= 0 && (u64)count <= (u64)(end - p) / Max(size, (u64)1),
                 p += whole ? (u64)count * size : 0;
        }
        if (!whole) break;
    }
    rows[i] = format == Prog__PlyAscii || i == element->count ? p : rows[i];
    return i;
}

// One element's rows, a lane's share each: a vertex's values straight into its place, a face's triangles into the lane's own list.
typedef struct Prog__PlyWork {
    const Prog__PlyElement *element;
    u32 format, lanes;
    const char **rows, *end;
    u64 rowCount;
    const P_CancelToken *cancel;
    b32 colored, mapped, cornered, faceMapped;
    f32 *positions, *uvs;
    u32 *colors;
    Prog_ArrayU32 triangles[P_MaxLanes];
    Prog_ArrayF32 cornerUvs[P_MaxLanes];  // with faceMapped, each triangle's corners' u and v
    Arena arenas[P_MaxLanes];
} Prog__PlyWork;

function void Prog__PlyLane(void *user, u32 lane)
{
    Prog__PlyWork *work = user;
    const Prog__PlyElement *element = work->element;
    u64 from = work->rowCount * lane / work->lanes, to = work->rowCount * (lane + 1) / work->lanes;
    for (u64 i = from; i < to; ++i) {
        if ((i & 0xFFFF) == 0xFFFF && P_IsCancelled(work->cancel)) return;
        const char *p = work->rows[i], *end = work->format == Prog__PlyAscii ? work->rows[i + 1] : work->end;
        // Position, then red, green and blue from 0 to 1, then u and v, then alpha.
        f64 values[9] = { 0, 0, 0, 1, 1, 1, 0, 0, 1 };
        u32 cornerAt[256], cornerCount = 0, uvCount = 0;
        f32 cornerUv[512];
        for (u32 k = 0; k < element->propertyCount; ++k) {
            const Prog__PlyProperty *property = &element->properties[k];
            f64 value = 0;
            if (!property->list) {
                if (!Prog__PlyValue(&p, end, property->type, property->real, work->format, &value)) break;
                // A color's integers count up to their type's most.
                if (property->role >= 5 && property->role != 8 && property->role != 9 && !property->real) value /= (property->type & 0x7F) == 1 ? 255.0 : (property->type & 0x7F) == 2 ? 65535.0 : 4294967295.0;
                if (property->role && property->role != 4) values[property->role - 1 - (property->role > 4)] = value;
                continue;
            }
            if (!Prog__PlyValue(&p, end, property->countType, false, work->format, &value) || value < 0) break;
            u64 corners = (u64)value;
            for (u64 c = 0; c < corners; ++c) {
                if (!Prog__PlyValue(&p, end, property->type, property->real, work->format, &value)) break;
                if (property->role == 4 && cornerCount < CArrayCount(cornerAt)) cornerAt[cornerCount++] = value >= 0 && value < (f64)UINT32_MAX ? (u32)value : UINT32_MAX;
                if (property->role == 11 && uvCount < CArrayCount(cornerUv)) cornerUv[uvCount++] = (f32)value;
            }
        }
        // A face's corners as a fan of triangles, with their own u and v when the face has them.
        for (u32 c = 2; c < cornerCount; ++c) {
            u32 *triangle = ArrayAdd(&work->arenas[lane], work->triangles[lane], 3);
            triangle[0] = cornerAt[0], triangle[1] = cornerAt[c - 1], triangle[2] = cornerAt[c];
            if (!work->faceMapped) continue;
            f32 *uv = ArrayAdd(&work->arenas[lane], work->cornerUvs[lane], 6);
            u32 from[3] = { 0, c - 1, c };
            for (u32 k = 0; k < 3; ++k) {
                b32 has = from[k] * 2 + 1 < uvCount;
                uv[k * 2] = has ? cornerUv[from[k] * 2] : 0;
                uv[k * 2 + 1] = has ? 1 - cornerUv[from[k] * 2 + 1] : 0;
            }
        }
        if (!element->vertex) continue;
        f32 *v = work->positions + i * 3;
        v[0] = (f32)values[0];
        v[1] = (f32)values[1];
        v[2] = (f32)values[2];
        // Blender writes a vertex of a mesh without colors as black and clear, which is no color.
        if (work->colored && !(values[3] == 0 && values[4] == 0 && values[5] == 0 && values[8] == 0)) {
            u32 color = 0xFF000000u;
            for (u32 k = 0; k < 3; ++k) color |= (u32)(MinF32(MaxF32((f32)values[3 + k], 0), 1) * 255 + 0.5f) << (k * 8);
            work->colors[i] = color;
        }
        if (work->mapped) {
            work->uvs[i * 2] = (f32)values[6];
            work->uvs[i * 2 + 1] = 1 - (f32)values[7];
        }
    }
}

function b32 Prog__ReadPly(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    const char *p = data.value, *end = data.value + data.length;
    if (data.length < 4 || MemCompare(p, "ply", 3) != 0) return false;
    mesh->zUp = true;
    Prog__PlyElement elements[16];
    u32 elementCount = 0, format = UINT32_MAX;
    b32 header = false;
    String texture = {0};
    while (p < end && !header) {
        String word = Prog__Word(&p, end);
        if (StrIsEqual(word, S("format"))) {
            String kind = Prog__Word(&p, end);
            format = StrIsEqual(kind, S("ascii")) ? Prog__PlyAscii : StrIsEqual(kind, S("binary_little_endian")) ? Prog__PlyLittle
                   : StrIsEqual(kind, S("binary_big_endian")) ? Prog__PlyBig : UINT32_MAX;
        } else if (StrIsEqual(word, S("element"))) {
            if (elementCount == CArrayCount(elements)) return false;
            Prog__PlyElement *element = &elements[elementCount++];
            *element = (Prog__PlyElement){0};
            String name = Prog__Word(&p, end), count = Prog__Word(&p, end);
            element->vertex = StrIsEqual(name, S("vertex"));
            element->face = StrIsEqual(name, S("face"));
            const char *digits = count.value;
            f64 value = 0;
            if (!Prog__Number(&digits, count.value + count.length, &value) || value < 0 || value > 1e15) return false;
            element->count = (u64)value;
        } else if (StrIsEqual(word, S("property"))) {
            if (!elementCount) return false;
            Prog__PlyElement *element = &elements[elementCount - 1];
            if (element->propertyCount == CArrayCount(element->properties)) return false;
            Prog__PlyProperty *property = &element->properties[element->propertyCount++];
            *property = (Prog__PlyProperty){0};
            String type = Prog__Word(&p, end);
            if (StrIsEqual(type, S("list"))) {
                b32 countReal = false;
                property->list = true;
                if (!Prog__PlyType(Prog__Word(&p, end), &property->countType, &countReal) || countReal) return false;
                type = Prog__Word(&p, end);
            }
            if (!Prog__PlyType(type, &property->type, &property->real)) return false;
            String name = Prog__Word(&p, end);
            if (element->vertex && !property->list && name.length == 1 && name.value[0] >= 'x' && name.value[0] <= 'z') property->role = (u8)(name.value[0] - 'x' + 1);
            if (element->face && property->list && (StrIsEqual(name, S("vertex_indices")) || StrIsEqual(name, S("vertex_index")))) property->role = 4;
            if (element->face && property->list && property->real && StrIsEqual(name, S("texcoord"))) property->role = 11;
            if (element->vertex && !property->list) {
                local_persist const String names[] = {
                    SInit("red"), SInit("green"), SInit("blue"), SInit("s"), SInit("t"), SInit("diffuse_red"), SInit("diffuse_green"), SInit("diffuse_blue"),
                    SInit("u"), SInit("v"), SInit("texture_u"), SInit("texture_v"), SInit("texture_s"), SInit("texture_t"),
                };
                local_persist const u8 roles[] = { 5, 6, 7, 8, 9, 5, 6, 7, 8, 9, 8, 9, 8, 9 };
                if (StrIsEqual(name, S("alpha"))) property->role = 10;
                for (u32 i = 0; i < CArrayCount(names); ++i) if (StrIsEqual(name, names[i])) property->role = roles[i];
            }
        } else if (StrIsEqual(word, S("comment")) && StrIsEqual(Prog__Word(&p, end), S("TextureFile"))) {
            texture = Prog__LineRest(&p, end);
        } else if (StrIsEqual(word, S("end_header"))) {
            header = true;
        }
        while (p < end && *p != '\n') ++p;
        if (p < end) ++p;
    }
    if (!header || format == UINT32_MAX) return false;
    u64 vertices = 0;
    // The picture, drawn as it is, for the whole mesh.
    u32 image = Prog__MeshImage(arena, mesh, texture, (String){0});
    if (image != UINT32_MAX) Prog__MeshPart(arena, mesh, 0, image, 0);
    for (u32 e = 0; e < elementCount && !P_IsCancelled(cancel); ++e) {
        const Prog__PlyElement *element = &elements[e];
        // An element without properties takes no room, whatever its count says.
        if (!element->propertyCount) continue;
        // Where each row starts, which a short file cuts off, then the rows read side by side.
        Scratch scratch = GetScratchEx(arena);
        // Every row takes a byte at least, so a count beyond the bytes left asks for no more room than they could hold.
        const char **rows = ArenaPushArrayNoZero(scratch.arena, Min(element->count, (u64)(end - p)) + 1, const char *);
        u64 rowCount = Prog__PlyRows(element, format, p, end, rows);
        p = rows[rowCount];
        Prog__PlyWork work = { .element = element, .format = format, .rows = rows, .rowCount = rowCount, .end = end, .cancel = cancel };
        for (u32 k = 0; k < element->propertyCount; ++k) {
            work.colored |= element->properties[k].role >= 5 && element->properties[k].role <= 7;
            work.mapped |= element->properties[k].role >= 8 && element->properties[k].role <= 9;
            work.cornered |= element->properties[k].role == 4;
            work.faceMapped |= element->properties[k].role == 11;
        }
        if (element->vertex) {
            work.positions = ArrayAdd(arena, mesh->positions, rowCount * 3);
            if (work.colored) work.colors = Prog__MeshColors(arena, mesh) + vertices;
            if (work.mapped) work.uvs = Prog__MeshUvs(arena, mesh) + vertices * 2;
        }
        work.lanes = (u32)Min((u64)Max(1u, Min(P_ProcessorCount(), 8u)), Max(rowCount / 16384, (u64)1));
        if (element->vertex || work.cornered) P_RunLanes(work.lanes, Prog__PlyLane, &work);
        for (u32 lane = 0; lane < work.lanes && work.cornered; ++lane) {
            Prog_ArrayU32 *triangles = &work.triangles[lane];
            if (!work.faceMapped && triangles->header.count) MemCopy(ArrayAdd(arena, mesh->indices, triangles->header.count), triangles->v, triangles->header.count * sizeof(u32));
            // Faces with their own u and v: each corner a vertex of its own, at its point and in its color.
            for (u64 t = 0; work.faceMapped && t < triangles->header.count; ++t) {
                u32 point = triangles->v[t], made = UINT32_MAX;
                if (point < vertices && mesh->positions.header.count / 3 < UINT32_MAX) {
                    made = (u32)(mesh->positions.header.count / 3);
                    f32 *at = ArrayAdd(arena, mesh->positions, 3);
                    MemCopy(at, mesh->positions.v + (u64)point * 3, 12);
                    if (mesh->colors.header.count > point) {
                        u32 color = mesh->colors.v[point];
                        Prog__MeshColors(arena, mesh)[made] = color;
                    }
                    f32 *uv = Prog__MeshUvs(arena, mesh) + (u64)made * 2;
                    uv[0] = work.cornerUvs[lane].v[t * 2], uv[1] = work.cornerUvs[lane].v[t * 2 + 1];
                }
                ArrayPush(arena, mesh->indices, made);
            }
            ArenaRelease(&work.arenas[lane]);
        }
        if (element->vertex) vertices += rowCount;
        ReleaseScratch(scratch);
        if (rowCount < element->count) break;
    }
    return !P_IsCancelled(cancel) && vertices && mesh->indices.header.count != 0;
}

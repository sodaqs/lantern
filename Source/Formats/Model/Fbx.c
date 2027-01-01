// FBX: the binary form, a tree of named nodes with typed values, whose arrays may be zlib-compressed. Each mesh's vertices and polygons
// are read, placed by the models they hang from through the file's connections, with each model's translation, pre-rotation, rotation
// (in the default X, Y, Z order) and scale, and its geometric offset. The text form is read into
// the same nodes; skinning and animation are left out.
// The zlib decoder comes with the stb_image each platform builds.

typedef struct Prog__FbxNode Prog__FbxNode;
struct Prog__FbxNode {
    String name;
    const u8 *properties, *propertiesEnd;
    Prog__FbxNode *first, *next;
    const u8 *inflated;  // its compressed array, inflated ahead of reading it
};

typedef struct Prog__FbxProperty {
    u8 type;
    const u8 *data;
    u64 length;       // of data, compressed or not
    u32 count;        // an array's elements
    u32 encoding;     // an array's: 0 plain, 1 zlib
} Prog__FbxProperty;

// The nodes from `at` to `end`, until the empty record that ends a list; offsets in a node's header count from the start of the file.
function Prog__FbxNode *Prog__FbxList(Arena *arena, const u8 *file, const u8 *at, const u8 *end, b32 wide, u32 depth)
{
    Prog__FbxNode *first = NULL, *last = NULL;
    u64 header = wide ? 25 : 13;
    while ((u64)(end - at) >= header && depth < 64) {
        u64 next = 0, bytes = 0;
        u8 nameLength = 0;
        if (wide) {
            MemCopy(&next, at, 8);
            MemCopy(&bytes, at + 16, 8);
            nameLength = at[24];
        } else {
            u32 next32 = 0, bytes32 = 0;
            MemCopy(&next32, at, 4);
            MemCopy(&bytes32, at + 8, 4);
            next = next32;
            bytes = bytes32;
            nameLength = at[12];
        }
        if (!next) break;
        u64 start = (u64)(at - file), stop = (u64)(end - file);
        if (next > stop || next <= start || header + nameLength > next - start || bytes > next - start - header - nameLength) break;
        Prog__FbxNode *node = ArenaPushStruct(arena, Prog__FbxNode);
        node->name = StrMake((const char *)at + header, nameLength);
        node->properties = at + header + nameLength;
        node->propertiesEnd = node->properties + bytes;
        if (node->propertiesEnd < file + next) node->first = Prog__FbxList(arena, file, node->propertiesEnd, file + next, wide, depth + 1);
        if (last) last->next = node;
        else first = node;
        last = node;
        at = file + next;
    }
    return first;
}

function Prog__FbxNode *Prog__FbxChild(const Prog__FbxNode *list, String name)
{
    for (const Prog__FbxNode *node = list; node; node = node->next) if (StrIsEqual(node->name, name)) return (Prog__FbxNode *)node;
    return NULL;
}

function b32 Prog__FbxPropertyAt(const Prog__FbxNode *node, u32 index, Prog__FbxProperty *out)
{
    const u8 *p = node ? node->properties : NULL, *end = node ? node->propertiesEnd : NULL;
    for (u32 i = 0; p < end; ++i) {
        Prog__FbxProperty property = { .type = *p++ };
        u64 size = 0;
        u32 length = 0;
        switch (property.type) {
            case 'C': size = 1; break;
            case 'Y': size = 2; break;
            case 'I': case 'F': size = 4; break;
            case 'D': case 'L': size = 8; break;
            case 'S': case 'R':
                if (end - p < 4) return false;
                MemCopy(&length, p, 4);
                p += 4;
                size = length;
                break;
            case 'f': case 'd': case 'i': case 'l': case 'b':
                if (end - p < 12) return false;
                MemCopy(&property.count, p, 4);
                MemCopy(&property.encoding, p + 4, 4);
                MemCopy(&length, p + 8, 4);
                p += 12;
                size = length;
                break;
            default: return false;
        }
        if ((u64)(end - p) < size) return false;
        property.data = p;
        property.length = size;
        if (i == index) {
            *out = property;
            return true;
        }
        p += size;
    }
    return false;
}

function f64 Prog__FbxNumberAt(const Prog__FbxNode *node, u32 index)
{
    Prog__FbxProperty property = {0};
    if (!Prog__FbxPropertyAt(node, index, &property)) return 0;
    switch (property.type) {
        case 'C': return property.data[0];
        case 'Y': { i16 v; MemCopy(&v, property.data, 2); return v; }
        case 'I': { i32 v; MemCopy(&v, property.data, 4); return v; }
        case 'F': { f32 v; MemCopy(&v, property.data, 4); return v; }
        case 'D': { f64 v; MemCopy(&v, property.data, 8); return v; }
        case 'L': { i64 v; MemCopy(&v, property.data, 8); return (f64)v; }
        default: return 0;
    }
}

function i64 Prog__FbxIdAt(const Prog__FbxNode *node, u32 index)
{
    Prog__FbxProperty property = {0};
    i64 result = 0;
    if (Prog__FbxPropertyAt(node, index, &property) && property.type == 'L') MemCopy(&result, property.data, 8);
    return result;
}

function String Prog__FbxStringAt(const Prog__FbxNode *node, u32 index)
{
    Prog__FbxProperty property = {0};
    return Prog__FbxPropertyAt(node, index, &property) && property.type == 'S' ? StrMake((const char *)property.data, property.length) : (String){0};
}

// An array's elements, 4 or 8 bytes each as its type says, inflated into `arena` when compressed; NULL for one that does not decode.
function const u8 *Prog__FbxArray(Arena *arena, const Prog__FbxNode *node, u8 *type, u64 *count)
{
    Prog__FbxProperty property = {0};
    if (!Prog__FbxPropertyAt(node, 0, &property) || !(property.type == 'f' || property.type == 'd' || property.type == 'i' || property.type == 'l')) return NULL;
    u64 bytes = (u64)property.count * (property.type == 'd' || property.type == 'l' ? 8 : 4);
    *type = property.type;
    *count = property.count;
    if (property.encoding == 0) return property.length >= bytes ? property.data : NULL;
    if (node->inflated) return node->inflated;
    if (property.encoding != 1 || bytes > INT32_MAX || property.length > INT32_MAX) return NULL;
    u8 *out = ArenaPushArrayNoZero(arena, bytes, u8);
    return stbi_zlib_decode_buffer((char *)out, (i32)bytes, (const char *)property.data, (i32)property.length) == (i32)bytes ? out : NULL;
}

// The compressed arrays of the geometries, inflated side by side ahead of reading them, as most of an FBX is.
typedef struct Prog__FbxInflate {
    struct { ArrayHeader header; Prog__FbxNode **v; } nodes;
    u8 **outs;
    atomic_uint_fast64_t next;
} Prog__FbxInflate;

function void Prog__FbxCollect(Arena *arena, Prog__FbxNode *list, Prog__FbxInflate *work, u32 depth)
{
    for (Prog__FbxNode *node = list; node && depth < 64; node = node->next) {
        Prog__FbxProperty property = {0};
        // Only those read: the normals and tangents beside them are as large and left out.
        local_persist const String read[] = { SInit("Vertices"), SInit("PolygonVertexIndex"), SInit("UV"), SInit("UVIndex"), SInit("Colors"), SInit("ColorIndex"), SInit("Materials") };
        b32 wanted = false;
        for (u32 k = 0; k < CArrayCount(read) && !wanted; ++k) wanted = StrIsEqual(node->name, read[k]);
        if (wanted && Prog__FbxPropertyAt(node, 0, &property) && property.encoding == 1 && (property.type == 'f' || property.type == 'd' || property.type == 'i' || property.type == 'l')) {
            ArrayPush(arena, work->nodes, node);
        }
        Prog__FbxCollect(arena, node->first, work, depth + 1);
    }
}

function void Prog__FbxInflateLane(void *user, u32 lane)
{
    (void)lane;
    Prog__FbxInflate *work = user;
    for (u64 i; (i = atomic_fetch_add(&work->next, 1)) < work->nodes.header.count;) {
        Prog__FbxNode *node = work->nodes.v[i];
        Prog__FbxProperty property = {0};
        Prog__FbxPropertyAt(node, 0, &property);
        u64 bytes = (u64)property.count * (property.type == 'd' || property.type == 'l' ? 8 : 4);
        if (!work->outs[i] || bytes > INT32_MAX || property.length > INT32_MAX) continue;
        if (stbi_zlib_decode_buffer((char *)work->outs[i], (i32)bytes, (const char *)property.data, (i32)property.length) == (i32)bytes) node->inflated = work->outs[i];
    }
}

function void Prog__FbxInflateAll(Arena *arena, Prog__FbxNode **geometries, u64 count)
{
    Scratch scratch = GetScratchEx(arena);
    Prog__FbxInflate work = {0};
    for (u64 i = 0; i < count; ++i) Prog__FbxCollect(scratch.arena, geometries[i]->first, &work, 0);
    // The outputs are made here, as the arena is not the lanes' to share.
    work.outs = ArenaPushArray(scratch.arena, Max(work.nodes.header.count, (u64)1), u8 *);
    for (u64 i = 0; i < work.nodes.header.count; ++i) {
        Prog__FbxProperty property = {0};
        Prog__FbxPropertyAt(work.nodes.v[i], 0, &property);
        u64 bytes = (u64)property.count * (property.type == 'd' || property.type == 'l' ? 8 : 4);
        // Deflate makes at most about a thousand times the bytes it was given, so a count beyond that is made up, and gets no room.
        if (bytes <= INT32_MAX && bytes <= property.length * 1032 + 64) work.outs[i] = ArenaPushArrayNoZero(arena, Max(bytes, (u64)1), u8);
    }
    if (work.nodes.header.count) P_RunLanes((u32)Min((u64)Max(1u, Min(P_ProcessorCount(), 8u)), work.nodes.header.count), Prog__FbxInflateLane, &work);
    ReleaseScratch(scratch);
}

function f64 Prog__FbxElement(const u8 *data, u8 type, u64 index)
{
    switch (type) {
        case 'f': { f32 v; MemCopy(&v, data + index * 4, 4); return v; }
        case 'd': { f64 v; MemCopy(&v, data + index * 8, 8); return v; }
        case 'i': { i32 v; MemCopy(&v, data + index * 4, 4); return v; }
        default: { i64 v; MemCopy(&v, data + index * 8, 8); return (f64)v; }
    }
}

// The "P" entry named `name` in a node's Properties70.
function Prog__FbxNode *Prog__FbxSetting(const Prog__FbxNode *node, String name)
{
    const Prog__FbxNode *settings = node ? Prog__FbxChild(node->first, S("Properties70")) : NULL;
    for (const Prog__FbxNode *p = settings ? settings->first : NULL; p; p = p->next) {
        if (StrIsEqual(p->name, S("P")) && StrIsEqual(Prog__FbxStringAt(p, 0), name)) return (Prog__FbxNode *)p;
    }
    return NULL;
}

function void Prog__FbxVector(const Prog__FbxNode *node, String name, f32 out[3])
{
    const Prog__FbxNode *setting = Prog__FbxSetting(node, name);
    if (setting) for (u32 i = 0; i < 3; ++i) out[i] = (f32)Prog__FbxNumberAt(setting, 4 + i);
}

// A model's place in its parent, or with `geometric` the offset of its mesh from it.
function Prog__Affine Prog__FbxPlacement(const Prog__FbxNode *model, b32 geometric)
{
    f32 t[3] = {0}, r[3] = {0}, s[3] = { 1, 1, 1 }, pre[3] = {0}, q[4], none[3] = {0}, one[3] = { 1, 1, 1 };
    Prog__FbxVector(model, geometric ? S("GeometricTranslation") : S("Lcl Translation"), t);
    Prog__FbxVector(model, geometric ? S("GeometricRotation") : S("Lcl Rotation"), r);
    Prog__FbxVector(model, geometric ? S("GeometricScaling") : S("Lcl Scaling"), s);
    if (!geometric) Prog__FbxVector(model, S("PreRotation"), pre);
    Prog__EulerQuaternion(pre, q);
    Prog__Affine result = Prog__AffineCompose(t, q, one);
    Prog__EulerQuaternion(r, q);
    return Prog__AffineMultiply(result, Prog__AffineCompose(none, q, s));
}

// A layer element of a geometry, as LayerElementColor or LayerElementUV: its values, `width` to an element, and how a corner finds its
// element: by its polygon vertex, its control point or its polygon, or all the same, directly or through the index array.
typedef struct Prog__FbxLayer {
    const u8 *values, *indices;
    u8 valueType, indexType;
    u64 valueCount, indexCount;
    u32 width;
    u8 mapping;  // 'C' by polygon vertex, 'P' by control point, 'F' by polygon, 'A' all the same
    b32 indexed;
} Prog__FbxLayer;

function b32 Prog__FbxReadLayer(Arena *arena, const Prog__FbxNode *geometry, String name, String valuesName, String indexName, u32 width, Prog__FbxLayer *layer)
{
    *layer = (Prog__FbxLayer){ .width = width };
    const Prog__FbxNode *node = Prog__FbxChild(geometry->first, name);
    if (!node) return false;
    String mapping = Prog__FbxStringAt(Prog__FbxChild(node->first, S("MappingInformationType")), 0);
    String reference = Prog__FbxStringAt(Prog__FbxChild(node->first, S("ReferenceInformationType")), 0);
    layer->mapping = StrIsEqual(mapping, S("ByPolygonVertex")) ? 'C' : StrIsEqual(mapping, S("ByVertice")) || StrIsEqual(mapping, S("ByVertex")) ? 'P'
                   : StrIsEqual(mapping, S("ByPolygon")) ? 'F' : StrIsEqual(mapping, S("AllSame")) ? 'A' : 0;
    layer->indexed = StrIsEqual(reference, S("IndexToDirect")) || StrIsEqual(reference, S("Index"));
    layer->values = Prog__FbxArray(arena, Prog__FbxChild(node->first, valuesName), &layer->valueType, &layer->valueCount);
    if (indexName.length && layer->indexed) layer->indices = Prog__FbxArray(arena, Prog__FbxChild(node->first, indexName), &layer->indexType, &layer->indexCount);
    return layer->mapping && layer->values && (!layer->indexed || !indexName.length || layer->indices);
}

// The element of `layer` for the corner at polygon vertex `corner` of control point `point` in polygon `polygon`, or UINT64_MAX.
function u64 Prog__FbxLayerAt(const Prog__FbxLayer *layer, u64 corner, u64 point, u64 polygon)
{
    u64 at = layer->mapping == 'C' ? corner : layer->mapping == 'P' ? point : layer->mapping == 'F' ? polygon : 0;
    if (layer->indexed && layer->indices) {
        if (at >= layer->indexCount) return UINT64_MAX;
        i64 index = (i64)Prog__FbxElement(layer->indices, layer->indexType, at);
        at = index >= 0 ? (u64)index : UINT64_MAX;
    }
    return at < layer->valueCount / layer->width ? at : UINT64_MAX;
}

// A corner of a polygon as a vertex of the mesh: its point and its texture coordinate's and color's elements, each one past its index or 0
// for none.

// Adds `geometry`'s polygons, fanned into triangles, placed by `place`, in the parts its model's `materials` give them, grouped by part.
// A corner's control point, texture coordinate and color together make one vertex of the mesh.
function void Prog__FbxGeometry(Arena *arena, const Prog__FbxNode *geometry, const Prog__Affine *place, const Prog_MeshPart *materials, u64 materialCount, Prog_Mesh *mesh)
{
    u8 vertexType = 0, cornerType = 0;
    u64 values = 0, corners = 0;
    const u8 *vertices = Prog__FbxArray(arena, Prog__FbxChild(geometry->first, S("Vertices")), &vertexType, &values);
    const u8 *polygons = Prog__FbxArray(arena, Prog__FbxChild(geometry->first, S("PolygonVertexIndex")), &cornerType, &corners);
    u64 count = values / 3;
    if (!vertices || !polygons || (vertexType != 'd' && vertexType != 'f') || (cornerType != 'i' && cornerType != 'l') || count >= UINT32_MAX) return;
    Scratch scratch = GetScratchEx(arena);
    f32 *points = ArenaPushArrayNoZero(scratch.arena, Max(count, (u64)1) * 3, f32);
    for (u64 i = 0; i < count; ++i) {
        f32 xyz[3];
        if (vertexType == 'd') {
            f64 d[3];
            MemCopy(d, vertices + i * 24, 24);
            xyz[0] = (f32)d[0], xyz[1] = (f32)d[1], xyz[2] = (f32)d[2];
        } else {
            MemCopy(xyz, vertices + i * 12, 12);
        }
        Prog__MeshPoint(points + i * 3, place, xyz[0], xyz[1], xyz[2]);
    }
    Prog__FbxLayer uv, color, material;
    b32 mapped = Prog__FbxReadLayer(scratch.arena, geometry, S("LayerElementUV"), S("UV"), S("UVIndex"), 2, &uv) && (uv.valueType == 'd' || uv.valueType == 'f');
    b32 colored = Prog__FbxReadLayer(scratch.arena, geometry, S("LayerElementColor"), S("Colors"), S("ColorIndex"), 4, &color) && (color.valueType == 'd' || color.valueType == 'f');
    b32 materialed = materialCount && Prog__FbxReadLayer(scratch.arena, geometry, S("LayerElementMaterial"), S("Materials"), (String){0}, 1, &material) &&
                     (material.valueType == 'i' || material.valueType == 'l');
    material.indexed = false;
    // Each polygon's first corner and its part, then its triangles part by part.
    struct { ArrayHeader header; u64 *v; } starts = {0};
    for (u64 i = 0; i < corners; ++i) {
        if (!i || (i64)Prog__FbxElement(polygons, cornerType, i - 1) < 0) ArrayPush(scratch.arena, starts, i);
    }
    u64 polygonCount = starts.header.count;
    u32 *partOf = ArenaPushArray(scratch.arena, Max(polygonCount, (u64)1), u32);
    for (u64 f = 0; materialed && f < polygonCount; ++f) {
        u64 at = Prog__FbxLayerAt(&material, starts.v[f], 0, f);
        i64 index = at != UINT64_MAX ? (i64)Prog__FbxElement(material.values, material.valueType, at) : 0;
        partOf[f] = index >= 0 && (u64)index < materialCount ? (u32)index : 0;
    }
    Prog__Corners made = Prog__CornersMake(scratch.arena, count, corners);
    for (u64 part = 0; part < Max(materialCount, (u64)1); ++part) {
        Prog_MeshPart none = { .image = UINT32_MAX };
        Prog__MeshLook(arena, mesh, materialCount ? &materials[part] : &none);
        for (u64 f = 0; f < polygonCount; ++f) {
            if (partOf[f] != part) continue;
            u32 first = 0, previous = 0, at = 0;
            for (u64 i = starts.v[f]; i < corners; ++i) {
                i64 raw = (i64)Prog__FbxElement(polygons, cornerType, i);
                // A polygon's last corner is stored as its index's complement.
                b32 last = raw < 0;
                i64 index = last ? ~raw : raw;
                u32 corner = UINT32_MAX;
                if (index >= 0 && index < (i64)count) {
                    u64 uvAt = mapped ? Prog__FbxLayerAt(&uv, i, (u64)index, f) : UINT64_MAX, colorAt = colored ? Prog__FbxLayerAt(&color, i, (u64)index, f) : UINT64_MAX;
                    Prog__MeshCorner key = { (u32)index, (u32)(uvAt + 1), (u32)(colorAt + 1), 0 };
                    corner = Prog__CornersFind(&made, key);
                    if (corner == UINT32_MAX && mesh->positions.header.count / 3 < UINT32_MAX) {
                        corner = (u32)(mesh->positions.header.count / 3);
                        MemCopy(ArrayAdd(arena, mesh->positions, 3), points + index * 3, 12);
                        if (uvAt != UINT64_MAX) {
                            f32 *t = Prog__MeshUvs(arena, mesh) + (u64)corner * 2;
                            t[0] = (f32)Prog__FbxElement(uv.values, uv.valueType, uvAt * 2);
                            t[1] = 1 - (f32)Prog__FbxElement(uv.values, uv.valueType, uvAt * 2 + 1);
                        }
                        // Written as sRGB, as Blender does by default and most programs do.
                        if (colorAt != UINT64_MAX) {
                            u32 rgba = 0xFF000000u;
                            for (u32 k = 0; k < 3; ++k) rgba |= (u32)(MinF32(MaxF32((f32)Prog__FbxElement(color.values, color.valueType, colorAt * 4 + k), 0), 1) * 255 + 0.5f) << (k * 8);
                            Prog__MeshColors(arena, mesh)[corner] = rgba;
                        }
                        Prog__CornersAdd(&made, key, corner);
                    }
                }
                if (!at) first = corner;
                else if (at >= 2) Prog__MeshTriangle(arena, mesh, first, previous, corner);
                previous = corner;
                ++at;
                if (last) break;
            }
        }
    }
    ReleaseScratch(scratch);
}

typedef struct Prog__IdMap { MapHeader header; struct { i64 key; u64 value; } *v; } Prog__IdMap;

typedef struct Prog__FbxModel {
    const Prog__FbxNode *node;
    i64 parent;
} Prog__FbxModel;

// A text FBX, read into the nodes a binary one makes, each node's values written as the binary format writes its properties: numbers with
// a point or an exponent as doubles and the rest as 64-bit integers, words and quoted text as strings, and an array, "*N { a: ... }", as a
// plain array of doubles, or of integers for a list of indices. Only FBX 7's layout, as the binary one has, is understood after.
typedef struct Prog__FbxText { const char *at, *end; } Prog__FbxText;

// Past spaces, line ends and comments, which run from ';' to the end of the line.
function void Prog__FbxTextSkip(Prog__FbxText *text)
{
    while (text->at < text->end) {
        char c = *text->at;
        if (c == ';') {
            while (text->at < text->end && *text->at != '\n') ++text->at;
        } else if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            ++text->at;
        } else {
            break;
        }
    }
}

function b32 Prog__FbxTextWordByte(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '+' || c == '.' || c == '|';
}

function String Prog__FbxTextWord(Prog__FbxText *text)
{
    const char *from = text->at;
    while (text->at < text->end && Prog__FbxTextWordByte(*text->at)) ++text->at;
    return StrMake(from, (u64)(text->at - from));
}

// Whether `word` is a number, and whether it has a fraction or an exponent; its value as an integer and as a double.
function b32 Prog__FbxTextNumber(String word, b32 *real, i64 *integer, f64 *value)
{
    const char *p = word.value, *end = word.value + word.length;
    if (!word.length || !Prog__Number(&p, end, value) || p != end) return false;
    *real = StrIndexChar(word, '.', SSF_None).exists || StrIndexChar(word, 'e', SSF_None).exists || StrIndexChar(word, 'E', SSF_None).exists;
    // Ids are 64-bit integers, more than a double holds exactly.
    i64 sum = 0;
    b32 negative = word.value[0] == '-';
    for (u64 i = word.value[0] == '-' || word.value[0] == '+'; !*real && i < word.length; ++i) sum = sum * 10 + (word.value[i] - '0');
    *integer = negative ? -sum : sum;
    return true;
}

function void Prog__FbxTextBytes(Arena *arena, StrBuilder *blob, const void *bytes, u64 length)
{
    StrBuildStr(arena, blob, StrMake((const char *)bytes, length));
}

function void Prog__FbxTextString(Arena *arena, StrBuilder *blob, String text)
{
    u32 length = (u32)text.length;
    StrBuildChar(arena, blob, 'S');
    Prog__FbxTextBytes(arena, blob, &length, 4);
    StrBuildStr(arena, blob, text);
}

// An array's numbers, from after its "*N" to past its closing brace.
function void Prog__FbxTextArray(Arena *arena, Prog__FbxText *text, String name, StrBuilder *blob)
{
    Scratch scratch = GetScratchEx(arena);
    struct { ArrayHeader header; f64 *v; } reals = {0};
    struct { ArrayHeader header; i64 *v; } integers = {0};
    b32 whole = true;
    Prog__FbxTextSkip(text);
    if (text->at < text->end && *text->at == '{') {
        ++text->at;
        Prog__FbxTextSkip(text);
        Prog__FbxTextWord(text);
        Prog__FbxTextSkip(text);
        if (text->at < text->end && *text->at == ':') ++text->at;
        for (;;) {
            Prog__FbxTextSkip(text);
            if (text->at >= text->end || *text->at == '}') break;
            if (*text->at == ',') {
                ++text->at;
                continue;
            }
            String word = Prog__FbxTextWord(text);
            b32 real = false;
            i64 integer = 0;
            f64 value = 0;
            if (!word.length || !Prog__FbxTextNumber(word, &real, &integer, &value)) {
                if (!word.length) ++text->at;
                continue;
            }
            whole &= !real;
            ArrayPush(scratch.arena, reals, value);
            ArrayPush(scratch.arena, integers, integer);
        }
        if (text->at < text->end) ++text->at;
    }
    // Lists of indices are integers, as the binary format writes them; coordinates whose numbers happen to be whole stay doubles.
    b32 indices = (name.length >= 5 && StrIsEqual(StrFrom(name, name.length - 5), S("Index"))) || StrIsEqual(name, S("Materials")) || StrIsEqual(name, S("Edges"));
    whole &= indices;
    u32 count = (u32)reals.header.count, encoding = 0, length = count * 8;
    StrBuildChar(arena, blob, whole ? 'l' : 'd');
    Prog__FbxTextBytes(arena, blob, &count, 4);
    Prog__FbxTextBytes(arena, blob, &encoding, 4);
    Prog__FbxTextBytes(arena, blob, &length, 4);
    if (count) Prog__FbxTextBytes(arena, blob, whole ? (const void *)integers.v : (const void *)reals.v, length);
    ReleaseScratch(scratch);
}

// The nodes up to the brace that closes the list, or the end of the file at the top.
function Prog__FbxNode *Prog__FbxTextList(Arena *arena, Prog__FbxText *text, u32 depth)
{
    Prog__FbxNode *first = NULL, *last = NULL;
    while (depth < 64) {
        Prog__FbxTextSkip(text);
        if (text->at >= text->end) break;
        if (*text->at == '}') {
            ++text->at;
            break;
        }
        String name = Prog__FbxTextWord(text);
        Prog__FbxTextSkip(text);
        if (!name.length || text->at >= text->end || *text->at != ':') {
            // Something not understood is passed over.
            if (text->at < text->end) ++text->at;
            continue;
        }
        ++text->at;
        StrBuilder blob = {0};
        for (;;) {
            Prog__FbxTextSkip(text);
            if (text->at >= text->end || *text->at == '{' || *text->at == '}') break;
            if (*text->at == '"') {
                const char *from = ++text->at;
                while (text->at < text->end && *text->at != '"') ++text->at;
                Prog__FbxTextString(arena, &blob, StrMake(from, (u64)(text->at - from)));
                if (text->at < text->end) ++text->at;
            } else if (*text->at == '*') {
                ++text->at;
                Prog__FbxTextWord(text);
                Prog__FbxTextArray(arena, text, name, &blob);
                break;
            } else {
                // A word followed by a colon names the next node; this one had no values.
                const char *back = text->at;
                String word = Prog__FbxTextWord(text);
                if (!word.length) {
                    ++text->at;
                    continue;
                }
                const char *after = text->at;
                Prog__FbxTextSkip(text);
                if (text->at < text->end && *text->at == ':') {
                    text->at = back;
                    break;
                }
                text->at = after;
                b32 real = false;
                i64 integer = 0;
                f64 value = 0;
                if (Prog__FbxTextNumber(word, &real, &integer, &value)) {
                    StrBuildChar(arena, &blob, real ? 'D' : 'L');
                    if (real) Prog__FbxTextBytes(arena, &blob, &value, 8);
                    else Prog__FbxTextBytes(arena, &blob, &integer, 8);
                } else {
                    Prog__FbxTextString(arena, &blob, word);
                }
            }
            Prog__FbxTextSkip(text);
            if (text->at < text->end && *text->at == ',') ++text->at;
            else break;
        }
        Prog__FbxNode *node = ArenaPushStruct(arena, Prog__FbxNode);
        node->name = name;
        node->properties = (const u8 *)blob.buffer.value;
        node->propertiesEnd = node->properties + blob.buffer.length;
        Prog__FbxTextSkip(text);
        if (text->at < text->end && *text->at == '{') {
            ++text->at;
            node->first = Prog__FbxTextList(arena, text, depth + 1);
        }
        if (last) last->next = node;
        else first = node;
        last = node;
    }
    return first;
}

function b32 Prog__ReadFbx(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    const u8 *file = (const u8 *)data.value;
    Prog__FbxNode *top = NULL;
    if (data.length >= 27 && MemCompare(file, "Kaydara FBX Binary  \0", 21) == 0) {
        u32 version = 0;
        MemCopy(&version, file + 23, 4);
        top = Prog__FbxList(arena, file, file + 27, file + data.length, version >= 7500, 0);
    } else if (StrIndexStr(StrFromTo(data, 0, (i64)Min(data.length, (u64)4096)), S("FBXHeaderExtension"), SSF_None).exists) {
        Prog__FbxText text = { data.value, data.value + data.length };
        top = Prog__FbxTextList(arena, &text, 0);
    } else {
        return false;
    }
    Prog__FbxNode *up = Prog__FbxSetting(Prog__FbxChild(top, S("GlobalSettings")), S("UpAxis"));
    mesh->zUp = up && Prog__FbxNumberAt(up, 4) == 2;
    Prog__FbxNode *objects = Prog__FbxChild(top, S("Objects")), *connections = Prog__FbxChild(top, S("Connections"));
    if (!objects) return false;
    struct { ArrayHeader header; Prog__FbxModel *v; } models = {0};
    struct { ArrayHeader header; const Prog__FbxNode **v; } geometries = {0}, materialNodes = {0}, textures = {0}, videos = {0};
    Prog__IdMap modelAt = {0}, geometryAt = {0}, materialAt = {0}, textureAt = {0}, videoAt = {0};
    for (Prog__FbxNode *object = objects->first; object; object = object->next) {
        if (StrIsEqual(object->name, S("Model"))) {
            MapPut(arena, modelAt, Prog__FbxIdAt(object, 0), models.header.count);
            ArrayPush(arena, models, ((Prog__FbxModel){ .node = object }));
        } else if (StrIsEqual(object->name, S("Geometry")) && Prog__FbxChild(object->first, S("Vertices"))) {
            MapPut(arena, geometryAt, Prog__FbxIdAt(object, 0), geometries.header.count);
            ArrayPush(arena, geometries, object);
        } else if (StrIsEqual(object->name, S("Material"))) {
            MapPut(arena, materialAt, Prog__FbxIdAt(object, 0), materialNodes.header.count);
            ArrayPush(arena, materialNodes, object);
        } else if (StrIsEqual(object->name, S("Texture"))) {
            MapPut(arena, textureAt, Prog__FbxIdAt(object, 0), textures.header.count);
            ArrayPush(arena, textures, object);
        } else if (StrIsEqual(object->name, S("Video"))) {
            MapPut(arena, videoAt, Prog__FbxIdAt(object, 0), videos.header.count);
            ArrayPush(arena, videos, object);
        }
    }
    u64 materialCount = materialNodes.header.count, textureCount = textures.header.count;
    b32 *placed = ArenaPushArray(arena, geometries.header.count + 1, b32);
    // Each material's diffuse texture and each texture's video, by index, UINT64_MAX for none; each model's materials in their order.
    u64 *diffuse = ArenaPushArrayNoZero(arena, materialCount + 1, u64), *video = ArenaPushArrayNoZero(arena, textureCount + 1, u64);
    for (u64 i = 0; i <= materialCount; ++i) diffuse[i] = UINT64_MAX;
    for (u64 i = 0; i <= textureCount; ++i) video[i] = UINT64_MAX;
    struct { ArrayHeader header; u64 *v; } uses = {0}, owned = {0};  // a geometry's index and its model's, and a material's and its model's, in pairs
    for (Prog__FbxNode *link = connections ? connections->first : NULL; link; link = link->next) {
        String kind = Prog__FbxStringAt(link, 0);
        i64 child = Prog__FbxIdAt(link, 1), parent = Prog__FbxIdAt(link, 2);
        u64 model = 0, geometry = 0, parentModel = 0, from = 0, to = 0;
        if (StrIsEqual(kind, S("OP"))) {
            String property = Prog__FbxStringAt(link, 3);
            if ((StrIsEqual(property, S("DiffuseColor")) || StrIsEqual(property, S("Maya|baseColor")) || StrIsEqual(property, S("3dsMax|Parameters|base_color_map"))) &&
                MapTryGet(textureAt, child, &from) && MapTryGet(materialAt, parent, &to) && diffuse[to] == UINT64_MAX) diffuse[to] = from;
            continue;
        }
        if (!StrIsEqual(kind, S("OO"))) continue;
        if (MapTryGet(videoAt, child, &from) && MapTryGet(textureAt, parent, &to)) video[to] = from;
        if (!MapTryGet(modelAt, parent, &parentModel)) continue;
        if (MapTryGet(modelAt, child, &model)) {
            models.v[model].parent = parent;
        } else if (MapTryGet(geometryAt, child, &geometry)) {
            ArrayPush(arena, uses, geometry);
            ArrayPush(arena, uses, parentModel);
            placed[geometry] = true;
        } else if (MapTryGet(materialAt, child, &from)) {
            ArrayPush(arena, owned, from);
            ArrayPush(arena, owned, parentModel);
        }
    }
    // Each material's color and picture: the diffuse color, linear, and its texture's video's own bytes or the file it names.
    Prog_MeshPart *looks = ArenaPushArray(arena, materialCount + 1, Prog_MeshPart);
    for (u64 i = 0; i < materialCount; ++i) {
        f32 rgb[3] = { 1, 1, 1 };
        if (Prog__FbxSetting(materialNodes.v[i], S("DiffuseColor"))) Prog__FbxVector(materialNodes.v[i], S("DiffuseColor"), rgb);
        else Prog__FbxVector(materialNodes.v[i], S("Diffuse"), rgb);
        looks[i] = (Prog_MeshPart){ .color = Prog__LinearColor(rgb[0], rgb[1], rgb[2], 1), .image = UINT32_MAX };
        Prog__FbxNode *opacity = Prog__FbxSetting(materialNodes.v[i], S("Opacity")), *transparency = Prog__FbxSetting(materialNodes.v[i], S("TransparencyFactor"));
        if (opacity || transparency) Prog__MeshAlpha(&looks[i], opacity ? (f32)Prog__FbxNumberAt(opacity, 4) : 1 - (f32)Prog__FbxNumberAt(transparency, 4));
        if (diffuse[i] == UINT64_MAX) continue;
        const Prog__FbxNode *texture = textures.v[diffuse[i]], *clip = video[diffuse[i]] != UINT64_MAX ? videos.v[video[diffuse[i]]] : NULL;
        String relative = Prog__FbxStringAt(Prog__FbxChild(texture->first, S("RelativeFilename")), 0), absolute = Prog__FbxStringAt(Prog__FbxChild(texture->first, S("FileName")), 0);
        Prog__FbxProperty content = {0};
        if (clip && Prog__FbxPropertyAt(Prog__FbxChild(clip->first, S("Content")), 0, &content) && content.type == 'R' && content.length) {
            looks[i].image = Prog__MeshImage(arena, mesh, relative.length ? relative : absolute, StrMake((const char *)content.data, content.length));
        }
        if (looks[i].image == UINT32_MAX && relative.length) looks[i].image = Prog__MeshImage(arena, mesh, relative, (String){0});
        if (looks[i].image == UINT32_MAX && absolute.length) looks[i].image = Prog__MeshImage(arena, mesh, absolute, (String){0});
        // A picture is drawn as it is.
        if (looks[i].image != UINT32_MAX) looks[i].bare = looks[i].color, looks[i].color = 0;
    }
    Prog__FbxInflateAll(arena, (Prog__FbxNode **)geometries.v, geometries.header.count);
    for (u64 i = 0; i + 1 < uses.header.count && !P_IsCancelled(cancel); i += 2) {
        const Prog__FbxModel *model = &models.v[uses.v[i + 1]];
        // The model's materials, in the order they were connected, which the geometry's material indices count in.
        struct { ArrayHeader header; Prog_MeshPart *v; } own = {0};
        for (u64 k = 0; k + 1 < owned.header.count; k += 2) if (owned.v[k + 1] == uses.v[i + 1]) ArrayPush(arena, own, looks[owned.v[k]]);
        Prog__Affine place = Prog__AffineMultiply(Prog__FbxPlacement(model->node, false), Prog__FbxPlacement(model->node, true));
        u64 above = 0;
        for (u32 depth = 0; depth < 64 && model->parent && MapTryGet(modelAt, model->parent, &above); ++depth) {
            model = &models.v[above];
            place = Prog__AffineMultiply(Prog__FbxPlacement(model->node, false), place);
        }
        Prog__FbxGeometry(arena, geometries.v[uses.v[i]], &place, own.v, own.header.count, mesh);
    }
    for (u64 i = 0; i < geometries.header.count && !P_IsCancelled(cancel); ++i) if (!placed[i]) Prog__FbxGeometry(arena, geometries.v[i], &Prog__AffineIdentity, NULL, 0, mesh);
    return !P_IsCancelled(cancel) && mesh->indices.header.count != 0;
}

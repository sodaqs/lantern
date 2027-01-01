// glTF: a JSON scene of nodes and meshes whose triangles are in buffers, inside a .glb or in files or data URIs next to a .gltf. Plain float
// positions are read; meshes compressed by an extension are left out. Its JSON reader serves the MCP server too.

typedef struct Prog__JsonList { ArrayHeader header; Prog__Json **v; } Prog__JsonList;

function void Prog__JsonSkip(const char **at, const char *end)
{
    const char *p = *at;
    while (p < end && (Prog__IsSpace(*p) || *p == '\n')) ++p;
    *at = p;
}

function b32 Prog__JsonString(const char **at, const char *end, String *out)
{
    const char *p = *at;
    if (p >= end || *p != '"') return false;
    const char *start = ++p;
    while (p < end && *p != '"') p += *p == '\\' ? 2 : 1;
    if (p >= end) return false;
    *out = StrMake(start, (u64)(p - start));
    *at = p + 1;
    return true;
}

function Prog__Json *Prog__JsonValue(Arena *arena, const char **at, const char *end, u32 depth)
{
    Prog__JsonSkip(at, end);
    const char *p = *at;
    if (p >= end || depth > 64) return NULL;
    const char *begin = p;
    Prog__Json *node = ArenaPushStruct(arena, Prog__Json);
    if (*p == '{' || *p == '[') {
        char close = *p == '{' ? '}' : ']';
        node->kind = (u8)*p++;
        Prog__JsonList members = {0};
        for (;;) {
            Prog__JsonSkip(&p, end);
            if (p < end && *p == close && !members.header.count) {
                ++p;
                break;
            }
            String key = {0};
            if (close == '}') {
                if (!Prog__JsonString(&p, end, &key)) return NULL;
                Prog__JsonSkip(&p, end);
                if (p >= end || *p != ':') return NULL;
                ++p;
            }
            Prog__Json *member = Prog__JsonValue(arena, &p, end, depth + 1);
            if (!member) return NULL;
            member->key = key;
            ArrayPush(arena, members, member);
            Prog__JsonSkip(&p, end);
            if (p < end && *p == ',') {
                ++p;
            } else if (p < end && *p == close) {
                ++p;
                break;
            } else {
                return NULL;
            }
        }
        node->items = members.v;
        node->count = members.header.count;
    } else if (*p == '"') {
        node->kind = '"';
        if (!Prog__JsonString(&p, end, &node->text)) return NULL;
    } else {
        const char *start = p;
        while (p < end && *p != ',' && *p != '}' && *p != ']' && !Prog__IsSpace(*p) && *p != '\n') ++p;
        if (p == start) return NULL;
        node->kind = 'v';
        node->text = StrMake(start, (u64)(p - start));
    }
    node->raw = StrMake(begin, (u64)(p - begin));
    *at = p;
    return node;
}

function Prog__Json *Prog__JsonGet(const Prog__Json *object, String key)
{
    if (object && object->kind == '{') {
        for (u64 i = 0; i < object->count; ++i) if (StrIsEqual(object->items[i]->key, key)) return object->items[i];
    }
    return NULL;
}

function Prog__Json *Prog__JsonAt(const Prog__Json *array, f64 index)
{
    return array && array->kind == '[' && index >= 0 && index < (f64)array->count ? array->items[(u64)index] : NULL;
}

function f64 Prog__JsonNumber(const Prog__Json *node, f64 fallback)
{
    f64 value = fallback;
    if (node && node->kind == 'v') {
        const char *p = node->text.value;
        if (!Prog__Number(&p, p + node->text.length, &value)) value = fallback;
    }
    return value;
}

// A whole count or offset, or `fallback` for none; UINT64_MAX for one that is negative or too large to be real.
function u64 Prog__JsonCount(const Prog__Json *node, u64 fallback)
{
    if (!node) return fallback;
    f64 value = Prog__JsonNumber(node, -1);
    return value >= 0 && value < 1e15 ? (u64)value : UINT64_MAX;
}

typedef struct Prog__Gltf {
    const Prog__Json *root;
    String *buffers;
    u64 bufferCount;
    u64 *visits;  // the nodes gone through, which a node listing itself twice would make billions of
} Prog__Gltf;

function u8 Prog__Base64(char c)
{
    return (u8)(c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : 64);
}

function i32 Prog__Hex(char c)
{
    char lower = (char)(c | 0x20);
    return c >= '0' && c <= '9' ? c - '0' : lower >= 'a' && lower <= 'f' ? lower - 'a' + 10 : -1;
}

function String Prog__DecodeBase64(Arena *arena, String text)
{
    u8 *out = ArenaPushArrayNoZero(arena, text.length / 4 * 3 + 3, u8);
    u64 length = 0;
    u32 bits = 0, have = 0;
    for (u64 i = 0; i < text.length; ++i) {
        u8 value = Prog__Base64(text.value[i]);
        if (value == 64) continue;
        bits = (bits << 6) | value;
        have += 6;
        if (have >= 8) {
            have -= 8;
            out[length++] = (u8)(bits >> have);
        }
    }
    return StrMake((const char *)out, length);
}

// A URI's file name with its %XX escapes undone.
function String Prog__UriName(Arena *arena, String text)
{
    char *name = ArenaPushArrayNoZero(arena, Max(text.length, (u64)1), char);
    u64 n = 0;
    for (u64 i = 0; i < text.length; ++i) {
        i32 high = i + 2 < text.length ? Prog__Hex(text.value[i + 1]) : -1, low = i + 2 < text.length ? Prog__Hex(text.value[i + 2]) : -1;
        if (text.value[i] == '%' && high >= 0 && low >= 0) {
            name[n++] = (char)(high * 16 + low);
            i += 2;
        } else {
            name[n++] = text.value[i];
        }
    }
    return StrMake(name, n);
}

// A data URI's bytes; empty for another URI.
function String Prog__DataUri(Arena *arena, String text)
{
    if (text.length <= 5 || MemCompare(text.value, "data:", 5) != 0) return (String){0};
    Index comma = StrIndexChar(text, ',', SSF_None);
    return comma.exists ? Prog__DecodeBase64(arena, StrFrom(text, comma.value + 1)) : (String){0};
}

// A buffer's bytes: the .glb's own chunk, a data URI's, or a file's next to the .gltf.
function String Prog__GltfBuffer(Arena *arena, String path, const Prog__Json *buffer, String glb)
{
    String result = {0};
    const Prog__Json *uri = Prog__JsonGet(buffer, S("uri"));
    u64 length = Prog__JsonCount(Prog__JsonGet(buffer, S("byteLength")), 0);
    if (!uri) return glb;
    if (uri->kind != '"' || length == UINT64_MAX) return result;
    if (StrIsEqual(StrFromTo(uri->text, 0, 5), S("data:"))) return Prog__DataUri(arena, uri->text);
    String file = Prog_JoinPath(arena, Prog_ParentPath(path), Prog__UriName(arena, uri->text));
    if (!P_ReadFileStart(arena, file, length, &result) || result.length < length) result = (String){0};
    return result;
}

// Accessor `index`'s elements: `count` of them `stride` bytes apart from `bytes`, checked to lie inside their buffer; false for one that does
// not, or that is sparse or has no buffer view, as an extension's compressed data has.
function b32 Prog__GltfAccessor(const Prog__Gltf *gltf, const Prog__Json *index, u32 *componentType, u32 *components, const u8 **bytes, u64 *count, u64 *stride)
{
    const Prog__Json *accessor = Prog__JsonAt(Prog__JsonGet(gltf->root, S("accessors")), Prog__JsonNumber(index, -1));
    const Prog__Json *view = Prog__JsonAt(Prog__JsonGet(gltf->root, S("bufferViews")), Prog__JsonNumber(Prog__JsonGet(accessor, S("bufferView")), -1));
    if (!accessor || !view || Prog__JsonGet(accessor, S("sparse"))) return false;
    u64 buffer = Prog__JsonCount(Prog__JsonGet(view, S("buffer")), UINT64_MAX), viewOffset = Prog__JsonCount(Prog__JsonGet(view, S("byteOffset")), 0);
    u64 viewLength = Prog__JsonCount(Prog__JsonGet(view, S("byteLength")), UINT64_MAX), offset = Prog__JsonCount(Prog__JsonGet(accessor, S("byteOffset")), 0);
    *count = Prog__JsonCount(Prog__JsonGet(accessor, S("count")), UINT64_MAX);
    *componentType = (u32)Prog__JsonNumber(Prog__JsonGet(accessor, S("componentType")), 0);
    const Prog__Json *type = Prog__JsonGet(accessor, S("type"));
    String name = type && type->kind == '"' ? type->text : (String){0};
    *components = StrIsEqual(name, S("SCALAR")) ? 1 : StrIsEqual(name, S("VEC2")) ? 2 : StrIsEqual(name, S("VEC3")) ? 3 : StrIsEqual(name, S("VEC4")) ? 4 : 0;
    u64 componentSize = *componentType == 5120 || *componentType == 5121 ? 1 : *componentType == 5122 || *componentType == 5123 ? 2
                      : *componentType == 5125 || *componentType == 5126 ? 4 : 0;
    u64 element = componentSize * *components;
    *stride = Prog__JsonCount(Prog__JsonGet(view, S("byteStride")), 0);
    if (!*stride) *stride = element;
    if (!element || buffer >= gltf->bufferCount || viewOffset == UINT64_MAX || viewLength == UINT64_MAX || offset == UINT64_MAX || *count == UINT64_MAX ||
        *stride == UINT64_MAX || *stride > 255 || viewOffset > gltf->buffers[buffer].length || viewLength > gltf->buffers[buffer].length - viewOffset) return false;
    // The last element ends inside the view: (count - 1) * stride + element <= room.
    u64 room = offset <= viewLength ? viewLength - offset : 0;
    if (offset > viewLength || (*count && (element > room || *count - 1 > (room - element) / *stride))) return false;
    *bytes = (const u8 *)gltf->buffers[buffer].value + viewOffset + offset;
    return true;
}

// Component `k` of an element at `at`, as a float: a float's own value, or a normalized integer's from 0 to 1, or -1 to 1 when signed.
function f32 Prog__GltfComponent(const u8 *at, u32 type, u32 k)
{
    switch (type) {
        case 5126: { f32 v; MemCopy(&v, at + k * 4, 4); return v; }
        case 5121: return (f32)at[k] / 255.0f;
        case 5120: return MaxF32((f32)(i8)at[k] / 127.0f, -1);
        case 5123: { u16 v; MemCopy(&v, at + k * 2, 2); return (f32)v / 65535.0f; }
        case 5122: { i16 v; MemCopy(&v, at + k * 2, 2); return MaxF32((f32)v / 32767.0f, -1); }
        default: return 0;
    }
}

// The picture a material's texture info names, through its texture's image: in a buffer view, a data URI or a file next to the .gltf.
function u32 Prog__GltfImage(Arena *arena, const Prog__Gltf *gltf, const Prog__Json *info, Prog_Mesh *out)
{
    const Prog__Json *texture = Prog__JsonAt(Prog__JsonGet(gltf->root, S("textures")), Prog__JsonNumber(Prog__JsonGet(info, S("index")), -1));
    f64 source = Prog__JsonNumber(Prog__JsonGet(texture, S("source")), -1);
    // The extensions that keep the picture in a newer format still have it in a fallback source most of the time.
    const Prog__Json *image = Prog__JsonAt(Prog__JsonGet(gltf->root, S("images")), source);
    if (!image || !out->imageSide) return UINT32_MAX;
    const Prog__Json *uri = Prog__JsonGet(image, S("uri"));
    String key = StrFormat(arena, "#%u", (u32)source);
    if (uri && uri->kind == '"' && !StrIsEqual(StrFromTo(uri->text, 0, 5), S("data:"))) return Prog__MeshImage(arena, out, Prog__UriName(arena, uri->text), (String){0});
    if (uri && uri->kind == '"') return Prog__MeshImage(arena, out, key, Prog__DataUri(arena, uri->text));
    const Prog__Json *view = Prog__JsonAt(Prog__JsonGet(gltf->root, S("bufferViews")), Prog__JsonNumber(Prog__JsonGet(image, S("bufferView")), -1));
    u64 buffer = Prog__JsonCount(Prog__JsonGet(view, S("buffer")), UINT64_MAX), offset = Prog__JsonCount(Prog__JsonGet(view, S("byteOffset")), 0);
    u64 length = Prog__JsonCount(Prog__JsonGet(view, S("byteLength")), UINT64_MAX);
    if (!view || buffer >= gltf->bufferCount || offset > gltf->buffers[buffer].length || length > gltf->buffers[buffer].length - offset) return UINT32_MAX;
    return Prog__MeshImage(arena, out, key, StrMake(gltf->buffers[buffer].value + offset, length));
}

function void Prog__GltfMesh(Arena *arena, const Prog__Gltf *gltf, const Prog__Json *mesh, const Prog__Affine *place, Prog_Mesh *out)
{
    const Prog__Json *primitives = Prog__JsonGet(mesh, S("primitives"));
    for (u64 i = 0; primitives && i < primitives->count; ++i) {
        const Prog__Json *primitive = primitives->items[i];
        if (Prog__JsonNumber(Prog__JsonGet(primitive, S("mode")), 4) != 4) continue;
        u32 type = 0, components = 0;
        const u8 *bytes = NULL;
        u64 count = 0, stride = 0;
        const Prog__Json *attributes = Prog__JsonGet(primitive, S("attributes"));
        if (!Prog__GltfAccessor(gltf, Prog__JsonGet(attributes, S("POSITION")), &type, &components, &bytes, &count, &stride) || type != 5126 || components != 3) continue;
        u64 base = out->positions.header.count / 3;
        if (base + count >= UINT32_MAX) return;
        f32 *v = ArrayAdd(arena, out->positions, count * 3);
        for (u64 k = 0; k < count; ++k) {
            f32 xyz[3];
            MemCopy(xyz, bytes + k * stride, 12);
            Prog__MeshPoint(v + k * 3, place, xyz[0], xyz[1], xyz[2]);
        }
        // Its material's base color and picture, or the older specular-glossiness one's diffuse ones, and the texture coordinates the
        // picture is drawn by.
        const Prog__Json *material = Prog__JsonAt(Prog__JsonGet(gltf->root, S("materials")), Prog__JsonNumber(Prog__JsonGet(primitive, S("material")), -1));
        const Prog__Json *pbr = Prog__JsonGet(material, S("pbrMetallicRoughness"));
        const Prog__Json *factor = Prog__JsonGet(pbr, S("baseColorFactor")), *info = Prog__JsonGet(pbr, S("baseColorTexture"));
        const Prog__Json *glossy = Prog__JsonGet(Prog__JsonGet(material, S("extensions")), S("KHR_materials_pbrSpecularGlossiness"));
        if (glossy && !pbr) factor = Prog__JsonGet(glossy, S("diffuseFactor")), info = Prog__JsonGet(glossy, S("diffuseTexture"));
        u32 color = 0, image = UINT32_MAX;
        b32 blended = false;
        if (material) {
            color = Prog__LinearColor((f32)Prog__JsonNumber(Prog__JsonAt(factor, 0), 1), (f32)Prog__JsonNumber(Prog__JsonAt(factor, 1), 1),
                                      (f32)Prog__JsonNumber(Prog__JsonAt(factor, 2), 1), 1);
            if (info) image = Prog__GltfImage(arena, gltf, info, out);
            const Prog__Json *mode = Prog__JsonGet(material, S("alphaMode"));
            blended = mode && mode->kind == '"' && StrIsEqual(mode->text, S("BLEND"));
        }
        Prog_MeshPart look = { .color = color, .image = image };
        if (blended) {
            Prog__MeshAlpha(&look, (f32)Prog__JsonNumber(Prog__JsonAt(factor, 3), 1));
            look.blend = true;
        }
        Prog__MeshLook(arena, out, &look);
        // The picture's place on its coordinates, as KHR_texture_transform moves, turns and scales it: offset * rotation * scale, which may
        // take another set of coordinates.
        const Prog__Json *transform = Prog__JsonGet(Prog__JsonGet(info, S("extensions")), S("KHR_texture_transform"));
        f64 texCoord = Prog__JsonNumber(Prog__JsonGet(transform, S("texCoord")), Prog__JsonNumber(Prog__JsonGet(info, S("texCoord")), 0));
        f32 offset[2] = { (f32)Prog__JsonNumber(Prog__JsonAt(Prog__JsonGet(transform, S("offset")), 0), 0), (f32)Prog__JsonNumber(Prog__JsonAt(Prog__JsonGet(transform, S("offset")), 1), 0) };
        f32 scale[2] = { (f32)Prog__JsonNumber(Prog__JsonAt(Prog__JsonGet(transform, S("scale")), 0), 1), (f32)Prog__JsonNumber(Prog__JsonAt(Prog__JsonGet(transform, S("scale")), 1), 1) };
        f32 turn = (f32)Prog__JsonNumber(Prog__JsonGet(transform, S("rotation")), 0), c = cosf(turn), s = sinf(turn);
        String set = StrFormat(arena, "TEXCOORD_%u", (u32)texCoord);
        u64 n = 0;
        if (image != UINT32_MAX && Prog__GltfAccessor(gltf, Prog__JsonGet(attributes, set), &type, &components, &bytes, &n, &stride) && components == 2) {
            f32 *uvs = Prog__MeshUvs(arena, out) + base * 2;
            for (u64 k = 0; k < Min(n, count); ++k) {
                f32 u = Prog__GltfComponent(bytes + k * stride, type, 0) * scale[0], v = Prog__GltfComponent(bytes + k * stride, type, 1) * scale[1];
                uvs[k * 2] = c * u + s * v + offset[0];
                uvs[k * 2 + 1] = -s * u + c * v + offset[1];
            }
        }
        // Its vertices' colors, linear as glTF keeps them.
        if (Prog__GltfAccessor(gltf, Prog__JsonGet(attributes, S("COLOR_0")), &type, &components, &bytes, &n, &stride) && (components == 3 || components == 4)) {
            u32 *colors = Prog__MeshColors(arena, out) + base;
            for (u64 k = 0; k < Min(n, count); ++k) {
                const u8 *at = bytes + k * stride;
                colors[k] = Prog__LinearColor(Prog__GltfComponent(at, type, 0), Prog__GltfComponent(at, type, 1), Prog__GltfComponent(at, type, 2), 1);
            }
        }
        const Prog__Json *indices = Prog__JsonGet(primitive, S("indices"));
        const u8 *corners = NULL;
        u64 cornerCount = 0, cornerStride = 0;
        if (!indices) {
            u32 *t = ArrayAdd(arena, out->indices, count / 3 * 3);
            for (u64 k = 0; k < count / 3 * 3; ++k) t[k] = (u32)(base + k);
        } else if (Prog__GltfAccessor(gltf, indices, &type, &components, &corners, &cornerCount, &cornerStride) && components == 1 && (type == 5121 || type == 5123 || type == 5125)) {
            u32 *t = ArrayAdd(arena, out->indices, cornerCount / 3 * 3);
            for (u64 k = 0; k < cornerCount / 3 * 3; ++k) {
                u32 corner = 0;
                if (type == 5121) corner = corners[k * cornerStride];
                else if (type == 5123) {
                    u16 value;
                    MemCopy(&value, corners + k * cornerStride, 2);
                    corner = value;
                } else {
                    MemCopy(&corner, corners + k * cornerStride, 4);
                }
                t[k] = corner < count ? (u32)(base + corner) : UINT32_MAX;
            }
        }
    }
}

function void Prog__GltfNode(Arena *arena, const Prog__Gltf *gltf, const Prog__Json *node, Prog__Affine parent, u32 depth, const P_CancelToken *cancel, Prog_Mesh *out)
{
    if (!node || depth > 32 || ++*gltf->visits > Prog__ModelVisits || P_IsCancelled(cancel)) return;
    Prog__Affine local = Prog__AffineIdentity;
    const Prog__Json *matrix = Prog__JsonGet(node, S("matrix"));
    if (matrix && matrix->count == 16) {
        // Stored column after column.
        for (u32 row = 0; row < 3; ++row) {
            for (u32 column = 0; column < 4; ++column) local.m[row * 4 + column] = (f32)Prog__JsonNumber(matrix->items[column * 4 + row], 0);
        }
    } else {
        f32 t[3] = { 0, 0, 0 }, q[4] = { 0, 0, 0, 1 }, s[3] = { 1, 1, 1 };
        const Prog__Json *translation = Prog__JsonGet(node, S("translation")), *rotation = Prog__JsonGet(node, S("rotation")), *scale = Prog__JsonGet(node, S("scale"));
        for (u32 i = 0; i < 3; ++i) t[i] = (f32)Prog__JsonNumber(Prog__JsonAt(translation, (f64)i), t[i]);
        for (u32 i = 0; i < 4; ++i) q[i] = (f32)Prog__JsonNumber(Prog__JsonAt(rotation, (f64)i), q[i]);
        for (u32 i = 0; i < 3; ++i) s[i] = (f32)Prog__JsonNumber(Prog__JsonAt(scale, (f64)i), s[i]);
        local = Prog__AffineCompose(t, q, s);
    }
    Prog__Affine place = Prog__AffineMultiply(parent, local);
    const Prog__Json *mesh = Prog__JsonAt(Prog__JsonGet(gltf->root, S("meshes")), Prog__JsonNumber(Prog__JsonGet(node, S("mesh")), -1));
    if (mesh) Prog__GltfMesh(arena, gltf, mesh, &place, out);
    const Prog__Json *children = Prog__JsonGet(node, S("children")), *nodes = Prog__JsonGet(gltf->root, S("nodes"));
    for (u64 i = 0; children && i < children->count; ++i) {
        Prog__GltfNode(arena, gltf, Prog__JsonAt(nodes, Prog__JsonNumber(children->items[i], -1)), place, depth + 1, cancel, out);
    }
}

function b32 Prog__ReadGltf(Arena *arena, String path, String data, b32 binary, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    String json = data, glb = {0};
    if (binary) {
        // A 12-byte header, then chunks of a length, a type and the bytes: the JSON first, then the binary buffer.
        const u8 *bytes = (const u8 *)data.value;
        u32 magic = 0, length = 0, type = 0;
        if (data.length < 20) return false;
        MemCopy(&magic, bytes, 4);
        if (magic != 0x46546C67) return false;
        json = (String){0};
        for (u64 at = 12; at + 8 <= data.length;) {
            MemCopy(&length, bytes + at, 4);
            MemCopy(&type, bytes + at + 4, 4);
            if (length > data.length - at - 8) return false;
            String chunk = StrMake(data.value + at + 8, length);
            if (type == 0x4E4F534A && !json.length) json = chunk;
            else if (type == 0x004E4942 && !glb.length) glb = chunk;
            at += 8 + ((u64)length + 3) / 4 * 4;
        }
    }
    const char *p = json.value;
    u64 visits = 0;
    Prog__Gltf gltf = { .root = Prog__JsonValue(arena, &p, json.value + json.length, 0), .visits = &visits };
    if (!gltf.root || gltf.root->kind != '{') return false;
    const Prog__Json *buffers = Prog__JsonGet(gltf.root, S("buffers"));
    gltf.bufferCount = buffers && buffers->kind == '[' ? buffers->count : 0;
    gltf.buffers = ArenaPushArray(arena, gltf.bufferCount + 1, String);
    for (u64 i = 0; i < gltf.bufferCount && !P_IsCancelled(cancel); ++i) gltf.buffers[i] = Prog__GltfBuffer(arena, path, buffers->items[i], i == 0 ? glb : (String){0});
    const Prog__Json *scenes = Prog__JsonGet(gltf.root, S("scenes")), *nodes = Prog__JsonGet(gltf.root, S("nodes"));
    const Prog__Json *scene = Prog__JsonAt(scenes, Prog__JsonNumber(Prog__JsonGet(gltf.root, S("scene")), 0));
    const Prog__Json *roots = Prog__JsonGet(scene, S("nodes"));
    if (roots) {
        for (u64 i = 0; i < roots->count; ++i) Prog__GltfNode(arena, &gltf, Prog__JsonAt(nodes, Prog__JsonNumber(roots->items[i], -1)), Prog__AffineIdentity, 0, cancel, mesh);
    } else {
        // Without a scene, each mesh once where it stands.
        const Prog__Json *meshes = Prog__JsonGet(gltf.root, S("meshes"));
        for (u64 i = 0; meshes && i < meshes->count; ++i) Prog__GltfMesh(arena, &gltf, meshes->items[i], &Prog__AffineIdentity, mesh);
    }
    return !P_IsCancelled(cancel) && mesh->indices.header.count != 0;
}

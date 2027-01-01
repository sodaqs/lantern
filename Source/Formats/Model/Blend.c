// Blender: the meshes of a .blend's mesh objects, placed by their location, rotation, scale and parents.
// A .blend holds its structs as Blender laid them out, and describes them in its SDNA block, so fields are found by name there rather than
// at offsets of one version. Blender 5 keeps a mesh's positions and corners as named attributes, Blender 3.4 to 4.x as named custom data
// layers, and older ones in vertex, face and loop structs; all three are read. Files saved compressed are zstd frames, or gzip before 3.0.

// Compressed .blend files are zstd frames.
#pragma push_macro("function")
#pragma push_macro("global")
#undef function
#undef global
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#else
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#endif
// Hidden, so that a system library loaded at run time, as libarchive's zstd on Linux, does not take these for its own functions.
#define ZSTDLIB_VISIBLE __attribute__((visibility("hidden")))
#define ZSTDERRORLIB_VISIBLE __attribute__((visibility("hidden")))
#include "Lib/zstd/zstddeclib.c"
#undef ERROR
#undef MIN
#undef MAX
#undef KB
#undef MB
#undef GB
#undef LIKELY
#undef UNLIKELY
#if defined(__clang__)
#pragma clang diagnostic pop
#else
#pragma GCC diagnostic pop
#endif
#pragma pop_macro("global")
#pragma pop_macro("function")

function u32 Prog__Read32(const u8 *at) { return (u32)at[0] | (u32)at[1] << 8 | (u32)at[2] << 16 | (u32)at[3] << 24; }
function u64 Prog__Read64(const u8 *at) { return (u64)Prog__Read32(at) | (u64)Prog__Read32(at + 4) << 32; }

// Blender's zstd frames, each a megabyte or so unpacked, shared out to lanes as they finish the last.
typedef struct Prog__BlendFrames {
    const u8 *in;
    u8 *out;
    const u64 *from, *to;  // each frame's place in the file and in the output, with one past the last
    u64 count;
    atomic_uint_fast64_t next;
    atomic_bool failed;
} Prog__BlendFrames;

function void Prog__BlendFrameLane(void *user, u32 lane)
{
    (void)lane;
    Prog__BlendFrames *frames = user;
    // What the decoder needs for a frame, made once for all of the lane's.
    ZSTD_DCtx *decoder = ZSTD_createDCtx();
    if (!decoder) atomic_store(&frames->failed, true);
    for (u64 i; !atomic_load(&frames->failed) && (i = atomic_fetch_add(&frames->next, 1)) < frames->count;) {
        u64 unpacked = frames->to[i + 1] - frames->to[i];
        // An error is a size no frame has.
        if (ZSTD_decompressDCtx(decoder, frames->out + frames->to[i], unpacked, frames->in + frames->from[i], frames->from[i + 1] - frames->from[i]) != unpacked) atomic_store(&frames->failed, true);
    }
    ZSTD_freeDCtx(decoder);
}

// The decompressed file: zstd frames laid out by the seek table at their end, as Blender writes them, or one frame; gzip; or as it is.
function String Prog__BlendInflate(Arena *arena, String data)
{
    const u8 *d = (const u8 *)data.value;
    if (data.length >= 4 && Prog__Read32(d) == 0xFD2FB528) {
        // The seek table's footer: its frame count, a descriptor whose high bit adds checksums to its entries, and its magic.
        u64 frames = 0, entry = 8, table = 0;
        if (data.length >= 9 && Prog__Read32(d + data.length - 4) == 0x8F92EAB1) {
            frames = Prog__Read32(d + data.length - 9);
            entry = (d[data.length - 5] & 0x80) ? 12 : 8;
            if (frames * entry + 9 + 8 > data.length) frames = 0;
            else table = data.length - 9 - frames * entry;
        }
        u64 total = 0;
        for (u64 i = 0; i < frames; ++i) total += Prog__Read32(d + table + i * entry + 4);
        // From the frame's header; one that is broken or does not say it is a size past every limit.
        if (!frames) total = ZSTD_getFrameContentSize(data.value, data.length);
        if (!total || total > Prog_ModelMaxBytes * 4) return (String){0};
        u8 *out = ArenaPushArrayNoZero(arena, total, u8);
        Scratch scratch = GetScratchEx(arena);
        // One frame without a seek table is the whole file.
        u64 count = Max(frames, UINT64_C(1));
        u64 *from = ArenaPushArrayNoZero(scratch.arena, count + 1, u64), *to = ArenaPushArrayNoZero(scratch.arena, count + 1, u64);
        from[0] = to[0] = 0;
        if (!frames) from[1] = table = data.length, to[1] = total;
        for (u64 i = 0; i < frames; ++i) {
            from[i + 1] = from[i] + Prog__Read32(d + table + i * entry);
            to[i + 1] = to[i] + Prog__Read32(d + table + i * entry + 4);
        }
        Prog__BlendFrames work = { .in = d, .out = out, .from = from, .to = to, .count = count };
        if (from[count] > table) work.failed = true;
        // The frames stand alone, so they unpack side by side.
        else P_RunLanes((u32)Min((u64)Max(1u, Min(P_ProcessorCount(), 8u)), count), Prog__BlendFrameLane, &work);
        ReleaseScratch(scratch);
        return atomic_load(&work.failed) ? (String){0} : StrMake((const char *)out, total);
    }
    if (data.length >= 18 && d[0] == 0x1F && d[1] == 0x8B && d[2] == 8) {
        // gzip: its header, with the optional parts its flags name, then deflate; the last 4 bytes hold the size modulo 4 GB.
        u8 flags = d[3];
        u64 at = 10;
        if (flags & 4) at += 2 + (u64)(d[at] | d[at + 1] << 8);
        if (flags & 8) while (at < data.length && d[at++]) {}
        if (flags & 16) while (at < data.length && d[at++]) {}
        if (flags & 2) at += 2;
        u64 size = Prog__Read32(d + data.length - 4);
        if (at >= data.length || !size || size > Prog_ModelMaxBytes * 4) return (String){0};
        char *out = ArenaPushArrayNoZero(arena, size, char);
        i32 made = stbi_zlib_decode_noheader_buffer(out, (i32)size, (const char *)d + at, (i32)(data.length - at));
        return made > 0 ? StrMake(out, (u64)made) : (String){0};
    }
    return data;
}

// The block an old pointer was written for; NULL for a null pointer or one into no block. Blender 5 reuses addresses from one ID's data to
// the next, so a pointer in `owner` or its data is looked for among the data blocks written after it, up to the next ID, and else among
// the IDs.
function const Prog__BlendBlock *Prog__BlendAt(const Prog__Blend *blend, const Prog__BlendBlock *owner, u64 old)
{
    if (!old) return NULL;
    for (const Prog__BlendBlock *at = owner ? owner + 1 : NULL, *end = blend->blocks.v + blend->blocks.header.count; at && at < end && at->code == Prog__BlendCode('D', 'A', 'T', 'A'); ++at) {
        if (at->old == old) return at;
    }
    const u32 *index = MapGetPtrNull(blend->byOld, old);
    return index ? &blend->blocks.v[*index] : NULL;
}

// The struct type `name`'s index among the SDNA's structs, or UINT32_MAX.
function u32 Prog__BlendStruct(const Prog__Blend *blend, String name)
{
    for (u32 i = 0; i < blend->structCount; ++i) if (StrIsEqual(blend->types[blend->structs[i][0]], name)) return i;
    return UINT32_MAX;
}

// The offset and size in struct `index` of the field named `name`, without its pointer stars or array sizes; false when it has none.
function b32 Prog__BlendField(const Prog__Blend *blend, u32 index, String name, u64 *offset, u64 *size)
{
    if (index >= blend->structCount) return false;
    const u16 *s = blend->structs[index];
    u64 at = 0;
    for (u32 f = 0; f < s[1]; ++f) {
        String full = blend->names[s[3 + 2 * f]];
        u64 from = 0;
        while (from < full.length && (full.value[from] == '*' || full.value[from] == '(')) ++from;
        u64 to = from;
        while (to < full.length && full.value[to] != '[' && full.value[to] != ')') ++to;
        u64 count = 1;
        for (u64 k = to; k < full.length; ++k) {
            if (full.value[k] != '[') continue;
            u64 n = 0;
            while (++k < full.length && full.value[k] >= '0' && full.value[k] <= '9') n = Min(n * 10 + (u64)(full.value[k] - '0'), (u64)1 << 24);
            // No real field holds millions of items, and this bound keeps the offsets that follow far from wrapping around.
            count *= Max(n, (u64)1);
            if (count > (u64)1 << 24) return false;
        }
        b32 pointer = full.length && (full.value[0] == '*' || full.value[0] == '(');
        u64 bytes = (pointer ? blend->pointer : blend->typeSizes[s[2 + 2 * f]]) * count;
        if (StrIsEqual(StrFromTo(full, from, (i64)to), name)) {
            *offset = at, *size = bytes;
            return true;
        }
        at += bytes;
    }
    return false;
}

// A field of the struct at `base`, `limit` bytes long, read as a number, a pointer or floats; 0 when it is missing or past the end.
function u64 Prog__BlendPointer(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name)
{
    u64 offset, size;
    if (!Prog__BlendField(blend, type, name, &offset, &size) || offset + blend->pointer > limit) return 0;
    return blend->pointer == 8 ? Prog__Read64(base + offset) : Prog__Read32(base + offset);
}

function i64 Prog__BlendInt(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name)
{
    u64 offset, size;
    if (!Prog__BlendField(blend, type, name, &offset, &size) || offset + size > limit) return 0;
    if (size == 1) return (i8)base[offset];
    if (size == 2) return (i16)(base[offset] | base[offset + 1] << 8);
    if (size == 4) return (i32)Prog__Read32(base + offset);
    return (i64)Prog__Read64(base + offset);
}

function b32 Prog__BlendFloats(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name, f32 *out, u32 count)
{
    u64 offset, size;
    if (!Prog__BlendField(blend, type, name, &offset, &size) || size < count * 4 || offset + size > limit) return false;
    MemCopy(out, base + offset, count * 4);
    return true;
}

function b32 Prog__BlendParse(Arena *arena, String data, Prog__Blend *blend)
{
    const u8 *d = (const u8 *)data.value;
    if (data.length < 13 || !StrIsEqual(StrFromTo(data, 0, 7), S("BLENDER"))) return false;
    // Blender 5: "BLENDER17-01v0502", the header's size, its format and the version; before it "BLENDER-v402", the pointer size and the byte order.
    u64 at;
    b32 large = false;
    if (d[7] >= '0' && d[7] <= '9') {
        at = (u64)(d[7] - '0') * 10 + (u64)(d[8] - '0');
        large = d[10] == '0' && d[11] == '1';
        if (d[12] != 'v' || !large) return false;
        blend->pointer = 8;
    } else {
        if (d[8] != 'v') return false;
        at = 12;
        blend->pointer = d[7] == '-' ? 8 : 4;
    }
    const u8 *dna = NULL;
    u64 dnaLength = 0;
    u64 head = large ? 32 : blend->pointer == 8 ? 24 : 20;
    while (at + head <= data.length) {
        const u8 *h = d + at;
        Prog__BlendBlock block = { .code = Prog__Read32(h) };
        if (large) {
            block.sdna = Prog__Read32(h + 4), block.old = Prog__Read64(h + 8), block.length = Prog__Read64(h + 16), block.count = (u32)Prog__Read64(h + 24);
        } else {
            block.length = Prog__Read32(h + 4);
            block.old = blend->pointer == 8 ? Prog__Read64(h + 8) : Prog__Read32(h + 8);
            block.sdna = Prog__Read32(h + head - 8), block.count = Prog__Read32(h + head - 4);
        }
        if (block.length > data.length - at - head) break;
        block.data = d + at + head;
        at += head + block.length;
        if (block.code == Prog__BlendCode('E', 'N', 'D', 'B')) break;
        if (block.code == Prog__BlendCode('D', 'N', 'A', '1')) dna = block.data, dnaLength = block.length;
        ArrayPush(arena, blend->blocks, block);
    }
    if (!dna || dnaLength < 16 || Prog__Read32(dna) != Prog__BlendCode('S', 'D', 'N', 'A')) return false;
    // NAME, TYPE, TLEN and STRC, each four-byte aligned.
    u64 p = 4;
    if (Prog__Read32(dna + p) != Prog__BlendCode('N', 'A', 'M', 'E')) return false;
    blend->nameCount = Prog__Read32(dna + p + 4), p += 8;
    // Each name, type and struct takes a byte or more, so counts beyond the bytes left are made up.
    if (blend->nameCount > dnaLength - p) return false;
    blend->names = ArenaPushArray(arena, Max(blend->nameCount, 1u), String);
    for (u32 i = 0; i < blend->nameCount && p < dnaLength; ++i) {
        u64 end = p;
        while (end < dnaLength && dna[end]) ++end;
        blend->names[i] = StrMake((const char *)dna + p, end - p), p = end + 1;
    }
    p = (p + 3) & ~(u64)3;
    if (p + 8 > dnaLength || Prog__Read32(dna + p) != Prog__BlendCode('T', 'Y', 'P', 'E')) return false;
    blend->typeCount = Prog__Read32(dna + p + 4), p += 8;
    if (blend->typeCount > dnaLength - p) return false;
    blend->types = ArenaPushArray(arena, Max(blend->typeCount, 1u), String);
    for (u32 i = 0; i < blend->typeCount && p < dnaLength; ++i) {
        u64 end = p;
        while (end < dnaLength && dna[end]) ++end;
        blend->types[i] = StrMake((const char *)dna + p, end - p), p = end + 1;
    }
    p = (p + 3) & ~(u64)3;
    if (p + 4 + 2 * (u64)blend->typeCount > dnaLength || Prog__Read32(dna + p) != Prog__BlendCode('T', 'L', 'E', 'N')) return false;
    blend->typeSizes = ArenaPushArray(arena, Max(blend->typeCount, 1u), u16);
    for (u32 i = 0; i < blend->typeCount; ++i) blend->typeSizes[i] = (u16)(dna[p + 4 + 2 * i] | dna[p + 5 + 2 * i] << 8);
    p = (p + 4 + 2 * (u64)blend->typeCount + 3) & ~(u64)3;
    if (p + 8 > dnaLength || Prog__Read32(dna + p) != Prog__BlendCode('S', 'T', 'R', 'C')) return false;
    blend->structCount = Prog__Read32(dna + p + 4), p += 8;
    if (blend->structCount > dnaLength - p) return false;
    // Each struct as its type, its field count and its fields' types and names, the indices checked against the lists.
    blend->structs = ArenaPushArray(arena, Max(blend->structCount, 1u), u16 *);
    for (u32 i = 0; i < blend->structCount; ++i) {
        if (p + 4 > dnaLength) return false;
        u32 fields = (u32)(dna[p + 2] | dna[p + 3] << 8);
        if (p + 4 + 4 * (u64)fields > dnaLength) return false;
        u16 *s = blend->structs[i] = ArenaPushArray(arena, 2 + 2 * (u64)fields, u16);
        for (u32 k = 0; k < 2 + 2 * fields; ++k) s[k] = (u16)(dna[p + 2 * k] | dna[p + 2 * k + 1] << 8);
        if (s[0] >= blend->typeCount) return false;
        for (u32 f = 0; f < fields; ++f) if (s[2 + 2 * f] >= blend->typeCount || s[3 + 2 * f] >= blend->nameCount) return false;
        p += 4 + 4 * (u64)fields;
    }
    // Only the IDs, whose addresses stay unique; data blocks are found among their owner's.
    for (u64 i = 0; i < blend->blocks.header.count; ++i) {
        const Prog__BlendBlock *block = &blend->blocks.v[i];
        if (block->old && block->code != Prog__BlendCode('D', 'A', 'T', 'A')) MapPut(arena, blend->byOld, block->old, (u32)i);
    }
    return true;
}

// The text at `at` up to its first zero byte, at most `limit` long.
function String Prog__BlendName(const u8 *at, u64 limit)
{
    u64 length = 0;
    while (length < limit && at[length]) ++length;
    return StrMake((const char *)at, length);
}

// Attribute domains, as Blender 5 numbers them and as the custom data stores hold them before it.
enum { Prog__BlendOnPoint = 0, Prog__BlendOnFace = 2, Prog__BlendOnCorner = 3 };

function const Prog__BlendBlock *Prog__BlendAttribute(const Prog__Blend *blend, const Prog__BlendBlock *owner, u32 meshType, String store, String name, i32 *domain);

// The data an attribute or a custom data layer named `name` points at, at least `bytes` long.
function const u8 *Prog__BlendLayer(const Prog__Blend *blend, const Prog__BlendBlock *owner, u32 meshType, String store, String name, u64 bytes)
{
    i32 domain = 0;
    const Prog__BlendBlock *values = Prog__BlendAttribute(blend, owner, meshType, store, name, &domain);
    return values && values->length >= bytes ? values->data : NULL;
}

// The block of the data an attribute or custom data layer named `name` points at, with its domain: Blender 5's attributes hold an array
// struct and say their domain, and before it the store `store` it is in says it, or each of the four when `store` is empty.
function const Prog__BlendBlock *Prog__BlendAttribute(const Prog__Blend *blend, const Prog__BlendBlock *owner, u32 meshType, String store, String name, i32 *domain)
{
    const u8 *mesh = owner->data;
    u64 meshLength = owner->length;
    // Blender 5: the mesh's attribute storage, an array of attributes, each with its name, domain and an AttributeArray holding the data.
    u32 storageType = Prog__BlendStruct(blend, S("AttributeStorage")), attributeType = Prog__BlendStruct(blend, S("Attribute"));
    u32 arrayType = Prog__BlendStruct(blend, S("AttributeArray"));
    u64 storageAt, storageSize;
    if (storageType != UINT32_MAX && attributeType != UINT32_MAX && arrayType != UINT32_MAX && Prog__BlendField(blend, meshType, S("attribute_storage"), &storageAt, &storageSize) &&
        storageAt + storageSize <= meshLength) {
        const u8 *storage = mesh + storageAt;
        const Prog__BlendBlock *list = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, storageType, storage, storageSize, S("dna_attributes")));
        i64 count = Prog__BlendInt(blend, storageType, storage, storageSize, S("dna_attributes_num"));
        u64 stride = blend->typeSizes[blend->structs[attributeType][0]];
        for (i64 i = 0; list && stride && i < count && (u64)(i + 1) * stride <= list->length; ++i) {
            const u8 *attribute = list->data + (u64)i * stride;
            const Prog__BlendBlock *named = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, attributeType, attribute, stride, S("name")));
            if (!named || !StrIsEqual(Prog__BlendName(named->data, named->length), name)) continue;
            if (Prog__BlendInt(blend, attributeType, attribute, stride, S("storage_type")) != 0) return NULL;
            *domain = (i32)Prog__BlendInt(blend, attributeType, attribute, stride, S("domain"));
            const Prog__BlendBlock *array = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, attributeType, attribute, stride, S("data")));
            return array ? Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, arrayType, array->data, array->length, S("data"))) : NULL;
        }
    }
    // Blender 3.4 to 4.x: the custom data `store`'s layers, each with its name and data.
    u32 customType = Prog__BlendStruct(blend, S("CustomData")), layerType = Prog__BlendStruct(blend, S("CustomDataLayer"));
    u64 nameAt, nameSize;
    if (customType == UINT32_MAX || layerType == UINT32_MAX || !Prog__BlendField(blend, layerType, S("name"), &nameAt, &nameSize)) return NULL;
    local_persist const String stores[] = { SInit("vdata"), SInit("pdata"), SInit("ldata") };
    local_persist const i32 domains[] = { Prog__BlendOnPoint, Prog__BlendOnFace, Prog__BlendOnCorner };
    for (u32 s = 0; s < CArrayCount(stores); ++s) {
        u64 customAt, customSize;
        if ((store.length && !StrIsEqual(store, stores[s])) || !Prog__BlendField(blend, meshType, stores[s], &customAt, &customSize) || customAt + customSize > meshLength) continue;
        const u8 *custom = mesh + customAt;
        const Prog__BlendBlock *layers = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, customType, custom, customSize, S("layers")));
        i64 count = Prog__BlendInt(blend, customType, custom, customSize, S("totlayer"));
        u64 stride = blend->typeSizes[blend->structs[layerType][0]];
        for (i64 i = 0; layers && stride && i < count && (u64)(i + 1) * stride <= layers->length; ++i) {
            const u8 *layer = layers->data + (u64)i * stride;
            if (!StrIsEqual(Prog__BlendName(layer + nameAt, nameSize), name)) continue;
            *domain = domains[s];
            return Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, layerType, layer, stride, S("data")));
        }
    }
    return NULL;
}

// The text of a char array field, as a node's or socket's name.
function String Prog__BlendText(const Prog__Blend *blend, u32 type, const u8 *base, u64 limit, String name)
{
    u64 offset, size;
    return Prog__BlendField(blend, type, name, &offset, &size) && offset + size <= limit ? Prog__BlendName(base + offset, size) : (String){0};
}

// The picture of image block `image`: its packed file's bytes, or the file it names, which a path from "//" is next to the .blend.
function u32 Prog__BlendImage(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *image, Prog_Mesh *mesh)
{
    u32 imageType = Prog__BlendStruct(blend, S("Image")), packedType = Prog__BlendStruct(blend, S("PackedFile")), entryType = Prog__BlendStruct(blend, S("ImagePackedFile"));
    if (!image || image->sdna != imageType || !mesh->imageSide) return UINT32_MAX;
    String file = Prog__BlendText(blend, imageType, image->data, image->length, S("filepath"));
    if (!file.length) file = Prog__BlendText(blend, imageType, image->data, image->length, S("name"));
    // Packed since 2.8 as a list of files, one for each view or tile, and as one file before.
    const Prog__BlendBlock *packed = Prog__BlendAt(blend, image, Prog__BlendPointer(blend, imageType, image->data, image->length, S("packedfile")));
    const Prog__BlendBlock *entry = entryType != UINT32_MAX ? Prog__BlendAt(blend, image, Prog__BlendPointer(blend, imageType, image->data, image->length, S("packedfiles"))) : NULL;
    if (!packed && entry) packed = Prog__BlendAt(blend, image, Prog__BlendPointer(blend, entryType, entry->data, entry->length, S("packedfile")));
    if (packed && packedType != UINT32_MAX) {
        i64 size = Prog__BlendInt(blend, packedType, packed->data, packed->length, S("size"));
        const Prog__BlendBlock *bytes = Prog__BlendAt(blend, image, Prog__BlendPointer(blend, packedType, packed->data, packed->length, S("data")));
        if (bytes && size > 0 && (u64)size <= bytes->length) return Prog__MeshImage(arena, mesh, StrFormat(arena, "#%llx", (unsigned long long)image->old), StrMake((const char *)bytes->data, (u64)size));
    }
    return Prog__MeshImage(arena, mesh, file, (String){0});
}

// A material's look: what its surface shader's base color input is linked to from an image texture node, or that input's own color,
// linear, or the material's viewport color when it has no node tree.
function Prog_MeshPart Prog__BlendLook(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *material, Prog_Mesh *mesh)
{
    Prog_MeshPart result = { .image = UINT32_MAX };
    u32 materialType = Prog__BlendStruct(blend, S("Material")), treeType = Prog__BlendStruct(blend, S("bNodeTree")), nodeType = Prog__BlendStruct(blend, S("bNode"));
    u32 socketType = Prog__BlendStruct(blend, S("bNodeSocket")), linkType = Prog__BlendStruct(blend, S("bNodeLink")), rgbaType = Prog__BlendStruct(blend, S("bNodeSocketValueRGBA"));
    if (!material || material->sdna != materialType) return result;
    f32 rgb[3] = { 0.8f, 0.8f, 0.8f };
    Prog__BlendFloats(blend, materialType, material->data, material->length, S("r"), &rgb[0], 1);
    Prog__BlendFloats(blend, materialType, material->data, material->length, S("g"), &rgb[1], 1);
    Prog__BlendFloats(blend, materialType, material->data, material->length, S("b"), &rgb[2], 1);
    result.color = Prog__LinearColor(rgb[0], rgb[1], rgb[2], 1);
    const Prog__BlendBlock *tree = Prog__BlendAt(blend, material, Prog__BlendPointer(blend, materialType, material->data, material->length, S("nodetree")));
    if (!tree || tree->sdna != treeType || nodeType == UINT32_MAX || socketType == UINT32_MAX || linkType == UINT32_MAX) return result;
    // The surface shader and its color input: Principled's Base Color or Diffuse's Color.
    u64 socketOld = 0;
    const Prog__BlendBlock *socket = NULL;
    u32 steps = 0;
    for (const Prog__BlendBlock *node = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, treeType, tree->data, tree->length, S("nodes"))); node && !socket && steps < 4096;
         node = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, nodeType, node->data, node->length, S("next"))), ++steps) {
        String idname = Prog__BlendText(blend, nodeType, node->data, node->length, S("idname"));
        b32 principled = StrIsEqual(idname, S("ShaderNodeBsdfPrincipled"));
        if (!principled && !StrIsEqual(idname, S("ShaderNodeBsdfDiffuse"))) continue;
        u64 old = Prog__BlendPointer(blend, nodeType, node->data, node->length, S("inputs"));
        for (const Prog__BlendBlock *input = Prog__BlendAt(blend, tree, old); input && steps < 4096; ++steps) {
            String name = Prog__BlendText(blend, socketType, input->data, input->length, S("identifier"));
            if (StrIsEqual(name, principled ? S("Base Color") : S("Color"))) {
                socket = input, socketOld = old;
                break;
            }
            old = Prog__BlendPointer(blend, socketType, input->data, input->length, S("next"));
            input = Prog__BlendAt(blend, tree, old);
        }
    }
    if (!socket) return result;
    const Prog__BlendBlock *value = rgbaType != UINT32_MAX ? Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, socketType, socket->data, socket->length, S("default_value"))) : NULL;
    f32 rgba[4];
    if (value && Prog__BlendFloats(blend, rgbaType, value->data, value->length, S("value"), rgba, 4)) result.color = Prog__LinearColor(rgba[0], rgba[1], rgba[2], 1);
    // Principled's Alpha, the socket after its Base Color's among its inputs, left unlinked.
    u32 floatType = Prog__BlendStruct(blend, S("bNodeSocketValueFloat"));
    f32 alpha = 1;
    steps = 0;
    for (const Prog__BlendBlock *input = socket; input && floatType != UINT32_MAX && steps < 256; ++steps) {
        if (StrIsEqual(Prog__BlendText(blend, socketType, input->data, input->length, S("identifier")), S("Alpha"))) {
            const Prog__BlendBlock *number = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, socketType, input->data, input->length, S("default_value")));
            if (number) Prog__BlendFloats(blend, floatType, number->data, number->length, S("value"), &alpha, 1);
            break;
        }
        input = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, socketType, input->data, input->length, S("next")));
    }
    steps = 0;
    for (const Prog__BlendBlock *link = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, treeType, tree->data, tree->length, S("links"))); link && steps < 4096;
         link = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, linkType, link->data, link->length, S("next"))), ++steps) {
        if (Prog__BlendPointer(blend, linkType, link->data, link->length, S("tosock")) != socketOld) continue;
        const Prog__BlendBlock *from = Prog__BlendAt(blend, tree, Prog__BlendPointer(blend, linkType, link->data, link->length, S("fromnode")));
        if (!from || !StrIsEqual(Prog__BlendText(blend, nodeType, from->data, from->length, S("idname")), S("ShaderNodeTexImage"))) break;
        result.image = Prog__BlendImage(arena, blend, Prog__BlendAt(blend, NULL, Prog__BlendPointer(blend, nodeType, from->data, from->length, S("id"))), mesh);
        if (result.image != UINT32_MAX) result.bare = result.color, result.color = 0;
        break;
    }
    Prog__MeshAlpha(&result, alpha);
    return result;
}

// The color of element `at` of a color attribute, `bytes` long: four floats, linear, or four bytes, sRGB.
function u32 Prog__BlendColor(const Prog__BlendBlock *values, u64 at, u32 bytes)
{
    if (bytes == 16) {
        f32 c[4];
        MemCopy(c, values->data + at * 16, 16);
        return Prog__LinearColor(c[0], c[1], c[2], 1);
    }
    return Prog__Read32(values->data + at * 4) | 0xFF000000u;
}

// The pointer at slot `index` of the pointer array `slots`, or 0.
function u64 Prog__BlendSlot(const Prog__Blend *blend, const Prog__BlendBlock *slots, u32 index)
{
    if (!slots || (u64)(index + 1) * blend->pointer > slots->length) return 0;
    return blend->pointer == 8 ? Prog__Read64(slots->data + index * 8) : Prog__Read32(slots->data + index * 4);
}

// Mesh `block`'s polygons, in its own space, with its active texture coordinates and color attribute, each face's material slot below
// `lookCount`; false for a mesh of the layout before Blender 3.4, which has none of these.
function b32 Prog__BlendReadPolys(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *block, u32 lookCount, Prog__BlendPolys *out)
{
    *out = (Prog__BlendPolys){0};
    u32 meshType = Prog__BlendStruct(blend, S("Mesh"));
    if (meshType == UINT32_MAX || !block || block->sdna != meshType) return false;
    const u8 *mesh = block->data;
    u64 length = block->length;
    const Prog__BlendBlock *owner = block;
    i64 vertices = Prog__BlendInt(blend, meshType, mesh, length, S("totvert")), faces = Prog__BlendInt(blend, meshType, mesh, length, S("totpoly"));
    i64 corners = Prog__BlendInt(blend, meshType, mesh, length, S("totloop"));
    if (vertices <= 0 || faces <= 0 || corners <= 0 || vertices > (1 << 26) || corners > (1 << 28)) return false;
    const f32 *positions = (const f32 *)Prog__BlendLayer(blend, block, meshType, S("vdata"), S("position"), (u64)vertices * 12);
    const u8 *cornerVerts = Prog__BlendLayer(blend, block, meshType, S("ldata"), S(".corner_vert"), (u64)corners * 4);
    const Prog__BlendBlock *offsets = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("poly_offset_indices")));
    if (!positions || !cornerVerts || !offsets || offsets->length < (u64)(faces + 1) * 4) return false;
        i32 domain = 0;
        const Prog__BlendBlock *materialIndex = Prog__BlendAttribute(blend, owner, meshType, S("pdata"), S("material_index"), &domain);
        if (materialIndex && (domain != Prog__BlendOnFace || materialIndex->length < (u64)faces * 4)) materialIndex = NULL;
        // Its active texture coordinates, two floats for each corner, and its active color attribute, for each point or corner.
        const Prog__BlendBlock *named = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("active_uv_map_attribute")));
        String uvName = named ? Prog__BlendName(named->data, named->length) : S("UVMap");
        const Prog__BlendBlock *uvs = Prog__BlendAttribute(blend, owner, meshType, S("ldata"), uvName.length ? uvName : S("UVMap"), &domain);
        if (uvs && (domain != Prog__BlendOnCorner || uvs->length < (u64)corners * 8)) uvs = NULL;
        named = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("active_color_attribute")));
        const Prog__BlendBlock *colors = named ? Prog__BlendAttribute(blend, owner, meshType, (String){0}, Prog__BlendName(named->data, named->length), &domain) : NULL;
        u64 elements = domain == Prog__BlendOnCorner ? (u64)corners : (u64)vertices;
        u32 colorBytes = colors && colors->length >= elements * 16 ? 16 : colors && colors->length >= elements * 4 ? 4 : 0;
        b32 cornerColors = colorBytes && domain == Prog__BlendOnCorner;
        if (!colorBytes || (domain != Prog__BlendOnCorner && domain != Prog__BlendOnPoint)) colors = NULL;
        // As polygons, where its modifiers are worked out: its points, its faces' corners, each one's point, texture coordinate and color,
        // and each face's material.
        Prog__BlendPolys polys = { .pointCount = (u64)vertices, .faceCount = (u64)faces, .cornerCount = (u64)corners };
        polys.points = ArenaPushArrayNoZero(arena, (u64)vertices * 3, f32);
        MemCopy(polys.points, positions, (u64)vertices * 12);
        polys.faceStart = ArenaPushArrayNoZero(arena, (u64)faces + 1, u32);
        polys.faceLook = ArenaPushArrayNoZero(arena, (u64)faces, u32);
        polys.cornerPoint = ArenaPushArrayNoZero(arena, (u64)corners, u32);
        polys.cornerUv = uvs ? ArenaPushArrayNoZero(arena, (u64)corners * 2, f32) : NULL;
        polys.cornerColor = colors ? ArenaPushArrayNoZero(arena, (u64)corners, u32) : NULL;
        u64 kept = 0, cornersKept = 0;
        for (i64 f = 0; f < faces; ++f) {
            u32 from = Prog__Read32(offsets->data + f * 4), to = Prog__Read32(offsets->data + (f + 1) * 4);
            if (to > (u64)corners || from >= to) continue;
            i32 index = materialIndex ? (i32)Prog__Read32(materialIndex->data + f * 4) : 0;
            polys.faceStart[kept] = (u32)cornersKept;
            polys.faceLook[kept++] = (u32)Min(Max(index, 0), (i32)Max(lookCount, 1u) - 1);
            for (u32 c = from; c < to; ++c, ++cornersKept) {
                u32 point = Prog__Read32(cornerVerts + (u64)c * 4);
                polys.cornerPoint[cornersKept] = point < (u64)vertices ? point : 0;
                if (uvs) MemCopy(polys.cornerUv + cornersKept * 2, uvs->data + (u64)c * 8, 8);
                if (colors) polys.cornerColor[cornersKept] = Prog__BlendColor(colors, cornerColors ? c : point < (u64)vertices ? point : 0, colorBytes);
            }
        }
        polys.faceCount = kept, polys.cornerCount = cornersKept;
        polys.faceStart[kept] = (u32)cornersKept;
    *out = polys;
    return true;
}

// Adds mesh `block`'s faces, placed by `place`, as triangles fanned from each face's first corner, in the parts its materials give them:
// a slot's own, or the object `object`'s where the slot is linked to the object.
function void Prog__BlendMesh(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *object, const Prog__BlendBlock *block, const Prog__Affine *place, Prog_Mesh *out)
{
    u32 meshType = Prog__BlendStruct(blend, S("Mesh"));
    if (meshType == UINT32_MAX || block->sdna != meshType) return;
    const u8 *mesh = block->data;
    u64 length = block->length;
    const Prog__BlendBlock *owner = block;
    i64 vertices = Prog__BlendInt(blend, meshType, mesh, length, S("totvert")), faces = Prog__BlendInt(blend, meshType, mesh, length, S("totpoly"));
    i64 corners = Prog__BlendInt(blend, meshType, mesh, length, S("totloop"));
    if (vertices <= 0 || faces <= 0 || corners <= 0 || vertices > (1 << 26) || corners > (1 << 28)) return;
    const f32 *positions = (const f32 *)Prog__BlendLayer(blend, block, meshType, S("vdata"), S("position"), (u64)vertices * 12);
    const u8 *cornerVerts = Prog__BlendLayer(blend, block, meshType, S("ldata"), S(".corner_vert"), (u64)corners * 4);
    const Prog__BlendBlock *offsets = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("poly_offset_indices")));
    u64 base = out->positions.header.count / 3;
    if (positions && cornerVerts && offsets && offsets->length >= (u64)(faces + 1) * 4) {
        Scratch scratch = GetScratchEx(arena);
        // Its materials, and each face's.
        Prog_MeshPart looks[32];
        u32 lookCount = (u32)Min(Max(Prog__BlendInt(blend, meshType, mesh, length, S("totcol")), (i64)0), (i64)CArrayCount(looks));
        const Prog__BlendBlock *slots = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("mat")));
        u32 objectType = Prog__BlendStruct(blend, S("Object"));
        const Prog__BlendBlock *own = object ? Prog__BlendAt(blend, object, Prog__BlendPointer(blend, objectType, object->data, object->length, S("mat"))) : NULL;
        const Prog__BlendBlock *linked = object ? Prog__BlendAt(blend, object, Prog__BlendPointer(blend, objectType, object->data, object->length, S("matbits"))) : NULL;
        i64 objectSlots = object ? Prog__BlendInt(blend, objectType, object->data, object->length, S("totcol")) : 0;
        for (u32 i = 0; i < lookCount; ++i) {
            b32 byObject = linked && own && (i64)i < objectSlots && i < linked->length && linked->data[i];
            u64 old = byObject ? Prog__BlendSlot(blend, own, i) : Prog__BlendSlot(blend, slots, i);
            looks[i] = Prog__BlendLook(arena, blend, Prog__BlendAt(blend, NULL, old), out);
        }
        Prog__BlendPolys polys = {0};
        Prog__BlendReadPolys(scratch.arena, blend, block, lookCount, &polys);
        if (object) Prog__BlendModify(scratch.arena, blend, object, lookCount, &polys);
        Prog__Corners made = Prog__CornersMake(scratch.arena, polys.pointCount, polys.cornerCount);
        f32 *points = ArenaPushArrayNoZero(scratch.arena, Max(polys.pointCount, (u64)1) * 3, f32);
        for (u64 v = 0; v < polys.pointCount; ++v) Prog__MeshPoint(points + v * 3, place, polys.points[v * 3], polys.points[v * 3 + 1], polys.points[v * 3 + 2]);
        for (u32 look = 0; look < Max(lookCount, 1u); ++look) {
            Prog_MeshPart none = { .image = UINT32_MAX };
            Prog__MeshLook(arena, out, lookCount ? &looks[look] : &none);
            for (u64 f = 0; f < polys.faceCount; ++f) {
                if (polys.faceLook[f] != look) continue;
                u32 from = polys.faceStart[f], to = polys.faceStart[f + 1];
                u32 fan = 0, previous = 0;
                for (u32 c = from; c < to; ++c) {
                    u32 point = polys.cornerPoint[c], corner = UINT32_MAX;
                    if (point < polys.pointCount) {
                        // The texture coordinate's two floats as they are, and the color.
                        Prog__MeshCorner key = { point, 0, 0, 0 };
                        if (polys.cornerUv) MemCopy(&key.a, polys.cornerUv + (u64)c * 2, 8);
                        if (polys.cornerColor) key.c = polys.cornerColor[c];
                        corner = Prog__CornersFind(&made, key);
                        if (corner == UINT32_MAX && out->positions.header.count / 3 < UINT32_MAX) {
                            corner = (u32)(out->positions.header.count / 3);
                            MemCopy(ArrayAdd(arena, out->positions, 3), points + (u64)point * 3, 12);
                            if (polys.cornerUv) {
                                f32 *t = Prog__MeshUvs(arena, out) + (u64)corner * 2;
                                MemCopy(t, &key.a, 8);
                                t[1] = 1 - t[1];
                            }
                            if (polys.cornerColor) Prog__MeshColors(arena, out)[corner] = key.c;
                            Prog__CornersAdd(&made, key, corner);
                        }
                    }
                    if (c == from) fan = corner;
                    else if (c >= from + 2) Prog__MeshTriangle(arena, out, fan, previous, corner);
                    previous = corner;
                }
            }
        }
        ReleaseScratch(scratch);
        return;
    }
    // Before 3.4: arrays of MVert, with its position first, MPoly, with where its loops start and how many, and MLoop, with its vertex.
    u32 vertType = Prog__BlendStruct(blend, S("MVert")), polyType = Prog__BlendStruct(blend, S("MPoly")), loopType = Prog__BlendStruct(blend, S("MLoop"));
    const Prog__BlendBlock *verts = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("mvert")));
    const Prog__BlendBlock *polys = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("mpoly")));
    const Prog__BlendBlock *loops = Prog__BlendAt(blend, owner, Prog__BlendPointer(blend, meshType, mesh, length, S("mloop")));
    if (vertType == UINT32_MAX || polyType == UINT32_MAX || loopType == UINT32_MAX || !verts || !polys || !loops) return;
    u64 vertStride = blend->typeSizes[blend->structs[vertType][0]], polyStride = blend->typeSizes[blend->structs[polyType][0]];
    u64 loopStride = blend->typeSizes[blend->structs[loopType][0]];
    if (verts->length < (u64)vertices * vertStride || polys->length < (u64)faces * polyStride || loops->length < (u64)corners * loopStride) return;
    f32 *points = ArrayAdd(arena, out->positions, (u64)vertices * 3);
    for (i64 v = 0; v < vertices; ++v) {
        f32 p[3] = {0};
        Prog__BlendFloats(blend, vertType, verts->data + (u64)v * vertStride, vertStride, S("co"), p, 3);
        Prog__MeshPoint(points + v * 3, place, p[0], p[1], p[2]);
    }
    for (i64 f = 0; f < faces; ++f) {
        const u8 *poly = polys->data + (u64)f * polyStride;
        i64 from = Prog__BlendInt(blend, polyType, poly, polyStride, S("loopstart")), count = Prog__BlendInt(blend, polyType, poly, polyStride, S("totloop"));
        if (from < 0 || count < 3 || from + count > corners) continue;
        for (i64 c = from + 2; c < from + count; ++c) {
            u32 a = (u32)Prog__BlendInt(blend, loopType, loops->data + (u64)from * loopStride, loopStride, S("v"));
            u32 b = (u32)Prog__BlendInt(blend, loopType, loops->data + (u64)(c - 1) * loopStride, loopStride, S("v"));
            u32 e = (u32)Prog__BlendInt(blend, loopType, loops->data + (u64)c * loopStride, loopStride, S("v"));
            Prog__MeshTriangle(arena, out, (u32)base + a, (u32)base + b, (u32)base + e);
        }
    }
}

// An object's place among its parents': its parents' places, its inverse of the parent at the time it was parented, then its own
// location, rotation and scale.
function Prog__Affine Prog__BlendPlace(const Prog__Blend *blend, u32 objectType, const Prog__BlendBlock *object, u32 depth)
{
    const u8 *o = object->data;
    u64 length = object->length;
    f32 location[3] = {0}, euler[3] = {0}, scale[3] = { 1, 1, 1 }, q[4] = { 0, 0, 0, 1 }, wxyz[4] = { 1, 0, 0, 0 };
    Prog__BlendFloats(blend, objectType, o, length, S("loc"), location, 3);
    Prog__BlendFloats(blend, objectType, o, length, S("rot"), euler, 3);
    Prog__BlendFloats(blend, objectType, o, length, S("size"), scale, 3);
    i64 mode = Prog__BlendInt(blend, objectType, o, length, S("rotmode"));
    if (mode == 0 && Prog__BlendFloats(blend, objectType, o, length, S("quat"), wxyz, 4)) {
        f32 norm = sqrtf(wxyz[0] * wxyz[0] + wxyz[1] * wxyz[1] + wxyz[2] * wxyz[2] + wxyz[3] * wxyz[3]);
        if (norm > 0) q[0] = wxyz[1] / norm, q[1] = wxyz[2] / norm, q[2] = wxyz[3] / norm, q[3] = wxyz[0] / norm;
    } else {
        // ponytail: every Euler order turns as XYZ, Blender's default, and axis-angle as no turn; the other orders' products if needed.
        f32 degrees[3] = { euler[0] * 57.2957795f, euler[1] * 57.2957795f, euler[2] * 57.2957795f };
        Prog__EulerQuaternion(degrees, q);
    }
    Prog__Affine result = Prog__AffineCompose(location, q, scale);
    const Prog__BlendBlock *parent = Prog__BlendAt(blend, NULL, Prog__BlendPointer(blend, objectType, o, length, S("parent")));
    if (parent && parent->sdna == objectType && depth < 64) {
        f32 inverse[16];
        Prog__Affine between = Prog__AffineIdentity;
        // Blender's matrices are column by column, the translation last.
        if (Prog__BlendFloats(blend, objectType, o, length, S("parentinv"), inverse, 16)) {
            for (u32 r = 0; r < 3; ++r) for (u32 c = 0; c < 4; ++c) between.m[r * 4 + c] = inverse[c * 4 + r];
        }
        result = Prog__AffineMultiply(Prog__AffineMultiply(Prog__BlendPlace(blend, objectType, parent, depth + 1), between), result);
    }
    return result;
}

function b32 Prog__ReadBlend(Arena *arena, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    Prog__Blend blend = {0};
    if (!Prog__BlendParse(arena, Prog__BlendInflate(arena, data), &blend)) return false;
    u32 objectType = Prog__BlendStruct(&blend, S("Object"));
    if (objectType == UINT32_MAX) return false;
    mesh->zUp = true;
    for (u64 i = 0; i < blend.blocks.header.count && !P_IsCancelled(cancel); ++i) {
        const Prog__BlendBlock *object = &blend.blocks.v[i];
        // Mesh objects, Blender's type 1.
        if (object->code != Prog__BlendCode('O', 'B', 0, 0) || object->sdna != objectType) continue;
        if (Prog__BlendInt(&blend, objectType, object->data, object->length, S("type")) != 1) continue;
        // Hidden in the viewport, as an array's cap or a boolean's cutter often is.
        if ((Prog__BlendInt(&blend, objectType, object->data, object->length, S("restrictflag")) | Prog__BlendInt(&blend, objectType, object->data, object->length, S("visibility_flag"))) & 1) continue;
        const Prog__BlendBlock *data = Prog__BlendAt(&blend, NULL, Prog__BlendPointer(&blend, objectType, object->data, object->length, S("data")));
        Prog__Affine place = Prog__BlendPlace(&blend, objectType, object, 0);
        if (data && data->code == Prog__BlendCode('M', 'E', 0, 0)) Prog__BlendMesh(arena, &blend, object, data, &place, mesh);
    }
    return mesh->indices.header.count > 0;
}

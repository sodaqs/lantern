// USD: the meshes of a binary .usdc, or of the .usdc a .usdz zips, placed by their prims' transform ops and their parents', as of their
// default values (time samples are not read). The crate format keeps its tokens, fields, paths and specs in sections, most of them LZ4
// compressed, and arrays of integers as deltas in 1, 2 or 4 bytes as each needs.

// An LZ4 block into `out`, `size` bytes at most; how many it made, or UINT64_MAX when the block is broken.
function u64 Prog__Lz4(const u8 *in, u64 length, u8 *out, u64 size)
{
    u64 i = 0, o = 0;
    while (i < length) {
        u8 token = in[i++];
        u64 literals = token >> 4;
        if (literals == 15) for (u8 more = 255; more == 255 && i < length;) literals += more = in[i++];
        if (i + literals > length || o + literals > size) return UINT64_MAX;
        MemCopy(out + o, in + i, literals);
        i += literals, o += literals;
        // The last sequence has literals only.
        if (i >= length) break;
        if (i + 2 > length) return UINT64_MAX;
        u64 offset = (u64)in[i] | (u64)in[i + 1] << 8, match = token & 15;
        i += 2;
        if (match == 15) for (u8 more = 255; more == 255 && i < length;) match += more = in[i++];
        match += 4;
        if (!offset || offset > o || o + match > size) return UINT64_MAX;
        // Byte by byte, as a match may overlap what it copies.
        for (u64 k = 0; k < match; ++k, ++o) out[o] = out[o - offset];
    }
    return o;
}

// USD's TfFastCompression: a chunk count, 0 for one chunk that is the rest, else each chunk's compressed size and its bytes.
function u64 Prog__UsdInflate(const u8 *in, u64 length, u8 *out, u64 size)
{
    if (!length) return UINT64_MAX;
    if (!in[0]) return Prog__Lz4(in + 1, length - 1, out, size);
    u64 at = 1, made = 0;
    for (u32 chunk = 0; chunk < in[0]; ++chunk) {
        if (at + 4 > length) return UINT64_MAX;
        u64 packed = Prog__Read32(in + at);
        at += 4;
        if (at + packed > length) return UINT64_MAX;
        u64 got = Prog__Lz4(in + at, packed, out + made, size - made);
        if (got == UINT64_MAX) return UINT64_MAX;
        made += got, at += packed;
    }
    return made;
}

// Each property's spec by its prim's path and its name token, as prim << 32 | token.
typedef struct Prog__UsdProperties { MapHeader header; struct { u64 key; u32 value; } *v; } Prog__UsdProperties;

function u32 Prog__UsdTokenIndex(const Prog__Usd *usd, String name)
{
    for (u32 i = 0; i < usd->tokenCount; ++i) if (StrIsEqual(usd->tokens[i], name)) return i;
    return UINT32_MAX;
}

// The most values a table of the file can hold: LZ4 makes at most 255 bytes of one, and the smallest value, an integer that is its table's
// common delta, takes two bits. A broken count past it would take gigabytes for nothing.
function u64 Prog__UsdMost(String file) { return Min(file.length * 1024, UINT64_C(1) << 28); }

// `count` integers compressed at `*at`, after their compressed size: a common delta, two bits each for which width its delta takes,
// then the deltas that are not the common one; the values are their running sum.
function i32 *Prog__UsdInts(Arena *arena, const Prog__Usd *usd, u64 *at, u64 count)
{
    const u8 *d = (const u8 *)usd->file.value;
    if (*at + 8 > usd->file.length || count > Prog__UsdMost(usd->file)) return NULL;
    u64 packed = Prog__Read64(d + *at);
    *at += 8;
    if (packed > usd->file.length - *at) return NULL;
    u64 codes = (count * 2 + 7) / 8, size = 4 + codes + count * 4;
    Scratch scratch = GetScratchEx(arena);
    u8 *raw = ArenaPushArrayNoZero(scratch.arena, Max(size, (u64)1), u8);
    u64 made = Prog__UsdInflate(d + *at, packed, raw, size);
    *at += packed;
    i32 *result = made != UINT64_MAX && made >= 4 + codes ? ArenaPushArray(arena, Max(count, (u64)1), i32) : NULL;
    if (result) {
        i32 common = (i32)Prog__Read32(raw), value = 0;
        u64 p = 4 + codes;
        for (u64 i = 0; i < count; ++i) {
            u32 code = (raw[4 + i / 4] >> ((i % 4) * 2)) & 3;
            i32 delta = common;
            if (code == 1 && p + 1 <= made) delta = (i8)raw[p], p += 1;
            else if (code == 2 && p + 2 <= made) delta = (i16)(raw[p] | raw[p + 1] << 8), p += 2;
            else if (code == 3 && p + 4 <= made) delta = (i32)Prog__Read32(raw + p), p += 4;
            else if (code) { result = NULL; break; }
            value += delta;
            result[i] = value;
        }
    }
    ReleaseScratch(scratch);
    return result;
}

function b32 Prog__UsdParse(Arena *arena, String file, Prog__Usd *usd)
{
    const u8 *d = (const u8 *)file.value;
    if (file.length < 88 || !StrIsEqual(StrFromTo(file, 0, 8), S("PXR-USDC"))) return false;
    usd->file = file;
    usd->counts64 = d[8] > 0 || d[9] >= 7;
    // Where the file says something is and how long it is can be anything in a broken one, so each is compared with what is left rather than
    // added to, which could wrap round to a small number.
    u64 toc = Prog__Read64(d + 16), most = Min(Prog__UsdMost(file), (u64)(1u << 26));
    if (toc > file.length - 8) return false;
    u64 sectionCount = Prog__Read64(d + toc);
    u64 tokensAt = 0, fieldsAt = 0, fieldSetsAt = 0, pathsAt = 0, specsAt = 0;
    for (u64 i = 0; i < sectionCount && toc + 8 + (i + 1) * 32 <= file.length; ++i) {
        const u8 *s = d + toc + 8 + i * 32;
        String name = Prog__BlendName(s, 16);
        u64 start = Prog__Read64(s + 16);
        if (start > file.length) continue;
        if (StrIsEqual(name, S("TOKENS"))) tokensAt = start;
        else if (StrIsEqual(name, S("FIELDS"))) fieldsAt = start;
        else if (StrIsEqual(name, S("FIELDSETS"))) fieldSetsAt = start;
        else if (StrIsEqual(name, S("PATHS"))) pathsAt = start;
        else if (StrIsEqual(name, S("SPECS"))) specsAt = start;
        // The strings: their count, then each one's token, as they are.
        else if (StrIsEqual(name, S("STRINGS")) && start + 8 <= file.length) {
            u64 strings = Prog__Read64(d + start);
            if (strings <= (file.length - start - 8) / 4) usd->strings = d + start + 8, usd->stringCount = (u32)strings;
        }
    }
    if (!tokensAt || !fieldsAt || !fieldSetsAt || !pathsAt || !specsAt || tokensAt + 24 > file.length) return false;
    // The tokens: their count, then their text, each ending in a zero byte, compressed.
    u64 count = Prog__Read64(d + tokensAt), size = Prog__Read64(d + tokensAt + 8), packed = Prog__Read64(d + tokensAt + 16);
    if (count > (1u << 26) || count > size || size > Prog_ModelMaxBytes || packed > file.length - tokensAt - 24) return false;
    u8 *text = ArenaPushArrayNoZero(arena, Max(size, (u64)1), u8);
    if (Prog__UsdInflate(d + tokensAt + 24, packed, text, size) != size) return false;
    usd->tokens = ArenaPushArray(arena, Max(count, (u64)1), String);
    usd->tokenCount = (u32)count;
    for (u64 i = 0, p = 0; i < count && p <= size; ++i) {
        usd->tokens[i] = Prog__BlendName(text + p, size - p);
        p += usd->tokens[i].length + 1;
    }
    // The fields: each one's name token, then its value, a 64-bit rep, all of those compressed together.
    if (fieldsAt + 8 > file.length) return false;
    u64 at = fieldsAt + 8;
    usd->fieldCount = (u32)Min(Prog__Read64(d + fieldsAt), most);
    usd->fieldTokens = (u32 *)Prog__UsdInts(arena, usd, &at, usd->fieldCount);
    if (!usd->fieldTokens || at + 8 > file.length) return false;
    packed = Prog__Read64(d + at);
    usd->fieldValues = ArenaPushArray(arena, Max(usd->fieldCount, 1u), u64);
    if (packed > file.length - at - 8 || Prog__UsdInflate(d + at + 8, packed, (u8 *)usd->fieldValues, (u64)usd->fieldCount * 8) != (u64)usd->fieldCount * 8) return false;
    // The field sets: runs of field indices, each run ending in -1.
    if (fieldSetsAt + 8 > file.length) return false;
    at = fieldSetsAt + 8;
    usd->fieldSetCount = (u32)Min(Prog__Read64(d + fieldSetsAt), most);
    usd->fieldSets = Prog__UsdInts(arena, usd, &at, usd->fieldSetCount);
    // The paths: as a tree walked depth first, each entry its path's index, its element's token, negative for a property, and a jump
    // that says whether it has a child, which is the next entry, and a sibling, that far on.
    if (!usd->fieldSets || pathsAt + 16 > file.length) return false;
    usd->pathCount = (u32)Min(Prog__Read64(d + pathsAt), most);
    u64 encoded = Min(Prog__Read64(d + pathsAt + 8), most);
    at = pathsAt + 16;
    i32 *indices = Prog__UsdInts(arena, usd, &at, encoded), *elements = Prog__UsdInts(arena, usd, &at, encoded), *jumps = Prog__UsdInts(arena, usd, &at, encoded);
    if (!indices || !elements || !jumps) return false;
    usd->pathParent = ArenaPushArray(arena, Max(usd->pathCount, 1u), u32);
    usd->pathToken = ArenaPushArray(arena, Max(usd->pathCount, 1u), u32);
    usd->pathProperty = ArenaPushArray(arena, Max(usd->pathCount, 1u), b8);
    for (u32 i = 0; i < usd->pathCount; ++i) usd->pathParent[i] = UINT32_MAX;
    // Siblings to come back to, with the parent they share.
    Scratch scratch = GetScratchEx(arena);
    u64 *pending = ArenaPushArray(scratch.arena, Max(encoded, (u64)1) * 2, u64), pendingCount = 0;
    u64 entry = 0, parent = UINT32_MAX;
    for (u64 steps = 0; steps <= encoded && entry < encoded; ++steps) {
        u32 path = (u32)indices[entry];
        i32 element = elements[entry], jump = jumps[entry];
        if (path >= usd->pathCount) break;
        usd->pathParent[path] = (u32)parent;
        usd->pathToken[path] = (u32)(element < 0 ? -element : element);
        usd->pathProperty[path] = element < 0;
        b32 child = jump > 0 || jump == -1, sibling = jump >= 0;
        if (child && sibling) pending[pendingCount++] = entry + (u64)jump, pending[pendingCount++] = parent;
        if (child) {
            parent = path, ++entry;
        } else if (sibling) {
            ++entry;
        } else if (pendingCount) {
            parent = pending[--pendingCount], entry = pending[--pendingCount];
        } else {
            break;
        }
    }
    ReleaseScratch(scratch);
    // The specs: each one's path, field set and kind, 1 for an attribute and 6 for a prim.
    if (specsAt + 8 > file.length) return false;
    at = specsAt + 8;
    usd->specCount = (u32)Min(Prog__Read64(d + specsAt), most);
    usd->specPath = (u32 *)Prog__UsdInts(arena, usd, &at, usd->specCount);
    usd->specFieldSet = (u32 *)Prog__UsdInts(arena, usd, &at, usd->specCount);
    usd->specType = (u32 *)Prog__UsdInts(arena, usd, &at, usd->specCount);
    return usd->specPath && usd->specFieldSet && usd->specType;
}

// The value of field `name` among spec `spec`'s, 0 when it has none.
function u64 Prog__UsdField(const Prog__Usd *usd, u32 spec, String name)
{
    for (u32 i = usd->specFieldSet[spec]; i < usd->fieldSetCount && usd->fieldSets[i] >= 0; ++i) {
        u32 field = (u32)usd->fieldSets[i];
        if (field < usd->fieldCount && usd->fieldTokens[field] < usd->tokenCount && StrIsEqual(usd->tokens[usd->fieldTokens[field]], name)) return usd->fieldValues[field];
    }
    return 0;
}

// A value rep's parts: an array, inlined in its 48 low bits, compressed, and its type, of which 3 is int, 11 token, 15 matrix4d,
// 20 vec2f, 23 vec3d, 24 vec3f and 27 to 30 the vec4s and quaternions.
#define Prog__UsdArray(rep) (((rep) >> 63) & 1)
#define Prog__UsdInlined(rep) (((rep) >> 62) & 1)
#define Prog__UsdCompressed(rep) (((rep) >> 61) & 1)
#define Prog__UsdType(rep) ((u32)((rep) >> 48) & 0xFF)
#define Prog__UsdPayload(rep) ((rep) & UINT64_C(0xFFFFFFFFFFFF))

// An array value's count and where its elements start.
function b32 Prog__UsdArrayAt(const Prog__Usd *usd, u64 rep, u64 *count, u64 *at)
{
    if (!Prog__UsdArray(rep) || Prog__UsdInlined(rep)) return false;
    u64 p = Prog__UsdPayload(rep), head = usd->counts64 ? 8 : 4;
    if (p + head > usd->file.length) return false;
    *count = usd->counts64 ? Prog__Read64((const u8 *)usd->file.value + p) : Prog__Read32((const u8 *)usd->file.value + p);
    *at = p + head;
    return *count < (1u << 28);
}

// An int array value, compressed or not.
function i32 *Prog__UsdIntArray(Arena *arena, const Prog__Usd *usd, u64 rep, u64 *count)
{
    u64 at;
    if (Prog__UsdType(rep) != 3 || !Prog__UsdArrayAt(usd, rep, count, &at)) return NULL;
    if (Prog__UsdCompressed(rep)) return Prog__UsdInts(arena, usd, &at, *count);
    if (at + *count * 4 > usd->file.length) return NULL;
    i32 *result = ArenaPushArrayNoZero(arena, Max(*count, (u64)1), i32);
    MemCopy(result, usd->file.value + at, *count * 4);
    return result;
}

// A vec3 value or vec3 array's elements as floats, from vec3f or vec3d; `count` is 1 for a single one.
function f32 *Prog__UsdVec3(Arena *arena, const Prog__Usd *usd, u64 rep, u64 *count)
{
    u32 type = Prog__UsdType(rep);
    if (type != 23 && type != 24) return NULL;
    u64 at = Prog__UsdPayload(rep);
    *count = 1;
    if (Prog__UsdArray(rep) && !Prog__UsdArrayAt(usd, rep, count, &at)) return NULL;
    if (!Prog__UsdArray(rep) && Prog__UsdInlined(rep)) {
        // A vec3f with small whole parts, as (0, 0, 1), can be inlined as three signed bytes.
        f32 *result = ArenaPushArray(arena, 3, f32);
        for (u32 k = 0; k < 3; ++k) result[k] = (f32)(i8)(Prog__UsdPayload(rep) >> (k * 8));
        return result;
    }
    u64 size = type == 24 ? 12 : 24;
    if (at + *count * size > usd->file.length) return NULL;
    f32 *result = ArenaPushArrayNoZero(arena, Max(*count, (u64)1) * 3, f32);
    const u8 *p = (const u8 *)usd->file.value + at;
    for (u64 i = 0; i < *count * 3; ++i) {
        if (type == 24) {
            MemCopy(&result[i], p + i * 4, 4);
        } else {
            f64 v;
            MemCopy(&v, p + i * 8, 8);
            result[i] = (f32)v;
        }
    }
    return result;
}

// The transform ops of the prim at path `prim`, in its xformOpOrder, as one placement: a translate, a rotateXYZ in degrees, a scale or
// a transform matrix. ponytail: the other ops, as orient and the other rotation orders, are left out; add them as files need them.
function Prog__Affine Prog__UsdLocal(Arena *arena, const Prog__Usd *usd, u32 prim, const u32 *primSpec, const Prog__UsdProperties *properties)
{
    Prog__Affine result = Prog__AffineIdentity;
    if (primSpec[prim] == UINT32_MAX) return result;
    u64 order = Prog__UsdField(usd, primSpec[prim], S("xformOpOrder")), count, at;
    if (!order) {
        // On the xformOpOrder attribute, as a newer file keeps it.
        const u32 *spec = usd->xformOpOrder != UINT32_MAX ? MapGetPtrNull(*properties, (u64)prim << 32 | usd->xformOpOrder) : NULL;
        if (spec) order = Prog__UsdField(usd, *spec, S("default"));
    }
    if (!order || Prog__UsdType(order) != 11 || !Prog__UsdArrayAt(usd, order, &count, &at) || at + count * 4 > usd->file.length) return result;
    for (u64 i = 0; i < count; ++i) {
        u32 token = Prog__Read32((const u8 *)usd->file.value + at + i * 4);
        if (token >= usd->tokenCount) continue;
        const u32 *spec = MapGetPtrNull(*properties, (u64)prim << 32 | token);
        u64 value = spec ? Prog__UsdField(usd, *spec, S("default")) : 0;
        String op = usd->tokens[token];
        Prog__Affine step = Prog__AffineIdentity;
        u64 n;
        if (StrIndexStr(op, S("xformOp:transform"), SSF_None).exists && Prog__UsdType(value) == 15 && !Prog__UsdInlined(value) && Prog__UsdPayload(value) + 128 <= usd->file.length) {
            // Row by row with the translation in the last row, as USD multiplies row vectors.
            f64 m[16];
            MemCopy(m, usd->file.value + Prog__UsdPayload(value), 128);
            for (u32 r = 0; r < 3; ++r) for (u32 c = 0; c < 4; ++c) step.m[r * 4 + c] = (f32)m[c * 4 + r];
        } else {
            f32 *v = Prog__UsdVec3(arena, usd, value, &n);
            f32 zero[3] = {0}, ones[3] = { 1, 1, 1 }, identity[4] = { 0, 0, 0, 1 }, q[4];
            if (!v) continue;
            if (StrIndexStr(op, S("xformOp:translate"), SSF_None).exists) step = Prog__AffineCompose(v, identity, ones);
            else if (StrIndexStr(op, S("xformOp:scale"), SSF_None).exists) step = Prog__AffineCompose(zero, identity, v);
            else if (StrIndexStr(op, S("xformOp:rotateXYZ"), SSF_None).exists) Prog__EulerQuaternion(v, q), step = Prog__AffineCompose(zero, q, ones);
            else continue;
        }
        result = Prog__AffineMultiply(result, step);
    }
    return result;
}

// An array value of 2, 3 or 4 floats an element, from its float or double form, as `width` floats an element; NULL for another.
function f32 *Prog__UsdFloats(Arena *arena, const Prog__Usd *usd, u64 rep, u32 width, u64 *count)
{
    u32 type = Prog__UsdType(rep), floats = type == 20 || type == 24 || type == 28, doubles = type == 19 || type == 23 || type == 27;
    u32 have = type == 19 || type == 20 ? 2 : type == 23 || type == 24 ? 3 : 4;
    u64 at;
    if ((!floats && !doubles) || Prog__UsdCompressed(rep) || !Prog__UsdArrayAt(usd, rep, count, &at)) return NULL;
    u64 size = (u64)have * (floats ? 4 : 8);
    if (at + *count * size > usd->file.length) return NULL;
    f32 *result = ArenaPushArray(arena, Max(*count, (u64)1) * width, f32);
    const u8 *p = (const u8 *)usd->file.value + at;
    for (u64 i = 0; i < *count; ++i) {
        for (u32 k = 0; k < Min(have, width); ++k) {
            if (floats) {
                MemCopy(&result[i * width + k], p + i * size + k * 4, 4);
            } else {
                f64 v;
                MemCopy(&v, p + i * size + k * 8, 8);
                result[i * width + k] = (f32)v;
            }
        }
    }
    return result;
}

// A float or double value, which the file inlines as a float's bits where it can; `fallback` for another.
function f32 Prog__UsdScalar(const Prog__Usd *usd, u64 rep, f32 fallback)
{
    u32 type = Prog__UsdType(rep);
    if (Prog__UsdArray(rep) || (type != 8 && type != 9)) return fallback;
    if (Prog__UsdInlined(rep)) {
        u32 bits = (u32)Prog__UsdPayload(rep);
        f32 value;
        MemCopy(&value, &bits, 4);
        return value;
    }
    u64 at = Prog__UsdPayload(rep);
    if (at + 8 > usd->file.length) return fallback;
    f64 value;
    MemCopy(&value, usd->file.value + at, 8);
    return (f32)value;
}

// The text of a token, asset path or string value; empty for another.
function String Prog__UsdText(const Prog__Usd *usd, u64 rep)
{
    u32 type = Prog__UsdType(rep);
    if (Prog__UsdArray(rep) || !Prog__UsdInlined(rep) || (type != 10 && type != 11 && type != 12)) return (String){0};
    u64 index = Prog__UsdPayload(rep);
    if (type == 10) index = index < usd->stringCount ? Prog__Read32(usd->strings + index * 4) : UINT64_MAX;
    return index < usd->tokenCount ? usd->tokens[index] : (String){0};
}

// The first path a relationship's targets or an attribute's connections name, from their list op; UINT32_MAX for none.
function u32 Prog__UsdTarget(const Prog__Usd *usd, u64 rep)
{
    if (Prog__UsdType(rep) != 34 || Prog__UsdInlined(rep)) return UINT32_MAX;
    u64 at = Prog__UsdPayload(rep);
    if (at + 1 > usd->file.length) return UINT32_MAX;
    // Which lists follow, each a count and that many paths: explicit, added, prepended and appended items, then the deleted and ordered.
    u8 header = (u8)usd->file.value[at++];
    local_persist const u8 lists[] = { 1 << 1, 1 << 2, 1 << 5, 1 << 6 };
    for (u32 i = 0; i < CArrayCount(lists); ++i) {
        if (!(header & lists[i])) continue;
        if (at + 8 > usd->file.length) return UINT32_MAX;
        u64 count = Prog__Read64((const u8 *)usd->file.value + at);
        at += 8;
        if (count && at + 4 <= usd->file.length) {
            u32 path = Prog__Read32((const u8 *)usd->file.value + at);
            return path < usd->pathCount ? path : UINT32_MAX;
        }
        if (count > (usd->file.length - at) / 4) return UINT32_MAX;
        at += count * 4;
    }
    return UINT32_MAX;
}

// The spec of prim `prim`'s property `name`, or NULL.
function const u32 *Prog__UsdProperty(const Prog__Usd *usd, const Prog__UsdProperties *properties, u32 prim, String name)
{
    u32 token = Prog__UsdTokenIndex(usd, name);
    return token != UINT32_MAX && prim < usd->pathCount ? MapGetPtrNull(*properties, (u64)prim << 32 | token) : NULL;
}

// The prim whose property the connection of prim `prim`'s attribute `name` comes from, or UINT32_MAX.
function u32 Prog__UsdSource(const Prog__Usd *usd, const Prog__UsdProperties *properties, u32 prim, String name)
{
    const u32 *spec = Prog__UsdProperty(usd, properties, prim, name);
    u32 path = spec ? Prog__UsdTarget(usd, Prog__UsdField(usd, *spec, S("connectionPaths"))) : UINT32_MAX;
    return path != UINT32_MAX && usd->pathProperty[path] ? usd->pathParent[path] : path;
}

// How a primvar's values go with a mesh: 'C' for each polygon corner, 'P' for each point, 'F' for each polygon and 'A' all the same.
function u8 Prog__UsdInterpolation(const Prog__Usd *usd, u32 spec)
{
    String text = Prog__UsdText(usd, Prog__UsdField(usd, spec, S("interpolation")));
    return StrIsEqual(text, S("faceVarying")) ? 'C' : StrIsEqual(text, S("uniform")) ? 'F' : StrIsEqual(text, S("constant")) ? 'A' : 'P';
}

// A primvar of a mesh as the corners read it: its values, `width` floats each, how they go with the mesh, and its indices when it has them.
typedef struct Prog__UsdPrimvar {
    f32 *values;
    u64 count;
    i32 *indices;
    u64 indexCount;
    u8 mapping;
} Prog__UsdPrimvar;

function b32 Prog__UsdReadPrimvar(Arena *arena, const Prog__Usd *usd, const Prog__UsdProperties *properties, u32 prim, String name, u32 width, Prog__UsdPrimvar *out)
{
    *out = (Prog__UsdPrimvar){0};
    const u32 *spec = Prog__UsdProperty(usd, properties, prim, name);
    if (!spec || !(out->values = Prog__UsdFloats(arena, usd, Prog__UsdField(usd, *spec, S("default")), width, &out->count))) return false;
    out->mapping = Prog__UsdInterpolation(usd, *spec);
    const u32 *indices = Prog__UsdProperty(usd, properties, prim, StrFormat(arena, "%S:indices", name));
    if (indices) out->indices = Prog__UsdIntArray(arena, usd, Prog__UsdField(usd, *indices, S("default")), &out->indexCount);
    return true;
}

// The element of `primvar` for corner `corner` of point `point` in polygon `polygon`, or UINT64_MAX.
function u64 Prog__UsdPrimvarAt(const Prog__UsdPrimvar *primvar, u64 corner, u64 point, u64 polygon)
{
    u64 at = primvar->mapping == 'C' ? corner : primvar->mapping == 'P' ? point : primvar->mapping == 'F' ? polygon : 0;
    if (primvar->indices) at = at < primvar->indexCount && primvar->indices[at] >= 0 ? (u64)primvar->indices[at] : UINT64_MAX;
    return at < primvar->count ? at : UINT64_MAX;
}

// A bound material's look: its surface shader's diffuse color, linear, or the picture of the texture connected to it, from the .usdz's
// own files or next to the file, with the name of the primvar its coordinates come from in `uvName`.
function Prog_MeshPart Prog__UsdLook(Arena *arena, const Prog__Usd *usd, const Prog__UsdProperties *properties, u32 material, String zip,
                                     Prog_Mesh *mesh, String *uvName)
{
    Prog_MeshPart result = { .image = UINT32_MAX };
    u32 shader = Prog__UsdSource(usd, properties, material, S("outputs:surface"));
    if (shader == UINT32_MAX) return result;
    u32 texture = Prog__UsdSource(usd, properties, shader, S("inputs:diffuseColor"));
    const u32 *file = texture != UINT32_MAX ? Prog__UsdProperty(usd, properties, texture, S("inputs:file")) : NULL;
    if (file) {
        String name = Prog__UsdText(usd, Prog__UsdField(usd, *file, S("default")));
        if (StrIsEqual(StrFromTo(name, 0, 2), S("./"))) name = StrFrom(name, 2);
        String bytes = zip.length && name.length && mesh->imageSide ? Prog__ZipView(arena, zip, name) : (String){0};
        result.image = Prog__MeshImage(arena, mesh, name, bytes);
        // Its coordinates' primvar, named by the reader its st input connects to.
        u32 reader = Prog__UsdSource(usd, properties, texture, S("inputs:st"));
        const u32 *varname = reader != UINT32_MAX ? Prog__UsdProperty(usd, properties, reader, S("inputs:varname")) : NULL;
        String uv = varname ? Prog__UsdText(usd, Prog__UsdField(usd, *varname, S("default"))) : (String){0};
        if (uv.length) *uvName = StrFormat(arena, "primvars:%S", uv);
    }
    const u32 *diffuse = Prog__UsdProperty(usd, properties, shader, S("inputs:diffuseColor"));
    u64 n = 0;
    f32 *rgb = diffuse ? Prog__UsdVec3(arena, usd, Prog__UsdField(usd, *diffuse, S("default")), &n) : NULL;
    if (rgb && result.image == UINT32_MAX) result.color = Prog__LinearColor(rgb[0], rgb[1], rgb[2], 1);
    else if (rgb) result.bare = Prog__LinearColor(rgb[0], rgb[1], rgb[2], 1);
    const u32 *opacity = Prog__UsdProperty(usd, properties, shader, S("inputs:opacity"));
    if (opacity) Prog__MeshAlpha(&result, Prog__UsdScalar(usd, Prog__UsdField(usd, *opacity, S("default")), 1));
    return result;
}

// The material bound to prim `prim`, or UINT32_MAX.
function u32 Prog__UsdBound(const Prog__Usd *usd, const Prog__UsdProperties *properties, u32 prim)
{
    const u32 *binding = Prog__UsdProperty(usd, properties, prim, S("material:binding"));
    return binding ? Prog__UsdTarget(usd, Prog__UsdField(usd, *binding, S("targetPaths"))) : UINT32_MAX;
}

// The meshes of a parsed stage, placed, colored and with their materials' looks, from the .usdz `zip` when it is one.
function b32 Prog__UsdMeshes(Arena *arena, Prog__Usd *usd, String zip, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    usd->xformOpOrder = Prog__UsdTokenIndex(usd, S("xformOpOrder"));
    // Each prim path's spec, and each property's by its prim and name; the geometry subsets, which bind materials to some of a mesh's faces.
    u32 *primSpec = ArenaPushArray(arena, Max(usd->pathCount, 1u), u32);
    for (u32 i = 0; i < usd->pathCount; ++i) primSpec[i] = UINT32_MAX;
    Prog__UsdProperties properties = {0};
    for (u32 s = 0; s < usd->specCount; ++s) {
        u32 p = usd->specPath[s];
        if (p >= usd->pathCount) continue;
        if (usd->pathProperty[p] && usd->pathParent[p] < usd->pathCount) MapPut(arena, properties, (u64)usd->pathParent[p] << 32 | usd->pathToken[p], s);
        else if (!usd->pathProperty[p]) primSpec[p] = s;
    }
    struct { ArrayHeader header; u32 *v; } subsets = {0};
    for (u32 prim = 0; prim < usd->pathCount; ++prim) {
        u64 type = primSpec[prim] != UINT32_MAX ? Prog__UsdField(usd, primSpec[prim], S("typeName")) : 0;
        if (type && StrIsEqual(Prog__UsdText(usd, type), S("GeomSubset"))) ArrayPush(arena, subsets, prim);
    }
    // Z is up as the stage says, which Blender's exports do; Y otherwise.
    u32 root = UINT32_MAX;
    for (u32 i = 0; i < usd->pathCount && root == UINT32_MAX; ++i) if (usd->pathParent[i] == UINT32_MAX && primSpec[i] != UINT32_MAX) root = i;
    u64 up = root != UINT32_MAX ? Prog__UsdField(usd, primSpec[root], S("upAxis")) : 0;
    mesh->zUp = up && Prog__UsdInlined(up) && Prog__UsdPayload(up) < usd->tokenCount && StrIsEqual(usd->tokens[Prog__UsdPayload(up)], S("Z"));
    Prog__Affine *world = ArenaPushArray(arena, Max(usd->pathCount, 1u), Prog__Affine);
    b8 *placed = ArenaPushArray(arena, Max(usd->pathCount, 1u), b8);
    u32 pointsToken = Prog__UsdTokenIndex(usd, S("points")), countsToken = Prog__UsdTokenIndex(usd, S("faceVertexCounts"));
    u32 indicesToken = Prog__UsdTokenIndex(usd, S("faceVertexIndices"));
    for (u32 prim = 0; prim < usd->pathCount && !P_IsCancelled(cancel); ++prim) {
        u64 type = primSpec[prim] != UINT32_MAX ? Prog__UsdField(usd, primSpec[prim], S("typeName")) : 0;
        if (!type || !Prog__UsdInlined(type) || Prog__UsdPayload(type) >= usd->tokenCount || !StrIsEqual(usd->tokens[Prog__UsdPayload(type)], S("Mesh"))) continue;
        const u32 *pointsSpec = MapGetPtrNull(properties, (u64)prim << 32 | pointsToken);
        const u32 *countsSpec = MapGetPtrNull(properties, (u64)prim << 32 | countsToken), *indicesSpec = MapGetPtrNull(properties, (u64)prim << 32 | indicesToken);
        if (!pointsSpec || !countsSpec || !indicesSpec) continue;
        u64 pointCount, faceCount, cornerCount;
        f32 *points = Prog__UsdVec3(arena, usd, Prog__UsdField(usd, *pointsSpec, S("default")), &pointCount);
        i32 *counts = Prog__UsdIntArray(arena, usd, Prog__UsdField(usd, *countsSpec, S("default")), &faceCount);
        i32 *corners = Prog__UsdIntArray(arena, usd, Prog__UsdField(usd, *indicesSpec, S("default")), &cornerCount);
        if (!points || !counts || !corners || pointCount >= UINT32_MAX) continue;
        // Its place: its own ops, then each parent's, worked out once for each.
        u32 chain[256], depth = 0;
        for (u32 p = prim; p < usd->pathCount && !placed[p] && depth < CArrayCount(chain); p = usd->pathParent[p]) chain[depth++] = p;
        while (depth--) {
            u32 p = chain[depth], up2 = usd->pathParent[p];
            Prog__Affine above = up2 < usd->pathCount && placed[up2] ? world[up2] : Prog__AffineIdentity;
            world[p] = Prog__AffineMultiply(above, Prog__UsdLocal(arena, usd, p, primSpec, &properties));
            placed[p] = true;
        }
        Scratch scratch = GetScratchEx(arena);
        f32 *at = ArenaPushArrayNoZero(scratch.arena, Max(pointCount, (u64)1) * 3, f32);
        for (u64 v = 0; v < pointCount; ++v) Prog__MeshPoint(at + v * 3, &world[prim], points[v * 3], points[v * 3 + 1], points[v * 3 + 2]);
        // Its looks: its own material's, then each subset's, whose faces they are drawn in; the texture coordinates the first picture names.
        Prog_MeshPart looks[17];
        u32 lookCount = 1, *lookOf = ArenaPushArray(scratch.arena, Max(faceCount, (u64)1), u32);
        String uvName = S("primvars:st");
        u32 bound = Prog__UsdBound(usd, &properties, prim);
        looks[0] = bound != UINT32_MAX ? Prog__UsdLook(arena, usd, &properties, bound, zip, mesh, &uvName) : (Prog_MeshPart){ .image = UINT32_MAX };
        for (u64 i = 0; i < subsets.header.count && lookCount < CArrayCount(looks); ++i) {
            u32 subset = subsets.v[i];
            const u32 *faces = usd->pathParent[subset] == prim ? Prog__UsdProperty(usd, &properties, subset, S("indices")) : NULL;
            u32 material = faces ? Prog__UsdBound(usd, &properties, subset) : UINT32_MAX;
            u64 n = 0;
            i32 *list = material != UINT32_MAX ? Prog__UsdIntArray(scratch.arena, usd, Prog__UsdField(usd, *faces, S("default")), &n) : NULL;
            if (!list) continue;
            looks[lookCount] = Prog__UsdLook(arena, usd, &properties, material, zip, mesh, &uvName);
            for (u64 k = 0; k < n; ++k) if (list[k] >= 0 && (u64)list[k] < faceCount) lookOf[list[k]] = lookCount;
            ++lookCount;
        }
        // Its vertices' colors, linear: displayColor, or else the first color primvar, as Blender writes a color attribute.
        Prog__UsdPrimvar uv, color;
        b32 mapped = Prog__UsdReadPrimvar(scratch.arena, usd, &properties, prim, uvName, 2, &uv);
        b32 colored = Prog__UsdReadPrimvar(scratch.arena, usd, &properties, prim, S("primvars:displayColor"), 4, &color);
        for (u32 s = 0; s < usd->specCount && !colored; ++s) {
            u32 p = usd->specPath[s];
            if (p >= usd->pathCount || !usd->pathProperty[p] || usd->pathParent[p] != prim) continue;
            String name = usd->tokens[usd->pathToken[p] < usd->tokenCount ? usd->pathToken[p] : 0], typeName = Prog__UsdText(usd, Prog__UsdField(usd, s, S("typeName")));
            if (StrIsEqual(StrFromTo(name, 0, 9), S("primvars:")) && StrIsEqual(StrFromTo(typeName, 0, 5), S("color"))) colored = Prog__UsdReadPrimvar(scratch.arena, usd, &properties, prim, name, 4, &color);
        }
        // A color3 has no alpha, which reads as 0 here.
        b32 opaque = colored && color.count && color.values[3] == 0;
        Prog__Corners made = Prog__CornersMake(scratch.arena, pointCount, cornerCount);
        u64 *starts = ArenaPushArrayNoZero(scratch.arena, Max(faceCount, (u64)1), u64);
        for (u64 f = 0, first = 0; f < faceCount; first += (u64)Max(counts[f], 0), ++f) starts[f] = first;
        for (u32 look = 0; look < lookCount; ++look) {
            Prog__MeshLook(arena, mesh, &looks[look]);
            for (u64 f = 0; f < faceCount; ++f) {
                if (lookOf[f] != look) continue;
                u64 first = starts[f], end = Min(first + (u64)Max(counts[f], 0), cornerCount);
                u32 fan = 0, previous = 0;
                for (u64 c = first; c < end; ++c) {
                    i32 point = corners[c];
                    u32 corner = UINT32_MAX;
                    if (point >= 0 && (u64)point < pointCount) {
                        u64 uvAt = mapped ? Prog__UsdPrimvarAt(&uv, c, (u64)point, f) : UINT64_MAX, colorAt = colored ? Prog__UsdPrimvarAt(&color, c, (u64)point, f) : UINT64_MAX;
                        Prog__MeshCorner key = { (u32)point, (u32)(uvAt + 1), (u32)(colorAt + 1), 0 };
                        corner = Prog__CornersFind(&made, key);
                        if (corner == UINT32_MAX && mesh->positions.header.count / 3 < UINT32_MAX) {
                            corner = (u32)(mesh->positions.header.count / 3);
                            MemCopy(ArrayAdd(arena, mesh->positions, 3), at + (u64)point * 3, 12);
                            if (uvAt != UINT64_MAX) {
                                f32 *t = Prog__MeshUvs(arena, mesh) + (u64)corner * 2;
                                t[0] = uv.values[uvAt * 2];
                                t[1] = 1 - uv.values[uvAt * 2 + 1];
                            }
                            if (colorAt != UINT64_MAX) {
                                const f32 *rgba = color.values + colorAt * 4;
                                Prog__MeshColors(arena, mesh)[corner] = Prog__LinearColor(rgba[0], rgba[1], rgba[2], opaque ? 1 : rgba[3]) | 0xFF000000u;
                            }
                            Prog__CornersAdd(&made, key, corner);
                        }
                    }
                    if (c == first) fan = corner;
                    else if (c >= first + 2) Prog__MeshTriangle(arena, mesh, fan, previous, corner);
                    previous = corner;
                }
            }
        }
        ReleaseScratch(scratch);
    }
    return mesh->indices.header.count > 0;
}

function b32 Prog__ReadUsd(Arena *arena, String path, String data, const P_CancelToken *cancel, Prog_Mesh *mesh)
{
    // A .usdz is a zip whose first file is its root layer, and which holds the pictures its materials use.
    String zip = {0};
    if (data.length >= 4 && Prog__Read32((const u8 *)data.value) == 0x04034B50) zip = data, data = Prog__ZipView(arena, zip, (String){0});
    Prog__Usd usd = {0};
    if (!(Prog__UsdIsText(data) ? Prog__UsdParseText(arena, data, &usd) : Prog__UsdParse(arena, data, &usd))) return false;
    return Prog__UsdMeshes(arena, &usd, zip, cancel, mesh);
}

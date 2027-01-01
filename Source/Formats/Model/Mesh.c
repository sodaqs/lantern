// What the readers of 3D models share: the mesh a file's triangles go into, its parts with their colors and pictures, and the matrices that
// place them.

// The colors of every vertex so far, padding the new ones unset, for the reader to set those it has.
function u32 *Prog__MeshColors(Arena *arena, Prog_Mesh *mesh)
{
    u64 vertices = mesh->positions.header.count / 3, have = mesh->colors.header.count;
    if (vertices > have) {
        u32 *added = ArrayAdd(arena, mesh->colors, vertices - have);
        for (u64 i = 0; i < vertices - have; ++i) added[i] = Prog_ModelUnset;
    }
    return mesh->colors.v;
}

// The texture coordinates of every vertex so far, padding the new ones with 0, for the reader to set those it has.
function f32 *Prog__MeshUvs(Arena *arena, Prog_Mesh *mesh)
{
    u64 vertices = mesh->positions.header.count / 3, have = mesh->uvs.header.count / 2;
    if (vertices > have) MemZero(ArrayAdd(arena, mesh->uvs, (vertices - have) * 2), (vertices - have) * 8);
    return mesh->uvs.v;
}

// Starts a part at the triangles added next, in `color` (0 for the default) and picture `image`, or in `bare` when that does not decode
// (0 for `color`); one started where no triangle followed is replaced.
function void Prog__MeshPart(Arena *arena, Prog_Mesh *mesh, u32 color, u32 image, u32 bare)
{
    u64 first = mesh->indices.header.count;
    if (mesh->parts.header.count && mesh->parts.v[mesh->parts.header.count - 1].first == first) --mesh->parts.header.count;
    ArrayPush(arena, mesh->parts, ((Prog_MeshPart){ .first = first, .color = color, .image = image, .bare = bare }));
}

// Starts a part in the look `look`, see-through as it is.
function void Prog__MeshLook(Arena *arena, Prog_Mesh *mesh, const Prog_MeshPart *look)
{
    Prog__MeshPart(arena, mesh, look->color, look->image, look->bare);
    mesh->parts.v[mesh->parts.header.count - 1].blend = look->blend;
}

// A look's color made see-through by `alpha`, from 0, clear, to 1, solid, which leaves it as it was.
function void Prog__MeshAlpha(Prog_MeshPart *look, f32 alpha)
{
    if (!(alpha < 0.999f)) return;
    u32 a = (u32)((alpha <= 0 ? 0 : alpha) * 255 + 0.5f) << 24;
    look->color = look->color ? (look->color & 0x00FFFFFFu) | a : 0x00FFFFFFu | a;
    if (look->bare) look->bare = (look->bare & 0x00FFFFFFu) | a;
    look->blend = true;
}

// Linear 0 to 1 as an sRGB byte, as the colors are kept.
function u32 Prog__SrgbByte(f32 linear)
{
    f32 c = linear <= 0 ? 0 : linear >= 1 ? 1 : linear;
    c = c <= 0.0031308f ? c * 12.92f : 1.055f * powf(c, 1 / 2.4f) - 0.055f;
    return (u32)(c * 255 + 0.5f);
}

// Straight RGBA from linear red, green and blue and an alpha, as glTF's, Blender's and FBX's colors are.
function u32 Prog__LinearColor(f32 r, f32 g, f32 b, f32 a)
{
    u32 alpha = (u32)((a <= 0 ? 0 : a >= 1 ? 1 : a) * 255 + 0.5f);
    return Prog__SrgbByte(r) | Prog__SrgbByte(g) << 8 | Prog__SrgbByte(b) << 16 | alpha << 24;
}

// The picture file at `path`, a game's texture or one the system reads.
function b32 Prog__LoadPicture(Arena *arena, String path, i32 side, P_Image *image)
{
    i32 width = 0, height = 0;
    return Prog_IsBlp(path) ? Prog_LoadBlp(arena, path, side, image, NULL, NULL) : P_LoadImageFile(arena, path, side, image, &width, &height);
}

// The picture `bytes` hold, or else the file `name` names, absolute or next to the model at `model`, or by its own name there when that
// is missing, to fit `side` squared.
function b32 Prog__DecodeImage(Arena *arena, String model, i32 side, String name, String bytes, P_Image *out)
{
    P_Image image = {0};
    b32 read = bytes.length && (Prog_DecodeBlp(arena, bytes, side, &image, NULL, NULL) || P_LoadImageBytes(arena, bytes, side, &image));
    if (!read && name.length) {
        // Written with either slash, relative to the model or not.
        Scratch scratch = GetScratchEx(arena);
        u8 *slashed = ArenaPushArrayNoZero(scratch.arena, name.length + 1, u8);
        for (u64 i = 0; i < name.length; ++i) slashed[i] = name.value[i] == '\\' ? '/' : (u8)name.value[i];
        String file = StrMake((const char *)slashed, name.length);
        // Blender writes a path next to its file as "//name".
        if (StrIsEqual(StrFromTo(file, 0, 2), S("//"))) file = StrFrom(file, 2);
        b32 absolute = (file.length && file.value[0] == '/') || (file.length > 1 && file.value[1] == ':');
        String parent = Prog_ParentPath(model);
        if (!absolute) read = Prog__LoadPicture(arena, Prog_JoinPath(scratch.arena, parent, file), side, &image);
        // Not one on another computer, which a file only looked at would have Windows sign in to, sending its credentials.
        b32 remote = StrIsEqual(StrFromTo(file, 0, 2), S("//"));
        if (!read && absolute && !remote) read = Prog__LoadPicture(arena, file, side, &image);
        Index slash = StrIndexChar(file, '/', SSF_SearchBackwards);
        if (!read && slash.exists) read = Prog__LoadPicture(arena, Prog_JoinPath(scratch.arena, parent, StrFrom(file, slash.value + 1)), side, &image);
        ReleaseScratch(scratch);
    }
    if (read) *out = image;
    return read;
}

// The picture for the name `name`, from `bytes` or the file it names (see Prog__DecodeImage); UINT32_MAX when there is none or the mesh
// reads no pictures. A queued one is known to decode only once the model is read; those that do not are left out then.
function u32 Prog__MeshImage(Arena *arena, Prog_Mesh *mesh, String name, String bytes)
{
    if (!mesh->imageSide || (!name.length && !bytes.length)) return UINT32_MAX;
    for (u64 i = 0; name.length && i < mesh->imageNames.header.count; ++i) if (StrIsEqual(mesh->imageNames.v[i], name)) return (u32)i;
    if (mesh->images.header.count >= Prog_ModelMaxImages) return UINT32_MAX;
    P_Image image = {0};
    Prog__Pictures *pictures = mesh->pictures;
    if (!pictures && !Prog__DecodeImage(arena, mesh->path, mesh->imageSide, name, bytes, &image)) return UINT32_MAX;
    name = StrCopy(arena, name);
    ArrayPush(arena, mesh->images, image);
    ArrayPush(arena, mesh->imageNames, name);
    if (pictures) {
        P_MutexLock(&pictures->mutex);
        pictures->list[pictures->count++] = (Prog__Picture){ .name = name, .bytes = bytes };
        P_ConditionBroadcast(&pictures->wake);
        P_MutexUnlock(&pictures->mutex);
    }
    return (u32)(mesh->images.header.count - 1);
}

global const Prog__Affine Prog__AffineIdentity = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0 } };

function Prog__Affine Prog__AffineMultiply(Prog__Affine a, Prog__Affine b)
{
    Prog__Affine result = {0};
    for (u32 row = 0; row < 3; ++row) {
        const f32 *r = a.m + row * 4;
        for (u32 column = 0; column < 4; ++column) {
            result.m[row * 4 + column] = r[0] * b.m[column] + r[1] * b.m[4 + column] + r[2] * b.m[8 + column] + (column == 3 ? r[3] : 0);
        }
    }
    return result;
}

// Translation `t`, then rotation by the unit quaternion `q` (x, y, z, w), then scale `s`, as applied to a point read right to left.
function Prog__Affine Prog__AffineCompose(const f32 t[3], const f32 q[4], const f32 s[3])
{
    f32 x = q[0], y = q[1], z = q[2], w = q[3];
    Prog__Affine result = { {
        (1 - 2 * (y * y + z * z)) * s[0], 2 * (x * y - z * w) * s[1],       2 * (x * z + y * w) * s[2],       t[0],
        2 * (x * y + z * w) * s[0],       (1 - 2 * (x * x + z * z)) * s[1], 2 * (y * z - x * w) * s[2],       t[1],
        2 * (x * z - y * w) * s[0],       2 * (y * z + x * w) * s[1],       (1 - 2 * (x * x + y * y)) * s[2], t[2],
    } };
    return result;
}

// Euler angles in degrees, turned about X first, then Y, then Z, as a quaternion.
function void Prog__EulerQuaternion(const f32 degrees[3], f32 q[4])
{
    f32 half = 3.14159265f / 360.0f;
    f32 cx = cosf(degrees[0] * half), sx = sinf(degrees[0] * half), cy = cosf(degrees[1] * half), sy = sinf(degrees[1] * half);
    f32 cz = cosf(degrees[2] * half), sz = sinf(degrees[2] * half);
    q[0] = sx * cy * cz - cx * sy * sz;
    q[1] = cx * sy * cz + sx * cy * sz;
    q[2] = cx * cy * sz - sx * sy * cz;
    q[3] = cx * cy * cz + sx * sy * sz;
}

function void Prog__MeshPoint(f32 *out, const Prog__Affine *place, f32 x, f32 y, f32 z)
{
    const f32 *m = place->m;
    out[0] = m[0] * x + m[1] * y + m[2] * z + m[3];
    out[1] = m[4] * x + m[5] * y + m[6] * z + m[7];
    out[2] = m[8] * x + m[9] * y + m[10] * z + m[11];
}

function void Prog__MeshTriangle(Arena *arena, Prog_Mesh *mesh, u32 a, u32 b, u32 c)
{
    u32 *triangle = ArrayAdd(arena, mesh->indices, 3);
    triangle[0] = a;
    triangle[1] = b;
    triangle[2] = c;
}

function b32 Prog__IsSpace(char c) { return c == ' ' || c == '\t' || c == '\r'; }

// The decimal number at *at after any spaces, as "-1.5e3" or "2", moving *at past it; *at stays when there is none. Not exact to the last
// bit, which a preview never shows.
function b32 Prog__Number(const char **at, const char *end, f64 *value)
{
    local_persist const f64 powers[] = { 1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11, 1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22 };
    const char *p = *at;
    while (p < end && Prog__IsSpace(*p)) ++p;
    b32 negative = p < end && *p == '-';
    if (p < end && (*p == '-' || *p == '+')) ++p;
    u64 mantissa = 0;
    i32 exponent = 0, digits = 0;
    for (; p < end && (u8)(*p - '0') < 10; ++p, ++digits) {
        if (mantissa < UINT64_C(100000000000000000)) mantissa = mantissa * 10 + (u64)(*p - '0');
        else ++exponent;
    }
    if (p < end && *p == '.') {
        for (++p; p < end && (u8)(*p - '0') < 10; ++p, ++digits) {
            if (mantissa < UINT64_C(100000000000000000)) {
                mantissa = mantissa * 10 + (u64)(*p - '0');
                --exponent;
            }
        }
    }
    if (!digits) return false;
    if (p < end && (*p == 'e' || *p == 'E')) {
        const char *q = p + 1;
        b32 minus = q < end && *q == '-';
        if (q < end && (*q == '-' || *q == '+')) ++q;
        i32 e = 0;
        const char *first = q;
        for (; q < end && (u8)(*q - '0') < 10; ++q) if (e < 1000) e = e * 10 + (*q - '0');
        if (q > first) {
            exponent += minus ? -e : e;
            p = q;
        }
    }
    f64 result = (f64)mantissa;
    for (; exponent > 22; exponent -= 22) result *= 1e22;
    for (; exponent < -22; exponent += 22) result /= 1e22;
    result = exponent < 0 ? result / powers[-exponent] : result * powers[exponent];
    *value = negative ? -result : result;
    *at = p;
    return true;
}

// A software rasterizer that draws a model's mesh from a fixed view in front of it, above and to its right, for the thumbnails, and the mesh
// as the inspector hands it to the GPU.

// What a model without colors of its own is drawn in, as straight RGBA.
#define Prog_ModelGray 0xFFD4CCC8u

// A triangle's colors as drawn in software: its part's color and picture, its corners' colors and texture coordinates, and its light.
typedef struct Prog__Paint {
    u32 color;
    const P_Image *image;
    u32 corners[3];
    const f32 *uvs[3];
    f32 light;
    b32 blend;  // see-through by the part's, the corners' and the picture's alphas, rather than solid with the picture's cut out
} Prog__Paint;

// The lit color at the point weighted `l0`, `l1` and `l2` between the triangle's corners, as RGBA, opaque but where it blends; 0 where it
// is see-through.
function u32 Prog__PaintAt(const Prog__Paint *paint, f32 l0, f32 l1, f32 l2)
{
    f32 rgb[3], alpha = 1;
    for (u32 k = 0; k < 3; ++k) {
        u32 shift = k * 8;
        f32 corner = ((f32)((paint->corners[0] >> shift) & 0xFF) * l0 + (f32)((paint->corners[1] >> shift) & 0xFF) * l1 + (f32)((paint->corners[2] >> shift) & 0xFF) * l2) / 255.0f;
        rgb[k] = (f32)((paint->color >> shift) & 0xFF) * corner;
    }
    if (paint->image) {
        f32 u = paint->uvs[0][0] * l0 + paint->uvs[1][0] * l1 + paint->uvs[2][0] * l2, v = paint->uvs[0][1] * l0 + paint->uvs[1][1] * l1 + paint->uvs[2][1] * l2;
        i32 w = paint->image->width, h = paint->image->height;
        i32 x = (i32)((u - floorf(u)) * (f32)w), y = (i32)((v - floorf(v)) * (f32)h);
        u32 texel = paint->image->pixels[(u64)Min(Max(y, 0), h - 1) * (u64)w + (u64)Min(Max(x, 0), w - 1)];
        if (!paint->blend && (texel >> 24) < 128) return 0;
        for (u32 k = 0; k < 3; ++k) rgb[k] *= (f32)((texel >> (k * 8)) & 0xFF) / 255.0f;
        if (paint->blend) alpha *= (f32)(texel >> 24) / 255.0f;
    }
    if (paint->blend) {
        alpha *= (f32)(paint->color >> 24) / 255.0f;
        alpha *= ((f32)(paint->corners[0] >> 24) * l0 + (f32)(paint->corners[1] >> 24) * l1 + (f32)(paint->corners[2] >> 24) * l2) / 255.0f;
    }
    u32 coverage = (u32)MinF32(alpha * 255 + 0.5f, 255);
    if (!coverage) return 0;
    u32 result = coverage << 24;
    for (u32 k = 0; k < 3; ++k) result |= (u32)MinF32(rgb[k] * paint->light + 0.5f, 255) << (k * 8);
    return result;
}

// `order`'s `count` indices sorted by their `keys`, from the least: a radix sort of the floats' bits, turned to order as their values do.
function void Prog_SortByKey(Arena *arena, const f32 *keys, u32 *order, u64 count)
{
    if (count < 2) return;
    Scratch scratch = GetScratchEx(arena);
    u32 *bits = ArenaPushArrayNoZero(scratch.arena, count, u32), *otherBits = ArenaPushArrayNoZero(scratch.arena, count, u32);
    u32 *otherOrder = ArenaPushArrayNoZero(scratch.arena, count, u32), *from = order, *to = otherOrder;
    for (u64 i = 0; i < count; ++i) {
        u32 b;
        MemCopy(&b, &keys[order[i]], 4);
        bits[i] = b & 0x80000000u ? ~b : b | 0x80000000u;
    }
    for (u32 shift = 0; shift < 32; shift += 8) {
        u64 counts[257] = {0};
        for (u64 i = 0; i < count; ++i) ++counts[((bits[i] >> shift) & 0xFF) + 1];
        for (u32 k = 1; k < 257; ++k) counts[k] += counts[k - 1];
        for (u64 i = 0; i < count; ++i) {
            u64 at = counts[(bits[i] >> shift) & 0xFF]++;
            otherBits[at] = bits[i];
            to[at] = from[i];
        }
        u32 *swap = bits;
        bits = otherBits, otherBits = swap;
        swap = from;
        from = to, to = swap;
    }
    // Four passes leave them where they started.
    if (from != order) MemCopy(order, from, count * 4);
    ReleaseScratch(scratch);
}

// A sample's straight color `*shade` and alpha `*alpha` with `color` over them, by its alpha.
function void Prog__PaintOver(u32 *shade, u8 *alpha, u32 color)
{
    f32 a = (f32)(color >> 24) / 255, below = (f32)*alpha / 255 * (1 - a), total = a + below;
    u32 result = (u32)(total * 255 + 0.5f) << 24;
    for (u32 k = 0; k < 3; ++k) {
        f32 mixed = total > 0 ? ((f32)((color >> (k * 8)) & 0xFF) * a + (f32)((*shade >> (k * 8)) & 0xFF) * below) / total : 0;
        result |= (u32)MinF32(mixed + 0.5f, 255) << (k * 8);
    }
    *shade = result;
    *alpha = (u8)(result >> 24);
}

// Draws `shape` into `size` squared straight RGBA pixels, seen from in front of it, above and to its right without perspective, fitted to
// the square and lit from the upper left, on a clear background, in its parts' colors and pictures. It draws at twice the size and averages,
// for smooth edges. Each triangle shows the side that faces the view, so that meshes wound either way look alike. NULL when nothing was
// drawn or the job was cancelled.
function u32 *Prog_DrawMesh(Arena *arena, const Prog_ModelShape *shape, i32 size, const P_CancelToken *cancel)
{
    u64 vertices = shape->vertexCount, triangles = shape->indexCount / 3;
    if (!vertices || !triangles || size <= 0) return NULL;
    Scratch scratch = GetScratchEx(arena);
    u32 *result = NULL;
    // Turned 30 degrees about the up axis and tipped 20 degrees toward the view.
    f32 cy = 0.8660254f, sy = 0.5f, cp = 0.9396926f, sp = 0.3420201f;
    f32 *view = ArenaPushArrayNoZero(scratch.arena, vertices * 3, f32);
    f32 minX = INFINITY, minY = INFINITY, maxX = -INFINITY, maxY = -INFINITY;
    const f32 *positions = shape->positions;
    for (u64 i = 0; i < vertices; ++i) {
        f32 x = positions[i * 3], y = positions[i * 3 + 1], z = positions[i * 3 + 2];
        f32 x1 = cy * x - sy * z, z1 = sy * x + cy * z;
        f32 y2 = cp * y - sp * z1, z2 = sp * y + cp * z1;
        view[i * 3] = x1;
        view[i * 3 + 1] = y2;
        view[i * 3 + 2] = z2;
        if (isfinite(x1) && isfinite(y2)) {
            minX = MinF32(minX, x1), maxX = MaxF32(maxX, x1);
            minY = MinF32(minY, y2), maxY = MaxF32(maxY, y2);
        }
    }
    i32 side = size * 2;
    if (minX <= maxX) {
        f32 extent = MaxF32(maxX - minX, maxY - minY);
        f32 scale = extent > 0 ? (f32)side * 0.88f / extent : 1;
        f32 ox = (f32)side * 0.5f - (minX + maxX) * 0.5f * scale, oy = (f32)side * 0.5f + (minY + maxY) * 0.5f * scale;
        for (u64 i = 0; i < vertices; ++i) {
            view[i * 3] = view[i * 3] * scale + ox;
            view[i * 3 + 1] = oy - view[i * 3 + 1] * scale;
            view[i * 3 + 2] *= scale;
        }
        u64 samples = (u64)side * (u64)side;
        f32 *depth = ArenaPushArrayNoZero(scratch.arena, samples, f32);
        u32 *shade = ArenaPushArray(scratch.arena, samples, u32);
        u8 *cover = ArenaPushArray(scratch.arena, samples, u8);
        for (u64 i = 0; i < samples; ++i) depth[i] = -INFINITY;
        // The light, toward the upper left and the view.
        const f32 lx = -0.398f, ly = 0.597f, lz = 0.697f;
        b32 cancelled = false;
        const u32 *indices = shape->indices;
        // The solid parts first, then the see-through ones over them, from the farthest triangle to the nearest, which leave the depth as
        // it was.
        u32 *partOf = shape->partCount ? ArenaPushArrayNoZero(scratch.arena, triangles, u32) : NULL;
        u64 seeCount = 0;
        for (u64 t = 0, part = 0; partOf && t < triangles; ++t) {
            while (part + 1 < shape->partCount && shape->parts[part + 1].first <= t * 3) ++part;
            partOf[t] = (u32)part;
            seeCount += shape->parts[part].blend ? 1 : 0;
        }
        u32 *order = seeCount ? ArenaPushArrayNoZero(scratch.arena, seeCount, u32) : NULL;
        f32 *keys = seeCount ? ArenaPushArrayNoZero(scratch.arena, triangles, f32) : NULL;
        for (u64 t = 0, n = 0; order && t < triangles; ++t) {
            if (!shape->parts[partOf[t]].blend) continue;
            const u32 *at = indices + t * 3;
            keys[t] = at[0] < vertices && at[1] < vertices && at[2] < vertices ? view[(u64)at[0] * 3 + 2] + view[(u64)at[1] * 3 + 2] + view[(u64)at[2] * 3 + 2] : 0;
            order[n++] = (u32)t;
        }
        if (order) Prog_SortByKey(scratch.arena, keys, order, seeCount);
        for (u32 pass = 0; pass < (seeCount ? 2u : 1u) && !cancelled; ++pass)
        for (u64 k = 0; k < (pass ? seeCount : triangles); ++k) {
            if ((k & 0x3FFF) == 0x3FFF && P_IsCancelled(cancel)) {
                cancelled = true;
                break;
            }
            u64 t = pass ? order[k] : k;
            u32 part = partOf ? partOf[t] : 0;
            b32 blended = partOf && shape->parts[part].blend;
            if (blended != (pass == 1)) continue;
            u32 ia = indices[t * 3], ib = indices[t * 3 + 1], ic = indices[t * 3 + 2];
            const f32 *a = view + (u64)ia * 3, *b = view + (u64)ib * 3, *c = view + (u64)ic * 3;
            // The normal, in a space with Y up again.
            f32 ux = b[0] - a[0], uy = a[1] - b[1], uz = b[2] - a[2], vx = c[0] - a[0], vy = a[1] - c[1], vz = c[2] - a[2];
            f32 nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
            f32 length = sqrtf(nx * nx + ny * ny + nz * nz);
            if (!(length > 0)) continue;
            if (nz < 0) nx = -nx, ny = -ny, nz = -nz;
            f32 light = (nx * lx + ny * ly + nz * lz) / length;
            f32 area = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]);
            if (area < 0) {
                const f32 *swap = b;
                b = c;
                c = swap;
                u32 swapIndex = ib;
                ib = ic;
                ic = swapIndex;
                area = -area;
            }
            const Prog_MeshPart *drawn = shape->partCount ? &shape->parts[part] : NULL;
            Prog__Paint paint = {
                .color = drawn ? drawn->color : Prog_ModelGray,
                .image = drawn && drawn->image < shape->imageCount && shape->images[drawn->image].width > 0 ? &shape->images[drawn->image] : NULL,
                .corners = { shape->colors[ia], shape->colors[ib], shape->colors[ic] },
                .uvs = { shape->uvs + (u64)ia * 2, shape->uvs + (u64)ib * 2, shape->uvs + (u64)ic * 2 },
                .light = 0.22f + 0.78f * MaxF32(light, 0),
                .blend = blended,
            };
            // One color for the whole triangle when nothing varies across it.
            b32 flat = !paint.image && paint.corners[0] == paint.corners[1] && paint.corners[1] == paint.corners[2];
            u32 tone = flat ? Prog__PaintAt(&paint, 1, 0, 0) : 0;
            i32 x0 = (i32)MaxF32(floorf(MinF32(a[0], MinF32(b[0], c[0]))), 0), x1 = (i32)MinF32(floorf(MaxF32(a[0], MaxF32(b[0], c[0]))), (f32)(side - 1));
            i32 y0 = (i32)MaxF32(floorf(MinF32(a[1], MinF32(b[1], c[1]))), 0), y1 = (i32)MinF32(floorf(MaxF32(a[1], MaxF32(b[1], c[1]))), (f32)(side - 1));
            if (x0 > x1 || y0 > y1) continue;
            // A triangle inside one sample may miss its center; it takes the sample, so that dense meshes show no holes.
            if (x0 == x1 && y0 == y1) {
                u64 at = (u64)y0 * (u64)side + (u64)x0;
                f32 z = MaxF32(a[2], MaxF32(b[2], c[2]));
                u32 color = flat ? tone : Prog__PaintAt(&paint, 1.0f / 3, 1.0f / 3, 1.0f / 3);
                if (color && z > depth[at] && blended) Prog__PaintOver(&shade[at], &cover[at], color);
                else if (color && z > depth[at]) depth[at] = z, shade[at] = color, cover[at] = 255;
                continue;
            }
            if (!(area > 0)) continue;
            // Edge functions at sample centers, stepped across each row; inside where all three are not negative.
            f32 px = (f32)x0 + 0.5f, py = (f32)y0 + 0.5f, inverse = 1.0f / area;
            f32 e0x = b[1] - c[1], e1x = c[1] - a[1], e2x = a[1] - b[1];
            f32 e0y = c[0] - b[0], e1y = a[0] - c[0], e2y = b[0] - a[0];
            f32 w0Row = (c[0] - b[0]) * (py - b[1]) - (c[1] - b[1]) * (px - b[0]);
            f32 w1Row = (a[0] - c[0]) * (py - c[1]) - (a[1] - c[1]) * (px - c[0]);
            f32 w2Row = (b[0] - a[0]) * (py - a[1]) - (b[1] - a[1]) * (px - a[0]);
            f32 zx = (e0x * a[2] + e1x * b[2] + e2x * c[2]) * inverse;
            for (i32 y = y0; y <= y1; ++y) {
                f32 w0 = w0Row, w1 = w1Row, w2 = w2Row, z = (w0 * a[2] + w1 * b[2] + w2 * c[2]) * inverse;
                f32 *depthRow = depth + (u64)y * (u64)side;
                u32 *shadeRow = shade + (u64)y * (u64)side;
                u8 *coverRow = cover + (u64)y * (u64)side;
                for (i32 x = x0; x <= x1; ++x) {
                    if (w0 >= 0 && w1 >= 0 && w2 >= 0 && z > depthRow[x]) {
                        u32 color = flat ? tone : Prog__PaintAt(&paint, w0 * inverse, w1 * inverse, w2 * inverse);
                        if (color && blended) {
                            Prog__PaintOver(&shadeRow[x], &coverRow[x], color);
                        } else if (color) {
                            depthRow[x] = z;
                            shadeRow[x] = color;
                            coverRow[x] = 255;
                        }
                    }
                    w0 += e0x, w1 += e1x, w2 += e2x, z += zx;
                }
                w0Row += e0y, w1Row += e1y, w2Row += e2y;
            }
        }
        if (!cancelled) {
            // Each pixel averages its four samples, by how much each is covered: their colors weighted by it, and its sum as the alpha.
            result = ArenaPushArrayNoZero(arena, (u64)size * (u64)size, u32);
            for (i32 y = 0; y < size; ++y) {
                for (i32 x = 0; x < size; ++x) {
                    u64 at = (u64)y * 2 * (u64)side + (u64)x * 2;
                    u64 corners[4] = { at, at + 1, at + (u64)side, at + (u64)side + 1 };
                    u32 covered = 0, sum[3] = {0};
                    for (u32 k = 0; k < 4; ++k) {
                        u32 weight = cover[corners[k]];
                        covered += weight;
                        for (u32 channel = 0; channel < 3; ++channel) sum[channel] += ((shade[corners[k]] >> (channel * 8)) & 0xFF) * weight;
                    }
                    u32 pixel = 0;
                    if (covered) pixel = sum[0] / covered | (sum[1] / covered) << 8 | (sum[2] / covered) << 16 | (covered / 4) << 24;
                    result[(u64)y * (u64)size + (u64)x] = pixel;
                }
            }
        }
    }
    ReleaseScratch(scratch);
    return result;
}

// `mesh` as `shape`, in the arena: Y up, as the view turns about it; a triangle naming a vertex that is not there, or one that is not finite,
// is left out. False when no triangle is left.
function b32 Prog__ModelShape(Arena *arena, const Prog_Mesh *mesh, Prog_ModelShape *shape)
{
    *shape = (Prog_ModelShape){0};
    u64 vertices = mesh->positions.header.count / 3, triangles = mesh->indices.header.count / 3;
    if (!vertices || vertices >= UINT32_MAX || !triangles) return false;
    Scratch scratch = GetScratchEx(arena);
    f32 *positions = ArenaPushArrayNoZero(arena, vertices * 3, f32);
    f32 *uvs = ArenaPushArray(arena, vertices * 2, f32);
    u32 *colors = ArenaPushArrayNoZero(arena, vertices, u32);
    MemCopy(uvs, mesh->uvs.v, Min(mesh->uvs.header.count, vertices * 2) * 4);
    u64 colored = Min(mesh->colors.header.count, vertices);
    MemCopy(colors, mesh->colors.v, colored * 4);
    for (u64 i = colored; i < vertices; ++i) colors[i] = Prog_ModelUnset;
    b8 *valid = ArenaPushArrayNoZero(scratch.arena, vertices, b8);
    f32 low[3] = { INFINITY, INFINITY, INFINITY }, high[3] = { -INFINITY, -INFINITY, -INFINITY };
    for (u64 i = 0; i < vertices; ++i) {
        f32 x = mesh->positions.v[i * 3], y = mesh->positions.v[i * 3 + 1], z = mesh->positions.v[i * 3 + 2];
        f32 p[3] = { x, mesh->zUp ? z : y, mesh->zUp ? -y : z };
        valid[i] = (b8)(isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]));
        MemCopy(positions + i * 3, p, sizeof(p));
        for (u32 k = 0; valid[i] && k < 3; ++k) low[k] = MinF32(low[k], p[k]), high[k] = MaxF32(high[k], p[k]);
        if (!isfinite(uvs[i * 2]) || !isfinite(uvs[i * 2 + 1])) uvs[i * 2] = uvs[i * 2 + 1] = 0;
    }
    // The parts, each starting where its first triangle is kept. A vertex without a color of its own is the default gray in a part
    // without one, so that the parts and vertices that have colors are drawn in theirs alone.
    u64 partCount = Max(mesh->parts.header.count, (u64)1) + 1;
    Prog_MeshPart *parts = ArenaPushArray(arena, partCount, Prog_MeshPart);
    // The pictures that decoded, renumbered without those that did not.
    u32 renumbered[Prog_ModelMaxImages], imageCount = 0;
    for (u64 i = 0; i < mesh->images.header.count && i < Prog_ModelMaxImages; ++i) renumbered[i] = mesh->images.v[i].pixels ? imageCount++ : UINT32_MAX;
    u32 made = 0, next = 0, unset = Prog_ModelGray;
    u32 *indices = ArenaPushArrayNoZero(arena, triangles * 3, u32);
    u64 kept = 0;
    for (u64 t = 0; t < triangles; ++t) {
        // A part starts here: the first one, or the reader's next one, the triangles before its first part drawn as without parts.
        b32 starts = !made;
        const Prog_MeshPart *from = NULL;
        while (next < mesh->parts.header.count && mesh->parts.v[next].first <= t * 3) from = &mesh->parts.v[next++], starts = true;
        if (starts) {
            if (made && parts[made - 1].first == kept * 3) --made;
            u32 image = from && from->image < mesh->images.header.count && from->image < Prog_ModelMaxImages ? renumbered[from->image] : UINT32_MAX;
            u32 color = from ? (image == UINT32_MAX && from->image != UINT32_MAX && from->bare ? from->bare : from->color) : 0;
            b32 own = color || image != UINT32_MAX;
            unset = own ? 0xFFFFFFFFu : Prog_ModelGray;
            parts[made++] = (Prog_MeshPart){ .first = kept * 3, .color = color ? color : 0xFFFFFFFFu, .image = image, .blend = from && from->blend };
        }
        const u32 *at = mesh->indices.v + t * 3;
        if (at[0] >= vertices || at[1] >= vertices || at[2] >= vertices || !valid[at[0]] || !valid[at[1]] || !valid[at[2]]) continue;
        MemCopy(indices + kept * 3, at, 12);
        for (u32 k = 0; k < 3; ++k) if (!(colors[at[k]] >> 24)) colors[at[k]] = unset;
        ++kept;
    }
    for (u32 i = 0; i < made; ++i) parts[i].count = (i + 1 < made ? parts[i + 1].first : kept * 3) - parts[i].first;
    if (kept && low[0] <= high[0]) {
        f32 center[3], radius = 0;
        for (u32 k = 0; k < 3; ++k) center[k] = (low[k] + high[k]) * 0.5f;
        for (u64 i = 0; i < vertices; ++i) {
            if (!valid[i]) continue;
            f32 dx = positions[i * 3] - center[0], dy = positions[i * 3 + 1] - center[1], dz = positions[i * 3 + 2] - center[2];
            radius = MaxF32(radius, dx * dx + dy * dy + dz * dz);
        }
        // The pictures, copied out of the arena they were read into.
        P_Image *images = ArenaPushArray(arena, Max(imageCount, 1u), P_Image);
        for (u32 i = 0; i < mesh->images.header.count && i < Prog_ModelMaxImages; ++i) {
            if (renumbered[i] == UINT32_MAX) continue;
            P_Image from = mesh->images.v[i];
            u64 bytes = (u64)from.width * (u64)from.height * 4;
            images[renumbered[i]] = (P_Image){ ArenaPushArrayNoZero(arena, Max(bytes / 4, (u64)1), u32), from.width, from.height };
            MemCopy(images[renumbered[i]].pixels, from.pixels, bytes);
        }
        *shape = (Prog_ModelShape){ positions, uvs, colors, (u32)vertices, indices, kept * 3, parts, made, images, imageCount,
                                    { center[0], center[1], center[2] }, MaxF32(sqrtf(radius), 1e-6f), mesh->zUp };
    }
    ReleaseScratch(scratch);
    return shape->indexCount > 0;
}

function b32 Prog_ModelMesh(Arena *arena, String path, u64 size, const P_CancelToken *cancel, Prog_ModelShape *shape)
{
    Prog_ModelKind kind = Prog_ModelKindOf(path);
    *shape = (Prog_ModelShape){0};
    if (!kind || !size || size > Prog_ModelMaxBytes) return false;
    Scratch scratch = GetScratchEx(arena);
    String data = {0};
    Prog_Mesh mesh = { .imageSide = Prog_ModelImageSide };
    b32 result = P_ReadFileStart(scratch.arena, path, size, &data) && data.length == size && !P_IsCancelled(cancel) && Prog_ReadModel(scratch.arena, kind, path, data, cancel, &mesh) &&
                 Prog__ModelShape(arena, &mesh, shape);
    ReleaseScratch(scratch);
    return result;
}

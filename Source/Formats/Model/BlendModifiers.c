// The modifiers of a .blend's objects that change their shape: mirror, solidify, array and subdivision.

// The polygons `copies` times over, each copy's points through `move(copy, point)`, in place of the ones given.
function void Prog__BlendCopies(Arena *arena, Prog__BlendPolys *polys, u32 copies, void (*move)(void *, u32, f32 *), void *user)
{
    Prog__BlendPolys made = { .pointCount = polys->pointCount * copies, .faceCount = polys->faceCount * copies, .cornerCount = polys->cornerCount * copies };
    if (made.pointCount >= UINT32_MAX || made.cornerCount >= UINT32_MAX) return;
    made.points = ArenaPushArrayNoZero(arena, Max(made.pointCount, (u64)1) * 3, f32);
    made.faceStart = ArenaPushArrayNoZero(arena, made.faceCount + 1, u32);
    made.faceLook = ArenaPushArrayNoZero(arena, Max(made.faceCount, (u64)1), u32);
    made.cornerPoint = ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32);
    made.cornerUv = polys->cornerUv ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1) * 2, f32) : NULL;
    made.cornerColor = polys->cornerColor ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32) : NULL;
    for (u32 k = 0; k < copies; ++k) {
        u64 points = k * polys->pointCount, faces = k * polys->faceCount, corners = k * polys->cornerCount;
        for (u64 v = 0; v < polys->pointCount; ++v) {
            f32 *p = made.points + (points + v) * 3;
            MemCopy(p, polys->points + v * 3, 12);
            move(user, k, p);
        }
        for (u64 f = 0; f < polys->faceCount; ++f) {
            made.faceStart[faces + f] = (u32)(corners + polys->faceStart[f]);
            made.faceLook[faces + f] = polys->faceLook[f];
        }
        for (u64 c = 0; c < polys->cornerCount; ++c) made.cornerPoint[corners + c] = (u32)(points + polys->cornerPoint[c]);
        if (made.cornerUv) MemCopy(made.cornerUv + corners * 2, polys->cornerUv, polys->cornerCount * 8);
        if (made.cornerColor) MemCopy(made.cornerColor + corners, polys->cornerColor, polys->cornerCount * 4);
    }
    made.faceStart[made.faceCount] = (u32)made.cornerCount;
    *polys = made;
}

// `other`'s polygons added after `polys`', moved by `shift`; what one of them has of texture coordinates or colors and the other has not
// is filled in at 0 and unset.
function void Prog__BlendAppend(Arena *arena, Prog__BlendPolys *polys, const Prog__BlendPolys *other, const f32 shift[3])
{
    Prog__BlendPolys made = { .pointCount = polys->pointCount + other->pointCount, .faceCount = polys->faceCount + other->faceCount,
                              .cornerCount = polys->cornerCount + other->cornerCount };
    if (made.pointCount >= UINT32_MAX || made.cornerCount >= UINT32_MAX) return;
    made.points = ArenaPushArrayNoZero(arena, Max(made.pointCount, (u64)1) * 3, f32);
    made.faceStart = ArenaPushArrayNoZero(arena, made.faceCount + 1, u32);
    made.faceLook = ArenaPushArrayNoZero(arena, Max(made.faceCount, (u64)1), u32);
    made.cornerPoint = ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32);
    b32 mapped = polys->cornerUv || other->cornerUv, colored = polys->cornerColor || other->cornerColor;
    made.cornerUv = mapped ? ArenaPushArray(arena, Max(made.cornerCount, (u64)1) * 2, f32) : NULL;
    made.cornerColor = colored ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32) : NULL;
    MemCopy(made.points, polys->points, polys->pointCount * 12);
    for (u64 v = 0; v < other->pointCount; ++v) for (u32 k = 0; k < 3; ++k) made.points[(polys->pointCount + v) * 3 + k] = other->points[v * 3 + k] + shift[k];
    MemCopy(made.faceStart, polys->faceStart, polys->faceCount * 4);
    MemCopy(made.faceLook, polys->faceLook, polys->faceCount * 4);
    for (u64 f = 0; f < other->faceCount; ++f) {
        made.faceStart[polys->faceCount + f] = (u32)(polys->cornerCount + other->faceStart[f]);
        made.faceLook[polys->faceCount + f] = other->faceLook[f];
    }
    made.faceStart[made.faceCount] = (u32)made.cornerCount;
    MemCopy(made.cornerPoint, polys->cornerPoint, polys->cornerCount * 4);
    for (u64 c = 0; c < other->cornerCount; ++c) made.cornerPoint[polys->cornerCount + c] = (u32)(polys->pointCount + other->cornerPoint[c]);
    if (mapped && polys->cornerUv) MemCopy(made.cornerUv, polys->cornerUv, polys->cornerCount * 8);
    if (mapped && other->cornerUv) MemCopy(made.cornerUv + polys->cornerCount * 2, other->cornerUv, other->cornerCount * 8);
    for (u64 c = 0; colored && c < made.cornerCount; ++c) {
        const Prog__BlendPolys *from = c < polys->cornerCount ? polys : other;
        u64 at = c < polys->cornerCount ? c : c - polys->cornerCount;
        made.cornerColor[c] = from->cornerColor ? from->cornerColor[at] : Prog_ModelUnset;
    }
    *polys = made;
}

// A mirror's copy across one axis: the first as it is, the second turned over that axis, about the object's origin or, with `around`, by
// the placement that turns it over about the mirror object's.
typedef struct Prog__BlendMirror { u32 axis; b32 around; Prog__Affine turn; } Prog__BlendMirror;

function void Prog__BlendMirrorMove(void *user, u32 copy, f32 *p)
{
    const Prog__BlendMirror *mirror = user;
    if (!copy) return;
    if (mirror->around) {
        f32 q[3];
        Prog__MeshPoint(q, &mirror->turn, p[0], p[1], p[2]);
        MemCopy(p, q, 12);
    } else {
        p[mirror->axis] = -p[mirror->axis];
    }
}

// The inverse of a placement that has one.
function Prog__Affine Prog__AffineInverse(Prog__Affine a)
{
    const f32 *m = a.m;
    f32 c00 = m[5] * m[10] - m[6] * m[9], c01 = m[2] * m[9] - m[1] * m[10], c02 = m[1] * m[6] - m[2] * m[5];
    f32 c10 = m[6] * m[8] - m[4] * m[10], c11 = m[0] * m[10] - m[2] * m[8], c12 = m[2] * m[4] - m[0] * m[6];
    f32 c20 = m[4] * m[9] - m[5] * m[8], c21 = m[1] * m[8] - m[0] * m[9], c22 = m[0] * m[5] - m[1] * m[4];
    f32 det = m[0] * c00 + m[1] * c10 + m[2] * c20, d = det != 0 ? 1 / det : 0;
    Prog__Affine r = { { c00 * d, c01 * d, c02 * d, 0, c10 * d, c11 * d, c12 * d, 0, c20 * d, c21 * d, c22 * d, 0 } };
    for (u32 row = 0; row < 3; ++row) r.m[row * 4 + 3] = -(r.m[row * 4] * m[3] + r.m[row * 4 + 1] * m[7] + r.m[row * 4 + 2] * m[11]);
    return r;
}

// The polygons made solid, as Solidify does by default: the surface moved along its points' normals by `thickness` as `offset` puts it,
// from -1, inward, to 1, outward, the shell beside it facing the other way, and a rim joining them along the open edges.
function void Prog__BlendSolidify(Arena *arena, Prog__BlendPolys *polys, f32 thickness, f32 offset, b32 rim)
{
    u64 points = polys->pointCount, faces = polys->faceCount, corners = polys->cornerCount;
    if (points * 2 >= UINT32_MAX || corners * 4 >= UINT32_MAX) return;
    Scratch scratch = GetScratchEx(arena);
    // The points' normals, weighted by the faces' areas, and how many faces each edge has.
    f32 *normals = ArenaPushArray(scratch.arena, Max(points, (u64)1) * 3, f32);
    struct { MapHeader header; struct { u64 key; u64 value; } *v; } edgeFaces = {0};
    for (u64 f = 0; f < faces; ++f) {
        u32 from = polys->faceStart[f], to = polys->faceStart[f + 1];
        f32 n[3] = {0};
        for (u32 c = from; c < to; ++c) {
            const f32 *a = polys->points + (u64)polys->cornerPoint[c] * 3, *b = polys->points + (u64)polys->cornerPoint[c + 1 < to ? c + 1 : from] * 3;
            n[0] += (a[1] - b[1]) * (a[2] + b[2]), n[1] += (a[2] - b[2]) * (a[0] + b[0]), n[2] += (a[0] - b[0]) * (a[1] + b[1]);
            u32 p = polys->cornerPoint[c], q = polys->cornerPoint[c + 1 < to ? c + 1 : from];
            u64 key = p < q ? (u64)p << 32 | q : (u64)q << 32 | p, count = 0;
            MapTryGet(edgeFaces, key, &count);
            MapPut(scratch.arena, edgeFaces, key, count + 1);
        }
        for (u32 c = from; c < to; ++c) for (u32 k = 0; k < 3; ++k) normals[(u64)polys->cornerPoint[c] * 3 + k] += n[k];
    }
    u64 rims = 0;
    for (u64 f = 0; rim && f < faces; ++f) {
        u32 from = polys->faceStart[f], to = polys->faceStart[f + 1];
        for (u32 c = from; c < to; ++c) {
            u32 p = polys->cornerPoint[c], q = polys->cornerPoint[c + 1 < to ? c + 1 : from];
            u64 count = 0;
            MapTryGet(edgeFaces, p < q ? (u64)p << 32 | q : (u64)q << 32 | p, &count);
            rims += count == 1;
        }
    }
    Prog__BlendPolys made = { .pointCount = points * 2, .faceCount = faces * 2 + rims, .cornerCount = corners * 2 + rims * 4 };
    made.points = ArenaPushArrayNoZero(arena, Max(made.pointCount, (u64)1) * 3, f32);
    made.faceStart = ArenaPushArrayNoZero(arena, made.faceCount + 1, u32);
    made.faceLook = ArenaPushArrayNoZero(arena, Max(made.faceCount, (u64)1), u32);
    made.cornerPoint = ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32);
    made.cornerUv = polys->cornerUv ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1) * 2, f32) : NULL;
    made.cornerColor = polys->cornerColor ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32) : NULL;
    f32 out = thickness * (offset + 1) / 2, in = thickness * (offset - 1) / 2;
    for (u64 v = 0; v < points; ++v) {
        f32 *n = normals + v * 3, length = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]), scale = length > 0 ? 1 / length : 0;
        for (u32 k = 0; k < 3; ++k) {
            made.points[v * 3 + k] = polys->points[v * 3 + k] + n[k] * scale * out;
            made.points[(points + v) * 3 + k] = polys->points[v * 3 + k] + n[k] * scale * in;
        }
    }
    // The surface, then the shell with each face's corners the other way round, then the rim's quads.
    u64 at = 0, face = 0;
    for (u32 shell = 0; shell < 2; ++shell) {
        for (u64 f = 0; f < faces; ++f, ++face) {
            u32 from = polys->faceStart[f], to = polys->faceStart[f + 1];
            made.faceStart[face] = (u32)at;
            made.faceLook[face] = polys->faceLook[f];
            for (u32 k = 0; k < to - from; ++k, ++at) {
                u32 c = shell ? to - 1 - k : from + k;
                made.cornerPoint[at] = (u32)(polys->cornerPoint[c] + (shell ? points : 0));
                if (made.cornerUv) MemCopy(made.cornerUv + at * 2, polys->cornerUv + (u64)c * 2, 8);
                if (made.cornerColor) made.cornerColor[at] = polys->cornerColor[c];
            }
        }
    }
    for (u64 f = 0; rims && f < faces; ++f) {
        u32 from = polys->faceStart[f], to = polys->faceStart[f + 1];
        for (u32 c = from; c < to; ++c) {
            u32 next = c + 1 < to ? c + 1 : from, p = polys->cornerPoint[c], q = polys->cornerPoint[next];
            u64 count = 0;
            MapTryGet(edgeFaces, p < q ? (u64)p << 32 | q : (u64)q << 32 | p, &count);
            if (count != 1) continue;
            made.faceStart[face] = (u32)at;
            made.faceLook[face++] = polys->faceLook[f];
            u32 quad[4] = { q, p, (u32)(p + points), (u32)(q + points) }, from4[4] = { next, c, c, next };
            for (u32 k = 0; k < 4; ++k, ++at) {
                made.cornerPoint[at] = quad[k];
                if (made.cornerUv) MemCopy(made.cornerUv + at * 2, polys->cornerUv + (u64)from4[k] * 2, 8);
                if (made.cornerColor) made.cornerColor[at] = polys->cornerColor[from4[k]];
            }
        }
    }
    made.faceStart[made.faceCount] = (u32)made.cornerCount;
    *polys = made;
    ReleaseScratch(scratch);
}

// An array's copies, each one step further.
function void Prog__BlendArrayMove(void *user, u32 copy, f32 *p)
{
    const f32 *step = user;
    for (u32 k = 0; k < 3; ++k) p[k] += step[k] * (f32)copy;
}

// The polygons subdivided once by Catmull-Clark: each face a fan of quads about its middle, through its edges' new points, and every point
// moved toward the average of what is around it; a boundary keeps to its edges. The texture coordinates and colors are taken between a
// face's own corners.
function void Prog__BlendSubdivide(Arena *arena, Prog__BlendPolys *polys)
{
    u64 points = polys->pointCount, faces = polys->faceCount, corners = polys->cornerCount;
    if (points + faces + corners >= UINT32_MAX / 2 || corners * 4 >= UINT32_MAX) return;
    Scratch scratch = GetScratchEx(arena);
    // Each corner's edge to the next corner of its face, found again by its two points.
    struct { MapHeader header; struct { u64 key; u64 value; } *v; } edgeAt = {0};
    u32 *cornerEdge = ArenaPushArrayNoZero(scratch.arena, Max(corners, (u64)1), u32);
    struct { ArrayHeader header; u32 *v; } edgeA = {0}, edgeB = {0}, edgeFaces = {0};
    struct { ArrayHeader header; f32 *v; } edgeFaceSum = {0};
    f32 *facePoint = ArenaPushArray(scratch.arena, Max(faces, (u64)1) * 3, f32);
    for (u64 f = 0; f < faces; ++f) {
        u32 from = polys->faceStart[f], to = polys->faceStart[f + 1];
        for (u32 c = from; c < to; ++c) for (u32 k = 0; k < 3; ++k) facePoint[f * 3 + k] += polys->points[(u64)polys->cornerPoint[c] * 3 + k] / (f32)(to - from);
        for (u32 c = from; c < to; ++c) {
            u32 a = polys->cornerPoint[c], b = polys->cornerPoint[c + 1 < to ? c + 1 : from];
            u64 key = a < b ? (u64)a << 32 | b : (u64)b << 32 | a, at = 0;
            if (!MapTryGet(edgeAt, key, &at)) {
                at = edgeA.header.count;
                MapPut(scratch.arena, edgeAt, key, at);
                ArrayPush(scratch.arena, edgeA, a);
                ArrayPush(scratch.arena, edgeB, b);
                ArrayPush(scratch.arena, edgeFaces, 0);
                for (u32 k = 0; k < 3; ++k) ArrayPush(scratch.arena, edgeFaceSum, 0.0f);
            }
            cornerEdge[c] = (u32)at;
            ++edgeFaces.v[at];
            for (u32 k = 0; k < 3; ++k) edgeFaceSum.v[at * 3 + k] += facePoint[f * 3 + k];
        }
    }
    u64 edges = edgeA.header.count;
    // The edges' new points: the average of their ends and their faces' middles, or their middles on a boundary.
    f32 *edgePoint = ArenaPushArrayNoZero(scratch.arena, Max(edges, (u64)1) * 3, f32);
    f32 *aroundEdges = ArenaPushArray(scratch.arena, Max(points, (u64)1) * 3, f32), *aroundFaces = ArenaPushArray(scratch.arena, Max(points, (u64)1) * 3, f32);
    f32 *boundary = ArenaPushArray(scratch.arena, Max(points, (u64)1) * 3, f32);
    u32 *edgeCount = ArenaPushArray(scratch.arena, Max(points, (u64)1), u32), *faceCount = ArenaPushArray(scratch.arena, Max(points, (u64)1), u32);
    u32 *boundaryCount = ArenaPushArray(scratch.arena, Max(points, (u64)1), u32);
    for (u64 e = 0; e < edges; ++e) {
        const f32 *a = polys->points + (u64)edgeA.v[e] * 3, *b = polys->points + (u64)edgeB.v[e] * 3;
        b32 open = edgeFaces.v[e] < 2;
        for (u32 k = 0; k < 3; ++k) {
            f32 middle = (a[k] + b[k]) / 2;
            edgePoint[e * 3 + k] = open ? middle : (a[k] + b[k] + edgeFaceSum.v[e * 3 + k]) / (f32)(2 + edgeFaces.v[e]);
            aroundEdges[(u64)edgeA.v[e] * 3 + k] += middle, aroundEdges[(u64)edgeB.v[e] * 3 + k] += middle;
            if (open) boundary[(u64)edgeA.v[e] * 3 + k] += b[k], boundary[(u64)edgeB.v[e] * 3 + k] += a[k];
        }
        ++edgeCount[edgeA.v[e]], ++edgeCount[edgeB.v[e]];
        if (open) ++boundaryCount[edgeA.v[e]], ++boundaryCount[edgeB.v[e]];
    }
    for (u64 f = 0; f < faces; ++f) {
        for (u32 c = polys->faceStart[f]; c < polys->faceStart[f + 1]; ++c) {
            ++faceCount[polys->cornerPoint[c]];
            for (u32 k = 0; k < 3; ++k) aroundFaces[(u64)polys->cornerPoint[c] * 3 + k] += facePoint[f * 3 + k];
        }
    }
    // The new points: the old ones moved, then the edges', then the faces'.
    Prog__BlendPolys made = { .pointCount = points + edges + faces, .faceCount = corners, .cornerCount = corners * 4 };
    made.points = ArenaPushArrayNoZero(arena, made.pointCount * 3, f32);
    for (u64 v = 0; v < points; ++v) {
        const f32 *p = polys->points + v * 3;
        f32 *q = made.points + v * 3;
        u32 n = edgeCount[v];
        for (u32 k = 0; k < 3; ++k) {
            if (boundaryCount[v] == 2) q[k] = (boundary[v * 3 + k] + 6 * p[k]) / 8;
            else if (boundaryCount[v] || !n || !faceCount[v]) q[k] = p[k];
            else q[k] = (aroundFaces[v * 3 + k] / (f32)faceCount[v] + 2 * aroundEdges[v * 3 + k] / (f32)n + (f32)(n - 3) * p[k]) / (f32)n;
        }
    }
    MemCopy(made.points + points * 3, edgePoint, edges * 12);
    MemCopy(made.points + (points + edges) * 3, facePoint, faces * 12);
    // Each corner's quad: its point, its edge's, the face's middle and the edge's before it.
    made.faceStart = ArenaPushArrayNoZero(arena, made.faceCount + 1, u32);
    made.faceLook = ArenaPushArrayNoZero(arena, Max(made.faceCount, (u64)1), u32);
    made.cornerPoint = ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32);
    made.cornerUv = polys->cornerUv ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1) * 2, f32) : NULL;
    made.cornerColor = polys->cornerColor ? ArenaPushArrayNoZero(arena, Max(made.cornerCount, (u64)1), u32) : NULL;
    u64 quad = 0;
    for (u64 f = 0; f < faces; ++f) {
        u32 from = polys->faceStart[f], to = polys->faceStart[f + 1], count = to - from;
        f32 middleUv[2] = {0};
        f32 middleColor[4] = {0};
        for (u32 c = from; c < to; ++c) {
            if (polys->cornerUv) middleUv[0] += polys->cornerUv[c * 2] / (f32)count, middleUv[1] += polys->cornerUv[c * 2 + 1] / (f32)count;
            for (u32 k = 0; polys->cornerColor && k < 4; ++k) middleColor[k] += (f32)((polys->cornerColor[c] >> (k * 8)) & 0xFF) / (f32)count;
        }
        for (u32 c = from; c < to; ++c, ++quad) {
            u32 before = c > from ? c - 1 : to - 1, after = c + 1 < to ? c + 1 : from;
            u64 at = quad * 4;
            made.faceStart[quad] = (u32)at;
            made.faceLook[quad] = polys->faceLook[f];
            made.cornerPoint[at] = polys->cornerPoint[c];
            made.cornerPoint[at + 1] = (u32)(points + cornerEdge[c]);
            made.cornerPoint[at + 2] = (u32)(points + edges + f);
            made.cornerPoint[at + 3] = (u32)(points + cornerEdge[before]);
            if (made.cornerUv) {
                const f32 *here = polys->cornerUv + c * 2, *next = polys->cornerUv + after * 2, *last = polys->cornerUv + before * 2;
                f32 uv[8] = { here[0], here[1], (here[0] + next[0]) / 2, (here[1] + next[1]) / 2, middleUv[0], middleUv[1], (here[0] + last[0]) / 2, (here[1] + last[1]) / 2 };
                MemCopy(made.cornerUv + at * 2, uv, sizeof(uv));
            }
            if (made.cornerColor) {
                u32 here = polys->cornerColor[c], next = polys->cornerColor[after], last = polys->cornerColor[before], mix[3] = {0}, middle = 0;
                for (u32 k = 0; k < 4; ++k) {
                    u32 shift = k * 8, h = (here >> shift) & 0xFF;
                    mix[0] |= ((h + ((next >> shift) & 0xFF) + 1) / 2) << shift;
                    mix[1] |= ((h + ((last >> shift) & 0xFF) + 1) / 2) << shift;
                    middle |= (u32)(middleColor[k] + 0.5f) << shift;
                }
                made.cornerColor[at] = here, made.cornerColor[at + 1] = mix[0], made.cornerColor[at + 2] = middle, made.cornerColor[at + 3] = mix[1];
            }
        }
    }
    made.faceStart[made.faceCount] = (u32)made.cornerCount;
    *polys = made;
    ReleaseScratch(scratch);
}

function void Prog__BlendModify(Arena *arena, const Prog__Blend *blend, const Prog__BlendBlock *object, u32 lookCount, Prog__BlendPolys *polys)
{
    u32 objectType = Prog__BlendStruct(blend, S("Object")), modifierType = Prog__BlendStruct(blend, S("ModifierData"));
    u32 mirrorType = Prog__BlendStruct(blend, S("MirrorModifierData")), arrayType = Prog__BlendStruct(blend, S("ArrayModifierData"));
    u32 subsurfType = Prog__BlendStruct(blend, S("SubsurfModifierData")), solidifyType = Prog__BlendStruct(blend, S("SolidifyModifierData"));
    if (modifierType == UINT32_MAX) return;
    u32 steps = 0;
    for (const Prog__BlendBlock *modifier = Prog__BlendAt(blend, object, Prog__BlendPointer(blend, objectType, object->data, object->length, S("modifiers")));
         modifier && steps < 64; modifier = Prog__BlendAt(blend, object, Prog__BlendPointer(blend, modifierType, modifier->data, modifier->length, S("next"))), ++steps) {
        // Shown in the viewport.
        if (!(Prog__BlendInt(blend, modifierType, modifier->data, modifier->length, S("mode")) & 1)) continue;
        const u8 *data = modifier->data;
        u64 size = modifier->length;
        if (modifier->sdna == mirrorType && mirrorType != UINT32_MAX) {
            i64 flag = Prog__BlendInt(blend, mirrorType, data, size, S("flag"));
            // About the mirror object, when it has one: into its space, turned over there, and back.
            const Prog__BlendBlock *around = Prog__BlendAt(blend, modifier, Prog__BlendPointer(blend, mirrorType, data, size, S("mirror_ob")));
            Prog__Affine self = Prog__BlendPlace(blend, objectType, object, 0), there = around && around->sdna == objectType ? Prog__BlendPlace(blend, objectType, around, 0) : self;
            for (u32 axis = 0; axis < 3; ++axis) {
                if (!(flag & (1 << (3 + axis)))) continue;
                Prog__BlendMirror mirror = { .axis = axis, .around = around && around->sdna == objectType };
                Prog__Affine flip = Prog__AffineIdentity;
                flip.m[axis * 4 + axis] = -1;
                mirror.turn = Prog__AffineMultiply(Prog__AffineInverse(self), Prog__AffineMultiply(there, Prog__AffineMultiply(flip, Prog__AffineMultiply(Prog__AffineInverse(there), self))));
                Prog__BlendCopies(arena, polys, 2, Prog__BlendMirrorMove, &mirror);
            }
        } else if (modifier->sdna == arrayType && arrayType != UINT32_MAX) {
            i64 count = Prog__BlendInt(blend, arrayType, data, size, S("count")), fit = Prog__BlendInt(blend, arrayType, data, size, S("fit_type"));
            i64 kinds = Prog__BlendInt(blend, arrayType, data, size, S("offset_type"));
            f32 offset[3] = {0}, relative[3] = {0}, step[3] = {0}, length = 0;
            Prog__BlendFloats(blend, arrayType, data, size, S("offset"), offset, 3);
            Prog__BlendFloats(blend, arrayType, data, size, S("scale"), relative, 3);
            Prog__BlendFloats(blend, arrayType, data, size, S("length"), &length, 1);
            f32 low[3] = { INFINITY, INFINITY, INFINITY }, high[3] = { -INFINITY, -INFINITY, -INFINITY };
            for (u64 v = 0; v < polys->pointCount; ++v) for (u32 k = 0; k < 3; ++k) low[k] = MinF32(low[k], polys->points[v * 3 + k]), high[k] = MaxF32(high[k], polys->points[v * 3 + k]);
            for (u32 k = 0; k < 3 && polys->pointCount; ++k) {
                if (kinds & 1) step[k] += offset[k];
                if (kinds & 2) step[k] += relative[k] * (high[k] - low[k]);
            }
            f32 stride = sqrtf(step[0] * step[0] + step[1] * step[1] + step[2] * step[2]);
            if (fit == 1) count = stride > 0 ? (i64)(length / stride + 1e-4f) + 1 : 1;
            if (count > 1 && count <= 1024 && polys->cornerCount * (u64)count < (UINT64_C(1) << 24)) Prog__BlendCopies(arena, polys, (u32)count, Prog__BlendArrayMove, step);
            // Its caps: the start cap's mesh a step before the first copy, the end cap's a step after the last.
            for (u32 end = 0; end < 2; ++end) {
                const Prog__BlendBlock *cap = Prog__BlendAt(blend, modifier, Prog__BlendPointer(blend, arrayType, data, size, end ? S("end_cap") : S("start_cap")));
                const Prog__BlendBlock *capMesh = cap && cap->sdna == objectType ? Prog__BlendAt(blend, cap, Prog__BlendPointer(blend, objectType, cap->data, cap->length, S("data"))) : NULL;
                Prog__BlendPolys capped = {0};
                if (!capMesh || capMesh->code != Prog__BlendCode('M', 'E', 0, 0) || !Prog__BlendReadPolys(arena, blend, capMesh, lookCount, &capped)) continue;
                f32 shift[3];
                for (u32 k = 0; k < 3; ++k) shift[k] = step[k] * (end ? (f32)Max(count, (i64)1) : -1);
                Prog__BlendAppend(arena, polys, &capped, shift);
            }
        } else if (modifier->sdna == subsurfType && subsurfType != UINT32_MAX) {
            // Catmull-Clark, not the simple kind, which keeps the shape.
            if (Prog__BlendInt(blend, subsurfType, data, size, S("subdivType")) != 0) continue;
            i64 levels = Min(Prog__BlendInt(blend, subsurfType, data, size, S("levels")), (i64)3);
            for (i64 level = 0; level < levels && polys->cornerCount * 4 < (UINT64_C(1) << 23); ++level) Prog__BlendSubdivide(arena, polys);
        } else if (modifier->sdna == solidifyType && solidifyType != UINT32_MAX) {
            f32 thickness = 0, offset = -1;
            Prog__BlendFloats(blend, solidifyType, data, size, S("offset"), &thickness, 1);
            Prog__BlendFloats(blend, solidifyType, data, size, S("offset_fac"), &offset, 1);
            i64 flag = Prog__BlendInt(blend, solidifyType, data, size, S("flag"));
            if (thickness != 0 && polys->cornerCount * 4 < (UINT64_C(1) << 24)) Prog__BlendSolidify(arena, polys, thickness, offset, (flag & 1) != 0);
        }
    }
}

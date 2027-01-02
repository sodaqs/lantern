// The frames shown while the graphics driver opens, which takes a tenth of a second or more, drawn on the processor into the platform's pixels.
//
// They are the same instances the OpenGL backend draws, shaded as its fragment shader does, so that its first frame looks as the last of these.
// Only what the first moments of a window have is drawn as OpenGL draws it: a blur is the window's color (R_BlurBehind), a layer's opacity
// goes to each of its parts, and no tint is dithered.

typedef struct GL_SoftSpan {
    i32 x0, y0, x1, y1;
} GL_SoftSpan;

function b32 GL__SoftHolds(GL_SoftSpan span, i32 x, i32 y)
{
    return x >= span.x0 && x < span.x1 && y >= span.y0 && y < span.y1;
}

function f32 GL__SoftClamp(f32 value) { return value < 0 ? 0 : value > 1 ? 1 : value; }

// Lays the premultiplied `source`, blue first in eight bits of fraction, over `count` pixels, of which `keep` in 256 stays. Each channel is a
// byte of its own, which the compiler does many of at once.
function void GL__SoftBlend(u32 *row, i32 count, const u32 source[4], u32 keep)
{
    u8 *at = (u8 *)row;
    u32 b = source[0] + 128, g = source[1] + 128, r = source[2] + 128, a = source[3] + 128;
    // An opaque fill has nothing to blend with.
    if (!keep) {
        u32 pixel = a >> 8 << 24 | r >> 8 << 16 | g >> 8 << 8 | b >> 8;
        for (i32 i = 0; i < count; ++i) row[i] = pixel;
        return;
    }
    for (i32 i = 0; i < count; ++i, at += 4) {
        at[0] = (u8)((at[0] * keep + b) >> 8);
        at[1] = (u8)((at[1] * keep + g) >> 8);
        at[2] = (u8)((at[2] * keep + r) >> 8);
        at[3] = (u8)((at[3] * keep + a) >> 8);
    }
}

// Lays `count` pixels of the straight `color` over `row`, with `tint` keeping the alpha under them, as a tint on glass does.
function void GL__SoftFill(u32 *row, i32 count, R_Color color, b32 tint)
{
    u32 alpha = (u32)(GL__SoftClamp(color.a) * 256.0f + 0.5f);
    f32 one = 255.0f * (f32)alpha;
    if (!alpha) return;
    u32 source[4] = { (u32)(GL__SoftClamp(color.b) * one), (u32)(GL__SoftClamp(color.g) * one), (u32)(GL__SoftClamp(color.r) * one), 255 * alpha };
    if (!tint) {
        GL__SoftBlend(row, count, source, 256 - alpha);
        return;
    }
    // By the alpha under it, a run of the same at a time.
    for (i32 from = 0, to = 0; from < count; from = to) {
        u32 under = row[from] >> 24;
        while (to < count && row[to] >> 24 == under) ++to;
        u32 scaled[4] = { source[0] * under / 255, source[1] * under / 255, source[2] * under / 255, under * alpha };
        GL__SoftBlend(row + from, to - from, scaled, 256 - alpha);
    }
}

function R_Color GL__SoftTexel(const GL_Kept *texture, i32 x, i32 y)
{
    x = Max(0, Min(x, texture->width - 1)), y = Max(0, Min(y, texture->height - 1));
    const u8 *at = texture->pixels + ((u64)y * (u64)texture->width + (u64)x) * texture->bytes;
    if (texture->bytes == 1) return (R_Color){ (f32)at[0] / 255.0f, 0, 0, 1 };
    return (R_Color){ (f32)at[0] / 255.0f, (f32)at[1] / 255.0f, (f32)at[2] / 255.0f, (f32)at[3] / 255.0f };
}

function R_Color GL__SoftMix(R_Color a, R_Color b, f32 t)
{
    return (R_Color){ a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t };
}

function R_Color GL__SoftSample(const GL_Kept *texture, f32 u, f32 v)
{
    f32 x = u * (f32)texture->width, y = v * (f32)texture->height;
    if (!texture->filtered && !texture->smooth) return GL__SoftTexel(texture, (i32)floorf(x), (i32)floorf(y));
    x -= 0.5f, y -= 0.5f;
    f32 left = floorf(x), top = floorf(y);
    i32 ix = (i32)left, iy = (i32)top;
    return GL__SoftMix(GL__SoftMix(GL__SoftTexel(texture, ix, iy), GL__SoftTexel(texture, ix + 1, iy), x - left),
                       GL__SoftMix(GL__SoftTexel(texture, ix, iy + 1), GL__SoftTexel(texture, ix + 1, iy + 1), x - left), y - top);
}

// The straight color GL_FragmentShader gives the pixel whose center is (px, py).
function R_Color GL__SoftShade(const GL_Instance *instance, const GL_Kept *texture, u32 kind, f32 px, f32 py)
{
    u32 shape = (u32)instance->shape;
    R_Rect r = instance->rect;
    f32 halfWidth = 0.5f * (r.x1 - r.x0), halfHeight = 0.5f * (r.y1 - r.y0), x = px - 0.5f * (r.x0 + r.x1), y = py - 0.5f * (r.y0 + r.y1);
    // A turned box's own coordinates are those from before it turned.
    if (shape & GL_ShapeTurned) {
        f32 c = instance->corners[0].r, s = instance->corners[0].g, turned = x * c + y * s;
        y = y * c - x * s;
        x = turned;
    }
    f32 acrossX = (x + halfWidth) / MaxF32(r.x1 - r.x0, 1e-6f), acrossY = (y + halfHeight) / MaxF32(r.y1 - r.y0, 1e-6f);
    R_Color color = instance->color;
    if (shape & GL_ShapeGradient) {
        f32 tx = GL__SoftClamp(acrossX), ty = GL__SoftClamp(acrossY);
        color = GL__SoftMix(GL__SoftMix(color, instance->corners[0], tx), GL__SoftMix(instance->corners[1], instance->corners[2], tx), ty);
    }
    if (shape & GL_ShapeLine) {
        f32 alongX = instance->uv.x1 - instance->uv.x0, alongY = instance->uv.y1 - instance->uv.y0, fromX = px - instance->uv.x0, fromY = py - instance->uv.y0;
        f32 t = GL__SoftClamp((fromX * alongX + fromY * alongY) / MaxF32(alongX * alongX + alongY * alongY, 1e-6f));
        f32 dx = fromX - alongX * t, dy = fromY - alongY * t;
        color.a *= GL__SoftClamp(0.5f - (sqrtf(dx * dx + dy * dy) - instance->radius));
        return color;
    }
    f32 radius = MinF32(instance->radius, MinF32(halfWidth, halfHeight));
    u32 corner = x < 0 ? (y < 0 ? R_Shape_SquareTopLeft : R_Shape_SquareBottomLeft) : (y < 0 ? R_Shape_SquareTopRight : R_Shape_SquareBottomRight);
    if (shape & corner) radius = 0;
    f32 qx = fabsf(x) - halfWidth + radius, qy = fabsf(y) - halfHeight + radius, ox = MaxF32(qx, 0), oy = MaxF32(qy, 0);
    f32 distance = sqrtf(ox * ox + oy * oy) + MinF32(MaxF32(qx, qy), 0) - radius;
    if (shape & R_Shape_Inverted) distance = -distance;
    f32 alpha = GL__SoftClamp(0.5f - distance);
    if (instance->softness > 0) {
        f32 into = GL__SoftClamp(-distance / instance->softness);
        alpha = into * into * (3 - 2 * into);
    }
    if (instance->thickness > 0) alpha *= GL__SoftClamp(0.5f + distance + instance->thickness);
    if (kind && texture && alpha > 0) {
        R_Color picture = GL__SoftSample(texture, instance->uv.x0 + (instance->uv.x1 - instance->uv.x0) * acrossX, instance->uv.y0 + (instance->uv.y1 - instance->uv.y0) * acrossY);
        if (kind == 1) {
            alpha *= picture.r;
        } else {
            f32 divide = kind == 4 ? MaxF32(picture.a, 0.004f) : 1;
            color = (R_Color){ color.r * picture.r / divide, color.g * picture.g / divide, color.b * picture.b / divide, color.a * picture.a };
        }
    }
    color.a *= alpha;
    return color;
}

function void GL__SoftDraw(const GL_Batch *batch, const GL_Instance *instance)
{
    u32 shape = (u32)instance->shape, textured = (u32)(instance->textured + 0.5f), kind = textured & 7;
    GLuint name = kind ? batch->textures[textured >> 3] : 0;
    const GL_Kept *texture = name && name <= GL.pendingCount && GL.kept[name - 1].pixels ? &GL.kept[name - 1] : NULL;
    if (kind && !texture) return;
    R_Rect box = (shape & GL_ShapeRegion) ? instance->uv : instance->rect;
    if (shape & GL_ShapeTurned) {
        f32 cx = (box.x0 + box.x1) * 0.5f, cy = (box.y0 + box.y1) * 0.5f, w = box.x1 - box.x0, h = box.y1 - box.y0, reach = 0.5f * sqrtf(w * w + h * h) + 1;
        box = (R_Rect){ cx - reach, cy - reach, cx + reach, cy + reach };
    } else if (!kind && !(shape & (GL_ShapeRegion | GL_ShapePlain | R_Shape_Inverted))) {
        // An edge between pixels shades the one it half covers.
        box = (R_Rect){ box.x0 - 1, box.y0 - 1, box.x1 + 1, box.y1 + 1 };
    }
    R_Rect covered = GL__Covered(box, batch->clip);
    GL_SoftSpan area = { Max((i32)covered.x0, 0), Max((i32)covered.y0, 0), Min((i32)covered.x1, GL.width), Min((i32)covered.y1, GL.height) };
    if (area.x1 <= area.x0 || area.y1 <= area.y0) return;
    // Most pixels of a box are well inside its edges: a fill's have its one color, and an outline's have none.
    b32 simple = !kind && instance->softness == 0 && !(shape & (GL_ShapeLine | GL_ShapeGradient | GL_ShapeTurned | R_Shape_Inverted));
    GL_SoftSpan inner = {0};
    if (shape & GL_ShapePlain) {
        inner = area;
    } else if (simple) {
        R_Rect inside = GL__Inner(instance->rect, MaxF32(ceilf(instance->radius), ceilf(instance->thickness)) + 1);
        inner = (GL_SoftSpan){ (i32)inside.x0, (i32)inside.y0, (i32)inside.x1, (i32)inside.y1 };
    }
    for (i32 y = area.y0; y < area.y1; ++y) {
        u32 *row = GL.softPixels + (i64)y * GL.width;
        for (i32 x = area.x0; x < area.x1; ++x) {
            if (GL__SoftHolds(inner, x, y)) {
                i32 end = Min(inner.x1, area.x1);
                if (instance->thickness == 0) GL__SoftFill(row + x, end - x, instance->color, batch->overBlur);
                x = end - 1;
                continue;
            }
            GL__SoftFill(row + x, 1, GL__SoftShade(instance, texture, kind, (f32)x + 0.5f, (f32)y + 0.5f), batch->overBlur);
        }
    }
}

// Draws the frame's instances, already culled, into the platform's pixels.
function void GL__SoftFrame(void)
{
    if (!GL.softPixels) return;
    // The clear color as a pixel, which a fill over nothing leaves, laid over them all.
    u32 clear = 0;
    GL__SoftFill(&clear, 1, GL.clear, false);
    for (i64 i = 0, count = (i64)GL.width * GL.height; i < count; ++i) GL.softPixels[i] = clear;
    for (u64 b = 0; b < GL.batches.header.count; ++b) {
        const GL_Batch *batch = &GL.batches.v[b];
        for (u32 i = 0; i < batch->count; ++i) GL__SoftDraw(batch, &GL.instances.v[batch->first + i]);
    }
}

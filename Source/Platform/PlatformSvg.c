// SVG drawings for both platforms through PlutoSVG, which each platform's icon files include. A picture within one is read by P_LoadImageBytes.

#include <math.h>
#include <setjmp.h>

// SVGs from this size up are not drawn, nor are those whose own size is not a sane number of pixels.
#define P__MostSvgBytes (UINT64_C(1) << 24)
#define P__MostSvgSide (1 << 20)
// What drawing one may take, past which it is left with what is drawn by then: about so many nanoseconds, and bytes.
#define P__MostSvgSteps (INT64_C(1) << 32)
#define P__MostSvgMemory (UINT64_C(1) << 29)

typedef b32 P__SvgDraw(Arena *arena, String data, i32 width, i32 height, P_Image *image);

// PlutoSVG allocates as it goes and checks neither for failure nor for how much, so its memory is counted here, in blocks that are all
// let go of at the end, and one that takes too much or too long is left by a jump.
typedef struct P__SvgBlock {
    alignas(16) struct P__SvgBlock *previous;
    struct P__SvgBlock *next;
    u64 size;
} P__SvgBlock;

typedef struct P__SvgPicture P__SvgPicture;
typedef struct P__SvgWork {
    Arena *arena;
    P__SvgBlock blocks;
    u64 memory;
    i64 steps;
    P__SvgPicture *pictures;
    i32 side;
    P_Image drawn;
    f32 width, height;
    jmp_buf stop;
} P__SvgWork;

global thread_local P__SvgWork *P__svgWork;

function void P__SvgSpend(i64 steps)
{
    if ((P__svgWork->steps -= steps) < 0) longjmp(P__svgWork->stop, 1);
}

function void P__SvgFree(void *data)
{
    if (!data) return;
    P__SvgBlock *block = (P__SvgBlock *)data - 1;
    P__svgWork->memory += block->size;
    block->previous->next = block->next;
    if (block->next) block->next->previous = block->previous;
    free(block);
}

function void *P__SvgRealloc(void *data, u64 size)
{
    P__SvgWork *work = P__svgWork;
    P__SvgBlock *old = data ? (P__SvgBlock *)data - 1 : NULL;
    if (size > work->memory) longjmp(work->stop, 1);
    P__SvgBlock *block = malloc(sizeof(*block) + size);
    if (!block) longjmp(work->stop, 1);
    work->memory -= size;
    *block = (P__SvgBlock){ .previous = &work->blocks, .next = work->blocks.next, .size = size };
    if (block->next) block->next->previous = block;
    work->blocks.next = block;
    if (old) MemCopy(block + 1, data, Min(old->size, size));
    P__SvgFree(data);
    return block + 1;
}

function void *P__SvgCalloc(u64 count, u64 size)
{
    void *result = P__SvgRealloc(NULL, count * size);
    MemZero(result, count * size);
    return result;
}

// Third-party code (Lib/): PlutoSVG and the parts of PlutoVG it draws with.
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wconversion"
#pragma GCC diagnostic ignored "-Wsign-conversion"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wfloat-conversion"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wpedantic"
#endif
#pragma push_macro("function")
#pragma push_macro("global")
#undef function
#undef global
#define malloc(size) P__SvgRealloc(NULL, (size))
#define calloc(count, size) P__SvgCalloc((count), (size))
#define realloc(data, size) P__SvgRealloc((data), (size))
#define free(data) P__SvgFree(data)
#define PLUTOVG_SPEND(steps) P__SvgSpend(steps)
#include "Lib/plutovg/plutovg-matrix.c"
#include "Lib/plutovg/plutovg-paint.c"
#undef MAX_NAME
#include "Lib/plutovg/plutovg-path.c"
#include "Lib/plutovg/plutovg-surface.c"
#include "Lib/plutovg/plutovg-blend.c"
#include "Lib/plutovg/plutovg-ft-math.c"
#include "Lib/plutovg/plutovg-ft-raster.c"
#include "Lib/plutovg/plutovg-ft-stroker.c"
#include "Lib/plutovg/plutovg-rasterize.c"
#include "Lib/plutovg/plutovg-canvas.c"
#include "Lib/plutosvg/plutosvg.c"
#undef malloc
#undef calloc
#undef realloc
#undef free
#undef ras
#undef TRUNC
#undef FRACT
#undef MIN
#undef MAX
#undef CLAMP
#undef MAX_NAME
#undef ALIGN_SIZE
#undef CHUNK_SIZE
#undef BUFFER_SIZE
#undef IS_NUM
#undef IS_ALPHA
#undef IS_WS
#undef IS_HEX
#pragma pop_macro("global")
#pragma pop_macro("function")
#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// The bytes of the base64 text at the start of `text`, up to the first character that is neither base64 nor white space.
function String P__DecodeBase64(Arena *arena, String text)
{
    u8 *bytes = ArenaPushArrayNoZero(arena, text.length / 4 * 3 + 3, u8);
    u64 count = 0;
    u32 bits = 0, pending = 0;
    for (u64 i = 0; i < text.length; ++i) {
        char c = text.value[i];
        i32 value = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
        if (value < 0) {
            if (c == ' ' || c == '\n' || c == '\r' || c == '\t') continue;
            break;
        }
        bits = bits << 6 | (u32)value;
        pending += 6;
        if (pending >= 8) {
            pending -= 8;
            bytes[count++] = (u8)(bits >> pending);
        }
    }
    return StrMake((const char *)bytes, count);
}

// The pictures of the drawing at hand, by where in its text they are, as one may be used many times.
struct P__SvgPicture {
    P__SvgPicture *next;
    const char *data;
    plutovg_surface_t *surface;
};

// A picture within the drawing, no larger than it is drawn itself; NULL for one that cannot be read. The caller lets go of it.
static plutovg_surface_t *plutovg_surface_load_from_image_base64(const char *data, int length)
{
    P__SvgWork *work = P__svgWork;
    P__SvgPicture *picture = work->pictures;
    while (picture && picture->data != data) picture = picture->next;
    if (!picture) {
        picture = ArenaPushStruct(work->arena, P__SvgPicture);
        *picture = (P__SvgPicture){ .next = work->pictures, .data = data };
        work->pictures = picture;
        P_Image image = {0};
        u64 start = PlatformNowMicroseconds();
        b32 read = P_LoadImageBytes(work->arena, P__DecodeBase64(work->arena, StrMake(data, (u64)length)), work->side, &image);
        P__SvgSpend((i64)(PlatformNowMicroseconds() - start) * 1000);
        if (read) {
            u64 size = (u64)image.width * (u64)image.height * sizeof(u32);
            if (size > work->memory) longjmp(work->stop, 1);
            work->memory -= size;
            u8 *pixels = (u8 *)image.pixels;
            plutovg_convert_rgba_to_argb(pixels, pixels, image.width, image.height, image.width * 4);
            picture->surface = plutovg_surface_create_for_data(pixels, image.width, image.height, image.width * 4);
        }
    }
    return plutovg_surface_reference(picture->surface);
}

// Draws `data` into `work->drawn`, or by `draw` when given and it can, which is told by true.
function b32 P__DrawSvg(P__SvgWork *work, Arena *arena, String data, P__SvgDraw *draw, P_Image *image)
{
    plutosvg_document_t *svg = plutosvg_document_load_from_data(data.value, (i32)data.length, -1, -1, NULL, NULL);
    if (!svg) return false;
    work->width = plutosvg_document_get_width(svg);
    work->height = plutosvg_document_get_height(svg);
    // Written so that NaN fails too, and so does a drawing so small that the scale to its side is infinite.
    f32 scale = (f32)work->side / MaxF32(work->width, work->height);
    if (!(work->width > 0 && work->height > 0 && work->width <= P__MostSvgSide && work->height <= P__MostSvgSide && isfinite(scale))) return false;
    P_Image drawn = { .width = Max(1, (i32)(work->width * scale + 0.5f)), .height = Max(1, (i32)(work->height * scale + 0.5f)) };
    if (draw && draw(arena, data, drawn.width, drawn.height, image)) return true;
    drawn.pixels = ArenaPushArray(arena, (u64)drawn.width * (u64)drawn.height, u32);
    work->drawn = drawn;
    plutovg_canvas_t *canvas = plutovg_canvas_create(plutovg_surface_create_for_data((u8 *)drawn.pixels, drawn.width, drawn.height, drawn.width * 4));
    plutovg_canvas_scale(canvas, scale, scale);
    plutosvg_document_render(svg, NULL, canvas, NULL, NULL, NULL);
    return false;
}

// An SVG drawn to `side` on its longer side, by `draw` when given and it can, else by PlutoSVG, which leaves out text, masks and filters;
// its own size in `sourceWidth` and `sourceHeight`, and false when it draws nothing.
function b32 P__DecodeSvg(Arena *arena, String data, i32 side, P__SvgDraw *draw, P_Image *image, i32 *sourceWidth, i32 *sourceHeight)
{
    if (!data.length || data.length >= P__MostSvgBytes || side <= 0) return false;
    Scratch scratch = GetScratchEx(arena);
    P__SvgWork *work = ArenaPushStruct(scratch.arena, P__SvgWork);
    work->arena = scratch.arena;
    work->memory = P__MostSvgMemory;
    work->steps = P__MostSvgSteps;
    work->side = side;
    P__svgWork = work;
    b32 result = !setjmp(work->stop) && P__DrawSvg(work, arena, data, draw, image);
    P__svgWork = NULL;
    for (P__SvgBlock *block = work->blocks.next, *next; block; block = next) {
        next = block->next;
        free(block);
    }
    P_Image drawn = work->drawn;
    for (u64 i = 0; drawn.pixels && i < (u64)drawn.width * (u64)drawn.height && !result; ++i) {
        if (!(drawn.pixels[i] >> 24)) continue;
        plutovg_convert_argb_to_rgba((u8 *)drawn.pixels, (u8 *)drawn.pixels, drawn.width, drawn.height, drawn.width * 4);
        *image = drawn;
        result = true;
    }
    if (result) {
        *sourceWidth = Max(1, (i32)(work->width + 0.5f));
        *sourceHeight = Max(1, (i32)(work->height + 0.5f));
    }
    ReleaseScratch(scratch);
    return result;
}

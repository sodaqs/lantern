// The window, the clipboard and the renderer the tests have in place of the real ones, which write down what is drawn.

typedef struct TestUIDraw {
    R_Rect rect, clip;
    R_Color color;
    u32 kind;
} TestUIDraw;

global TestUIDraw TestUIDraws[64];
global u32 TestUIDrawCount, TestUIClipDepth;
global R_Rect TestUIClips[64];
global const R_Font TestUIFont = { .lineHeight = 16 };

// While a screen's fingerprint is taken (Tests/Screens.c), everything drawn is written down here, a line each; NULL otherwise.
global StrBuilder *TestUILog;
global Arena TestUILogArena;

function void TestUILogLine(const char *format, ...)
{
    if (!TestUILog) return;
    va_list arguments;
    va_start(arguments, format);
    StrBuildFormatV(&TestUILogArena, TestUILog, format, arguments);
    va_end(arguments);
    StrBuildChar(&TestUILogArena, TestUILog, '\n');
}

function u32 TestUIHex(R_Color color)
{
    f32 parts[] = { color.r, color.g, color.b, color.a };
    u32 result = 0;
    for (u32 i = 0; i < CArrayCount(parts); ++i) result = result << 8 | (u32)(MinF32(MaxF32(parts[i], 0), 1) * 255 + 0.5f);
    return result;
}

#define TestUIRectFormat "%.1f %.1f %.1f %.1f"
#define TestUIRectParts(rect) (f64)(rect).x0, (f64)(rect).y0, (f64)(rect).x1, (f64)(rect).y1

function void TestUIRecordDraw(R_Rect rect, R_Color color, u32 kind)
{
    if (TestUILog) return;
    Check(TestUIDrawCount < CArrayCount(TestUIDraws));
    if (TestUIDrawCount < CArrayCount(TestUIDraws)) {
        TestUIDraws[TestUIDrawCount++] = (TestUIDraw){
            .rect = rect, .color = color, .kind = kind,
            .clip = TestUIClipDepth ? TestUIClips[TestUIClipDepth - 1] : (R_Rect){0},
        };
    }
}

function f32 R_TextWidth(const R_Font *font, String text)
{
    u64 position = 0, count = 0;
    f32 wide = 0;
    while (position < text.length) {
        rune c = StrDecodeUtf8(text, &position);
        ++count;
        // A font with a size has characters of several widths, and icons as wide as it is tall.
        wide += c >= 0xE000 && c < 0xF900 ? 1 : 0.4f + 0.075f * (f32)(c % 5);
    }
    return !font ? 0 : font->pixelSize > 0 ? wide * font->pixelSize : (f32)count * 8;
}

function void R_DrawRect(R_Rect rect, R_Color color, f32 cornerRadius)
{
    TestUILogLine("rect " TestUIRectFormat " #%08x r%.1f", TestUIRectParts(rect), TestUIHex(color), (f64)cornerRadius);
    TestUIRecordDraw(rect, color, 0);
}

function void R_DrawRectOutline(R_Rect rect, R_Color color, f32 cornerRadius, f32 thickness)
{
    TestUILogLine("outline " TestUIRectFormat " #%08x r%.1f w%.1f", TestUIRectParts(rect), TestUIHex(color), (f64)cornerRadius, (f64)thickness);
    TestUIRecordDraw(rect, color, 1);
}

function b32 R_FontCreate(Arena *arena, PlatformFontSource source, f32 pixelSize, R_Font *font) { return false; }
function void R_FontRelease(R_Font *font) {}

function void R_DrawText(const R_Font *font, f32 x, f32 y, R_Color color, String text)
{
    TestUILogLine("text %.1f %.1f #%08x %.1fpx %S", (f64)x, (f64)y, TestUIHex(color), (f64)(font ? font->pixelSize : 0), text);
    TestUIRecordDraw((R_Rect){x, y, x + R_TextWidth(font, text), y + font->lineHeight}, color, 2);
}

// The tests never touch the real clipboard.
global Arena TestClipboardArena;
global String TestClipboard;

global ArrayStr TestClipboardFiles;

function void PlatformClipboardSetText(String text)
{
    ArenaClear(&TestClipboardArena);
    TestClipboardFiles = (ArrayStr){0};
    TestClipboard = StrCopy(&TestClipboardArena, text);
}

function String PlatformClipboardGetText(Arena *arena)
{
    return StrCopy(arena, TestClipboard);
}

global b32 TestClipboardCut;
global u32 TestClipboardSequence;

function void PlatformClipboardSetFiles(const String *paths, u64 count, b32 cut)
{
    ArenaClear(&TestClipboardArena);
    TestClipboard = (String){0};
    TestClipboardFiles = (ArrayStr){0};
    for (u64 i = 0; i < count; ++i) ArrayPush(&TestClipboardArena, TestClipboardFiles, StrCopy(&TestClipboardArena, paths[i]));
    TestClipboardCut = cut;
    ++TestClipboardSequence;
}

function u32 PlatformClipboardSequence(void) { return TestClipboardSequence; }

function b32 PlatformClipboardGetFiles(Arena *arena, ArrayStr *paths, b32 *cut)
{
    *paths = (ArrayStr){0};
    for (u64 i = 0; i < TestClipboardFiles.header.count; ++i) ArrayPush(arena, *paths, StrCopy(arena, TestClipboardFiles.v[i]));
    *cut = TestClipboardCut;
    return paths->header.count != 0;
}

// The window code is left out too.
global u32 TestWindowCalls[5];  // minimize, maximize, close, move, fullscreen

// The control channel has no window to listen in, in the tests.
function b32 PlatformControlListen(String key) { (void)key; return false; }
function void PlatformControlReply(u64 id, String reply) { (void)id, (void)reply; }
function void PlatformControlStop(void) {}
function b32 PlatformWindowHasButtons(void) { return true; }
function b32 PlatformHasBackdrops(void) { return true; }
function b32 PlatformHasVSync(void) { return true; }
global b32 TestHasPanel;      // whether Go To can have a window of its own
global u32 TestRaises;        // how often the window was brought forward
global u32 TestHeldKeys;      // the slots of the global keys held, a bit each
global b32 TestKeysTaken;     // another program has them all
function b32 PlatformHasPanel(void) { return TestHasPanel; }
function b32 PlatformPanelNeedsBorder(void) { return false; }
function void PlatformWindowRaise(void) { ++TestRaises; }
function void PlatformWindowFlash(void) {}
function b32 PlatformHotkeyHold(u32 slot, Key key, KeyMods mods)
{
    (void)key, (void)mods;
    if (!TestKeysTaken) TestHeldKeys |= 1u << slot;
    return !TestKeysTaken;
}
function void PlatformHotkeysRelease(void) { TestHeldKeys = 0; }
function b32 PlatformWindowIsMaximized(void) { return false; }
function b32 PlatformWindowIsFullscreen(void) { return false; }
function b32 PlatformWindowNeedsBorder(void) { return false; }
function PlatformWindowInfo PlatformWindowGetInfo(void) { return (PlatformWindowInfo){0}; }
function void PlatformWindowMinimize(void) { ++TestWindowCalls[0]; }
function void P_WakeWindow(void) {}
function void PlatformWindowToggleMaximize(void) { ++TestWindowCalls[1]; }
function void PlatformWindowToggleFullscreen(void) { ++TestWindowCalls[4]; }
function void PlatformWindowClose(void) { ++TestWindowCalls[2]; }
function b32 PlatformOtherWindowAtPointer(String paths) { (void)paths; return false; }
function void PlatformDragHover(b32 active, String tab) { (void)active, (void)tab; }
function void PlatformWindowStartMove(void) { ++TestWindowCalls[3]; }
function void PlatformWindowSetSize(i32 width, i32 height, b32 maximized) {}
function void PlatformWindowRestoredSize(i32 *width, i32 *height) { *width = *height = 0; }
function b32 PlatformWindowRestoredPosition(i32 *x, i32 *y) { (void)x, (void)y; return false; }
function ArrayStr PlatformFontFamilies(Arena *arena)
{
    ArrayStr result = {0};
    String names[] = { S("Arial"), S("Consolas"), S("Georgia"), S("Inter") };
    for (u32 i = 0; TestWorldOn && i < CArrayCount(names); ++i) ArrayPush(arena, result, names[i]);
    return result;
}

#if defined(__linux__)
// Drags start in the window code, which the tests leave out.
function b32 LinuxStartDrag(String directory, const String *names, u64 count)
{
    return false;
}
#endif

// The pictures the screens of the tests' world draw, whose pixels tell one from another wherever it was put.
typedef struct TestUITexture {
    Arena arena;
    u32 *pixels;
    i32 width, height;
} TestUITexture;
global TestUITexture TestUITextures[256];

function TestUITexture *TestUIFindTexture(R_TextureHandle texture)
{
    u64 slot = texture.u64[0];
    return slot >= 2 && slot - 2 < CArrayCount(TestUITextures) && TestUITextures[slot - 2].pixels ? &TestUITextures[slot - 2] : NULL;
}

function R_TextureHandle R_TextureCreateRGBA(i32 width, i32 height, const u32 *pixels)
{
    for (u64 i = 0; TestWorldOn && i < CArrayCount(TestUITextures); ++i) {
        TestUITexture *made = &TestUITextures[i];
        if (made->pixels) continue;
        u64 count = (u64)width * (u64)height;
        made->pixels = ArenaPushArray(&made->arena, count, u32);
        if (pixels) MemCopy(made->pixels, pixels, count * sizeof(u32));
        made->width = width;
        made->height = height;
        return (R_TextureHandle){ { i + 2 } };
    }
    Check(!TestWorldOn);
    return (R_TextureHandle){ { 1 } };
}

function void R_TextureUpdateRGBA(R_TextureHandle texture, i32 x, i32 y, i32 width, i32 height, const u32 *pixels)
{
    TestUITexture *into = TestUIFindTexture(texture);
    for (i32 row = 0; into && row < height; ++row) {
        MemCopy(into->pixels + (u64)(y + row) * (u64)into->width + x, pixels + (u64)row * (u64)width, (u64)width * sizeof(u32));
    }
}

function void R_TextureSmooth(R_TextureHandle texture) {}
function u32 R_TextureReadPixel(R_TextureHandle texture, i32 x, i32 y) { return 0; }
function void R_TextureLinear(R_TextureHandle texture) {}
function R_TextureHandle R_TexturePremultiplied(R_TextureHandle texture) { return texture; }
function void R_MeshIndices(R_MeshHandle mesh, u64 first, const u32 *indices, u64 count) {}
function void R_DrawLine(f32 x0, f32 y0, f32 x1, f32 y1, f32 thickness, R_Color color)
{
    TestUILogLine("line %.1f %.1f %.1f %.1f #%08x w%.1f", (f64)x0, (f64)y0, (f64)x1, (f64)y1, TestUIHex(color), (f64)thickness);
}

function R_MeshHandle R_MeshCreate(const f32 *positions, const f32 *uvs, const u32 *colors, u32 vertexCount, const u32 *indices, u64 indexCount) { return (R_MeshHandle){ { 1, 1 } }; }
function void R_MeshRelease(R_MeshHandle mesh) {}
function void R_MeshDraw(R_MeshHandle mesh, R_TextureHandle target, i32 width, i32 height, const f32 view[16], const R_MeshPart *parts, u32 partCount)
{
    TestUILogLine("mesh %dx%d %u parts, %.2f %.2f %.2f", width, height, partCount, (f64)view[0], (f64)view[5], (f64)view[10]);
}


function b32 R_TextureExists(R_TextureHandle texture) { return TestUIFindTexture(texture) != NULL; }

function void R_TextureRelease(R_TextureHandle texture)
{
    TestUITexture *gone = TestUIFindTexture(texture);
    if (!gone) return;
    ArenaRelease(&gone->arena);
    *gone = (TestUITexture){0};
}

function b32 R_BlurBehind(R_Rect rect, f32 cornerRadius, f32 radius, f32 opacity)
{
    TestUILogLine("blur " TestUIRectFormat " r%.1f by %.1f at %.2f", TestUIRectParts(rect), (f64)cornerRadius, (f64)radius, (f64)opacity);
    return TestUILog != NULL;
}

function void R_DrawGradientRect(R_Rect rect, const R_Color corners[4], f32 cornerRadius)
{
    TestUILogLine("gradient " TestUIRectFormat " #%08x #%08x #%08x #%08x r%.1f", TestUIRectParts(rect), TestUIHex(corners[0]), TestUIHex(corners[1]), TestUIHex(corners[2]),
                  TestUIHex(corners[3]), (f64)cornerRadius);
    TestUIRecordDraw(rect, corners[0], 0);
}

function void R_DrawSoftRect(R_Rect rect, R_Color color, f32 cornerRadius, f32 softness)
{
    TestUILogLine("soft " TestUIRectFormat " #%08x r%.1f by %.1f", TestUIRectParts(rect), TestUIHex(color), (f64)cornerRadius, (f64)softness);
}

function void R_DrawImage(R_Rect rect, R_Rect uv, R_TextureHandle texture, R_Color tint)
{
    const TestUITexture *from = TestUILog ? TestUIFindTexture(texture) : NULL;
    f32 width = from ? (f32)from->width : 0, height = from ? (f32)from->height : 0;
    i32 x = from ? Min(Max((i32)((uv.x0 + uv.x1) * 0.5f * width), 0), from->width - 1) : 0, y = from ? Min(Max((i32)((uv.y0 + uv.y1) * 0.5f * height), 0), from->height - 1) : 0;
    TestUILogLine("image " TestUIRectFormat " %.1fx%.1f of %08x #%08x", TestUIRectParts(rect), (f64)((uv.x1 - uv.x0) * width), (f64)((uv.y1 - uv.y0) * height),
                  from ? from->pixels[y * from->width + x] : 0, TestUIHex(tint));
    TestUIRecordDraw(rect, tint, 3);
}

function void R_PushClip(R_Rect rect)
{
    TestUILogLine("clip " TestUIRectFormat, TestUIRectParts(rect));
    Check(TestUIClipDepth < CArrayCount(TestUIClips));
    if (TestUIClipDepth) {
        R_Rect enclosing = TestUIClips[TestUIClipDepth - 1];
        rect = (R_Rect){MaxF32(rect.x0, enclosing.x0), MaxF32(rect.y0, enclosing.y0),
                        MinF32(rect.x1, enclosing.x1), MinF32(rect.y1, enclosing.y1)};
    }
    if (TestUIClipDepth < CArrayCount(TestUIClips)) {
        TestUIClips[TestUIClipDepth++] = rect;
    }
}

function void R_PopClip(void)
{
    TestUILogLine("unclip");
    Check(TestUIClipDepth != 0);
    if (TestUIClipDepth) --TestUIClipDepth;
}

function void R_SetShape(u32 shape) { TestUILogLine("shape %x", shape); }
function void R_SetRotation(f32 radians) { TestUILogLine("turn %.2f", (f64)radians); }
function void R_BeginBlurSource(void) { TestUILogLine("blur source"); }
function void R_EndBlurSource(void) { TestUILogLine("blur source ends"); }

global u32 TestUIScaleDepth;
function void R_PushShift(f32 x, f32 y)
{
    TestUILogLine("shift %.1f %.1f", (f64)x, (f64)y);
    ++TestUIScaleDepth;
}
function void R_PushScale(f32 x, f32 y, f32 scale)
{
    TestUILogLine("scale %.3f at %.1f %.1f", (f64)scale, (f64)x, (f64)y);
    ++TestUIScaleDepth;
}
function void R_PopScale(void)
{
    TestUILogLine("unscale");
    Check(TestUIScaleDepth != 0);
    if (TestUIScaleDepth) --TestUIScaleDepth;
}

global u32 TestUILayerDepth;
function void R_PushLayer(R_Rect rect)
{
    TestUILogLine("layer " TestUIRectFormat, TestUIRectParts(rect));
    ++TestUILayerDepth;
}
function void R_PopLayer(f32 opacity)
{
    TestUILogLine("layer ends at %.2f", (f64)opacity);
    Check(TestUILayerDepth != 0);
    if (TestUILayerDepth) --TestUILayerDepth;
}

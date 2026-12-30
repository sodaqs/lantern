// Single translation unit for the whole application.

#include "Base/Base.h"
#include "Platform/Platform.h"
#include "Platform/Jobs.h"
#include "Platform/Files.h"
#include "Platform/Profile.h"
#include "Renderer/Renderer.h"
#include "UI/UI.h"
#include "Program/Program.h"

#include "Base/Base.c"
#include "Platform/PlatformEvents.c"

#if defined(_WIN32)
#include "Win/WinPlatform.c"
#include "Win/WinThreads.c"
#include "Win/WinFiles.c"
#include "Win/WinSftp.c"
#include "Win/WinIcons.c"
#include "Win/WinShell.c"
#include "Win/WinLaunch.c"
#include "Win/WinAudio.c"
#include "Win/WinWindow.c"
#include "Win/WinFont.c"
#elif defined(__linux__)
#include "Linux/LinuxPlatform.c"
#include "Linux/LinuxThreads.c"
#include "Linux/LinuxFiles.c"
#include "Linux/LinuxIcons.c"
#include "Linux/LinuxApps.c"
#include "Linux/LinuxAudio.c"
#include "Linux/LinuxWindow.c"
#include "Linux/LinuxFont.c"
#else
#error "Unsupported platform"
#endif

#include "Renderer/OpenGLRenderer.c"
#include "Renderer/SoftwareFrame.c"
#include "Renderer/Font.c"
#include "UI/UI.c"
#include "Platform/PlatformJobs.c"
#include "Platform/PlatformProfile.c"
#include "Program/Icons.c"
#include "Program/Directory.c"
#include "Program/Blp.c"
#include "Program/Models.c"
#include "Program/Office.c"
#include "Program/Usage.c"
#include "Program/Media.c"
#include "Program/Commands.c"
#include "Program/Servers.c"
#include "Program/ServerFiles.c"
#include "Program/Program.c"
#include "Program/Mcp.c"

#if defined(LOG_EVENTS)
function void LogEvent(const PlatformEvent *event)
{
    static const char *names[] = {
        "None", "CloseRequested", "Resized", "FocusChanged", "KeyDown", "KeyUp",
        "Text", "MouseMove", "MouseDown", "MouseUp", "MouseWheel", "MouseLeave", "DrivesChanged",
        "OpenPaths", "TabHover", "ColorsChanged", "ControlRequest", "GlobalHotkey",
    };
    static_assert(CArrayCount(names) == PlatformEventKind_Count);

    fprintf(stderr, "%-14s key=%u mods=%u rune=%d button=%u pos=(%.0f,%.0f) wheel=(%.2f,%.2f) size=%dx%d%s%s\n",
            names[event->kind], event->key, event->mods, event->codepoint, event->button,
            (f64)event->x, (f64)event->y, (f64)event->wheelX, (f64)event->wheelY,
            event->width, event->height, event->isRepeat ? " repeat" : "", event->panel ? " panel" : "");
}
#endif

typedef struct Prog_Loop {
    Prog_State state;
    Arena fontArena;
    R_Font font;
    R_Font detailFont;
    R_Font sectionFont;
    R_Font titleFont;
    R_Font icons;
    R_Font smallIcons;
    R_Font mediumIcons;
    f32 fontScale;    // the display scale the fonts were rasterized for
    // The inspector's monospace font, made at its size once it is first shown.
    Arena monoArena;
    R_Font mono;
    f32 monoPixels;
    // The Setup page's text at its three sizes, made while it shows, and the scale they were made for.
    Arena setupArena;
    R_Font setupFonts[4];
    f32 setupScale;
    // The families the fonts were last made from.
    Prog_FontName fontName, monoName;
    b32 running;
    b32 failed;  // the renderer could not start, which ends the run with an error
    b32 needsFrame;
    b32 transparent;  // what the window was last set to
    u8 backdrop;
    b32 vsyncOff;
    u64 startTime;  // cleared once the first frame is presented
    u64 launchTime;
    b32 shown;      // a frame has been presented
    u32 shownFrames;  // frames presented, up to the warm-up after the first
    // Go To's own window: its UI, whether it has been made and shows, and its size.
    UI_Context gotoUi;
    b32 gotoMade, gotoShown;
    i32 gotoWidth, gotoHeight;
    u64 gotoAskedAt;  // when the key that opens it was pressed
    // What each window still wants: another frame at once, or at a time.
    b32 windowNeeds, gotoNeeds;
    u64 windowWake, gotoWake;
    // A frame that is running; the system's modal loops can call back for a frame while one is, and that one is skipped.
    b32 inFrame;
    // LANTERN_CAPTURE_DIR: each presented frame is written there as frame.bmp, or with LANTERN_CAPTURE_SEQUENCE as numbered files named after their time,
    // for comparing screenshots without the window on screen, where the OS may not keep what is drawn.
    String captureDirectory;
    b32 captureSequence;
    u64 captureCount;
} Prog_Loop;

// The longest a window waits for its first frame to have everything in place, from the start of the program.
#define Prog_OpeningMicroseconds UINT64_C(200000)
// How long after the start Go To's own window is made ahead: with what the start leaves loading done, that takes milliseconds rather than a tenth of a second.
#define Prog_GoToAheadMicroseconds UINT64_C(1000000)

// Fonts are rasterized for one display scale, so another scale (a window moved to another monitor, or a changed display setting) rebuilds them.
// The old fonts stay when the new ones fail.
function b32 Prog__LoadFonts(Prog_Loop *loop, f32 scale)
{
    const f32 fontPixelSize = Prog_FontPixels;
    Arena arena = {0};
    R_Font font = {0}, detailFont = {0}, sectionFont = {0}, titleFont = {0}, icons = {0}, smallIcons = {0}, mediumIcons = {0};
    const Prog_FontName *name = &loop->state.font;
    String family = name->length ? StrMake(name->text, name->length) : Prog_DefaultFont;
    // The families the defaults are drawn in, as the system matches them, for Options to name.
    Scratch scratch = GetScratch();
    Prog_FontName *used[2] = { &loop->state.fontUsed, &loop->state.inspectorFontUsed };
    String terminal = P_TerminalFont(scratch.arena);
    String asked[2] = { Prog_DefaultFont, terminal.length ? terminal : Prog_DefaultInspectorFont };
    for (u32 i = 0; i < 2; ++i) {
        // Inter is Lantern's own, drawn as it is whatever the system has.
        String found = i == 0 ? asked[i] : PlatformFontFamilyUsed(scratch.arena, asked[i]);
        used[i]->length = (u32)Min(found.length, sizeof(used[i]->text));
        MemCopy(used[i]->text, found.value, used[i]->length);
    }
    ReleaseScratch(scratch);
    // Icons are a little smaller than the text's line height, which gives their strokes the right weight.
    // The details columns in Sonora's label size, a little under the names', so that a date keeps its time in a column of the usual share.
    b32 ok = R_FontCreate(&arena, Prog_FontSource(family), fontPixelSize * scale, &font) &&
             R_FontCreate(&arena, Prog_FontSource(family), floorf(fontPixelSize * 0.92f * scale + 0.5f), &detailFont) &&
             // The sidebar's section titles in Sonora's small text.
             R_FontCreate(&arena, Prog_FontSource(family), floorf(fontPixelSize * 0.85f * scale + 0.5f), &sectionFont) &&
             // The Settings screen's page titles in Sonora's title size.
             R_FontCreate(&arena, Prog_FontSource(family), floorf(fontPixelSize * 1.69f * scale + 0.5f), &titleFont) &&
             R_FontCreateFromMemory(&arena, Icon_FontData, sizeof(Icon_FontData), floorf(font.lineHeight * 0.92f + 0.5f), &icons) &&
             R_FontCreateFromMemory(&arena, Icon_FontData, sizeof(Icon_FontData), floorf(font.lineHeight * 0.92f * 0.7f + 0.5f), &smallIcons) &&
             R_FontCreateFromMemory(&arena, Icon_FontData, sizeof(Icon_FontData), floorf(font.lineHeight * 0.92f * 0.82f + 0.5f), &mediumIcons);
    if (!ok) {
        R_FontRelease(&font);
        R_FontRelease(&detailFont);
        R_FontRelease(&sectionFont);
        R_FontRelease(&titleFont);
        R_FontRelease(&icons);
        R_FontRelease(&smallIcons);
        R_FontRelease(&mediumIcons);
        ArenaRelease(&arena);
        return false;
    }
    R_FontRelease(&loop->font);
    R_FontRelease(&loop->detailFont);
    R_FontRelease(&loop->sectionFont);
    R_FontRelease(&loop->titleFont);
    R_FontRelease(&loop->icons);
    R_FontRelease(&loop->smallIcons);
    R_FontRelease(&loop->mediumIcons);
    ArenaRelease(&loop->fontArena);
    loop->fontArena = arena;
    loop->font = font;
    loop->detailFont = detailFont;
    loop->state.smallFont = &loop->detailFont;
    loop->sectionFont = sectionFont;
    loop->state.sectionFont = &loop->sectionFont;
    loop->titleFont = titleFont;
    loop->state.titleFont = &loop->titleFont;
    loop->icons = icons;
    loop->smallIcons = smallIcons;
    loop->state.smallIcons = &loop->smallIcons;
    loop->mediumIcons = mediumIcons;
    loop->state.mediumIcons = &loop->mediumIcons;
    loop->fontScale = scale;
    loop->fontName = *name;
    return true;
}

function void Prog__CaptureFrame(Prog_Loop *loop, const char *window, u32 width, u32 height)
{
    if (!width || !height) return;
    Arena *arena = &loop->state.frameArena;
    u64 pixels = (u64)width * height * 4, size = 54 + pixels;
    u8 *file = ArenaPushArray(arena, size, u8);
    // A 32-bit bitmap is stored bottom row first, as the pixels are read.
    file[0] = 'B'; file[1] = 'M';
    u32 fields[] = { (u32)size, 0, 54, 40, width, height };
    MemCopy(file + 2, fields, sizeof(fields));
    u16 planes[] = { 1, 32 };
    MemCopy(file + 26, planes, sizeof(planes));
    u32 rest[] = { 0, (u32)pixels };
    MemCopy(file + 30, rest, sizeof(rest));
    R_ReadPixels(width, height, file + 54);
    String name = loop->captureSequence ? StrFormat(arena, "%s-%06" PRIu64 "-%" PRIu64 ".bmp", window, loop->captureCount++, PlatformNowMicroseconds()) : StrFormat(arena, "%s.bmp", window);
    P_WriteFile(arena, StrFormat(arena, "%S/%S", loop->captureDirectory, name), StrMake((const char *)file, size));
}

function void Prog__Wake(void *user)
{
    (void)user;
    P_WakeWindow();
}

// Go To's own window at the size its display has room for, as the theme has it.
// ponytail: its text is at the main window's display's scale; give it fonts of its own if displays of two scales side by side matter.
function b32 Prog__OpenGoTo(Prog_Loop *loop, b32 show)
{
    Prog_State *state = &loop->state;
    i32 roomWidth, roomHeight;
    PlatformPanelRoom(&roomWidth, &roomHeight);
    R_Color window = Prog_CurrentTheme()->window, edge = Prog_CurrentTheme()->tabBorder;
    u32 border = 0;
    // The system's edge has no alpha, so it is the border's color over the window's.
    f32 shades[] = { window.r + (edge.r - window.r) * edge.a, window.g + (edge.g - window.g) * edge.a, window.b + (edge.b - window.b) * edge.a };
    for (u32 i = 0; i < CArrayCount(shades); ++i) border = border << 8 | (u32)(MinF32(MaxF32(shades[i], 0), 1) * 255 + 0.5f);
    PlatformPanelDesc desc = { .border = border, .square = state->squareCorners, .transparent = state->transparent, .backdrop = state->glassBackdrop };
    Prog_GoToWindowSize(state, &loop->font, &loop->icons, loop->fontScale, roomWidth, roomHeight, &desc.width, &desc.height);
    loop->gotoWidth = desc.width;
    loop->gotoHeight = desc.height;
    loop->gotoMade = true;
    return PlatformPanelOpen(desc, show);
}

function void Prog__PresentGoTo(Prog_Loop *loop, b32 empty)
{
    PlatformDrawInPanel(true);
    R_BeginFrame(loop->gotoWidth, loop->gotoHeight, Prog_CurrentTheme()->window);
    if (!empty) UI_Draw();
    R_EndFrame();
    if (!empty && loop->captureDirectory.length) Prog__CaptureFrame(loop, "goto", (u32)loop->gotoWidth, (u32)loop->gotoHeight);
    R_Present();
    PlatformDrawInPanel(false);
}

// A frame of Go To's own window, which opens and closes as the commands say. It can come in the middle of the main window's, before that one is
// built, so the UI goes back to it.
function void Prog__GoToFrame(Prog_Loop *loop, PlatformEventList events)
{
    Prog_State *state = &loop->state;
    UI_Context *ui = &loop->gotoUi;
    // Drawn with the graphics driver alone, once the main window has been.
    if (state->gotoApart && !loop->gotoShown && loop->shownFrames < 2) return;
    b32 opens = state->gotoApart && !loop->gotoShown;
    if (opens && !Prog__OpenGoTo(loop, true)) {
        // Without a window of its own it opens in the main one after all.
        state->gotoApart = false;
        state->gotoInside = state->paletteOpen = true;
        loop->windowNeeds = true;
        PlatformWindowRaise();
        return;
    }
    loop->gotoShown |= opens;
    // What it was sent before is the last time's, as the news that it lost the keyboard as it closed.
    if (opens) events = (PlatformEventList){0};
    ui->defaultFont = state->ui.defaultFont;
    ui->defaultColors = state->ui.defaultColors;
    ui->doubleClickMicroseconds = state->ui.doubleClickMicroseconds;
    ui->doubleClickDistance = state->ui.doubleClickDistance;
    ui->animate = !state->animationsOff;
    b32 handled = false;
    ProfileScope("BuildGoTo") {
        UI_BeginFrame(ui, &state->frameArena, (R_Rect){ 0, 0, (f32)loop->gotoWidth, (f32)loop->gotoHeight }, events, PlatformNowMicroseconds());
        Prog_HandleGoToInput(state, events);
        // The commands act on the main window, whose lists they look up.
        UI = &state->ui;
        handled = Prog_ProcessCommands(state);
        UI = ui;
        if (state->gotoApart) Prog_BuildGoTo(state, &loop->font, &loop->icons, loop->fontScale);
        UI_EndFrame();
        UI = &state->ui;
        handled |= Prog_ProcessCommands(state);
        UI = ui;
    }
    if (ui->wakeAt) Prog_WakeAt(state, ui->wakeAt);
    loop->gotoNeeds = state->gotoApart && (handled || events.count || ui->animating);
    loop->windowNeeds |= handled;
    if (state->gotoApart) {
        ProfileScope("PresentGoTo") Prog__PresentGoTo(loop, false);
        if (opens) {
            PlatformPanelReveal();
            if (loop->gotoAskedAt) ProfileRecordSince("HotkeyToGoTo", loop->gotoAskedAt);
        }
    } else if (loop->gotoShown) {
        PlatformPanelHide();
        loop->gotoShown = false;
    }
    UI = &state->ui;
}

function void Prog__WindowFrame(Prog_Loop *loop, PlatformEventList events, b32 completed)
{
    Prog_State *state = &loop->state;
    b32 handled = false;
    {
        PlatformWindowInfo window = PlatformWindowGetInfo();
        // The settings' scale multiplies the display's.
        f32 scale = window.scale * (state->uiScale > 0 ? state->uiScale : 1);
        b32 fontChanged = !StrIsEqual(StrMake(loop->fontName.text, loop->fontName.length), StrMake(state->font.text, state->font.length));
        if (scale != loop->fontScale || fontChanged) {
            ProfileScope("LoadFonts") Prog__LoadFonts(loop, scale);
            state->ui.doubleClickDistance = PlatformDoubleClickSettings().distance;
        }
        if (state->previewShown) {
            f32 points = (f32)(state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize);
            f32 pixels = points * (96.0f / 72.0f) * scale;
            const Prog_FontName *name = &state->inspectorFont;
            b32 monoChanged = !StrIsEqual(StrMake(loop->monoName.text, loop->monoName.length), StrMake(name->text, name->length));
            if (pixels != loop->monoPixels || monoChanged) {
                loop->monoPixels = pixels;
                loop->monoName = *name;
                // Without one of the settings' own, the terminal's.
                Scratch scratch = GetScratch();
                String terminal = name->length ? (String){0} : P_TerminalFont(scratch.arena);
                String family = name->length ? StrMake(name->text, name->length) : terminal.length ? terminal : Prog_DefaultInspectorFont;
                Arena arena = {0};
                R_Font mono = {0};
                if (R_FontCreate(&arena, Prog_FontSource(family), pixels, &mono)) {
                    R_FontRelease(&loop->mono);
                    ArenaRelease(&loop->monoArena);
                    loop->monoArena = arena;
                    loop->mono = mono;
                } else {
                    ArenaRelease(&arena);
                }
                ReleaseScratch(scratch);
            }
            state->monoFont = loop->mono.cache ? &loop->mono : NULL;
        }
        // The Setup page's 20, 14 and 11 point text and its 30 point name, in the interface's font, gone again with the page.
        if (state->setupOpen != (loop->setupScale == scale)) {
            for (u32 i = 0; i < CArrayCount(loop->setupFonts); ++i) R_FontRelease(&loop->setupFonts[i]);
            ArenaRelease(&loop->setupArena);
            MemZero(loop->setupFonts, sizeof(loop->setupFonts));
            loop->setupScale = 0;
            if (state->setupOpen) {
                local_persist const f32 points[4] = { 20, 14, 11, 30 };
                String family = state->font.length ? StrMake(state->font.text, state->font.length) : Prog_DefaultFont;
                b32 made = true;
                for (u32 i = 0; i < CArrayCount(points); ++i) made = made && R_FontCreate(&loop->setupArena, Prog_FontSource(family), points[i] * (96.0f / 72.0f) * scale, &loop->setupFonts[i]);
                if (made) loop->setupScale = scale;
            }
        }
        for (u32 i = 0; i < CArrayCount(state->setupFonts); ++i) state->setupFonts[i] = loop->setupScale > 0 ? &loop->setupFonts[i] : NULL;
        // Nothing eases while the window waits to show, so that its first frame has everything in place, as the layout settled unseen.
        state->ui.animate = !state->animationsOff && loop->shown;
        ProfileScope("BuildUI") {
            UI_BeginFrame(&state->ui, &state->frameArena, (R_Rect){ 0, 0, (f32)window.width, (f32)window.height }, events, PlatformNowMicroseconds());
            Prog_HandleInput(state, events);
            // Hotkey commands apply before the UI is built, so this frame already shows them.
            handled = Prog_ProcessCommands(state);
            // Go To shows before this window draws anew, which waits for the display's refresh.
            if (state->gotoApart != loop->gotoShown) Prog__GoToFrame(loop, (PlatformEventList){0});
            Prog_BuildUI(state, &loop->font, &loop->icons, scale);
            PlatformSetCursor(state->cursor);
        }
        ProfileScope("Layout") UI_EndFrame();
        if (state->ui.wakeAt) Prog_WakeAt(state, state->ui.wakeAt);
        ProfileScope("ProcessCommands") loop->windowNeeds = Prog_ProcessCommands(state) || handled || completed || events.count != 0 || state->ui.animating;
        if (!state->opening) Prog_PrepareMenu(state);
        // The first frame waits for the folder, the sidebar and their icons, for a moment at most, so that the window opens whole rather
        // than filling in; until then it shows the theme's color.
        loop->shown = loop->shown || Prog_ReadyToShow(state) || PlatformNowMicroseconds() - loop->launchTime > Prog_OpeningMicroseconds;
        // Until then it waits for the jobs it waits on, which wake it, or for that moment, rather than going round frame after frame.
        if (!loop->shown) Prog_WakeAt(state, loop->launchTime + Prog_OpeningMicroseconds + 1);
        // Until the graphics driver has opened, its frames are drawn without it, so that the window is not empty for as long.
        b32 opening = loop->shown && R_Opening();
        if (loop->shown && !opening && !R_Start()) {
            fprintf(stderr, "Failed to initialize the renderer\n");
            loop->running = false;
            loop->failed = true;
            loop->shown = false;
        }
        if (loop->shown) ProfileScope("Render") {
            if (!opening && loop->vsyncOff != state->noVSync) {
                loop->vsyncOff = state->noVSync;
                PlatformSetVSync(!loop->vsyncOff);
            }
            if (loop->transparent != state->transparent || loop->backdrop != state->glassBackdrop) {
                loop->transparent = state->transparent;
                loop->backdrop = state->glassBackdrop;
                PlatformWindowSetTransparent(loop->transparent, (PlatformBackdrop)loop->backdrop);
            }
            // The frame after the first one shown draws the popups' layer, blur and shadow once unseen, so that the driver's first-use work
            // for them is done before a popup first opens rather than stalling it.
            if (!opening && loop->shownFrames < 2 && loop->shownFrames++ == 1) ProfileScope("WarmUp") {
                R_Rect box = { 0, 0, (f32)Min(window.width, 256), (f32)Min(window.height, 256) };
                R_BeginFrame(window.width, window.height, Prog_CurrentTheme()->window);
                R_DrawSoftRect(box, Prog_CurrentTheme()->window, 8, 8);
                R_BlurBehind(box, 8, 24, 1);
                R_PushLayer(box);
                R_DrawRect(box, Prog_CurrentTheme()->window, 8);
                R_PopLayer(0.5f);
                R_EndFrame();
            }
            // A tab dragged out of the window is drawn on its own first and shown at the pointer as a window over the others.
            UI_Block *ghost = state->tabGhost;
            i32 ghostWidth = ghost ? (i32)(ghost->rect.x1 - ghost->rect.x0) : 0, ghostHeight = ghost ? (i32)(ghost->rect.y1 - ghost->rect.y0) : 0;
            if (ghostWidth > 0 && ghostHeight > 0 && ghostWidth <= window.width && ghostHeight <= window.height) {
                R_BeginFrame(window.width, window.height, (R_Color){0});
                UI_DrawDetached(ghost);
                R_EndFrame();
                Scratch scratch = GetScratch();
                u32 *pixels = ArenaPushArrayNoZero(scratch.arena, (u64)ghostWidth * (u64)ghostHeight, u32);
                R_ReadRect((i32)ghost->rect.x0, (i32)ghost->rect.y0, ghostWidth, ghostHeight, pixels);
                PlatformDragGhost(pixels, ghostWidth, ghostHeight, (i32)state->tabGhostHot.x, (i32)state->tabGhostHot.y);
                ReleaseScratch(scratch);
            } else {
                PlatformDragGhost(NULL, 0, 0, 0, 0);
            }
            // While it opens or comes back from the taskbar, a see-through window's color is opaque until there is a blur to show through it, where
            // the settings have it so.
            u64 backdropAt = PlatformBackdropAt(), now = PlatformNowMicroseconds();
            if (state->windowOpening == Prog_WindowOpening_Standard) backdropAt = 0;
            f32 glass = Prog_OpeningGlass(backdropAt, now, !state->animationsOff);
            R_Color clear = Prog_CurrentTheme()->window;
            clear.a += (1 - clear.a) * (1 - glass);
            if (now < backdropAt) Prog_WakeAt(state, backdropAt);
            else if (glass < 1) loop->windowNeeds = true;
            R_BeginFrame(window.width, window.height, clear);
            UI_Draw();
            R_EndFrame();
            if (loop->shownFrames == 1) loop->windowNeeds = true;
            if (loop->captureDirectory.length) Prog__CaptureFrame(loop, "frame", (u32)Max(window.width, 0), (u32)Max(window.height, 0));
        }
        // Includes the wait for vsync.
        if (loop->shown) ProfileScope("Present") R_Present();
        // The driver opens once there is something to look at; the work that waited for the window starts once it has.
        if (opening) R_Open();
        else if (loop->shown) Prog_Opened(state);
    }
}

function void Prog__Frame(void *user, PlatformEventList events)
{
    Prog_Loop *loop = user;
    Prog_State *state = &loop->state;
    if (!loop->running) {
        return;
    }
    // Go To's own window has its events to itself.
    PlatformEventList windowEvents = {0}, gotoEvents = {0};
    PlatformEvent *hotkey = NULL;
    for (PlatformEvent *event = events.first, *next = NULL; event; event = next) {
#if defined(LOG_EVENTS)
        LogEvent(event);
#endif
        next = event->next;
        if (event->kind == PlatformEventKind_CloseRequested && Prog_MayClose(&loop->state)) loop->running = false;
        if (event->kind == PlatformEventKind_GlobalHotkey) {
            hotkey = event;
            continue;
        }
        PlatformEventList *list = event->panel ? &gotoEvents : &windowEvents;
        QueuePush(list->first, list->last, event);
        ++list->count;
    }
    if (!loop->running || loop->inFrame) {
        return;
    }
    loop->inFrame = true;
    ProfileScope("Frame") {
        ArenaClear(&state->frameArena);
        state->wakeAt = 0;
        b32 completed = false;
        ProfileScope("TakeCompletions") completed = Prog_TakeCompletions(state);
        u64 now = PlatformNowMicroseconds(), wake = state->wakeAt;
        loop->gotoAskedAt = hotkey ? hotkey->timeMicroseconds : events.first ? events.first->timeMicroseconds : now;
        if (hotkey) {
            Prog_QueueCommand(state, Prog_CommandKind_GoToAnywhere, !hotkey->focused, 0, 0);
            Prog_ProcessCommands(state);
            loop->windowNeeds = true;
        }
        b32 gotoDue = state->gotoApart != loop->gotoShown ||
                      (loop->gotoShown && (gotoEvents.count || completed || loop->gotoNeeds || (loop->gotoWake && now >= loop->gotoWake)));
        if (gotoDue) {
            state->wakeAt = 0;
            Prog__GoToFrame(loop, gotoEvents);
            loop->gotoWake = state->wakeAt;
        }
        // While Go To is worked in its own window, the main one is drawn only for what concerns it, or a tenth of a second later for what else
        // it may have been woken for.
        if (!loop->gotoShown || !gotoDue || windowEvents.count || completed || loop->windowNeeds || (loop->windowWake && now >= loop->windowWake)) {
            state->wakeAt = wake;
            Prog__WindowFrame(loop, windowEvents, completed);
            loop->windowWake = state->wakeAt;
        } else {
            loop->windowWake = loop->windowWake ? Min(loop->windowWake, now + 100000) : now + 100000;
        }
        // Made ahead, hidden, once there is nothing else to do, so that it only has to be shown.
        if (!loop->gotoMade && !loop->windowNeeds && loop->shownFrames >= 2 && !state->gotoInside && PlatformHasPanel()) {
            u64 at = loop->launchTime + Prog_GoToAheadMicroseconds;
            if (now < at) loop->windowWake = loop->windowWake ? Min(loop->windowWake, at) : at;
            else ProfileScope("MakeGoTo") if (Prog__OpenGoTo(loop, false)) Prog__PresentGoTo(loop, true);
        }
        loop->needsFrame = loop->windowNeeds || loop->gotoNeeds || state->gotoApart != loop->gotoShown;
        state->wakeAt = loop->windowWake && loop->gotoShown && loop->gotoWake ? Min(loop->windowWake, loop->gotoWake) : loop->windowWake ? loop->windowWake : loop->gotoShown ? loop->gotoWake : 0;
    }
    loop->inFrame = false;
    if (loop->startTime && loop->shown) {
        ProfileRecordSince("StartupToFirstFrame", loop->startTime);
        loop->startTime = 0;
    }
}

#if defined(PROFILE)
function void Prog__WriteProfile(void)
{
    const char *path = "Lantern.trace.json";
    FILE *file = fopen(path, "wb");
    if (file != NULL) {
        u64 written = P_ProfileWriteTrace(file);
        u64 recorded = (u64)atomic_load(&P_Profile.count);
        fclose(file);
        fprintf(stderr, "Wrote %" PRIu64 " profile events to %s (%" PRIu64 " dropped)\n", written, path, recorded - written);
    }
    P_ProfileRelease();
}
#endif

// What -h and --help print.
#define Prog_HelpText \
    "Lantern " LANTERN_VERSION ", a file manager.\n\n" \
    "Usage: lantern [options] [folder or file ...]\n\n" \
    "Folders open in tabs of the open window, or of a new one; a file opens its folder with it selected.\n\n" \
    "Options:\n" \
    "  -h, --help          Print this help and quit.\n" \
    "  --new-window        Open a window of its own rather than tabs in the open one.\n" \
    "  --replace           Show the first folder in the shown tab rather than a new one.\n" \
    "  --split[=bottom]    Show the folders in a new split, on the right or below.\n" \
    "  --inspect           Show a file given in the inspector.\n" \
    "  --go-to             Open Go To, in the middle of the screen on Windows, for a key of the desktop's own.\n" \
    "  --this-pc           Open This PC.\n" \
    "  --mcp               Serve MCP over the standard input and output, for AI agents to see what Lantern shows and act in it;\n" \
    "                      the window answers while its settings have mcp = on (Settings, Agent Access).\n" \
    "  --uninstall         Open Lantern Setup to uninstall.\n\n" \
    "Environment:\n" \
    "  LANTERN_CONFIG_DIR    The folder the settings, session and lists are kept in.\n"

int main(void)
{
    // ssh starts this program for the password it wants, which has nothing else to do then.
    i32 answered = 0;
    if (P_AnswerAsk(&answered)) return answered;
    Prog_Loop loop = { .running = true, .needsFrame = true, .startTime = PlatformNowMicroseconds() };
    loop.launchTime = loop.startTime;
#if defined(PROFILE)
    // 32 MB of events, about an hour of frames.
    if (!P_ProfileInit(UINT64_C(1) << 20)) {
        fprintf(stderr, "Failed to start the profiler\n");
    }
#endif
    b32 ok = false;
    // -h or --help says how Lantern is started, and starts nothing.
    if (P_StartupFlag(S("-h")) || P_StartupFlag(S("--help"))) {
        P_StdoutWrite(S(Prog_HelpText));
        return 0;
    }
    // Set as default's holder of Win+E, which newer Windows' Explorer keeps for itself otherwise, opens no window.
    if (P_StartupFlag(S("--hotkey"))) return P_WinEKeyServe(PlatformWarmStart);
    // The window opens at the size the last run left it at, rather than growing to it once the settings are read, and as they make it look.
    Scratch startup = GetScratch();
    P_CompleteSearchPath();
    String configDirectory = P_ConfigDirectory(startup.arena);
    // An agent's MCP server, which serves over the standard input and output and asks the window, opening none of its own.
    if (P_StartupFlag(S("--mcp"))) {
        i32 served = Prog_McpServe(configDirectory);
        ReleaseScratch(startup);
        return served;
    }
    // Folders given on the command line, as the desktop entry and "Open with" pass them, open in tabs instead of the working directory.
    ArrayStr startPaths = P_StartupPaths(startup.arena);
    // With one window for the settings, a later run hands its folders to the one already open and quits; New Window's runs get their own.
    b32 separateWindow = P_StartupFlag(S("--new-window"));
    // The system's list of installed apps uninstalls through the Lantern Setup page, in a window of its own.
    b32 uninstall = P_StartupFlag(S("--uninstall"));
    separateWindow |= uninstall;
    // This PC, which is no folder, comes as a flag from a window that opens another for it.
    if (P_StartupFlag(S("--this-pc"))) ArrayPush(startup.arena, startPaths, Prog_ThisPC);
    // A run an update started takes the window over once the one it replaces has quit and saved its session, and removes the copy it was.
    String after = P_StartupOption(startup.arena, S("--after="));
    u64 replaced = 0;
    if (after.length && Prog__TakeNumber(&after, &replaced)) {
        P_WaitForExit((u32)replaced, 15000);
        P_RemoveReplaced(P_ExecutablePath(startup.arena));
    }
    // Flags that say how the folders open go with them to the window that opens them, as lines before them: --replace, --split[=bottom] and
    // --inspect, which Prog_OpenPaths reads. A first run opens as it would without folders, and then them so.
    ArrayStr handed = {0};
    String split = P_StartupOption(startup.arena, S("--split="));
    if (P_StartupFlag(S("--replace"))) ArrayPush(startup.arena, handed, S("--replace"));
    if (P_StartupFlag(S("--split")) || split.length) ArrayPush(startup.arena, handed, StrIsEqual(split, S("bottom")) ? S("--split=bottom") : S("--split"));
    if (P_StartupFlag(S("--inspect"))) ArrayPush(startup.arena, handed, S("--inspect"));
    b32 goTo = P_StartupFlag(S("--go-to"));
    if (goTo) ArrayPush(startup.arena, handed, S("--go-to"));
    b32 flagged = handed.header.count != 0;
    for (u64 i = 0; flagged && i < startPaths.header.count; ++i) ArrayPush(startup.arena, handed, startPaths.v[i]);
    b32 single = !separateWindow && !Prog_SeparateInstances(configDirectory);
    if (single && !PlatformInstanceClaim(configDirectory, flagged ? handed : startPaths, goTo && !startPaths.header.count)) {
        ReleaseScratch(startup);
        return 0;
    }
    // The main window keeps one session: folders it starts with open as new tabs among the last run's, rather than in place of them.
    b32 merged = single && !flagged && startPaths.header.count;
    for (u64 i = 0; merged && i < startPaths.header.count; ++i) ArrayPush(startup.arena, handed, startPaths.v[i]);
    if (flagged || merged) startPaths = (ArrayStr){0};
    // The first start's window is 16:10, as the README's screenshot shows it.
    PlatformWindowDesc window = { .title = S("Lantern"), .width = 1440, .height = 900 };
    Prog_StartupWindow(configDirectory, &window);
    Prog_SessionWindow(configDirectory, &window);
    // Its first frame finds it as it opened, with nothing to set again.
    loop.transparent = window.transparent;
    loop.backdrop = window.backdrop;
    ProfileScope("OpenWindow") ok = PlatformWindowOpen(window);
    if (!ok) {
        fprintf(stderr, "Failed to open the window\n");
        return 1;
    }
    // A file given, as Explorer's Show in Lantern passes one, opens its folder with it selected.
    String first = startPaths.header.count ? startPaths.v[0] : S(""), picked = {0};
    if (first.length && P_PathExists(first) && !P_IsDirectory(first)) picked = Prog__FolderName(first), first = Prog_ParentPath(first);
    ProfileScope("InitProgram") ok = Prog_Init(&loop.state, first, Prog__Wake, NULL);
    if (ok) Prog_LoadSettings(&loop.state, configDirectory, P_CacheDirectory(startup.arena));
    // A crash from here on leaves a report in the cache folder, and one the last run left is offered to be reported.
    if (ok && loop.state.cacheDirectory.length) {
        P_CatchCrashes(Prog_CrashFolder(startup.arena, &loop.state), S(LANTERN_VERSION));
        Prog_CheckCrashes(&loop.state);
#if defined(DEBUG)
        // LANTERN_TEST_CRASH=1 has a debug build crash as it starts, to try the crash report.
        if (getenv("LANTERN_TEST_CRASH")) {
            volatile i32 *nowhere = NULL;
            *nowhere = 1;
        }
#endif
    }
    loop.state.separateWindow = separateWindow;
    loop.state.leavesSession = uninstall;
    if (ok && picked.length) Prog_SelectNext(&loop.state, picked);
    // After the settings, so that these tabs start with their choices.
    for (u64 i = 1; ok && i < startPaths.header.count; ++i) {
        String path = startPaths.v[i];
        if (P_PathExists(path) && !P_IsDirectory(path)) Prog_ShowInFolder(&loop.state, path, true);
        else Prog_OpenTab(&loop.state, path, (u32)i, false);
    }
    if (ok && uninstall) Prog__OpenSetup(&loop.state);
    // Without folders to open, the last run's panels and tabs come back, or the place the settings start from.
    // A start set to a place rather than the last session, or with none saved yet, shows the folders alone, the first in the shown tab.
    b32 session = loop.state.startup == Prog_Startup_LastSession && P_PathExists(Prog_JoinPath(startup.arena, configDirectory, S("Session.conf")));
    if (merged && !session && !loop.state.startupLayoutLength) ArrayInsert(startup.arena, handed, 0, S("--replace"));
    else if (ok && !startPaths.header.count) Prog_StartUp(&loop.state);
    if (ok && (flagged || merged)) {
        StrBuilder text = {0};
        for (u64 i = 0; i < handed.header.count; ++i) StrBuildStr(startup.arena, &text, StrFormat(startup.arena, i ? "\n%S" : "%S", handed.v[i]));
        Prog_OpenPaths(&loop.state, text.buffer);
    }
    // The torrent downloads the last run left unfinished go on, in the main window only.
    if (ok && !separateWindow) Prog_ResumeTorrents(&loop.state);
    // A tab moved out of another window brings its zoom and focused item.
    String traits = ok ? P_StartupOption(startup.arena, S("--tab=")) : (String){0};
    if (traits.length) Prog_ApplyTabTraits(&loop.state, traits);
    const char *capture = getenv("LANTERN_CAPTURE_DIR");
    if (capture && capture[0]) {
        loop.captureDirectory = StrFromCStr(capture);
        loop.captureSequence = getenv("LANTERN_CAPTURE_SEQUENCE") != NULL;
    }
    ReleaseScratch(startup);
    if (!ok) {
        fprintf(stderr, "Failed to start workers\n");
        PlatformWindowHide();
        return 1;
    }
    // The renderer is ready once the graphics driver has opened, alongside the first frames, which are drawn without it.
    Arena permanent = {0};
    ProfileScope("LoadFonts") ok = Prog__LoadFonts(&loop, PlatformWindowGetInfo().scale);
    if (!ok) {
        fprintf(stderr, "Failed to load fonts\n");
        PlatformWindowHide();
        Prog_Release(&loop.state);
        P_ReleaseWindowWake();
        ArenaRelease(&permanent);
        return 1;
    }

    loop.state.ui.defaultFont = &loop.font;
    Prog_SetTransparent(&loop.state, loop.state.transparent);
    PlatformDoubleClick doubleClick = PlatformDoubleClickSettings();
    loop.state.ui.doubleClickMicroseconds = doubleClick.intervalMicroseconds;
    loop.state.ui.doubleClickDistance = doubleClick.distance;
    loop.state.warmMenus = true;
    loop.state.warmPdf = true;
    loop.state.opening = true;
    // The sidebar's places are listed with the folder rather than once it has been built, so that their icons are asked for with the rest.
    loop.state.placesWanted = !loop.state.sidebarHidden;
    PlatformSetModalFrameCallback(Prog__Frame, &loop);
    while (loop.running) {
        PlatformEventList events = {0};
        ProfileScope("PollEvents") events = PlatformPollEvents(!loop.needsFrame, loop.state.wakeAt);
        Prog__Frame(&loop, events);
        if (loop.state.moveRequested) {
            loop.state.moveRequested = false;
            PlatformWindowStartMove();
            loop.needsFrame = true;
        }
        if (loop.state.dragRequested) {
            Prog_DragSelection(&loop.state);
            loop.needsFrame = true;
        }
    }

    PlatformSetModalFrameCallback(NULL, NULL);
    PlatformInstanceRelease();
    // Closed, the window goes at once; the session is saved and the background work stops behind it, which a slow disk can draw out.
    PlatformWindowHide();
    Prog_Release(&loop.state);
    UI_Release(&loop.gotoUi);
    P_ReleaseWindowWake();
    ArenaRelease(&permanent);
#if defined(PROFILE)
    Prog__WriteProfile();
#endif
    return loop.failed ? 1 : 0;
}

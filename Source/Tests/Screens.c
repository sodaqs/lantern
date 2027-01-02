// The main screens of Lantern, drawn without a window in the tests' world (Tests/World.c) and written down: a line for every box, text and
// picture, in the order they are drawn. Screens.windows.txt keeps what they came to, as hashes, so that code that is only moved around can be
// seen to draw all of it as before; for Linux, whose screens differ in paths and some settings, GitHub's check draws the commit before too.
//
// Screens.log beside the tests' executable has the lines themselves, as they last were right, and Screens.new.log those that are not. With
// LANTERN_SCREENS=accept the tests only draw the screens and take them as they are, writing the hashes anew, and with LANTERN_SCREENS=check they
// only compare them.

typedef struct TestStage {
    Prog_State *state;
    R_Font font, icons, details, section, title, smallIcons, mediumIcons, mono, setup[4];
    b32 shown;
    b32 accept;
    b32 sheet;           // the widget sheet is over the window
    i32 width, height;
    Arena arena;         // what lasts as long as the test
    String kept;         // the file's text
    String before;       // Screens.log as the last good run left it
    StrBuilder summary;  // what goes into the file
    StrBuilder log;
    u32 count, changed;
    u64 drawnAt;         // the clock at the last frame
} TestStage;

#define TestScreenChunk 100  // lines to a hash

function R_Font TestScreenFont(f32 pixels)
{
    return (R_Font){ .ascent = floorf(pixels * 0.95f + 0.5f), .descent = floorf(pixels * 0.25f + 0.5f), .lineHeight = floorf(pixels * 1.21f + 0.5f), .pixelSize = pixels };
}

function b32 TestScreenIdle(Prog_State *state)
{
    b32 result = true;
    u32 running = 0;
    for (u32 i = 0; i < Prog_Queue_Count; ++i) {
        P_JobQueue *queue = &state->queues[i];
        P_MutexLock(&queue->mutex);
        result = result && !queue->pendingFirst && !queue->completedFirst;
        for (P_Job *job = queue->allFirst; job; job = job->allNext) running += job->state == P_JobState_Running;
        P_MutexUnlock(&queue->mutex);
    }
    return result && running == (atomic_load(&TestWorldStalls) ? atomic_load(&TestWorldHeld) : 0);
}

// A frame as the window runs one.
function void TestScreenFrame(TestStage *t, PlatformEvent *events, u32 count)
{
    Prog_State *state = t->state;
    PlatformEventList list = count ? TestUIEvents(events, count) : (PlatformEventList){0};
    // A command queued between frames is in the frame's arena.
    if (!state->commandFirst) ArenaClear(&state->frameArena);
    state->wakeAt = 0;
    Prog_Tick(state);
    state->monoFont = state->preview.shown ? &t->mono : NULL;
    for (u32 i = 0; i < CArrayCount(state->setup.fonts); ++i) state->setup.fonts[i] = state->setup.open ? &t->setup[i] : NULL;
    state->ui.animate = !state->options.animationsOff && t->shown;
    u64 now = atomic_load(&TestWorldClock);
    UI_BeginFrame(&state->ui, &state->frameArena, (R_Rect){ 0, 0, (f32)t->width, (f32)t->height }, list, now);
    // What moves does so by the clock alone: how many frames the jobs take differs from run to run.
    state->ui.dt = MinF32((f32)(now - t->drawnAt) / 1e6f, 0.05f);
    t->drawnAt = now;
    Prog_HandleInput(state, list);
    Prog_ProcessCommands(state);
    Prog_BuildUI(state, &t->font, &t->icons, 1);
    if (t->sheet) {
        Prog_Metrics metrics = Prog_FrameMetrics(state, &t->font, &t->icons, 1);
        Prog_WidgetSheet(&state->frameArena, &metrics);
    }
    UI_EndFrame();
    Prog_ProcessCommands(state);
    if (!state->opening) Prog_PrepareMenu(state);
    t->shown = t->shown || Prog_ReadyToShow(state);
    if (t->shown) Prog_Opened(state);
}

// Frames at the same moment until every job is done and what came of them is shown.
function void TestScreenSettle(TestStage *t)
{
    u64 start = TestRealNow();
    for (u32 still = 0; still < 3;) {
        TestScreenFrame(t, NULL, 0);
        still = TestScreenIdle(t->state) ? still + 1 : 0;
        if (TestRealNow() - start > Millions(20)) {
            fprintf(stderr, "check failed: a job does not end on the screen after the %u first\n", t->count);
            ++CheckFailures;
            return;
        }
    }
}

// Lets `milliseconds` go by in steps of a slow frame.
function void TestScreenWait(TestStage *t, u32 milliseconds)
{
    for (u32 step; milliseconds; milliseconds -= step) {
        step = Min(milliseconds, 50u);
        atomic_fetch_add(&TestWorldClock, (u64)step * 1000);
        TestScreenSettle(t);
    }
}

// A start of Lantern in `folder`, a path of the tests' world, with the lines of `settings`.
function void TestScreenStart(TestStage *t, String folder, String settings)
{
    atomic_store(&TestWorldClock, Millions(1000));
    t->drawnAt = Millions(1000);
    TestWorldSettings = settings;
    t->state = calloc(1, sizeof(Prog_State));
    Check(t->state && Prog_Init(t->state, folder, NULL, NULL));
    Prog_State *state = t->state;
    Prog_LoadSettings(state, S(TestWorldHome "/.lantern"), S(TestWorldHome "/.lantern/cache"));
    state->smallFont = &t->details;
    state->sectionFont = &t->section;
    state->titleFont = &t->title;
    state->smallIcons = &t->smallIcons;
    state->mediumIcons = &t->mediumIcons;
    state->ui.defaultFont = &t->font;
    Prog_SetTransparent(state, state->options.transparent);
    state->ui.doubleClickMicroseconds = 500000;
    state->ui.doubleClickDistance = 4;
    state->opening = true;
    state->sidebar.placesWanted = !state->sidebar.hidden;
    t->shown = false;
    TestScreenSettle(t);
}

// The same, and what eases in has come.
function void TestScreenOpen(TestStage *t, String folder, String settings)
{
    TestScreenStart(t, folder, settings);
    TestScreenWait(t, 400);
}

function void TestScreenClose(TestStage *t)
{
    Prog_Release(t->state);
    free(t->state);
    t->state = NULL;
}

// A command as a menu, a button or a key queues it, and the half second what it opens may take to move into place.
function void TestScreenRun(TestStage *t, Prog_CommandKind kind, u64 row, u32 milliseconds)
{
    Prog_Command *command = Prog_QueueCommand(t->state, kind, row, 1, 0);
    command->at = (UI_Vec2){ 420, 260 };
    TestScreenSettle(t);
    TestScreenWait(t, milliseconds);
}
#define TestScreenDo(t, name, row) TestScreenRun((t), Prog_CommandKind_##name, (row), 500)

function void TestScreenKey(TestStage *t, Key key, KeyMods mods)
{
    PlatformEvent events[] = { { .kind = PlatformEventKind_KeyDown, .key = key, .mods = mods }, { .kind = PlatformEventKind_KeyUp, .key = key, .mods = mods } };
    TestScreenFrame(t, events, CArrayCount(events));
    TestScreenWait(t, 300);
}

function void TestScreenType(TestStage *t, String text)
{
    for (u64 at = 0; at < text.length;) {
        PlatformEvent event = { .kind = PlatformEventKind_Text, .codepoint = StrDecodeUtf8(text, &at) };
        TestScreenFrame(t, &event, 1);
    }
    TestScreenWait(t, 300);
}

function void TestScreenPoint(TestStage *t, f32 x, f32 y, u32 milliseconds)
{
    PlatformEvent event = { .kind = PlatformEventKind_MouseMove, .x = x, .y = y };
    TestScreenFrame(t, &event, 1);
    TestScreenWait(t, milliseconds);
}

function void TestScreenPress(TestStage *t, f32 x, f32 y, MouseButton button)
{
    TestScreenPoint(t, x, y, 50);
    PlatformEvent events[] = { { .kind = PlatformEventKind_MouseDown, .button = button, .x = x, .y = y }, { .kind = PlatformEventKind_MouseUp, .button = button, .x = x, .y = y } };
    for (u32 i = 0; i < CArrayCount(events); ++i) TestScreenFrame(t, &events[i], 1);
    TestScreenWait(t, 300);
}

// Holds the left button down at one place and moves to another with it, and lets go there or, with `drop` off, goes on holding it.
function void TestScreenDrag(TestStage *t, f32 x0, f32 y0, f32 x1, f32 y1, b32 drop)
{
    TestScreenPoint(t, x0, y0, 50);
    PlatformEvent down = { .kind = PlatformEventKind_MouseDown, .button = MouseButton_Left, .x = x0, .y = y0 };
    TestScreenFrame(t, &down, 1);
    for (u32 i = 1; i <= 4; ++i) TestScreenPoint(t, x0 + (x1 - x0) * (f32)i / 4, y0 + (y1 - y0) * (f32)i / 4, 50);
    PlatformEvent up = { .kind = PlatformEventKind_MouseUp, .button = MouseButton_Left, .x = x1, .y = y1 };
    if (drop) TestScreenFrame(t, &up, 1);
    TestScreenWait(t, 300);
}

// Where the middle of the block named `name` is, in the shown panel or outside the panels.
function UI_Vec2 TestScreenMiddle(TestStage *t, String name)
{
    UI_Context *before = UI;
    UI = &t->state->ui;
    UI_Block *block = UI_Find(UI_KeyFromStr(Prog_PanelKeySeed(Prog_PanelId(t->state)), name));
    if (!block) block = UI_Find(UI_KeyFromStr(0, name));
    UI = before;
    Check(block != NULL);
    return block ? (UI_Vec2){ floorf((block->rect.x0 + block->rect.x1) * 0.5f), floorf((block->rect.y0 + block->rect.y1) * 0.5f) } : (UI_Vec2){0};
}

// Rests the pointer there until the tip has come.
function void TestScreenRest(TestStage *t, String name)
{
    UI_Vec2 at = TestScreenMiddle(t, name);
    TestScreenPoint(t, at.x, at.y, 2000);
}

// Selects the item named `name` of the shown folder, and lets `milliseconds` go by.
function void TestScreenPickIn(TestStage *t, String name, u32 milliseconds)
{
    for (u64 i = 0; i < t->state->tab.directory.count; ++i) {
        if (!StrIsEqual(t->state->tab.directory.entries[i].file.name, name)) continue;
        u64 view = i;
        for (u64 row = 0; row < t->state->tab.viewCount; ++row) if (t->state->tab.view[row] == i) view = row;
        TestScreenRun(t, Prog_CommandKind_SelectRow, view, milliseconds);
        return;
    }
    fprintf(stderr, "check failed: no \"%.*s\" in the shown folder\n", (int)name.length, name.value);
    ++CheckFailures;
}
function void TestScreenPick(TestStage *t, String name) { TestScreenPickIn(t, name, 500); }

// The line of the hashes' file for the screen `name`, without the name.
function String TestScreenKept(const TestStage *t, String name)
{
    for (u64 at = 0; at < t->kept.length;) {
        u64 end = at + StrIndexChar(StrFrom(t->kept, at), '\n', SSF_CountOnFail).value;
        String line = StrFromTo(t->kept, at, (i64)end);
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        if (line.length > name.length && line.value[name.length] == ' ' && StrIsEqual(StrFromTo(line, 0, (i64)name.length), name)) return StrFrom(line, name.length + 1);
        at = end + 1;
    }
    return (String){0};
}

function String TestScreenLine(String text, u64 *at)
{
    u64 start = *at, end = start + StrIndexChar(StrFrom(text, start), '\n', SSF_CountOnFail).value;
    *at = Min(end + 1, text.length);
    return StrFromTo(text, start, (i64)end);
}

// Says what the first line of the screen `name` that differs was, as the last good run's log has it, and is.
function void TestScreenTell(const TestStage *t, String name, String text)
{
    fprintf(stderr, "check failed: the screen \"%.*s\" is drawn differently", (int)name.length, name.value);
    Index found = StrIndexStr(t->before, StrFormat(&TestUILogArena, "== %S\n", name), SSF_None);
    u64 was = found.exists ? found.value : t->before.length, now = 0;
    if (found.exists) TestScreenLine(t->before, &was);
    for (u32 line = 1; was < t->before.length && now < text.length; ++line) {
        String old = TestScreenLine(t->before, &was), new = TestScreenLine(text, &now);
        if (StrIsEqual(old, new)) continue;
        fprintf(stderr, " from line %u: \"%.*s\" was \"%.*s\"", line, (int)Min(new.length, (u64)120), new.value, (int)Min(old.length, (u64)120), old.value);
        break;
    }
    fprintf(stderr, "\n");
}

function i32 TestScreenTextOrder(const void *a, const void *b)
{
    const String *x = a, *y = b;
    i32 order = MemCompare(x->value, y->value, Min(x->length, y->length));
    return order ? order : x->length < y->length ? -1 : x->length > y->length;
}

// `text` with its parts, a blank line between two, in order, for what lists them as the source files happen to have them.
function String TestScreenSorted(Arena *arena, String text)
{
    ArrayStr parts = {0};
    for (u64 at = 0, start = 0; at < text.length; ++at) {
        if (at + 1 < text.length && !(text.value[at] == '\n' && text.value[at + 1] == '\n')) continue;
        if (at > start) ArrayPush(arena, parts, StrFromTo(text, start, (i64)at));
        start = at + 2;
    }
    qsort(parts.v, parts.header.count, sizeof(String), TestScreenTextOrder);
    StrBuilder result = {0};
    for (u64 i = 0; i < parts.header.count; ++i) StrBuildStr(arena, &result, StrFormat(arena, "%S\n\n", parts.v[i]));
    return result.buffer;
}

// Compares `text`, what was drawn of the screen `name` or what else Lantern made, with what it was.
function void TestScreenCompare(TestStage *t, String name, String text)
{
    ++t->count;
    StrBuilder hashes = {0};
    for (u64 at = 0; at < text.length;) {
        u64 start = at;
        for (u32 line = 0; at < text.length && line < TestScreenChunk; ++line) TestScreenLine(text, &at);
        String part = StrFromTo(text, start, (i64)at);
        StrBuildStr(&TestUILogArena, &hashes, StrFormat(&TestUILogArena, start ? " %08x" : "%08x", (u32)MapHashBytes(part.value, part.length)));
    }
    StrBuildStr(&t->arena, &t->log, StrFormat(&TestUILogArena, "== %S\n%S\n", name, text));
    StrBuildStr(&t->arena, &t->summary, StrFormat(&TestUILogArena, "%S %S\n", name, hashes.buffer));
    // The first few are enough to see what it is about.
    if (!t->accept && !StrIsEqual(hashes.buffer, TestScreenKept(t, name)) && ++t->changed <= 8) TestScreenTell(t, name, text);
}

function void TestScreenShot(TestStage *t, String name)
{
    StrBuilder drawn = {0};
    ArenaClear(&TestUILogArena);
    TestUILog = &drawn;
    UI_Draw();
    TestUILog = NULL;
    TestScreenCompare(t, name, drawn.buffer);
}

function void TestScreensFolders(TestStage *t)
{
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenShot(t, S("folder/details"));
    TestScreenPick(t, S("Notes.txt"));
    TestScreenShot(t, S("folder/selected"));
    TestScreenPoint(t, 500, 300, 100);
    TestScreenShot(t, S("folder/hovered"));
    TestScreenDo(t, SelectAll, 0);
    TestScreenShot(t, S("folder/all-selected"));
    TestScreenDo(t, Sort, Prog_Sort_Size);
    TestScreenShot(t, S("folder/by-size"));
    TestScreenDo(t, GroupByType, 0);
    TestScreenShot(t, S("folder/grouped"));
    TestScreenDo(t, GroupCollapseAll, 0);
    TestScreenShot(t, S("folder/groups-folded"));
    TestScreenDo(t, GroupByNone, 0);
    TestScreenDo(t, ViewList, 0);
    TestScreenShot(t, S("folder/list"));
    TestScreenDo(t, ViewColumns, 0);
    TestScreenShot(t, S("folder/columns"));
    TestScreenDo(t, ViewMediumIcons, 0);
    TestScreenShot(t, S("folder/icons"));
    TestScreenDo(t, ViewLargeIcons, 0);
    TestScreenShot(t, S("folder/large-icons"));
    TestScreenDo(t, ViewXLIcons, 0);
    TestScreenShot(t, S("folder/extra-large-icons"));
    TestScreenDo(t, ToggleMillerColumns, 0);
    TestScreenShot(t, S("folder/miller"));
    TestScreenDo(t, ToggleTreeView, 0);
    TestScreenShot(t, S("folder/tree"));
    TestScreenDo(t, OpenAllInTree, 0);
    TestScreenShot(t, S("folder/tree-open"));
    TestScreenClose(t);

    // Files dragged over a folder in the list, and over the list itself.
    TestScreenOpen(t, S(TestWorldHome), S(""));
    TestWorldDragged = true;
    TestScreenPoint(t, 500, 150, 100);
    TestScreenShot(t, S("folder/dragged-onto"));
    TestScreenPoint(t, 700, 700, 300);
    TestScreenShot(t, S("folder/dragged-over"));
    TestWorldDragged = false;
    TestScreenClose(t);

    // Every column there is, and the ones of its own each of the computer's listings has.
    TestScreenOpen(t, S(TestWorldHome "/Projects/site"), S(""));
    for (u32 kind = Prog_ColumnKind_Type; kind < Prog_ColumnKind_Count; ++kind) TestScreenRun(t, Prog_CommandKind_ColumnToggle, kind, 50);
    TestScreenShot(t, S("folder/other-columns"));
    TestScreenDo(t, SizeAllColumnsToFit, 0);
    TestScreenShot(t, S("folder/columns-fitted"));
    TestScreenDrag(t, 1300, 600, 700, 110, false);
    TestScreenShot(t, S("folder/marquee"));
    TestScreenClose(t);

    TestScreenOpen(t, S(TestWorldHome "/Downloads/Many"), S(""));
    TestScreenShot(t, S("long/details"));
    TestScreenDo(t, ScrollSelectLast, 0);
    TestScreenShot(t, S("long/end"));
    TestScreenDo(t, ViewMediumIcons, 0);
    TestScreenShot(t, S("long/icons"));
    TestScreenPoint(t, 1436, 400, 100);
    TestScreenShot(t, S("long/scroll-bar"));
    TestScreenClose(t);

    TestScreenOpen(t, S(TestWorldHome "/Pictures"), S(""));
    TestScreenDo(t, ViewLargeIcons, 0);
    TestScreenShot(t, S("pictures"));
    TestScreenClose(t);

    TestScreenOpen(t, S(TestWorldHome "/Projects/site"), S(""));
    TestScreenShot(t, S("git/folder"));
    TestScreenDo(t, GitBranchesOpen, 0);
    TestScreenShot(t, S("git/branches"));
    TestScreenClose(t);

    TestScreenOpen(t, Prog_ThisPC, S(""));
    TestScreenShot(t, S("this-pc/details"));
    TestScreenDo(t, ViewLargeIcons, 0);
    TestScreenShot(t, S("this-pc/icons"));
    TestScreenClose(t);

    TestScreenOpen(t, S(TestWorldHome "/Nowhere"), S(""));
    TestScreenShot(t, S("folder/missing"));
    TestScreenClose(t);
    TestScreenOpen(t, S(TestWorldHome "/Documents/Taxes"), S(""));
    TestScreenShot(t, S("folder/empty"));
    TestScreenClose(t);
}

function void TestScreensPanels(TestStage *t)
{
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenDo(t, TabNew, 0);
    TestScreenDo(t, TabDuplicate, 0);
    TestScreenShot(t, S("tabs/three"));
    TestScreenDo(t, TabList, 0);
    TestScreenShot(t, S("tabs/search"));
    TestScreenDo(t, PaletteClose, 0);
    TestScreenDrag(t, 300, 18, 620, 30, false);
    TestScreenShot(t, S("tabs/dragged"));
    TestScreenDrag(t, 620, 30, 1200, 500, false);
    TestScreenShot(t, S("tabs/dragged-over-panel"));
    TestScreenDrag(t, 1200, 500, 620, 18, true);
    TestScreenShot(t, S("tabs/dropped"));
    TestScreenDo(t, SplitRight, 0);
    TestScreenShot(t, S("panels/two"));
    TestScreenDo(t, SplitBottom, 0);
    TestScreenShot(t, S("panels/three"));
    TestScreenDo(t, TogglePanelZoom, 0);
    TestScreenShot(t, S("panels/one-zoomed"));
    TestScreenDo(t, TogglePanelZoom, 0);
    TestScreenDo(t, ToggleHideUI, 0);
    TestScreenShot(t, S("panels/alone"));
    TestScreenDo(t, ToggleHideUI, 0);
    TestScreenDo(t, ToggleQuickAccess, 0);
    TestScreenShot(t, S("panels/without-sidebar"));
    TestScreenClose(t);
}

// The Settings tab among the folders' in both styles: shown, left in its strip, under the pointer, dragged, and its menu.
function void TestScreensSettingsTab(TestStage *t)
{
    local_persist const struct { const char *name; String settings; } styles[] = { { "classic", SInit("") }, { "rounded", SInit("tabs.style = rounded\n") } };
    for (u32 i = 0; i < CArrayCount(styles); ++i) {
        TestScreenOpen(t, S(TestWorldHome "/Documents"), styles[i].settings);
        TestScreenDo(t, TabDuplicate, 0);
        TestScreenDo(t, OpenOptions, 0);
        UI_Vec2 tab = TestScreenMiddle(t, S("Tab/Settings"));
        TestScreenDo(t, TabMenu, 0);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-menu", styles[i].name));
        TestScreenDo(t, ContextMenuClose, 0);
        TestScreenDo(t, TabList, 0);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-search", styles[i].name));
        TestScreenDo(t, PaletteClose, 0);
        TestScreenPress(t, 260, 18, MouseButton_Left);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-left", styles[i].name));
        TestScreenPoint(t, tab.x, tab.y, 300);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-hovered", styles[i].name));
        TestScreenDrag(t, tab.x, tab.y, 300, 30, false);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-dragged", styles[i].name));
        TestScreenDrag(t, 300, 30, 250, 30, true);
        TestScreenPress(t, 260, 18, MouseButton_Left);
        TestScreenShot(t, StrFormat(&t->arena, "tabs/%s-settings-first", styles[i].name));
        TestScreenClose(t);
    }
}

// What the sidebar's rows and titles have under the pointer.
function void TestScreensSidebar(TestStage *t)
{
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    UI_Vec2 storage = TestScreenMiddle(t, S("Group/Storage")), settings = TestScreenMiddle(t, S("SidebarSettings"));
    TestScreenPoint(t, storage.x, storage.y, 300);
    TestScreenShot(t, S("sidebar/storage"));
    UI_Vec2 connect = TestScreenMiddle(t, S("GroupConnect"));
    TestScreenPoint(t, connect.x, connect.y, 300);
    TestScreenShot(t, S("sidebar/connect"));
    TestScreenPoint(t, settings.x, settings.y, 300);
    TestScreenShot(t, S("sidebar/settings"));
    TestScreenClose(t);
}

function void TestScreensInspector(TestStage *t)
{
    local_persist const struct { const char *name, *folder, *file; } items[] = {
        { "text", "Documents", "Notes.txt" }, { "document", "Documents", "Contract.pdf" }, { "folder", "Documents", "Travel" }, { "archive", "Documents", "backup.zip" },
        { "spreadsheet", "Documents", "Budget 2026.xlsx" }, { "code", "Projects/site/src", "main.c" }, { "markdown", "Projects/site", "README.md" }, { "web-page", "Projects/site", "index.html" },
        { "picture", "Pictures", "Beach.jpg" }, { "drawing", "Pictures", "Logo.svg" }, { "sound", "Music", "Song.mp3" }, { "video", "Videos", "Mountains.mp4" },
        { "program", "Downloads", "installer.exe" }, { "model", "Downloads", "cube.obj" }, { "torrent", "Downloads", "two films.torrent" },
    };
    for (u32 i = 0; i < CArrayCount(items); ++i) {
        TestScreenOpen(t, StrFormat(&t->arena, "%s/%s", TestWorldHome, items[i].folder), S(""));
        TestScreenPick(t, StrFromCStr(items[i].file));
        TestScreenDo(t, TogglePreview, 0);
        TestScreenShot(t, StrFormat(&t->arena, "inspector/%s", items[i].name));
        TestScreenDo(t, InspectorToggleDetails, 0);
        TestScreenShot(t, StrFormat(&t->arena, "inspector/%s-details", items[i].name));
        TestScreenDo(t, InspectorToggleDetails, 0);
        if (!i) {
            TestScreenDo(t, InspectorToggleHex, 0);
            TestScreenShot(t, S("inspector/hex"));
            TestScreenDo(t, InspectorToggleHex, 0);
            TestScreenDo(t, InspectorToggleWordWrap, 0);
            TestScreenDo(t, InspectorToggleLineNumbers, 0);
            TestScreenDo(t, InspectorToggleWhitespace, 0);
            TestScreenShot(t, S("inspector/text-options"));
            TestScreenDo(t, InspectorStartFind, 0);
            TestScreenType(t, S("br"));
            TestScreenShot(t, S("inspector/find"));
        }
        if (i == 8) {
            TestScreenRest(t, S("InspectorScaleOriginal"));
            TestScreenShot(t, S("inspector/picture-tip"));
        }
        if (i == 2) {
            TestScreenDo(t, InspectorToggleUsage, 0);
            TestScreenShot(t, S("inspector/usage"));
        }
        TestScreenDo(t, InspectorMenu, 0);
        TestScreenShot(t, StrFormat(&t->arena, "inspector/%s-menu", items[i].name));
        TestScreenDo(t, ContextMenuClose, 0);
        TestScreenDo(t, InspectorLayoutMenu, 0);
        TestScreenShot(t, StrFormat(&t->arena, "inspector/%s-layouts", items[i].name));
        TestScreenClose(t);
    }
}

function void TestScreensSettings(TestStage *t)
{
    local_persist const char *const tabs[Prog_SettingsTab_Count] = { "general", "appearance", "files", "mouse", "inspector", "shortcuts" };
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenDo(t, OpenOptions, 0);
    for (u32 i = 0; i < CArrayCount(tabs); ++i) {
        if (i) TestScreenDo(t, SettingsTab, i);
        TestScreenShot(t, StrFormat(&t->arena, "settings/%s", tabs[i]));
        for (u32 page = 1; page < 3 && i != Prog_SettingsTab_Shortcuts; ++page) {
            PlatformEvent wheel = { .kind = PlatformEventKind_MouseWheel, .x = 700, .y = 500, .wheelY = -6 };
            TestScreenPoint(t, 700, 500, 50);
            TestScreenFrame(t, &wheel, 1);
            TestScreenWait(t, 1500);
            TestScreenShot(t, StrFormat(&t->arena, "settings/%s-%u", tabs[i], page + 1));
        }
    }
    TestScreenDo(t, SettingsTab, Prog_SettingsTab_Appearance);
    TestScreenDo(t, SchemesOpen, Prog_Option_LightScheme);
    TestScreenShot(t, S("settings/themes-list"));
    TestScreenDo(t, SettingsTab, Prog_SettingsTab_Shortcuts);
    TestScreenDo(t, SettingsType, 0);
    TestScreenType(t, S("font"));
    TestScreenShot(t, S("settings/search"));
    TestScreenKey(t, Key_Escape, 0);
    TestScreenDo(t, HotkeyDeleteAsk, Prog_CommandKind_CopySelection);
    TestScreenShot(t, S("settings/hotkey-question"));
    TestScreenDo(t, HotkeyCancel, 0);
    Prog_Notify(t->state, Prog_NoticeKind_Warning, S("undo.nothing"), S("Nothing to undo"), (String){0});
    TestScreenDo(t, NoticeMute, t->state->notices.v[0].id);
    TestScreenDo(t, SettingsTab, Prog_SettingsTab_General);
    TestScreenDo(t, MutedNoticesOpen, 0);
    TestScreenShot(t, S("settings/muted"));
    TestScreenClose(t);

    // A theme of the user's own, whose colors can be changed.
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S("theme = Evening\n"));
    TestScreenDo(t, OpenOptions, 0);
    TestScreenDo(t, SettingsTab, Prog_SettingsTab_Appearance);
    TestScreenShot(t, S("settings/own-theme"));
    TestScreenDo(t, ColorPickerOpen, Prog_Option_ColorBackground);
    TestScreenShot(t, S("settings/color"));
    TestScreenDo(t, ColorPickerClose, 0);
    TestScreenDo(t, FontPickerOpen, Prog_Option_Font);
    TestScreenShot(t, S("settings/fonts"));
    TestScreenCompare(t, S("settings/file"), Prog_SettingsTemplate(&t->arena, t->state));
    TestScreenCompare(t, S("settings/language-file"), TestScreenSorted(&t->arena, Prog_LanguageTemplate(&t->arena, S("Mine"))));
    TestScreenClose(t);
}

function void TestScreensMenus(TestStage *t)
{
    local_persist const struct { const char *name; u16 kind; u32 row; } menus[] = {
        { "item", Prog_CommandKind_ContextMenu, 0 }, { "view", Prog_CommandKind_ViewMenu, 0 }, { "path", Prog_CommandKind_PathMenu, 3 }, { "tab", Prog_CommandKind_TabMenu, 0 },
        { "panel", Prog_CommandKind_PanelMenu, 0 }, { "history", Prog_CommandKind_HistoryMenu, 0 }, { "column", Prog_CommandKind_ColumnMenu, 1 }, { "sidebar", Prog_CommandKind_SidebarMenu, 0 },
        { "sidebar-group", Prog_CommandKind_GroupMenu, 0 }, { "sidebar-background", Prog_CommandKind_SidebarBackgroundMenu, 0 }, { "server", Prog_CommandKind_ServerMenu, 0 },
        { "folder-view", Prog_CommandKind_FolderViewMenu, 0 }, { "crumbs", Prog_CommandKind_CrumbsMenu, 0 },
    };
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenPick(t, S("Notes.txt"));
    for (u32 i = 0; i < CArrayCount(menus); ++i) {
        TestScreenRun(t, (Prog_CommandKind)menus[i].kind, menus[i].row, 500);
        TestScreenShot(t, StrFormat(&t->arena, "menu/%s", menus[i].name));
        TestScreenDo(t, ContextMenuClose, 0);
    }
    TestScreenDo(t, ContextMenu, 0);
    TestScreenDo(t, MenuEditOpen, 0);
    TestScreenShot(t, S("menu/editor"));
    TestScreenDo(t, MenuEditClose, 0);
    TestScreenDo(t, TypesPopupOpen, 0);
    TestScreenShot(t, S("popup/types"));
    TestScreenDo(t, TypesPopupClose, 0);
    TestScreenDo(t, FilesPopupOpen, 0);
    TestScreenShot(t, S("popup/files"));
    TestScreenDo(t, FilesPopupClose, 0);
    TestScreenDo(t, CommandPalette, 0);
    TestScreenShot(t, S("palette/commands"));
    TestScreenType(t, S("sort"));
    TestScreenShot(t, S("palette/found"));
    TestScreenDo(t, PaletteClose, 0);
    TestScreenDo(t, QuickCommandsOpen, 0);
    TestScreenShot(t, S("palette/quick"));
    TestScreenDo(t, PaletteClose, 0);
    TestScreenDo(t, GoTo, 0);
    TestScreenShot(t, S("palette/go-to"));
    TestScreenType(t, S("si"));
    TestScreenShot(t, S("palette/go-to-found"));
    TestScreenDo(t, PaletteClose, 0);
    TestScreenDo(t, LayoutsLoad, 0);
    TestScreenShot(t, S("palette/layouts"));
    TestScreenDo(t, PaletteClose, 0);
    // What is under the resting pointer: a folder of the sidebar, a button of the toolbar.
    TestScreenPoint(t, 60, 122, 2000);
    TestScreenShot(t, S("tip/folder"));
    TestScreenPoint(t, 214, 53, 2000);
    TestScreenShot(t, S("tip/button"));
    TestScreenDo(t, Up, 0);
    TestScreenRest(t, S("Back"));
    TestScreenShot(t, S("tip/back"));
    // The zoom's popup hangs over the view's button, which the status bar has.
    TestScreenClose(t);
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S("statusbar = true\n"));
    PlatformEvent wheel = { .kind = PlatformEventKind_MouseWheel, .x = 700, .y = 500, .wheelY = 1, .mods = KeyMod_Control };
    TestScreenPoint(t, 700, 500, 50);
    TestScreenFrame(t, &wheel, 1);
    TestScreenWait(t, 250);
    TestScreenShot(t, S("popup/zoom"));
    TestScreenClose(t);
}

// Go To in a window of its own, which has a UI of its own.
function void TestScreensGoTo(TestStage *t)
{
    TestHasPanel = true;
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    Prog_State *state = t->state;
    TestScreenDo(t, GoTo, 0);
    Check(state->goTo.apart);
    UI_Context *ui = calloc(1, sizeof(UI_Context));
    ui->defaultFont = state->ui.defaultFont;
    ui->defaultColors = state->ui.defaultColors;
    PlatformEvent typed[] = { { .kind = PlatformEventKind_Text, .codepoint = 's' }, { .kind = PlatformEventKind_Text, .codepoint = 'i' } };
    i32 width, height;
    Prog_GoToWindowSize(state, &t->font, &t->icons, 1, 1400, 900, &width, &height);
    for (u32 i = 0; i < 6; ++i) {
        PlatformEventList events = i == 3 ? TestUIEvents(typed, CArrayCount(typed)) : (PlatformEventList){0};
        ArenaClear(&state->frameArena);
        UI_BeginFrame(ui, &state->frameArena, (R_Rect){ 0, 0, (f32)width, (f32)height }, events, atomic_load(&TestWorldClock));
        Prog_HandleGoToInput(state, events);
        Prog_BuildGoTo(state, &t->font, &t->icons, 1);
        UI_EndFrame();
        if (i % 3 == 2) TestScreenShot(t, i == 2 ? S("go-to-window") : S("go-to-window/found"));
        atomic_fetch_add(&TestWorldClock, 100000);
    }
    UI = &state->ui;
    UI_Release(ui);
    free(ui);
    TestHasPanel = false;
    TestScreenClose(t);
}

// Transfers under way, and a server that is not connected.
function void TestScreensWork(TestStage *t)
{
    String paths[] = { S(TestWorldHome "/Videos/Mountains.mp4"), S(TestWorldHome "/Videos/Sea.mkv") };
    atomic_store(&TestWorldStalls, "copy to");
    PlatformClipboardSetFiles(paths, CArrayCount(paths), false);
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenDo(t, Paste, 0);
    TestScreenDo(t, Paste, 0);
    TestScreenWait(t, 1000);
    TestScreenShot(t, S("transfers"));
    TestScreenDo(t, ToggleQuickAccess, 0);
    TestScreenShot(t, S("transfers/without-sidebar"));
    // At the right, a notice stands over the cards in the corner; in the middle, where there are none, it is at the window's foot.
    Prog_Notify(t->state, Prog_NoticeKind_Error, S("test.error"), S("Couldn't rename the folder"), (String){0});
    TestScreenWait(t, 600);
    const UI_Block *stack = UI_Find(UI_KeyFromStr(0, S("Toasts")));
    Check(stack && stack->rect.y1 == (f32)t->height - 16);
    t->state->options.noticePlace = Prog_NoticePlace_Right;
    TestScreenWait(t, 1000);
    f32 top = (f32)t->height;
    for (u32 i = 0; i < Prog_TransferSlots; ++i) {
        const UI_Block *card = UI_Find(UI_KeyFromStr(0, StrFormat(&t->arena, "Transfer/%u", i)));
        if (card) top = MinF32(top, card->rect.y0);
    }
    stack = UI_Find(UI_KeyFromStr(0, S("Toasts")));
    Check(top < (f32)t->height && stack && stack->rect.y1 == top - 8 && stack->rect.x1 == (f32)t->width - 16);
    TestScreenShot(t, S("transfers/notices"));
    TestScreenDo(t, NoticeDismiss, 0);
    atomic_store(&TestWorldStalls, NULL);
    // Until the notice rests: where the copies fail a frame apart, it comes over the second one's card first and goes down from there.
    TestScreenWait(t, 1500);
    TestScreenShot(t, S("transfers/failed"));
    PlatformClipboardSetText(S(""));
    TestScreenClose(t);

    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenDo(t, ServerOpen, 0);
    TestScreenShot(t, S("server/asked"));
    TestScreenKey(t, Key_Escape, 0);
    TestScreenShot(t, S("server/not-connected"));
    TestScreenDo(t, ServerEdit, 0);
    TestScreenShot(t, S("server/edited"));
    TestScreenClose(t);
}

function void TestScreensDialogs(TestStage *t)
{
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S("statusbar = true\n"));
    TestScreenPick(t, S("Notes.txt"));
    TestScreenShot(t, S("status-bar"));
    TestScreenDo(t, SelectionDelete, 0);
    TestScreenShot(t, S("dialog/delete"));
    TestScreenDo(t, DeleteCancel, 0);
    TestScreenDo(t, ConnectToServer, 0);
    TestScreenShot(t, S("dialog/server"));
    TestScreenKey(t, Key_Escape, 0);
    TestScreenDo(t, LayoutsSave, 0);
    TestScreenShot(t, S("dialog/layout"));
    TestScreenKey(t, Key_Escape, 0);
    Prog_AskArchivePassword(t->state, S(TestWorldHome "/Documents/backup.zip"));
    TestScreenType(t, S("abc"));
    TestScreenShot(t, S("dialog/password"));
    TestScreenKey(t, Key_Escape, 0);
    TestScreenDo(t, Rename, 0);
    TestScreenShot(t, S("rename"));
    TestScreenDo(t, RenameCancel, 0);
    TestScreenDo(t, StartFilter, 0);
    TestScreenType(t, S("tr"));
    TestScreenShot(t, S("filter"));
    UI_Vec2 typed = TestScreenMiddle(t, S("FilterField"));
    TestScreenDrag(t, typed.x, typed.y, typed.x - 300, typed.y, true);
    TestScreenShot(t, S("filter/selected"));
    TestScreenPoint(t, 0, 0, 50);
    TestScreenDo(t, RemoveFilter, 0);
    TestScreenDo(t, EditPath, 0);
    TestScreenShot(t, S("path-typed"));
    TestScreenKey(t, Key_Escape, 0);
    Prog_Notify(t->state, Prog_NoticeKind_Error, S("test.error"), S("Couldn't copy the folder"), S("The disk is full, which takes a longer line to say than the card has room for."));
    Prog_Notify(t->state, Prog_NoticeKind_Warning, S("test.warning"), S("The repository changed"), S("Two files differ."));
    Prog_NotifyAction(t->state, Prog_NoticeKind_Info, S("test.info"), S("Lantern 9.9.9 is out"), S("What is new"), Prog_CommandKind_UpdateInstall, S("Update"));
    TestScreenWait(t, 500);
    TestScreenShot(t, S("notices"));
    UI_Vec2 stack = TestScreenMiddle(t, S("Toasts"));
    TestScreenPoint(t, stack.x, stack.y, 60);
    TestScreenShot(t, S("notices/opening"));
    TestScreenWait(t, 600);
    TestScreenShot(t, S("notices/open"));
    TestScreenPoint(t, 0, 0, 600);
    TestScreenRun(t, Prog_CommandKind_NoticeDismiss, 0, 50);
    TestScreenShot(t, S("notices/closing"));
    Prog_Notify(t->state, Prog_NoticeKind_Done, S("test.done"), S("Uploaded \"Notes.txt\""), S("It is on the server now."));
    for (u32 i = 0; i < 2; ++i) Prog_Notify(t->state, Prog_NoticeKind_Info, S("test.again"), S("Nothing to undo"), (String){0});
    TestScreenWait(t, 600);
    TestScreenShot(t, S("notices/four"));
    TestScreenDo(t, ToggleQuickAccess, 0);
    TestScreenShot(t, S("notices/without-sidebar"));
    TestScreenDo(t, SetupOpen, 0);
    TestScreenShot(t, S("setup"));
    TestScreenClose(t);
}

function void TestScreensLooks(TestStage *t)
{
    local_persist const struct { const char *name; String settings; } looks[] = {
        { "light", SInit("theme = light\n") }, { "nord", SInit("theme = nord\n") }, { "opaque", SInit("transparent = false\n") }, { "rounded-tabs", SInit("tabs.style = rounded\n") },
        { "square", SInit("corners = square\nborders = 2\nrows.alternate = true\n") }, { "spacious", SInit("spacing = 8\nscale = 1\n") }, { "still", SInit("animations = false\n") },
        { "optional-parts", SInit("checkboxes = true\ntabs.list = true\nsidebar.filter = true\nsidebar.tree = true\nfiles.hidden = false\nfiles.extensions = false\n") },
        { "russian", SInit("language = \xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9\n") }, { "german", SInit("language = Deutsch\n") },
    };
    for (u32 i = 0; i < CArrayCount(looks); ++i) {
        TestScreenOpen(t, S(TestWorldHome "/Documents"), looks[i].settings);
        TestScreenPick(t, S("Notes.txt"));
        TestScreenDo(t, TogglePreview, 0);
        TestScreenShot(t, StrFormat(&t->arena, "look/%s", looks[i].name));
        TestScreenDo(t, ContextMenu, 0);
        TestScreenShot(t, StrFormat(&t->arena, "look/%s-menu", looks[i].name));
        TestScreenDo(t, ContextMenuClose, 0);
        TestScreenDo(t, OpenOptions, 0);
        TestScreenShot(t, StrFormat(&t->arena, "look/%s-settings", looks[i].name));
        TestScreenClose(t);
    }
    i32 width = t->width, height = t->height;
    t->width = 640, t->height = 420;
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenShot(t, S("look/small-window"));
    // Where the open stack has no room for all, the newest show, each within the window and under its title strip.
    for (u32 i = 0; i < 5; ++i) {
        Prog_NotifyAction(t->state, Prog_NoticeKind_Warning, S("test.action"), StrFormat(&t->arena, "Lantern 9.9.%u is out", i),
                          S("What is new in it takes a few lines to say, more of them than a closed notice shows, as the window is narrow and so is the notice."), Prog_CommandKind_UpdateInstall, S("Update"));
    }
    TestScreenWait(t, 600);
    UI_Vec2 stack = TestScreenMiddle(t, S("Toasts"));
    TestScreenPoint(t, stack.x, stack.y, 50);
    TestScreenPoint(t, stack.x + 1, stack.y, 1000);
    u32 seen = 0;
    for (u32 i = 0; i < t->state->notices.count; ++i) {
        const UI_Block *card = UI_Find(UI_KeyFromStr(0, StrFormat(&t->arena, "Toast/%" PRIu64, t->state->notices.v[i].id)));
        Check(!card || (card->rect.y0 >= 36 && card->rect.y1 <= (f32)t->height - 16));
        seen += card != NULL;
    }
    Check(t->state->notices.count == Prog_MaxNotices && seen && seen < Prog_MaxNotices);
    TestScreenShot(t, S("look/small-window-notices"));
    TestScreenClose(t);
    t->width = width, t->height = height;
}

// Every widget in each of its states, in both of the neutral themes and over a see-through window.
function void TestScreensWidgets(TestStage *t)
{
    local_persist const struct { const char *name; String settings; } themes[] = {
        { "dark", SInit("theme = neutral-dark\ntransparent = false\n") }, { "light", SInit("theme = neutral-light\ntransparent = false\n") }, { "see-through", SInit("") },
    };
    for (u32 i = 0; i < CArrayCount(themes); ++i) {
        TestScreenOpen(t, S(TestWorldHome "/Documents"), themes[i].settings);
        t->sheet = true;
        TestScreenWait(t, 1000);
        TestScreenShot(t, StrFormat(&t->arena, "widgets/%s", themes[i].name));
        t->sheet = false;
        TestScreenClose(t);
    }
}

// Halfway through what moves.
function void TestScreensMotion(TestStage *t)
{
    local_persist const struct { const char *name; u16 kind; u32 row, close; } moves[] = {
        { "menu", Prog_CommandKind_ContextMenu, 0, Prog_CommandKind_ContextMenuClose }, { "palette", Prog_CommandKind_CommandPalette, 0, Prog_CommandKind_PaletteClose },
        { "inspector", Prog_CommandKind_TogglePreview, 0, Prog_CommandKind_TogglePreview }, { "sidebar", Prog_CommandKind_ToggleQuickAccess, 0, Prog_CommandKind_ToggleQuickAccess },
        { "settings", Prog_CommandKind_OpenOptions, 0, Prog_CommandKind_OpenOptions }, { "tab", Prog_CommandKind_TabNew, 0, Prog_CommandKind_TabClose },
        { "split", Prog_CommandKind_SplitRight, 0, Prog_CommandKind_TabClose }, { "delete", Prog_CommandKind_SelectionDelete, 0, Prog_CommandKind_DeleteCancel },
        { "icons", Prog_CommandKind_ViewLargeIcons, 0, Prog_CommandKind_ViewDetails },
    };
    TestScreenOpen(t, S(TestWorldHome "/Documents"), S(""));
    TestScreenPick(t, S("Notes.txt"));
    for (u32 i = 0; i < CArrayCount(moves); ++i) {
        TestScreenRun(t, (Prog_CommandKind)moves[i].kind, moves[i].row, 50);
        TestScreenShot(t, StrFormat(&t->arena, "motion/%s", moves[i].name));
        TestScreenWait(t, 50);
        TestScreenShot(t, StrFormat(&t->arena, "motion/%s-later", moves[i].name));
        TestScreenWait(t, 600);
        TestScreenRun(t, (Prog_CommandKind)moves[i].close, 0, 50);
        TestScreenShot(t, StrFormat(&t->arena, "motion/%s-closing", moves[i].name));
        TestScreenWait(t, 600);
    }
    Prog_Notify(t->state, Prog_NoticeKind_Info, S("test.info"), S("Done"), S("All of it."));
    TestScreenWait(t, 50);
    TestScreenShot(t, S("motion/notice"));
    TestScreenClose(t);
}

// A window's size and its fonts, for a state to be opened in.
function TestStage TestStageMade(void)
{
    return (TestStage){ .width = 1440, .height = 900, .font = TestScreenFont(14), .details = TestScreenFont(13), .section = TestScreenFont(12), .title = TestScreenFont(24),
                        .icons = TestScreenFont(16), .smallIcons = TestScreenFont(11), .mediumIcons = TestScreenFont(13.5f), .mono = TestScreenFont(14.5f),
                        .setup = { TestScreenFont(27), TestScreenFont(19), TestScreenFont(15), TestScreenFont(40) } };
}

function void TestScreens(void)
{
#if defined(_WIN32)
    String system = S("windows");
#else
    String system = S("linux");
#endif
    TestStage t = TestStageMade();
    const char *wish = getenv("LANTERN_SCREENS");
    t.accept = wish && !strcmp(wish, "accept");
    String folder = StrFromCStr(__FILE__), built = Prog_ParentPath(P_ExecutablePath(&t.arena));
    folder = StrFromTo(folder, 0, (i64)(folder.length - S("Screens.c").length));
    String file = StrFormat(&t.arena, "%SScreens.%S.txt", folder, system), log = StrFormat(&t.arena, "%S/Screens.log", built), fresh = StrFormat(&t.arena, "%S/Screens.new.log", built);
    P_ReadFile(&t.arena, file, &t.kept);
    P_ReadFile(&t.arena, log, &t.before);
#if defined(__linux__)
    // Nothing to compare with, unless GitHub's check has made it, so they are only drawn.
    t.accept |= !t.kept.length;
#endif
    TestWorldOn = true;
    u64 start = TestRealNow();
    TestScreensFolders(&t);
    TestScreensPanels(&t);
    TestScreensSettingsTab(&t);
    TestScreensSidebar(&t);
    TestScreensInspector(&t);
    TestScreensSettings(&t);
    TestScreensMenus(&t);
    TestScreensGoTo(&t);
    TestScreensWork(&t);
    TestScreensDialogs(&t);
    TestScreensLooks(&t);
    TestScreensWidgets(&t);
    TestScreensMotion(&t);
    TestWorldOn = false;
    if (wish && t.accept) Check(!P_WriteFile(&t.arena, file, t.summary.buffer).code);
    Check(!P_WriteFile(&t.arena, t.changed ? fresh : log, t.log.buffer).code);
    if (t.changed) {
        fprintf(stderr, "check failed: %u of %u screens are drawn differently; if they are meant to be, LANTERN_SCREENS=accept takes them as they are\n", t.changed, t.count);
        ++CheckFailures;
    }
    printf("%u screens drawn in %.1f s%s\n", t.count, (f64)(TestRealNow() - start) / 1e6, t.accept ? ", compared with nothing" : "");
    ArenaRelease(&t.arena);
    ArenaRelease(&TestUILogArena);
}

// The files some of the tests work on, in a folder made for them, and what several of them share.

typedef struct TestFileFixture {
    Arena arena;
    String path;
    b32 created;
} TestFileFixture;

typedef struct TestFixtureEntry {
    String name;
    u32 size;
    b32 directory;
    b32 hidden;
} TestFixtureEntry;

global const TestFixtureEntry TestFixtureEntries[] = {
    {.name = SInit("Folder10"), .directory = true},
    {.name = SInit("Folder2"), .directory = true},
    {.name = SInit("Empty"), .directory = true},
    {.name = SInit("file10.txt"), .size = 10},
    {.name = SInit("file2.txt"), .size = 2},
    {.name = SInit("plain.txt"), .size = 1},
    {.name = SInit(".hidden"), .hidden = true},
    {.name = SInit("Zażółć-🙂.txt"), .size = 3},
    {.name = SInit("Folder2/inside.txt"), .size = 5},
};

#if defined(_WIN32)
#include "Win/WinTestFiles.c"
#elif defined(__linux__)
#include "Linux/LinuxTestFiles.c"
#endif

// Names inside `relative` below the fixture, for checks and for cleanup.
function P_FileArray TestListing(Arena *arena, TestFileFixture *fixture, String relative)
{
    P_CancelToken token = {0};
    return P_EnumerateDirectory(arena, Prog_JoinPath(arena, fixture->path, relative), &token).files;
}

function b32 TestHasFile(Arena *arena, TestFileFixture *fixture, String relative, String name)
{
    P_FileArray files = TestListing(arena, fixture, relative);
    for (u64 i = 0; i < files.header.count; ++i) {
        if (StrIsEqual(files.v[i].name, name)) return true;
    }
    return false;
}

// Removes what a test made under `relative`, one item at a time, staying inside the fixture.
function void TestRemoveTree(Arena *arena, TestFileFixture *fixture, String relative)
{
    Assert(relative.length);
    P_FileArray files = TestListing(arena, fixture, relative);
    for (u64 i = 0; i < files.header.count; ++i) {
        String child = StrFormat(arena, "%S/%S", relative, files.v[i].name);
        if (files.v[i].kind == P_FileKind_Directory && !files.v[i].symbolicLink) TestRemoveTree(arena, fixture, child);
        else Check(P__TestRemovePath(fixture, child, false));
    }
    Check(P__TestRemovePath(fixture, relative, true));
}

function b32 TestEndsWith(String text, String suffix)
{
    return text.length >= suffix.length && StrIsEqual(StrFrom(text, text.length - suffix.length), suffix);
}

function u64 TestEntryIndex(Prog_State *state, String name)
{
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        if (StrIsEqual(state->tab.directory.entries[i].file.name, name)) return i;
    }
    return UINT64_MAX;
}

function u64 TestSelectionCount(Prog_State *state)
{
    u64 result = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) result += (u64)state->tab.directory.entries[i].selected;
    Check(result == state->tab.selectedCount);
    return result;
}

function b32 TestWaitDirectory(Prog_State *state)
{
    u64 start = PlatformNowMicroseconds();
    while (state->panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5)) {
        Prog_Tick(state);
        if (state->panel.directoryJob) P__TestPause();
    }
    return !state->panel.directoryJob;
}

function void TestBrowsingCommand(Prog_State *state, Prog_CommandKind kind, u64 row)
{
    ArenaClear(&state->frameArena);
    Prog_QueueCommand(state, kind, row, 1, 0);
    Check(Prog_ProcessCommands(state));
    Check(TestWaitDirectory(state));
}

function void TestRenameInput(Prog_State *state, PlatformEvent *events, u64 count)
{
    for (u64 i = 0; i + 1 < count; ++i) events[i].next = &events[i + 1];
    ArenaClear(&state->frameArena);
    Prog_HandleInput(state, (PlatformEventList){ count ? events : NULL, count ? &events[count - 1] : NULL, count });
    Prog_ProcessCommands(state);
}

function void TestRenameType(Prog_State *state, String text)
{
    PlatformEvent events[64] = {0};
    u64 count = 0;
    for (u64 at = 0; at < text.length && count < CArrayCount(events);) {
        events[count].kind = PlatformEventKind_Text;
        events[count++].codepoint = StrDecodeUtf8(text, &at);
    }
    TestRenameInput(state, events, count);
}

function void TestRenameKey(Prog_State *state, Key key, KeyMods mods)
{
    PlatformEvent event = { .kind = PlatformEventKind_KeyDown, .key = key, .mods = mods };
    TestRenameInput(state, &event, 1);
}

// Runs `kind`, then waits for the job it starts and the reload that follows.
function void TestFileCommand(Prog_State *state, Prog_CommandKind kind)
{
    ArenaClear(&state->frameArena);
    Prog_QueueCommand(state, kind, 0, 1, 0);
    Prog_ProcessCommands(state);
    for (u64 start = PlatformNowMicroseconds(); !state->panel.directoryJob && PlatformNowMicroseconds() - start < Millions(5);) {
        Prog_Tick(state);
        if (!state->panel.directoryJob) P__TestPause();
    }
    Check(TestWaitDirectory(state));
}

// A watch reload can land before the one a command starts, so checks on the result wait for it.
// Waits for the listing to hold `count` items, the copies and moves under way to be done, and the listing they ask for after.
function b32 TestWaitCount(Prog_State *state, u64 count)
{
    for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(5);) {
        b32 transferring = false;
        for (u32 i = 0; i < Prog_MaxTransfers; ++i) transferring |= state->files.transfers[i].job != NULL;
        if (state->tab.directory.count == count && !state->panel.directoryJob && !transferring) break;
        Prog_Tick(state);
        P__TestPause();
    }
    return state->tab.directory.count == count;
}

// The test window's width, which a test may widen.
global f32 TestWindowWidth = 1200;

// One frame of a TestWindowWidth by 800 window as the app runs it: `events` taken in, the commands they queued run, the UI built and
// laid out, and the commands it queued run.
function void TestWindowFrame(Prog_State *state, PlatformEvent *events, u32 count, u64 now)
{
    PlatformEventList list = count ? TestUIEvents(events, count) : (PlatformEventList){0};
    ArenaClear(&state->frameArena);
    state->ui.defaultFont = &TestUIFont;
    UI_BeginFrame(&state->ui, &state->frameArena, (R_Rect){ 0, 0, TestWindowWidth, 800 }, list, now);
    Prog_HandleInput(state, list);
    Prog_ProcessCommands(state);
    Prog_BuildUI(state, &TestUIFont, &TestUIFont, 1);
    UI_EndFrame();
    Prog_ProcessCommands(state);
}

// One frame of the window, with the pointer moved to `x`, `y` when `move` is set.
function void TestPanelsFrame(Prog_State *state, b32 move, f32 x, f32 y, u64 now)
{
    PlatformEvent event = { .kind = PlatformEventKind_MouseMove, .x = x, .y = y };
    TestWindowFrame(state, &event, move ? 1 : 0, now);
}

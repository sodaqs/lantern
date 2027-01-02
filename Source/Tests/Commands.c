// Every command, tried in the tests' world (Tests/World.c) in one situation after another, until it has done something in one of them: changed
// the state, asked the computer for something, or called the window. So a new command is tried without a line here, and one that does nothing
// anywhere fails: a situation it is for SHOULD be added, unless it is one of those that do nothing, which TestCommandsIdle lists.
//
// What a command came to is not looked at here, which the tests of its feature do. But LANTERN_COMMANDS=<situation>, or `all`, prints which cannot
// be done in that situation, then for every command with several arguments what it came to: every word of the state that it changed, what the
// computer was asked for, the notices, and a hash of what is drawn after. Code that was only moved around prints the same as before.
// LANTERN_COMMANDS=check only tries them.

typedef struct TestCommandStep {
    u16 kind;  // past the last command, the item `pick` is selected
    u64 row;
} TestCommandStep;

typedef struct TestCommandPlace {
    const char *name;
    String folder, pick, settings;
    TestCommandStep steps[8];
    void (*more)(TestStage *t);  // what else there is to it
    b32 fleeting;                // which the next frame would take away
} TestCommandPlace;

function void TestCommandsType(TestStage *t) { TestScreenType(t, S("s")); }

// More tabs than there are numbers, the first of them dropped after the last, and a letter typed.
function void TestCommandsTabs(TestStage *t)
{
    Prog_State *state = t->state;
    for (u32 i = 0; i < 8; ++i) TestScreenRun(t, Prog_CommandKind_TabDuplicate, 0, 0);
    state->browser.tabDropped = (Prog_TabDropTarget){ .kind = Prog_TabDrop_Strip, .fromPanel = Prog_PanelId(state), .panel = Prog_PanelId(state), .slot = state->panel.tabCount };
    Prog_EditReplace(&state->browser.typed, (const u8 *)"t", 1);
}

// A press on the text shown, and some of it selected.
function void TestCommandsText(TestStage *t)
{
    t->state->preview.textFocus = true;
    t->state->preview.anchor = 2;
    t->state->preview.caret = 6;
}

// A film whose frames are being read.
function void TestCommandsFilm(TestStage *t)
{
    atomic_store(&TestWorldStalls, "run ffmpeg");
    TestScreenRun(t, Prog_CommandKind_InspectorPlay, 0, 0);
}

// A cover the file holds, and a value of its details pressed to be copied.
function void TestCommandsSong(TestStage *t)
{
    Prog_State *state = t->state;
    state->preview.tags.read = true;
    state->preview.tags.cover = S("\x89PNG");
    MemCopy(state->inspector.detailCopy, "48 kHz", 6);
    state->inspector.detailCopyLength = 6;
}

// A file of the folder's largest pressed in the picture of its disk usage.
function void TestCommandsUsage(TestStage *t)
{
    t->state->usage.press = 1;
    t->state->usage.selected = 0;
    t->state->usage.file = 0;
}

// A torrent that waits for its turn.
function void TestCommandsTorrent(TestStage *t)
{
    String waiting[] = { S(TestWorldHome "/Downloads/two films.torrent\t") };
    Prog_SetList(&t->state->torrents.arena, &t->state->torrents.v, waiting, 1);
}

function void TestCommandsUndone(TestStage *t)
{
    TestScreenType(t, S("s"));
    TestScreenRun(t, Prog_CommandKind_TextUndo, 0, 0);
}

function void TestCommandsBranch(TestStage *t) { t->state->gitPanel.status.pullable = true; }

// A server that ssh's own settings name.
function void TestCommandsHosts(TestStage *t)
{
    local_persist Prog_SshHost hosts[] = { { .name = SInit("web"), .host = SInit("web.example.org"), .user = SInit("ann") } };
    t->state->servers.sshHosts = (Prog_SshHosts){ hosts, 1 };
}

// A folder of a server whose connection was lost, and not made again.
function void TestCommandsRefused(TestStage *t)
{
    TestScreenKey(t, Key_Escape, 0);
    t->state->tab.directory.path = S("sftp://ann@example.com:2222/var/www");
    t->state->tab.directory.offline = true;
}

function void TestCommandsSidebar(TestStage *t)
{
    String hidden[] = { S(TestWorldHome "/Music") };
    Prog_State *state = t->state;
    Prog_SetList(&state->sidebar.placesHiddenArena, &state->sidebar.placesHidden, hidden, 1);
    TestScreenType(t, S("o"));
}

function void TestCommandsLayout(TestStage *t)
{
    TestScreenType(t, S("Mine"));
    TestScreenRun(t, Prog_CommandKind_LayoutSaveButton, 0, 0);
    TestScreenRun(t, Prog_CommandKind_LayoutsLoad, 0, 0);
}

function void TestCommandsLayoutQuestion(TestStage *t)
{
    TestCommandsLayout(t);
    TestScreenRun(t, Prog_CommandKind_LayoutDelete, 0, 0);
}

// One copy asks about a taken name.
function void TestCommandsTransfer(TestStage *t)
{
    atomic_store(&t->state->files.transfers[0].progress.asking, true);
}

function void TestCommandsPassword(TestStage *t)
{
    Prog_AskArchivePassword(t->state, S(TestWorldHome "/Documents/backup.zip"));
    TestScreenType(t, S("sesame"));
}

// A newer release, a crash the last time, and a kind of notice muted.
function void TestCommandsNotices(TestStage *t)
{
    Prog_State *state = t->state;
    String muted[] = { S("undo.nothing"), S("rename.failed") };
    Prog_SetList(&state->muted.arena, &state->muted.kinds, muted, CArrayCount(muted));
    state->updates.latest.version = S("99.0.0");
    state->updates.crashReport = S("crash.dmp");
    Prog_Notify(state, Prog_NoticeKind_Warning, S("test.warning"), S("Two files differ"), S("Both are kept."));
    Prog_NotifyAction(state, Prog_NoticeKind_Info, S("update.available"), S("Lantern 99 is out"), S("What is new"), Prog_CommandKind_UpdateInstall, S("Update"));
    // As the first is numbered 1, a command with the row 1 is for it.
    state->muted.open = true;
}

// A file opened from a server and saved, which the server has another of by now, and the window asked to close.
function void TestCommandsOpened(TestStage *t)
{
    Prog_State *state = t->state;
    Prog_OpenedFile file = { .path = S("sftp://ann@example.com:2222/var/www/a.txt"), .folder = S("sftp://ann@example.com:2222/var/www"), .copy = S(TestWorldHome "/Documents/Notes.txt"),
                             .unsent = true, .asks = true };
    ArrayPush(&state->opened.arena, state->opened.files, file);
    state->opened.quitAsked = 1;
    state->preview.offered = true;
}

function void TestCommandsPermissions(TestStage *t) { t->state->inspector.permissionsPath = S(TestWorldHome "/Documents/Notes.txt"); }

#define TestStep_Pick { .kind = Prog_CommandKind_Count }
#define TestStep_Do(name, ...) { .kind = Prog_CommandKind_##name __VA_OPT__(, ) __VA_ARGS__ }
#define TestCommandHome(path) SInit(TestWorldHome path)
global const TestCommandPlace TestCommandPlaces[] = {
    { "folder", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(Up), TestStep_Do(Back), TestStep_Do(TabDuplicate), TestStep_Do(TabDuplicate),
        TestStep_Do(TabNew), TestStep_Do(TabClose), TestStep_Do(TabSelect2), TestStep_Pick } },
    { "many-tabs", TestCommandHome("/Documents"), SInit("Notes.txt"), .more = TestCommandsTabs },
    { "one-tab", TestCommandHome("/Documents/Travel"), SInit("Lisbon"), .steps = { TestStep_Do(Up), TestStep_Do(Back), TestStep_Pick } },
    { "panels", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(SplitRight), TestStep_Do(SplitBottom), TestStep_Do(PanelSelectPrev),
        TestStep_Do(TogglePreview), TestStep_Do(SelectAll) } },
    { "panels-left", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(SplitRight), TestStep_Do(PanelIncreaseViewport), TestStep_Do(PanelLeft), TestStep_Pick } },
    { "panels-below", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(SplitBottom) } },
    { "text", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview), TestStep_Do(InspectorStartFind) }, .more = TestCommandsType },
    { "text-pressed", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) }, .more = TestCommandsText },
    { "hex", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview), TestStep_Do(InspectorToggleHex), TestStep_Do(InspectorStartFilter) }, .more = TestCommandsType },
    { "picture", TestCommandHome("/Pictures"), SInit("Beach.jpg"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) } },
    { "song", TestCommandHome("/Music"), SInit("Song.mp3"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview), TestStep_Do(InspectorToggleDetails) }, .more = TestCommandsSong },
    { "songs", TestCommandHome("/Music"), SInit("Song.mp3"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview), TestStep_Do(SelectAll) } },
    { "film", TestCommandHome("/Videos"), SInit("Mountains.mp4"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) } },
    { "film-plays", TestCommandHome("/Videos"), SInit("Mountains.mp4"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) }, .more = TestCommandsFilm },
    { "usage", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview), TestStep_Do(InspectorToggleUsage) }, .more = TestCommandsUsage },
    { "torrent", TestCommandHome("/Downloads"), SInit("two films.torrent"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) }, .more = TestCommandsTorrent },
    { "tree", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(ToggleTreeView), TestStep_Do(OpenAllInTree), TestStep_Pick } },
    { "tree-folded", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(ToggleTreeView), TestStep_Pick } },
    { "columns", TestCommandHome("/Documents"), SInit("Travel"), .steps = { TestStep_Do(ColumnToggle, Prog_ColumnKind_Type) } },
    { "grouped", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(GroupByType), TestStep_Pick } },
    { "grid", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(ViewLargeIcons), TestStep_Pick } },
    { "grid-grouped", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(ViewLargeIcons), TestStep_Do(GroupByType), TestStep_Pick } },
    { "miller", TestCommandHome("/Documents/Travel"), SInit("Lisbon"), .steps = { TestStep_Do(ToggleMillerColumns), TestStep_Pick } },
    { "bin", TestCommandHome("/Trash"), SInit("bin-2.txt"), .steps = { TestStep_Pick } },
    { "rename", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(Rename) } },
    { "rename-undone", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(Rename) }, .more = TestCommandsUndone },
    { "filter", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(StartFilter) }, .more = TestCommandsType },
    { "expanded", TestCommandHome("/Documents"), SInit("Travel/Lisbon/Hotel.txt"), .steps = { TestStep_Do(ToggleExpandFolder), TestStep_Pick } },
    { "menu", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(ContextMenu) } },
    { "menu-editor", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(ContextMenu), TestStep_Do(MenuEditOpen), TestStep_Do(MenuEditToggle, 1) } },
    { "palette", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(CommandPalette) }, .more = TestCommandsType },
    { "go-to", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(GoTo) }, .more = TestCommandsType },
    { "path", TestCommandHome("/Documents/Travel"), SInit("Map.png"), .steps = { TestStep_Do(EditPath), TestStep_Do(GoToUp) } },
    { "path-back", TestCommandHome("/Documents/Travel"), SInit("Map.png"), .steps = { TestStep_Do(EditPath), TestStep_Do(GoToUp), TestStep_Do(GoToBack) } },
    { "tab-list", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(TabNew), TestStep_Do(TabList) } },
    { "layouts", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(LayoutsSave) }, .more = TestCommandsLayout },
    { "layout-question", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(LayoutsSave) }, .more = TestCommandsLayoutQuestion },
    { "fonts", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(OpenOptions), TestStep_Do(FontPickerOpen, Prog_Option_Font) } },
    { "options", TestCommandHome("/Documents"), SInit("Notes.txt"), SInit("spacing = 8\n"), .steps = { TestStep_Do(OpenOptions) } },
    { "color", TestCommandHome("/Documents"), SInit("Notes.txt"), SInit("theme = Evening\n"), .steps = { TestStep_Do(OpenOptions), TestStep_Do(SettingsTab, Prog_SettingsTab_Appearance),
        TestStep_Do(ColorPickerOpen, Prog_Option_ColorBackground) } },
    { "themes", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(OpenOptions), TestStep_Do(SettingsTab, Prog_SettingsTab_Appearance),
        TestStep_Do(SchemesOpen, Prog_Option_LightScheme) } },
    { "shortcuts", TestCommandHome("/Documents"), SInit("Notes.txt"), SInit("hotkey.Refresh = F6\n"), .steps = { TestStep_Do(OpenOptions), TestStep_Do(SettingsTab, Prog_SettingsTab_Shortcuts),
        TestStep_Do(HotkeyRecord, Prog_CommandKind_CopySelection) } },
    { "crumbs", TestCommandHome("/Documents/Travel"), SInit("Map.png"), .steps = { TestStep_Do(FilesPopupOpen) } },
    { "crumbs-earlier", TestCommandHome("/Documents/Travel"), SInit("Map.png"), .steps = { TestStep_Do(FilesPopupOpen), TestStep_Do(FilesPopupPrev) } },
    { "types", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(TypesPopupOpen) } },
    { "branches", TestCommandHome("/Projects/site"), SInit("notes.txt"), .steps = { TestStep_Pick, TestStep_Do(GitBranchesOpen) }, .more = TestCommandsBranch },
    { "server", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(ServerOpen) } },
    { "server-refused", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(ServerOpen) }, .more = TestCommandsRefused },
    { "server-file", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(TogglePreview) }, .more = TestCommandsOpened, .fleeting = true },
    { "server-dialog", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(ConnectToServer) }, .more = TestCommandsHosts },
    { "transfer", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(Paste) }, .more = TestCommandsTransfer },
    { "setup", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(SetupOpen) } },
    { "archive", TestCommandHome("/Documents/backup.zip"), SInit("Scan.png"), .steps = { TestStep_Pick } },
    { "archives", TestCommandHome("/Documents"), SInit("backup.zip"), .steps = { TestStep_Pick } },
    { "password", TestCommandHome("/Documents"), SInit("backup.zip"), .more = TestCommandsPassword },
    { "notices", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Do(OpenOptions) }, .more = TestCommandsNotices },
    { "this-pc", SInit("This PC"), .steps = { TestStep_Do(SelectRow) } },
    { "sidebar", TestCommandHome("/Documents"), SInit("Notes.txt"), SInit("sidebar.tree = true\n"), .steps = { TestStep_Do(GroupMove, 1), TestStep_Do(StartQuickAccessFilter) }, .more = TestCommandsSidebar },
    { "delete-question", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick, TestStep_Do(SelectionDelete) } },
    { "permissions", TestCommandHome("/Documents"), SInit("Notes.txt"), .steps = { TestStep_Pick }, .more = TestCommandsPermissions, .fleeting = true },
};

// The arguments every command is tried with: the first, the next, one past the sidebar's own groups, an option, a color of a theme, and "the chosen one".
global const struct { u64 row, target; u32 pressCount; KeyMods mods; } TestCommandArguments[] = {
    { 0, 0, 1, 0 }, { 1, 1, 2, KeyMod_Control }, { 2, 0, 1, KeyMod_Shift }, { Prog_Group_Count, 1, 1, 0 }, { Prog_Option_Spacing, 3, 1, 0 }, { Prog_Option_ColorText, 500000, 0, 0 }, { UINT64_MAX, 0, 1, 0 },
};

// What says only that the pointer rests over a panel, and two keys Go To takes itself.
global const u16 TestCommandsIdle[] = { Prog_CommandKind_PanelHover, Prog_CommandKind_GoToSelectInPanel, Prog_CommandKind_TextAutocomplete };
function b32 TestCommandsIsIdle(u32 kind)
{
    b32 result = false;
    for (u32 i = 0; i < CArrayCount(TestCommandsIdle); ++i) result |= TestCommandsIdle[i] == kind;
    return result;
}

function void TestCommandsOpen(TestStage *t, const TestCommandPlace *place)
{
    local_persist const P_Trashed kept[] = {
        { .file = { .name = SInit("bin-1"), .kind = P_FileKind_Directory, .size = 77 }, .name = SInit("Old plans"), .original = TestCommandHome("/Documents"), .deletedTimeUnix = TestWorldNow - 9000 },
        { .file = { .name = SInit("bin-2.txt"), .kind = P_FileKind_File, .size = 5 }, .name = SInit("Letter.txt"), .original = TestCommandHome("/Desktop"), .deletedTimeUnix = TestWorldNow },
    };
    String film = S(TestWorldHome "/Videos/Sea.mkv");
    PlatformClipboardSetFiles(&film, 1, false);
    TestWorldBin = (P_ArrayTrashed){ .header = { .count = CArrayCount(kept) }, .v = (P_Trashed *)kept };
    TestWorldPicked = S(TestWorldHome "/Pictures/Beach.jpg");
    if (!strcmp(place->name, "transfer")) atomic_store(&TestWorldStalls, "copy to");
    Arena arena = {0};
    TestScreenStart(t, place->folder, StrFormat(&arena, "animations = false\n%S", place->settings));
    for (u32 i = 0; i < CArrayCount(place->steps); ++i) {
        const TestCommandStep *step = &place->steps[i];
        if (step->kind == Prog_CommandKind_Count) TestScreenPickIn(t, place->pick, 0);
        else if (step->kind) TestScreenRun(t, (Prog_CommandKind)step->kind, step->row, 0);
    }
    if (place->more) place->more(t);
    if (!place->fleeting) TestScreenSettle(t);
    TestWorldSettings = (String){0};
    ArenaRelease(&arena);
    TestJobsForget();
    MemZero(TestWindowCalls, sizeof(TestWindowCalls));
    TestRaises = 0;
}

function void TestCommandsClose(TestStage *t)
{
    TestScreenClose(t);
    atomic_store(&TestWorldStalls, NULL);
    // The pictures a run of Lantern leaves to the graphics driver's end.
    for (u32 i = 0; i < CArrayCount(TestUITextures); ++i) R_TextureRelease((R_TextureHandle){ { i + 2 } });
}

// The words of the state from `from` to `to` that differ between `before` and now, each with what it is now, but for an address, which is another
// in every run.
function void TestCommandsChanged(Arena *arena, StrBuilder *out, const Prog_State *before, const Prog_State *now, u64 from, u64 to)
{
    const u64 *was = (const u64 *)before, *is = (const u64 *)now;
    for (u64 i = from / sizeof(u64); i < to / sizeof(u64); ++i) {
        if (was[i] == is[i]) continue;
        b32 address = is[i] >> 48 == 0 && is[i] >> 33 != 0;
        if (address) StrBuildStr(arena, out, StrFormat(arena, " %u=*", (u32)i));
        else StrBuildStr(arena, out, StrFormat(arena, " %u=%08x%08x", (u32)i, (u32)(is[i] >> 32), (u32)is[i]));
    }
}

// What the computer was asked for, in order of the words, as the workers ask when they come to it.
function String TestCommandsAsked(Arena *arena)
{
    ArrayStr lines = {0};
    for (u64 at = 0; at < TestWorldNotes.buffer.length;) ArrayPush(arena, lines, TestScreenLine(TestWorldNotes.buffer, &at));
    if (lines.header.count) qsort(lines.v, lines.header.count, sizeof(String), TestScreenTextOrder);
    StrBuilder result = {0};
    for (u64 i = 0; i < lines.header.count; ++i) StrBuildStr(arena, &result, StrFormat(arena, i ? "; %S" : "%S", lines.v[i]));
    return result.buffer;
}

function u32 TestCommandsDrawn(void)
{
    StrBuilder drawn = {0};
    ArenaClear(&TestUILogArena);
    TestUILog = &drawn;
    UI_Draw();
    TestUILog = NULL;
    return (u32)MapHashBytes(drawn.buffer.value, drawn.buffer.length);
}

// Runs the command in the place shown. True when it did anything; `line` gets what it came to. Without `line` only what shows at once is looked
// at, not what it leads to or is drawn differently for it.
function b32 TestCommandsTry(TestStage *t, Prog_State *before, Prog_CommandKind kind, u32 argument, Arena *arena, StrBuilder *line)
{
    Prog_State *state = t->state;
    // What follows from the last frame is not the command's.
    Prog_ProcessCommands(state);
    u32 clipboard = TestClipboardSequence, drawn = line ? TestCommandsDrawn() : 0;
    String copied = StrCopy(arena, TestClipboard);
    b32 opened = Prog_OpenedAsked(state) != NULL;
    MemCopy(before, state, sizeof(*state));
    Prog_Command *command = Prog_QueueCommand(state, kind, TestCommandArguments[argument].row, TestCommandArguments[argument].pressCount, 0);
    command->target = TestCommandArguments[argument].target;
    command->mods = TestCommandArguments[argument].mods;
    if (argument) command->at = (UI_Vec2){ 420, 260 };
    Prog_ProcessCommands(state);
    StrBuilder changed = {0};
    TestCommandsChanged(arena, &changed, before, state, offsetof(Prog_State, ui), offsetof(Prog_State, queueArenas));
    TestCommandsChanged(arena, &changed, before, state, offsetof(Prog_State, wake), sizeof(*state));
    if (opened != (Prog_OpenedAsked(state) != NULL)) StrBuildStr(arena, &changed, S(" opened"));
    b32 windowed = TestRaises != 0;
    for (u32 i = 0; i < CArrayCount(TestWindowCalls); ++i) windowed |= TestWindowCalls[i] != 0;
    b32 clipped = clipboard != TestClipboardSequence || !StrIsEqual(copied, TestClipboard);
    if (!line) return changed.buffer.length || TestWorldNotes.buffer.length || windowed || clipped;
    TestScreenSettle(t);
    String notes = TestCommandsAsked(arena);
    StrBuildStr(arena, line, StrFormat(arena, "%S\n   asked %S\n   window", changed.buffer, notes));
    for (u32 i = 0; i < CArrayCount(TestWindowCalls); ++i) StrBuildStr(arena, line, StrFormat(arena, " %u", TestWindowCalls[i]));
    StrBuildStr(arena, line, StrFormat(arena, " %u, notices", TestRaises));
    for (u32 i = 0; i < state->notices.count; ++i) {
        const Prog_Notice *notice = &state->notices.v[i];
        StrBuildStr(arena, line, StrFormat(arena, " %S \"%S\" \"%S\"", StrMake((const char *)notice->key, notice->keyLength), StrMake((const char *)notice->title, notice->titleLength),
                                           StrMake((const char *)notice->message, notice->messageLength)));
    }
    if (clipped) StrBuildStr(arena, line, StrFormat(arena, ", clipboard %u files \"%S\"", (u32)TestClipboardFiles.header.count, TestClipboard));
    u32 then = TestCommandsDrawn();
    StrBuildStr(arena, line, StrFormat(arena, ", drawn %08x", then));
    return changed.buffer.length || notes.length || windowed || clipped || then != drawn;
}

function void TestCommands(void)
{
    const char *wish = getenv("LANTERN_COMMANDS");
    if (wish && !strcmp(wish, "check")) wish = NULL;
    TestStage t = TestStageMade();
    Prog_State *before = malloc(sizeof(Prog_State));
    b8 did[Prog_CommandKind_Count] = {0};
    Arena arena = {0};
    u64 start = TestRealNow();
    u32 tried = 0;
    TestWorldOn = TestWorldObeys = true;
    // First for what shows at once, which takes no time; what is left then to the end.
    u32 round = CArrayCount(TestCommandArguments) * CArrayCount(TestCommandPlaces);
    for (u32 i = wish ? round : 0; i < 2 * round; ++i) {
        const TestCommandPlace *place = &TestCommandPlaces[i % round / CArrayCount(TestCommandArguments)];
        u32 argument = i % CArrayCount(TestCommandArguments);
        b32 idle = true;
        for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count; ++kind) idle = idle && (did[kind] || TestCommandsIsIdle(kind)) && !wish;
        if (idle) break;
        b32 told = argument != 0;
        if (wish ? strcmp(wish, "all") && strcmp(wish, place->name) : i >= round && place->fleeting) continue;
        for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count; ++kind) {
            if (did[kind] && !wish) continue;
            // All of a situation takes a while, so that only some of the commands are told there with each of the other rows.
            if (wish && argument && (kind + argument + (u32)(place - TestCommandPlaces)) % 8) continue;
            // These two take a row that only a click gives: how many parts of the path there are, and which tag.
            if (TestCommandArguments[argument].row == UINT64_MAX && (kind == Prog_CommandKind_CrumbsMenu || kind == Prog_CommandKind_InspectorTagEdit)) continue;
            if (!t.state) {
                TestCommandsOpen(&t, place);
                if (wish && !argument && !told) {
                    printf("%s cannot", place->name);
                    for (u32 k = Prog_CommandKind_None + 1; k < Prog_CommandKind_Count; ++k) {
                        if (!Prog_CommandAvailable(t.state, (Prog_CommandKind)k)) printf(" %.*s", (int)Prog_Commands[k].name.length, Prog_Commands[k].name.value);
                    }
                    printf("\n");
                    told = true;
                }
            }
            ArenaClear(&arena);
            StrBuilder line = {0};
            b32 does = TestCommandsTry(&t, before, (Prog_CommandKind)kind, argument, &arena, i < round ? NULL : &line);
            did[kind] |= (b8)does;
            ++tried;
            String said = line.buffer, name = Prog_Commands[kind].name;
            if (wish) printf("%s %.*s %u:%.*s\n", place->name, (int)name.length, name.value, argument, (int)said.length, said.value);
            // So that a crash leaves what was told before it.
            fflush(stdout);
            // The next one starts from the place as it was.
            if (does) TestCommandsClose(&t);
        }
        if (t.state && argument + 1 == CArrayCount(TestCommandArguments)) TestCommandsClose(&t);
    }
    for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count && !wish; ++kind) {
        b32 idle = TestCommandsIsIdle(kind);
        // What this system has none of, as Windows' system files on Linux, may do nothing.
        if (did[kind] != idle || !Prog_CommandApplies((Prog_CommandKind)kind)) continue;
        ++CheckFailures;
        fprintf(stderr, "check failed: the command %.*s %s\n", (int)Prog_Commands[kind].name.length, Prog_Commands[kind].name.value,
                idle ? "does something now, so it is none of TestCommandsIdle" : "does nothing in any situation of Tests/Commands.c: add one it is for");
    }
    if (t.state) TestCommandsClose(&t);
    TestWorldOn = TestWorldObeys = false;
    TestWorldBin = (P_ArrayTrashed){0};
    TestWorldPicked = (String){0};
    PlatformClipboardSetText(S(""));
    fprintf(wish ? stderr : stdout, "%u commands tried in %.1f s\n", tried, (f64)(TestRealNow() - start) / 1e6);
    free(before);
    ArenaRelease(&arena);
    ArenaRelease(&TestWorldNotesArena);
    ArenaRelease(&TestUILogArena);
}

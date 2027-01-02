// Platform/: what both systems do alike, each through its own functions.

global u32 TestModalFrameCount;

function void TestModalFrame(void *user, PlatformEventList events)
{
    Check(user == &TestModalFrameCount);
    ++TestModalFrameCount;
    Check(events.count == 1 && events.first->kind == PlatformEventKind_Resized);
    PlatformPushEvent(PlatformEventKind_MouseMove);
    Platform__RunModalFrame();
    Check(TestModalFrameCount == 1 && events.first->kind == PlatformEventKind_Resized);
}

function void TestModalFrames(void)
{
    PlatformSetModalFrameCallback(TestModalFrame, &TestModalFrameCount);
    PlatformPushEvent(PlatformEventKind_Resized);
    Platform__RunModalFrame();
    Check(TestModalFrameCount == 1 && !ModalFrameActive);
    PlatformEventList pending = PlatformTakeEvents();
    Check(pending.count == 1 && pending.first->kind == PlatformEventKind_MouseMove);
    PlatformSetModalFrameCallback(NULL, NULL);
    PlatformPushEvent(PlatformEventKind_CloseRequested);
    Platform__RunModalFrame();
    pending = PlatformTakeEvents();
    Check(TestModalFrameCount == 1 && pending.count == 1 && pending.first->kind == PlatformEventKind_CloseRequested);
    ArenaRelease(&EventQueue.arenas[0]);
    ArenaRelease(&EventQueue.arenas[1]);
    ZeroStruct(&EventQueue);
}

function void TestProfiler(void)
{
    Check(P_ProfileInit(1));
    u64 capacity = P_Profile.capacity;
    Check(capacity >= 1);
    for (u64 i = 0; i < capacity; ++i) {
        P_ProfileRecord("Scope", 10, 25);
    }
    P_ProfileRecord("Dropped", 30, 40);
    Check(atomic_load(&P_Profile.count) == capacity + 1);
    Check(P_Profile.events[0].duration == 15 && P_Profile.events[0].thread == 1);

    FILE *file = tmpfile();
    Check(file != NULL);
    if (file != NULL) {
        Check(P_ProfileWriteTrace(file) == capacity);
        rewind(file);
        char text[512] = {0};
        u64 read = fread(text, 1, sizeof(text) - 1, file);
        fclose(file);
        String trace = { text, read };
        Index start = StrIndexStr(trace, S("{\"traceEvents\":["), 0);
        Check(start.exists && start.value == 0);
        Check(StrIndexStr(trace, S("\"name\":\"Scope\",\"ph\":\"X\",\"pid\":1,\"tid\":1,\"ts\":10,\"dur\":15"), 0).exists);
        Check(!StrIndexStr(trace, S("Dropped"), 0).exists);
    }
    P_ProfileRelease();
    P_ProfileRecord("AfterRelease", 0, 1);
    Check(P_Profile.events == NULL && atomic_load(&P_Profile.count) == 0);
}

// Environment variables in typed paths, in the system's own spelling, and names without a value left as they are.
function void TestExpandVariables(void)
{
    Arena arena = {0};
    String none = S("plain/path");
    Check(P_ExpandVariables(&arena, none, true).value == none.value);
#if defined(_WIN32)
    String root = P_ExpandVariables(&arena, S("%SYSTEMROOT%\\Fonts"), false);
    Check(root.length > 8 && root.value[1] == ':' && StrIsEqual(StrFrom(root, root.length - 6), S("\\Fonts")));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("%LANTERN_NO_SUCH_VARIABLE%"), true), S("%LANTERN_NO_SUCH_VARIABLE%")));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("%SYSTEMROOT"), true), S("%SYSTEMROOT")));
    String home = P_ExpandVariables(&arena, S("%USERPROFILE%"), true);
    Check(StrIsEqual(P_ExpandVariables(&arena, S("~\\a"), false), StrFormat(&arena, "%S\\a", home)));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("~/a"), false), StrFormat(&arena, "%S\\a", home)));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("~"), false), S("~")) && StrIsEqual(P_ExpandVariables(&arena, S("~"), true), home));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("~a"), true), S("~a")));
#else
    String home = StrFromCStr(getenv("HOME"));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("${HOME}/a"), false), StrFormat(&arena, "%S/a", home)));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("$HOME/a"), false), StrFormat(&arena, "%S/a", home)));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("~/a"), false), StrFormat(&arena, "%S/a", home)));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("%HOME%"), false), home));
    // A name still being typed at the end waits for the end.
    Check(StrIsEqual(P_ExpandVariables(&arena, S("$HOME"), false), S("$HOME")) && StrIsEqual(P_ExpandVariables(&arena, S("$HOME"), true), home));
    Check(StrIsEqual(P_ExpandVariables(&arena, S("$LANTERN_NO_SUCH_VARIABLE/a"), true), S("$LANTERN_NO_SUCH_VARIABLE/a")));
#endif
    ArenaRelease(&arena);
}

function P_File *TestFindFile(P_FileArray files, String name)
{
    for (u64 i = 0; i < files.header.count; ++i) {
        if (StrIsEqual(files.v[i].name, name)) return &files.v[i];
    }
    return NULL;
}

function void TestDirectoryFiles(TestFileFixture *fixture)
{
    Arena arena = {0};
    P_DirectoryResult result = P_EnumerateDirectory(&arena, fixture->path, NULL);
    Check(result.errorCode == 0 && !result.cancelled);
#if defined(_WIN32)
    Check(result.files.header.count == 8);
#elif defined(__linux__)
    Check(result.files.header.count == 10);
    P_File *broken = TestFindFile(result.files, S("broken-link"));
    Check(broken && broken->symbolicLink && !broken->metadataValid && broken->linkBroken && broken->kind == P_FileKind_Other);
    Check(TestFindFile(result.files, S("invalid-\xff.txt")) != NULL);
#endif
    for (u64 i = 0; i + 1 < CArrayCount(TestFixtureEntries); ++i) {
        TestFixtureEntry entry = TestFixtureEntries[i];
        P_File *file = TestFindFile(result.files, entry.name);
        Check(file && file->metadataValid);
        if (file) {
            Check(file->kind == (entry.directory ? P_FileKind_Directory : P_FileKind_File));
            Check(file->hidden == entry.hidden);
            if (!entry.directory) Check(file->size == entry.size);
            Check(file->modifiedTimeUnix > 0 && file->accessedTimeUnix > 0);
        }
    }
    Check(!TestFindFile(result.files, S(".")) && !TestFindFile(result.files, S("..")));
    ArenaClear(&arena);
    String emptyPath = StrFormat(&arena, "%S/Empty", fixture->path);
    result = P_EnumerateDirectory(&arena, emptyPath, NULL);
    Check(!result.errorCode && !result.cancelled && result.files.header.count == 0);
    ArenaClear(&arena);
    String missing = StrFormat(&arena, "%S/missing", fixture->path);
    result = P_EnumerateDirectory(&arena, missing, NULL);
    Check(result.errorCode && result.errorString.length && result.files.header.count == 0);
    ArenaClear(&arena);
    String regular = StrFormat(&arena, "%S/plain.txt", fixture->path);
    result = P_EnumerateDirectory(&arena, regular, NULL);
    Check(result.errorCode && result.errorString.length && result.files.header.count == 0);
    ArenaClear(&arena);
    result = P_EnumerateDirectory(&arena, S("bad\0path"), NULL);
    Check(result.errorCode && result.files.header.count == 0);
    Check(P_AbsolutePath(&arena, S("bad\0path")).length == 0);
#if defined(_WIN32)
    result = P_EnumerateDirectory(&arena, S("invalid-\xff"), NULL);
    Check(result.errorCode && result.files.header.count == 0);
    Check(P_AbsolutePath(&arena, S("invalid-\xff")).length == 0);
    // The long-path form other tools give is the plain path.
    Check(StrIsEqual(P_AbsolutePath(&arena, S("\\\\?\\C:\\Windows\\..\\")), S("C:/")));
    Check(StrIsEqual(P_AbsolutePath(&arena, S("\\\\?\\UNC\\server\\share\\x")), S("//server/share/x")));
#endif
    P_CancelToken cancel = {0};
    Check(!P_IsCancelled(&cancel));
    P_RequestCancel(&cancel);
    result = P_EnumerateDirectory(&arena, fixture->path, &cancel);
    Check(result.cancelled && !result.errorCode && result.files.header.count == 0 && !result.files.v);
    String relative = StrFormat(&arena, "%S/Folder2/../Empty/.", fixture->path);
    String absolute = P_AbsolutePath(&arena, relative);
    String expected = StrFormat(&arena, "%S/Empty", fixture->path);
    Check(StrIsEqual(absolute, expected) && !StrIndexChar(absolute, '\\', SSF_None).exists);
    Check(P_AbsolutePath(&arena, S(".")).length != 0);
    Check(P_FormatFileTime(&arena, 0).length >= 10);
    Check(P_FormatFileTime(&arena, INT64_MAX).length == 0);
    ArenaRelease(&arena);
}

typedef struct TestJobInput {
    String text;
    _Atomic u32 *started;
    atomic_bool *gate;
    u32 value;
} TestJobInput;

typedef struct TestJobResult {
    String text;
    u32 value;
    b32 cancelled;
    b32 timedOut;
} TestJobResult;

// Each lane adds its number plus one and uses its own scratch, which lanes on threads of their own give back as they end.
function void TestLane(void *user, u32 lane)
{
    Scratch scratch = GetScratch();
    StrFormat(scratch.arena, "lane %u", lane);
    ReleaseScratch(scratch);
    atomic_fetch_add((atomic_uint_fast64_t *)user, (u64)lane + 1);
}

function void TestLanes(void)
{
    atomic_uint_fast64_t sum = 0;
    P_RunLanes(4, TestLane, &sum);
    Check(atomic_load(&sum) == 10);
    // More than there can be run as many as there can.
    atomic_store(&sum, 0);
    P_RunLanes(P_MaxLanes + 4, TestLane, &sum);
    Check(atomic_load(&sum) == (u64)P_MaxLanes * (P_MaxLanes + 1) / 2);
}

function void TestJobCallback(P_Job *job)
{
    TestJobInput *input = job->input;
    if (input->started) atomic_fetch_add(input->started, 1);
    u64 start = PlatformNowMicroseconds();
    while (input->gate && !atomic_load(input->gate) && !P_IsCancelled(&job->cancelToken) && PlatformNowMicroseconds() - start < Millions(5)) {
        P__TestPause();
    }
    TestJobResult *result = ArenaPushStruct(&job->arena, TestJobResult);
    result->text = StrCopy(&job->arena, input->text);
    result->value = input->value;
    result->cancelled = P_IsCancelled(&job->cancelToken);
    result->timedOut = input->gate && !atomic_load(input->gate) && !result->cancelled;
    job->result = result;
}

function P_Job *TestCreateJob(P_JobQueue *queue, String text, u32 value, _Atomic u32 *started, atomic_bool *gate)
{
    P_Job *job = P_JobCreate(queue, TestJobCallback);
    TestJobInput *input = ArenaPushStruct(&job->arena, TestJobInput);
    *input = (TestJobInput){.text = StrCopy(&job->arena, text), .value = value, .started = started, .gate = gate};
    job->input = input;
    return job;
}

function b32 TestWaitStarted(_Atomic u32 *started, u32 target)
{
    u64 start = PlatformNowMicroseconds();
    while (atomic_load(started) < target && PlatformNowMicroseconds() - start < Millions(5)) P__TestPause();
    return atomic_load(started) >= target;
}

function P_Job *TestWaitJob(P_JobQueue *queue)
{
    u64 start = PlatformNowMicroseconds();
    P_Job *result = NULL;
    while (!(result = P_JobTakeCompleted(queue)) && PlatformNowMicroseconds() - start < Millions(5)) P__TestPause();
    return result;
}

function void TestJobs(void)
{
    Arena permanent = {0};
    P_JobQueue queue = {0};
    Check(P_JobsInit(&queue, &permanent, 1, NULL, NULL));
    if (!queue.initialized) {
        ArenaRelease(&permanent);
        return;
    }
    _Atomic u32 started = 0;
    atomic_bool gate = false;
    char source[] = "copied input";
    P_Job *job = TestCreateJob(&queue, StrFromCStr(source), 17, &started, &gate);
    P_JobSubmit(job);
    Check(TestWaitStarted(&started, 1));
    for (u64 i = 0; i + 1 < sizeof(source); ++i) source[i] = 'x';
    atomic_store(&gate, true);
    P_Job *completed = TestWaitJob(&queue);
    Check(completed == job && completed && completed->state == P_JobState_Owned);
    if (!completed) goto finish;
    if (completed) {
        TestJobResult *result = completed->result;
        Check(result && StrIsEqual(result->text, S("copied input")) && result->value == 17 && !result->timedOut);
        P_Job *other = TestCreateJob(&queue, S("other result"), 23, NULL, NULL);
        P_JobSubmit(other);
        P_Job *otherCompleted = TestWaitJob(&queue);
        Check(otherCompleted == other);
        if (otherCompleted) P_JobRelease(otherCompleted);
        Check(result && StrIsEqual(result->text, S("copied input")));
        P_JobRelease(completed);
        P_Job *reused = TestCreateJob(&queue, S("reused"), 0, NULL, NULL);
        Check(reused == completed && reused->state == P_JobState_Owned && !reused->result && !P_IsCancelled(&reused->cancelToken));
        P_JobRelease(reused);
    }
    for (u32 round = 0; round < 3; ++round) {
        for (u32 i = 0; i < 64; ++i) P_JobSubmit(TestCreateJob(&queue, S("stress"), i, NULL, NULL));
        u64 seen = 0;
        for (u32 i = 0; i < 64; ++i) {
            completed = TestWaitJob(&queue);
            Check(completed != NULL);
            if (!completed) goto finish;
            if (completed) {
                TestJobResult *result = completed->result;
                Check(result && result->value < 64 && StrIsEqual(result->text, S("stress")) && !result->cancelled);
                if (result && result->value < 64) {
                    u64 bit = UINT64_C(1) << result->value;
                    Check(!(seen & bit));
                    seen |= bit;
                }
                P_JobRelease(completed);
            }
        }
        Check(seen == UINT64_MAX && !P_JobTakeCompleted(&queue));
    }
    atomic_store(&started, 0);
    atomic_store(&gate, false);
    P_Job *blocker = TestCreateJob(&queue, S("active cancellation"), 0, &started, &gate);
    P_JobSubmit(blocker);
    Check(TestWaitStarted(&started, 1));
    for (u32 i = 0; i < 64; ++i) {
        job = TestCreateJob(&queue, S("queued cancellation"), i, &started, NULL);
        P_JobSubmit(job);
        P_RequestCancel(&job->cancelToken);
    }
    P_RequestCancel(&blocker->cancelToken);
    for (u32 i = 0; i < 65; ++i) {
        completed = TestWaitJob(&queue);
        Check(completed && P_IsCancelled(&completed->cancelToken));
        if (!completed) goto finish;
        if (completed) {
            if (completed == blocker) {
                TestJobResult *result = completed->result;
                Check(result && result->cancelled && !result->timedOut);
            } else {
                Check(!completed->result);
            }
            P_JobRelease(completed);
        }
    }
    Check(atomic_load(&started) == 1);
    atomic_store(&started, 0);
    blocker = TestCreateJob(&queue, S("shutdown cancellation"), 0, &started, &gate);
    P_JobSubmit(blocker);
    Check(TestWaitStarted(&started, 1));
    for (u32 i = 0; i < 64; ++i) P_JobSubmit(TestCreateJob(&queue, S("shutdown queued"), i, &started, NULL));
    P_Job *unsubmitted = TestCreateJob(&queue, S("shutdown owned"), 0, NULL, NULL);
    u64 start = PlatformNowMicroseconds();
    P_JobsShutdown(&queue);
    Check(!queue.initialized && atomic_load(&started) == 1 && PlatformNowMicroseconds() - start < Millions(5));
    Check(ArenaPos(&blocker->arena) == 0 && ArenaPos(&unsubmitted->arena) == 0);
finish:
    P_JobsShutdown(&queue);
    ArenaRelease(&permanent);
}

#if defined(__linux__)
// A transfer started paused on one lane, which the other lets go on once it has seen it wait.
typedef struct TestPausedTransfer {
    Arena *arena;
    String path, target;
    P_Progress progress;
    P_CancelToken *token;
    b32 failed, early;
} TestPausedTransfer;

function void TestPausedTransferLane(void *user, u32 lane)
{
    TestPausedTransfer *run = user;
    if (lane == 1) {
        run->failed = P_TransferItems(run->arena, &run->path, 1, run->target, false, &run->progress, NULL, run->token).code != 0;
        return;
    }
    u64 start = PlatformNowMicroseconds();
    while (PlatformNowMicroseconds() - start < 150000) P__TestPause();
    run->early = atomic_load(&run->progress.doneItems) != 0;
    atomic_store(&run->progress.paused, false);
}
#endif

function void TestFileOperations(TestFileFixture *fixture)
{
    Arena arena = {0};
    P_CancelToken token = {0};
    String created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("Ops"), true, &created).code && StrIsEqual(created, S("Ops")));
    String ops = Prog_JoinPath(&arena, fixture->path, S("Ops"));

    // New items take a number when their name is taken.
    Check(!P_CreateItem(&arena, ops, S("New folder"), true, &created).code && StrIsEqual(created, S("New folder")));
    Check(!P_CreateItem(&arena, ops, S("New folder"), true, &created).code && StrIsEqual(created, S("New folder (2)")));
    Check(!P_CreateItem(&arena, ops, S("New file.txt"), false, &created).code && StrIsEqual(created, S("New file.txt")));
    Check(!P_CreateItem(&arena, ops, S("New file.txt"), false, &created).code && StrIsEqual(created, S("New file (2).txt")));
    Check(P_CreateItem(&arena, ops, S("a/b"), true, &created).code && !created.length);

    // Copies never replace what is there, and folders copy with their contents.
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.txt"));
    String folder = Prog_JoinPath(&arena, fixture->path, S("Folder2"));
    Check(!P_TransferItems(&arena, &plain, 1, ops, false, NULL, NULL, &token).code);
    Check(!P_TransferItems(&arena, &plain, 1, ops, false, NULL, NULL, &token).code);
    // One stopped is a cancel, which is no failure to report.
    P_CancelToken stopped = {0};
    P_RequestCancel(&stopped);
    Check(P_FileErrorIsCancel(P_TransferItems(&arena, &plain, 1, ops, false, NULL, NULL, &stopped)) && !P_FileErrorIsCancel((P_FileError){0}));
    Check(TestHasFile(&arena, fixture, S("Ops"), S("plain.txt")) && TestHasFile(&arena, fixture, S(""), S("plain.txt")));
    Check(TestListing(&arena, fixture, S("Ops")).header.count == 6);
#if defined(__linux__)
    // A taken name can also be skipped, or replaced by the new file once it is complete; the progress counts the work.
    {
        P_Progress progress = { .policy = P_Conflict_Skip };
        Check(!P_TransferItems(&arena, &plain, 1, ops, false, &progress, NULL, &token).code && TestListing(&arena, fixture, S("Ops")).header.count == 6);
        Check(atomic_load(&progress.doneItems) == 1 && atomic_load(&progress.totalItems) == 1 && atomic_load(&progress.doneBytes) == 0);
        progress = (P_Progress){ .policy = P_Conflict_Replace };
        Check(!P_TransferItems(&arena, &plain, 1, ops, false, &progress, NULL, &token).code && TestListing(&arena, fixture, S("Ops")).header.count == 6);
        Check(atomic_load(&progress.doneItems) == 1 && atomic_load(&progress.doneBytes) == atomic_load(&progress.totalBytes));
        // It names the file it copied last, under the source's name rather than the free one it was copied to first.
        Check(StrIsEqual(Prog_TransferName(&arena, &progress), S("plain.txt")) && !(atomic_load(&progress.nameVersion) & 1));
        // A file is written under a hidden name, and the one an earlier copy cut off left is kept.
        Check(!P_CreateItem(&arena, fixture->path, S("Parts"), true, &created).code);
        String parts = Prog_JoinPath(&arena, fixture->path, S("Parts")), leftover = Prog_JoinPath(&arena, parts, S(".plain.txt.part")), contents = {0};
        Check(!P_WriteFile(&arena, leftover, S("cut off")).code);
        Check(!P_TransferItems(&arena, &plain, 1, parts, false, NULL, NULL, &token).code && TestHasFile(&arena, fixture, S("Parts"), S("plain.txt")));
        Check(P_ReadFile(&arena, leftover, &contents) && StrIsEqual(contents, S("cut off")) && TestListing(&arena, fixture, S("Parts")).header.count == 2);
        // A paused transfer starts nothing until it is let go on.
        TestPausedTransfer run = { .arena = &arena, .path = plain, .target = parts, .token = &token };
        atomic_store(&run.progress.policy, P_Conflict_KeepBoth);
        atomic_store(&run.progress.paused, true);
        P_RunLanes(2, TestPausedTransferLane, &run);
        Check(!run.early && !run.failed && atomic_load(&run.progress.doneItems) == 1 && TestListing(&arena, fixture, S("Parts")).header.count == 3);
        // A file too big for another file system fails before anything is written, as /dev/shm is its own.
        char shmDir[] = "/dev/shm/lantern-tests-XXXXXX";
        struct statvfs shm;
        struct stat here, there;
        if (statvfs("/dev/shm", &shm) == 0 && mkdtemp(shmDir)) {
            String huge = Prog_JoinPath(&arena, parts, S("huge.bin"));
            Check(!P_WriteFile(&arena, huge, S("")).code && truncate(P__TestNativePath(&arena, fixture, S("Parts/huge.bin")), (off_t)(shm.f_blocks * shm.f_frsize + Megabytes(64))) == 0);
            if (stat(shmDir, &there) == 0 && stat(P__TestNativePath(&arena, fixture, S("Parts")), &here) == 0 && here.st_dev != there.st_dev) {
                u64 start = PlatformNowMicroseconds();
                Check(P_TransferItems(&arena, &huge, 1, StrFromCStr(shmDir), false, NULL, NULL, &token).code == ENOSPC && PlatformNowMicroseconds() - start < 1000000);
            }
            Check(rmdir(shmDir) == 0);
        }
        TestRemoveTree(&arena, fixture, S("Parts"));
    }
#endif
    Check(!P_TransferItems(&arena, &folder, 1, ops, false, NULL, NULL, &token).code);
    Check(TestHasFile(&arena, fixture, S("Ops/Folder2"), S("inside.txt")) && TestHasFile(&arena, fixture, S("Folder2"), S("inside.txt")));

    // A folder never goes inside itself.
    String copy = Prog_JoinPath(&arena, ops, S("Folder2"));
    Check(P_TransferItems(&arena, &copy, 1, copy, false, NULL, NULL, &token).code);
    Check(P_TransferItems(&arena, &copy, 1, Prog_JoinPath(&arena, copy, S("deeper")), true, NULL, NULL, &token).code);
    Check(TestListing(&arena, fixture, S("Ops/Folder2")).header.count == 1);

    // Moves take the item out of its folder; a move into its own folder does nothing.
    String moving = Prog_JoinPath(&arena, ops, S("plain.txt"));
    String target = Prog_JoinPath(&arena, ops, S("New folder"));
    Check(!P_TransferItems(&arena, &moving, 1, ops, true, NULL, NULL, &token).code && TestHasFile(&arena, fixture, S("Ops"), S("plain.txt")));
    Check(!P_TransferItems(&arena, &moving, 1, target, true, NULL, NULL, &token).code);
    Check(TestHasFile(&arena, fixture, S("Ops/New folder"), S("plain.txt")) && !TestHasFile(&arena, fixture, S("Ops"), S("plain.txt")));
    String cancelled = Prog_JoinPath(&arena, ops, S("New file.txt"));
    P_RequestCancel(&token);
    Check(P_TransferItems(&arena, &cancelled, 1, target, false, NULL, NULL, &token).code && !TestHasFile(&arena, fixture, S("Ops/New folder"), S("New file.txt")));
    token = (P_CancelToken){0};

#if defined(__linux__)
    // The trash test uses a trash inside the fixture, never the real one.
    const char *previous = getenv("XDG_DATA_HOME");
    String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
    String data = Prog_JoinPath(&arena, ops, S("data"));
    setenv("XDG_DATA_HOME", P__FilePathCString(&arena, data), 1);
    String trashed = Prog_JoinPath(&arena, ops, S("New file (2).txt"));
    Check(!P_TrashItems(&arena, &trashed, 1).code);
    if (saved.length) setenv("XDG_DATA_HOME", P__FilePathCString(&arena, saved), 1);
    else unsetenv("XDG_DATA_HOME");
    Check(!TestHasFile(&arena, fixture, S("Ops"), S("New file (2).txt")) && TestHasFile(&arena, fixture, S("Ops/data/Trash/files"), S("New file (2).txt")));
    Check(TestHasFile(&arena, fixture, S("Ops/data/Trash/info"), S("New file (2).txt.trashinfo")));

    // File lists travel as file:// URIs, percent-encoded; GNOME's first line says whether they were cut.
    Check(StrIsEqual(P__FileUri(&arena, S("/tmp/a b%.txt")), S("file:///tmp/a%20b%25.txt")));
    Check(StrIsEqual(P__FilePathFromUri(&arena, S("file:///tmp/a%20b%25.txt")), S("/tmp/a b%.txt")));
    Check(StrIsEqual(P__FilePathFromUri(&arena, S("file://localhost/x")), S("/x")) && !P__FilePathFromUri(&arena, S("file://host/x")).length);
    Check(!P__FilePathFromUri(&arena, S("https://x/y")).length && !P__FilePathFromUri(&arena, S("file:///a%00b")).length);
    ArrayStr parsed = {0};
    b32 parsedCut = false;
    P__ParseFileList(&arena, S("cut\nfile:///one\nfile:///two%20x"), true, &parsed, &parsedCut);
    Check(parsedCut && parsed.header.count == 2 && StrIsEqual(parsed.v[1], S("/two x")));
    P__ParseFileList(&arena, S("# comment\r\nfile:///one\r\n"), false, &parsed, &parsedCut);
    Check(!parsedCut && parsed.header.count == 1 && StrIsEqual(parsed.v[0], S("/one")));

    // Links copy as links.
    String link = Prog_JoinPath(&arena, fixture->path, S("broken-link"));
    Check(!P_TransferItems(&arena, &link, 1, ops, false, NULL, NULL, &token).code && TestHasFile(&arena, fixture, S("Ops"), S("broken-link")));
#endif

    TestRemoveTree(&arena, fixture, S("Ops"));
    Check(!TestHasFile(&arena, fixture, S(""), S("Ops")));
    ArenaRelease(&arena);
}

// A part of a file read, and a file's size.
function void TestFileParts(TestFileFixture *fixture)
{
    Arena arena = {0};
    String plain = Prog_JoinPath(&arena, fixture->path, S("plain.bin"));
    Check(!P_WriteFile(&arena, plain, S("\x01\x02")).code);
    String part = {0};
    Check(P_ReadFileAt(&arena, plain, 1, 8, &part) && StrIsEqual(part, S("\x02")));
    u64 plainSize = 0;
    Check(P_FileSize(plain, &plainSize) && plainSize == 2 && !P_FileSize(fixture->path, &plainSize) && !P_FileSize(Prog_JoinPath(&arena, fixture->path, S("missing.bin")), &plainSize));
    Check(P__TestRemovePath(fixture, S("plain.bin"), false));
    ArenaRelease(&arena);
}

// A zip whose entry is encrypted lists as locked, and only its password opens it; once given, the entry comes out with it. Written
// with AES, whose check a wrong password passes once in 65536 tries, where the old zip encryption's passes once in 256.
function void TestLockedZip(TestFileFixture *fixture)
{
    Arena arena = {0};
    P__LoadArchive();
    P__Archive *a = &P__archive;
    i32 (*setPassphrase)(void *, const char *) = NULL;
    *(void **)&setPassphrase = P__ArchiveSymbol("archive_write_set_passphrase");
    String locked = Prog_JoinPath(&arena, fixture->path, S("locked.zip")), content = S("behind a password");
    const void *native = P__ArchiveNativePath(&arena, locked);
    void *writer = setPassphrase && a->writable ? a->writeNew() : NULL, *entry = NULL;
    b32 written = writer && a->writeFormat(writer, P__ArchiveZip) == 0 && a->writeOptions(writer, "zip:encryption=aes256") == 0 &&
                  setPassphrase(writer, "secret") == 0 && a->writeOpen(writer, native) == 0 && (entry = a->entryNew()) != NULL;
    if (written) {
        a->entrySetPath(entry, "inside.txt");
        a->entrySetFiletype(entry, 0100000);
        a->entrySetPerm(entry, 0644);
        a->entrySetSize(entry, (i64)content.length);
        written = a->writeHeader(writer, entry) == 0 && a->writeData(writer, content.value, content.length) == (i64)content.length;
        a->entryFree(entry);
    }
    if (writer) {
        written = a->writeClose(writer) == 0 && written;
        a->writeFree(writer);
    }
    // Only where libarchive was built with the means to encrypt, as Windows' is.
#if defined(_WIN32)
    Check(written);
#endif
    if (written) {
        P_DirectoryResult listed = P_EnumerateArchive(&arena, locked, (String){0}, NULL);
        Check(listed.locked && listed.files.header.count == 1 && !P_ArchiveHasPassword(locked));
        Check(!P_ArchiveCheckPassword(locked, S("wrong"), NULL) && P_ArchiveCheckPassword(locked, S("secret"), NULL));
        String name = S("inside.txt"), out = Prog_JoinPath(&arena, fixture->path, name), read = {0};
        P_FileError failed = P_ExtractArchive(&arena, locked, (String){0}, &name, 1, fixture->path, NULL, NULL);
        Check(failed.code && StrIndexStr(failed.message, S("password"), 0).exists && !P_PathExists(out));
        P_ArchiveSetPassword(locked, S("secret"));
        Check(P_ArchiveHasPassword(locked) && !P_ExtractArchive(&arena, locked, (String){0}, &name, 1, fixture->path, NULL, NULL).code);
        Check(P_ReadFile(&arena, out, &read) && StrIsEqual(read, content));
        Check(P__TestRemovePath(fixture, name, false));
    }
    if (P_PathExists(locked)) Check(P__TestRemovePath(fixture, S("locked.zip"), false));
    ArenaRelease(&arena);
}

// An image file is read at its own size or shrunk to fit, and a text file is not taken for a picture.
function void TestPictures(TestFileFixture *fixture)
{
    Arena arena = {0};
    local_persist const u8 picture[] = "\x89\x50\x4E\x47\x0D\x0A\x1A\x0A\x00\x00\x00\x0D\x49\x48\x44\x52\x00\x00\x00\x03\x00\x00\x00\x02\x08\x06\x00\x00\x00\x9D\x74\x66\x1A\x00\x00\x00\x11\x49\x44\x41\x54\x78\x9C\x63\xF8\xCF\xC0\xF0\x1F\x86\x19\x90\x39\x00\x9B\x7E\x0B\xF5\x72\xB0\xB9\x3C\x00\x00\x00\x00\x49\x45\x4E\x44\xAE\x42\x60\x82";
    String path = Prog_JoinPath(&arena, fixture->path, S("red.png"));
    Check(!P_WriteFile(&arena, path, StrMake((const char *)picture, sizeof(picture) - 1)).code);
    P_Image image = {0};
    i32 width = 0, height = 0;
    Check(P_LoadImageFile(&arena, path, 4096, &image, &width, &height) && width == 3 && height == 2 && image.width == 3 && image.pixels[0] == 0xFF0000FFu);
    Check(P_LoadImageFile(&arena, path, 2, &image, &width, &height) && width == 3 && image.width == 2);
    Check(!P_LoadImageFile(&arena, Prog_JoinPath(&arena, fixture->path, S("plain.txt")), 4096, &image, &width, &height));
    Check(P__TestRemovePath(fixture, S("red.png"), false));
    // An SVG is drawn to the side asked whatever its own size, which is kept; one that draws nothing fails.
    String svg = Prog_JoinPath(&arena, fixture->path, S("Drawing.SVG"));
    Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"10\"><rect width=\"20\" height=\"10\" fill=\"#f00\"/></svg>")).code);
    Check(P_LoadImageFile(&arena, svg, 400, &image, &width, &height) && width == 20 && height == 10 && image.width == 400 && image.height == 200);
    Check(image.pixels[100 * 400 + 200] == 0xFF0000FFu);
    Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"20\" height=\"10\"/>")).code);
    Check(!P_LoadImageFile(&arena, svg, 400, &image, &width, &height));
    Check(!P_WriteFile(&arena, svg, S("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1e12\" height=\"1e999\"><rect width=\"20\" height=\"10\"/></svg>")).code);
    Check(!P_LoadImageFile(&arena, svg, 400, &image, &width, &height));
    Check(P__TestRemovePath(fixture, S("Drawing.SVG"), false));
    // Dashes along a line of 1e10 pixels, or too short to be seen, end, with those in the drawing drawn wherever the line starts.
    Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M0 5H1e10\" stroke=\"#f00\" stroke-width=\"4\" stroke-dasharray=\"8 2\"/></svg>"), 20, NULL, &image, &width, &height));
    Check(image.pixels[5 * 20 + 4] == 0xFF0000FFu && !(image.pixels[5 * 20 + 9] >> 24) && image.pixels[5 * 20 + 14] == 0xFF0000FFu);
    Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M-10000 5H1e10\" stroke=\"#f00\" stroke-width=\"4\" stroke-dasharray=\"8 2\"/></svg>"), 20, NULL, &image, &width, &height));
    u32 dashed = 0;
    for (u32 x = 0; x < 20; ++x) dashed += image.pixels[5 * 20 + x] >> 24;
    Check(dashed > 15 * 255 && dashed < 17 * 255);
    P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><path d=\"M0 5H1e6\" stroke=\"#f00\" stroke-dasharray=\"1e-3 1e-3\"/></svg>"), 20, NULL, &image, &width, &height);
    // Numbers past what the drawing's fixed point holds are drawn as far as it does, or not at all.
    String huge[] = {
        S("<svg width=\"20\" height=\"10\"><path d=\"M0 5L9 1L5 9z\" stroke=\"#f00\" stroke-width=\"1e30\" stroke-linejoin=\"round\" stroke-linecap=\"round\"/></svg>"),
        S("<svg width=\"20\" height=\"10\"><path d=\"M0 0A1e30 1e30 0 0 1 9 9A1e-30 1e30 40 1 0 1e30 3\" stroke=\"#f00\"/></svg>"),
        S("<svg width=\"20\" height=\"10\"><path d=\"M-1e30 -1e30L1e30 9L3 1e30z\" fill=\"#f00\"/></svg>"),
    };
    for (u32 i = 0; i < CArrayCount(huge); ++i) P__DecodeSvg(&arena, huge[i], 20, NULL, &image, &width, &height);
    Check(!P__DecodeSvg(&arena, S("<svg width=\"1e-38\" height=\"1e-38\"><rect width=\"20\" height=\"10\"/></svg>"), 4096, NULL, &image, &width, &height));
    // What a clip path leaves: by the drawing's units, by the box of a group, and by a clip path of the clip path's own.
    String clipped[] = {
        S("<svg width=\"20\" height=\"10\"><clipPath id=\"c\"><rect width=\"10\" height=\"10\"/></clipPath><rect width=\"20\" height=\"10\" fill=\"#f00\" clip-path=\"url(#c)\"/></svg>"),
        S("<svg width=\"20\" height=\"10\"><clipPath id=\"c\" clipPathUnits=\"objectBoundingBox\"><rect width=\".5\" height=\"1\"/></clipPath><g clip-path=\"url('#c')\"><rect width=\"12\" height=\"10\" fill=\"#f00\"/><rect x=\"12\" width=\"8\" height=\"10\"/></g></svg>"),
        S("<svg width=\"20\" height=\"10\"><clipPath id=\"d\"><path d=\"M0 0h10v10h-10z\"/></clipPath><clipPath id=\"c\" clip-path=\"url(#d)\"><path d=\"M0 0h4v10h-4zM4 0h16v10h-16z\"/></clipPath><path d=\"M0 0h20v10h-20z\" fill=\"#f00\" clip-path=\"url(#c)\"/></svg>"),
    };
    for (u32 i = 0; i < CArrayCount(clipped); ++i) {
        Check(P__DecodeSvg(&arena, clipped[i], 20, NULL, &image, &width, &height) && image.width == 20 && image.height == 10);
        Check(image.pixels[5 * 20 + 2] == 0xFF0000FFu && image.pixels[5 * 20 + 9] == 0xFF0000FFu && !(image.pixels[5 * 20 + 10] >> 24) && !(image.pixels[5 * 20 + 18] >> 24));
    }
    // A style element's rules win over a shape's own attributes, the closer ones over the wider, and its style attribute over them all but what is marked important;
    // those of a medium or of kinds not read are passed over, and so are the instructions programs leave ahead of the drawing.
    Check(P__DecodeSvg(&arena, S("<?xml version=\"1.0\"?><?xml-stylesheet href=\"a.css\"?><svg width=\"20\" height=\"10\"><style><![CDATA[/* { */ rect, .none { fill: #00f } .a{-x-y:1;fill:#f00}"
                                 "@media print { .a { fill: #0f0 } } g > rect { fill: #0f0 } #b { fill: #0f0 } #c { fill: #0f0 !important }]]></style><rect class=\"z a\" width=\"5\" height=\"10\" fill=\"#0f0\"/>"
                                 "<rect x=\"5\" width=\"5\" height=\"10\" fill=\"#0f0\"/><rect id=\"b\" class=\"a\" x=\"10\" width=\"5\" height=\"10\"/><rect class=\"a\" style=\"fill:#fff\" fill=\"#0f0\" x=\"15\" width=\"3\" height=\"10\"/><rect id=\"c\" style=\"fill:#fff\" x=\"18\" width=\"2\" height=\"10\"/></svg>"),
                       20, NULL, &image, &width, &height));
    Check(image.pixels[2] == 0xFF0000FFu && image.pixels[7] == 0xFFFF0000u && image.pixels[12] == 0xFF00FF00u && image.pixels[17] == 0xFFFFFFFFu && image.pixels[19] == 0xFF00FF00u);
    // Two stops of a gradient at one place change its color at once.
    Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><linearGradient id=\"g\"><stop stop-color=\"#f00\"/><stop offset=\".5\" stop-color=\"#f00\"/><stop offset=\".5\" stop-color=\"#00f\"/>"
                                 "<stop offset=\"1\" stop-color=\"#00f\"/></linearGradient><rect width=\"20\" height=\"10\" fill=\"url(#g)\"/></svg>"), 20, NULL, &image, &width, &height));
    Check(image.pixels[8] == 0xFF0000FFu && image.pixels[11] == 0xFFFF0000u);
    // A picture within a drawing is drawn when it carries its bytes, and no other.
    Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><image width=\"10\" height=\"10\" href=\"data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAADUlEQVR42mP8z8BQDwAEhQGAhKmM"
                                 "IQAAAABJRU5ErkJggg==\"/></svg>"), 20, NULL, &image, &width, &height));
    Check(image.pixels[5 * 20 + 5] == 0x7F0000FFu && !(image.pixels[5 * 20 + 15] >> 24));
    Check(!P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><image width=\"10\" height=\"10\" href=\"red.png\"/></svg>"), 20, NULL, &image, &width, &height));
    // Uses within what they use, and groups too deep to be drawn, end.
    Check(P__DecodeSvg(&arena, S("<svg width=\"20\" height=\"10\"><g id=\"a\"><rect width=\"5\" height=\"10\"/><use href=\"#b\"/></g><g id=\"b\"><use href=\"#a\" x=\"5\"/></g></svg>"), 20, NULL, &image, &width, &height));
    Check((image.pixels[2] >> 24) == 255 && (image.pixels[7] >> 24) == 255 && !(image.pixels[12] >> 24));
    {
        String start = S("<svg width=\"20\" height=\"10\"><rect width=\"5\" height=\"10\"/>"), group = S("<g transform=\"translate(0)\">");
        u32 groups = 20000;
        char *deep = ArenaPushArrayNoZero(&arena, start.length + groups * group.length, char);
        MemCopy(deep, start.value, start.length);
        for (u32 i = 0; i < groups; ++i) MemCopy(deep + start.length + i * group.length, group.value, group.length);
        P__DecodeSvg(&arena, StrMake(deep, start.length + groups * group.length), 20, NULL, &image, &width, &height);
    }
#if defined(_WIN32)
    // A PDF is its first page, the longer side fitted: a 200 x 100 point page with a red square, on white.
    String pdf = Prog_JoinPath(&arena, fixture->path, S("square.pdf"));
    Check(!P_WriteFile(&arena, pdf, S("%PDF-1.4\n1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n"
                                      "3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 200 100] /Contents 4 0 R >>\nendobj\n"
                                      "4 0 obj\n<< /Length 25 >>\nstream\n1 0 0 rg 20 20 60 60 re f\nendstream\nendobj\n"
                                      "xref\n0 5\n0000000000 65535 f \n0000000009 00000 n \n0000000058 00000 n \n0000000115 00000 n \n0000000202 00000 n \n"
                                      "trailer\n<< /Size 5 /Root 1 0 R >>\nstartxref\n277\n%%EOF\n")).code);
    Check(P_LoadImageFile(&arena, pdf, 400, &image, &width, &height) && image.width == 400 && image.height == 200);
    Check(image.width == 400 && image.pixels[0] == 0xFFFFFFFFu && image.pixels[100 * 400 + 100] == 0xFF0000FFu);
    Check(P__TestRemovePath(fixture, S("square.pdf"), false));
#endif
    ArenaRelease(&arena);
}

// A file has one name until a hard link gives it another, which both then count.
function void TestLinkCount(TestFileFixture *fixture)
{
    Arena arena = {0};
    String named = Prog_JoinPath(&arena, fixture->path, S("named.txt")), second = Prog_JoinPath(&arena, fixture->path, S("second.txt"));
    Check(!P_WriteFile(&arena, named, S("x")).code && P_FileLinkCount(named) == 1);
#if defined(_WIN32)
    Check(CreateHardLinkW(P__FilePathWide(&arena, second), P__FilePathWide(&arena, named), NULL));
#else
    Check(link(P__FilePathCString(&arena, named), P__FilePathCString(&arena, second)) == 0);
#endif
    Check(P_FileLinkCount(named) == 2 && P_FileLinkCount(second) == 2);
    Check(P__TestRemovePath(fixture, S("second.txt"), false) && P_FileLinkCount(named) == 1);
    Check(P__TestRemovePath(fixture, S("named.txt"), false) && P_FileLinkCount(named) == 0);
    ArenaRelease(&arena);
}

// Encrypted 7z archives, made here with 7-Zip, which reads them for libarchive: one whose names are encrypted too, which lists nothing
// without the password, and one whose names show. Each asks for its password, takes only the right one, then lists and takes out. Without
// 7-Zip installed there is nothing to test.
function void TestEncryptedSevenZip(TestFileFixture *fixture)
{
    Arena arena = {0};
    // A command reads what it is handed on its standard input.
#if defined(_WIN32)
    String echo[] = { S("findstr"), S("^") };
#else
    String echo[] = { S("cat") };
#endif
    String echoed = {0};
    Check(P_RunCommandInput(&arena, fixture->path, echo, CArrayCount(echo), S("given line\n"), 10000, &echoed, NULL) && StrIndexStr(echoed, S("given line"), SSF_None).exists);
    String program = P__SevenZipProgram(&arena), output = {0};
    if (!program.length) {
        ArenaRelease(&arena);
        return;
    }
    String plain = Prog_JoinPath(&arena, fixture->path, S("secret.txt"));
    Check(!P_WriteFile(&arena, plain, S("hidden words")).code);
    String names[] = { S("headers.7z"), S("content.7z") };
    for (u32 n = 0; n < CArrayCount(names); ++n) {
        String archive = Prog_JoinPath(&arena, fixture->path, names[n]);
        String make[] = { program, S("a"), S("-psecret"), n == 0 ? S("-mhe=on") : S("-mhe=off"), S("--"), archive, plain };
        Check(P_RunCommand(&arena, fixture->path, make, CArrayCount(make), 30000, &output, false));
        P_DirectoryResult locked = P_EnumerateArchive(&arena, archive, (String){0}, NULL);
        Check(locked.locked && locked.files.header.count == n);
        Check(!P_ArchiveCheckPassword(archive, S("wrong"), NULL) && P_ArchiveCheckPassword(archive, S("secret"), NULL));
        P_ArchiveSetPassword(archive, S("secret"));
        P_DirectoryResult listed = P_EnumerateArchive(&arena, archive, (String){0}, NULL);
        Check(!listed.errorCode && listed.files.header.count == 1 && StrIsEqual(listed.files.v[0].name, S("secret.txt")) && listed.files.v[0].size == 12);
        String made = {0}, name = S("secret.txt"), contents = {0};
        Check(!P_CreateItem(&arena, fixture->path, S("Opened"), true, &made).code);
        String into = Prog_JoinPath(&arena, fixture->path, made);
        Check(!P_ExtractArchive(&arena, archive, (String){0}, &name, 1, into, NULL, NULL).code);
        Check(P_ReadFile(&arena, Prog_JoinPath(&arena, into, S("secret.txt")), &contents) && StrIsEqual(contents, S("hidden words")));
        Check(P_EnumerateDirectory(&arena, into, NULL).files.header.count == 1);
        Check(P__TestRemovePath(fixture, StrFormat(&arena, "%S/secret.txt", made), false) && P__TestRemovePath(fixture, made, true));
        Check(P__TestRemovePath(fixture, names[n], false));
    }
    Check(P__TestRemovePath(fixture, S("secret.txt"), false));
    ArenaRelease(&arena);
}

// The system's context menus: Explorer's on Windows, and Lantern's own, from the desktop entries, on Linux.
function void TestContextMenus(TestFileFixture *fixture)
{
    Arena arena = {0};
    // Menus are built and read here; only New > Folder is invoked, in the test's own folder.
    String names[] = { S("plain.txt") };
    P_ContextMenu menu = {0};
    b32 opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
    Check(opened && menu.rootCount && menu.rootCount <= menu.count);
    b32 hasOpen = false;
    for (u32 i = 0; opened && i < menu.count; ++i) {
        const P_MenuItem *item = &menu.items[i];
        Check(!item->childCount || item->firstChild + item->childCount <= menu.count);
        hasOpen |= StrIsEqual(item->verb, S("open"));
    }
    Check(hasOpen);
    P_ContextMenuClose(&menu);
    Check(menu.items == NULL && menu.native == NULL);
#if defined(_WIN32)
    // A menu prepared is built on the menu thread a moment later, and the open with the same arguments takes it, its items copied out of the menu thread's arena.
    P_ContextMenuPrepare(fixture->path, names, 1);
    u64 start = PlatformNowMicroseconds();
    b32 ready = false;
    while (!ready && PlatformNowMicroseconds() - start < Millions(10)) {
        AcquireSRWLockExclusive(&P__menus.lock);
        ready = P__menus.readySerial && P__menus.readySerial == P__menus.wantSerial;
        ReleaseSRWLockExclusive(&P__menus.lock);
        if (!ready) Sleep(10);
    }
    Check(ready);
    opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
    Check(opened && menu.rootCount && !P__menus.readySerial && !P__menus.ready.native);
    P_ContextMenuClose(&menu);
    // Taken, the same arguments are wanted again.
    u64 wanted = P__menus.wantSerial;
    P_ContextMenuPrepare(fixture->path, names, 1);
    Check(P__menus.wantSerial == wanted + 1);
    opened = P_ContextMenuOpen(&arena, fixture->path, NULL, 0, &menu);
    Check(opened && menu.rootCount);
    // Its New > Folder, run on the menu thread, makes a folder here, which is taken away again.
    u32 newFolder = 0;
    for (u32 i = 0; opened && i < menu.count; ++i) if (StrIsEqual(menu.items[i].verb, S("newfolder"))) newFolder = menu.items[i].id;
    P_FileArray before = P_EnumerateDirectory(&arena, fixture->path, NULL).files, after = before;
    Check(newFolder && !P_ContextMenuInvoke(&arena, &menu, newFolder).code);
    for (u64 start = PlatformNowMicroseconds(); after.header.count == before.header.count && PlatformNowMicroseconds() - start < Millions(5); Sleep(10)) {
        after = P_EnumerateDirectory(&arena, fixture->path, NULL).files;
    }
    Check(after.header.count == before.header.count + 1);
    for (u64 i = 0; i < after.header.count; ++i) {
        b32 seen = false;
        for (u64 j = 0; j < before.header.count && !seen; ++j) seen = StrIsEqual(after.v[i].name, before.v[j].name);
        if (!seen) Check(after.v[i].kind == P_FileKind_Directory && P__TestRemovePath(fixture, after.v[i].name, true));
    }
    P_ContextMenuClose(&menu);
    // The handler that leaves a thread behind each time it is made is not made again while no menu holds it.
    for (u32 i = 0; i < 6; ++i) {
        opened = P_ContextMenuOpen(&arena, fixture->path, names, 1, &menu);
        Check(opened && menu.rootCount);
        P_ContextMenuClose(&menu);
    }
    Check(!P__handlers.kept[2]);
    // A drive named by its path gets its own menu, with Properties, instead of its root's background.
    String drive = P_TrashFolder(&arena);
    drive.length = 3;
    opened = P_ContextMenuOpen(&arena, (String){0}, &drive, 1, &menu);
    b32 hasProperties = false;
    for (u32 i = 0; opened && i < menu.count; ++i) hasProperties |= StrIsEqual(menu.items[i].verb, S("properties"));
    Check(opened && hasProperties);
    P_ContextMenuClose(&menu);
#else
    // The trash's own menu only opens it, as the Recycle Bin's does; the program adds emptying it.
    String trash = P_TrashFolder(&arena);
    opened = P_ContextMenuOpen(&arena, (String){0}, &trash, 1, &menu);
    Check(opened && menu.count == 1 && StrIsEqual(menu.items[0].verb, S("open")));
    P_ContextMenuClose(&menu);
    // What is in it is only deleted for good, and its background offers nothing to paste or make; the program adds putting things back.
    opened = P_ContextMenuOpen(&arena, StrFormat(&arena, "%S/files", trash), names, 1, &menu);
    Check(opened && menu.count == 1 && menu.items[0].action == P_MenuAction_Delete);
    P_ContextMenuClose(&menu);
    opened = P_ContextMenuOpen(&arena, trash, NULL, 0, &menu);
    Check(opened && menu.count == 0);
    P_ContextMenuClose(&menu);
#endif
    ArenaRelease(&arena);
}

// A bin's records read back as its items, with their own names, where they came from and when they went; a bin built in the fixture stands in
// for the real one, which the tests leave alone.
function void TestTrash(TestFileFixture *fixture)
{
    Arena arena = {0};
    String bin = Prog_JoinPath(&arena, fixture->path, S("Bin"));
    Check(P__TestMakeDirectory(fixture, S("Bin")));
#if defined(_WIN32)
    // A $I record of version 2: the size, the deletion time, then the path's length and the path in UTF-16.
    Check(P__TestMakeDirectory(fixture, S("Bin/S-1")));
    local_persist const wchar original[] = L"C:\\Old\\note.txt";
    u8 record[28 + sizeof(original)] = {0};
    i64 version = 2, size = 5, deleted = 116444736000000000LL + 10000000LL * 1000;
    u32 units = (u32)CArrayCount(original);
    MemCopy(record, &version, 8);
    MemCopy(record + 8, &size, 8);
    MemCopy(record + 16, &deleted, 8);
    MemCopy(record + 24, &units, 4);
    MemCopy(record + 28, original, sizeof(original));
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, bin, S("S-1/$IAB12.txt")), StrMake((const char *)record, sizeof(record))).code);
    Check(P__TestWriteFile(fixture, S("Bin/S-1/$RAB12.txt"), 5, false));
    P_ArrayTrashed items = P_ListTrash(&arena, bin, NULL);
    Check(items.header.count == 1 && items.header.count && StrIsEqual(items.v[0].name, S("note.txt")) && StrIsEqual(items.v[0].original, S("C:/Old")));
    Check(items.header.count && items.v[0].deletedTimeUnix == 1000 && TestEndsWith(items.v[0].file.name, S("/$RAB12.txt")));
    Check(P__TestRemovePath(fixture, S("Bin/S-1/$IAB12.txt"), false) && P__TestRemovePath(fixture, S("Bin/S-1/$RAB12.txt"), false));
    // Restoring puts an item back where its record says, making its folder, and drops the record; one whose place is taken stays.
    String back = P_NativePath(&arena, Prog_JoinPath(&arena, fixture->path, S("Gone/note.txt")));
    for (u32 pass = 0; pass < 2; ++pass) {
        wchar *wide = P__FilePathWide(&arena, back);
        u64 length = 0;
        while (wide[length]) ++length;
        u32 count = (u32)length + 1;
        u8 *again = ArenaPushArray(&arena, 28 + count * 2, u8);
        MemCopy(again, &version, 8);
        MemCopy(again + 8, &size, 8);
        MemCopy(again + 16, &deleted, 8);
        MemCopy(again + 24, &count, 4);
        MemCopy(again + 28, wide, count * 2);
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, bin, S("S-1/$ICD34.txt")), StrMake((const char *)again, 28 + count * 2)).code);
        Check(P__TestWriteFile(fixture, S("Bin/S-1/$RCD34.txt"), 5, false));
        P_FileError restored = P_RestoreTrash(&arena, bin, NULL, 0);
        Check(pass == 0 ? !restored.code && TestHasFile(&arena, fixture, S("Gone"), S("note.txt")) && !TestHasFile(&arena, fixture, S("Bin/S-1"), S("$ICD34.txt"))
                        : restored.code && TestHasFile(&arena, fixture, S("Bin/S-1"), S("$RCD34.txt")));
    }
    Check(P__TestRemovePath(fixture, S("Bin/S-1/$ICD34.txt"), false) && P__TestRemovePath(fixture, S("Bin/S-1/$RCD34.txt"), false) && P__TestRemovePath(fixture, S("Bin/S-1"), true));
    Check(P__TestRemovePath(fixture, S("Gone/note.txt"), false) && P__TestRemovePath(fixture, S("Gone"), true));
    Check(P_IsTrashFolder(S("D:/$RECYCLE.BIN/")) && !P_IsTrashFolder(S("D:/Recycle")));
    // An item goes to its own drive's bin, and one of a letter without a bin to the system drive's.
    for (char letter = 'A'; letter <= 'Z'; ++letter) {
        String own = StrFormat(&arena, "%c:/$Recycle.Bin", letter);
        Check(StrIsEqual(P_TrashFolderOf(&arena, StrFormat(&arena, "%c:/Folder/note.txt", letter)), P_PathExists(own) ? own : P_TrashFolder(&arena)));
    }
#elif defined(__linux__)
    Check(P__TestMakeDirectory(fixture, S("Bin/files")) && P__TestMakeDirectory(fixture, S("Bin/info")));
    Check(P__TestWriteFile(fixture, S("Bin/files/note.txt"), 5, false));
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, bin, S("info/note.txt.trashinfo")), S("[Trash Info]\nPath=/Old%20Folder/note.txt\nDeletionDate=2026-01-02T03:04:05\n")).code);
    P_ArrayTrashed items = P_ListTrash(&arena, bin, NULL);
    Check(items.header.count == 1 && items.header.count && StrIsEqual(items.v[0].name, S("note.txt")) && StrIsEqual(items.v[0].original, S("/Old Folder")));
    Check(items.header.count && items.v[0].deletedTimeUnix > 0 && TestEndsWith(items.v[0].file.name, S("/files/note.txt")));
    Check(P__TestRemovePath(fixture, S("Bin/files/note.txt"), false) && P__TestRemovePath(fixture, S("Bin/info/note.txt.trashinfo"), false));
    // Restoring puts an item back where its info says, making its folder, and drops the info; one whose place is taken stays.
    String back = Prog_JoinPath(&arena, fixture->path, S("Gone/note.txt"));
    for (u32 pass = 0; pass < 2; ++pass) {
        Check(P__TestWriteFile(fixture, S("Bin/files/note.txt"), 5, false));
        Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, bin, S("info/note.txt.trashinfo")), StrFormat(&arena, "[Trash Info]\nPath=%S\nDeletionDate=2026-01-02T03:04:05\n", back)).code);
        P_FileError restored = P_RestoreTrash(&arena, bin, NULL, 0);
        Check(pass == 0 ? !restored.code && TestHasFile(&arena, fixture, S("Gone"), S("note.txt")) && !TestHasFile(&arena, fixture, S("Bin/info"), S("note.txt.trashinfo"))
                        : restored.code && TestHasFile(&arena, fixture, S("Bin/files"), S("note.txt")));
    }
    Check(P__TestRemovePath(fixture, S("Bin/files/note.txt"), false) && P__TestRemovePath(fixture, S("Bin/info/note.txt.trashinfo"), false));
    Check(P__TestRemovePath(fixture, S("Gone/note.txt"), false) && P__TestRemovePath(fixture, S("Gone"), true));
    Check(P__TestRemovePath(fixture, S("Bin/files"), true) && P__TestRemovePath(fixture, S("Bin/info"), true));
#endif
    Check(P__TestRemovePath(fixture, S("Bin"), true));
    ArenaRelease(&arena);
}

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

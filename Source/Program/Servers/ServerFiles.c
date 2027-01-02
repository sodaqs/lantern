// Files on servers as the inspector and other programs see them: copies on disk in this run's folder, and what a program saves in the one it
// was given, which goes back to the server. Only where servers are Lantern's own, as on Windows; elsewhere their files are the system's.

// How long a copy is left alone after a change, as programs write a file in steps, and how long closing the window waits before it says why.
#define Prog_SaveSettleMicroseconds UINT64_C(300000)
#define Prog_QuitAskMicroseconds UINT64_C(400000)

// Whether a server's file is as it was: by its size alone where a time is not known.
function b32 Prog__SameOnServer(P_FileStamp a, P_FileStamp b)
{
    return a.size == b.size && (!a.modified || !b.modified || a.modified == b.modified);
}

function b32 Prog__SameCopy(P_FileStamp a, P_FileStamp b)
{
    return a.size == b.size && a.modified == b.modified && a.ticks == b.ticks;
}

// The folder `name` in this run's, made when missing; empty when it cannot be.
function String Prog__RunSubfolder(Arena *arena, String name)
{
    String run = P_RunFolder(arena), made = {0};
    if (!run.length) return (String){0};
    String result = Prog_JoinPath(arena, run, name);
    return P_IsDirectory(result) || (!P_CreateItem(arena, run, name, true, &made).code && StrIsEqual(made, name)) ? result : (String){0};
}

// Brings the file `path` down from its server into `folder`, over the one there; `copy` is where it is then, as its name may be one Windows
// does not have.
function P_FileError Prog__TakeDown(Arena *arena, String path, String folder, P_Progress *progress, const P_CancelToken *cancel, String *copy)
{
    P_Progress own = {0};
    if (!progress) progress = &own;
    atomic_store(&progress->policy, P_Conflict_Replace);
    ArrayStr placed = {0};
    P_FileError result = P_TransferItems(arena, &path, 1, folder, false, progress, &placed, cancel);
    *copy = !result.code && placed.header.count ? placed.v[0] : (String){0};
    if (!result.code && !copy->length) result = (P_FileError){ 1, TrMark("There is no place for a copy of it.") };
    return result;
}

// A copy on disk of the file at `path` on a server as it is there now, brought down the first time and kept for the next; empty without
// `fetch` for one not brought down yet, and for one that cannot be. Each state of a file has a folder of its own, named by a hash.
function String Prog_ServerCopy(Arena *arena, String path, b32 fetch, P_Progress *progress, const P_CancelToken *cancel)
{
    P_FileStamp stamp = {0};
    if (P_FileStampOf(arena, path, &stamp).code || P_IsCancelled(cancel)) return (String){0};
    u64 hash = MapHashBytes(path.value, path.length);
    hash = (hash ^ stamp.size) * UINT64_C(1099511628211);
    hash = (hash ^ (u64)stamp.modified) * UINT64_C(1099511628211);
    String run = P_RunFolder(arena), name = StrFormat(arena, "%016" PRIx64, hash), folder = Prog_JoinPath(arena, run, name), copy = {0};
    if (!run.length) return (String){0};
    if (P_IsDirectory(folder)) {
        // What is under a name of its own is whole; one still coming, or cut off, is not.
        P_DirectoryResult listing = P_EnumerateDirectory(arena, folder, cancel);
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            String file = listing.files.v[i].name;
            if (!(Prog_StartsFolded(file, S(".lantern-")) && file.length > 5 && StrIsEqual(StrFrom(file, file.length - 5), S(".part")))) return Prog_JoinPath(arena, folder, file);
        }
    }
    if (!fetch || !Prog__RunSubfolder(arena, name).length) return (String){0};
    return !Prog__TakeDown(arena, path, folder, progress, cancel, &copy).code ? copy : (String){0};
}

typedef struct Prog__ServerOpenInput {
    String path;
    String copy, folder;   // the copy there is, empty for none, and where one is brought down to
    P_FileStamp stamp;     // the server's file as it was when the copy was last the same
    b8 unsent;             // the copy holds what is not on the server yet
    P_FileOrder order;     // the list's, for a program that goes through the folder
    P_Progress *progress;  // its card's, or NULL without one
} Prog__ServerOpenInput;

// Brings a server's file down and opens the copy, with the program set for files like it. One opened before opens as it is while the
// server's is the same, while something saved in it is not there yet, and when the server's cannot be had.
function void Prog__ServerOpenRun(P_Job *job)
{
    const Prog__ServerOpenInput *input = job->input;
    Prog_ServerFile *result = job->result = ArenaPushStruct(&job->arena, Prog_ServerFile);
    result->copy = input->copy;
    result->base = input->stamp;
    b32 there = input->copy.length && P_PathExists(input->copy);
    if (!there || !input->unsent) {
        P_FileStamp now = {0};
        P_FileError error = P_FileStampOf(&job->arena, input->path, &now);
        if (!error.code && !(there && Prog__SameOnServer(now, input->stamp))) {
            String copy = {0};
            error = Prog__TakeDown(&job->arena, input->path, input->folder, input->progress, &job->cancelToken, &copy);
            if (!error.code) result->copy = copy, result->base = now, result->fetched = true;
        }
        if (error.code && !there) result->error = error;
    }
    if (result->error.code || P_IsCancelled(&job->cancelToken)) return;
    if (result->fetched) P_FileStampOf(&job->arena, result->copy, &result->local);
    result->error = P_OpenPath(&job->arena, result->copy, input->order);
}

typedef struct Prog__ServerSaveInput {
    String path, copy;
    P_FileStamp stamp;  // the server's file as it was when the copy was last the same
    enum8(Prog_ServerSave) saving;
    b8 begun;           // an upload that failed may have left half a file there
} Prog__ServerSaveInput;

// Sends the copy `copy` back to `path`, unless the server's file is not as it was at `stamp`, which the user is asked about first.
function void Prog__ServerSaveRun(P_Job *job)
{
    const Prog__ServerSaveInput *input = job->input;
    Prog_ServerFile *result = job->result = ArenaPushStruct(&job->arena, Prog_ServerFile);
    result->path = input->path;
    // As it is before it is read, so that what is saved meanwhile shows as another change.
    result->error = P_FileStampOf(&job->arena, input->copy, &result->local);
    if (result->error.code) return;
    P_FileStamp now = {0};
    P_FileError error = P_FileStampOf(&job->arena, input->path, &now);
    if (error.code && P_ServerStateOf(input->path) != P_ServerState_On) {
        result->error = error;
        return;
    }
    // One gone from the server is made there again, and one an upload cut off left half of is Lantern's own doing.
    b32 half = input->begun && now.size <= result->local.size;
    if (!error.code && input->saving == Prog_ServerSave_Check && !half && !Prog__SameOnServer(now, input->stamp)) {
        result->base = now;
        result->changed = true;
        return;
    }
    b32 begun = false;
    result->error = P_ServerSend(&job->arena, input->copy, &result->path, input->saving == Prog_ServerSave_Beside, &begun);
    result->begun = (b8)begun;
    if (!result->error.code && P_FileStampOf(&job->arena, result->path, &result->base).code) result->base = (P_FileStamp){ .size = result->local.size };
}

// The file opened from the server's `path`; NULL for none.
function Prog_OpenedFile *Prog_OpenedOf(Prog_State *state, String path)
{
    for (u64 i = 0; i < state->opened.files.header.count; ++i) if (StrIsEqual(state->opened.files.v[i].path, path)) return &state->opened.files.v[i];
    return NULL;
}

// The file whose job `job` is; NULL for none.
function Prog_OpenedFile *Prog__OpenedJob(Prog_State *state, const P_Job *job)
{
    for (u64 i = 0; i < state->opened.files.header.count; ++i) if (state->opened.files.v[i].job == job) return &state->opened.files.v[i];
    return NULL;
}

// The first file the user is asked about, as the server's changed since it was opened; NULL for none.
function Prog_OpenedFile *Prog_OpenedAsked(Prog_State *state)
{
    for (u64 i = 0; i < state->opened.files.header.count; ++i) if (state->opened.files.v[i].asks) return &state->opened.files.v[i];
    return NULL;
}

// How many files hold something saved that is not on their server yet, or not wholly; the first of them in `first`, when that is not NULL.
function u32 Prog_OpenedUnsent(const Prog_State *state, const Prog_OpenedFile **first)
{
    u32 result = 0;
    for (u64 i = 0; i < state->opened.files.header.count; ++i) {
        if (!state->opened.files.v[i].unsent) continue;
        if (!result++ && first) *first = &state->opened.files.v[i];
    }
    return result;
}

// Whether something saved in a file of the server `root` waits for its connection.
function b32 Prog__OpenedWaits(const Prog_State *state, String root)
{
    for (u64 i = 0; i < state->opened.files.header.count; ++i) {
        const Prog_OpenedFile *file = &state->opened.files.v[i];
        if (file->unsent && file->waits && StrIsEqual(Prog_ServerRoot(file->path), root)) return true;
    }
    return false;
}

// How the list marks `entry` of the shown folder: 0 for a file not opened from its server, 1 for one that is, 2 for one that holds something
// not sent back yet.
function u32 Prog_OpenedMark(Prog_State *state, const Prog_Entry *entry)
{
    if (!state->opened.files.header.count || entry->file.kind == P_FileKind_Directory || !P_IsServerPath(state->tab.directory.path)) return 0;
    Scratch scratch = GetScratch();
    const Prog_OpenedFile *file = Prog_OpenedOf(state, Prog_JoinPath(scratch.arena, state->tab.directory.path, entry->file.name));
    ReleaseScratch(scratch);
    return !file || !file->copy.length ? 0 : file->unsent ? 2 : 1;
}

function b32 Prog__ServerOpenDone(Prog_State *state, P_Job *job)
{
    Prog_FreeTransfer(state, job);
    Prog_OpenedFile *file = Prog__OpenedJob(state, job);
    if (!file) return true;
    Arena *frame = &state->frameArena;
    const Prog_ServerFile *result = job->result;
    file->job = NULL;
    // What changed in the copy meanwhile is looked at now.
    state->opened.look = PlatformNowMicroseconds() + Prog_SaveSettleMicroseconds;
    String name = Prog_FolderName(file->path);
    if (result && result->fetched) {
        file->copy = StrCopy(&state->opened.arena, result->copy);
        file->base = result->base;
        file->local = file->seen = result->local;
        file->unsent = file->declined = file->begun = false;
        if (!result->error.code) {
            Prog_Notify(state, Prog_NoticeKind_Info, S("server.opened"), StrFormat(frame, TrF("Opened \"%S\""), name),
                        StrFormat(frame, TrF("What is saved in it goes back to %S."), Prog_ServerName(state, file->path)));
        }
    }
    if (result && result->error.code && !P_IsCancelled(&job->cancelToken)) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("open.failed"), StrFormat(frame, TrF("Couldn't open \"%S\""), name), Prog_Tr(result->error.message));
    }
    if (!file->copy.length) *file = state->opened.files.v[--state->opened.files.header.count];
    return true;
}

global const Prog_JobType Prog_ServerOpenJob = { .name = "ServerOpen", .queue = Prog_Queue_Long, .run = Prog__ServerOpenRun, .done = Prog__ServerOpenDone };

// Opens the server's file at `path` with the program set for files like it, from a copy that is watched from then on.
function void Prog_OpenServerFile(Prog_State *state, String path)
{
    Prog_OpenedFile *file = Prog_OpenedOf(state, path);
    if (file && file->job) return;
    String folder = Prog__RunSubfolder(&state->frameArena, NoTr("Opened"));
    if (folder.length && !state->opened.watch.native) P_DirectoryWatchStartTree(&state->opened.watch, folder, state->wake, state->wakeUser);
    if (!file) {
        // A folder of its own for each, so that two of the same name, or one saved beside another since, keep apart.
        String own = StrFormat(&state->frameArena, "%u", ++state->opened.ordinal), made = {0};
        if (!folder.length || P_CreateItem(&state->frameArena, folder, own, true, &made).code) {
            Prog_Notify(state, Prog_NoticeKind_Error, S("open.failed"), StrFormat(&state->frameArena, TrF("Couldn't open \"%S\""), Prog_FolderName(path)), Tr("There is no place for a copy of it."));
            return;
        }
        ArrayPush(&state->opened.arena, state->opened.files,
                  ((Prog_OpenedFile){ .path = StrCopy(&state->opened.arena, path), .folder = StrFormat(&state->opened.arena, "%S/%S", folder, made) }));
        file = &state->opened.files.v[state->opened.files.header.count - 1];
    }
    P_Job *job = Prog_JobCreate(state, &Prog_ServerOpenJob, Prog_JobOwner_Window);
    Prog__ServerOpenInput *input = job->input = ArenaPushStruct(&job->arena, Prog__ServerOpenInput);
    input->order = (P_FileOrder){ state->tab.directory.sort, (b8)state->tab.directory.descending };
    input->path = StrCopy(&job->arena, path);
    input->copy = StrCopy(&job->arena, file->copy);
    input->folder = StrCopy(&job->arena, file->folder);
    input->stamp = file->base;
    input->unsent = file->unsent;
    for (u32 i = 0; i < Prog_MaxTransfers; ++i) {
        Prog_Transfer *transfer = &state->files.transfers[i];
        if (transfer->job) continue;
        String name = Prog_FolderName(path);
        *transfer = (Prog_Transfer){ .job = job, .opening = true, .server = true, .started = PlatformNowMicroseconds(), .targetLength = (u32)Min(name.length, sizeof(transfer->target)) };
        MemCopy(transfer->target, name.value, transfer->targetLength);
        input->progress = &transfer->progress;
        break;
    }
    file->job = job;
    P_JobSubmit(job);
}

function b32 Prog__ServerSaveDone(Prog_State *state, P_Job *job)
{
    Prog_OpenedFile *file = Prog__OpenedJob(state, job);
    if (!file) return true;
    Arena *frame = &state->frameArena;
    const Prog__ServerSaveInput *input = job->input;
    const Prog_ServerFile *result = job->result;
    file->job = NULL;
    state->opened.look = PlatformNowMicroseconds() + Prog_SaveSettleMicroseconds;
    if (!result) return true;
    String name = Prog_FolderName(file->path), server = Prog_ServerName(state, file->path);
    if (result->changed) {
        file->theirs = result->base;
        file->seen = result->local;
        file->asks = true;
        PlatformWindowFlash();
        return true;
    }
    if (!result->error.code) {
        if (input->saving == Prog_ServerSave_Beside) {
            file->path = StrCopy(&state->opened.arena, result->path);
            name = Prog_FolderName(file->path);
        }
        file->base = result->base;
        file->local = result->local;
        file->unsent = file->declined = file->begun = file->told = false;
        Prog_Notify(state, Prog_NoticeKind_Info, S("server.saved"), StrFormat(frame, TrF("Uploaded \"%S\""), name), StrFormat(frame, TrF("It is on %S now."), server));
        Prog_ServerListsChanged(state, Prog_ParentPath(file->path), true);
        return true;
    }
    file->begun = file->begun || result->begun;
    if (P_ServerStateOf(file->path) != P_ServerState_On) {
        // It goes once the connection is back, told of once.
        file->waits = true;
        if (!file->told) {
            Prog_Notify(state, Prog_NoticeKind_Warning, S("server.waits"), StrFormat(frame, TrF("\"%S\" is not uploaded yet"), name),
                        StrFormat(frame, TrF("It goes to %S once the connection is back."), server));
        }
        file->told = true;
        return true;
    }
    // The server would not have it, and would not a moment later: the next save tries again.
    file->declined = true;
    file->tried = result->local;
    Prog_Notify(state, Prog_NoticeKind_Error, S("server.save"), StrFormat(frame, TrF("Couldn't upload \"%S\""), name), Prog_Tr(result->error.message));
    return true;
}

global const Prog_JobType Prog_ServerSaveJob = { .name = "ServerSave", .queue = Prog_Queue_Long, .run = Prog__ServerSaveRun, .done = Prog__ServerSaveDone };

function void Prog__SendOpened(Prog_State *state, Prog_OpenedFile *file, Prog_ServerSave saving)
{
    P_Job *job = Prog_JobCreate(state, &Prog_ServerSaveJob, Prog_JobOwner_Window);
    Prog__ServerSaveInput *input = job->input = ArenaPushStruct(&job->arena, Prog__ServerSaveInput);
    input->path = StrCopy(&job->arena, file->path);
    input->copy = StrCopy(&job->arena, file->copy);
    input->stamp = file->base;
    input->begun = file->begun;
    input->saving = (u8)saving;
    file->job = job;
    file->asks = file->waits = false;
    P_JobSubmit(job);
}

// What the user wants of the file the question is about: its own version over the server's, both, or neither until it is saved again.
function void Prog_AnswerOpened(Prog_State *state, u32 answer)
{
    Prog_OpenedFile *file = Prog_OpenedAsked(state);
    if (!file) return;
    if (answer) {
        Prog__SendOpened(state, file, answer == 1 ? Prog_ServerSave_Replace : Prog_ServerSave_Beside);
        return;
    }
    file->asks = false;
    file->declined = true;
    file->tried = file->seen;
}

// Sees what was saved in the files opened from servers.
function b32 Prog__LookAtOpened(Prog_State *state)
{
    b32 result = false;
    Scratch scratch = GetScratch();
    for (u64 i = 0; i < state->opened.files.header.count; ++i) {
        Prog_OpenedFile *file = &state->opened.files.v[i];
        // One gone for a moment is being put in place by the program that saves it.
        P_FileStamp seen = {0};
        if (!file->copy.length || (file->job && !file->unsent) || P_FileStampOf(scratch.arena, file->copy, &seen).code) continue;
        b32 unsent = !Prog__SameCopy(seen, file->local);
        result = result || unsent != file->unsent || !Prog__SameCopy(seen, file->seen);
        file->seen = seen;
        file->unsent = (b8)unsent;
    }
    ReleaseScratch(scratch);
    return result;
}

// Each frame: sends back what was saved, a moment after the last change, and lets the window close once there is nothing left to send.
function b32 Prog__OpenedTick(Prog_State *state, u64 now)
{
    if (!state->opened.files.header.count) return false;
    b32 changed = false;
    if (P_DirectoryWatchTakeChanged(&state->opened.watch)) state->opened.look = now + Prog_SaveSettleMicroseconds;
    if (state->opened.look && now >= state->opened.look) {
        state->opened.look = 0;
        changed = Prog__LookAtOpened(state);
    } else if (state->opened.look) {
        Prog_WakeAt(state, state->opened.look);
    }
    for (u64 i = 0; !state->opened.look && i < state->opened.files.header.count; ++i) {
        Prog_OpenedFile *file = &state->opened.files.v[i];
        if (!file->unsent || file->job || file->asks || (file->declined && Prog__SameCopy(file->seen, file->tried))) continue;
        if (file->waits && P_ServerStateOf(file->path) != P_ServerState_On) {
            Prog_ServerWanted(state, file->path);
            continue;
        }
        Prog__SendOpened(state, file, Prog_ServerSave_Check);
        changed = true;
    }
    if (state->opened.quitAsked && !Prog_OpenedUnsent(state, NULL) && !state->opened.look) {
        state->opened.quitAsked = 0;
        PlatformWindowClose();
    } else if (state->opened.quitAsked && now < state->opened.quitAsked + Prog_QuitAskMicroseconds) {
        Prog_WakeAt(state, state->opened.quitAsked + Prog_QuitAskMicroseconds);
    }
    return changed;
}

// Each frame: the connections, and the files opened from servers.
function b32 Prog_ServersTick(Prog_State *state, u64 now)
{
    b32 result = Prog__ConnectionsTick(state, now);
    return Prog__OpenedTick(state, now) || result;
}

// Whether the window may close now. While something saved is not on its server yet it closes on its own once that is there, or as the user
// answers the question that shows meanwhile.
function b32 Prog_MayClose(Prog_State *state)
{
    if (state->opened.quitAnyway || !state->opened.files.header.count) return true;
    Prog__LookAtOpened(state);
    if (!Prog_OpenedUnsent(state, NULL)) return true;
    state->opened.look = 0;
    if (!state->opened.quitAsked) state->opened.quitAsked = PlatformNowMicroseconds();
    PlatformWindowFlash();
    return false;
}

// Whether that question shows: a moment after the window was asked to close, as what was saved is mostly sent by then.
function b32 Prog_QuitShows(const Prog_State *state)
{
    return state->opened.quitAsked && PlatformNowMicroseconds() >= state->opened.quitAsked + Prog_QuitAskMicroseconds;
}

// The answer to that question: to quit all the same, or not to.
function void Prog_AnswerQuit(Prog_State *state, b32 quits)
{
    if (!state->opened.quitAsked) return;
    state->opened.quitAsked = 0;
    state->opened.quitAnyway = (b8)quits;
    if (quits) PlatformWindowClose();
    else state->browser.closedLastTab = false;
}

// Follows the files opened from servers that were moved or renamed there.
function void Prog_OpenedMoved(Prog_State *state, const String *from, const String *to, u64 count)
{
    for (u64 i = 0; i < state->opened.files.header.count; ++i) {
        Prog_OpenedFile *file = &state->opened.files.v[i];
        String moved = Prog_MovedPath(&state->frameArena, file->path, from, to, count);
        if (moved.value != file->path.value) file->path = StrCopy(&state->opened.arena, moved);
    }
}

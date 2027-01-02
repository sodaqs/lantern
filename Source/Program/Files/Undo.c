// What was done to files, to be undone and done again.

// Records a file operation for Undo; strings are copied.
function void Prog__PushStep(Arena *arena, Prog_ArrayUndo *stack, Prog_UndoKind kind, const String *from, const String *to, u64 count)
{
    if (!count) return;
    if (stack->header.count >= Prog_MaxUndo) {
        MemMove(&stack->v[0], &stack->v[1], (stack->header.count - 1) * sizeof(Prog_Undo));
        --stack->header.count;
    }
    Prog_Undo step = { .kind = (u8)kind, .count = count, .to = ArenaPushArray(arena, count, String) };
    if (from) step.from = ArenaPushArray(arena, count, String);
    for (u64 i = 0; i < count; ++i) {
        step.to[i] = StrCopy(arena, to[i]);
        if (from) step.from[i] = StrCopy(arena, from[i]);
    }
    ArrayPush(arena, *stack, step);
}

// A new operation ends what Redo could make again.
function void Prog_PushUndo(Prog_State *state, Prog_UndoKind kind, const String *from, const String *to, u64 count)
{
    // A step that made nothing, as a copy merged whole into folders already there, is none.
    b32 made = false;
    for (u64 i = 0; i < count && !made; ++i) made = to[i].length != 0;
    if (!made) return;
    // Presses of Undo waiting on one under way were for the steps before this one.
    state->files.undoMore = 0;
    if (state->files.undoJob && !state->files.undoOvertaken) state->files.undoOvertaken = true, state->files.undoOvertakenAt = state->files.undo.header.count;
    ArenaClear(&state->files.redoArena);
    state->files.redo = (Prog_ArrayUndo){0};
    u64 before = state->files.undo.header.count;
    Prog__PushStep(&state->files.undoArena, &state->files.undo, kind, from, to, count);
    // A full stack drops its oldest step, which moves the place the running redo's goes down by one.
    if (state->files.undo.header.count == before && state->files.undoOvertakenAt) --state->files.undoOvertakenAt;
}

// Puts the way back of a step an undo or a redo reversed on the other stack.
// With a new step made while it ran, an undo's is dropped, as Redo was cleared for it, and a redo's goes under the new steps.
function void Prog__PushReversed(Prog_State *state, b32 redo, b32 overtaken, u64 at, Prog_UndoKind kind, const String *from, const String *to, u64 count)
{
    if (!redo) {
        if (!overtaken) Prog__PushStep(&state->files.redoArena, &state->files.redo, kind, from, to, count);
        return;
    }
    u64 before = state->files.undo.header.count;
    Prog__PushStep(&state->files.undoArena, &state->files.undo, kind, from, to, count);
    if (!overtaken || !count || !state->files.undo.header.count) return;
    if (state->files.undo.header.count == before && at) --at;
    u64 last = state->files.undo.header.count - 1;
    at = Min(at, last);
    Prog_Undo top = state->files.undo.v[last];
    for (u64 i = last; i > at; --i) state->files.undo.v[i] = state->files.undo.v[i - 1];
    state->files.undo.v[at] = top;
}

// Whether `a` and `b` name the same place, whichever separators they use, and ignoring case where the system does.
function b32 Prog_SamePath(String a, String b)
{
    while (a.length > 1 && (a.value[a.length - 1] == '/' || a.value[a.length - 1] == '\\')) --a.length;
    while (b.length > 1 && (b.value[b.length - 1] == '/' || b.value[b.length - 1] == '\\')) --b.length;
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) {
        u8 x = (u8)a.value[i], y = (u8)b.value[i];
        if (x == '\\') x = '/';
        if (y == '\\') y = '/';
        if (P_PathsIgnoreCase() && x >= 'A' && x <= 'Z') x += 32;
        if (P_PathsIgnoreCase() && y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return false;
    }
    return true;
}

function void Prog__ReverseLast(Prog_State *state, b32 redo);

typedef struct Prog__UndoInput {
    Prog_Undo undo;  // the step it reverses
    b32 redo;        // which came from the redo stack
} Prog__UndoInput;

typedef struct Prog__Undone {
    P_FileError error;
    Prog_Undo undo;  // the step as far as it was reversed
} Prog__Undone;

// Each step is reversed with the operations that made it; a moved item that went under another name gets its old one back.
function void Prog__UndoRun(P_Job *job)
{
    const Prog__UndoInput *input = job->input;
    Prog__Undone *result = job->result = ArenaPushStruct(&job->arena, Prog__Undone);
    P_FileError *error = &result->error;
    const Prog_Undo *undo = &input->undo;
    result->undo = *undo;
    if (undo->kind == Prog_UndoKind_Rename && undo->count == 1) {
        *error = P_RenamePath(&job->arena, Prog_ParentPath(undo->to[0]), Prog_EntryLeaf(undo->to[0]), Prog_EntryLeaf(undo->from[0]));
    } else if ((undo->kind == Prog_UndoKind_Create || undo->kind == Prog_UndoKind_Copy) && !input->redo) {
        String *paths = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
        u64 count = 0;
        for (u64 i = 0; i < undo->count; ++i) if (undo->to[i].length) paths[count++] = undo->to[i];
        if (count) *error = P_TrashItems(&job->arena, paths, count);
    } else if (undo->kind == Prog_UndoKind_Trash && input->redo) {
        *error = P_TrashItems(&job->arena, undo->to, undo->count);
    } else if (undo->kind == Prog_UndoKind_Trash || undo->kind == Prog_UndoKind_Create || undo->kind == Prog_UndoKind_Copy) {
        // Each item from the bin by where it was, the one deleted last where it holds several from the same place.
        // That is what was trashed, on undo, and on redo what was made or copied, which undoing it sent there, as Explorer's Redo makes them again.
        // An item from another drive, or on Linux from another file system, went to a bin of its own there, so each is read and restored from in turn.
        String *bins = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
        // An item merged into a folder there before has no path, nor a bin to read.
        for (u64 i = 0; i < undo->count; ++i) bins[i] = undo->to[i].length ? P_TrashFolderOf(&job->arena, undo->to[i]) : (String){0};
        String *names = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
        b8 *back = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), b8);
        u64 *which = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), u64);
        u64 foundAll = 0;
        for (u64 first = 0; first < undo->count && !error->code; ++first) {
            b32 seen = false;
            for (u64 j = 0; j < first && !seen; ++j) seen = StrIsEqual(bins[j], bins[first]);
            if (seen || !bins[first].length) continue;
            P_ArrayTrashed binned = P_ListTrash(&job->arena, bins[first], &job->cancelToken);
            u64 found = 0;
            for (u64 i = first; i < undo->count; ++i) {
                if (!StrIsEqual(bins[i], bins[first])) continue;
                const P_Trashed *best = NULL;
                for (u64 b = 0; b < binned.header.count; ++b) {
                    const P_Trashed *item = &binned.v[b];
                    if (!Prog_SamePath(Prog_JoinPath(&job->arena, item->original, item->name), undo->to[i])) continue;
                    if (!best || item->deletedTimeUnix > best->deletedTimeUnix) best = item;
                }
                if (best) which[found] = i, names[found++] = best->file.name;
            }
            if (found) *error = P_RestoreTrash(&job->arena, bins[first], names, found);
            for (u64 k = 0; k < found && !error->code; ++k) back[which[k]] = true;
            foundAll += found;
        }
        if (!foundAll && !error->code) *error = (P_FileError){ 1, TrMark("They are no longer in the bin") };
        // Only what came back goes on the other stack, as the rest is not there to send to the bin again, from the bins before one that failed too.
        result->undo.to = ArenaPushArray(&job->arena, Max(undo->count, (u64)1), String);
        result->undo.count = 0;
        for (u64 i = 0; i < undo->count; ++i) if (back[i]) result->undo.to[result->undo.count++] = undo->to[i];
    } else if (undo->kind == Prog_UndoKind_Move) {
        for (u64 i = 0; i < undo->count && !error->code; ++i) {
            if (!undo->to[i].length || !undo->from[i].length || StrIsEqual(undo->to[i], undo->from[i])) continue;
            String folder = Prog_ParentPath(undo->from[i]);
            ArrayStr placed = {0};
            *error = P_TransferItems(&job->arena, &undo->to[i], 1, folder, true, NULL, &placed, &job->cancelToken);
            String back = placed.header.count ? Prog_EntryLeaf(placed.v[0]) : (String){0}, name = Prog_EntryLeaf(undo->from[i]);
            if (!error->code && back.length && !StrIsEqual(back, name)) *error = P_RenamePath(&job->arena, folder, back, name);
        }
    }
}

// The presses waiting for it are dropped with its panel.
function void Prog__UndoGone(Prog_State *state, P_Job *job)
{
    (void)job;
    state->files.undoJob = NULL;
    state->files.undoMore = 0;
    state->files.undoOvertaken = false;
}

function b32 Prog__UndoDone(Prog_State *state, P_Job *job)
{
    const Prog__UndoInput *input = job->input;
    const Prog__Undone *undone = job->result;
    // Undo and Redo pressed while it ran.
    u32 more = state->files.undoMore;
    b32 overtaken = state->files.undoOvertaken;
    u64 overtakenAt = state->files.undoOvertakenAt;
    Prog__UndoGone(state, job);
    if (!undone) return false;
    const Prog_Undo *done = &undone->undo;
    Prog_UndoKind kind = (Prog_UndoKind)done->kind;
    b32 redo = input->redo, failed = undone->error.code != 0;
    // Back out of the bin, or into it: what was trashed on undo, and what was made or copied on redo, as undoing that sent it there.
    b32 binned = kind == Prog_UndoKind_Trash || kind == Prog_UndoKind_Create || kind == Prog_UndoKind_Copy;
    b32 cameBack = binned && (kind == Prog_UndoKind_Trash ? !redo : redo);
    if (failed) {
        Prog_Notify(state, Prog_NoticeKind_Error, redo ? S("redo.failed") : S("undo.failed"), redo ? Tr("Redo failed") : Tr("Undo failed"), undone->error.message);
        // What came out of a bin before another failed can still go back in; the job kept only those.
        if (cameBack && done->count) Prog__PushReversed(state, redo, overtaken, overtakenAt, kind, NULL, done->to, done->count);
    } else if (binned) {
        Prog__PushReversed(state, redo, overtaken, overtakenAt, kind, NULL, done->to, done->count);
        Prog_ReloadFolderIcon(state, P_TrashFolder(&state->frameArena));
        // What came back is selected where it shows.
        if (cameBack) {
            ArenaClear(&state->panel.pickArena);
            state->panel.pickNames = (ArrayStr){0};
            for (u64 i = 0; i < done->count; ++i) {
                if (Prog_SamePath(Prog_ParentPath(done->to[i]), state->tab.directory.path)) ArrayPush(&state->panel.pickArena, state->panel.pickNames, StrCopy(&state->panel.pickArena, Prog_EntryLeaf(done->to[i])));
            }
        }
    } else {
        // The items are back at `from`, so the way back to `to` is the same step the other way round.
        Prog_FollowMoved(state, done->to, done->from, done->count);
        Prog__PushReversed(state, redo, overtaken, overtakenAt, kind, done->to, done->from, done->count);
    }
    for (u64 i = 0; i < done->count; ++i) {
        if (done->from) Prog_ServerListsChanged(state, Prog_ParentPath(done->from[i]), false);
        if (done->to) Prog_ServerListsChanged(state, Prog_ParentPath(done->to[i]), false);
    }
    Prog_Reload(state);
    // The presses that came while it ran go on, a step each, unless this one failed.
    if (more && !failed) {
        Prog__ReverseLast(state, state->files.undoMoreRedo);
        state->files.undoMore = state->files.undoJob ? more - 1 : 0;
    }
    return true;
}

global const Prog_JobType Prog_UndoJob = { .name = "Undo", .queue = Prog_Queue_Long, .run = Prog__UndoRun, .done = Prog__UndoDone, .gone = Prog__UndoGone };

// Reverses the newest step of the undo or the redo stack in a job; once it is done, the step back again goes on the other one.
function void Prog__ReverseLast(Prog_State *state, b32 redo)
{
    ArenaClear(&state->panel.errorArena);
    state->panel.error = (String){0};
    Prog_ArrayUndo *stack = redo ? &state->files.redo : &state->files.undo;
    // The step running the other way goes on this stack as it ends, and a press waiting the other way is taken back.
    b32 coming = state->files.undoJob && (state->files.undoJobRedo != redo || (state->files.undoMore && state->files.undoMoreRedo != redo));
    if (!stack->header.count && !coming) {
        Prog_Notify(state, Prog_NoticeKind_Info, S("undo.nothing"), redo ? Tr("Nothing to redo") : Tr("Nothing to undo"), (String){0});
        return;
    }
    // One step at a time, as the next may need the one before done, such as two renames of the same item; presses meanwhile follow it, one the other way round taking back one waiting.
    if (state->files.undoJob) {
        if (state->files.undoMore && state->files.undoMoreRedo != redo) --state->files.undoMore;
        else state->files.undoMoreRedo = redo, ++state->files.undoMore;
        return;
    }
    Prog_Undo undo = stack->v[--stack->header.count];
    P_Job *job = Prog_JobCreate(state, &Prog_UndoJob, Prog_PanelId(state));
    Prog__UndoInput *input = job->input = ArenaPushStruct(&job->arena, Prog__UndoInput);
    input->redo = redo;
    input->undo = (Prog_Undo){ .kind = undo.kind, .count = undo.count, .to = ArenaPushArray(&job->arena, undo.count, String) };
    if (undo.from) input->undo.from = ArenaPushArray(&job->arena, undo.count, String);
    for (u64 i = 0; i < undo.count; ++i) {
        input->undo.to[i] = StrCopy(&job->arena, undo.to[i]);
        if (undo.from) input->undo.from[i] = StrCopy(&job->arena, undo.from[i]);
    }
    if (!stack->header.count) {
        ArenaClear(redo ? &state->files.redoArena : &state->files.undoArena);
        *stack = (Prog_ArrayUndo){0};
    }
    state->files.undoJob = job;
    state->files.undoJobRedo = redo;
    P_JobSubmit(job);
}

function void Prog_UndoLast(Prog_State *state)
{
    Prog__ReverseLast(state, false);
}

function void Prog_RedoLast(Prog_State *state)
{
    Prog__ReverseLast(state, true);
}

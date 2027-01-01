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
    state->undoMore = 0;
    if (state->undoJob && !state->undoOvertaken) state->undoOvertaken = true, state->undoOvertakenAt = state->undo.header.count;
    ArenaClear(&state->redoArena);
    state->redo = (Prog_ArrayUndo){0};
    u64 before = state->undo.header.count;
    Prog__PushStep(&state->undoArena, &state->undo, kind, from, to, count);
    // A full stack drops its oldest step, which moves the place the running redo's goes down by one.
    if (state->undo.header.count == before && state->undoOvertakenAt) --state->undoOvertakenAt;
}

// Puts the way back of a step an undo or a redo reversed on the other stack.
// With a new step made while it ran, an undo's is dropped, as Redo was cleared for it, and a redo's goes under the new steps.
function void Prog_PushReversed(Prog_State *state, b32 redo, b32 overtaken, u64 at, Prog_UndoKind kind, const String *from, const String *to, u64 count)
{
    if (!redo) {
        if (!overtaken) Prog__PushStep(&state->redoArena, &state->redo, kind, from, to, count);
        return;
    }
    u64 before = state->undo.header.count;
    Prog__PushStep(&state->undoArena, &state->undo, kind, from, to, count);
    if (!overtaken || !count || !state->undo.header.count) return;
    if (state->undo.header.count == before && at) --at;
    u64 last = state->undo.header.count - 1;
    at = Min(at, last);
    Prog_Undo top = state->undo.v[last];
    for (u64 i = last; i > at; --i) state->undo.v[i] = state->undo.v[i - 1];
    state->undo.v[at] = top;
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

// Reverses the newest step of the undo or the redo stack in a job; once it is done, the step back again goes on the other one.
function void Prog_ReverseLast(Prog_State *state, b32 redo)
{
    ArenaClear(&state->errorArena);
    state->error = (String){0};
    Prog_ArrayUndo *stack = redo ? &state->redo : &state->undo;
    // The step running the other way goes on this stack as it ends, and a press waiting the other way is taken back.
    b32 coming = state->undoJob && (state->undoJobRedo != redo || (state->undoMore && state->undoMoreRedo != redo));
    if (!stack->header.count && !coming) {
        Prog_Notify(state, Prog_NoticeKind_Info, S("undo.nothing"), redo ? Tr("Nothing to redo") : Tr("Nothing to undo"), (String){0});
        return;
    }
    // One step at a time, as the next may need the one before done, such as two renames of the same item; presses meanwhile follow it, one the other way round taking back one waiting.
    if (state->undoJob) {
        if (state->undoMore && state->undoMoreRedo != redo) --state->undoMore;
        else state->undoMoreRedo = redo, ++state->undoMore;
        return;
    }
    Prog_Undo undo = stack->v[--stack->header.count];
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_Undo;
    input->panel = Prog_PanelId(state);
    input->redo = redo;
    input->undo = (Prog_Undo){ .kind = undo.kind, .count = undo.count, .to = ArenaPushArray(&job->arena, undo.count, String) };
    if (undo.from) input->undo.from = ArenaPushArray(&job->arena, undo.count, String);
    for (u64 i = 0; i < undo.count; ++i) {
        input->undo.to[i] = StrCopy(&job->arena, undo.to[i]);
        if (undo.from) input->undo.from[i] = StrCopy(&job->arena, undo.from[i]);
    }
    if (!stack->header.count) {
        ArenaClear(redo ? &state->redoArena : &state->undoArena);
        *stack = (Prog_ArrayUndo){0};
    }
    job->input = input;
    state->undoJob = job;
    state->undoJobRedo = redo;
    P_JobSubmit(job);
}

function void Prog_UndoLast(Prog_State *state)
{
    Prog_ReverseLast(state, false);
}

function void Prog_RedoLast(Prog_State *state)
{
    Prog_ReverseLast(state, true);
}

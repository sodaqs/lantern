// The background jobs: what each kind does on its worker, and what becomes of its result on the main thread.

function void Prog__RunJob(P_Job *job)
{
    const Prog_JobType *type = job->type;
    ProfileCall(type->name, type->run(job));
}

// A new job of `type` for the panel `owner`, or Prog_JobOwner_Window. Its input is made in its arena, with every string copied, as what the state
// has can be cleared while a worker reads it; then P_JobSubmit hands it over, and its input may only be read.
function P_Job *Prog_JobCreate(Prog_State *state, const Prog_JobType *type, u64 owner)
{
    P_Job *result = P_JobCreate(&state->queues[type->queue], Prog__RunJob);
    result->type = type;
    result->owner = owner;
    return result;
}

// The next job that is done, of the quick ones first.
function P_Job *Prog__NextDone(Prog_State *state)
{
    P_Job *result = NULL;
    for (u32 i = 0; i < Prog_Queue_Count && !result; ++i) result = P_JobTakeCompleted(&state->queues[i]);
    return result;
}

// Gives a finished job back to who asked for it: to its panel, or once that is closed, only for the state to let go of it. True when what is
// shown changed.
function b32 Prog__TakeJob(Prog_State *state, P_Job *job)
{
    const Prog_JobType *type = job->type;
    b32 result = false;
    u32 panel = job->owner == Prog_JobOwner_Window ? state->activePanel : Prog_PanelIndex(state, job->owner);
    if (panel != UINT32_MAX) {
        Prog_UsePanel(state, panel);
        result = type->done && type->done(state, job);
    } else if (type->gone) {
        type->gone(state, job);
    }
    P_JobRelease(job);
    return result;
}

function void Prog_DirectoryJob(P_Job *job)
{
    Prog_JobInput *input = job->input;
    if (input->kind == Prog_JobKind_Save) {
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        *error = P_WriteFile(&job->arena, input->path, input->name);
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Programs) {
        b8 *found = ArenaPushArray(&job->arena, 2, b8);
        found[0] = P_ProgramFound(S("ffmpeg")) > 0;
        found[1] = P_ProgramFound(S("aria2-next")) > 0;
        job->result = found;
        return;
    }
}

function b32 Prog_TakeCompletions(Prog_State *state)
{
    b32 changed = false;
    u64 now = PlatformNowMicroseconds();
    Prog_EnsurePanel(state);
    changed |= Prog_SettingsTick(state);
    changed |= Prog_PanelsTick(state, now);
    Prog_UpdateTick(state);
    Prog_TreeUpdate(state);
    Prog_PlacesTick(state, now);
    Prog_IndexTick(state, now);
    changed |= Prog_ServersTick(state, now);
    changed |= Prog_OpenedTick(state, now);
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) {
        if (job->type) {
            changed |= Prog__TakeJob(state, job);
            continue;
        }
        Prog_JobInput *input = job->input;
        // Results about a panel's folder go to that panel, and are dropped once it is closed.
        b32 windowWide = input->kind == Prog_JobKind_Icons || input->kind == Prog_JobKind_Save;
        u32 owner = windowWide || !input->panel ? state->activePanel : Prog_PanelIndex(state, input->panel);
        if (owner == UINT32_MAX) {
            P_JobRelease(job);
            continue;
        }
        Prog_UsePanel(state, owner);
        if (input->kind == Prog_JobKind_Icons) {
            Prog__TakeIcons(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_Save) {
            P_FileError *error = job->result;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog_FolderName(input->path)), error->message);
                changed = true;
            }
            u32 slot = Prog__SaveSlot(Prog_EntryLeaf(input->path));
            P_Job *next = state->saveNext[slot];
            state->saveNext[slot] = NULL;
            state->saving[slot] = next != NULL;
            if (next) P_JobSubmit(next);
        } else if (input->kind == Prog_JobKind_Programs) {
            const b8 *found = job->result;
            if (found) state->hasFfmpeg = found[0], state->hasAria2Next = found[1], changed = true;
        }
        P_JobRelease(job);
    }
    Prog_GitTick(state, now);
    Prog_PollTorrentProgress(state);
    // A video shown in the inspector plays by itself once its still and its details are in, and ffmpeg is known to be there.
    Prog_LookUpPrograms(state);
    Prog_AutoplayVideo(state);
    return changed;
}

// The fill of a box floating over the window, such as the palette: the background, or the menus' fill where a translucent theme leaves it clear,
// so that what is under the box does not show through.
// Asks for a frame at `at` without input, the earliest of those asked for in a frame.
function void Prog_WakeAt(Prog_State *state, u64 at)
{
    state->wakeAt = state->wakeAt ? Min(state->wakeAt, at) : at;
}

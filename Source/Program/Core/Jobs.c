// The background jobs: each feature's own, by what it says of them (Prog_JobType), which are made, run and taken back here.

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

// Gives what the jobs that are done came to back to who asked for it. True when what is shown changed.
function b32 Prog_TakeJobs(Prog_State *state)
{
    b32 result = false;
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) result |= Prog__TakeJob(state, job);
    Prog_UsePanel(state, state->activePanel);
    return result;
}

// Asks for a frame at `at` without input, the earliest of those asked for in a frame.
function void Prog_WakeAt(Prog_State *state, u64 at)
{
    state->wakeAt = state->wakeAt ? Min(state->wakeAt, at) : at;
}

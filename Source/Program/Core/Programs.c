// Which of the programs Lantern works with are installed.

typedef struct Prog__ProgramsFound {
    b8 ffmpeg, aria2Next;
} Prog__ProgramsFound;

function void Prog__ProgramsRun(P_Job *job)
{
    Prog__ProgramsFound *result = job->result = ArenaPushStruct(&job->arena, Prog__ProgramsFound);
    result->ffmpeg = P_ProgramFound(S("ffmpeg")) > 0;
    result->aria2Next = P_ProgramFound(S("aria2-next")) > 0;
}

function b32 Prog__ProgramsDone(Prog_State *state, P_Job *job)
{
    const Prog__ProgramsFound *found = job->result;
    if (!found) return false;
    state->programs.ffmpeg = found->ffmpeg;
    state->programs.aria2Next = found->aria2Next;
    return true;
}

global const Prog_JobType Prog_ProgramsJob = { .name = "Programs", .queue = Prog_Queue_Quick, .run = Prog__ProgramsRun, .done = Prog__ProgramsDone };

// Looks for ffmpeg and Aria2 Next on the PATH, once a run, off the UI thread; they count as missing until the answer comes.
function void Prog_LookUpPrograms(Prog_State *state)
{
    if (state->programs.asked || state->opening || !state->queues[Prog_Queue_Quick].initialized) return;
    state->programs.asked = true;
    P_JobSubmit(Prog_JobCreate(state, &Prog_ProgramsJob, Prog_JobOwner_Window));
}

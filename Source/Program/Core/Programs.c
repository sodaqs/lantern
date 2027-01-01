// Which of the programs Lantern works with are installed.

// Looks for ffmpeg and Aria2 Next on the PATH, once a run, off the UI thread; they count as missing until the answer comes.
function void Prog_LookUpPrograms(Prog_State *state)
{
    if (state->programsAsked || state->opening || !state->queues[Prog_Queue_Quick].initialized) return;
    state->programsAsked = true;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Quick], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_Programs;
    job->input = input;
    P_JobSubmit(job);
}

// A text file too long to hold: its window, its lines counted and searched.

// Whether the start of a file reads as text: no NUL bytes, and nearly all of it UTF-8; the end may cut a character.
function b32 Prog__LooksLikeText(String start)
{
    if (!start.length) return false;
    u64 runes = 0, invalid = 0;
    u64 end = start.length > 4 ? start.length - 4 : start.length;
    for (u64 at = 0; at < end;) {
        if (start.value[at] == 0) return false;
        invalid += StrDecodeUtf8(start, &at) == 0xFFFD;
        ++runes;
    }
    return invalid * 50 <= runes;
}

// Counts the lines of the big text file the inspector shows a window of, in a job, for the numbers and the scroll bar of the whole file.
function void Prog__RequestTextIndex(Prog_State *state)
{
    if (state->textIndexJob) P_RequestCancel(&state->textIndexJob->cancelToken);
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_TextIndex;
    input->panel = Prog__PanelId(state);
    input->path = StrCopy(&job->arena, state->textReadPath);
    input->name = StrCopy(&job->arena, state->previewPath);
    input->size = state->previewSize;
    job->input = input;
    state->textIndexJob = job;
    P_JobSubmit(job);
}

// Looks through the whole of the big text file the inspector shows a window of, in a job, for the lines its filter keeps.
function void Prog_RequestTextFind(Prog_State *state)
{
    if (state->textFindJob) P_RequestCancel(&state->textFindJob->cancelToken);
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_TextFind;
    input->panel = Prog__PanelId(state);
    input->path = StrCopy(&job->arena, state->textReadPath);
    input->name = StrCopy(&job->arena, state->previewPath);
    input->newName = StrCopy(&job->arena, Prog_EditText(&state->inspectorFilter));
    input->size = state->previewSize;
    input->line = state->inspectorFilter.version;
    job->input = input;
    state->textFindJob = job;
    state->textFindAsked = state->inspectorFilter.version;
    P_JobSubmit(job);
}

// Puts a big file's window back in place of the lines its filter found, which stay to be shown again for the same filter.
function void Prog_ShowTextWindow(Prog_State *state)
{
    if (!state->textFound) return;
    ++state->textVersion;
    state->previewText = state->textSaved.text;
    state->previewLines = state->textSaved.lines;
    state->previewLineStates = state->textSaved.states;
    state->previewLineCount = state->textSaved.count;
    state->previewNumbers = NULL;
    state->previewKept = state->previewRows = NULL;
    state->findMatches = NULL;
    state->findCount = 0;
    state->previewRowColumns = 0;
    state->previewAnchor = state->previewCaret = 0;
    state->textFound = false;
}

// Reads the big text file's window from `offset`, the line numbered `line`, which starts inside `open`; `jump` starts the view at its top.
function void Prog__ReadTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump)
{
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_TextWindow;
    input->panel = Prog__PanelId(state);
    input->path = StrCopy(&job->arena, state->textReadPath);
    input->name = StrCopy(&job->arena, state->previewPath);
    input->size = state->previewSize;
    input->offset = offset;
    input->line = line;
    input->open = open;
    job->input = input;
    state->textWindowJob = job;
    state->textWindowFrom = offset;
    state->textWindowLine = line;
    state->textWindowOpen = open;
    state->textJump = jump;
    P_JobSubmit(job);
}

// The same, unless one is on its way already or it is the window shown.
function void Prog_RequestTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump)
{
    if (state->textWindowJob || !state->previewWindowed || offset == state->previewOffset || offset >= state->previewSize) return;
    Prog__ReadTextWindow(state, offset, line, open, jump);
}

// A text file too long to hold: its window, its lines counted and searched.

// Whether the start of a file reads as text: no NUL bytes, and nearly all of it UTF-8; the end may cut a character.
function b32 Prog_LooksLikeText(String start)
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

// Puts a big file's window back in place of the lines its filter found, which stay to be shown again for the same filter.
function void Prog_ShowTextWindow(Prog_State *state)
{
    if (!state->preview.textFound) return;
    ++state->inspector.textVersion;
    state->preview.text = state->preview.textSaved.text;
    state->preview.lines = state->preview.textSaved.lines;
    state->preview.lineStates = state->preview.textSaved.states;
    state->preview.lineCount = state->preview.textSaved.count;
    state->preview.numbers = NULL;
    state->preview.kept = state->preview.rows = NULL;
    state->preview.findMatches = NULL;
    state->preview.findCount = 0;
    state->preview.rowColumns = 0;
    state->preview.anchor = state->preview.caret = 0;
    state->preview.textFound = false;
}

// What is read of the big text file the inspector shows a window of: its next window, its lines counted, or those its filter keeps.
typedef struct Prog__TextInput {
    String path;     // where it is read from
    String name;     // and the file shown, whose name says what it is written in
    u64 size;
    u64 offset;      // a window: where it starts
    u64 line;        // the number of the line at `offset`
    u8 open;         // and what the highlighter is inside of there
    String filter;   // a find
    u32 version;     // and which the filter's text is
} Prog__TextInput;

// A window of a text file too big to hold: from the line starting at `offset`, as many whole lines as Prog_TextWindow holds.
function void Prog__TextWindowRun(P_Job *job)
{
    const Prog__TextInput *input = job->input;
    Prog_Preview *result = job->result = ArenaPushStruct(&job->arena, Prog_Preview);
    String read = {0};
    if (P_ReadFileAt(&job->arena, input->path, input->offset, Prog_TextWindow, &read)) {
        result->text = Prog_WholeLines(read, input->offset + read.length >= input->size);
        result->syntax = (u8)Prog_SyntaxForPath(input->name);
        result->lineCount = Prog_TextLines(&job->arena, result->text, (Prog_Syntax)result->syntax, input->open, &result->lines, &result->lineStates);
    }
}

// A big text file's lines, counted in steps of Prog_TextStep: the first line starting in each, its number and the highlighter's state
// there, read through once. A code file's lines are put together across the reads to be highlighted, up to a window's length.
function void Prog__TextIndexRun(P_Job *job)
{
    const Prog__TextInput *input = job->input;
    Prog_TextIndex *index = job->result = ArenaPushStruct(&job->arena, Prog_TextIndex);
    Prog_Syntax syntax = Prog_SyntaxForPath(input->name);
    u64 steps = input->size / Prog_TextStep + 1;
    index->offsets = ArenaPushArray(&job->arena, steps, u64);
    index->numbers = ArenaPushArray(&job->arena, steps, u64);
    index->states = ArenaPushArray(&job->arena, steps, u8);
    Scratch scratch = GetScratchEx(&job->arena);
    Arena carryArena = {0};
    StrBuilder carry = {0};
    u64 at = 0, lineStart = 0, lines = 0, step = 0;
    u8 open = 0;
    b32 failed = false;
    while (at < input->size && !P_IsCancelled(&job->cancelToken)) {
        ArenaMark mark = ArenaGetMark(scratch.arena);
        String chunk = {0};
        if (!P_ReadFileAt(scratch.arena, input->path, at, Prog_TextStep, &chunk) || !chunk.length) {
            failed = true;
            break;
        }
        u64 from = 0;
        for (u64 i = 0; i <= chunk.length; ++i) {
            b32 end = i == chunk.length;
            if (!end && chunk.value[i] != '\n') continue;
            String piece = StrFromTo(chunk, from, (i64)i);
            // A line that goes on in the next read is kept to be put together.
            if (end) {
                if (syntax && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                break;
            }
            // A line ends here: the highlighter goes past it, and the next one starts.
            for (; step < steps && step * Prog_TextStep <= lineStart; ++step) {
                index->offsets[step] = lineStart, index->numbers[step] = lines, index->states[step] = open;
            }
            if (syntax) {
                if (carry.buffer.length && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                open = Prog_SyntaxLine(syntax, carry.buffer.length ? carry.buffer : piece, open, NULL);
                carry = (StrBuilder){0};
                ArenaClear(&carryArena);
            }
            ++lines;
            lineStart = at + i + 1;
            from = i + 1;
        }
        at += chunk.length;
        ArenaRestore(mark);
    }
    if (lineStart < input->size) {
        for (; step < steps && step * Prog_TextStep <= lineStart; ++step) index->offsets[step] = lineStart, index->numbers[step] = lines, index->states[step] = open;
        ++lines;
    }
    index->count = step;
    index->lines = lines;
    index->done = !failed && !P_IsCancelled(&job->cancelToken);
    ArenaRelease(&carryArena);
    ReleaseScratch(scratch);
}

// A big text file's lines the filter keeps, read through once with the highlighter's state at each, up to as much as a window holds.
function void Prog__TextFindRun(P_Job *job)
{
    const Prog__TextInput *input = job->input;
    Prog_FoundLines *found = job->result = ArenaPushStruct(&job->arena, Prog_FoundLines);
    found->version = input->version;
    Prog_Syntax syntax = Prog_SyntaxForPath(input->name);
    String filter = input->filter;
    struct { ArrayHeader header; u32 *v; } starts = {0};
    struct { ArrayHeader header; u64 *v; } numbers = {0};
    struct { ArrayHeader header; u8 *v; } states = {0};
    StrBuilder text = {0};
    Scratch scratch = GetScratchEx(&job->arena);
    Arena carryArena = {0};
    StrBuilder carry = {0};
    u64 at = 0, lines = 0;
    u8 open = 0;
    b32 failed = false;
    while (at < input->size && !found->cut && !P_IsCancelled(&job->cancelToken)) {
        ArenaMark mark = ArenaGetMark(scratch.arena);
        String chunk = {0};
        if (!P_ReadFileAt(scratch.arena, input->path, at, Prog_TextStep, &chunk) || !chunk.length) {
            failed = true;
            break;
        }
        b32 last = at + chunk.length >= input->size;
        u64 from = 0;
        for (u64 i = 0; i <= chunk.length && !found->cut; ++i) {
            b32 end = i == chunk.length;
            if (!end && chunk.value[i] != '\n') continue;
            String piece = StrFromTo(chunk, from, (i64)(end ? i : i + 1));
            // A line that goes on in the next read is put together with it, up to a window's length.
            if (end && !last) {
                if (carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
                break;
            }
            if (carry.buffer.length && carry.buffer.length + piece.length < Prog_TextWindow) StrBuildStr(&carryArena, &carry, piece);
            String line = carry.buffer.length ? carry.buffer : piece;
            from = i + 1;
            if (!line.length) break;
            String bare = line;
            if (bare.length && bare.value[bare.length - 1] == '\n') --bare.length;
            if (bare.length && bare.value[bare.length - 1] == '\r') --bare.length;
            if (Prog_FilterMatch(bare, filter, NULL)) {
                if (text.buffer.length + line.length + 1 >= Prog_TextWindow) {
                    found->cut = true;
                    break;
                }
                ArrayPush(&job->arena, starts, (u32)text.buffer.length);
                ArrayPush(&job->arena, numbers, lines);
                ArrayPush(&job->arena, states, open);
                StrBuildStr(&job->arena, &text, line);
                if (line.value[line.length - 1] != '\n') StrBuildChar(&job->arena, &text, '\n');
            }
            if (syntax) open = Prog_SyntaxLine(syntax, bare, open, NULL);
            carry = (StrBuilder){0};
            ArenaClear(&carryArena);
            ++lines;
            if (end) break;
        }
        at += chunk.length;
        ArenaRestore(mark);
    }
    ArrayPush(&job->arena, starts, (u32)text.buffer.length);
    found->text = text.buffer;
    found->lines = starts.v;
    found->numbers = numbers.v;
    found->states = syntax ? states.v : NULL;
    found->count = (u32)numbers.header.count;
    found->done = !failed && !P_IsCancelled(&job->cancelToken);
    ArenaRelease(&carryArena);
    ReleaseScratch(scratch);
}

// A big file's next window takes the place of the last, in the job's arena; the same line stays at the top, or the window's first does when it
// was gone to, and the selection, of the window before, goes.
function b32 Prog__TextWindowDone(Prog_State *state, P_Job *job)
{
    const Prog__TextInput *input = job->input;
    if (state->preview.textWindowJob == job) state->preview.textWindowJob = NULL;
    const Prog_Preview *window = job->result;
    if (window && window->text.length && state->preview.windowed && StrIsEqual(input->path, state->preview.textReadPath) && !P_IsCancelled(&job->cancelToken)) {
        // The lines the filter found are worked out again over the window when shown.
        Prog_ShowTextWindow(state);
        ArenaRelease(&state->preview.textWindowArena);
        state->preview.textWindowArena = job->arena;
        job->arena = (Arena){0};
        if (state->preview.textJump) state->preview.resetScroll = true;
        else state->preview.textKeepTop = true;
        state->preview.textJump = false;
        ++state->inspector.textVersion;
        state->preview.text = window->text;
        state->preview.lines = window->lines;
        state->preview.lineStates = window->lineStates;
        state->preview.lineCount = window->lineCount;
        state->preview.offset = input->offset;
        state->preview.firstLine = input->line;
        state->preview.kept = state->preview.rows = NULL;
        state->preview.findMatches = NULL;
        state->preview.findCount = 0;
        state->preview.rowColumns = 0;
        state->preview.anchor = state->preview.caret = 0;
        return true;
    }
    return false;
}

function b32 Prog__TextIndexDone(Prog_State *state, P_Job *job)
{
    const Prog__TextInput *input = job->input;
    b32 result = false;
    // The count goes on while its tab is hidden, which then keeps it.
    Prog_Tab *hidden = NULL;
    if (state->preview.textIndexJob == job) state->preview.textIndexJob = NULL;
    for (u32 t = 0; t < state->panel.tabCount && state->panel.tabs && !hidden; ++t) {
        if (t != state->panel.activeTab && state->panel.tabs[t].preview.textIndexJob == job) hidden = &state->panel.tabs[t], hidden->preview.textIndexJob = NULL;
    }
    const Prog_TextIndex *index = job->result;
    if (hidden && index && index->done && hidden->preview.windowed && StrIsEqual(input->path, hidden->preview.textReadPath)) {
        ArenaRelease(&hidden->preview.textIndexArena);
        hidden->preview.textIndexArena = job->arena;
        job->arena = (Arena){0};
        hidden->preview.textIndex = *index;
    } else if (!hidden && index && index->done && state->preview.windowed && StrIsEqual(input->path, state->preview.textReadPath)) {
        ArenaRelease(&state->preview.textIndexArena);
        state->preview.textIndexArena = job->arena;
        job->arena = (Arena){0};
        state->preview.textIndex = *index;
        u64 now = PlatformNowMicroseconds();
        state->preview.took = now - Min(state->preview.submitted, now);
        result = true;
    }
    return result;
}

// Only the latest, which the view shows in place of the window while its filter stays as it was.
function b32 Prog__TextFindDone(Prog_State *state, P_Job *job)
{
    const Prog__TextInput *input = job->input;
    b32 result = false;
    const Prog_FoundLines *found = job->result;
    if (state->preview.textFindJob == job && found && found->done && state->preview.windowed && StrIsEqual(input->path, state->preview.textReadPath)) {
        Prog_ShowTextWindow(state);
        ArenaRelease(&state->preview.textFindArena);
        state->preview.textFindArena = job->arena;
        job->arena = (Arena){0};
        state->preview.textFind = *found;
        result = true;
    }
    if (state->preview.textFindJob == job) state->preview.textFindJob = NULL;
    return result;
}

global const Prog_JobType Prog_TextWindowJob = { .name = "TextWindow", .queue = Prog_Queue_Quick, .run = Prog__TextWindowRun, .done = Prog__TextWindowDone };
global const Prog_JobType Prog_TextIndexJob = { .name = "TextIndex", .queue = Prog_Queue_Quick, .run = Prog__TextIndexRun, .done = Prog__TextIndexDone };
global const Prog_JobType Prog_TextFindJob = { .name = "TextFind", .queue = Prog_Queue_Quick, .run = Prog__TextFindRun, .done = Prog__TextFindDone };

// A job of `type` for the big text file the inspector shows a window of.
function P_Job *Prog__TextJob(Prog_State *state, const Prog_JobType *type)
{
    P_Job *result = Prog_JobCreate(state, type, Prog_PanelId(state));
    Prog__TextInput *input = result->input = ArenaPushStruct(&result->arena, Prog__TextInput);
    input->path = StrCopy(&result->arena, state->preview.textReadPath);
    input->name = StrCopy(&result->arena, state->preview.path);
    input->size = state->preview.size;
    return result;
}

// Counts the lines of the big text file the inspector shows a window of, in a job, for the numbers and the scroll bar of the whole file.
function void Prog_RequestTextIndex(Prog_State *state)
{
    if (state->preview.textIndexJob) P_RequestCancel(&state->preview.textIndexJob->cancelToken);
    state->preview.textIndexJob = Prog__TextJob(state, &Prog_TextIndexJob);
    P_JobSubmit(state->preview.textIndexJob);
}

// Looks through the whole of the big text file the inspector shows a window of, in a job, for the lines its filter keeps.
function void Prog_RequestTextFind(Prog_State *state)
{
    if (state->preview.textFindJob) P_RequestCancel(&state->preview.textFindJob->cancelToken);
    P_Job *job = Prog__TextJob(state, &Prog_TextFindJob);
    Prog__TextInput *input = job->input;
    input->filter = StrCopy(&job->arena, Prog_EditText(&state->preview.filter));
    input->version = state->preview.filter.version;
    state->preview.textFindJob = job;
    state->preview.textFindAsked = state->preview.filter.version;
    P_JobSubmit(job);
}

// Reads the big text file's window from `offset`, the line numbered `line`, which starts inside `open`; `jump` starts the view at its top.
function void Prog__ReadTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump)
{
    P_Job *job = Prog__TextJob(state, &Prog_TextWindowJob);
    Prog__TextInput *input = job->input;
    input->offset = offset;
    input->line = line;
    input->open = open;
    state->preview.textWindowJob = job;
    state->preview.textWindowFrom = offset;
    state->preview.textWindowLine = line;
    state->preview.textWindowOpen = open;
    state->preview.textJump = jump;
    P_JobSubmit(job);
}

// The same, unless one is on its way already or it is the window shown.
function void Prog_RequestTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump)
{
    if (state->preview.textWindowJob || !state->preview.windowed || offset == state->preview.offset || offset >= state->preview.size) return;
    Prog__ReadTextWindow(state, offset, line, open, jump);
}

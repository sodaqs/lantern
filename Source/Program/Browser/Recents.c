// The folders and files opened lately, and the rank each has.

function b32 Prog_PathOnline(const Prog_State *state, String path);

// Which of the recents given are gone.
function void Prog__RecentsCheckRun(P_Job *job)
{
    const ArrayStr *paths = job->input;
    ArrayStr *gone = job->result = ArenaPushStruct(&job->arena, ArrayStr);
    for (u64 i = 0; i < paths->header.count && !P_IsCancelled(&job->cancelToken); ++i) {
        // One on a server is not looked for, which would have to connect to it.
        if (!P_IsServerPath(paths->v[i]) && !P_PathExists(paths->v[i])) ArrayPush(&job->arena, *gone, paths->v[i]);
    }
}

function b32 Prog__RecentsCheckDone(Prog_State *state, P_Job *job)
{
    b32 result = false;
    if (state->browser.recentsCheckJob == job) state->browser.recentsCheckJob = NULL;
    // The recents left out by path, as they may have changed since the check started.
    const ArrayStr *gonePaths = job->result;
    if (gonePaths && gonePaths->header.count) {
        Scratch scratch = GetScratch();
        u64 count = state->browser.recents.header.count, kept = 0;
        String *paths = ArenaPushArray(scratch.arena, Max(count, (u64)1), String);
        Prog_RecentRank *ranks = ArenaPushArray(scratch.arena, Max(count, (u64)1), Prog_RecentRank);
        for (u64 i = 0; i < count; ++i) {
            b32 gone = false;
            for (u64 g = 0; g < gonePaths->header.count && !gone; ++g) gone = StrIsEqual(state->browser.recents.v[i], gonePaths->v[g]);
            if (gone) continue;
            paths[kept] = state->browser.recents.v[i];
            ranks[kept++] = state->browser.recentRanks[i];
        }
        if (kept < count) {
            Prog_SetRecents(state, paths, ranks, kept);
            if (state->options.storeRecents == Prog_StoreRecents_Persistent) Prog_SaveRecents(state);
            result = true;
        }
        ReleaseScratch(scratch);
    }
    if (state->browser.recentsCheckAgain) Prog_CheckRecents(state);
    return result;
}

global const Prog_JobType Prog_RecentsCheckJob = { .name = "RecentsCheck", .queue = Prog_Queue_Long, .run = Prog__RecentsCheckRun, .done = Prog__RecentsCheckDone };

// Checks in a job that the recents are still there, dropping those that are gone. One on a share, or on a drive that is not there now,
// is left alone, as it may only be out of reach for a while.
function void Prog_CheckRecents(Prog_State *state)
{
    state->browser.recentsCheckTime = PlatformNowMicroseconds();
    state->browser.recentsCheckAgain = state->browser.recentsCheckJob != NULL;
    if (state->browser.recentsCheckJob || !state->browser.recents.header.count) return;
    P_Job *job = Prog_JobCreate(state, &Prog_RecentsCheckJob, Prog_JobOwner_Window);
    ArrayStr *paths = job->input = ArenaPushStruct(&job->arena, ArrayStr);
    for (u64 i = 0; i < state->browser.recents.header.count; ++i) {
        String path = state->browser.recents.v[i];
        if (Prog_StartsAt(path, 0, S("//")) || !Prog_PathOnline(state, path)) continue;
        ArrayPush(&job->arena, *paths, StrCopy(&job->arena, path));
    }
    state->browser.recentsCheckJob = job;
    P_JobSubmit(job);
}

// The recents are checked for folders gone at the start and every minute after; opening Go To checks them at once.
function void Prog_RecentsSettle(Prog_State *state)
{
    if (!state->browser.recentsCheckTime || PlatformNowMicroseconds() - state->browser.recentsCheckTime > Millions(60)) Prog_CheckRecents(state);
}

#define Prog_MaxRecents    300
#define Prog_RecentScoreMax 10
// What a first visit scores.
#define Prog_RecentScoreNew 6

// A line each of a recent's path, then after a tab its score, decay, ordinal, whether it is a file and whether it is hidden.
function String Prog_RecentsText(Arena *arena, const Prog_State *state)
{
    StrBuilder text = {0};
    for (u64 i = 0; i < state->browser.recents.header.count; ++i) {
        Prog_RecentRank rank = state->browser.recentRanks[i];
        StrBuildF(arena, &text, "%S\t%u %u %u %u %u\n", state->browser.recents.v[i], (u32)rank.score, (u32)rank.decay, rank.ordinal, (u32)rank.file, (u32)rank.hidden);
    }
    return text.buffer;
}

// Saves the recents as they are now, in the background.
function void Prog_SaveRecents(Prog_State *state)
{
    Scratch scratch = GetScratch();
    Prog_SaveText(state, Prog_RecentsFile, Prog_RecentsText(scratch.arena, state));
    ReleaseScratch(scratch);
}

// Replaces the recents with copies of the `count` at `paths` and `ranks`, ordered best first and cut to the most kept.
function void Prog_SetRecents(Prog_State *state, const String *paths, const Prog_RecentRank *ranks, u64 count)
{
    Scratch scratch = GetScratch();
    u64 *order = ArenaPushArray(scratch.arena, Max(count, (u64)1), u64);
    for (u64 i = 0; i < count; ++i) {
        u64 at = i;
        for (; at > 0; --at) {
            Prog_RecentRank above = ranks[order[at - 1]], rank = ranks[i];
            if (above.score > rank.score || (above.score == rank.score && above.ordinal >= rank.ordinal)) break;
            order[at] = order[at - 1];
        }
        order[at] = i;
    }
    count = Min(count, (u64)Prog_MaxRecents);
    Arena fresh = {0};
    ArrayStr result = {0};
    Prog_RecentRank *kept = ArenaPushArray(&fresh, Max(count, (u64)1), Prog_RecentRank);
    u32 ordinal = 0;
    for (u64 i = 0; i < count; ++i) {
        ArrayPush(&fresh, result, StrCopy(&fresh, paths[order[i]]));
        kept[i] = ranks[order[i]];
        ordinal = Max(ordinal, kept[i].ordinal);
    }
    ArenaRelease(&state->browser.recentArena);
    state->browser.recentArena = fresh;
    state->browser.recents = result;
    state->browser.recentRanks = kept;
    state->browser.recentOrdinal = Max(state->browser.recentOrdinal, ordinal);
    ReleaseScratch(scratch);
}

// Whether the recent at `index` is dimmed as the list dims hidden items; one kept from before that was saved still is by its name.
function b32 Prog_RecentFaded(const Prog_State *state, u64 index)
{
    String name = Prog_FolderName(state->browser.recents.v[index]);
    return state->browser.recentRanks[index].hidden || (name.length && name.value[0] == '.');
}

// Whether `path` is on a drive that is there now. Only a path on a drive letter, or under where Linux mounts removable drives, can be
// missing its drive; before the drives are first listed, none is.
function b32 Prog_PathOnline(const Prog_State *state, String path)
{
    b32 lettered = path.length >= 2 && path.value[1] == ':';
    b32 removable = Prog_StartsAt(path, 0, S("/media/")) || Prog_StartsAt(path, 0, S("/run/media/")) || Prog_StartsAt(path, 0, S("/mnt/"));
    if (!state->sidebar.drives.header.count || !(lettered || removable)) return true;
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) {
        String root = state->sidebar.drives.v[i].path;
        while (root.length && root.value[root.length - 1] == '/') --root.length;
        // A drive's letter has no case anywhere.
        if (path.length >= root.length && (lettered ? Prog_EqualFolded : Prog_PathsEqual)(StrFromTo(path, 0, (i64)root.length), root) && (path.length == root.length || path.value[root.length] == '/')) return true;
    }
    return false;
}

// A recent folder left out of the sidebar and Go To: a hidden one while hidden items are, or one on a drive that is not there now.
function b32 Prog_RecentLeftOut(const Prog_State *state, u64 index)
{
    b32 shows = state->currentPanel == state->activePanel ? state->tab.showHidden : state->panels[state->activePanel].tab.showHidden;
    return (!shows && Prog_RecentFaded(state, index)) || !Prog_PathOnline(state, state->browser.recents.v[index]);
}

// The recents the sidebar and Go To show, as indices into them in their order: the best Prog_ShownRecentCount folders, the three opened last
// always among them, so that a folder just opened shows whatever it ranks.
function u32 Prog_ShownRecents(const Prog_State *state, u64 *indices)
{
    u64 latest[3] = { UINT64_MAX, UINT64_MAX, UINT64_MAX };
    for (u64 i = 0; i < state->browser.recents.header.count; ++i) {
        if (state->browser.recentRanks[i].file || Prog_RecentLeftOut(state, i)) continue;
        u32 ordinal = state->browser.recentRanks[i].ordinal;
        for (u32 at = 0; at < 3; ++at) {
            if (latest[at] != UINT64_MAX && state->browser.recentRanks[latest[at]].ordinal >= ordinal) continue;
            for (u32 move = 2; move > at; --move) latest[move] = latest[move - 1];
            latest[at] = i;
            break;
        }
    }
    u32 count = 0, pending = (u32)((latest[0] != UINT64_MAX) + (latest[1] != UINT64_MAX) + (latest[2] != UINT64_MAX));
    for (u64 i = 0; i < state->browser.recents.header.count && count < Prog_ShownRecentCount; ++i) {
        if (state->browser.recentRanks[i].file || Prog_RecentLeftOut(state, i)) continue;
        b32 last = i == latest[0] || i == latest[1] || i == latest[2];
        if (last) --pending;
        // The ones still to come keep their places.
        if (last || count + pending < Prog_ShownRecentCount) indices[count++] = i;
    }
    return count;
}

// Lines without a rank, from before the recents had one, keep their order as the most opened.
function void Prog_LoadRecents(Prog_State *state)
{
    Scratch scratch = GetScratch();
    Arena lines = {0};
    ArrayStr paths = {0};
    b32 found = false;
    Prog_LoadList(state, Prog_RecentsFile, &lines, &paths, &found);
    u64 count = paths.header.count;
    Prog_RecentRank *ranks = ArenaPushArray(scratch.arena, Max(count, (u64)1), Prog_RecentRank);
    for (u64 i = 0; i < count; ++i) {
        String line = paths.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_None);
        ranks[i] = (Prog_RecentRank){ .ordinal = (u32)(count - i), .score = Prog_RecentScoreMax };
        if (!tab.exists) continue;
        paths.v[i] = StrFromTo(line, 0, (i64)tab.value);
        String numbers = StrFrom(line, tab.value + 1);
        u64 values[5] = {0};
        for (u32 n = 0; n < 5 && Prog_TakeNumber(&numbers, &values[n]); ++n) {}
        ranks[i] = (Prog_RecentRank){ .ordinal = (u32)values[2], .score = (u8)Min(values[0], (u64)Prog_RecentScoreMax), .decay = (u8)Min(values[1], (u64)10),
                                      .file = values[3] != 0, .hidden = values[4] != 0 };
    }
    state->browser.recentOrdinal = 0;
    Prog_SetRecents(state, paths.v, ranks, count);
    ArenaRelease(&lines);
    ReleaseScratch(scratch);
}

// Counts `path` opened among the recents, and saves them when they are kept across runs.
function void Prog_AddRecent(Prog_State *state, String path, b32 file, b32 hidden)
{
    if (state->options.storeRecents == Prog_StoreRecents_Never) return;
    Scratch scratch = GetScratch();
    u64 count = state->browser.recents.header.count;
    String *paths = ArenaPushArray(scratch.arena, count + 1, String);
    Prog_RecentRank *ranks = ArenaPushArray(scratch.arena, count + 1, Prog_RecentRank);
    if (count) {
        MemCopy(paths, state->browser.recents.v, count * sizeof(String));
        MemCopy(ranks, state->browser.recentRanks, count * sizeof(Prog_RecentRank));
    }
    u64 at = 0;
    while (at < count && !StrIsEqual(paths[at], path)) ++at;
    if (at == count) ranks[count++] = (Prog_RecentRank){ .score = Prog_RecentScoreNew - 1 };
    paths[at] = path;
    ranks[at].score = (u8)Min(ranks[at].score + 1, Prog_RecentScoreMax);
    ranks[at].decay = 0;
    ranks[at].ordinal = ++state->browser.recentOrdinal;
    ranks[at].file = (b8)file;
    ranks[at].hidden = (b8)hidden;
    // Every tenth open, all the others drop a point, so that those no longer opened make way.
    if (ranks[at].ordinal % 10 == 0) {
        for (u64 i = 0; i < count; ++i) if (i != at && ranks[i].score) --ranks[i].score;
    }
    Prog_SetRecents(state, paths, ranks, count);
    ReleaseScratch(scratch);
    if (state->options.storeRecents == Prog_StoreRecents_Persistent) Prog_SaveRecents(state);
}

// The recents right inside `folder` were shown there without being opened, but for `from`, the one just left.
function void Prog_DecayRecents(Prog_State *state, String folder, String from)
{
    b32 changed = false;
    for (u64 i = 0; i < state->browser.recents.header.count; ++i) {
        String path = state->browser.recents.v[i];
        if (StrIsEqual(path, from) || !StrIsEqual(Prog_UpPath(path), folder)) continue;
        Prog_RecentRank *rank = &state->browser.recentRanks[i];
        if (rank->decay < 10) ++rank->decay;
        else if (rank->score) --rank->score;
        changed = true;
    }
    if (!changed) return;
    Prog_SetRecents(state, state->browser.recents.v, state->browser.recentRanks, state->browser.recents.header.count);
    if (state->options.storeRecents == Prog_StoreRecents_Persistent) Prog_SaveRecents(state);
}

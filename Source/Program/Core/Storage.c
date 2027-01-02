// The lists kept in files of the settings folder, a line for each item.

// The save slot of each list file.
function u32 Prog__SaveSlot(String file)
{
    return StrIsEqual(file, Prog_RecentsFile) ? 1 : StrIsEqual(file, Prog_FolderViewsFile) ? 2 : StrIsEqual(file, Prog_MenuPinsFile) ? 3 : StrIsEqual(file, Prog_QuickCommandsFile) ? 4
         : StrIsEqual(file, Prog_MutedNoticesFile) ? 5 : StrIsEqual(file, Prog_MenuHiddenFile) ? 6 : StrIsEqual(file, Prog_MenuOrderFile) ? 7 : StrIsEqual(file, Prog_TorrentsFile) ? 8
         : StrIsEqual(file, Prog_PlacesHiddenFile) ? 9 : StrIsEqual(file, Prog_PlacesOrderFile) ? 10 : StrIsEqual(file, Prog_UserGroupsFile) ? 11 : StrIsEqual(file, Prog_ServersFile) ? 12 : 0;
}

// Replaces `list` with copies of the `count` strings at `items`, in a fresh arena.
function void Prog_SetList(Arena *arena, ArrayStr *list, const String *items, u64 count)
{
    Arena fresh = {0};
    ArrayStr result = {0};
    for (u64 i = 0; i < count; ++i) ArrayPush(&fresh, result, StrCopy(&fresh, items[i]));
    ArenaRelease(arena);
    *arena = fresh;
    *list = result;
}

function String Prog_ListText(Arena *arena, ArrayStr list)
{
    StrBuilder text = {0};
    for (u64 i = 0; i < list.header.count; ++i) {
        StrBuildStr(arena, &text, list.v[i]);
        StrBuildChar(arena, &text, '\n');
    }
    return text.buffer;
}

typedef struct Prog__SaveInput {
    String path, text;
    u32 slot;
} Prog__SaveInput;

function void Prog__SaveRun(P_Job *job)
{
    const Prog__SaveInput *input = job->input;
    P_FileError *error = job->result = ArenaPushStruct(&job->arena, P_FileError);
    *error = P_WriteFile(&job->arena, input->path, input->text);
}

// The list as it became while it was being saved goes next.
function b32 Prog__SaveDone(Prog_State *state, P_Job *job)
{
    const Prog__SaveInput *input = job->input;
    const P_FileError *error = job->result;
    P_Job *next = state->saves.next[input->slot];
    state->saves.next[input->slot] = NULL;
    state->saves.saving[input->slot] = next != NULL;
    if (next) P_JobSubmit(next);
    if (!error || !error->code) return false;
    Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog_FolderName(input->path)), error->message);
    return true;
}

global const Prog_JobType Prog_SaveJob = { .name = "Save", .queue = Prog_Queue_Quick, .run = Prog__SaveRun, .done = Prog__SaveDone };

// Saves `text` as `file` of the settings folder, in the background.
function void Prog_SaveText(Prog_State *state, String file, String text)
{
    if (!state->configDirectory.length) return;
    u32 which = Prog__SaveSlot(file);
    P_Job *job = Prog_JobCreate(state, &Prog_SaveJob, Prog_JobOwner_Window);
    Prog__SaveInput *input = job->input = ArenaPushStruct(&job->arena, Prog__SaveInput);
    input->slot = which;
    input->path = Prog_JoinPath(&job->arena, state->configDirectory, file);
    input->text = StrCopy(&job->arena, text);
    // One that changes while it is being saved waits as it is now, in place of an earlier one that waits.
    if (state->saves.saving[which]) {
        P_JobRelease(state->saves.next[which]);
        state->saves.next[which] = job;
        return;
    }
    state->saves.saving[which] = true;
    P_JobSubmit(job);
}

function void Prog_SaveList(Prog_State *state, String file, ArrayStr list)
{
    Scratch scratch = GetScratch();
    u32 which = Prog__SaveSlot(file);
    // The menu items are saved by their English text, which any language finds.
    if (which == 3 || which == 6 || which == 7) {
        String *english = ArenaPushArray(scratch.arena, list.header.count + 1, String);
        for (u64 i = 0; i < list.header.count; ++i) english[i] = Prog_Untr(list.v[i]);
        list.v = english;
    }
    Prog_SaveText(state, file, Prog_ListText(scratch.arena, list));
    ReleaseScratch(scratch);
}

// The files chosen for the download of the .torrent at `path` when it last started, empty for all of them or for one not noted.
function String Prog_SavedSelection(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->torrents.v.header.count; ++i) {
        String line = state->torrents.v.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (StrIsEqual(StrFromTo(line, 0, (i64)tab.value), path)) return StrFrom(line, Min(tab.value + 1, line.length));
    }
    return (String){0};
}

function void Prog_LoadList(Prog_State *state, String file, Arena *arena, ArrayStr *list, b32 *found)
{
    Scratch scratch = GetScratch();
    String text = {0};
    *found = P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, file), &text);
    ArrayStr lines = StrSplit(scratch.arena, text, '\n');
    u64 kept = 0;
    for (u64 i = 0; i < lines.header.count; ++i) {
        String line = lines.v[i];
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        if (line.length) lines.v[kept++] = line;
    }
    Prog_SetList(arena, list, lines.v, kept);
    ReleaseScratch(scratch);
}

// The palette's Quick group before anything is starred: the most used commands.
function void Prog_DefaultQuick(Prog_State *state)
{
    local_persist const String quick[] = {
        SInit("ToggleExpandFolder"), SInit("TogglePreview"), SInit("SplitRight"), SInit("SplitBottom"), SInit("TabNew"), SInit("TabClose"), SInit("OpenOptions"), SInit("ToggleHidden"),
    };
    Prog_SetList(&state->palette.quickArena, &state->palette.quickCommands, quick, CArrayCount(quick));
}

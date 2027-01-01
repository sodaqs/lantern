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
    P_Job *next = state->saveNext[input->slot];
    state->saveNext[input->slot] = NULL;
    state->saving[input->slot] = next != NULL;
    if (next) P_JobSubmit(next);
    if (!error || !error->code) return false;
    Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog_FolderName(input->path)), error->message);
    return true;
}

global const Prog_JobType Prog_SaveJob = { .name = "Save", .queue = Prog_Queue_Quick, .run = Prog__SaveRun, .done = Prog__SaveDone };

function void Prog_SaveList(Prog_State *state, String file, ArrayStr list)
{
    if (!state->configDirectory.length) return;
    u32 which = Prog__SaveSlot(file);
    P_Job *job = Prog_JobCreate(state, &Prog_SaveJob, Prog_JobOwner_Window);
    Prog__SaveInput *input = job->input = ArenaPushStruct(&job->arena, Prog__SaveInput);
    input->slot = which;
    input->path = Prog_JoinPath(&job->arena, state->configDirectory, file);
    // The menu items are saved by their English text, which any language finds.
    if (which == 3 || which == 6 || which == 7) {
        String *english = ArenaPushArray(&job->arena, list.header.count + 1, String);
        for (u64 i = 0; i < list.header.count; ++i) english[i] = Prog_Untr(list.v[i]);
        list.v = english;
    }
    input->text = which == 1 ? Prog_RecentsText(&job->arena, state) : Prog_ListText(&job->arena, list);
    // One that changes while it is being saved waits as it is now, in place of an earlier one that waits.
    if (state->saving[which]) {
        P_JobRelease(state->saveNext[which]);
        state->saveNext[which] = job;
        return;
    }
    state->saving[which] = true;
    P_JobSubmit(job);
}

// The files chosen for the download of the .torrent at `path` when it last started, empty for all of them or for one not noted.
function String Prog_SavedSelection(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->torrents.header.count; ++i) {
        String line = state->torrents.v[i];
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
    Prog_SetList(&state->quickArena, &state->quickCommands, quick, CArrayCount(quick));
}

function u64 Prog__HashText(u64 hash, String text)
{
    for (u64 i = 0; i < text.length; ++i) hash = (hash ^ (u8)text.value[i]) * UINT64_C(1099511628211);
    return (hash ^ 0xFF) * UINT64_C(1099511628211);
}

// What Settings.conf, the custom schemes' files and the chosen language's file hold, as a hash, which tells whether any has changed since they
// were applied, as when Matugen renders a scheme again for a new wallpaper.
function u64 Prog_SettingsHash(Prog_State *state, String *settings, Arena *arena)
{
    *settings = (String){0};
    u64 hash = UINT64_C(14695981039346656037);
    if (!state->configDirectory.length) return hash;
    P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, S("Settings.conf")), settings);
    hash = Prog__HashText(hash, *settings);
    P_DirectoryResult listing = P_EnumerateDirectory(arena, state->configDirectory, NULL);
    u64 extension = Prog_SchemeExtension.length;
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        String file = listing.files.v[i].name, text = {0};
        if (listing.files.v[i].kind != P_FileKind_File || file.length <= extension || !Prog_EqualFolded(StrFrom(file, file.length - extension), Prog_SchemeExtension)) continue;
        P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, file), &text);
        hash = Prog__HashText(Prog__HashText(hash, file), text);
    }
    // The chosen language's own file, which applies again once saved.
    String language = {0};
    if (state->language.length) {
        P_ReadFile(arena, Prog_JoinPath(arena, state->configDirectory, StrFormat(arena, "%S.lang", StrMake(state->language.text, state->language.length))), &language);
    }
    return Prog__HashText(hash, language);
}

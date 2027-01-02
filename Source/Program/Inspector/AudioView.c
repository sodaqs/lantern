// An audio file in the inspector: its cover and its tags, for one file or several.

// The audio files whose cover or tags a job is about.
typedef struct Prog__AudioInput {
    String folder;          // those of it, when they are most of its files; empty for `paths`
    String *paths;
    u64 count;
    String title, pictures; // the dialog's that asks for a cover, and what it calls pictures
} Prog__AudioInput;

function void Prog__PickCoverRun(P_Job *job)
{
    const Prog__AudioInput *input = job->input;
    String *picked = job->result = ArenaPushStruct(&job->arena, String);
    *picked = P_PickFile(&job->arena, input->title, input->pictures, S("*.jpg *.jpeg *.png *.webp *.bmp *.gif *.tif *.tiff"));
}

function b32 Prog__PickCoverDone(Prog_State *state, P_Job *job)
{
    const Prog__AudioInput *input = job->input;
    const String *picked = job->result;
    state->inspector.pickingCover = false;
    if (picked && picked->length) Prog_SetCover(state, input->paths, input->count, *picked);
    return false;
}

function void Prog__BulkTagsRun(P_Job *job)
{
    const Prog__AudioInput *input = job->input;
    Prog_BulkTags *bulk = job->result = ArenaPushStruct(&job->arena, Prog_BulkTags);
    String *paths = input->paths;
    u64 count = input->folder.length ? Prog_FolderAudio(&job->arena, input->folder, &job->cancelToken, &paths) : input->count;
    if (count) Prog_ReadBulkTags(&job->arena, paths, count, &job->cancelToken, Prog_CoverSide, bulk);
}

// Only the latest one is shown, its arena kept for what it read.
function b32 Prog__BulkTagsDone(Prog_State *state, P_Job *job)
{
    const Prog_BulkTags *bulk = job->result;
    if (job != state->inspector.bulkJob || !bulk || P_IsCancelled(&job->cancelToken)) return false;
    state->inspector.bulkJob = NULL;
    ArenaRelease(&state->inspector.bulkArena);
    state->inspector.bulkArena = job->arena;
    job->arena = (Arena){0};
    state->inspector.bulk = *bulk;
    R_TextureRelease(state->inspector.bulkCover);
    state->inspector.bulkCover = bulk->coverPixels ? R_TextureCreateRGBA(bulk->coverWidth, bulk->coverHeight, bulk->coverPixels) : (R_TextureHandle){0};
    if (state->inspector.bulkCover.u64[0]) R_TextureSmooth(state->inspector.bulkCover);
    return true;
}

global const Prog_JobType Prog_PickCoverJob = { .name = "PickCover", .queue = Prog_Queue_Quick, .run = Prog__PickCoverRun, .done = Prog__PickCoverDone };
global const Prog_JobType Prog_BulkTagsJob = { .name = "BulkTags", .queue = Prog_Queue_Long, .run = Prog__BulkTagsRun, .done = Prog__BulkTagsDone };

// A job of `type` for the audio files `paths`.
function P_Job *Prog__AudioJob(Prog_State *state, const Prog_JobType *type, const String *paths, u64 count)
{
    P_Job *result = Prog_JobCreate(state, type, Prog_JobOwner_Window);
    Prog__AudioInput *input = result->input = ArenaPushStruct(&result->arena, Prog__AudioInput);
    input->paths = ArenaPushArray(&result->arena, Max(count, (u64)1), String);
    input->count = count;
    for (u64 i = 0; i < count; ++i) input->paths[i] = StrCopy(&result->arena, paths[i]);
    return result;
}

// Asks for a picture with the system's dialog, in a job as it waits for the answer, to be the cover of the audio files `paths`.
function void Prog_PickCover(Prog_State *state, const String *paths, u64 count)
{
    if (!count) return;
    P_Job *job = Prog__AudioJob(state, &Prog_PickCoverJob, paths, count);
    Prog__AudioInput *input = job->input;
    input->title = StrCopy(&job->arena, Tr("Choose the album cover"));
    input->pictures = StrCopy(&job->arena, Tr("Pictures"));
    state->inspector.pickingCover = true;
    P_JobSubmit(job);
}

// The format the inspector's convert row offers for the files it is on, the several sharing their tags or the one shown.
function u32 Prog_InspectorConvertFormat(const Prog_State *state)
{
    if (state->inspector.bulk.count) return Prog_ConvertFormat(state->options.audioFormat, state->inspector.bulk.paths, state->inspector.bulk.count);
    return Prog_ConvertFormat(state->options.audioFormat, &state->preview.path, 1);
}

// Whether the audio field `field` holds a value too long to edit, which is shown but left as it is.
function b32 Prog_TagFieldLocked(const Prog_State *state, u32 field)
{
    if (field >= Prog_TagFieldBulk) return ((state->inspector.bulk.cut & ~state->inspector.bulk.mixed) >> (field - Prog_TagFieldBulk)) & 1;
    return field && field <= Prog_AudioTagCount && ((state->preview.tags.cut >> (field - 1)) & 1);
}

// Starts reading the tags shared by the audio files the active panel's inspector is on, when they are another set than those read: two or
// more selected, else those of the folder it shows, when they are most of its files; none without FFmpeg.
function void Prog_UpdateBulk(Prog_State *state)
{
    Prog_LookUpPrograms(state);
    Scratch scratch = GetScratch();
    ArrayStr paths = {0};
    String folder = {0};
    b32 shown = state->preview.shown && state->programs.ffmpeg && !state->panel.loading && !Prog_Distant(state);
    if (shown && state->tab.selectedCount >= 2) {
        Prog_FindAudioRows(state);
        for (u64 i = 0; i < state->tab.directory.audioCount && paths.header.count <= Prog_MaxBulkFiles; ++i) {
            const Prog_Entry *entry = &state->tab.directory.entries[state->tab.directory.audioRows[i]];
            if (entry->selected) ArrayPush(scratch.arena, paths, Prog_JoinPath(scratch.arena, state->tab.directory.path, entry->file.name));
        }
        if (paths.header.count < 2 || paths.header.count > Prog_MaxBulkFiles) paths = (ArrayStr){0};
    }
    if (shown && !paths.header.count && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count &&
        state->tab.directory.entries[state->tab.focusedRow].file.kind == P_FileKind_Directory) {
        folder = Prog_JoinPath(scratch.arena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    }
    // The set by its paths, or its folder's; 0 for none.
    u64 key = folder.length ? MapHashBytes(folder.value, folder.length) ^ 1 : 0;
    for (u64 i = 0; i < paths.header.count; ++i) key = key * 31 + MapHashBytes(paths.v[i].value, paths.v[i].length);
    if (key == UINT64_MAX) key = 1;
    if (key != state->inspector.bulkKey || state->inspector.bulkStale) {
        // Read again after a write, the tags shown stay until the new ones come, so that a tag typed meanwhile still has its files.
        b32 again = key == state->inspector.bulkKey;
        state->inspector.bulkKey = key;
        state->inspector.bulkStale = false;
        if (state->inspector.bulkJob) P_RequestCancel(&state->inspector.bulkJob->cancelToken);
        state->inspector.bulkJob = NULL;
        if (!again) {
            ArenaClear(&state->inspector.bulkArena);
            state->inspector.bulk = (Prog_BulkTags){0};
            R_TextureRelease(state->inspector.bulkCover);
            state->inspector.bulkCover = (R_TextureHandle){0};
        }
        if (key) {
            P_Job *job = Prog__AudioJob(state, &Prog_BulkTagsJob, paths.v, paths.header.count);
            ((Prog__AudioInput *)job->input)->folder = StrCopy(&job->arena, folder);
            state->inspector.bulkJob = job;
            P_JobSubmit(job);
        }
    }
    ReleaseScratch(scratch);
}

// Saves what was typed into the inspector's audio file's tag when `keep` says so and it changed, with what plays of the file stopped, as
// the file is written anew; a tag emptied is taken away.
function void Prog_EndTagEdit(Prog_State *state, b32 keep)
{
    u32 field = state->inspector.tagField;
    state->inspector.tagField = 0;
    String text = Prog_EditText(&state->inspector.tagEdit), before = Prog_EditText(&state->inspector.tagBefore);
    if (!keep || !field || StrIsEqual(text, before)) return;
    // The folder's name is a setting; one emptied, or the format's own, goes back to following the format.
    if (field == Prog_TagFieldFolder) {
        String own = Prog_AudioFolder(Prog_InspectorConvertFormat(state), (String){0}), name = Prog_TrimSpaces(text);
        b32 invalid = false;
        // Nor only dots, which name the folder itself or the one above.
        b32 dots = name.length != 0;
        for (u64 i = 0; i < name.length; ++i) invalid |= name.value[i] == '/' || name.value[i] == '\\' || name.value[i] == ':', dots &= name.value[i] == '.';
        invalid |= dots;
        if (invalid) {
            Prog_Notify(state, Prog_NoticeKind_Warning, S("audio.folder"), Tr("Not a folder's name"), Tr("A folder's name has no slashes or colons in it, and is not only dots."));
            return;
        }
        Prog_WriteSetting(state, S("audio.folder"), StrIsEqual(name, own) ? (String){0} : name);
        return;
    }
    u32 tag = field >= Prog_TagFieldBulk ? field - Prog_TagFieldBulk : field - 1;
    if (tag >= Prog_AudioTagCount) return;
    Scratch scratch = GetScratch();
    String path = StrCopy(scratch.arena, StrMake((const char *)state->inspector.tagPath, state->inspector.tagPathLength));
    // A shared tag goes into every one of the files.
    const String *paths = field >= Prog_TagFieldBulk ? state->inspector.bulk.paths : &path;
    u64 count = field >= Prog_TagFieldBulk ? state->inspector.bulk.count : 1;
    // A tab would end the line's value early, as the tags go to the job a "key\tvalue" line each.
    StrBuilder value = {0};
    for (u64 i = 0; i < text.length; ++i) StrBuildChar(scratch.arena, &value, text.value[i] == '\t' ? ' ' : text.value[i]);
    for (u64 i = 0; i < count; ++i) if (state->player.job && state->player.hash == MapHashBytes(paths[i].value, paths[i].length)) Prog_StopPlayer(state);
    // An emptied value is written as nothing, which a tag can be, as it takes the tag away.
    String changes = StrFormat(scratch.arena, "%S\t%S", Prog_AudioTagKeys[tag], value.buffer);
    if (count) Prog_StartTransfer(state, Prog_TransferOp_AudioTags, paths, count, Prog_ParentPath(paths[0]), changes);
    ReleaseScratch(scratch);
}

// Makes the picture at `picture` the cover of the audio files `paths`, in place of any they have; those that take no cover keep their own.
function void Prog_SetCover(Prog_State *state, const String *paths, u64 count, String picture)
{
    const String pictures[] = { S("jpg"), S("jpeg"), S("png"), S("webp"), S("bmp"), S("gif"), S("tif"), S("tiff") };
    u64 holding = 0;
    for (u64 i = 0; i < count; ++i) holding += Prog_AudioHoldsCover(paths[i]) ? 1 : 0;
    if (!holding || !Prog_HasExtension(picture, pictures, CArrayCount(pictures))) {
        Prog_Notify(state, Prog_NoticeKind_Warning, S("cover.kind"), Tr("Not a cover"), Tr("Drop a picture on an MP3, FLAC or M4A file's cover."));
        return;
    }
    // The files, then the picture after them, as the job takes it.
    Scratch scratch = GetScratch();
    String *given = ArenaPushArray(scratch.arena, count + 1, String);
    for (u64 i = 0; i < count; ++i) {
        given[i] = StrCopy(scratch.arena, paths[i]);
        if (state->player.job && state->player.hash == MapHashBytes(given[i].value, given[i].length)) Prog_StopPlayer(state);
    }
    given[count] = StrCopy(scratch.arena, picture);
    Prog_StartTransfer(state, Prog_TransferOp_AudioTags, given, count + 1, Prog_ParentPath(given[0]), (String){0});
    ReleaseScratch(scratch);
}

// Puts `picture`, dropped on the cover of the audio file or files the last build showed it over, in its place; false when it was over none.
function b32 Prog_TakeCoverDrop(Prog_State *state, String picture)
{
    String file = StrMake((const char *)state->inspector.coverDrop, state->inspector.coverDropLength);
    if (state->inspector.coverDropBulk) Prog_SetCover(state, state->inspector.bulk.paths, state->inspector.bulk.count, picture);
    else if (file.length) Prog_SetCover(state, &file, 1, picture);
    return state->inspector.coverDropBulk || file.length;
}

// A drop goes where the build before it showed it would. Whether that is a cover.
function b32 Prog_KeepCoverDrop(Prog_State *state)
{
    MemCopy(state->inspector.coverDrop, state->inspector.coverDropShown, state->inspector.coverDropShownLength);
    state->inspector.coverDropLength = state->inspector.coverDropShownLength;
    state->inspector.coverDropBulk = state->inspector.coverDropBulkShown;
    return state->inspector.coverDropLength || state->inspector.coverDropBulk;
}

// The tags `changes`, a "key\tvalue" line each, or without any the cover of the audio files `paths` are saved, or failed to be. A file whose tags
// changed shows them where it shows, as its listing's own changes leave the inspector be; one whose cover changed, or that failed, is read again.
function void Prog_TagsSaved(Prog_State *state, const String *paths, u64 count, String changes, b32 failed)
{
    state->inspector.bulkStale = true;
    ArrayStr lines = StrSplit(&state->frameArena, changes, '\n');
    u32 current = state->currentPanel;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        Prog_UsePanel(state, panel);
        for (u64 i = 0; i < count; ++i) {
            // A tab not shown that shows the file reads it again once shown.
            for (u32 t = 0; t < state->panel.tabCount && state->panel.tabs; ++t) {
                if (t != state->panel.activeTab && StrIsEqual(state->panel.tabs[t].preview.path, paths[i])) state->panel.tabs[t].preview.path = (String){0};
            }
            if (!StrIsEqual(state->preview.path, paths[i])) continue;
            // One being read meanwhile may have read it before it changed, so it is read again too.
            if (state->preview.job && ((const Prog_PreviewInput *)state->preview.job->input)->again) {
                P_RequestCancel(&state->preview.job->cancelToken);
                state->preview.job = NULL;
                state->preview.stamp = 0;
            }
            if (failed || !changes.length || state->preview.job) {
                state->preview.path = (String){0};
                continue;
            }
            for (u64 c = 0; c < lines.header.count; ++c) {
                Index tab = StrIndexChar(lines.v[c], '\t', SSF_None);
                for (u32 t = 0; tab.exists && t < Prog_AudioTagCount; ++t) {
                    if (StrIsEqual(StrFromTo(lines.v[c], 0, (i64)tab.value), Prog_AudioTagKeys[t])) state->preview.tags.values[t] = StrCopy(&state->preview.arena, StrFrom(lines.v[c], tab.value + 1));
                }
            }
        }
    }
    Prog_UsePanel(state, current);
}

// An audio file's cover in a `side` square, or a frame with a picture's icon where it has none; a drag over it outlines it, and drops its
// picture there as the cover.
function void Prog__InspectorCover(Prog_State *state, R_TextureHandle texture, b32 shared, f32 side, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextPrefWidth(UI_Pixels(side));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_SetNextCornerRadius(floorf(4.8f * s + 0.5f));
    UI_SetNextBorderThickness(MaxF32(m->stroke, floorf(1.6f * s + 0.5f)));
    UI_Block *cover = UI_AddBlockFromKey(UI_KeyFromStr(0, shared ? S("InspectorCover/Shared") : S("InspectorCover")), 0);
    b32 dragged = P_DropPending() && UI_Contains(cover->rect, UI->mouse) && !Prog_Distant(state);
    b32 over = dragged && (shared ? state->inspector.bulk.coverable != 0 : Prog_AudioHoldsCover(state->preview.path));
    if (over && shared) state->inspector.coverDropBulkShown = true;
    else if (over) {
        state->inspector.coverDropShownLength = (u32)Min(state->preview.path.length, sizeof(state->inspector.coverDropShown));
        MemCopy(state->inspector.coverDropShown, state->preview.path.value, state->inspector.coverDropShownLength);
    }
    b32 has = texture.u64[0] != 0;
    UI_Key saveKey = 0;
    cover->props.colors =(UI_Colors){ .background = has ? (R_Color){0} : theme->track, .border = over ? theme->accent : theme->tabBorder };
    cover->flags |= UI_Flag_DrawBorder | UI_Flag_Clip | (has ? 0 : UI_Flag_DrawBackground);
    UI_Parent(cover) {
        if (has) {
            UI_SetNextPrefWidth(UI_Pixels(side));
            UI_SetNextPrefHeight(UI_Pixels(side));
            UI_SetNextImage(texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ side, side }, (R_Color){ 1, 1, 1, 1 });
            UI_AddBlock(UI_Flag_DrawImage);
            // A file's own cover is saved as a picture beside it from the button in its corner, dark under a light arrow whatever the cover's colors.
            if (!shared && state->preview.tags.cover.length && !Prog_Distant(state)) {
                f32 size = floorf(20.8f * s + 0.5f), edge = floorf(3.2f * s + 0.5f);
                saveKey = UI_KeyFromStr(0, S("InspectorSaveCover"));
                b32 hot = UI->hotKey == saveKey;
                UI_SetNextFloatingOffset((UI_Vec2){ side - size - edge, side - size - edge });
                UI_SetNextPrefWidth(UI_Pixels(size));
                UI_SetNextPrefHeight(UI_Pixels(size));
                UI_SetNextCornerRadius(size * 0.5f);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextText(Icon_Download);
                UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, hot ? 0.85f : 0.6f }, .text = { 1, 1, 1, hot ? 1.0f : 0.85f } });
                UI_Interaction save = UI_InteractionFromBlock(UI_AddBlockFromKey(saveKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText | UI_Flag_LeftMouseClickable));
                if (save.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorSaveCover, 0, 0, save.clickOrder);
                if (hot) Prog_PopupTooltip(state, Tr("Save the album cover as a picture beside the file."));
            }
        } else {
            Prog_IconBlock(Icon_Image, side, side, over ? theme->accent : theme->iconDisabled, 0.5f, m);
        }
    }
    // It takes the pointer, which a tooltip needs, though a press does nothing.
    // A click asks for the picture, where the files take one.
    b32 takes = !Prog_Distant(state) && (shared ? state->inspector.bulk.coverable != 0 : Prog_AudioHoldsCover(state->preview.path));
    cover->flags |= UI_Flag_LeftMouseClickable;
    UI_Interaction press = UI_InteractionFromBlock(cover);
    if (press.clicked && takes) Prog_QueueCommand(state, Prog_CommandKind_InspectorPickCover, shared ? 1 : 0, 0, press.clickOrder);
    if (!P_DropPending() && UI->hotKey == cover->key && !UI->activeKey && takes) Prog_PopupTooltip(state, has ? Tr("Click, or drop a picture here, to replace the album cover.") : Tr("Click, or drop a picture here, to add an album cover."));
    UI_SetNextPrefWidth(UI_Pixels(m->inset));
    UI_SetNextPrefHeight(UI_Pixels(side));
    UI_AddBlock(0);
}

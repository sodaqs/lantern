// What the commands of the inspector do.

function void Prog_OnTogglePreview(Prog_State *state, const Prog_Command *command)
{
    // The shown tab's own; from inside an inspector's folder list, its owner's.
    u64 owner = state->panels[state->currentPanel].inspectorOf;
    u32 back = state->currentPanel;
    if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog_UsePanel(state, Prog_PanelIndex(state, owner));
    state->previewShown = !state->previewShown;
    // What the inspector played stops with it, as nothing else shows it or pauses it.
    if (!state->previewShown) Prog_StopPlayer(state);
    Prog_UsePanel(state, back);
}

// A document's prose wraps by its own switch, so that unwrapping one leaves code files as they were.
function void Prog_OnInspectorToggleWordWrap(Prog_State *state, const Prog_Command *command)
{
    if (state->previewDocument) state->documentUnwrapped = !state->documentUnwrapped;
    else state->inspectorWrap = !state->inspectorWrap;
}

// The usage of the folder shown is scanned as it shows, and again when asked.
function void Prog_OnInspectorToggleUsage(Prog_State *state, const Prog_Command *command) { state->inspectorUsage = !state->inspectorUsage; }

function void Prog_OnInspectorUsageShowInFolder(Prog_State *state, const Prog_Command *command)
{
    String chosen = Prog_UsageChosen(state, &state->frameArena, true);
    if (chosen.length) Prog_ShowInFolder(state, chosen, true);
}

function void Prog_OnInspectorUsageTrash(Prog_State *state, const Prog_Command *command)
{
    state->usageMenu = true;
    Prog_FileCommand(state, command->kind == Prog_CommandKind_InspectorUsageTrash ? Prog_CommandKind_Trash : Prog_CommandKind_SelectionDelete);
    state->usageMenu = false;
}

function void Prog_OnInspectorUsageRescan(Prog_State *state, const Prog_Command *command)
{
    u64 owner = state->panels[state->currentPanel].inspectorOf;
    u32 back = state->currentPanel;
    if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog_UsePanel(state, Prog_PanelIndex(state, owner));
    if (state->usage.path.length) Prog_RequestUsage(state, state->usage.path, true);
    Prog_UsePanel(state, back);
}

function void Prog_OnInspectorToggleHex(Prog_State *state, const Prog_Command *command)
{
    // The file is read again, the other way.
    state->inspectorHex = !state->inspectorHex;
    state->previewPath = (String){0};
}

function void Prog_OnInspectorToggleDetails(Prog_State *state, const Prog_Command *command) { state->inspectorDetails = !state->inspectorDetails; }

function void Prog_OnInspectorChangeLayout(Prog_State *state, const Prog_Command *command)
{
    state->inspectorLayout = state->inspectorBelow ? Prog_InspectorLayout_Right : Prog_InspectorLayout_Below;
}

function void Prog_OnInspectorSetLayout(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_InspectorLayout_Count) state->inspectorLayout = (u8)command->row;
}

function void Prog_OnInspectorStartFilter(Prog_State *state, const Prog_Command *command)
{
    // A folder's list filters as the panel's does, with the keyboard in it.
    u32 inner = state->previewFolder ? Prog_InspectorPanel(state, state->panels[state->currentPanel].id, false) : UINT32_MAX;
    if (inner != UINT32_MAX) {
        Prog_ActivatePanel(state, inner);
        state->filtering = true;
        return;
    }
    // A click in the box, row 1, keeps whichever it does.
    b32 find = command->kind == Prog_CommandKind_InspectorStartFind || (command->row == 1 && state->inspectorFind);
    if (find != state->inspectorFind) {
        state->inspectorFind = find;
        state->findPick = find;
        state->previewKept = state->previewRows = NULL;
    }
    state->inspectorFiltering = true;
    state->inspectorFilter.anchor = 0;
    state->inspectorFilter.cursor = state->inspectorFilter.length;
}

// In the hex view the box finds, and keeps the keyboard for the next one.
function void Prog_OnInspectorApplyFilter(Prog_State *state, const Prog_Command *command)
{
    if (state->previewHex) Prog_FindHex(state);
    // Counted, and gone through once the matches are found for what the box holds by then, which typing in the same moment may have changed.
    else if (state->inspectorFind) ++state->findSteps;
    else state->inspectorFiltering = false;
}

function void Prog_OnInspectorFindPrev(Prog_State *state, const Prog_Command *command) { --state->findSteps; }

function void Prog_OnInspectorToggleFind(Prog_State *state, const Prog_Command *command)
{
    state->inspectorFind = !state->inspectorFind;
    state->findPick = state->inspectorFind;
    state->previewKept = state->previewRows = NULL;
}

function void Prog_OnInspectorRemoveFilter(Prog_State *state, const Prog_Command *command)
{
    state->findSteps = 0;
    state->inspectorFilter = (Prog_TextEdit){ .version = state->inspectorFilter.version + 1 };
    state->inspectorFiltering = false;
}

function void Prog_OnInspectorToggleLineNumbers(Prog_State *state, const Prog_Command *command) { state->inspectorHideNumbers = !state->inspectorHideNumbers; }
function void Prog_OnInspectorToggleWhitespace(Prog_State *state, const Prog_Command *command) { state->inspectorWhitespace = !state->inspectorWhitespace; }
function void Prog_OnInspectorToggleImageGrid(Prog_State *state, const Prog_Command *command) { state->imageHideGrid = !state->imageHideGrid; }
function void Prog_OnInspectorToggleImageMinimap(Prog_State *state, const Prog_Command *command) { state->imageHideMinimap = !state->imageHideMinimap; }

function void Prog_OnInspectorToggleImageScale(Prog_State *state, const Prog_Command *command)
{
    state->imageScaleMode = state->imageScaleMode == Prog_ImageScale_Fit ? Prog_ImageScale_Original : Prog_ImageScale_Fit;
    state->imagePan = (UI_Vec2){0};
}

function void Prog_OnInspectorSetImageScale(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_ImageScale_Count) state->imageScaleMode = (u8)command->row;
    if (state->imageScaleMode == Prog_ImageScale_Custom && state->imageScale <= 0) state->imageScale = 1;
    state->imagePan = (UI_Vec2){0};
}

function void Prog_OnInspectorScaleImage(Prog_State *state, const Prog_Command *command)
{
    Prog_ScaleImage(state, command->kind == Prog_CommandKind_InspectorScaleImageUp);
}

function void Prog_OnInspectorContentsSize(Prog_State *state, const Prog_Command *command)
{
    // An image zooms instead of the text growing, and a folder's list zooms as a panel's does.
    u64 owner = state->panels[state->currentPanel].inspectorOf ? state->panels[state->currentPanel].inspectorOf : state->panels[state->currentPanel].id;
    u32 inner = state->previewFolder ? Prog_InspectorPanel(state, owner, false) : UINT32_MAX;
    if (inner != UINT32_MAX) {
        b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
        u32 back = state->currentPanel;
        Prog_UsePanel(state, inner);
        state->zoom = Prog_ZoomStepped(state->zoom, up);
        state->revealFocus = true;
        Prog_UsePanel(state, back);
        return;
    }
    if (state->previewImage) {
        Prog_ScaleImage(state, command->kind == Prog_CommandKind_InspectorIncreaseContentsSize);
        return;
    }
    u32 size = state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize;
    b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
    state->inspectorFontSize = up ? Min(size + 1, (u32)Prog_InspectorFontMax) : Max(size - 1, (u32)Prog_InspectorFontMin);
}

// The inspector grows by a twentieth a press.
function void Prog_OnInspectorViewport(Prog_State *state, const Prog_Command *command)
{
    f32 step = command->kind == Prog_CommandKind_PanelInspectorIncreaseViewport ? 0.05f : -0.05f;
    state->inspectorShare = UI_Clamp((state->inspectorShare > 0 ? state->inspectorShare : 0.5f) + step, 0.2f, 0.8f);
}

function void Prog_OnInspectorDownload(Prog_State *state, const Prog_Command *command)
{
    if (!state->previewOffered || state->previewJob) return;
    Prog_SubmitPreviewJob(state, state->previewPath, false, false, state->hexSize, false, false, true);
}

function void Prog_OnPermissionsSet(Prog_State *state, const Prog_Command *command)
{
    // ponytail: chmod on the main thread, a quick call on local disks; a job if a slow network mount ever shows it.
    if (!state->permissionsPath.length) return;
    P_FileError error = P_SetMode(&state->frameArena, state->permissionsPath, (u16)command->target);
    if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("permissions.failed"), Tr("Couldn't change permissions"), error.message);
    else Prog_Reload(state);
}

function void Prog_OnSelectionInspect(Prog_State *state, const Prog_Command *command)
{
    if (state->loading) return;
    Scratch scratch = GetScratch();
    u64 count = 0;
    String *names = ArenaPushArray(scratch.arena, Max(state->directory.count, (u64)1), String);
    for (u64 i = 0; i < state->directory.count; ++i) {
        b32 wanted = state->selectedCount ? state->directory.entries[i].selected : state->hasFocus && i == state->focusedRow;
        if (wanted) names[count++] = state->directory.entries[i].file.name;
    }
    // Without a properties window of the system's, the inspector shows the details.
    if (count && !P_ShowProperties(state->directory.path, names, count)) {
        state->previewShown = true;
        state->inspectorDetails = true;
    }
    ReleaseScratch(scratch);
}

function void Prog_OnInspectorPlay(Prog_State *state, const Prog_Command *command)
{
    // The shown audio or video file plays, or pauses and goes on where it is; one played to its end starts again.
    if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
    P_Progress *progress = &state->playerProgress[state->playerSlot];
    b32 mine = (state->playerJob || state->videoJob) && state->playerHash == MapHashBytes(path.value, path.length);
    if (!mine) {
        Prog_StartPlayer(state, path, 0);
        return;
    }
    b32 pause = state->videoJob ? !state->videoPaused : !atomic_load(&progress->paused);
    atomic_store(&progress->paused, pause);
    if (state->videoJob) {
        // The video's clock holds where it is while paused, and goes on from there.
        u64 now = PlatformNowMicroseconds();
        Prog_VideoClock(state, now);
        state->videoPaused = pause;
        state->videoClockBase = state->videoClock;
        state->videoClockAt = state->videoHeardAt = now;
    }
}

function void Prog_OnInspectorSaveCover(Prog_State *state, const Prog_Command *command)
{
    // With 1, the covers of the folder's or the selection's audio files, a picture for each that differs.
    if (command->row == 1) {
        if (state->bulk.count && !Prog_Distant(state)) {
            Prog_StartTransfer(state, Prog_TransferOp_ExtractCover, state->bulk.paths, state->bulk.count, Prog_ParentPath(state->bulk.paths[0]), (String){0});
        }
        return;
    }
    if (state->focusedRow >= state->directory.count || !state->previewTags.cover.length || Prog_Distant(state)) return;
    String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
    if (StrIsEqual(path, state->previewPath)) Prog_StartTransfer(state, Prog_TransferOp_ExtractCover, &path, 1, state->directory.path, (String){0});
}

function void Prog_OnInspectorTagEdit(Prog_State *state, const Prog_Command *command)
{
    // A file's tag, the folder converted audio goes into, or a tag several files share, as Prog_TagFieldFolder tells; not one too
    // long to edit.
    u32 field = (u32)command->row + 1, bulk = field >= Prog_TagFieldBulk ? field - Prog_TagFieldBulk : UINT32_MAX;
    b32 known = field <= Prog_AudioTagCount ? state->previewTags.read : field == Prog_TagFieldFolder || (bulk < Prog_AudioTagCount && state->bulk.count);
    if (!known || !state->previewPath.length || Prog_TagFieldLocked(state, field)) return;
    if (state->tagField) Prog_EndTagEdit(state, true);
    state->tagField = (u8)field;
    state->tagPathLength = (u32)Min(state->previewPath.length, sizeof(state->tagPath));
    MemCopy(state->tagPath, state->previewPath.value, state->tagPathLength);
    // Its whole value selected, to be typed over or added to; one the files differ in starts empty.
    String value = field <= Prog_AudioTagCount ? state->previewTags.values[field - 1]
                 : field == Prog_TagFieldFolder ? Prog_AudioFolder(Prog_InspectorConvertFormat(state), StrMake((const char *)state->audioFolder, state->audioFolderLength))
                                                : state->bulk.values[bulk];
    state->tagEdit = (Prog_TextEdit){0};
    Prog_EditReplace(&state->tagEdit, (const u8 *)value.value, (u32)Min(value.length, (u64)sizeof(state->tagEdit.text)));
    state->tagEdit.anchor = 0;
    state->tagBefore = state->tagEdit;
}

function void Prog_OnInspectorAudioFormat(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_AudioFormat, (i32)command->row); }

function void Prog_OnInspectorCopyDetail(Prog_State *state, const Prog_Command *command)
{
    String value = StrMake((const char *)state->detailCopy, state->detailCopyLength);
    if (!value.length) return;
    PlatformClipboardSetText(value);
    // A long one, as lyrics, shows its start, so that the notice stays small and still says where it went.
    String shown = Prog_CutUtf8(value, 160);
    if (shown.length < value.length) shown = StrFormat(&state->frameArena, "%S…", shown);
    Prog_Notify(state, Prog_NoticeKind_Info, S("detail.copied"), Tr("Copied"), StrFormat(&state->frameArena, TrF("%S is on the clipboard."), shown));
}

function void Prog_OnInspectorPickCover(Prog_State *state, const Prog_Command *command)
{
    if (Prog_Distant(state) || state->pickingCover) return;
    if (command->row) Prog_PickCover(state, state->bulk.paths, state->bulk.count);
    else if (state->previewPath.length && Prog_AudioHoldsCover(state->previewPath)) Prog_PickCover(state, &state->previewPath, 1);
}

function void Prog_OnInspectorVolume(Prog_State *state, const Prog_Command *command)
{
    // A video's speaker is its own, its sound off until it turns it on; setting how loud turns it on.
    b32 video = state->focusedRow < state->directory.count && Prog_IsVideo(state->directory.entries[state->focusedRow].file.name);
    b32 *off = video ? NULL : &state->audioMuted;
    if (command->kind == Prog_CommandKind_InspectorMute) {
        if (video) state->videoUnmuted = !state->videoUnmuted;
        else *off = !*off;
    } else {
        if (video) state->videoUnmuted = true;
        else *off = false;
        Prog_SetOption(state, Prog_Option_AudioVolume, (i32)Min(command->target, (u64)100));
    }
    b32 muted = video ? !state->videoUnmuted : state->audioMuted;
    atomic_store(&state->playerVolume, muted ? 0u : state->audioVolume);
}

function void Prog_OnInspectorSeek(Prog_State *state, const Prog_Command *command)
{
    if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
    // A video holds the frame it shows until the one there is decoded.
    Prog_StartPlayer(state, path, command->target);
}

function void Prog_OnInspectorSeekStep(Prog_State *state, const Prog_Command *command)
{
    // Five seconds either way in the file that plays, not past its ends.
    if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
    if ((!state->playerJob && !state->videoJob) || state->playerHash != MapHashBytes(path.value, path.length)) return;
    u64 at = state->videoJob ? state->videoClock : atomic_load(&state->playerProgress[state->playerSlot].doneBytes), length = (u64)(state->previewSeconds * 1000);
    u64 target = Prog_SeekTarget(at, length, command->kind == Prog_CommandKind_InspectorSeekBack);
    Prog_StartPlayer(state, path, target);
}

function void Prog_OnInspectorVideoCodec(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_VideoCodec, (i32)command->row); }

function void Prog_OnInspectorVideoQuality(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_VideoQuality, (i32)state->videoQuality + (command->row ? 1 : -1));
}

function b32 Prog_HasInspector(const Prog_State *state, Prog_CommandKind kind) { return state->previewShown; }
function b32 Prog_HasUsage(const Prog_State *state, Prog_CommandKind kind) { return state->previewShown && state->inspectorUsage && state->usage.path.length; }
function b32 Prog_HasUsageChoice(const Prog_State *state, Prog_CommandKind kind) { return Prog_UsageHasChoice(state); }
function b32 Prog_HasInspectorText(const Prog_State *state, Prog_CommandKind kind) { return state->previewShown && state->previewText.length; }

function b32 Prog_CanFindText(const Prog_State *state, Prog_CommandKind kind)
{
    return Prog_HasInspectorText(state, kind) && !state->previewFolder && !state->previewHex;
}

function b32 Prog_HasInspectorImage(const Prog_State *state, Prog_CommandKind kind) { return state->previewShown && state->previewImage; }

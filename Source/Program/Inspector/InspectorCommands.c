// What the commands of the inspector do.

function void Prog_OnTogglePreview(Prog_State *state, const Prog_Command *command)
{
    // The shown tab's own; from inside an inspector's folder list, its owner's.
    u64 owner = state->panels[state->currentPanel].inspectorOf;
    u32 back = state->currentPanel;
    if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog_UsePanel(state, Prog_PanelIndex(state, owner));
    state->preview.shown = !state->preview.shown;
    // What the inspector played stops with it, as nothing else shows it or pauses it.
    if (!state->preview.shown) Prog_StopPlayer(state);
    Prog_UsePanel(state, back);
}

// A document's prose wraps by its own switch, so that unwrapping one leaves code files as they were.
function void Prog_OnInspectorToggleWordWrap(Prog_State *state, const Prog_Command *command)
{
    if (state->preview.document) state->inspector.documentUnwrapped = !state->inspector.documentUnwrapped;
    else state->inspector.wrap = !state->inspector.wrap;
}

// The usage of the folder shown is scanned as it shows, and again when asked.
function void Prog_OnInspectorToggleUsage(Prog_State *state, const Prog_Command *command) { state->usage.shown = !state->usage.shown; }

function void Prog_OnInspectorUsageShowInFolder(Prog_State *state, const Prog_Command *command)
{
    String chosen = Prog_UsageChosen(state, &state->frameArena, true);
    if (chosen.length) Prog_ShowInFolder(state, chosen, true);
}

function void Prog_OnInspectorUsageTrash(Prog_State *state, const Prog_Command *command)
{
    state->usage.menu = true;
    Prog_FileCommand(state, command->kind == Prog_CommandKind_InspectorUsageTrash ? Prog_CommandKind_Trash : Prog_CommandKind_SelectionDelete);
    state->usage.menu = false;
}

function void Prog_OnInspectorUsageRescan(Prog_State *state, const Prog_Command *command)
{
    u64 owner = state->panels[state->currentPanel].inspectorOf;
    u32 back = state->currentPanel;
    if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog_UsePanel(state, Prog_PanelIndex(state, owner));
    if (state->usage.scan.path.length) Prog_RequestUsage(state, state->usage.scan.path, true);
    Prog_UsePanel(state, back);
}

function void Prog_OnInspectorToggleHex(Prog_State *state, const Prog_Command *command)
{
    // The file is read again, the other way.
    state->inspector.hex = !state->inspector.hex;
    state->preview.path = (String){0};
}

function void Prog_OnInspectorToggleDetails(Prog_State *state, const Prog_Command *command) { state->preview.details = !state->preview.details; }

function void Prog_OnInspectorChangeLayout(Prog_State *state, const Prog_Command *command)
{
    state->inspector.layout = state->browser.inspectorBelow ? Prog_InspectorLayout_Right : Prog_InspectorLayout_Below;
}

function void Prog_OnInspectorSetLayout(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_InspectorLayout_Count) state->inspector.layout = (u8)command->row;
}

function void Prog_OnInspectorStartFilter(Prog_State *state, const Prog_Command *command)
{
    // A folder's list filters as the panel's does, with the keyboard in it.
    u32 inner = state->preview.folder ? Prog_InspectorPanel(state, state->panels[state->currentPanel].id, false) : UINT32_MAX;
    if (inner != UINT32_MAX) {
        Prog_ActivatePanel(state, inner);
        state->panel.filtering = true;
        return;
    }
    // A click in the box, row 1, keeps whichever it does.
    b32 find = command->kind == Prog_CommandKind_InspectorStartFind || (command->row == 1 && state->preview.finding);
    if (find != state->preview.finding) {
        state->preview.finding = find;
        state->preview.findPick = find;
        state->preview.kept = state->preview.rows = NULL;
    }
    state->preview.filtering = true;
    state->preview.filter.anchor = 0;
    state->preview.filter.cursor = state->preview.filter.length;
}

// In the hex view the box finds, and keeps the keyboard for the next one.
function void Prog_OnInspectorApplyFilter(Prog_State *state, const Prog_Command *command)
{
    if (state->preview.hex) Prog_FindHex(state);
    // Counted, and gone through once the matches are found for what the box holds by then, which typing in the same moment may have changed.
    else if (state->preview.finding) ++state->preview.findSteps;
    else state->preview.filtering = false;
}

function void Prog_OnInspectorFindPrev(Prog_State *state, const Prog_Command *command) { --state->preview.findSteps; }

function void Prog_OnInspectorToggleFind(Prog_State *state, const Prog_Command *command)
{
    state->preview.finding = !state->preview.finding;
    state->preview.findPick = state->preview.finding;
    state->preview.kept = state->preview.rows = NULL;
}

function void Prog_OnInspectorRemoveFilter(Prog_State *state, const Prog_Command *command)
{
    state->preview.findSteps = 0;
    state->preview.filter = (Prog_TextEdit){ .version = state->preview.filter.version + 1 };
    state->preview.filtering = false;
}

function void Prog_OnInspectorToggleLineNumbers(Prog_State *state, const Prog_Command *command) { state->inspector.hideNumbers = !state->inspector.hideNumbers; }
function void Prog_OnInspectorToggleWhitespace(Prog_State *state, const Prog_Command *command) { state->inspector.whitespace = !state->inspector.whitespace; }
function void Prog_OnInspectorToggleImageGrid(Prog_State *state, const Prog_Command *command) { state->inspector.imageHideGrid = !state->inspector.imageHideGrid; }
function void Prog_OnInspectorToggleImageMinimap(Prog_State *state, const Prog_Command *command) { state->inspector.imageHideMinimap = !state->inspector.imageHideMinimap; }

function void Prog_OnInspectorToggleImageScale(Prog_State *state, const Prog_Command *command)
{
    state->preview.imageScaleMode = state->preview.imageScaleMode == Prog_ImageScale_Fit ? Prog_ImageScale_Original : Prog_ImageScale_Fit;
    state->preview.imagePan = (UI_Vec2){0};
}

function void Prog_OnInspectorSetImageScale(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_ImageScale_Count) state->preview.imageScaleMode = (u8)command->row;
    if (state->preview.imageScaleMode == Prog_ImageScale_Custom && state->preview.imageScale <= 0) state->preview.imageScale = 1;
    state->preview.imagePan = (UI_Vec2){0};
}

function void Prog_OnInspectorScaleImage(Prog_State *state, const Prog_Command *command)
{
    Prog_ScaleImage(state, command->kind == Prog_CommandKind_InspectorScaleImageUp);
}

function void Prog_OnInspectorContentsSize(Prog_State *state, const Prog_Command *command)
{
    // An image zooms instead of the text growing, and a folder's list zooms as a panel's does.
    u64 owner = state->panels[state->currentPanel].inspectorOf ? state->panels[state->currentPanel].inspectorOf : state->panels[state->currentPanel].id;
    u32 inner = state->preview.folder ? Prog_InspectorPanel(state, owner, false) : UINT32_MAX;
    if (inner != UINT32_MAX) {
        b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
        u32 back = state->currentPanel;
        Prog_UsePanel(state, inner);
        state->tab.zoom = Prog_ZoomStepped(state->tab.zoom, up);
        state->panel.revealFocus = true;
        Prog_UsePanel(state, back);
        return;
    }
    if (state->preview.image) {
        Prog_ScaleImage(state, command->kind == Prog_CommandKind_InspectorIncreaseContentsSize);
        return;
    }
    u32 size = state->inspector.fontSize ? state->inspector.fontSize : Prog_InspectorFontSize;
    b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
    state->inspector.fontSize = up ? Min(size + 1, (u32)Prog_InspectorFontMax) : Max(size - 1, (u32)Prog_InspectorFontMin);
}

// The inspector grows by a twentieth a press.
function void Prog_OnInspectorViewport(Prog_State *state, const Prog_Command *command)
{
    f32 step = command->kind == Prog_CommandKind_PanelInspectorIncreaseViewport ? 0.05f : -0.05f;
    state->inspector.share = UI_Clamp((state->inspector.share > 0 ? state->inspector.share : 0.5f) + step, 0.2f, 0.8f);
}

function void Prog_OnInspectorDownload(Prog_State *state, const Prog_Command *command)
{
    if (!state->preview.offered || state->preview.job) return;
    Prog_SubmitPreviewJob(state, state->preview.path, false, false, state->preview.hexSize, false, false, true);
}

function void Prog_OnPermissionsSet(Prog_State *state, const Prog_Command *command)
{
    // ponytail: chmod on the main thread, a quick call on local disks; a job if a slow network mount ever shows it.
    if (!state->inspector.permissionsPath.length) return;
    P_FileError error = P_SetMode(&state->frameArena, state->inspector.permissionsPath, (u16)command->target);
    if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("permissions.failed"), Tr("Couldn't change permissions"), error.message);
    else Prog_Reload(state);
}

function void Prog_OnSelectionInspect(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading) return;
    Scratch scratch = GetScratch();
    u64 count = 0;
    String *names = ArenaPushArray(scratch.arena, Max(state->tab.directory.count, (u64)1), String);
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        b32 wanted = state->tab.selectedCount ? state->tab.directory.entries[i].selected : state->tab.hasFocus && i == state->tab.focusedRow;
        if (wanted) names[count++] = state->tab.directory.entries[i].file.name;
    }
    // Without a properties window of the system's, the inspector shows the details.
    if (count && !P_ShowProperties(state->tab.directory.path, names, count)) {
        state->preview.shown = true;
        state->preview.details = true;
    }
    ReleaseScratch(scratch);
}

function void Prog_OnInspectorPlay(Prog_State *state, const Prog_Command *command)
{
    // The shown audio or video file plays, or pauses and goes on where it is; one played to its end starts again.
    if (state->tab.focusedRow >= state->tab.directory.count || !Prog_IsPlayable(state->tab.directory.entries[state->tab.focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    P_Progress *progress = &state->player.progress[state->player.slot];
    b32 mine = (state->player.job || state->player.videoJob) && state->player.hash == MapHashBytes(path.value, path.length);
    if (!mine) {
        Prog_StartPlayer(state, path, 0);
        return;
    }
    b32 pause = state->player.videoJob ? !state->player.videoPaused : !atomic_load(&progress->paused);
    atomic_store(&progress->paused, pause);
    if (state->player.videoJob) {
        // The video's clock holds where it is while paused, and goes on from there.
        u64 now = PlatformNowMicroseconds();
        Prog_VideoClock(state, now);
        state->player.videoPaused = pause;
        state->player.videoClockBase = state->player.videoClock;
        state->player.videoClockAt = state->player.videoHeardAt = now;
    }
}

function void Prog_OnInspectorSaveCover(Prog_State *state, const Prog_Command *command)
{
    // With 1, the covers of the folder's or the selection's audio files, a picture for each that differs.
    if (command->row == 1) {
        if (state->inspector.bulk.count && !Prog_Distant(state)) {
            Prog_StartTransfer(state, Prog_TransferOp_ExtractCover, state->inspector.bulk.paths, state->inspector.bulk.count, Prog_ParentPath(state->inspector.bulk.paths[0]), (String){0});
        }
        return;
    }
    if (state->tab.focusedRow >= state->tab.directory.count || !state->preview.tags.cover.length || Prog_Distant(state)) return;
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    if (StrIsEqual(path, state->preview.path)) Prog_StartTransfer(state, Prog_TransferOp_ExtractCover, &path, 1, state->tab.directory.path, (String){0});
}

function void Prog_OnInspectorTagEdit(Prog_State *state, const Prog_Command *command)
{
    // A file's tag, the folder converted audio goes into, or a tag several files share, as Prog_TagFieldFolder tells; not one too
    // long to edit.
    u32 field = (u32)command->row + 1, bulk = field >= Prog_TagFieldBulk ? field - Prog_TagFieldBulk : UINT32_MAX;
    b32 known = field <= Prog_AudioTagCount ? state->preview.tags.read : field == Prog_TagFieldFolder || (bulk < Prog_AudioTagCount && state->inspector.bulk.count);
    if (!known || !state->preview.path.length || Prog_TagFieldLocked(state, field)) return;
    if (state->inspector.tagField) Prog_EndTagEdit(state, true);
    state->inspector.tagField = (u8)field;
    state->inspector.tagPathLength = (u32)Min(state->preview.path.length, sizeof(state->inspector.tagPath));
    MemCopy(state->inspector.tagPath, state->preview.path.value, state->inspector.tagPathLength);
    // Its whole value selected, to be typed over or added to; one the files differ in starts empty.
    String value = field <= Prog_AudioTagCount ? state->preview.tags.values[field - 1]
                 : field == Prog_TagFieldFolder ? Prog_AudioFolder(Prog_InspectorConvertFormat(state), StrMake((const char *)state->options.audioFolder, state->options.audioFolderLength))
                                                : state->inspector.bulk.values[bulk];
    state->inspector.tagEdit = (Prog_TextEdit){0};
    Prog_EditReplace(&state->inspector.tagEdit, (const u8 *)value.value, (u32)Min(value.length, (u64)sizeof(state->inspector.tagEdit.text)));
    state->inspector.tagEdit.anchor = 0;
    state->inspector.tagBefore = state->inspector.tagEdit;
}

function void Prog_OnInspectorAudioFormat(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_AudioFormat, (i32)command->row); }

function void Prog_OnInspectorCopyDetail(Prog_State *state, const Prog_Command *command)
{
    String value = StrMake((const char *)state->inspector.detailCopy, state->inspector.detailCopyLength);
    if (!value.length) return;
    PlatformClipboardSetText(value);
    // A long one, as lyrics, shows its start, so that the notice stays small and still says where it went.
    String shown = Prog_CutUtf8(value, 160);
    if (shown.length < value.length) shown = StrFormat(&state->frameArena, "%S…", shown);
    Prog_Notify(state, Prog_NoticeKind_Info, S("detail.copied"), Tr("Copied"), StrFormat(&state->frameArena, TrF("%S is on the clipboard."), shown));
}

function void Prog_OnInspectorPickCover(Prog_State *state, const Prog_Command *command)
{
    if (Prog_Distant(state) || state->inspector.pickingCover) return;
    if (command->row) Prog_PickCover(state, state->inspector.bulk.paths, state->inspector.bulk.count);
    else if (state->preview.path.length && Prog_AudioHoldsCover(state->preview.path)) Prog_PickCover(state, &state->preview.path, 1);
}

function void Prog_OnInspectorVolume(Prog_State *state, const Prog_Command *command)
{
    // A video's speaker is its own, its sound off until it turns it on; setting how loud turns it on.
    b32 video = state->tab.focusedRow < state->tab.directory.count && Prog_IsVideo(state->tab.directory.entries[state->tab.focusedRow].file.name);
    b32 *off = video ? NULL : &state->player.muted;
    if (command->kind == Prog_CommandKind_InspectorMute) {
        if (video) state->player.videoUnmuted = !state->player.videoUnmuted;
        else *off = !*off;
    } else {
        if (video) state->player.videoUnmuted = true;
        else *off = false;
        Prog_SetOption(state, Prog_Option_AudioVolume, (i32)Min(command->target, (u64)100));
    }
    b32 muted = video ? !state->player.videoUnmuted : state->player.muted;
    atomic_store(&state->player.volume, muted ? 0u : state->options.audioVolume);
}

function void Prog_OnInspectorSeek(Prog_State *state, const Prog_Command *command)
{
    if (state->tab.focusedRow >= state->tab.directory.count || !Prog_IsPlayable(state->tab.directory.entries[state->tab.focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    // A video holds the frame it shows until the one there is decoded.
    Prog_StartPlayer(state, path, command->target);
}

function void Prog_OnInspectorSeekStep(Prog_State *state, const Prog_Command *command)
{
    // Five seconds either way in the file that plays, not past its ends.
    if (state->tab.focusedRow >= state->tab.directory.count || !Prog_IsPlayable(state->tab.directory.entries[state->tab.focusedRow].file.name)) return;
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    if ((!state->player.job && !state->player.videoJob) || state->player.hash != MapHashBytes(path.value, path.length)) return;
    u64 at = state->player.videoJob ? state->player.videoClock : atomic_load(&state->player.progress[state->player.slot].doneBytes), length = (u64)(state->preview.seconds * 1000);
    u64 target = Prog_SeekTarget(at, length, command->kind == Prog_CommandKind_InspectorSeekBack);
    Prog_StartPlayer(state, path, target);
}

function void Prog_OnInspectorVideoCodec(Prog_State *state, const Prog_Command *command) { Prog_SetOption(state, Prog_Option_VideoCodec, (i32)command->row); }

function void Prog_OnInspectorVideoQuality(Prog_State *state, const Prog_Command *command)
{
    Prog_SetOption(state, Prog_Option_VideoQuality, (i32)state->options.videoQuality + (command->row ? 1 : -1));
}

function b32 Prog_HasInspector(const Prog_State *state, Prog_CommandKind kind) { return state->preview.shown; }
function b32 Prog_HasUsage(const Prog_State *state, Prog_CommandKind kind) { return state->preview.shown && state->usage.shown && state->usage.scan.path.length; }
function b32 Prog_HasUsageChoice(const Prog_State *state, Prog_CommandKind kind) { return Prog_UsageHasChoice(state); }
function b32 Prog_HasInspectorText(const Prog_State *state, Prog_CommandKind kind) { return state->preview.shown && state->preview.text.length; }

function b32 Prog_CanFindText(const Prog_State *state, Prog_CommandKind kind)
{
    return Prog_HasInspectorText(state, kind) && !state->preview.folder && !state->preview.hex;
}

function b32 Prog_HasInspectorImage(const Prog_State *state, Prog_CommandKind kind) { return state->preview.shown && state->preview.image; }

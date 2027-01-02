// The buttons of the inspector's toolbar.

// A toolbar button that runs `kind` on `row`, with `kind`'s tooltip or `tip`.
function void Prog__ToolbarRowButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, u64 row, String tip, const Prog_Metrics *m)
{
    UI_Interaction interaction = Prog_IconButton(identity, icon, Prog_CurrentTheme()->icon, true, m);
    if (tip.length) Prog_DescribeTooltip(state, kind, tip);
    else Prog_NoteTooltip(state, kind, (String){0});
    if (interaction.clicked) Prog_QueueCommand(state, kind, row, 0, interaction.clickOrder);
}

// A choice of a few in the toolbar, as Prog_ChoiceGroup draws it, which runs `kind` with the chosen one's place; each one's tip says what it
// does over the command `tipKind`.
function void Prog__InspectorChoice(Prog_State *state, const String *keys, const String *labels, const R_Font *const *fonts, const String *tips, u32 count, u32 chosen,
                                    Prog_CommandKind kind, Prog_CommandKind tipKind, const Prog_Metrics *m)
{
    Prog_Choice choice = Prog_ChoiceGroup(keys, labels, fonts, count, chosen, m);
    if (choice.hot) Prog_DescribeTooltipOf(state, choice.hot, tipKind, Prog_Tr(tips[choice.hotIndex]));
    if (choice.clicked) Prog_QueueCommand(state, kind, choice.index, 0, choice.order);
}

// Audio plays through ffmpeg.
function b32 Prog__HasFfmpeg(Prog_State *state)
{
    Prog_LookUpPrograms(state);
    return state->programs.ffmpeg;
}

// The inspector's tools for an audio file, a video or a torrent. Its toolbar has how an audio file plays, with how far it is. Its footer,
// `room` wide, has what is done with a video or a torrent: the codec and quality of Compress Video, which Options sets too, and the button
// that starts it; downloading the torrent, or pausing and stopping its download.
function void Prog__InspectorTools(Prog_State *state, const Prog_Entry *entry, f32 tight, b32 footer, f32 room, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, bar = footer ? m->pill : Prog_StripHeight(m), apart = floorf(6.4f * s + 0.5f);
    Arena *frame = &state->frameArena;
    String path = Prog_JoinPath(frame, state->tab.directory.path, entry->file.name);
    u64 hash = MapHashBytes(path.value, path.length);
    b32 audio = Prog_IsAudio(entry->file.name), video = Prog_IsVideo(entry->file.name);
    // Playing an audio file is in the toolbar, a video's in the controls over it; compressing a video and a torrent's download are in the
    // footer.
    if (footer == audio) return;
    if (!footer) {
        Prog_Spacer(UI_Pixels(tight), UI_Pixels(bar));
        Prog_Box(UI_Pixels(m->separator), UI_Pixels(floorf(m->line * 1.25f + 0.5f)), UI_Layout_Horizontal, theme->tabBorder, 0);
        Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
    }
    // The footer's are in a line of their own, in the middle of its height.
    UI_Block *line = NULL, *outer = NULL;
    if (footer) {
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        line = Prog_Box(UI_Pixels(room), UI_Pixels(bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        outer = UI_PushParent(line);
    }
    if (!footer) {
        P_Progress *progress = &state->player.progress[state->player.slot];
        b32 mine = state->player.job && state->player.hash == hash, playing = mine && !atomic_load(&progress->paused);
        Prog__ToolbarRowButton(state, S("InspectorPlay"), playing ? Icon_Pause : Icon_Play, Prog_CommandKind_InspectorPlay, 0, (String){0}, m);
        if (mine) {
            u64 at = atomic_load(&progress->doneBytes), length = (u64)(state->preview.seconds * 1000);
            String clock = length ? StrFormat(frame, "%S / %S", Prog_Clock(frame, Min(at, length)), Prog_Clock(frame, length)) : Prog_Clock(frame, at);
            UI_SetNextFont(m->detail);
            Prog_LabelPadded(clock, UI_TextContent(), bar, apart, apart, theme->textDim, 0);
            if (playing) UI_WakeAt(UI->nowMicroseconds + Prog_Microseconds(Prog_Wait_ClockFrame));
        }
        // How loud: the speaker turns the sound off and on again, and the bar beside it sets it by a press, a drag or the wheel, which what
        // plays follows as it moves; the setting is kept once it is let go.
        Prog_Spacer(UI_Pixels(apart), UI_Pixels(bar));
        u32 volume = state->player.volumeDragging ? state->player.volumeDragged : state->player.muted ? 0 : state->options.audioVolume;
        String speaker = !volume ? Icon_VolumeX : volume < 34 ? Icon_Volume : volume < 67 ? Icon_Volume1 : Icon_Volume2;
        Prog__ToolbarRowButton(state, S("InspectorMute"), speaker, Prog_CommandKind_InspectorMute, 0, (String){0}, m);
        f32 track = floorf(64.0f * s + 0.5f), thick = MaxF32(2, floorf(3.2f * s + 0.5f)), knob = floorf(11.2f * s + 0.5f);
        UI_SetNextPrefWidth(UI_Pixels(track + knob));
        UI_SetNextPrefHeight(UI_Pixels(bar));
        UI_Block *slider = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorVolume")), UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
        UI_Interaction drag = UI_InteractionFromBlock(slider);
        if (drag.pressed) state->player.volumeDragging = true;
        if (state->player.volumeDragging) state->player.volumeDragged = (u8)(UI_Clamp((UI->mouse.x - slider->rect.x0 - knob * 0.5f) / track, 0, 1) * 100 + 0.5f);
        atomic_store(&state->player.volume, state->player.volumeDragging ? state->player.volumeDragged : state->player.muted ? 0u : state->options.audioVolume);
        if (state->player.volumeDragging && !drag.active) {
            state->player.volumeDragging = false;
            Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, UINT64_MAX)->target = state->player.volumeDragged;
        }
        i32 notches = Prog_WheelNotches(slider);
        if (notches) Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, 0)->target = (u64)Max(0, Min((i32)volume + notches * 5, 100));
        UI_Parent(slider) {
            f32 y = floorf((bar - thick) * 0.5f), filled = floorf(track * (f32)volume / 100.0f + 0.5f);
            for (u32 layer = 0; layer < 2; ++layer) {
                UI_SetNextFloatingOffset((UI_Vec2){ floorf(knob * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(layer ? filled : track));
                UI_SetNextPrefHeight(UI_Pixels(thick));
                UI_SetNextCornerRadius(thick * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
                if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            UI_SetNextFloatingOffset((UI_Vec2){ filled, floorf((bar - knob) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(knob));
            UI_SetNextPrefHeight(UI_Pixels(knob));
            UI_SetNextCornerRadius(knob * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = theme->text });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        // Its percent, in room for 100% so that nothing after it moves.
        UI_SetNextFont(m->detail);
        Prog_LabelPadded(StrFormat(frame, "%u%%", volume), UI_Pixels(R_TextWidth(m->detail, S("100%")) + 2 * apart), bar, apart, apart, theme->textDim, 0);
    } else if (video) {
        local_persist const String codecKeys[3] = { SInit("InspectorCodecHevc"), SInit("InspectorCodecH264"), SInit("InspectorCodecAv1") };
        const String codecLabels[3] = { NoTr("HEVC"), NoTr("H.264"), NoTr("AV1") };
        const R_Font *codecFonts[3] = { m->detail, m->detail, m->detail };
        local_persist const String codecTips[3] = { TrInit("Compress Video encodes to HEVC (H.265): small files that most players play."),
                                                    TrInit("Compress Video encodes to H.264: larger, but plays everywhere."),
                                                    TrInit("Compress Video encodes to AV1: the smallest, for newer players and graphics cards.") };
        Prog__InspectorChoice(state, codecKeys, codecLabels, codecFonts, codecTips, 3, state->options.videoCodec, Prog_CommandKind_InspectorVideoCodec, Prog_CommandKind_CompressVideo, m);
        Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(bar));
        String tip = Tr("Compress Video's quality: lower is better and larger; 18 to 23 looks as the original does.");
        Prog__ToolbarRowButton(state, S("InspectorQualityDown"), Icon_Minus, Prog_CommandKind_InspectorVideoQuality, 0, tip, m);
        UI_SetNextFont(m->detail);
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        Prog_LabelPadded(StrFormat(frame, TrF("Q %u"), (u32)state->options.videoQuality), UI_Pixels(floorf(36.0f * s + 0.5f)), bar, 0, 0, theme->text, 0.5f);
        Prog__ToolbarRowButton(state, S("InspectorQualityUp"), Icon_Plus, Prog_CommandKind_InspectorVideoQuality, 1, tip, m);
        // The button that compresses it comes last, in words, as Convert does.
        Prog_Spacer(UI_Flex(), UI_Pixels(bar));
        UI_Interaction go = Prog_ActionButton(S("InspectorCompress"), Tr("Compress"), true, m);
        Prog_NoteTooltip(state, Prog_CommandKind_CompressVideo, (String){0});
        if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_CompressVideo, 0, 0, go.clickOrder);
    } else {
        u32 slot = Prog_TorrentSlot(state, path);
        u64 waiting = Prog_TorrentWaiting(state, path);
        if (waiting != UINT64_MAX) {
            // Waiting for a slot, which its button gives up.
            Prog__ToolbarRowButton(state, S("InspectorTorrentDrop"), Icon_X, Prog_CommandKind_TorrentDrop, waiting, Tr("Don't download it after all."), m);
            UI_SetNextFont(m->detail);
            Prog_LabelPadded(Tr("Waiting for a free slot"), UI_TextContent(), bar, apart, apart, theme->textDim, 0);
        } else if (slot == UINT32_MAX) {
            // Not without a file ticked that is still to come, once its files are known.
            b32 any = !state->torrent.info.fileCount;
            for (u32 i = 0; i < state->torrent.info.fileCount && state->torrent.skip; ++i) {
                b32 whole = state->torrent.done && state->torrent.done[i] >= state->torrent.info.files[i].size;
                any |= !state->torrent.skip[i] && !state->torrent.info.files[i].pad && !whole;
            }
            UI_Interaction go = Prog_ActionButton(S("InspectorDownload"), Tr("Download"), any, m);
            Prog_NoteTooltip(state, Prog_CommandKind_DownloadTorrent, (String){0});
            if (go.clicked) Prog_QueueCommand(state, Prog_CommandKind_DownloadTorrent, 0, 0, go.clickOrder);
        } else {
            P_Progress *progress = &state->files.transfers[slot].progress;
            b32 paused = atomic_load(&progress->paused);
            Prog__ToolbarRowButton(state, S("InspectorTorrentPause"), paused ? Icon_Play : Icon_Pause, Prog_CommandKind_TransferPause, slot,
                                   paused ? Tr("Go on with the download.") : Tr("Pause the download."), m);
            Prog_Spacer(UI_Pixels(apart), UI_Pixels(bar));
            Prog__ToolbarRowButton(state, S("InspectorTorrentCancel"), Icon_X, Prog_CommandKind_TransferCancel, slot, Tr("Stop the download; downloading it again goes on from here."), m);
            // How far it is, with its speed, peers and time left.
            u64 bytes = atomic_load(&progress->totalBytes), done = atomic_load(&progress->doneBytes);
            String status = Prog_TransferName(frame, progress);
            Index dot = StrIndexStr(status, S(" \u00B7 "), SSF_None);
            String text = bytes ? StrFormat(frame, "%u%%", (u32)(Min(done, bytes) * 100 / bytes)) : Tr("Starting...");
            if (dot.exists) text = StrFormat(frame, "%S%S", text, StrFrom(status, dot.value));
            UI_SetNextFont(m->detail);
            Prog_LabelPadded(text, UI_TextContent(), bar, apart, apart, theme->textDim, 0);
        }
    }
    if (line) UI_PopParent(outer);
}

// A video in the inspector: its picture, its controls and the small pictures over its bar.

function void Prog_StopPlayer(Prog_State *state)
{
    if (state->player.job) P_RequestCancel(&state->player.job->cancelToken);
    state->player.job = NULL;
    // A video's frames stop with its sound; the frame shown stays until another takes its place.
    if (state->player.videoJob) P_RequestCancel(&state->player.videoJob->cancelToken);
    state->player.videoJob = NULL;
    state->player.video = NULL;
    state->player.videoWaiting = false;
}

// An audio file, or a video's sound, as it plays.
typedef struct Prog__PlayInput {
    String path;
    u64 start;                 // milliseconds in
    const atomic_uint *volume; // 0 to 100, read as it plays
    const atomic_bool *held;   // set while a video's sound waits for its first frame, decoded meanwhile
    P_Progress *progress;
} Prog__PlayInput;

function void Prog__PlayRun(P_Job *job)
{
    const Prog__PlayInput *input = job->input;
    Prog_PlayAudio(&job->arena, input->path, input->start, input->volume, input->held, input->progress, &job->cancelToken);
}

// The video goes on by the clock from where it is, as once its sound is over, or when it has none.
function void Prog__VideoWallClock(Prog_State *state)
{
    state->player.videoWall = true;
    state->player.videoClockBase = state->player.videoClock;
    state->player.videoClockAt = PlatformNowMicroseconds();
}

// A video whose sound is over, or that has none, goes on by the clock from where the sound left it; not for the sound of a seek's, which another
// took the place of.
function b32 Prog__PlayDone(Prog_State *state, P_Job *job)
{
    if (job != state->player.job) return false;
    state->player.job = NULL;
    if (state->player.videoJob && !state->player.videoWall) Prog__VideoWallClock(state);
    return false;
}

typedef struct Prog__VideoInput {
    String path;
    Prog_VideoFrames *frames;  // what it decodes into, in its own arena
} Prog__VideoInput;

function void Prog__VideoRun(P_Job *job)
{
    const Prog__VideoInput *input = job->input;
    Prog_PlayVideo(&job->arena, input->path, input->frames, &job->cancelToken);
}

function b32 Prog__VideoDone(Prog_State *state, P_Job *job)
{
    if (job != state->player.videoJob) return true;
    state->player.videoJob = NULL, state->player.video = NULL;
    // One that gave no frame lets the sound go on alone.
    if (state->player.videoWaiting) state->player.videoWaiting = false, atomic_store(&state->player.held, false);
    return true;
}

typedef struct Prog__TilesInput {
    String path;
    const Prog_VideoTiles *tiles;  // which to read
} Prog__TilesInput;

function void Prog__VideoTilesRun(P_Job *job)
{
    const Prog__TilesInput *input = job->input;
    Prog_VideoTiles *result = job->result = ArenaPushStruct(&job->arena, Prog_VideoTiles);
    *result = *input->tiles;
    Prog_ReadVideoTiles(&job->arena, input->path, result, &job->cancelToken);
}

// Puts the small pictures `job` read in their places.
function b32 Prog__VideoTilesDone(Prog_State *state, P_Job *job)
{
    Prog_VideoStrip *strip = &state->player.strip;
    const Prog_VideoTiles *asked = ((const Prog__TilesInput *)job->input)->tiles, *read = job->result;
    // One stopped in favor of another, or of a video no longer shown.
    if (job != strip->coarse && job != strip->exact) return true;
    if (job == strip->coarse) strip->coarse = NULL;
    else strip->exact = NULL;
    u32 got = read ? read->count : 0;
    if (got && !strip->texture.u64[0]) {
        strip->texture = R_TextureCreateRGBA(strip->width * Prog_StripColumns, strip->height * (Prog_StripTiles / Prog_StripColumns), NULL);
        R_TextureLinear(strip->texture);
    }
    for (u32 i = 0; i < asked->count; ++i) {
        u8 *is = &strip->states[asked->tiles[i]];
        // A keyframe's does not take the place of one read meanwhile from its very time; and one that does not come is not asked for again.
        if (!asked->exact && *is) continue;
        if (i < got) {
            i32 column = asked->tiles[i] % Prog_StripColumns, row = asked->tiles[i] / Prog_StripColumns;
            R_TextureUpdateRGBA(strip->texture, column * strip->width, row * strip->height, strip->width, strip->height, read->pixels + (u64)i * (u64)strip->width * (u64)strip->height);
            *is = asked->exact ? Prog_StripTile_Exact : Prog_StripTile_Near;
        } else {
            *is = !asked->exact ? Prog_StripTile_Unkeyed : *is == Prog_StripTile_Near ? Prog_StripTile_Exact : Prog_StripTile_Missing;
        }
    }
    // One in which no keyframe is found is not gone through.
    if (!got && !asked->exact) for (u32 i = 0; i < Prog_StripTiles; ++i) if (!strip->states[i]) strip->states[i] = Prog_StripTile_Unkeyed;
    return true;
}

global const Prog_JobType Prog_PlayJob = { .name = "Play", .queue = Prog_Queue_Tools, .run = Prog__PlayRun, .done = Prog__PlayDone };
global const Prog_JobType Prog_VideoJob = { .name = "Video", .queue = Prog_Queue_Tools, .run = Prog__VideoRun, .done = Prog__VideoDone };
global const Prog_JobType Prog_VideoTilesJob = { .name = "VideoTiles", .queue = Prog_Queue_Tools, .run = Prog__VideoTilesRun, .done = Prog__VideoTilesDone };

// The size a video is decoded at for the inspector: its picture's proportions, at most 960 wide, in even numbers; false before its
// picture is read.
function b32 Prog__VideoSize(const Prog_State *state, i32 *width, i32 *height)
{
    i32 sourceWidth = state->preview.imageWidth, sourceHeight = state->preview.imageHeight;
    if (sourceWidth <= 0 || sourceHeight <= 0) return false;
    *width = Max(Min(sourceWidth, 960) & ~1, 2);
    *height = Max((i32)((f64)*width * (f64)sourceHeight / (f64)sourceWidth + 0.5) & ~1, 2);
    return true;
}

// Puts `pixels`, a frame of `video`'s size, into the texture the inspector shows a video's frame from, for the file `hash`.
function void Prog_ShowVideoFrame(Prog_State *state, const Prog_VideoFrames *video, const u8 *pixels, u64 hash)
{
    if (state->player.videoTexture.u64[0] && state->player.videoTextureWidth == video->width && state->player.videoTextureHeight == video->height) {
        R_TextureUpdateRGBA(state->player.videoTexture, 0, 0, video->width, video->height, (const u32 *)pixels);
    } else {
        R_TextureRelease(state->player.videoTexture);
        state->player.videoTexture = R_TextureCreateRGBA(video->width, video->height, (const u32 *)pixels);
        R_TextureLinear(state->player.videoTexture);
        state->player.videoTextureWidth = video->width;
        state->player.videoTextureHeight = video->height;
    }
    state->player.videoHash = hash;
}

// Lets go of the small pictures along a video's bar.
function void Prog_DropStrip(Prog_State *state)
{
    Prog_VideoStrip *strip = &state->player.strip;
    if (strip->coarse) P_RequestCancel(&strip->coarse->cancelToken);
    if (strip->exact) P_RequestCancel(&strip->exact->cancelToken);
    R_TextureRelease(strip->texture);
    *strip = (Prog_VideoStrip){0};
}

function P_Job *Prog__ReadStrip(Prog_State *state, const u8 *tiles, u32 count, b32 exact)
{
    P_Job *job = Prog_JobCreate(state, &Prog_VideoTilesJob, Prog_JobOwner_Window);
    Prog__TilesInput *input = job->input = ArenaPushStruct(&job->arena, Prog__TilesInput);
    Prog_VideoTiles *asked = ArenaPushStruct(&job->arena, Prog_VideoTiles);
    *asked = (Prog_VideoTiles){ .width = state->player.strip.width, .height = state->player.strip.height, .start = state->preview.start, .seconds = state->preview.seconds, .exact = exact, .count = count };
    MemCopy(asked->tiles, tiles, count);
    input->path = StrCopy(&job->arena, state->preview.path);
    input->tiles = asked;
    P_JobSubmit(job);
    return job;
}

// Has the small pictures along the bar of the video shown, `hash`, read on: those of its keyframes until all are there, and where these are too far
// apart, those around the pointer from their very times, once it rests at `at` along the bar; UINT32_MAX while it is not on it.
function void Prog__AskForStrip(Prog_State *state, u64 hash, u32 at, u64 now)
{
    Prog_VideoStrip *strip = &state->player.strip;
    if (strip->hash != hash) {
        Prog_DropStrip(state);
        f64 fit = (f64)Prog_StripSide / Max(Max(state->preview.imageWidth, state->preview.imageHeight), 1);
        strip->hash = hash;
        strip->width = Max((i32)(state->preview.imageWidth * fit + 0.5) & ~1, 2);
        strip->height = Max((i32)(state->preview.imageHeight * fit + 0.5) & ~1, 2);
    }
    // While the video waits for its first frame there, sought to or started, nothing else takes the processor from it.
    if (state->player.videoWaiting) {
        if (strip->exact) P_RequestCancel(&strip->exact->cancelToken);
        strip->exact = NULL, strip->atSince = 0;
        return;
    }
    u8 tiles[Prog_StripBatch];
    u32 count = strip->coarse ? 0 : Prog_StripNear(strip->states, tiles);
    if (count) strip->coarse = Prog__ReadStrip(state, tiles, count, false);
    f64 share = state->preview.seconds / Prog_StripTiles;
    if (at >= Prog_StripTiles || (share >= Prog_StripKeyframeSeconds && strip->states[at] != Prog_StripTile_Unkeyed)) {
        strip->atSince = 0;
        return;
    }
    if (!strip->atSince || strip->at != at) strip->at = at, strip->atSince = now;
    if (now - strip->atSince < Prog_Microseconds(Prog_Wait_VideoPeek)) {
        Prog_WakeAt(state, strip->atSince + Prog_Microseconds(Prog_Wait_VideoPeek));
        return;
    }
    if (strip->exact) {
        // What is read for where the pointer was makes way for where it rests.
        if (strip->states[at] >= Prog_StripTile_Exact || (at >= strip->exactFrom && at < strip->exactFrom + strip->exactCount)) return;
        P_RequestCancel(&strip->exact->cancelToken);
        strip->exact = NULL;
    }
    count = Prog_StripExact(strip->states, at, share, tiles);
    if (!count) return;
    strip->exact = Prog__ReadStrip(state, tiles, count, true);
    strip->exactFrom = tiles[0], strip->exactCount = count;
}

// A video the inspector shows plays at once while video.autoplay is on, its sound as video.muted says; once each time it is shown, not
// again as its preview is read again, as a refresh of its folder does, nor while it plays or is paused. The active panel's alone, which the
// keyboard is in.
function void Prog_InspectorTick(Prog_State *state)
{
    if (!state->options.videoAutoplay || !state->preview.shown || state->currentPanel != state->activePanel || Prog_Distant(state) || !state->programs.ffmpeg) return;
    String path = state->preview.path;
    if (!path.length || !Prog_IsVideo(path) || state->preview.job || state->preview.imageWidth <= 0 || state->preview.imageHeight <= 0) return;
    u64 hash = MapHashBytes(path.value, path.length);
    if (state->player.autoplayedHash == hash || ((state->player.job || state->player.videoJob) && state->player.hash == hash)) return;
    state->player.autoplayedHash = hash;
    Prog_StartPlayer(state, path, 0);
}

// The time of the video playing, in milliseconds in, at `now` microseconds: the sound's as it plays, smoothed from what it last said for
// a quarter of a second at most and held where the video starts until the sound has started; without sound, the clock's from where it
// was. Paused, it holds.
function u64 Prog_VideoClock(Prog_State *state, u64 now)
{
    // Paused, it holds where it was paused, whatever the sound says meanwhile; and where it starts until its first frame is there.
    if (state->player.videoPaused || state->player.videoWaiting) return state->player.videoClock;
    if (!state->player.videoWall) {
        u64 heard = atomic_load(&state->player.progress[state->player.slot].doneBytes);
        if (heard != state->player.videoHeard) state->player.videoHeard = heard, state->player.videoHeardAt = now, state->player.videoHeardMoved = true;
        u64 since = state->player.videoHeardMoved && !state->player.videoPaused ? Min((now - Min(state->player.videoHeardAt, now)) / 1000, (u64)250) : 0;
        state->player.videoClock = heard + since;
    } else {
        state->player.videoClock = state->player.videoClockBase + (state->player.videoPaused ? 0 : (now - Min(state->player.videoClockAt, now)) / 1000);
    }
    return state->player.videoClock;
}

// Of the frames in the ring, from `taken` to `written`, the last whose time has come by `clock` milliseconds in, which is the one to show,
// those before it being late; UINT64_MAX while none has.
function u64 Prog_VideoDue(const Prog_VideoFrames *video, u64 taken, u64 written, u64 clock)
{
    u64 result = UINT64_MAX;
    for (u64 i = taken; i < written; ++i) {
        f64 at = (f64)video->start + (f64)i * 1000.0 / MaxF64(video->fps, 1);
        if (at > (f64)clock) break;
        result = i;
    }
    return result;
}

// When to draw next for the video, with the frames before `taken` shown and those before `written` decoded, from the time `now` at `clock`
// milliseconds in: as the next one's time comes, or in a moment while that one is late or not decoded yet.
function u64 Prog_VideoNext(const Prog_VideoFrames *video, u64 taken, u64 written, u64 clock, u64 now)
{
    u64 at = (u64)ceil((f64)video->start + (f64)taken * 1000.0 / MaxF64(video->fps, 1)), wait = at > clock ? at - clock : 0;
    return now + (taken < written ? wait : Max(wait, (u64)4)) * 1000;
}

// Decodes the video at `path` from `start` milliseconds in, for the inspector to show beside its sound: in its picture's proportions, at
// most 960 wide and 60 frames a second. Its sound and its clock wait for its first frame, so that they start with it. False before its
// picture is read.
function b32 Prog__StartVideo(Prog_State *state, String path, u64 start)
{
    i32 width, height;
    if (!Prog__VideoSize(state, &width, &height)) return false;
    P_Job *job = Prog_JobCreate(state, &Prog_VideoJob, Prog_JobOwner_Window);
    Prog__VideoInput *input = job->input = ArenaPushStruct(&job->arena, Prog__VideoInput);
    input->path = StrCopy(&job->arena, path);
    Prog_VideoFrames *video = ArenaPushStruct(&job->arena, Prog_VideoFrames);
    video->width = width;
    video->height = height;
    video->fps = state->preview.fps > 0 ? MinF64(state->preview.fps, 60) : 30;
    video->start = start;
    video->pixels = ArenaPushArrayNoZero(&job->arena, (u64)width * (u64)height * 4 * Prog_VideoRing, u8);
    input->frames = video;
    P_JobSubmit(job);
    u64 now = PlatformNowMicroseconds();
    state->player.videoJob = job;
    state->player.video = video;
    state->player.videoPaused = state->player.videoWall = state->player.videoHeardMoved = false;
    state->player.videoWaiting = true;
    state->player.videoHeard = state->player.videoClock = state->player.videoClockBase = start;
    state->player.videoHeardAt = state->player.videoClockAt = now;
    return true;
}

// Whether the sound of the file at `path` is off: a video's until its speaker turns it on, an audio file's while its speaker turned it off.
function b32 Prog__SoundOff(const Prog_State *state, String path) { return Prog_IsVideo(path) ? !state->player.videoUnmuted : state->player.muted; }

// Plays the audio file at `path` from `start` milliseconds in, in place of what played.
function void Prog_StartPlayer(Prog_State *state, String path, u64 start)
{
    // Another video starts with its sound as the settings say; seeking in the same one keeps what its speaker set.
    u64 hash = MapHashBytes(path.value, path.length);
    if (Prog_IsVideo(path) && hash != state->player.hash) state->player.videoUnmuted = state->options.videoSound;
    Prog_StopPlayer(state);
    state->player.slot ^= 1;
    P_Progress *progress = &state->player.progress[state->player.slot];
    *progress = (P_Progress){0};
    atomic_store(&progress->doneBytes, start);
    P_Job *job = Prog_JobCreate(state, &Prog_PlayJob, Prog_JobOwner_Window);
    Prog__PlayInput *input = job->input = ArenaPushStruct(&job->arena, Prog__PlayInput);
    input->path = StrCopy(&job->arena, path);
    input->start = start;
    atomic_store(&state->player.volume, Prog__SoundOff(state, path) ? 0u : state->options.audioVolume);
    input->volume = &state->player.volume;
    input->progress = progress;
    // A video's sound waits for its first frame, decoded ahead meanwhile.
    b32 video = Prog_IsVideo(path);
    atomic_store(&state->player.held, video);
    input->held = &state->player.held;
    P_JobSubmit(job);
    state->player.job = job;
    state->player.hash = MapHashBytes(path.value, path.length);
    // A video's frames beside its sound; without its picture read yet, the sound alone.
    if (video && !Prog__StartVideo(state, path, start)) atomic_store(&state->player.held, false);
}

// A video's controls as they are laid out, in the coordinates of the room its picture is in.
typedef struct Prog__VideoLayout {
    f32 roomWidth;
    f32 left, top, width, height;  // the bar
    f32 side, pad;                 // its buttons' size, and the room around them
    f32 opacity;
    b32 playing;
    u32 level;                     // how loud, in percent
    f64 length;                    // the video's, and where in it it is, in milliseconds
    u64 at;
    UI_Key seekKey, zoneKey, sliderKey;
    UI_Block *seekBlock;           // how far it has played, as the last frame had it, and the pointer's place along it and in the room
    f32 seekAt, seekX;
    f32 speakerX;
    i32 notches;                   // the wheel's, over the speaker and its slider
    b32 peeking;                   // the box over the bar shows, with the strip's picture `shownTile`
    u32 shownTile;
    f32 rimmed, peekWidth, peekHeight, peekLabel, peekBoxHeight, peekTop;
} Prog__VideoLayout;

// How far it has played: the accent over a track, a knob where it is under the pointer; a press and a drag move it, and letting go plays from
// there.
function void Prog__VideoSeek(Prog_State *state, Prog__VideoLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(layout->side));
    UI_Block *track = UI_AddBlockFromKey(layout->seekKey, UI_Flag_LeftMouseClickable);
    UI_Interaction seek = UI_InteractionFromBlock(track);
    f32 trackWidth = MaxF32(1, track->rect.x1 - track->rect.x0), pointed = UI_Clamp((UI->mouse.x - track->rect.x0) / trackWidth, 0, 1);
    // How wide it is, is known only from the frame after its first.
    if (trackWidth <= 1) UI->animating = true;
    if (seek.pressed) state->player.scrubbing = true;
    b32 dropped = state->player.scrubbing && seek.released;
    if (dropped) Prog_QueueCommand(state, Prog_CommandKind_InspectorSeek, 0, 0, UINT64_MAX)->target = (u64)((f64)pointed * layout->length);
    if (!seek.active) state->player.scrubbing = false;
    f32 along = state->player.scrubbing || dropped ? pointed : (f32)MinF64((f64)layout->at / layout->length, 1);
    UI_Parent(track) {
        f32 thick = MaxF32(3, floorf(4.0f * s + 0.5f)), knob = floorf(12.0f * s + 0.5f), filled = floorf(along * trackWidth + 0.5f);
        for (u32 layer = 0; layer < 2; ++layer) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((layout->side - thick) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(layer ? filled : trackWidth));
            UI_SetNextPrefHeight(UI_Pixels(thick));
            UI_SetNextCornerRadius(thick * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
            if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
        if (UI->hotKey == layout->seekKey || seek.active) {
            UI_SetNextFloatingOffset((UI_Vec2){ filled - floorf(knob * 0.5f), floorf((layout->side - knob) * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(knob));
            UI_SetNextPrefHeight(UI_Pixels(knob));
            UI_SetNextCornerRadius(knob * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = theme->text });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        }
    }
    layout->seekX = layout->left + track->rect.x0 - UI->parent->rect.x0 + pointed * trackWidth;
    if ((UI->hotKey == layout->seekKey || seek.active) && !layout->peeking) Prog_DescribeTooltip(state, Prog_CommandKind_None, Prog_Clock(&state->frameArena, (u64)((f64)pointed * layout->length)));
}

// The bar itself, with what it is made of in a row.
function void Prog__VideoBar(Prog_State *state, Prog__VideoLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    UI_SetNextFloatingOffset((UI_Vec2){ layout->left, layout->top });
    UI_SetNextPrefWidth(UI_Pixels(layout->width));
    UI_SetNextPrefHeight(UI_Pixels(layout->height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ layout->pad, 0, layout->pad, 0 });
    UI_SetNextCornerRadius(floorf(layout->height * 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(layout->opacity);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog_FloatingFill(), .border = theme->tabBorder });
    UI_Block *bar = UI_AddBlockFromKey(UI_KeyFromStr(0, S("VideoControls")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(bar) {
        UI_Interaction play = Prog_TextButton(S("VideoPlay"), layout->playing ? Icon_Pause : Icon_Play, m->icons, UI_Pixels(layout->side), layout->side, 0, theme->text, theme->text,
                                              theme->iconDisabled, true, m);
        UI->parent->last->props.cornerRadius = layout->side * 0.5f;
        if (play.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorPlay, 0, 0, play.clickOrder);
        // The times either side of the bar, in room for the longer so that the bar keeps its place.
        String total = Prog_Clock(frame, (u64)layout->length);
        f32 clock = ceilf(R_TextWidth(m->detail, total)) + 2 * floorf(8.0f * s + 0.5f);
        // While the bar is dragged, where it is dragged to.
        u64 shownAt = state->player.scrubbing && layout->seekBlock ? (u64)((f64)layout->seekAt * layout->length) : Min(layout->at, (u64)layout->length);
        UI_SetNextFont(m->detail);
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        Prog_Label(Prog_Clock(frame, shownAt), UI_Pixels(clock), layout->side, 0, theme->text, 0.5f);
        Prog__VideoSeek(state, layout, m);
        UI_SetNextFont(m->detail);
        Prog_Label(total, UI_Pixels(clock), layout->side, 0, theme->textDim, 0.5f);
        String speaker = !layout->level ? Icon_VolumeX : layout->level < 34 ? Icon_Volume : layout->level < 67 ? Icon_Volume1 : Icon_Volume2;
        UI_Interaction mute = Prog_TextButton(S("VideoMute"), speaker, m->icons, UI_Pixels(layout->side), layout->side, 0, theme->text, theme->text, theme->iconDisabled, true, m);
        UI_Block *speakerBlock = UI->parent->last;
        speakerBlock->props.cornerRadius = layout->side * 0.5f;
        speakerBlock->flags |= UI_Flag_TakesWheel;
        layout->speakerX = layout->left + layout->pad + (speakerBlock->rect.x0 - bar->rect.x0 - layout->pad);
        layout->notches += Prog_WheelNotches(speakerBlock);
        if (mute.clicked) Prog_QueueCommand(state, Prog_CommandKind_InspectorMute, 0, 0, mute.clickOrder);
    }
}

// The box over the bar where the pointer is on it, with what is there in the video and the time.
function void Prog__VideoPeek(Prog_State *state, const Prog__VideoLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_VideoStrip *strip = &state->player.strip;
    f32 boxWidth = MaxF32(layout->peekWidth, ceilf(R_TextWidth(m->detail, Prog_Clock(frame, (u64)layout->length)))) + 2 * layout->rimmed;
    UI_SetNextFloatingOffset((UI_Vec2){ UI_Clamp(floorf(layout->seekX - boxWidth * 0.5f), 0, MaxF32(0, layout->roomWidth - boxWidth)), layout->peekTop });
    UI_SetNextPrefWidth(UI_Pixels(boxWidth));
    UI_SetNextPrefHeight(UI_Pixels(layout->peekBoxHeight));
    UI_SetNextCornerRadius(floorf(6.0f * m->scale + 0.5f));
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(layout->opacity);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog_FloatingFill(), .border = theme->tabBorder });
    UI_Block *box = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
    UI_Parent(box) {
        // Half a pixel in from its edges, so that its neighbors in the texture do not show at them.
        f32 across = (f32)(strip->width * Prog_StripColumns), down = (f32)(strip->height * (Prog_StripTiles / Prog_StripColumns));
        f32 tileX = (f32)((i32)(layout->shownTile % Prog_StripColumns) * strip->width), tileY = (f32)((i32)(layout->shownTile / Prog_StripColumns) * strip->height);
        R_Rect uv = { (tileX + 0.5f) / across, (tileY + 0.5f) / down, (tileX + (f32)strip->width - 0.5f) / across, (tileY + (f32)strip->height - 0.5f) / down };
        UI_SetNextFloatingOffset((UI_Vec2){ floorf((boxWidth - layout->peekWidth) * 0.5f), layout->rimmed });
        UI_SetNextPrefWidth(UI_Pixels(layout->peekWidth));
        UI_SetNextPrefHeight(UI_Pixels(layout->peekHeight));
        UI_SetNextColors((UI_Colors){ .background = theme->background });
        if (layout->shownTile < Prog_StripTiles) UI_SetNextImage(strip->texture, uv, (UI_Vec2){ layout->peekWidth, layout->peekHeight }, (R_Color){ 1, 1, 1, 1 });
        UI_AddBlock(UI_Flag_Floating | (layout->shownTile < Prog_StripTiles ? UI_Flag_DrawImage : UI_Flag_DrawBackground));
        UI_SetNextFloatingOffset((UI_Vec2){ 0, layout->rimmed + layout->peekHeight });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(layout->peekLabel));
        UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
        UI_SetNextFont(m->detail);
        UI_SetNextColors((UI_Colors){ .text = theme->text });
        UI_SetNextText(Prog_Clock(frame, (u64)((f64)layout->seekAt * layout->length)));
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
    }
}

// How loud it is, in the slider: its fill rises from the bottom as far as that, `rise` at most, with its knob there, in the middle of a box
// `boxWidth` wide.
function void Prog__VideoVolumeFill(const Prog__VideoLayout *layout, f32 boxWidth, f32 rise, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 thick = MaxF32(3, floorf(4.0f * s + 0.5f)), knob = floorf(12.0f * s + 0.5f), filled = floorf(rise * (f32)layout->level / 100.0f + 0.5f);
    f32 middle = floorf((boxWidth - thick) * 0.5f);
    for (u32 layer = 0; layer < 2; ++layer) {
        UI_SetNextFloatingOffset((UI_Vec2){ middle, layer ? rise - filled : 0 });
        UI_SetNextPrefWidth(UI_Pixels(thick));
        UI_SetNextPrefHeight(UI_Pixels(layer ? filled : rise));
        UI_SetNextCornerRadius(thick * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = layer ? theme->accent : theme->track });
        if (!layer || filled > 0) UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ floorf((boxWidth - knob) * 0.5f), UI_Clamp(rise - filled - floorf(knob * 0.5f), 0, rise - knob) });
    UI_SetNextPrefWidth(UI_Pixels(knob));
    UI_SetNextPrefHeight(UI_Pixels(knob));
    UI_SetNextCornerRadius(knob * 0.5f);
    UI_SetNextColors((UI_Colors){ .background = theme->text });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
}

// The slider over the speaker, in a frosted box of its own, the way down to the speaker counting as over it, with the percent over it.
function void Prog__VideoVolume(Prog_State *state, Prog__VideoLayout *layout, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    f32 rise = floorf(132.0f * s + 0.5f), inset = floorf(8.0f * s + 0.5f), label = m->detail->lineHeight + floorf(4.0f * s + 0.5f);
    f32 boxWidth = layout->side + 2 * floorf(4.0f * s + 0.5f), boxHeight = label + rise + 2 * inset, rim = floorf(6.0f * s + 0.5f);
    f32 boxX = UI_Clamp(layout->speakerX + floorf((layout->side - boxWidth) * 0.5f), 0, MaxF32(0, layout->roomWidth - boxWidth));
    f32 boxY = MaxF32(0, layout->top + layout->pad - rim - boxHeight);
    UI_SetNextFloatingOffset((UI_Vec2){ boxX, boxY });
    UI_SetNextPrefWidth(UI_Pixels(boxWidth));
    UI_SetNextPrefHeight(UI_Pixels(layout->top + layout->pad - boxY));
    UI_Block *zone = UI_AddBlockFromKey(layout->zoneKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
    layout->notches += Prog_WheelNotches(zone);
    UI_Parent(zone) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(boxHeight));
        UI_SetNextCornerRadius(floorf(boxWidth * 0.5f));
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextOpacity(layout->opacity);
        UI_SetNextBlur(Prog_FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = Prog_FloatingFill(), .border = theme->tabBorder });
        UI_Block *box = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        UI_Parent(box) {
            UI_SetNextFloatingOffset((UI_Vec2){ 0, inset });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(label));
            UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
            UI_SetNextFont(m->detail);
            UI_SetNextColors((UI_Colors){ .text = theme->textDim });
            UI_SetNextText(StrFormat(&state->frameArena, "%u", layout->level));
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            UI_SetNextFloatingOffset((UI_Vec2){ 0, inset + label });
            UI_SetNextPrefWidth(UI_Pixels(boxWidth));
            UI_SetNextPrefHeight(UI_Pixels(rise));
            UI_Block *slider = UI_AddBlockFromKey(layout->sliderKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
            UI_Interaction drag = UI_InteractionFromBlock(slider);
            layout->notches += Prog_WheelNotches(slider);
            if (drag.pressed) state->player.volumeDragging = true;
            if (state->player.volumeDragging && drag.active) state->player.volumeDragged = (u8)(UI_Clamp((slider->rect.y1 - UI->mouse.y) / MaxF32(1, rise), 0, 1) * 100 + 0.5f);
            if (state->player.volumeDragging && !drag.active) {
                state->player.volumeDragging = false;
                Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, UINT64_MAX)->target = state->player.volumeDragged;
            }
            UI_Parent(slider) Prog__VideoVolumeFill(layout, boxWidth, rise, m);
        }
    }
}

// A video's controls, as a phone's player has them, in a frosted bar: Play or Pause, the time it is at, how far it has played, which a press
// or a drag seeks along, its length, and its speaker, the buttons round as the bar is. Under the picture where the room has space for them
// below it, where they always show; else over the picture's bottom, showing while the pointer moves over the picture and for two seconds
// after, and while the video is not playing, fading in and out. `x`, `y` are where the picture is in the room the block being built is,
// `shownWidth` by `shownHeight` its size there.
// The speaker turns the sound off and on; under the pointer, as Sonora's, a slider rises over it, which a press or a drag sets how loud by,
// and the wheel over either turns it up and down, a twentieth a notch, which turns the sound on.
function void Prog__VideoControls(Prog_State *state, UI_Block *view, f32 x, f32 y, f32 shownWidth, f32 shownHeight, f32 roomWidth, f32 roomHeight,
                                  const Prog_Metrics *m)
{
    Prog__VideoLayout made = { .roomWidth = roomWidth }, *layout = &made;
    f32 s = m->scale, gap = floorf(10.0f * s + 0.5f);
    layout->side = Prog_ToolbarButtonHeight(m), layout->pad = floorf(6.0f * s + 0.5f);
    layout->height = layout->side + 2 * layout->pad, layout->width = MinF32(layout->roomWidth, MinF32(floorf(560.0f * s + 0.5f), MaxF32(floorf(300.0f * s + 0.5f), shownWidth - 2 * gap)));
    layout->left = UI_Clamp(floorf(x + (shownWidth - layout->width) * 0.5f), 0, MaxF32(0, layout->roomWidth - layout->width));
    b32 below = roomHeight - (y + shownHeight) >= layout->height + gap;
    layout->top = below ? y + shownHeight + gap : y + shownHeight - layout->height - gap;
    u64 hash = MapHashBytes(state->preview.path.value, state->preview.path.length), now = UI->nowMicroseconds;
    b32 mine = (state->player.job || state->player.videoJob) && state->player.hash == hash;
    layout->playing = mine && state->player.videoJob && !state->player.videoPaused;
    b32 framed = state->player.videoTexture.u64[0] && state->player.videoHash == hash;
    // How loud, and whether the slider is open: while the pointer is over the speaker, the slider or the way between them, or drags it.
    UI_Key speakerKey = UI_KeyFromStr(0, S("VideoMute"));
    layout->zoneKey = UI_KeyFromStr(0, S("VideoVolumeZone")), layout->sliderKey = UI_KeyFromStr(0, S("VideoVolume"));
    b32 volumeOpen = UI->hotKey == speakerKey || UI->hotKey == layout->zoneKey || UI->hotKey == layout->sliderKey || UI->activeKey == layout->sliderKey;
    layout->level = state->player.volumeDragging ? state->player.volumeDragged : state->player.videoUnmuted ? state->options.audioVolume : 0;
    atomic_store(&state->player.volume, layout->level);
    // Over the picture, they show while the pointer moves over it and a little after.
    b32 over = UI->mouseKnown && UI_Contains(view->rect, UI->mouse);
    b32 moved = over && (UI->mouse.x != state->player.videoPointer.x || UI->mouse.y != state->player.videoPointer.y);
    if (moved) state->player.videoPointerAt = now;
    state->player.videoPointer = UI->mouse;
    // The small pictures over the bar are read as the pointer moves over the video, so that they are there once it comes to the bar.
    layout->length = MaxF64(state->preview.seconds * 1000, 1);
    layout->seekKey = UI_KeyFromStr(0, S("VideoSeek"));
    layout->seekBlock = UI_Find(layout->seekKey);
    b32 pointing = layout->seekBlock && (UI->hotKey == layout->seekKey || UI->activeKey == layout->seekKey);
    f32 seekWidth = layout->seekBlock ? MaxF32(1, layout->seekBlock->rect.x1 - layout->seekBlock->rect.x0) : 1;
    layout->seekAt = layout->seekBlock ? UI_Clamp((UI->mouse.x - layout->seekBlock->rect.x0) / seekWidth, 0, 1) : 0;
    Prog_VideoStrip *strip = &state->player.strip;
    f64 share = state->preview.seconds / Prog_StripTiles;
    u32 tile = Min((u32)(layout->seekAt * (f32)Prog_StripTiles), (u32)Prog_StripTiles - 1);
    if ((moved || strip->hash == hash) && state->preview.seconds > 0 && !Prog_Distant(state)) Prog__AskForStrip(state, hash, pointing ? tile : UINT32_MAX, now);
    if (strip->hash == hash) strip->frame = UI->frameIndex;
    UI_Key key = UI_KeyFromStr(0, S("VideoControls"));
    b32 wanted = below || !layout->playing || state->player.scrubbing || volumeOpen || (over && now - Min(state->player.videoPointerAt, now) < Prog_Microseconds(Prog_Wait_VideoControls));
    layout->opacity = Prog_Steady(key, wanted ? 1.0f : 0.0f, Prog_Motion_VideoControls);
    if (layout->opacity <= 0) return;
    // The box over the bar where the pointer is on it, with what is there in the video and the time; the time alone, as a tip, where there is no
    // room for it over the bar or nothing to show.
    f32 fit = floorf(176.0f * s + 0.5f) / (f32)Max(Max(state->preview.imageWidth, state->preview.imageHeight), 1);
    layout->rimmed = floorf(4.0f * s + 0.5f);
    layout->peekWidth = floorf((f32)state->preview.imageWidth * fit + 0.5f);
    layout->peekHeight = floorf((f32)state->preview.imageHeight * fit + 0.5f);
    layout->peekLabel = m->detail->lineHeight + floorf(4.0f * s + 0.5f);
    layout->peekBoxHeight = layout->rimmed + layout->peekHeight + layout->peekLabel;
    layout->peekTop = layout->top - floorf(8.0f * s + 0.5f) - layout->peekBoxHeight;
    layout->shownTile = strip->hash == hash ? Prog_StripShown(strip->states, tile, share) : (u32)Prog_StripTiles;
    layout->peeking = pointing && layout->peekTop >= 0 && strip->hash == hash && (layout->shownTile < Prog_StripTiles || strip->coarse || strip->exact);
    layout->at = mine || framed ? state->player.videoClock : 0;
    Prog__VideoBar(state, layout, m);
    if (layout->peeking) Prog__VideoPeek(state, layout, m);
    if (volumeOpen || state->player.volumeDragging) Prog__VideoVolume(state, layout, m);
    // The wheel over the speaker or the slider, a twentieth a notch, which turns the sound on.
    if (layout->notches) Prog_QueueCommand(state, Prog_CommandKind_InspectorVolume, 0, 0, 0)->target = (u64)Max(0, Min((i32)(layout->level ? layout->level : 0) + layout->notches * 5, 100));
    if (layout->opacity < 1) UI_KeepAnimating();
    // Hidden once the pointer has rested a while, which needs a frame then though nothing else moves.
    if (!below && layout->playing && over) Prog_WakeAt(state, state->player.videoPointerAt + Prog_Microseconds(Prog_Wait_VideoControls));
}

// The video playing in the inspector shows the frame whose time has come, from the ring its decoding fills, put into its texture, the late
// ones before it passed over, and the window wakes for the next one, whether or not anything is animated.
function void Prog_VideoAdvance(Prog_State *state)
{
    // The small pictures along its bar go once the bar is no longer drawn.
    if (state->player.strip.hash && state->player.strip.frame + 1 < UI->frameIndex) Prog_DropStrip(state);
    Prog_VideoFrames *video = state->player.video;
    if (!video) return;
    u64 now = PlatformNowMicroseconds(), taken = atomic_load(&video->taken), written = atomic_load(&video->written);
    // Its first frame lets its sound and its clock go, held until it came, so that they start with it.
    if (state->player.videoWaiting && written > taken) {
        state->player.videoWaiting = false;
        state->player.videoHeardAt = state->player.videoClockAt = now;
        state->player.videoClockBase = state->player.videoClock;
        atomic_store(&state->player.held, false);
    }
    u64 clock = Prog_VideoClock(state, now);
    u64 due = Prog_VideoDue(video, taken, written, clock);
    if (due != UINT64_MAX) {
        Prog_ShowVideoFrame(state, video, video->pixels + (due % Prog_VideoRing) * (u64)video->width * (u64)video->height * 4, state->player.hash);
        taken = due + 1;
        atomic_store(&video->taken, taken);
    }
    if (!state->player.videoPaused) UI_WakeAt(Prog_VideoNext(video, taken, written, clock, now));
}

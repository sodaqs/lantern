// A picture in the inspector: fitted, zoomed and moved, with the pixel under the pointer.

// The pixel at (`x`, `y`) of the inspector's picture, read back from the graphics card as the pointer comes to it.
function u32 Prog__PreviewPixel(Prog_State *state, i32 x, i32 y)
{
    u64 texture = state->preview.texture.u64[0];
    if (state->inspector.pixelRead.texture != texture || state->inspector.pixelRead.filled != state->preview.submitted || state->inspector.pixelRead.x != x || state->inspector.pixelRead.y != y) {
        state->inspector.pixelRead.texture = texture, state->inspector.pixelRead.filled = state->preview.submitted;
        state->inspector.pixelRead.x = x, state->inspector.pixelRead.y = y;
        state->inspector.pixelRead.color = R_TextureReadPixel(state->preview.texture, x, y);
    }
    return state->inspector.pixelRead.color;
}

// The inspector's image: fitted, at its own size or zoomed, centered in the view and dragged to move it while it does not fit,
// over a checkered grid, with a minimap of the part in sight. An audio file's waveform fills the view instead, in the accent.
function void Prog__InspectorImage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // The picture keeps inside a margin, wider above it and at the right, where the scroll bar of the text view would be.
    f32 s = m->scale, left = floorf(10.4f * s + 0.5f), right = floorf(15.2f * s + 0.5f), top = floorf(18.4f * s + 0.5f), bottom = floorf(8.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorImage")), UI_Flag_Clip | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction drag = UI_InteractionFromBlock(view);
    f32 roomWidth = MaxF32(1, view->rect.x1 - view->rect.x0 - left - right), roomHeight = MaxF32(1, view->rect.y1 - view->rect.y0 - top - bottom);
    f32 width = (f32)Max(state->preview.imageWidth, 1), height = (f32)Max(state->preview.imageHeight, 1);
    f32 fit = MinF32(roomWidth / width, roomHeight / height), least = MinF32(fit, 1), fitted = Prog__FittedScale(state, fit);
    state->preview.imageFit = fit;
    f32 scale = state->preview.imageScaleMode == Prog_ImageScale_Fit ? fitted : state->preview.imageScaleMode == Prog_ImageScale_Original ? 1 : state->preview.imageScale;
    // The wheel zooms by a steady ratio, a fine-grained one smoothly, and a double click goes between fitting the view and 1:1, both about
    // the point under the pointer, which stays where it is.
    f32 wanted = scale;
    b32 audio = state->preview.waveform;
    if (!audio && UI->hotKey == view->key && UI->wheel.y != 0 && !(UI->mods & KeyMod_Control)) wanted = MinF32(MaxF32(scale * powf(1.2f, UI->wheel.y), least), 32.0f);
    b32 toFit = !audio && drag.pressed && drag.pressCount == 2 && state->preview.imageScaleMode != Prog_ImageScale_Fit;
    if (!audio && drag.pressed && drag.pressCount == 2) wanted = toFit ? fitted : 1;
    if (wanted != scale || toFit) {
        f32 px = UI->mouse.x - view->rect.x0 - left, py = UI->mouse.y - view->rect.y0 - top;
        f32 u = (px - ((roomWidth - width * scale) * 0.5f + state->preview.imagePan.x)) / scale, v = (py - ((roomHeight - height * scale) * 0.5f + state->preview.imagePan.y)) / scale;
        state->preview.imagePan.x = px - u * wanted - (roomWidth - width * wanted) * 0.5f;
        state->preview.imagePan.y = py - v * wanted - (roomHeight - height * wanted) * 0.5f;
        state->preview.imageScaleMode = toFit ? Prog_ImageScale_Fit : wanted == 1 ? Prog_ImageScale_Original : Prog_ImageScale_Custom;
        state->preview.imageScale = wanted;
        scale = wanted;
    }
    f32 shownWidth = audio ? roomWidth : floorf(width * scale + 0.5f), shownHeight = audio ? roomHeight : floorf(height * scale + 0.5f);
    if (drag.pressed) state->preview.imageDragFrom = UI->mouse;
    if (drag.active && drag.isDragging && !audio && !state->player.scrubbing) {
        state->preview.imagePan.x += UI->mouse.x - state->preview.imageDragFrom.x;
        state->preview.imagePan.y += UI->mouse.y - state->preview.imageDragFrom.y;
        state->preview.imageDragFrom = UI->mouse;
    }
    f32 spareX = MaxF32(0, (shownWidth - roomWidth) * 0.5f), spareY = MaxF32(0, (shownHeight - roomHeight) * 0.5f);
    state->preview.imagePan.x = MinF32(MaxF32(state->preview.imagePan.x, -spareX), spareX);
    state->preview.imagePan.y = MinF32(MaxF32(state->preview.imagePan.y, -spareY), spareY);
    // In the room's coordinates.
    f32 x = floorf((roomWidth - shownWidth) * 0.5f + state->preview.imagePan.x), y = floorf((roomHeight - shownHeight) * 0.5f + state->preview.imagePan.y);
    UI_Parent(view) {
        UI_SetNextFloatingOffset((UI_Vec2){ left, top });
        UI_SetNextPrefWidth(UI_Pixels(roomWidth));
        UI_SetNextPrefHeight(UI_Pixels(roomHeight));
        UI_Block *room = UI_AddBlock(UI_Flag_Floating | UI_Flag_Clip);
        UI_Parent(room) {
            // The grid: squares a little lighter than the background between plain ones.
            if (!state->inspector.imageHideGrid && !audio) {
                f32 cell = floorf(36.0f * s + 0.5f);
                R_Color light = theme->background;
                light.r += 4.0f / 255.0f, light.g += 4.0f / 255.0f, light.b += 5.0f / 255.0f;
                for (u32 row = 0; (f32)row * cell < roomHeight; ++row) {
                    for (u32 column = (row + 1) & 1; (f32)column * cell < roomWidth; column += 2) {
                        UI_SetNextFloatingOffset((UI_Vec2){ (f32)column * cell, (f32)row * cell });
                        UI_SetNextPrefWidth(UI_Pixels(cell));
                        UI_SetNextPrefHeight(UI_Pixels(cell));
                        UI_SetNextColors((UI_Colors){ .background = light });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
            }
            // An audio file's waveform shows how far it has played: what is heard in the accent, the rest dimmed, with the playhead between,
            // which goes on smoothly from what the player last said. A press on it, and a drag after, moves the playhead under the pointer,
            // and letting go plays from there, so that ffmpeg starts again once rather than at every step; a faint line under the pointer
            // shows where a press would go.
            f32 start = view->rect.x0 + left + x;
            f32 pointed = UI_Clamp((UI->mouse.x - start) / MaxF32(shownWidth, 1), 0, 1);
            // A video plays under controls of its own, Prog__VideoControls.
            b32 video = !audio && Prog_IsVideo(state->preview.path);
            b32 across = UI->mouse.x >= start && UI->mouse.x < start + shownWidth;
            if (audio && drag.pressed && across) state->player.scrubbing = true;
            // A video's controls keep it themselves, built after this.
            if (!video && (!audio || (!drag.active && !drag.released))) state->player.scrubbing = false;
            // The frame it is let go in still shows it where it was dropped, as the seek starts playing from there only on the next.
            b32 dropped = state->player.scrubbing && drag.released;
            if (dropped) {
                Prog_QueueCommand(state, Prog_CommandKind_InspectorSeek, 0, 0, UINT64_MAX)->target = (u64)((f64)pointed * state->preview.seconds * 1000);
                state->player.scrubbing = false;
            }
            u64 previewHash = MapHashBytes(state->preview.path.value, state->preview.path.length);
            b32 played = audio && state->player.job && state->player.hash == previewHash;
            // A video shows the frame that plays, and the one it stopped on, in place of its still.
            b32 framed = video && state->player.videoTexture.u64[0] && state->player.videoHash == previewHash;

            P_Progress *progress = &state->player.progress[state->player.slot];
            u64 heard = atomic_load(&progress->doneBytes), now = UI->nowMicroseconds;
            if (heard != state->player.playheadHeard) state->player.playheadHeard = heard, state->player.playheadAt = now;
            u64 since = played && !atomic_load(&progress->paused) ? Min((now - Min(state->player.playheadAt, now)) / 1000, (u64)250) : 0;
            f64 length = MaxF64(state->preview.seconds * 1000, 1);
            f64 along = state->player.scrubbing || dropped ? (f64)pointed : played ? MinF64((f64)(heard + since) / length, 1) : 0;
            b32 split = audio && (state->player.scrubbing || dropped || played);
            f32 cut = split ? floorf((f32)along * shownWidth) : shownWidth;
            R_Color dim = theme->accent;
            dim.a *= 0.35f;
            for (u32 part = 0; part < 2; ++part) {
                f32 from = part ? cut : 0, to = part ? shownWidth : cut;
                if (to <= from) continue;
                UI_SetNextFloatingOffset((UI_Vec2){ x + from, y });
                UI_SetNextPrefWidth(UI_Pixels(to - from));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                R_Rect uv = { from / shownWidth, 0, to / shownWidth, 1 };
                R_Color tint = !audio ? (R_Color){ 1, 1, 1, 1 } : part ? dim : theme->accent;
                UI_SetNextImage(framed ? state->player.videoTexture : state->preview.texture, audio ? uv : (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ to - from, shownHeight }, tint);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
            }
            if (video) Prog__VideoControls(state, view, x, y, shownWidth, shownHeight, roomWidth, roomHeight, m);
            f32 head = MaxF32(1, floorf(1.6f * s + 0.5f));
            if (split) {
                UI_SetNextFloatingOffset((UI_Vec2){ x + cut - floorf(head * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(head));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                UI_SetNextColors((UI_Colors){ .background = theme->text });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                // Thirty times a second is as smooth as a playhead this slow can look.
                if (played && !atomic_load(&progress->paused)) UI_WakeAt(now + 33000);
            }
            if (audio && !state->player.scrubbing && UI->hotKey == view->key && UI->mouse.x >= start && UI->mouse.x < start + shownWidth) {
                R_Color faint = theme->text;
                faint.a *= 0.3f;
                UI_SetNextFloatingOffset((UI_Vec2){ x + floorf(pointed * shownWidth) - floorf(head * 0.5f), y });
                UI_SetNextPrefWidth(UI_Pixels(head));
                UI_SetNextPrefHeight(UI_Pixels(shownHeight));
                UI_SetNextColors((UI_Colors){ .background = faint });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            // The time under the pointer, or where the playhead is dragged to, beside it and inside the waveform.
            if (audio && state->preview.seconds > 0 && (state->player.scrubbing || (UI->hotKey == view->key && across))) {
                String at = Prog_Clock(&state->frameArena, (u64)((f64)pointed * state->preview.seconds * 1000));
                f32 pad = floorf(4.8f * s + 0.5f), tagWidth = R_TextWidth(m->detail, at) + 2 * pad, tagHeight = floorf(m->line * 1.3f), lineX = x + floorf(pointed * shownWidth);
                UI_SetNextFloatingOffset((UI_Vec2){ lineX + pad + tagWidth > x + shownWidth ? lineX - pad - tagWidth : lineX + pad, y + pad });
                UI_SetNextPrefWidth(UI_Pixels(tagWidth));
                UI_SetNextPrefHeight(UI_Pixels(tagHeight));
                UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
                UI_SetNextFont(m->detail);
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextColors((UI_Colors){ .background = theme->menu, .text = theme->text });
                UI_SetNextText(at);
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawText);
            }
            // Its edge, for pictures with clear parts.
            f32 line = MaxF32(1, floorf(0.8f * s + 0.5f));
            UI_SetNextFloatingOffset((UI_Vec2){ x - line, y - line });
            UI_SetNextPrefWidth(UI_Pixels(shownWidth + 2 * line));
            UI_SetNextPrefHeight(UI_Pixels(shownHeight + 2 * line));
            UI_SetNextBorderThickness(line);
            UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
            UI_AddBlock(UI_Flag_Floating | (audio ? 0 : UI_Flag_DrawBorder));
        }
        // Zoomed in far enough that its pixels show, the one under the pointer is read out beside it: its color, its value and where it is. A rough
        // copy has none of its own.
        f32 overX = UI->mouse.x - (view->rect.x0 + left + x), overY = UI->mouse.y - (view->rect.y0 + top + y);
        b32 over = UI->hotKey == view->key && !drag.active && overX >= 0 && overY >= 0 && overX < shownWidth && overY < shownHeight;
        if (!audio && over && scale >= 4 && state->preview.image && !state->preview.draft && state->preview.texture.u64[0] && state->preview.textureWidth > 0 && state->preview.textureHeight > 0) {
            i32 px = Min((i32)(overX / scale), (i32)width - 1), py = Min((i32)(overY / scale), (i32)height - 1);
            i32 tx = Min((i32)((f32)px * (f32)state->preview.textureWidth / width), state->preview.textureWidth - 1);
            i32 ty = Min((i32)((f32)py * (f32)state->preview.textureHeight / height), state->preview.textureHeight - 1);
            u32 pixel = Prog__PreviewPixel(state, tx, ty);
            u32 r = pixel & 0xFF, g = (pixel >> 8) & 0xFF, b = (pixel >> 16) & 0xFF, a = pixel >> 24;
            Arena *frame = &state->frameArena;
            String value = a == 255 ? StrFormat(frame, "#%02X%02X%02X", r, g, b) : StrFormat(frame, "#%02X%02X%02X%02X", r, g, b, a);
            String where = StrFormat(frame, "%d, %d", px, py);
            f32 pad = floorf(6.4f * s + 0.5f), swatch = floorf(m->line * 0.9f), tall = m->row;
            f32 cardWidth = pad + swatch + pad + R_TextWidth(m->detail, value) + m->gap + R_TextWidth(m->detail, where) + pad;
            f32 cardX = UI->mouse.x - view->rect.x0 + floorf(16.0f * s), cardY = UI->mouse.y - view->rect.y0 + floorf(16.0f * s);
            if (cardX + cardWidth > view->rect.x1 - view->rect.x0) cardX = UI->mouse.x - view->rect.x0 - floorf(8.0f * s) - cardWidth;
            if (cardY + tall > view->rect.y1 - view->rect.y0) cardY = UI->mouse.y - view->rect.y0 - floorf(8.0f * s) - tall;
            UI_SetNextFloatingOffset((UI_Vec2){ floorf(cardX), floorf(cardY) });
            UI_SetNextPrefWidth(UI_Pixels(cardWidth));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextBorderThickness(m->stroke);
            UI_SetNextColors((UI_Colors){ .background = Prog_ReadableFill(), .border = theme->tabBorder });
            UI_Block *card = UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_Parent(card) {
                UI_SetNextPrefWidth(UI_Pixels(swatch));
                UI_SetNextPrefHeight(UI_Pixels(swatch));
                UI_SetNextCornerRadius(floorf(2.4f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = { (f32)r / 255.0f, (f32)g / 255.0f, (f32)b / 255.0f, 1 }, .border = theme->tabBorder });
                UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_DrawBorder);
                Prog_Spacer(UI_Pixels(pad), UI_Pixels(tall));
                UI_SetNextFont(m->detail);
                Prog_Label(value, UI_TextContent(), tall, 0, theme->text, 0);
                Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(tall));
                UI_SetNextFont(m->detail);
                Prog_Label(where, UI_TextContent(), tall, 0, theme->textDim, 0);
            }
        }
        // The minimap: the whole picture dimmed in the bottom right corner, with the part in sight bright and outlined.
        if (!state->inspector.imageHideMinimap && (shownWidth > roomWidth + 0.5f || shownHeight > roomHeight + 0.5f)) {
            f32 most = floorf(240.0f * s + 0.5f), tall = floorf(160.0f * s + 0.5f), shrink = MinF32(most / width, tall / height);
            f32 mapWidth = floorf(width * shrink), mapHeight = floorf(height * shrink), edge = floorf(1.6f * s + 0.5f);
            f32 mapX = left + roomWidth - floorf(10.4f * s + 0.5f) - mapWidth, mapY = top + roomHeight - floorf(10.4f * s + 0.5f) - mapHeight;
            UI_SetNextFloatingOffset((UI_Vec2){ mapX - edge, mapY - edge });
            UI_SetNextPrefWidth(UI_Pixels(mapWidth + 2 * edge));
            UI_SetNextPrefHeight(UI_Pixels(mapHeight + 2 * edge));
            UI_SetNextBorderThickness(edge);
            UI_SetNextColors((UI_Colors){ .background = theme->background, .border = theme->outline });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
            UI_SetNextFloatingOffset((UI_Vec2){ mapX, mapY });
            UI_SetNextPrefWidth(UI_Pixels(mapWidth));
            UI_SetNextPrefHeight(UI_Pixels(mapHeight));
            UI_SetNextImage(state->preview.texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ mapWidth, mapHeight }, (R_Color){ 0.35f, 0.35f, 0.35f, 1 });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
            R_Rect seen = {
                MaxF32(0, -x / shownWidth), MaxF32(0, -y / shownHeight),
                MinF32(1, (roomWidth - x) / shownWidth), MinF32(1, (roomHeight - y) / shownHeight),
            };
            f32 seenWidth = floorf((seen.x1 - seen.x0) * mapWidth), seenHeight = floorf((seen.y1 - seen.y0) * mapHeight);
            UI_SetNextFloatingOffset((UI_Vec2){ mapX + floorf(seen.x0 * mapWidth), mapY + floorf(seen.y0 * mapHeight) });
            UI_SetNextPrefWidth(UI_Pixels(seenWidth));
            UI_SetNextPrefHeight(UI_Pixels(seenHeight));
            UI_SetNextImage(state->preview.texture, seen, (UI_Vec2){ seenWidth, seenHeight }, (R_Color){ 1, 1, 1, 1 });
            UI_SetNextBorderThickness(MaxF32(1, floorf(1.2f * s + 0.5f)));
            UI_SetNextColors((UI_Colors){ .border = theme->text });
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage | UI_Flag_DrawBorder);
        }
    }
}

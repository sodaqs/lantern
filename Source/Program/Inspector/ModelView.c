// A 3D model in the inspector, turned by dragging.

// The model's axes in the view's lower left corner, as Blender and Herta show them: a short line to a dot for each, its letter beyond it, the
// farthest drawn first. They are the file's own, so that a Z-up file's Z points up. `rows` turns the view's Y-up space to the view.
function void Prog__ModelAxes(Prog_State *state, f32 width, f32 height, const f32 rows[3][3], const Prog_Metrics *m)
{
    local_persist const String names[3] = { SInit("X"), SInit("Y"), SInit("Z") };
    local_persist const u32 colors[3] = { 0xD57B7F, 0x83B993, 0x7C9ED5 };
    f32 s = m->scale, length = floorf(16.0f * s + 0.5f), dot = MaxF32(2, floorf(4.0f * s + 0.5f)), stroke = MaxF32(1, 1.5f * s), gap = floorf(3.0f * s + 0.5f);
    // Each axis in the view's Y-up space: a Z-up file's Y is the view's -Z and its Z the view's Y.
    f32 axes[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    if (state->preview.model.zUp) axes[1][1] = 0, axes[1][2] = -1, axes[2][1] = 1, axes[2][2] = 0;
    f32 tips[3][3];
    for (u32 a = 0; a < 3; ++a) for (u32 r = 0; r < 3; ++r) tips[a][r] = rows[r][0] * axes[a][0] + rows[r][1] * axes[a][1] + rows[r][2] * axes[a][2];
    // Room for the letters whichever way the axes point, as far as one pointing straight left or down reaches, so that the axes line up with
    // the left edge of the details below and keep their place as they turn.
    f32 letters = MaxF32(R_TextWidth(m->detail, names[0]), MaxF32(R_TextWidth(m->detail, names[1]), R_TextWidth(m->detail, names[2])));
    f32 ox = length + gap + letters, oy = height - (length + gap + m->line);
    if (ox > width || oy < 0) return;
    u32 order[3] = { 0, 1, 2 };
    for (u32 i = 0; i < 3; ++i) for (u32 j = i + 1; j < 3; ++j) if (tips[order[j]][2] < tips[order[i]][2]) { u32 swap = order[i]; order[i] = order[j]; order[j] = swap; }
    for (u32 i = 0; i < 3; ++i) {
        u32 a = order[i];
        R_Color color = Prog_HexColor(colors[a]);
        f32 dx = tips[a][0] * length, dy = -tips[a][1] * length, reach = sqrtf(dx * dx + dy * dy);
        // The line in a block around it, from its corner nearest the view's top left.
        f32 left = ox + MinF32(dx, 0) - stroke, top = oy + MinF32(dy, 0) - stroke;
        UI_SetNextFloatingOffset((UI_Vec2){ left, top });
        UI_SetNextPrefWidth(UI_Pixels(fabsf(dx) + 2 * stroke));
        UI_SetNextPrefHeight(UI_Pixels(fabsf(dy) + 2 * stroke));
        UI_SetNextLine((UI_Vec2){ ox - left, oy - top }, (UI_Vec2){ ox + dx - left, oy + dy - top }, stroke);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawLine);
        UI_SetNextFloatingOffset((UI_Vec2){ ox + dx - dot * 0.5f, oy + dy - dot * 0.5f });
        UI_SetNextPrefWidth(UI_Pixels(dot));
        UI_SetNextPrefHeight(UI_Pixels(dot));
        UI_SetNextCornerRadius(dot * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
        // The letter past the tip, along the axis, or above the middle when the axis points at the view.
        f32 ux = reach > 0.5f ? dx / reach : 0, uy = reach > 0.5f ? dy / reach : -1, letter = R_TextWidth(m->detail, names[a]);
        f32 away = reach + gap + (fabsf(ux) * letter + fabsf(uy) * m->line) * 0.5f;
        UI_SetNextFloatingOffset((UI_Vec2){ floorf(ox + ux * away - letter * 0.5f), floorf(oy + uy * away - m->line * 0.5f) });
        UI_SetNextPrefWidth(UI_Pixels(letter));
        UI_SetNextPrefHeight(UI_Pixels(m->line));
        UI_SetNextFont(m->detail);
        UI_SetNextColors((UI_Colors){ .text = color });
        UI_SetNextText(names[a]);
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
    }
}

// The model's parts to draw, with the see-through ones from the farthest to the nearest as `toward`, the view's depth row, sees them:
// each one's triangles written in that order over its indices, and the parts themselves in the order of their triangles' average depth.
function const R_MeshPart *Prog__ModelOrder(Prog_State *state, const f32 toward[4])
{
    Prog_ModelView *model = &state->preview.model;
    if (!model->seeTriangles) return model->parts;
    Arena *frame = &state->frameArena;
    R_MeshPart *parts = ArenaPushArrayNoZero(frame, model->partCount, R_MeshPart);
    MemCopy(parts, model->parts, model->partCount * sizeof(R_MeshPart));
    f32 *depth = ArenaPushArrayNoZero(frame, model->partCount, f32);
    u32 *sorted = ArenaPushArrayNoZero(frame, model->seeTriangles * 3, u32);
    for (u32 i = 0, at = 0; i < model->partCount; ++i) {
        u64 count = model->parts[i].count / 3;
        depth[i] = 0;
        if (!model->parts[i].blend || !count) continue;
        Scratch scratch = GetScratchEx(frame);
        f32 *keys = ArenaPushArrayNoZero(scratch.arena, count, f32);
        u32 *order = ArenaPushArrayNoZero(scratch.arena, count, u32);
        for (u64 t = 0; t < count; ++t) {
            const f32 *middle = model->seeMiddles + (u64)(at + t) * 3;
            keys[t] = toward[0] * middle[0] + toward[1] * middle[1] + toward[2] * middle[2];
            depth[i] += keys[t] / (f32)count;
            order[t] = (u32)t;
        }
        Prog_SortByKey(scratch.arena, keys, order, count);
        u32 *out = sorted + (u64)at * 3;
        for (u64 t = 0; t < count; ++t) MemCopy(out + t * 3, model->seeIndices + (u64)(at + order[t]) * 3, 12);
        R_MeshIndices(model->mesh, model->parts[i].first, out, count * 3);
        ReleaseScratch(scratch);
        at += (u32)count;
    }
    // The see-through parts among themselves, farthest first, in the places they had in the list; the solid ones stay.
    u32 *see = ArenaPushArrayNoZero(frame, model->partCount, u32);
    f32 *keys = ArenaPushArrayNoZero(frame, model->partCount, f32);
    u32 seeCount = 0;
    for (u32 i = 0; i < model->partCount; ++i) if (model->parts[i].blend) keys[i] = depth[i], see[seeCount++] = i;
    u32 *places = ArenaPushArrayNoZero(frame, Max(seeCount, 1u), u32);
    MemCopy(places, see, seeCount * 4);
    Prog_SortByKey(frame, keys, see, seeCount);
    for (u32 k = 0; k < seeCount; ++k) parts[places[k]] = model->parts[see[k]];
    return parts;
}

// A 3D model on the GPU, `height` tall above its details: dragging turns it about its up axis and tips it toward the view, the wheel zooms,
// and a double click puts it back as it first showed. It is drawn into a texture of the view's size whenever the view or the size changes.
function void Prog__InspectorModel(Prog_State *state, f32 height, const Prog_Metrics *m)
{
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorModel")), UI_Flag_Clip | UI_Flag_LeftMouseClickable | UI_Flag_TakesWheel);
    UI_Interaction drag = UI_InteractionFromBlock(view);
    if (drag.pressed) state->preview.model.dragFrom = UI->mouse;
    if (drag.pressed && drag.pressCount == 2) state->preview.model.yaw = 0.5235988f, state->preview.model.pitch = 0.3490659f, state->preview.model.zoom = 1;
    if (drag.active && drag.isDragging) {
        // A view's width of dragging turns it about once around.
        f32 turn = 6.2831853f / MaxF32(view->rect.x1 - view->rect.x0, 1);
        state->preview.model.yaw -= (UI->mouse.x - state->preview.model.dragFrom.x) * turn;
        state->preview.model.pitch = MinF32(MaxF32(state->preview.model.pitch + (UI->mouse.y - state->preview.model.dragFrom.y) * turn, -1.5533f), 1.5533f);
        state->preview.model.dragFrom = UI->mouse;
    }
    i32 notches = Prog_WheelNotches(view);
    if (notches) state->preview.model.zoom = MinF32(MaxF32(state->preview.model.zoom * powf(1.15f, (f32)notches), 0.2f), 20.0f);
    // What is shown eases to the turn and zoom asked for, as the RAD Debugger's views do, the zoom by its ratio; a new model starts there.
    if (state->preview.model.shownZoom <= 0) {
        state->preview.model.shownYaw = state->preview.model.yaw, state->preview.model.shownPitch = state->preview.model.pitch, state->preview.model.shownZoom = state->preview.model.zoom;
    } else {
        state->preview.model.shownYaw = UI_Approach(state->preview.model.shownYaw, state->preview.model.yaw, 0.0005f);
        state->preview.model.shownPitch = UI_Approach(state->preview.model.shownPitch, state->preview.model.pitch, 0.0005f);
        state->preview.model.shownZoom = expf(UI_Approach(logf(state->preview.model.shownZoom), logf(state->preview.model.zoom), 0.0005f));
    }
    i32 width = (i32)(view->rect.x1 - view->rect.x0), tall = (i32)(view->rect.y1 - view->rect.y0);
    // A view new this frame has no size yet.
    if (width <= 0 || tall <= 0) {
        UI_KeepAnimating();
        return;
    }
    if (width != state->preview.model.textureWidth || tall != state->preview.model.textureHeight) {
        R_TextureRelease(state->preview.model.texture);
        state->preview.model.texture = R_TexturePremultiplied(R_TextureCreateRGBA(width, tall, NULL));
        state->preview.model.textureWidth = width, state->preview.model.textureHeight = tall;
        state->preview.model.stale = true;
    }
    f32 now[3] = { state->preview.model.shownYaw, state->preview.model.shownPitch, state->preview.model.shownZoom };
    if (state->preview.model.stale || MemCompare(now, state->preview.model.drawn, sizeof(now))) {
        // Centered, turned about Y, tipped about X, and scaled so that its bounds fill 88% of the shorter side; depth is not zoomed, so that
        // it stays within the view space's -1 to 1.
        f32 cy = cosf(now[0]), sy = sinf(now[0]), cp = cosf(now[1]), sp = sinf(now[1]);
        f32 fit = 0.88f / state->preview.model.radius, s = fit * now[2];
        f32 r[3][3] = { { cy, 0, -sy }, { -sp * sy, cp, -sp * cy }, { cp * sy, sp, cp * cy } };
        f32 rows[3][4];
        for (u32 i = 0; i < 3; ++i) {
            f32 scale = i == 2 ? fit : s;
            for (u32 k = 0; k < 3; ++k) rows[i][k] = r[i][k] * scale;
            rows[i][3] = -(rows[i][0] * state->preview.model.center[0] + rows[i][1] * state->preview.model.center[1] + rows[i][2] * state->preview.model.center[2]);
        }
        f32 matrix[16] = { rows[0][0], rows[1][0], rows[2][0], 0, rows[0][1], rows[1][1], rows[2][1], 0, rows[0][2], rows[1][2], rows[2][2], 0, rows[0][3], rows[1][3], rows[2][3], 1 };
        MemCopy(state->preview.model.turn, r, sizeof(r));
        R_MeshDraw(state->preview.model.mesh, state->preview.model.texture, width, tall, matrix, Prog__ModelOrder(state, rows[2]), state->preview.model.partCount);
        MemCopy(state->preview.model.drawn, now, sizeof(now));
        state->preview.model.stale = false;
    }
    UI_Parent(view) {
        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
        UI_SetNextPrefWidth(UI_Pixels((f32)width));
        UI_SetNextPrefHeight(UI_Pixels((f32)tall));
        UI_SetNextImage(state->preview.model.texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ (f32)width, (f32)tall }, (R_Color){ 1, 1, 1, 1 });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawImage);
        Prog__ModelAxes(state, (f32)width, (f32)tall, state->preview.model.turn, m);
    }
    (void)m;
}

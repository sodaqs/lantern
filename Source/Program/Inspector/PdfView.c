// A PDF's pages in the inspector.

// A PDF's pages one below another, each as wide as the view, scrolled by the wheel and the scroll bar. The pages in sight are drawn at that
// width, one at a time, the first from the preview's picture until then, and one not drawn yet shows blank until it comes.
function void Prog__InspectorPdf(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, left = floorf(10.4f * s + 0.5f), right = floorf(18.4f * s + 0.5f), gap = floorf(9.6f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ left, gap, right, 0 });
    UI_Block *view = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorPdf")), UI_Flag_Clip | UI_Flag_Scrollable);
    if (state->inspectorResetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->inspectorResetScroll = false;
    }
    if (!UI->animate) view->scrollShown = view->scrollOffset;
    UI_LimitScrollEase(view);
    // A view new this frame has no size yet, so its pages come in the next.
    if (view->rect.y1 <= view->rect.y0) UI_KeepAnimating();
    f32 width = floorf(MaxF32(1, view->rect.x1 - view->rect.x0 - left - right));
    f32 from = MinF32(view->scrollOffset.y, view->scrollShown.y) - gap, to = MaxF32(view->scrollOffset.y, view->scrollShown.y) + (view->rect.y1 - view->rect.y0);
    u32 wanted = UINT32_MAX;
    f32 at = 0, skipped = 0;
    UI_Parent(view) {
        for (u32 i = 0; i < state->pdf.pageCount; ++i) {
            f32 height = floorf(width * state->pdf.sizes[2 * i + 1] / MaxF32(1, state->pdf.sizes[2 * i]) + 0.5f);
            if (at + height < from || at > to) {
                skipped += height + gap;
                at += height + gap;
                continue;
            }
            if (skipped > 0) Prog__Spacer(UI_Pixels(width), UI_Pixels(skipped));
            skipped = 0;
            Prog_PdfPage *drawn = NULL;
            for (u32 d = 0; d < Prog_PdfDrawn && !drawn; ++d) if (state->pdf.drawn[d].texture.u64[0] && state->pdf.drawn[d].page == i) drawn = &state->pdf.drawn[d];
            if (drawn) drawn->used = UI->frameIndex;
            // Drawn again once the view is a tenth wider or narrower than the page was drawn for.
            // Not while the inspector slides, whose widths on the way would each be drawn for nothing.
            if ((!drawn || fabsf((f32)drawn->width - width) > width * 0.1f) && wanted == UINT32_MAX && !state->inspectorSliding) wanted = i;
            R_TextureHandle texture = drawn ? drawn->texture : i == 0 && state->previewPicture ? state->previewTexture : (R_TextureHandle){0};
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(height));
            if (texture.u64[0]) {
                UI_SetNextImage(texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ width, height }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                UI_SetNextColors((UI_Colors){ .background = (R_Color){ 1, 1, 1, 1 } });
                UI_AddBlock(UI_Flag_DrawBackground);
            }
            Prog__Spacer(UI_Pixels(width), UI_Pixels(gap));
            at += height + gap;
        }
        if (skipped > 0) Prog__Spacer(UI_Pixels(width), UI_Pixels(skipped));
    }
    if (wanted != UINT32_MAX && !state->pdf.job && view->rect.y1 > view->rect.y0) {
        P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
        Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
        input->kind = Prog_JobKind_PdfPage;
        input->panel = Prog__PanelId(state);
        input->path = StrCopy(&job->arena, state->previewPath);
        input->copy = StrCopy(&job->arena, state->previewCopy);
        input->offset = wanted;
        input->size = (u64)width;
        job->input = input;
        state->pdf.job = job;
        P_JobSubmit(job);
    }
    (void)theme;
    Prog__ScrollBar(view, floorf(m->row * 3), S("InspectorPdf"), 1, m);
}

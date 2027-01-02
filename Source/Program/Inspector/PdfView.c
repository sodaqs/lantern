// A PDF's pages in the inspector.

typedef struct Prog__PdfInput {
    String path;
    String copy;  // where `path`, a server's file, is on disk
    u32 page;
    i32 width;    // to draw it at, in pixels
} Prog__PdfInput;

function void Prog__PdfPageRun(P_Job *job)
{
    const Prog__PdfInput *input = job->input;
    P_Image *image = job->result = ArenaPushStruct(&job->arena, P_Image);
    String copy = input->copy.length ? input->copy : Prog_ArchiveCopy(&job->arena, input->path, NULL, &job->cancelToken);
    if (!P_LoadPdfPage(&job->arena, copy.length ? copy : input->path, input->page, input->width, image)) *image = (P_Image){0};
}

function b32 Prog__PdfPageDone(Prog_State *state, P_Job *job)
{
    const Prog__PdfInput *input = job->input;
    if (state->preview.pdf.job == job) state->preview.pdf.job = NULL;
    const P_Image *image = job->result;
    if (image && image->pixels && state->preview.pdf.pageCount && StrIsEqual(input->path, state->preview.path)) Prog__KeepPdfPage(state, input->page, *image);
    return true;
}

global const Prog_JobType Prog_PdfPageJob = { .name = "PdfPage", .queue = Prog_Queue_Quick, .run = Prog__PdfPageRun, .done = Prog__PdfPageDone };

function void Prog__RequestPdfPage(Prog_State *state, u32 page, i32 width)
{
    P_Job *job = Prog_JobCreate(state, &Prog_PdfPageJob, Prog_PanelId(state));
    Prog__PdfInput *input = job->input = ArenaPushStruct(&job->arena, Prog__PdfInput);
    *input = (Prog__PdfInput){ .path = StrCopy(&job->arena, state->preview.path), .copy = StrCopy(&job->arena, state->preview.copy), .page = page, .width = width };
    state->preview.pdf.job = job;
    P_JobSubmit(job);
}

function void Prog__WarmPdfRun(P_Job *job)
{
    const String *path = job->input;
    P_Image page = {0};
    i32 width = 0, height = 0;
    P_LoadImageFile(&job->arena, *path, 64, &page, &width, &height);
}

global const Prog_JobType Prog_WarmPdfJob = { .name = "WarmPdf", .queue = Prog_Queue_Long, .run = Prog__WarmPdfRun };

// The first PDF listed in the run has a page of it drawn and dropped, off this thread: the system's renderer takes seconds to start, which the first
// PDF shown in the inspector would otherwise wait for.
function void Prog_WarmPdf(Prog_State *state)
{
    if (state->opening || Prog_Distant(state)) return;
    for (u64 i = 0; state->inspector.warmPdf && i < state->tab.directory.count; ++i) {
        String name = state->tab.directory.entries[i].file.name;
        if (state->tab.directory.entries[i].file.kind == P_FileKind_Directory || name.length < 4 || !Prog_EqualFolded(StrFrom(name, name.length - 4), S(".pdf"))) continue;
        state->inspector.warmPdf = false;
        P_Job *job = Prog_JobCreate(state, &Prog_WarmPdfJob, Prog_JobOwner_Window);
        String *path = job->input = ArenaPushStruct(&job->arena, String);
        *path = Prog_JoinPath(&job->arena, state->tab.directory.path, name);
        P_JobSubmit(job);
    }
}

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
    if (state->preview.resetScroll) {
        view->scrollOffset = view->scrollShown = (UI_Vec2){0};
        state->preview.resetScroll = false;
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
        for (u32 i = 0; i < state->preview.pdf.pageCount; ++i) {
            f32 height = floorf(width * state->preview.pdf.sizes[2 * i + 1] / MaxF32(1, state->preview.pdf.sizes[2 * i]) + 0.5f);
            if (at + height < from || at > to) {
                skipped += height + gap;
                at += height + gap;
                continue;
            }
            if (skipped > 0) Prog_Spacer(UI_Pixels(width), UI_Pixels(skipped));
            skipped = 0;
            Prog_PdfPage *drawn = NULL;
            for (u32 d = 0; d < Prog_PdfDrawn && !drawn; ++d) if (state->preview.pdf.drawn[d].texture.u64[0] && state->preview.pdf.drawn[d].page == i) drawn = &state->preview.pdf.drawn[d];
            if (drawn) drawn->used = UI->frameIndex;
            // Drawn again once the view is a tenth wider or narrower than the page was drawn for.
            // Not while the inspector slides, whose widths on the way would each be drawn for nothing.
            if ((!drawn || fabsf((f32)drawn->width - width) > width * 0.1f) && wanted == UINT32_MAX && !state->browser.inspectorSliding) wanted = i;
            R_TextureHandle texture = drawn ? drawn->texture : i == 0 && state->preview.picture ? state->preview.texture : (R_TextureHandle){0};
            UI_SetNextPrefWidth(UI_Pixels(width));
            UI_SetNextPrefHeight(UI_Pixels(height));
            if (texture.u64[0]) {
                UI_SetNextImage(texture, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ width, height }, (R_Color){ 1, 1, 1, 1 });
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                UI_SetNextColors((UI_Colors){ .background = (R_Color){ 1, 1, 1, 1 } });
                UI_AddBlock(UI_Flag_DrawBackground);
            }
            Prog_Spacer(UI_Pixels(width), UI_Pixels(gap));
            at += height + gap;
        }
        if (skipped > 0) Prog_Spacer(UI_Pixels(width), UI_Pixels(skipped));
    }
    if (wanted != UINT32_MAX && !state->preview.pdf.job && view->rect.y1 > view->rect.y0) Prog__RequestPdfPage(state, wanted, (i32)width);
    (void)theme;
    Prog_ScrollBar(view, floorf(m->row * 3), S("InspectorPdf"), 1, m);
}

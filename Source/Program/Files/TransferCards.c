// The cards of copies and moves under way.

// The name of the file a transfer is copying, read again while the job rewrites it; empty before the first.
function String Prog_TransferName(Arena *arena, P_Progress *progress)
{
    char *name = ArenaPushArrayNoZero(arena, CArrayCount(progress->name), char);
    for (u32 tries = 0; tries < 100; ++tries) {
        u32 version = atomic_load(&progress->nameVersion);
        if (version & 1) continue;
        u64 length = 0;
        while (length + 1 < CArrayCount(progress->name) && (name[length] = atomic_load_explicit(&progress->name[length], memory_order_relaxed))) ++length;
        atomic_thread_fence(memory_order_acquire);
        if (atomic_load_explicit(&progress->nameVersion, memory_order_relaxed) == version) return StrMake(name, length);
    }
    return (String){0};
}

// `milliseconds` as "1:23" or "1:02:03".
function String Prog_Clock(Arena *arena, u64 milliseconds)
{
    u64 seconds = milliseconds / 1000, hours = seconds / 3600;
    return hours ? StrFormat(arena, "%u:%02u:%02u", (u32)hours, (u32)(seconds / 60 % 60), (u32)(seconds % 60)) : StrFormat(arena, "%u:%02u", (u32)(seconds / 60), (u32)(seconds % 60));
}

// The panel in whose bottom right corner the card of a transfer into the folder of `targetHash` goes: the active one or another showing that
// folder, or else the one in the window's corner; while a panel is zoomed over the others, that one. UINT32_MAX for the window's corner.
function u32 Prog__CardPanel(const Prog_State *state, u64 targetHash, R_Rect view)
{
    if (state->browser.zoomShownPanel) return Prog_PanelIndex(state, state->browser.zoomShownPanel);
    u32 result = UINT32_MAX;
    for (u32 n = 0; n < state->panelCount; ++n) {
        u32 i = (state->currentPanel + n) % state->panelCount;
        const Prog_Panel *panel = &state->panels[i];
        String path = i == state->currentPanel ? state->tab.directory.path : panel->tab.directory.path;
        R_Rect rect = i == state->currentPanel ? state->panel.rect : panel->panel.rect;
        if (panel->inspectorOf || rect.x1 <= rect.x0) continue;
        if (targetHash && MapHashBytes(path.value, path.length) == targetHash) return i;
        if (rect.x1 >= view.x1 - 1 && rect.y1 >= view.y1 - 1) result = i;
    }
    return result;
}

// A card narrower than this puts on lines of their own what a wide one has side by side.
function b32 Prog__NarrowCard(f32 width, const Prog_Metrics *m) { return width < m->line * 22; }

// A transfer card's buttons that pause it and stop it.
function void Prog__TransferButtons(Prog_State *state, u32 slot, b32 paused, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Lucide draws these larger than its cross, which the smaller icons bring to its size.
    UI_Interaction pause = Prog_TextButton(StrFormat(&state->frameArena, "TransferPause/%u", slot), paused ? Icon_Play : Icon_Pause, m->iconsSmall, UI_Pixels(m->row), m->row, 0,
                                           theme->icon, theme->text, theme->iconDisabled, true, m);
    if (pause.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferPause, slot, 0, pause.clickOrder);
    UI_Interaction cancel = Prog_TextButton(StrFormat(&state->frameArena, "TransferCancel/%u", slot), Icon_X, m->icons, UI_Pixels(m->row), m->row, 0,
                                            theme->icon, theme->text, theme->iconDisabled, true, m);
    if (cancel.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferCancel, slot, 0, cancel.clickOrder);
}

// A transfer's card as it is laid out and what it says.
typedef struct Prog__TransferCard {
    u32 slot;
    Prog_Transfer *transfer;
    f32 width, pad;
    b32 narrow;              // too narrow for a line of everything, which then takes two
    b32 asking, paused;      // it waits for the answer to a question, or for its button
    u64 items, doneItems;
    u64 bytes, doneBytes;    // zero where only the items count, as in a move within one file system; milliseconds of a video
    f32 done;                // from 0 to 1
    String target;
    String name, details;    // what it is at, and an encoding's or a download's speed and time left, which stay whole after it
    String percent;
} Prog__TransferCard;

// A card `width` by `height` at the bottom of the stack `at`, which goes up by as much, over a shadow and outlined as the popups are, which sets it
// apart from the see-through window under it.
function UI_Block *Prog__CardBox(Prog_CardStack *at, UI_Key key, f32 width, f32 height, f32 pad, R_Color border, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    at->bottom -= height + m->gap;
    Prog_CardShadow(at->corner, view, at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom), width, height, 1, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom) });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
    UI_SetNextCornerRadius(m->panel);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog_FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = border });
    return UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
}

// How wide the cards of the stack `at` are.
function f32 Prog__CardWidth(const Prog_CardStack *at, const Prog_Metrics *m)
{
    return floorf(MinF32(m->line * 26, at->corner.x1 - at->corner.x0 - 2 * at->margin));
}

// What a transfer of `items` into `target` does.
function String Prog__TransferTitle(Prog_State *state, const Prog_Transfer *transfer, u64 items, String target)
{
    b32 downloading = transfer->op == Prog_TransferOp_Download || transfer->op == Prog_TransferOp_Torrent || transfer->op == Prog_TransferOp_TorrentFetch;
    return downloading ? StrFormat(&state->frameArena, TrF("Downloading into %S"), target)
         : transfer->op == Prog_TransferOp_CompressVideo ? StrFormat(&state->frameArena, TrN(items, "Compressing %u video", "Compressing %u videos"), (u32)items)
         : transfer->op == Prog_TransferOp_ConvertAudio ? StrFormat(&state->frameArena, TrF("Converting into %S"), target)
         : transfer->op == Prog_TransferOp_AudioTags ? Tr("Saving the tags")
         : transfer->op == Prog_TransferOp_ExtractCover ? Tr("Saving the album cover")
         : transfer->opening && transfer->server ? StrFormat(&state->frameArena, TrF("Downloading %S to open it"), target)
         : transfer->opening ? StrFormat(&state->frameArena, TrF("Extracting %S to open it"), target)
         : transfer->op == Prog_TransferOp_Pack ? StrFormat(&state->frameArena, TrN(items, "Compressing %u item into %S", "Compressing %u items into %S"), (u32)items, target)
         : transfer->op == Prog_TransferOp_ExtractHere || transfer->op == Prog_TransferOp_ExtractToFolder ? StrFormat(&state->frameArena, TrF("Extracting into %S"), target)
         : transfer->move ? StrFormat(&state->frameArena, TrN(items, "Moving %u item to %S", "Moving %u items to %S"), (u32)items, target)
                          : StrFormat(&state->frameArena, TrN(items, "Copying %u item to %S", "Copying %u items to %S"), (u32)items, target);
}

// The question about a name already taken, with the buttons that answer it.
function void Prog__TransferQuestion(Prog_State *state, const Prog__TransferCard *card, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    String name = StrFromCStr(card->transfer->progress.conflictName);
    Prog_Label(StrFormat(&state->frameArena, TrF("\"%S\" is already in %S"), name, card->target), UI_Flex(), m->row, 0, theme->textHeading, 0);
    f32 tall = floorf(28.0f * m->scale + 0.5f);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *buttons = Prog_Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(buttons) {
        struct { String label; P_Conflict answer; b32 shown; } choices[] = {
            { Tr("Replace"), P_Conflict_Replace, !card->transfer->progress.conflictFolder },
            { Tr("Keep Both"), P_Conflict_KeepBoth, true },
            { Tr("Skip"), P_Conflict_Skip, true },
        };
        for (u32 c = 0; c < CArrayCount(choices); ++c) {
            if (!choices[c].shown) continue;
            UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "TransferAnswer/%u/%u", card->slot, c));
            UI_Interaction choice = Prog_WordButton(key, choices[c].label, (String){0}, c == 0 ? Prog_ButtonKind_Danger : Prog_ButtonKind_Outline, tall, true, m);
            if (choice.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswer, card->slot, 0, choice.clickOrder)->target = (u64)choices[c].answer;
            Prog_Spacer(UI_Pixels(floorf(6.0f * m->scale + 0.5f)), UI_Pixels(m->bar));
        }
        Prog_Spacer(UI_Flex(), UI_Pixels(m->bar));
        // Only where more names may be taken.
        if (card->items > 1) {
            UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "TransferAll/%u", card->slot));
            UI_SetNextPrefWidth(UI_Fill());
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *every = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable);
            UI_Interaction all = UI_InteractionFromBlock(every);
            UI_Parent(every) {
                Prog_CheckBox(UI_KeyFromStr(key, S("Box")), card->transfer->answerAll, false, UI->hotKey == key, 0, m);
                Prog_Label(Tr("For all"), UI_TextContent(), tall, floorf(7.0f * m->scale + 0.5f), theme->text, 0);
            }
            if (all.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswerAll, card->slot, 0, all.clickOrder);
        }
    }
}

// What the transfer is at and how far; a narrow card has its buttons here and the details under it.
function void Prog__TransferName(Prog_State *state, const Prog__TransferCard *card, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Block *now = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(now) {
        f32 room = card->width - 2 * card->pad - (card->narrow ? 2 * m->row : 2 * m->gap + R_TextWidth(m->font, card->details) + R_TextWidth(m->font, card->percent));
        Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, card->name, MaxF32(0, room)), UI_TextContent(), m->row, 0, theme->textDim, 0);
        if (card->details.length && !card->narrow) Prog_Label(card->details, UI_TextContent(), m->row, 0, theme->textDim, 0);
        Prog_Spacer(UI_Flex(), UI_Pixels(m->row));
        if (card->narrow) Prog__TransferButtons(state, card->slot, card->paused, m);
        else Prog_Label(card->percent, UI_TextContent(), m->row, m->gap, theme->text, 1);
    }
    if (card->details.length && card->narrow) {
        String rest = StrFrom(card->details, S(" \u00B7 ").length);
        Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, rest, MaxF32(0, card->width - 2 * card->pad)), UI_Flex(), m->row, 0, theme->textDim, 0);
    }
}

// The bar of how far it is, with the amount beside it, or under it with the percent in a narrow card, whose bar is as wide as it is.
function void Prog__TransferBar(Prog_State *state, const Prog__TransferCard *card, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // What is done, and of how much: a video's time, or a size, keeping its tenths so that it holds its width, or a count of items.
    b32 clock = card->transfer->op == Prog_TransferOp_CompressVideo && card->bytes;
    String doneText = clock ? Prog_Clock(&state->frameArena, Min(card->doneBytes, card->bytes))
                    : card->bytes ? Prog_FormatSizeTenths(&state->frameArena, Min(card->doneBytes, card->bytes), true)
                                  : StrFormat(&state->frameArena, "%u", (u32)Min(card->doneItems, card->items));
    String whole = clock ? Prog_Clock(&state->frameArena, card->bytes) : Prog_FormatSizeTenths(&state->frameArena, card->bytes, true);
    String amount = card->bytes ? StrFormat(&state->frameArena, TrF("%S of %S"), doneText, whole)
                                : StrFormat(&state->frameArena, TrF("%u of %u"), (u32)Min(card->doneItems, card->items), (u32)card->items);
    f32 lineHeight = card->narrow ? m->gap : m->row;
    UI_Block *line = Prog_Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
    UI_Parent(line) {
        f32 barWidth = card->narrow ? card->width - 2 * card->pad : floorf(card->width * 0.62f), barHeight = MaxF32(3, floorf(4 * m->scale));
        UI_SetNextPrefWidth(UI_Pixels(barWidth));
        UI_SetNextPrefHeight(UI_Pixels(lineHeight));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *slot = UI_AddBlock(0);
        UI_Parent(slot) {
            UI_SetNextPrefWidth(UI_Pixels(barWidth));
            UI_SetNextPrefHeight(UI_Pixels(barHeight));
            UI_SetNextCornerRadius(barHeight * 0.5f);
            UI_SetNextColors((UI_Colors){ .background = Prog_Ink(Prog_Ink_Track) });
            UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_Clip);
            UI_Parent(track) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                UI_SetNextPrefWidth(UI_Pixels(floorf(barWidth * UI_Clamp(card->done, 0, 1))));
                UI_SetNextPrefHeight(UI_Pixels(barHeight));
                UI_SetNextCornerRadius(barHeight * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = card->paused ? theme->textDim : theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
        if (!card->narrow) Prog_Label(amount, UI_Flex(), m->row, m->gap, theme->textDim, 1);
    }
    if (card->narrow) {
        UI_Block *under = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
        // The amount gives way to the percent when both do not fit, as a paused one's longer text: the done part alone, then cut.
        f32 room = MaxF32(0, card->width - 2 * card->pad - R_TextWidth(m->font, card->percent) - m->gap);
        if (R_TextWidth(m->font, amount) > room) amount = Prog_Ellipsize(&state->frameArena, m->font, doneText, room);
        UI_Parent(under) {
            Prog_Label(amount, UI_Flex(), m->row, 0, theme->textDim, 0);
            Prog_Label(card->percent, UI_TextContent(), m->row, 0, theme->text, 1);
        }
    }
}

// The card of the transfer in `card->slot`, at the bottom of the stack `at`.
function void Prog__TransferCardShow(Prog_State *state, Prog__TransferCard *card, Prog_CardStack *at, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    const Prog_Transfer *transfer = card->transfer;
    card->pad = m->inset * 0.75f;
    card->width = Prog__CardWidth(at, m);
    card->narrow = Prog__NarrowCard(card->width, m);
    // An encoding's or a download's speed and time left stay whole after its name, which is cut short first; a narrow card has them under it.
    card->name = Prog_TransferName(&state->frameArena, &card->transfer->progress);
    Index dot = transfer->op >= Prog_TransferOp_CompressVideo ? StrIndexStr(card->name, S(" \u00B7 "), SSF_None) : (Index){0};
    if (dot.exists) card->details = StrFrom(card->name, dot.value), card->name = StrFromTo(card->name, 0, (i64)dot.value);
    // Bytes where there are any to copy; a move within one file system only counts its items.
    card->done = card->bytes ? (f32)((f64)card->doneBytes / (f64)card->bytes) : (f32)((f64)card->doneItems / (f64)card->items);
    card->percent = StrFormat(&state->frameArena, card->paused ? TrF("Paused at %u%%") : "%u%%", (u32)(UI_Clamp(card->done, 0, 1) * 100));
    f32 height = 2 * card->pad + m->row * 3 + (card->asking ? m->bar : 0) + (card->narrow ? m->gap + (card->details.length && !card->asking ? m->row : 0) : 0);
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Transfer/%u", card->slot));
    UI_Block *box = Prog__CardBox(at, key, card->width, height, card->pad, card->asking ? theme->accent : Prog_PopupLine(), m);
    // A click shows where it goes, whichever panel has the keyboard.
    UI_Interaction picked = UI_InteractionFromBlock(box);
    if (picked.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferReveal, card->slot, 0, picked.clickOrder)->panel = 0;
    UI_Parent(box) {
        UI_Block *head = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(head) {
            String title = Prog__TransferTitle(state, transfer, card->items, card->target);
            // A narrow card's title has the line to itself, its buttons going beside the name, and its percent beside the amount.
            b32 buttons = !card->narrow || card->asking;
            f32 room = MaxF32(0, card->width - 2 * card->pad - (buttons ? 2 * m->row : 0));
            Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, title, room), UI_Flex(), m->row, 0, theme->text, 0);
            if (buttons) Prog__TransferButtons(state, card->slot, card->paused, m);
        }
        if (card->asking) Prog__TransferQuestion(state, card, m);
        else Prog__TransferName(state, card, m);
        Prog__TransferBar(state, card, m);
    }
}

// The card of the torrents waiting for a slot, the first few by name, each with a button that drops it: the `waiting` ones, of which `rows` has the
// first `listed` by their places in the list.
function void Prog__TorrentsWaiting(Prog_State *state, Prog_CardStack *at, const u64 *rows, u32 listed, u32 waiting, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 pad = m->inset * 0.75f, height = 2 * pad + m->row * (f32)(1 + listed + (waiting > listed));
    UI_Block *card = Prog__CardBox(at, UI_KeyFromStr(0, S("TorrentsWaiting")), Prog__CardWidth(at, m), height, pad, Prog_PopupLine(), m);
    UI_Parent(card) {
        Prog_Label(StrFormat(&state->frameArena, TrN(waiting, "%u torrent waiting to start", "%u torrents waiting to start"), waiting), UI_Flex(), m->row, 0, theme->text, 0);
        for (u32 k = 0; k < listed; ++k) {
            String line = state->torrents.v.v[rows[k]];
            Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *entry = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "TorrentWaiting/%u", (u32)rows[k])), UI_Flag_LeftMouseClickable);
            UI_Interaction picked = UI_InteractionFromBlock(entry);
            if (picked.clicked) Prog_QueueCommand(state, Prog_CommandKind_TorrentReveal, rows[k], 0, picked.clickOrder)->panel = 0;
            UI_Parent(entry) {
                Prog_Label(Prog_NameStem(Prog_EntryLeaf(StrFromTo(line, 0, (i64)tab.value))), UI_Flex(), m->row, 0, theme->textDim, 0);
                UI_Interaction drop = Prog_TextButton(StrFormat(&state->frameArena, "TorrentDrop/%u", (u32)rows[k]), Icon_X, m->icons, UI_Pixels(m->row), m->row, 0,
                                                      theme->icon, theme->text, theme->iconDisabled, true, m);
                if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_TorrentDrop, rows[k], 0, drop.clickOrder);
                Prog_PopupTooltip(state, Tr("Don't download it after all."));
            }
        }
        if (waiting > listed) Prog_Label(StrFormat(&state->frameArena, TrF("and %u more"), waiting - listed), UI_Flex(), m->row, 0, theme->textDim, 0);
    }
}

// The copy and move cards in the corners of the panels they go into, or at the bottom of the sidebar `sidebar` wide as it slides, the newest
// lowest. It gives the top of those that reach between `x0` and `x1`, for the notices there to stand over, or the window's height where none does.
function f32 Prog_Transfers(Prog_State *state, f32 sidebar, f32 x0, f32 x1, const Prog_Metrics *m)
{
    R_Rect view = UI->root->rect;
    u64 now = PlatformNowMicroseconds();
    // Each panel's stack, then the window's and the sidebar's.
    u32 windowStack = Prog_MaxPanels, sidebarStack = Prog_MaxPanels + 1;
    Prog_CardStack stacks[Prog_MaxPanels + 2];
    f32 feet[Prog_MaxPanels + 1];
    for (u32 k = 0; k <= windowStack; ++k) {
        R_Rect corner = k == state->currentPanel ? state->panel.rect : k < state->panelCount ? state->panels[k].panel.rect : view;
        stacks[k] = (Prog_CardStack){ corner, m->inset, corner.y1 - view.y0 - m->pill - m->inset };
        feet[k] = stacks[k].bottom;
    }
    f32 edge = view.x0 + sidebar - m->separator;
    f32 snug = floorf(m->gap * 0.75f + 0.5f);
    // Over the sidebar's foot.
    stacks[sidebarStack] = (Prog_CardStack){ { edge - m->sidebar, view.y0, edge, view.y1 }, snug, view.y1 - view.y0 - snug - Prog_SidebarFooterHeight(m) };
    b32 inSidebar = state->options.noticesInSidebar && sidebar > m->separator;
    u64 torrentTarget = 0;
    for (u32 i = 0; i < Prog_TransferSlots; ++i) {
        Prog_Transfer *transfer = &state->files.transfers[i];
        P_Progress *progress = &transfer->progress;
        b32 asking = transfer->job && atomic_load(&progress->asking), paused = atomic_load(&progress->paused);
        u64 items = atomic_load(&progress->totalItems), doneItems = atomic_load(&progress->doneItems);
        u64 bytes = atomic_load(&progress->totalBytes), doneBytes = atomic_load(&progress->doneBytes);
        // Windows shows its own progress for copies outside archives, which leave the counts at zero and never show here.
        if (!transfer->job || !items || (!asking && now - transfer->started < Prog_Microseconds(Prog_Wait_Progress))) continue;
        if (transfer->op == Prog_TransferOp_Torrent) torrentTarget = transfer->targetHash;
        // A question about a taken name needs a panel's room for its buttons.
        Prog_CardStack *at = &stacks[inSidebar && !asking ? sidebarStack : Min(Prog__CardPanel(state, transfer->targetHash, view), windowStack)];
        Prog__TransferCard card = {
            .slot = i, .transfer = transfer, .asking = asking, .paused = paused, .items = items, .doneItems = doneItems, .bytes = bytes, .doneBytes = doneBytes,
            .target = StrMake((const char *)transfer->target, transfer->targetLength),
        };
        Prog__TransferCardShow(state, &card, at, m);
    }
    // The torrents waiting for a slot, over the running ones' cards.
    u32 waiting = 0, listed = 0;
    u64 rows[4];
    for (u64 i = 0; i < state->torrents.v.header.count; ++i) {
        String line = state->torrents.v.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (Prog_TorrentSlot(state, StrFromTo(line, 0, (i64)tab.value)) != UINT32_MAX) continue;
        if (listed < CArrayCount(rows)) rows[listed++] = i;
        ++waiting;
    }
    if (waiting) Prog__TorrentsWaiting(state, &stacks[inSidebar ? sidebarStack : Min(Prog__CardPanel(state, torrentTarget, view), windowStack)], rows, listed, waiting, m);
    // The sidebar's list stops over its cards.
    f32 foot = Prog_SidebarFooterHeight(m);
    f32 cards = inSidebar && stacks[sidebarStack].bottom < view.y1 - view.y0 - snug - foot ? view.y1 - view.y0 - foot - stacks[sidebarStack].bottom + snug : 0;
    Prog_StopSidebarOver(state, cards);
    f32 top = view.y1 - view.y0;
    for (u32 k = 0; k <= windowStack; ++k) {
        f32 right = stacks[k].corner.x1 - view.x0 - stacks[k].margin;
        if (stacks[k].bottom < feet[k] && right > x0 && right - Prog__CardWidth(&stacks[k], m) < x1) top = MinF32(top, stacks[k].bottom);
    }
    return top;
}

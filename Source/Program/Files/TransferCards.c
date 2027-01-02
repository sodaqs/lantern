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

// The copy and move cards in the corners of the panels they go into, or at the bottom of the sidebar `sidebar` wide as it slides, the newest
// lowest; it gives the stack the notices go over.
function Prog_CardStack Prog_Transfers(Prog_State *state, f32 sidebar, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    u64 now = PlatformNowMicroseconds();
    f32 pad = m->inset * 0.75f;
    // Each panel's stack, then the window's and the sidebar's.
    u32 windowStack = Prog_MaxPanels, sidebarStack = Prog_MaxPanels + 1;
    Prog_CardStack stacks[Prog_MaxPanels + 2];
    for (u32 k = 0; k <= windowStack; ++k) {
        R_Rect corner = k == state->currentPanel ? state->panel.rect : k < state->panelCount ? state->panels[k].panel.rect : view;
        stacks[k] = (Prog_CardStack){ corner, m->inset, corner.y1 - view.y0 - m->pill - m->inset };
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
        if (!transfer->job || !items || (!asking && now - transfer->started < UINT64_C(400000))) continue;
        String target = StrMake((const char *)transfer->target, transfer->targetLength);
        if (transfer->op == Prog_TransferOp_Torrent) torrentTarget = transfer->targetHash;
        // A question about a taken name needs a panel's room for its buttons.
        Prog_CardStack *at = &stacks[inSidebar && !asking ? sidebarStack : Min(Prog__CardPanel(state, transfer->targetHash, view), windowStack)];
        f32 width = floorf(MinF32(m->line * 26, at->corner.x1 - at->corner.x0 - 2 * at->margin));
        b32 narrow = Prog_NarrowCard(width, m);
        // An encoding's or a download's speed and time left stay whole after its name, which is cut short first; a narrow card has them under it.
        String name = Prog_TransferName(&state->frameArena, progress);
        Index dot = transfer->op >= Prog_TransferOp_CompressVideo ? StrIndexStr(name, S(" \u00B7 "), SSF_None) : (Index){0};
        String details = dot.exists ? StrFrom(name, dot.value) : (String){0};
        if (dot.exists) name = StrFromTo(name, 0, (i64)dot.value);
        f32 height = 2 * pad + m->row * 3 + (asking ? m->bar : 0) + (narrow ? m->gap + (details.length && !asking ? m->row : 0) : 0);
        at->bottom -= height + m->gap;
        // A card over a shadow and outlined as the dialogs are, which sets it apart from the see-through window under it.
        Prog_CardShadow(at->corner, view, at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom), width, height, 1, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog_FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = asking ? theme->accent : theme->hover });
        UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "Transfer/%u", i)),
                                            UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
        // A click shows where it goes, whichever panel has the keyboard.
        UI_Interaction picked = UI_InteractionFromBlock(card);
        if (picked.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferReveal, i, 0, picked.clickOrder)->panel = 0;
        UI_Parent(card) {
            UI_Block *head = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(head) {
                b32 downloading = transfer->op == Prog_TransferOp_Download || transfer->op == Prog_TransferOp_Torrent || transfer->op == Prog_TransferOp_TorrentFetch;
                String title = downloading ? StrFormat(&state->frameArena, TrF("Downloading into %S"), target)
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
                // A narrow card's title has the line to itself, its buttons going beside the name, and its percent beside the amount.
                b32 buttons = !narrow || asking;
                Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, title, MaxF32(0, width - 2 * pad - (buttons ? 2 * m->row : 0))), UI_Flex(), m->row, 0, theme->text, 0);
                if (buttons) Prog__TransferButtons(state, i, paused, m);
            }
            if (asking) {
                String name = StrFromCStr(progress->conflictName);
                Prog_Label(StrFormat(&state->frameArena, TrF("\"%S\" is already in %S"), name, target), UI_Flex(), m->row, 0, theme->textHeading, 0);
                UI_Block *buttons = Prog_Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(buttons) {
                    struct { String label; P_Conflict answer; b32 shown; } choices[] = {
                        { Tr("Replace"), P_Conflict_Replace, !progress->conflictFolder },
                        { Tr("Keep Both"), P_Conflict_KeepBoth, true },
                        { Tr("Skip"), P_Conflict_Skip, true },
                    };
                    for (u32 c = 0; c < CArrayCount(choices); ++c) {
                        if (!choices[c].shown) continue;
                        UI_Interaction choice = Prog_TextButton(StrFormat(&state->frameArena, "TransferAnswer/%u/%u", i, c), choices[c].label, NULL, UI_TextContent(), m->bar * 0.8f, m->inset * 0.75f,
                                                                c == 0 ? theme->danger : theme->text, theme->textHeading, theme->textDim, true, m);
                        if (choice.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswer, i, 0, choice.clickOrder)->target = (u64)choices[c].answer;
                        Prog_Spacer(UI_Pixels(m->gap * 0.5f), UI_Pixels(m->bar));
                    }
                    Prog_Spacer(UI_Flex(), UI_Pixels(m->bar));
                    // Only where more names may be taken.
                    if (items > 1) {
                        UI_Interaction all = Prog_TextButton(StrFormat(&state->frameArena, "TransferAll/%u", i), transfer->answerAll ? Tr("For all: on") : Tr("For all: off"), NULL, UI_TextContent(),
                                                             m->bar * 0.8f, m->inset * 0.75f, transfer->answerAll ? theme->textMatch : theme->textDim, theme->text, theme->textDim, true, m);
                        if (all.clicked) Prog_QueueCommand(state, Prog_CommandKind_TransferAnswerAll, i, 0, all.clickOrder);
                    }
                }
            }
            // Bytes where there are any to copy; a move within one file system only counts its items.
            f32 done = bytes ? (f32)((f64)doneBytes / (f64)bytes) : (f32)((f64)doneItems / (f64)items);
            String percent = StrFormat(&state->frameArena, paused ? TrF("Paused at %u%%") : "%u%%", (u32)(UI_Clamp(done, 0, 1) * 100));
            if (!asking) {
                UI_Block *now = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                UI_Parent(now) {
                    f32 room = width - 2 * pad - (narrow ? 2 * m->row : 2 * m->gap + R_TextWidth(m->font, details) + R_TextWidth(m->font, percent));
                    Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, name, MaxF32(0, room)), UI_TextContent(), m->row, 0, theme->textDim, 0);
                    if (dot.exists && !narrow) Prog_Label(details, UI_TextContent(), m->row, 0, theme->textDim, 0);
                    Prog_Spacer(UI_Flex(), UI_Pixels(m->row));
                    if (narrow) Prog__TransferButtons(state, i, paused, m);
                    else Prog_Label(percent, UI_TextContent(), m->row, m->gap, theme->text, 1);
                }
                if (dot.exists && narrow) {
                    String rest = StrFrom(details, S(" \u00B7 ").length);
                    Prog_Label(Prog_Ellipsize(&state->frameArena, m->font, rest, MaxF32(0, width - 2 * pad)), UI_Flex(), m->row, 0, theme->textDim, 0);
                }
            }
            // A video's progress is in milliseconds of it, shown as times.
            // What is done, and of how much: a video's time, or a size, keeping its tenths so that it holds its width, or a count of items.
            b32 clock = transfer->op == Prog_TransferOp_CompressVideo && bytes;
            String doneText = clock ? Prog_Clock(&state->frameArena, Min(doneBytes, bytes)) : bytes ? Prog_FormatSizeTenths(&state->frameArena, Min(doneBytes, bytes), true)
                                                                                         : StrFormat(&state->frameArena, "%u", (u32)Min(doneItems, items));
            String amount = bytes ? StrFormat(&state->frameArena, TrF("%S of %S"), doneText, clock ? Prog_Clock(&state->frameArena, bytes) : Prog_FormatSizeTenths(&state->frameArena, bytes, true))
                                  : StrFormat(&state->frameArena, TrF("%u of %u"), (u32)Min(doneItems, items), (u32)items);
            // A narrow card's bar is as wide as it is, over the amount.
            f32 lineHeight = narrow ? m->gap : m->row;
            UI_Block *line = Prog_Box(UI_Flex(), UI_Pixels(lineHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(line) {
                f32 barWidth = narrow ? width - 2 * pad : floorf(width * 0.62f), barHeight = MaxF32(3, floorf(4 * m->scale));
                UI_SetNextPrefWidth(UI_Pixels(barWidth));
                UI_SetNextPrefHeight(UI_Pixels(lineHeight));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *slot = UI_AddBlock(0);
                UI_Parent(slot) {
                    UI_SetNextPrefWidth(UI_Pixels(barWidth));
                    UI_SetNextPrefHeight(UI_Pixels(barHeight));
                    UI_SetNextCornerRadius(barHeight * 0.5f);
        UI_SetNextColors((UI_Colors){ .background = theme->track });
                    UI_Block *track = UI_AddBlock(UI_Flag_DrawBackground | UI_Flag_Clip);
                    UI_Parent(track) {
                        UI_SetNextFloatingOffset((UI_Vec2){ 0, 0 });
                        UI_SetNextPrefWidth(UI_Pixels(floorf(barWidth * UI_Clamp(done, 0, 1))));
                        UI_SetNextPrefHeight(UI_Pixels(barHeight));
                        UI_SetNextCornerRadius(barHeight * 0.5f);
                        UI_SetNextColors((UI_Colors){ .background = paused ? theme->textDim : theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                }
                if (!narrow) Prog_Label(amount, UI_Flex(), m->row, m->gap, theme->textDim, 1);
            }
            if (narrow) {
                UI_Block *under = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                // The amount gives way to the percent when both do not fit, as a paused one's longer text: the done part alone, then cut.
                f32 room = MaxF32(0, width - 2 * pad - R_TextWidth(m->font, percent) - m->gap);
                if (R_TextWidth(m->font, amount) > room) amount = Prog_Ellipsize(&state->frameArena, m->font, doneText, room);
                UI_Parent(under) {
                    Prog_Label(amount, UI_Flex(), m->row, 0, theme->textDim, 0);
                    Prog_Label(percent, UI_TextContent(), m->row, 0, theme->text, 1);
                }
            }
        }
    }
    // The torrents waiting for a slot, over the running ones' cards: the first few by name, each with a button that drops it.
    u32 waiting = 0, listed = 0;
    u64 rows[4];
    for (u64 i = 0; i < state->torrents.v.header.count; ++i) {
        String line = state->torrents.v.v[i];
        Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
        if (Prog_TorrentSlot(state, StrFromTo(line, 0, (i64)tab.value)) != UINT32_MAX) continue;
        if (listed < CArrayCount(rows)) rows[listed++] = i;
        ++waiting;
    }
    if (waiting) {
        Prog_CardStack *at = &stacks[inSidebar ? sidebarStack : Min(Prog__CardPanel(state, torrentTarget, view), windowStack)];
        f32 width = floorf(MinF32(m->line * 26, at->corner.x1 - at->corner.x0 - 2 * at->margin));
        f32 height = 2 * pad + m->row * (f32)(1 + listed + (waiting > listed));
        at->bottom -= height + m->gap;
        Prog_CardShadow(at->corner, view, at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom), width, height, 1, m);
        UI_SetNextPrefWidth(UI_Pixels(width));
        UI_SetNextPrefHeight(UI_Pixels(height));
        UI_SetNextFloatingOffset((UI_Vec2){ at->corner.x1 - view.x0 - width - at->margin, floorf(at->bottom) });
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        UI_SetNextChildrenPadding((UI_Padding){ pad, pad, pad, pad });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextBlur(Prog_FloatingBlur(m));
        UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
        UI_Block *card = UI_AddBlockFromKey(UI_KeyFromStr(0, S("TorrentsWaiting")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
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
    // The sidebar's list stops over its cards, which last, while the notices float over it.
    f32 foot = Prog_SidebarFooterHeight(m);
    f32 cards = inSidebar && stacks[sidebarStack].bottom < view.y1 - view.y0 - snug - foot ? view.y1 - view.y0 - foot - stacks[sidebarStack].bottom + snug : 0;
    if (cards != state->sidebar.cards) {
        state->sidebar.cards = cards;
        UI_KeepAnimating();
    }
    return stacks[inSidebar ? sidebarStack : Min(Prog__CardPanel(state, 0, view), windowStack)];
}

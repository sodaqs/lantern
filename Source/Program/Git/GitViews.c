// The dropdown of a repository's branches.

// The listed branches holding what is typed, as indices into them, in git's order.
function u32 Prog_BranchMatches(const Prog_State *state, u32 *found)
{
    String typed = Prog_EditText(&state->git.branchesSearch);
    u32 count = 0;
    for (u64 i = 0; i < state->git.branches.header.count; ++i) {
        if (!typed.length || Prog_FilterMatch(state->git.branches.v[i], typed, NULL)) found[count++] = (u32)i;
    }
    return count;
}

// The dropdown of git branches under the branch in a panel's path bar: a search row over the repository's local branches, with the one
// checked out checked.
function void Prog_BranchesDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->git.branchesOpen) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    UI_Block *anchorBlock = UI_Find(state->git.branchesAnchor);
    if (!anchorBlock || anchorBlock->rect.x1 <= anchorBlock->rect.x0) return;
    R_Rect anchor = anchorBlock->rect;
    // A press anywhere else closes it.
    Prog_Command *close = Prog_CloseOutside(state, S("BranchesCatcher"), Prog_CommandKind_GitBranchesOpen, 0);
    if (close) close->panel = state->git.branchesPanel;
    u32 *matches = ArenaPushArray(frame, state->git.branches.header.count + 1, u32);
    u32 count = Prog_BranchMatches(state, matches);
    state->git.branchesHighlight = count ? Min(state->git.branchesHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f);
    f32 field = floorf(28.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line, radius = floorf(6.4f * s + 0.5f), gap = floorf(0.8f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("BranchesReveal")));
    row = floorf(row * look.scale + 0.5f);
    f32 width = MaxF32(anchor.x1 - anchor.x0, floorf(240.0f * s + 0.5f));
    f32 x = UI_Clamp(anchor.x1 - view.x0 - width, 0, MaxF32(0, view.x1 - view.x0 - width));
    u32 visible = (u32)UI_Clamp(floorf((view.y1 - anchor.y1 - gap - field - line - 2 * pad + line) / row), 1, 12);
    if (state->git.branchesHighlight < state->git.branchesScroll) state->git.branchesScroll = state->git.branchesHighlight;
    if (state->git.branchesHighlight >= state->git.branchesScroll + visible) state->git.branchesScroll = state->git.branchesHighlight - visible + 1;
    state->git.branchesScroll = count > visible ? Min(state->git.branchesScroll, count - visible) : 0;
    u32 first = state->git.branchesScroll, shown = Min(count - Min(first, count), visible);
    f32 listHeight = (f32)Max(shown, 1u) * row - line + 2 * pad, height = field + line + listHeight, y = anchor.y1 - view.y0 + gap;
    Prog_Popup popup = { .x = x, .y = y, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .edge = line, .fill = theme->menu };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Branches")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(10.4f * s + 0.5f), 0, inset, 0 });
        UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog_SearchIcon(floorf(20.8f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
                if (!state->git.branchesSearch.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Switch branch..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog_EditContents(&state->git.branchesSearch, 0, textTop, true, m);
            }
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
        UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) Prog_Label(state->git.branchesJob ? Tr("Listing the branches...") : Tr("No branch has that name"), UI_Flex(), row - line, floorf(8.0f * s + 0.5f), theme->textDim, 0);
            for (u32 i = first; i < first + shown; ++i) {
                String name = state->git.branches.v[matches[i]];
                b32 current = StrIsEqual(name, state->gitPanel.status.branch);
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Branch/%S", name));
                b32 highlighted = i == state->git.branchesHighlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line;
                R_Color washed = theme->selection;
                washed.a *= theme->hoverAmount.r;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(4.0f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->selection : washed });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, matches[i], 0, interaction.clickOrder)->panel = state->git.branchesPanel;
                UI_Parent(entry) {
                    R_Color ink = highlighted ? theme->contentSelection : theme->text;
                    u8 *marks = state->git.branchesSearch.length ? ArenaPushArray(frame, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->git.branchesSearch), marks);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - m->line) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog_MarkedText(name, marks, m->font, m->line, ink);
                    // The branch checked out.
                    if (current) Prog_IconBlock(Icon_Check, floorf(24.0f * s + 0.5f), face, ink, 0.5f, m);
                }
                if (i + 1 < first + shown) Prog_Spacer(UI_Flex(), UI_Pixels(line));
            }
        }
    }
}

// The branches' dropdown takes the keyboard: typing finds a branch, Up and Down move the highlight, Enter switches to it, and Escape
// clears what was typed, then closes it.
function b32 Prog_BranchesInput(Prog_State *state, const PlatformEvent *event, u64 order)
{
    if (!state->git.branchesOpen || !Prog_IsKeyboard(event)) return false;
    u32 *found = ArenaPushArray(&state->frameArena, state->git.branches.header.count + 1, u32);
    u32 count = Prog_BranchMatches(state, found);
    if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->git.branchesSearch, event->codepoint);
        state->git.branchesHighlight = 0;
    } else if (event->key == Key_Escape) {
        if (state->git.branchesSearch.length) state->git.branchesSearch = (Prog_TextEdit){0};
        else state->git.branchesOpen = false;
    } else if (event->key == Key_Enter && !event->isRepeat) {
        if (state->git.branchesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, found[state->git.branchesHighlight], 0, order);
    } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
        state->git.branchesHighlight = (state->git.branchesHighlight + (event->key == Key_Up ? count - 1 : 1)) % count;
    } else if (Prog_EditKey(state, &state->git.branchesSearch, event)) {
        state->git.branchesHighlight = 0;
    }
    return true;
}

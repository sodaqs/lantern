// The dropdown of a repository's branches.

// The listed branches holding what is typed, as indices into them, in git's order.
function u32 Prog_BranchMatches(const Prog_State *state, u32 *found)
{
    String typed = Prog_EditText(&state->branchesSearch);
    u32 count = 0;
    for (u64 i = 0; i < state->branches.header.count; ++i) {
        if (!typed.length || Prog_FilterMatch(state->branches.v[i], typed, NULL)) found[count++] = (u32)i;
    }
    return count;
}

// The dropdown of git branches under the branch in a panel's path bar: a search row over the repository's local branches, with the one
// checked out checked.
function void Prog__BranchesDropdown(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->branchesOpen) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Arena *frame = &state->frameArena;
    UI_Block *anchorBlock = UI__Find(state->branchesAnchor);
    if (!anchorBlock || anchorBlock->rect.x1 <= anchorBlock->rect.x0) return;
    R_Rect anchor = anchorBlock->rect;
    // A press anywhere else closes it.
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Interaction outside = UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(0, S("BranchesCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_GitBranchesOpen, 0, 0, outside.pressOrder)->panel = state->branchesPanel;
    u32 *matches = ArenaPushArray(frame, state->branches.header.count + 1, u32);
    u32 count = Prog_BranchMatches(state, matches);
    state->branchesHighlight = count ? Min(state->branchesHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator, pad = floorf(6.0f * s + 0.5f), inset = floorf(6.4f * s + 0.5f);
    f32 field = floorf(28.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line, radius = floorf(6.4f * s + 0.5f), gap = floorf(0.8f * s + 0.5f);
    // It opens as the menus do, fading in while its rows spread into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("BranchesReveal"))), opacity = Prog__FadeIn(UI_KeyFromStr(0, S("BranchesReveal")));
    row = floorf(row * grow + 0.5f);
    f32 width = MaxF32(anchor.x1 - anchor.x0, floorf(240.0f * s + 0.5f));
    f32 x = UI__Clamp(anchor.x1 - view.x0 - width, 0, MaxF32(0, view.x1 - view.x0 - width));
    u32 visible = (u32)UI__Clamp(floorf((view.y1 - anchor.y1 - gap - field - line - 2 * pad + line) / row), 1, 12);
    if (state->branchesHighlight < state->branchesScroll) state->branchesScroll = state->branchesHighlight;
    if (state->branchesHighlight >= state->branchesScroll + visible) state->branchesScroll = state->branchesHighlight - visible + 1;
    state->branchesScroll = count > visible ? Min(state->branchesScroll, count - visible) : 0;
    u32 first = state->branchesScroll, shown = Min(count - Min(first, count), visible);
    f32 listHeight = (f32)Max(shown, 1u) * row - line + 2 * pad, height = field + line + listHeight, y = anchor.y1 - view.y0 + gap;
    Prog__DropShadow(x, y, width, height, radius, opacity, m);
    UI_SetNextOpacity(opacity);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, y });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(line);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->tabBorder });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Branches")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(10.4f * s + 0.5f), 0, inset, 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog__SearchIcon(floorf(20.8f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 textTop = floorf((field - m->line) * 0.5f + 0.5f);
                if (!state->branchesSearch.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, textTop });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Switch branch..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->branchesSearch, 0, textTop, true, m);
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) Prog__Label(state->branchesJob ? Tr("Listing the branches...") : Tr("No branch has that name"), UI_Flex(), row - line, floorf(8.0f * s + 0.5f), theme->textDim, 0);
            for (u32 i = first; i < first + shown; ++i) {
                String name = state->branches.v[matches[i]];
                b32 current = StrIsEqual(name, state->git.branch);
                UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "Branch/%S", name));
                b32 highlighted = i == state->branchesHighlight, hot = UI->hotKey == key && !highlighted;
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
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, matches[i], 0, interaction.clickOrder)->panel = state->branchesPanel;
                UI_Parent(entry) {
                    R_Color ink = highlighted ? theme->contentSelection : theme->text;
                    u8 *marks = state->branchesSearch.length ? ArenaPushArray(frame, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->branchesSearch), marks);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - m->line) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog__MarkedText(name, marks, m->font, m->line, ink);
                    // The branch checked out.
                    if (current) Prog__Icon(Icon_Check, floorf(24.0f * s + 0.5f), face, ink, 0.5f, m);
                }
                if (i + 1 < first + shown) Prog__Spacer(UI_Flex(), UI_Pixels(line));
            }
        }
    }
}

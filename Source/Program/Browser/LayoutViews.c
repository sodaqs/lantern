// The saved layouts' picker, and the box that names a new one.

// Load Layout: the saved layouts by name in the palette's box, which the typed text narrows, with a button on the highlighted one that
// deletes it.
function void Prog_LayoutsPicker(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("PaletteCatcher"), Prog_CommandKind_PaletteClose, 0);
    u32 matches[Prog_MaxLayouts];
    u32 count = Prog_LayoutMatches(state, matches);
    Prog_LightRow(state, state->palette.highlight, count);
    f32 s = m->scale, line = m->separator;
    f32 field = floorf(39.2f * s + 0.5f), footer = floorf(31.2f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), row = floorf(32.0f * s + 0.5f) + line;
    f32 top = 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f);
    f32 width = floorf(Prog_PaletteWidth(view.x1 - view.x0, margin, s));
    f32 listHeight = (f32)Max(count, 1u) * row - line + 2 * pad;
    f32 height = field + line + listHeight + line + footer;
    // It rises into place as the palette does.
    Prog_PopupLook look = Prog_PaletteLook(state->palette.fade, UI_KeyFromStr(0, S("PaletteReveal")));
    f32 radius = m->panel, x = floorf((view.x1 - view.x0 - width) * 0.5f);
    Prog_Popup popup = { .x = x, .y = top, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .scale = look.scale, .stays = true, .fill = Prog_FloatingFill() };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("Palette")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.8f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
        UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog_SearchIcon(floorf(22.4f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.text.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Select a layout..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog_EditContents(&state->palette.text, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            UI_Interaction close = Prog_CloseButton(S("PaletteCloseButton"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        f32 side = pad;
        UI_SetNextChildrenPadding((UI_Padding){ side, pad, side, pad });
        UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) {
                Prog_Label(state->browser.layoutNames.header.count ? Tr("No layout has that name") : Tr("No layouts saved yet; Save Layout keeps one"), UI_Flex(), row - line,
                           floorf(8.0f * s + 0.5f), theme->textDim, 0);
            }
            for (u32 i = 0; i < count; ++i) {
                String name = state->browser.layoutNames.v[matches[i]];
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Layout/%S", name));
                b32 highlighted = i == state->palette.highlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line;
                R_Color wash = Prog_RowWash(key, highlighted, hot);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(10.0f * s + 0.5f), 0, floorf(10.0f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(m->radius);
                UI_SetNextColors((UI_Colors){ .background = wash });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (wash.a > 0 ? UI_Flag_DrawBackground : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    u8 *marks = state->palette.text.length ? ArenaPushArray(&state->frameArena, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->palette.text), marks);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - m->line) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog_MarkedText(name, marks, m->font, m->line, theme->text);
                    if (highlighted || hot) {
                        UI_Interaction drop = Prog_TextButton(StrFormat(&state->frameArena, "LayoutDelete/%S", name), Icon_X, m->icons, UI_Pixels(floorf(24.0f * s + 0.5f)), face, 0,
                                                              theme->text, theme->text, theme->iconDisabled, true, m);
                        if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_LayoutDelete, i, 0, drop.clickOrder);
                        Prog_PopupTooltip(state, Tr("Delete layout."));
                    }
                }
                if (i + 1 < count) Prog_Spacer(UI_Flex(), UI_Pixels(line));
            }
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "\u2191", "\u2193", 0, "Enter", 0, "Escape", 0 };
        local_persist const String words[] = { {0}, {0}, TrInit("to navigate"), {0}, TrInit("to use"), {0}, TrInit("to dismiss") };
        Prog_PaletteHints(keys, words, CArrayCount(keys), width, footer, theme->background.a < 1 ? (R_Color){0} : theme->menu, radius, m);
    }
    Prog_PopupEdge(UI_KeyFromStr(0, S("Palette")), &popup, m);
}

// The dialog that saves the panels as a layout: the name being typed, and Save, and Update, which only a taken name allows.
function void Prog_LayoutSaveBox(Prog_State *state, const Prog_Metrics *m)
{
    // A name in the sidebar is edited in its row.
    if (!state->browser.layoutSaving || state->sidebar.nameFor) return;
    String name = Prog_TrimSpaces(Prog_EditText(&state->browser.layoutName));
    b32 taken = false;
    for (u64 i = 0; i < state->browser.layoutNames.header.count && !taken; ++i) taken = Prog_EqualFolded(state->browser.layoutNames.v[i], name);
    const Prog_DialogChoice choices[] = { { Tr("Cancel"), Prog_ButtonKind_Outline, false }, { Tr("Update"), Prog_ButtonKind_Outline, !taken }, { Tr("Save"), Prog_ButtonKind_Primary, !name.length } };
    local_persist const u8 values[] = { 2, 1, 0 };
    Prog_Choice choice = Prog_AskText(S("LayoutSave"), Tr("Save layout"), &state->browser.layoutName, Tr("Type a new or existing layout name to update..."), (String){0}, true, choices,
                                      CArrayCount(choices), m);
    if (choice.clicked) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, values[choice.index], 0, choice.order);
}

// What the layouts ask before overwriting or deleting one, over everything, with a button to go ahead and one not to.
function void Prog_LayoutQuestion(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->browser.layoutAsk) return;
    // A long name is cut in its middle, so that the question keeps its end.
    String name = Prog_EllipsizeMiddle(&state->frameArena, m->font, StrMake((const char *)state->browser.layoutAskName, state->browser.layoutAskLength), m->line * 14);
    b32 deleting = state->browser.layoutAsk == Prog_LayoutAsk_Delete || state->browser.layoutAsk == Prog_LayoutAsk_DeleteScheme, switching = state->browser.layoutAsk == Prog_LayoutAsk_SwitchBranch;
    String title = switching ? StrFormat(&state->frameArena, TrN(state->gitPanel.status.changes, "%u change not committed. Switch to \"%S\" and take it along?", "%u changes not committed. Switch to \"%S\" and take them along?"), state->gitPanel.status.changes, name)
                 : state->browser.layoutAsk == Prog_LayoutAsk_DeleteScheme ? StrFormat(&state->frameArena, TrF("Delete the custom theme \"%S\"?"), name)
                 : deleting ? StrFormat(&state->frameArena, TrF("Delete the layout \"%S\"?"), name) : StrFormat(&state->frameArena, TrF("Overwrite the existing layout \"%S\"?"), name);
    // Deleting and overwriting cannot be undone; switching only asks.
    Prog_Answer answer = Prog_Question(S("LayoutAsk"), switching ? Icon_GitBranch : Icon_TriangleAlert, title, NULL, 0, (String){0}, (String){0}, (String){0},
                                           switching ? Tr("Switch") : deleting ? Tr("Delete") : Tr("Overwrite"), switching ? Prog_ButtonKind_Primary : Prog_ButtonKind_Danger, m);
    if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
}

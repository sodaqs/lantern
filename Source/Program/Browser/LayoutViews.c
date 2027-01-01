// The saved layouts' picker, and the box that names a new one.

// Load Layout: the saved layouts by name in the palette's box, which the typed text narrows, with a button on the highlighted one that
// deletes it.
function void Prog__LayoutsPicker(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("PaletteCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, outside.pressOrder);
    u32 matches[Prog_MaxLayouts];
    u32 count = Prog_LayoutMatches(state, matches);
    state->paletteHighlight = count ? Min(state->paletteHighlight, count - 1) : 0;
    f32 s = m->scale, line = m->separator;
    f32 field = floorf(39.2f * s + 0.5f), footer = floorf(31.2f * s + 0.5f), pad = floorf(4.0f * s + 0.5f), row = floorf(24.0f * s + 0.5f) + line;
    f32 top = 2 * m->bar + floorf(11.2f * s + 0.5f), margin = floorf(32.8f * s + 0.5f);
    f32 width = floorf(Prog__PaletteWidth(view.x1 - view.x0, margin, s));
    f32 listHeight = (f32)Max(count, 1u) * row - line + 2 * pad;
    f32 height = field + line + listHeight + line + footer;
    // It rises into place as the palette does.
    Prog__PopupLook look = Prog__PaletteLook(state, UI_KeyFromStr(0, S("PaletteReveal")));
    f32 opacity = look.opacity;
    f32 radius = floorf(8.0f * s + 0.5f), x = floorf((view.x1 - view.x0 - width) * 0.5f);
    UI_SetNextScale(look.scale);
    Prog__DropShadow(x, top, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextCornerRadius(radius);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = Prog__FloatingFill() });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Palette")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.8f * s + 0.5f), 0, floorf(8.0f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, 0);
        box->props.cornerRadius = radius;
        box->props.shape = R_Shape_SquareBottomLeft | R_Shape_SquareBottomRight;
        UI_Parent(box) {
            Prog__SearchIcon(floorf(22.4f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(Tr("Select a layout..."));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog__EditContents(&state->palette, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            UI_Interaction close = Prog__CloseButton(S("PaletteCloseButton"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        f32 side = floorf(6.4f * s + 0.5f);
        UI_SetNextChildrenPadding((UI_Padding){ side, pad, side, pad });
        UI_Block *list = Prog__Box(UI_Flex(), UI_Pixels(listHeight), UI_Layout_Vertical, (R_Color){0}, UI_Flag_Clip);
        UI_Parent(list) {
            if (!count) {
                Prog__Label(state->layoutNames.header.count ? Tr("No layout has that name") : Tr("No layouts saved yet; Save Layout keeps one"), UI_Flex(), row - line,
                            floorf(8.0f * s + 0.5f), theme->textDim, 0);
            }
            for (u32 i = 0; i < count; ++i) {
                String name = state->layoutNames.v[matches[i]];
                UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "Layout/%S", name));
                b32 highlighted = i == state->paletteHighlight, hot = UI->hotKey == key && !highlighted;
                f32 face = row - line;
                R_Color washed = theme->selection;
                washed.a *= theme->hoverAmount.r;
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(face));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(8.0f * s + 0.5f), 0, floorf(10.4f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextColors((UI_Colors){ .background = highlighted ? theme->selection : washed, .border = theme->selection });
                UI_Block *entry = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (highlighted || hot ? UI_Flag_DrawBackground : 0) | (hot ? UI_Flag_DrawBorder : 0));
                UI_Interaction interaction = UI_InteractionFromBlock(entry);
                if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
                UI_Parent(entry) {
                    u8 *marks = state->palette.length ? ArenaPushArray(&state->frameArena, name.length + 1, u8) : NULL;
                    if (marks) Prog_FilterMatch(name, Prog_EditText(&state->palette), marks);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(face));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((face - m->line) * 0.5f), 0, 0 });
                    UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(texts) Prog__MarkedText(name, marks, m->font, m->line, theme->text);
                    if (highlighted || hot) {
                        UI_Interaction drop = Prog__TextButton(StrFormat(&state->frameArena, "LayoutDelete/%S", name), Icon_X, m->icons, UI_Pixels(floorf(24.0f * s + 0.5f)), face, 0,
                                                               theme->text, theme->text, theme->iconDisabled, true, m);
                        if (drop.clicked) Prog_QueueCommand(state, Prog_CommandKind_LayoutDelete, i, 0, drop.clickOrder);
                        Prog__PopupTooltip(state, Tr("Delete layout."));
                    }
                }
                if (i + 1 < count) Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->separator, 0);
            }
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        local_persist const char *const keys[] = { "Up", "Down", 0, "Enter", 0, "Escape", 0 };
        local_persist const String words[] = { {0}, {0}, TrInit("to navigate"), {0}, TrInit("to use"), {0}, TrInit("to dismiss") };
        Prog__PaletteHints(keys, words, CArrayCount(keys), footer, theme->background.a < 1 ? (R_Color){0} : theme->menu, radius, m);
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextScale(look.scale);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// A button of the layouts' boxes: a filled face with its label, dimmed and taking no clicks while it would do nothing.
function b32 Prog__LayoutButton(Prog_State *state, String key, String label, b32 able, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale;
    UI_Key id = UI_KeyFromStr(0, key);
    b32 hot = able && UI->hotKey == id;
    R_Color face = theme->track;
    if (!able) face.a *= 0.5f;
    UI_SetNextPrefWidth(UI_Pixels(floorf(96.0f * s + 0.5f)));
    UI_SetNextPrefHeight(UI_Pixels(floorf(24.0f * s + 0.5f)));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextCornerRadius(floorf(3.2f * s + 0.5f));
    UI_SetNextBorderThickness(hot ? m->stroke : 0);
    UI_SetNextColors((UI_Colors){ .background = face, .border = theme->textDim, .text = able ? theme->text : theme->textDim });
    UI_SetNextText(label);
    UI_Block *button = UI_AddBlockFromKey(id, UI_Flag_DrawBackground | UI_Flag_DrawText | (hot ? UI_Flag_DrawBorder : 0) | (able ? UI_Flag_LeftMouseClickable : 0));
    return able && UI_InteractionFromBlock(button).clicked;
}

// The Save Layout box: its title, the name being typed, and Save, Update, which only a taken name allows, and Cancel.
function void Prog__LayoutSaveBox(Prog_State *state, const Prog_Metrics *m)
{
    // A name in the sidebar is edited in its row.
    if (!state->layoutSaving || state->nameFor) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_Block *catcher = UI_AddBlockFromKey(UI_KeyFromStr(0, S("LayoutSaveCatcher")), UI_Flag_Floating | UI_Flag_MouseClickable | UI_Flag_TakesWheel);
    UI_Interaction outside = UI_InteractionFromBlock(catcher);
    if (outside.pressed) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, outside.pressOrder);
    f32 s = m->scale, line = m->separator;
    f32 head = floorf(32.0f * s + 0.5f), field = floorf(36.8f * s + 0.5f), band = floorf(43.2f * s + 0.5f), radius = floorf(8.0f * s + 0.5f);
    // It opens as the menus do, growing into place.
    f32 grow = Prog__PopupGrow(UI_KeyFromStr(0, S("LayoutSaveReveal")));
    head = floorf(head * grow + 0.5f), field = floorf(field * grow + 0.5f), band = floorf(band * grow + 0.5f);
    f32 width = floorf(Prog__PaletteWidth(view.x1 - view.x0, floorf(32.8f * s + 0.5f), s) * grow), height = head + line + field + line + band;
    f32 x = floorf((view.x1 - view.x0 - width) * 0.5f), top = 2 * m->bar + floorf(11.2f * s + 0.5f);
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(0, S("LayoutSaveReveal")));
    Prog__DropShadow(x, top, width, height, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextOpacity(opacity);
    UI_SetNextCornerRadius(radius);
    UI_SetNextColors((UI_Colors){ .background = theme->background.a < 1 ? Prog__ReadableFill() : theme->background });
    UI_Block *panel = UI_AddBlockFromKey(UI_KeyFromStr(0, S("LayoutSave")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    String name = Prog__TrimSpaces(Prog_EditText(&state->layoutName));
    b32 taken = false;
    for (u64 i = 0; i < state->layoutNames.header.count && !taken; ++i) taken = Prog__EqualFolded(state->layoutNames.v[i], name);
    UI_Parent(panel) {
        UI_Block *title = Prog__Box(UI_Flex(), UI_Pixels(head), UI_Layout_Horizontal, Prog__ReadableFill(), 0);
        UI_Parent(title) Prog__Label(Tr("Save layout"), UI_Flex(), head, 0, theme->text, 0.5f);
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ floorf(8.8f * s + 0.5f), 0, floorf(8.8f * s + 0.5f), 0 });
        UI_Block *box = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, theme->inner, UI_Flag_Clip);
        UI_Parent(box) {
            if (!state->layoutName.length) {
                UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Type a new or existing layout name to update..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            Prog__EditContents(&state->layoutName, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
        }
        Prog__Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        // The buttons end as far from the outline as from the inside of the box.
        UI_SetNextChildrenPadding((UI_Padding){ 0, 0, floorf(11.2f * s + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(band), UI_Layout_Horizontal, theme->background, 0);
        UI_Parent(buttons) {
            Prog__Spacer(UI_Flex(), UI_Pixels(band));
            f32 apart = floorf(6.4f * s + 0.5f);
            if (Prog__LayoutButton(state, S("LayoutSaveSave"), Tr("Save"), name.length != 0, m)) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, 0);
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("LayoutSaveUpdate"), Tr("Update"), taken, m)) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 1, 0, 0);
            Prog__Spacer(UI_Pixels(apart), UI_Pixels(band));
            if (Prog__LayoutButton(state, S("LayoutSaveCancel"), Tr("Cancel"), true, m)) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, 0);
        }
    }
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ x, top });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextOpacity(opacity);
    UI_SetNextColors((UI_Colors){ .border = theme->tabBorder });
    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBorder);
}

// What the layouts ask before overwriting or deleting one, over everything, with a button to go ahead and one not to.
function void Prog__LayoutQuestion(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->layoutAsk) return;
    // A long name is cut in its middle, so that the question keeps its end.
    String name = Prog__EllipsizeMiddle(&state->frameArena, m->font, StrMake((const char *)state->layoutAskName, state->layoutAskLength), m->line * 14);
    b32 deleting = state->layoutAsk == Prog_LayoutAsk_Delete || state->layoutAsk == Prog_LayoutAsk_DeleteScheme, switching = state->layoutAsk == Prog_LayoutAsk_SwitchBranch;
    String title = switching ? StrFormat(&state->frameArena, TrN(state->git.changes, "%u change not committed. Switch to \"%S\" and take it along?", "%u changes not committed. Switch to \"%S\" and take them along?"), state->git.changes, name)
                 : state->layoutAsk == Prog_LayoutAsk_DeleteScheme ? StrFormat(&state->frameArena, TrF("Delete the custom theme \"%S\"?"), name)
                 : deleting ? StrFormat(&state->frameArena, TrF("Delete the layout \"%S\"?"), name) : StrFormat(&state->frameArena, TrF("Overwrite the existing layout \"%S\"?"), name);
    // Deleting cannot be undone; overwriting and switching only warn.
    R_Color tint = deleting ? Prog_CurrentTheme()->danger : Prog__GitInk(Prog_GitMark_Modified);
    Prog__Answer answer = Prog__Question(S("LayoutAsk"), switching ? Icon_GitBranch : Icon_TriangleAlert, title, NULL, 0, (String){0}, (String){0}, (String){0},
                                           switching ? Tr("Switch") : deleting ? Tr("Delete") : Tr("Overwrite"), tint, m);
    if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
}

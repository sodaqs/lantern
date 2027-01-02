// A folder's or an archive's items listed in the inspector, which a panel of its own lists.

// Makes the inspector's panel of panel `owner` (an id) current, with its own block keys, and returns its index; UINT32_MAX while there is none.
// Prog__LeaveInspectorPanel puts the owner and its keys back.
function u32 Prog__EnterInspectorPanel(Prog_State *state, u64 owner)
{
    u32 inner = Prog_InspectorPanel(state, owner, false);
    if (inner == UINT32_MAX) return inner;
    Prog_UsePanel(state, inner);
    UI->keySeed = Prog_PanelKeySeed(state->panels[inner].id);
    return inner;
}

function void Prog__LeaveInspectorPanel(Prog_State *state, u64 owner)
{
    Prog_UsePanel(state, Prog_PanelIndex(state, owner));
    UI->keySeed = Prog_PanelKeySeed(owner);
}

// What the inspector says over an archive's list: what it holds in all, then its own size, `packed`, and how much of its contents' size the
// packing saves.
function String Prog_ArchiveSummary(Arena *arena, P_DirectoryTotals totals, u64 packed)
{
    String size = Prog_FormatSize(arena, packed);
    u64 items = totals.folders + totals.files;
    if (!totals.complete) return StrFormat(arena, TrN(items, "Over %S item, packed to %S", "Over %S items, packed to %S"), Prog_FormatCount(arena, items), size);
    StrBuilder text = {0};
    if (totals.folders) StrBuildFormat(arena, &text, TrN(totals.folders, "%S folder", "%S folders"), Prog_FormatCount(arena, totals.folders));
    if (totals.folders) StrBuildStr(arena, &text, S(", "));
    StrBuildFormat(arena, &text, TrN(totals.files, "%S file, %S, packed to %S", "%S files, %S, packed to %S"), Prog_FormatCount(arena, totals.files),
                   Prog_FormatSize(arena, totals.bytes), size);
    u32 saved = totals.bytes > packed ? (u32)((f64)(totals.bytes - packed) * 100.0 / (f64)totals.bytes + 0.5) : 0;
    StrBuildChar(arena, &text, ' ');
    if (saved) StrBuildFormat(arena, &text, TrF("(%u%% smaller)"), saved);
    else StrBuildStr(arena, &text, Tr("(no smaller)"));
    return text.buffer;
}

// A folder in the inspector: the list of the inspector's panel, worked as a panel's, with its column titles in Details and its status bar under it.
function void Prog__InspectorList(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    u64 owner = state->panels[state->currentPanel].id;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *body = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFolder")), UI_Flag_Clip);
    R_Rect rect = body->rect;
    u32 inner = Prog__EnterInspectorPanel(state, owner);
    if (inner == UINT32_MAX) {
        UI_Parent(body) Prog_Label(Tr("Loading..."), UI_Flex(), m->row, 0, theme->textDim, 0.5f);
        return;
    }
    {
        state->panel.rect = rect;
        if (UI_Contains(rect, UI->mouse)) state->browser.pointerPanel = state->panels[inner].id;
        Prog_Columns columns = Prog_ColumnsFor(state, m->scale, rect.x1 - rect.x0 - 2 * m->inset - (state->panel.listScrolls ? Prog_ScrollGutter(m) : 0));
        UI_Parent(body) {
            UI_Block *column = Prog_Box(UI_Flex(), UI_Flex(), UI_Layout_Vertical, theme->background, 0);
            UI_Parent(column) {
                if (Prog_ZoomView(state->tab.zoom) == Prog_View_Details) {
                    Prog_Header(state, &columns, m);
                    Prog_Box(UI_Flex(), UI_Pixels(floorf(4.8f * m->scale + 0.5f)), UI_Layout_Horizontal, theme->background, 0);
                }
                Prog_List(state, &columns, m);
            }
            if (state->options.showStatusBar || state->panel.filtering || state->tab.filter.length) Prog_StatusBar(state, m);
        }
    }
    Prog__LeaveInspectorPanel(state, owner);
}

// The inspector's filter box at its footer's left: what it holds with buttons to keep it and to clear it, or while empty and idle `prompt`.
function void Prog__InspectorFilterBox(Prog_State *state, String prompt, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 radius = floorf(10.4f * m->scale + 0.5f), inset = floorf(2.4f * m->scale + 0.5f);
    b32 active = state->preview.filtering || state->preview.filter.length;
    UI_SetNextPrefWidth(UI_Pixels(floorf(m->line * 15.3f) + floorf(6.4f * m->scale + 0.5f) + radius));
    UI_SetNextPrefHeight(UI_Pixels(m->pill + radius));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
    UI_SetNextChildrenPadding(active ? (UI_Padding){ radius, inset, m->gap, 0 } : (UI_Padding){ m->gap + radius, 0, m->gap, 0 });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->panel, .border = theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, S("InspectorFilterBox")), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    UI_Interaction interaction = UI_InteractionFromBlock(box);
    state->preview.filterRect = box->rect;
    if (interaction.pressed) Prog_QueueCommand(state, Prog_CommandKind_InspectorStartFilter, 1, 0, interaction.pressOrder);
    UI_Parent(box) {
        if (active) {
            f32 tall = m->pill - inset;
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(tall + radius));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0 });
            UI_SetNextChildrenPadding((UI_Padding){ m->gap, 0, 0, 0 });
            UI_SetNextCornerRadius(floorf(8.0f * m->scale + 0.5f));
            UI_SetNextColors((UI_Colors){ .background = theme->inner });
            UI_Block *well = UI_AddBlock(UI_Flag_DrawBackground);
            UI_Parent(well) {
                Prog_SearchIcon(m->iconSlot - m->gap, tall, state->preview.filter.length ? theme->text : theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_Block *field = UI_AddBlock(UI_Flag_Clip);
                UI_Parent(field) Prog_EditContents(&state->preview.filter, floorf(m->gap * 0.5f), floorf((tall - m->line) * 0.5f), state->preview.filtering, m);
            }
            UI_Block *buttons = Prog_Box(UI_Fill(), UI_Pixels(tall), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(buttons) {
                // Text finds or filters, lit while it filters; finding goes back and on, and filtering is kept while it is typed.
                if (!state->preview.hex) Prog_PillButton(state, S("InspectorFilterMode"), Icon_Funnel, Prog_CommandKind_InspectorToggleFind, !state->preview.finding, m);
                if (state->preview.finding && !state->preview.hex) {
                    Prog_PillButton(state, S("InspectorFindPrev"), Icon_ChevronUp, Prog_CommandKind_InspectorFindPrev, false, m);
                    Prog_PillButton(state, S("InspectorFindNext"), Icon_ChevronDown, Prog_CommandKind_InspectorApplyFilter, false, m);
                } else if (state->preview.filtering) {
                    Prog_PillButton(state, S("InspectorFilterApply"), Icon_Check, Prog_CommandKind_InspectorApplyFilter, false, m);
                }
                Prog_PillButton(state, S("InspectorFilterRemove"), Icon_X, Prog_CommandKind_InspectorRemoveFilter, false, m);
            }
        } else {
            Prog_SearchIcon(m->iconSlot - m->gap, m->pill, theme->textDim, 0.5f, floorf(0.8f * m->scale + 0.5f), m);
            Prog_Label(prompt, UI_Flex(), m->pill, m->gap * 0.5f, theme->textDim, 0);
        }
    }
}

// The list of open tabs, found by name.

// The palette's tab mode, Search Tabs: a box hanging from the tab list button with the text typed at the top and under it the
// panel's tabs it finds, each with its folder's icon, name and path.
function void Prog_TabSearch(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("PaletteCatcher"), Prog_CommandKind_PaletteClose, 0);
    u32 matches[Prog_MaxTabs + 1];
    u32 count = Prog_TabMatches(state, matches);
    Prog_LightRow(state, state->palette.highlight, count);
    f32 s = m->scale, line = m->separator;
    f32 field = floorf(38.0f * s + 0.5f), rowHeight = floorf(46.0f * s + 0.5f), pad = floorf(6.0f * s + 0.5f), inset = pad;
    f32 iconSlot = floorf(28.8f * s + 0.5f), lead = floorf(13.6f * s + 0.5f), textGap = floorf(14.4f * s + 0.5f), trail = floorf(8.0f * s + 0.5f);
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("TabSearchReveal")), m);
    R_Rect button = state->browser.tabListRect;
    f32 top = button.y1 + floorf(4.0f * s + 0.5f);
    f32 room = view.y1 - top - field - line - 2 * pad - m->gap;
    u32 shownMax = (u32)MinF32(MaxF32(floorf(room / rowHeight), 1.0f), 10.0f);
    u32 first = state->palette.highlight >= shownMax ? state->palette.highlight - shownMax + 1 : 0;
    u32 shown = Min(count - first, shownMax);
    // As wide as the longest name or path, within the window.
    // "tabs" even for one.
    String hint = StrFormat(&state->frameArena, TrF("Search %u tabs..."), Prog_SlotCount(state));
    f32 textWidth = R_TextWidth(m->font, hint) + floorf(16.0f * s + 0.5f);
    String settingsName = Prog_CommandLabel(Prog_CommandKind_OpenOptions);
    for (u32 i = 0; i < count; ++i) {
        if (matches[i] == Prog_SettingsIndex) {
            textWidth = MaxF32(textWidth, R_TextWidth(m->font, settingsName));
            continue;
        }
        String path = Prog_TabPath(state, matches[i]);
        textWidth = MaxF32(textWidth, MaxF32(R_TextWidth(m->font, Prog_PathName(state, path)), R_TextWidth(m->detail, Prog__CrumbPath(state, path))));
    }
    // No narrower than this for a short name.
    f32 width = floorf(MinF32(MaxF32(inset + lead + iconSlot + textGap + textWidth + trail + inset, 187.2f * s), view.x1 - view.x0 - 2 * m->gap));
    f32 height = field + line + 2 * pad + (f32)shown * rowHeight;
    f32 x = floorf(MaxF32(view.x0 + m->gap, button.x1 - width));
    Prog_Popup popup = { .x = x - view.x0, .y = top - view.y0, .width = width, .height = height, .radius = m->panel,
                         .opacity = look.opacity * state->palette.fade, .scale = look.scale, .lift = look.lift, .stays = true, .edge = m->stroke, .fill = theme->menu };
    UI_Block *panel = Prog_PopupBox(UI_KeyFromStr(0, S("TabSearch")), &popup, UI_Flag_LeftMouseClickable, m);
    UI_Parent(panel) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(12.0f * s + 0.5f), 0, floorf(6.0f * s + 0.5f), 0 });
        UI_Block *box = Prog_Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(box) {
            Prog_SearchIcon(floorf(23.2f * s + 0.5f), field, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(field));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                if (!state->palette.text.length) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, floorf((field - m->line) * 0.5f + 0.5f) });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(hint);
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog_EditContents(&state->palette.text, 0, floorf((field - m->line) * 0.5f + 0.5f), true, m);
            }
            UI_Interaction close = Prog_CloseButton(S("TabSearchClose"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, close.clickOrder);
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ inset, pad, inset, pad });
        UI_Block *list = Prog_Box(UI_Flex(), UI_Pixels((f32)shown * rowHeight + 2 * pad), UI_Layout_Vertical, (R_Color){0}, 0);
        UI_Parent(list) for (u32 i = first; i < first + shown; ++i) {
            u32 tab = matches[i];
            UI_Key key = UI_KeyFromStr(Prog__TabKey(state, tab), S("Search"));
            b32 hot = UI->hotKey == key, highlighted = i == state->palette.highlight || hot;
            R_Color wash = Prog_RowWash(key, i == state->palette.highlight, hot);
            b32 settings = tab == Prog_SettingsIndex;
            String path = settings ? (String){0} : Prog_TabPath(state, tab), where = settings ? (String){0} : Prog__CrumbPath(state, path);
            String name = settings ? settingsName : path.length ? Prog_PathName(state, path) : Tr("This PC");
            // A place whose path is its name, as This PC, has no second line.
            if (StrIsEqual(where, name)) where = (String){0};
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(rowHeight));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ lead, 0, trail, 0 });
            UI_SetNextCornerRadius(m->radius);
            UI_SetNextColors((UI_Colors){ .background = wash });
            UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | (wash.a > 0 ? UI_Flag_DrawBackground : 0));
            UI_Interaction interaction = UI_InteractionFromBlock(row);
            if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, i, 0, interaction.clickOrder);
            UI_Parent(row) {
                // The folder's own picture filling the slot, as the icon views draw it, or its list icon while that loads; This PC, no folder, has the computer's icon.
                const Prog_Icon *picture = path.length && !StrIsEqual(path, Prog_ThisPC) ? Prog_FolderPicture(state, path, (i32)floorf(32.0f * s + 0.5f)) : NULL;
                const Prog_Icon *icon = picture ? picture : path.length ? Prog_FolderIcon(state, path) : NULL;
                f32 drawn = picture ? floorf(32.0f * s + 0.5f) : (f32)state->icons.size;
                UI_SetNextPrefWidth(UI_Pixels(iconSlot));
                UI_SetNextPrefHeight(UI_Pixels(rowHeight));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                if (icon) {
                    UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ drawn, drawn }, (R_Color){ 1, 1, 1, 1 });
                    UI_AddBlock(UI_Flag_DrawImage);
                } else {
                    UI_SetNextFont(m->icons);
                    UI_SetNextColors((UI_Colors){ .text = theme->icon });
                    UI_SetNextText(settings ? Icon_Settings : Icon_FolderFilled);
                    UI_AddBlock(UI_Flag_DrawText);
                }
                Prog_Spacer(UI_Pixels(textGap), UI_Pixels(rowHeight));
                UI_SetNextPrefWidth(UI_Flex());
                UI_SetNextPrefHeight(UI_Pixels(rowHeight));
                UI_SetNextChildrenLayout(UI_Layout_Vertical);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_Block *texts = UI_AddBlock(UI_Flag_Clip);
                UI_Parent(texts) {
                    Prog_Label(name, UI_Flex(), m->line, 0, theme->text, 0);
                    if (where.length) {
                        Prog_Spacer(UI_Flex(), UI_Pixels(floorf(2.4f * s + 0.5f)));
                        UI_SetNextFont(m->detail);
                        Prog_Label(where, UI_Flex(), m->detail->lineHeight, 0, highlighted ? theme->text : theme->textDim, 0);
                    }
                }
            }
        }
    }
}

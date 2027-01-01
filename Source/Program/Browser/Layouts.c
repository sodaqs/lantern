// What the saved layouts' names are asked for and answered.

// The tabs the palette's text finds in its tab mode, best first: folder names holding it as typed, then paths that do, then names holding its letters in order.
// `out` has room for Prog_MaxTabs; returns how many it holds.
// The saved layouts the palette's text finds: those whose names hold it, then those whose names have its letters in order.
function u32 Prog_LayoutMatches(const Prog_State *state, u32 *out)
{
    String text = Prog_EditText(&state->palette);
    u32 count = 0;
    for (u32 tier = 0; tier < 2; ++tier) {
        for (u32 i = 0; i < state->layoutNames.header.count && i < Prog_MaxLayouts; ++i) {
            String name = state->layoutNames.v[i];
            b32 named = Prog__ContainsFolded(name, text), letters = !named && Prog_FilterMatch(name, text, NULL);
            if ((tier == 0 && named) || (tier == 1 && letters)) out[count++] = i;
        }
    }
    return count;
}

// Asks about the layout named `name` before going on.
function void Prog__LayoutAsk(Prog_State *state, Prog_LayoutAsk ask, String name)
{
    state->layoutAsk = (u8)ask;
    state->layoutAskLength = (u32)Min(name.length, (u64)sizeof(state->layoutAskName));
    MemCopy(state->layoutAskName, name.value, state->layoutAskLength);
}

function b32 Prog__LayoutNamed(const Prog_State *state, String name)
{
    for (u64 i = 0; i < state->layoutNames.header.count; ++i) if (Prog__EqualFolded(state->layoutNames.v[i], name)) return true;
    return false;
}

// The Save Layout box's buttons: Save keeps the layout under the typed name, asking first where a layout has it, Update overwrites the one
// that has it, and Cancel closes the box.
function void Prog__LayoutSaveButton(Prog_State *state, u32 button)
{
    String name = Prog__TrimSpaces(Prog_EditText(&state->layoutName));
    if (button == 2) {
        state->layoutSaving = false;
        state->nameFor = 0;
        return;
    }
    // A name edited in its sidebar row, a group's or a folder's, which an empty one leaves as it was; a tab would split a group's line in
    // Groups.conf.
    if (state->nameFor) {
        u8 naming = state->nameFor;
        state->layoutSaving = false;
        state->nameFor = 0;
        if (!name.length) return;
        if (naming == 2) {
            Prog__RenamePath(state, state->namePath, name);
            return;
        }
        name = StrCopy(&state->frameArena, name);
        for (u64 i = 0; i < name.length; ++i) if (name.value[i] == '\t') ((char *)name.value)[i] = ' ';
        Prog_UserGroupRename(state, state->nameGroup, name);
        return;
    }
    b32 taken = Prog__LayoutNamed(state, name);
    if (!name.length || (button == 1 && !taken)) return;
    if (button == 0 && taken) {
        Prog__LayoutAsk(state, Prog_LayoutAsk_Overwrite, name);
        return;
    }
    Prog_SetLayout(state, StrCopy(&state->frameArena, name), Prog_LayoutText(&state->frameArena, state), false);
    state->layoutSaving = false;
}

function void Prog__LayoutAnswer(Prog_State *state, b32 yes)
{
    String name = StrCopy(&state->frameArena, StrMake((const char *)state->layoutAskName, state->layoutAskLength));
    Prog_LayoutAsk ask = (Prog_LayoutAsk)state->layoutAsk;
    state->layoutAsk = Prog_LayoutAsk_None;
    if (!yes) return;
    if (ask == Prog_LayoutAsk_Overwrite) {
        Prog_SetLayout(state, name, Prog_LayoutText(&state->frameArena, state), false);
        state->layoutSaving = false;
    }
    if (ask == Prog_LayoutAsk_Delete) Prog_SetLayout(state, name, (String){0}, true);
    if (ask == Prog_LayoutAsk_SwitchBranch) Prog_SwitchBranch(state, name);
    // A deleted scheme that was shown gives way to the default one.
    if (ask == Prog_LayoutAsk_DeleteScheme) {
        Prog_SetScheme(state, name, (String){0}, true);
        if (Prog__EqualFolded(StrMake(state->schemeName.text, state->schemeName.length), name)) Prog_SetOptionText(state, Prog_Option_ColorScheme, S(Prog_DefaultScheme));
    }
}

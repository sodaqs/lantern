// What the saved layouts' names are asked for and answered.

// The saved layouts the palette's text finds: those whose names hold it, then those whose names have its letters in order.
function u32 Prog_LayoutMatches(const Prog_State *state, u32 *out)
{
    String text = Prog_EditText(&state->palette.text);
    u32 count = 0;
    for (u32 tier = 0; tier < 2; ++tier) {
        for (u32 i = 0; i < state->browser.layoutNames.header.count && i < Prog_MaxLayouts; ++i) {
            String name = state->browser.layoutNames.v[i];
            b32 named = Prog_ContainsFolded(name, text), letters = !named && Prog_FilterMatch(name, text, NULL);
            if ((tier == 0 && named) || (tier == 1 && letters)) out[count++] = i;
        }
    }
    return count;
}

// Asks about the layout named `name` before going on.
function void Prog_AskLayout(Prog_State *state, Prog_LayoutAsk ask, String name)
{
    state->browser.layoutAsk = (u8)ask;
    state->browser.layoutAskLength = (u32)Min(name.length, (u64)sizeof(state->browser.layoutAskName));
    MemCopy(state->browser.layoutAskName, name.value, state->browser.layoutAskLength);
}

function b32 Prog__LayoutNamed(const Prog_State *state, String name)
{
    for (u64 i = 0; i < state->browser.layoutNames.header.count; ++i) if (Prog_EqualFolded(state->browser.layoutNames.v[i], name)) return true;
    return false;
}

// The Save Layout box's buttons: Save keeps the layout under the typed name, asking first where a layout has it, Update overwrites the one
// that has it, and Cancel closes the box.
function void Prog_LayoutSaveButton(Prog_State *state, u32 button)
{
    String name = Prog_TrimSpaces(Prog_EditText(&state->browser.layoutName));
    if (button == 2) {
        state->browser.layoutSaving = false;
        state->sidebar.nameFor = 0;
        return;
    }
    // A name edited in its sidebar row, a group's or a folder's, which an empty one leaves as it was; a tab would split a group's line in
    // Groups.conf.
    if (state->sidebar.nameFor) {
        u8 naming = state->sidebar.nameFor;
        state->browser.layoutSaving = false;
        state->sidebar.nameFor = 0;
        if (!name.length) return;
        if (naming == 2) {
            Prog_RenamePath(state, state->sidebar.namePath, name);
            return;
        }
        name = StrCopy(&state->frameArena, name);
        for (u64 i = 0; i < name.length; ++i) if (name.value[i] == '\t') ((char *)name.value)[i] = ' ';
        Prog_UserGroupRename(state, state->sidebar.nameGroup, name);
        return;
    }
    b32 taken = Prog__LayoutNamed(state, name);
    if (!name.length || (button == 1 && !taken)) return;
    if (button == 0 && taken) {
        Prog_AskLayout(state, Prog_LayoutAsk_Overwrite, name);
        return;
    }
    Prog_SetLayout(state, StrCopy(&state->frameArena, name), Prog_LayoutText(&state->frameArena, state), false);
    state->browser.layoutSaving = false;
}

function void Prog_LayoutAnswer(Prog_State *state, b32 yes)
{
    String name = StrCopy(&state->frameArena, StrMake((const char *)state->browser.layoutAskName, state->browser.layoutAskLength));
    Prog_LayoutAsk ask = (Prog_LayoutAsk)state->browser.layoutAsk;
    state->browser.layoutAsk = Prog_LayoutAsk_None;
    if (!yes) return;
    if (ask == Prog_LayoutAsk_Overwrite) {
        Prog_SetLayout(state, name, Prog_LayoutText(&state->frameArena, state), false);
        state->browser.layoutSaving = false;
    }
    if (ask == Prog_LayoutAsk_Delete) Prog_SetLayout(state, name, (String){0}, true);
    if (ask == Prog_LayoutAsk_SwitchBranch) Prog_SwitchBranch(state, name);
    // A deleted scheme that was shown gives way to the default one.
    if (ask == Prog_LayoutAsk_DeleteScheme) {
        Prog_SetScheme(state, name, (String){0}, true);
        if (Prog_EqualFolded(StrMake(state->settings.schemeName.text, state->settings.schemeName.length), name)) Prog_SetOptionText(state, Prog_Option_ColorScheme, S(Prog_DefaultScheme));
    }
}

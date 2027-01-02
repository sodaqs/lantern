// What the commands of the window itself do, and those of the box that has the keyboard, whose it may be.

function void Prog_OnToggleHideUI(Prog_State *state, const Prog_Command *command) { state->sidebar.uiHidden = !state->sidebar.uiHidden; }

// A text command run from the palette works on the box that has the keyboard; Autocomplete is Go To's own.
function void Prog_OnTextEdit(Prog_State *state, const Prog_Command *command)
{
    Prog_TextEdit *box = state->files.renaming ? &state->files.rename : state->panel.filtering ? &state->tab.filter : state->preview.filtering ? &state->preview.filter : NULL;
    u32 version = box ? box->version : 0;
    if (box && Prog_EditCommand(box, (Prog_CommandKind)command->kind) && box == &state->tab.filter && box->version != version) Prog_ApplyFilter(state, true);
}

function void Prog_OnToggleFullscreen(Prog_State *state, const Prog_Command *command) { PlatformWindowToggleFullscreen(); }

function void Prog_OnNewWindow(Prog_State *state, const Prog_Command *command)
{
    P_FileError error = Prog_OpenWindow(state, Prog_TabPath(state, state->panel.activeTab), Prog_TabTraits(state, state->panel.activeTab));
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
    }
}

function void Prog_OnWindowMove(Prog_State *state, const Prog_Command *command) { state->window.moveRequested = true; }
function void Prog_OnWindowMinimize(Prog_State *state, const Prog_Command *command) { PlatformWindowMinimize(); }
function void Prog_OnWindowToggleMaximize(Prog_State *state, const Prog_Command *command) { PlatformWindowToggleMaximize(); }
function void Prog_OnWindowClose(Prog_State *state, const Prog_Command *command) { PlatformWindowClose(); }

function b32 Prog_CanEditText(const Prog_State *state, Prog_CommandKind kind) { return state->files.renaming || state->panel.filtering || state->preview.filtering; }

// What the commands of the window itself do, and those of the box that has the keyboard, whose it may be.

function void Prog_OnToggleHideUI(Prog_State *state, const Prog_Command *command) { state->sidebar.uiHidden = !state->sidebar.uiHidden; }

// A text command run from the palette works on the box that has the keyboard; Autocomplete is Go To's own.
function void Prog_OnTextEdit(Prog_State *state, const Prog_Command *command)
{
    Prog_TextEdit *box = state->files.renaming ? &state->files.rename : state->filtering ? &state->filter : state->inspectorFiltering ? &state->inspectorFilter : NULL;
    u32 version = box ? box->version : 0;
    if (box && Prog_EditCommand(box, (Prog_CommandKind)command->kind) && box == &state->filter && box->version != version) Prog_ApplyFilter(state, true);
}

function void Prog_OnToggleFullscreen(Prog_State *state, const Prog_Command *command) { PlatformWindowToggleFullscreen(); }

function void Prog_OnNewWindow(Prog_State *state, const Prog_Command *command)
{
    P_FileError error = Prog_OpenWindow(state, Prog_TabPath(state, state->activeTab), Prog_TabTraits(state, state->activeTab));
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
    }
}

function void Prog_OnWindowMove(Prog_State *state, const Prog_Command *command) { state->moveRequested = true; }
function void Prog_OnWindowMinimize(Prog_State *state, const Prog_Command *command) { PlatformWindowMinimize(); }
function void Prog_OnWindowToggleMaximize(Prog_State *state, const Prog_Command *command) { PlatformWindowToggleMaximize(); }
function void Prog_OnWindowClose(Prog_State *state, const Prog_Command *command) { PlatformWindowClose(); }

function b32 Prog_CanEditText(const Prog_State *state, Prog_CommandKind kind) { return state->files.renaming || state->filtering || state->inspectorFiltering; }

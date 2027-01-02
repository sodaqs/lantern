// Runs the commands queued, each by its feature's function, which Commands.txt names, and does what follows from them.

#include "Meta/CommandHandlers.meta.h"

// What follows from the commands, and from what the last frame laid out under the pointer: each feature brings what it shows in step with the
// state. Twice a frame, so each is cheap when there is nothing to do. The order matters: a drag may open a folder, and the files dropped may
// start a transfer, before the inspector looks at what is selected. True when what is shown changed.
function b32 Prog__Settle(Prog_State *state)
{
    Prog_BrowserSettle(state);
    Prog_AimDrop(state);
    b32 result = Prog_TakeDrops(state);
    Prog_SettingsSettle(state);
    Prog_SubmitIconRequests(state);
    Prog_InspectorSettle(state);
    Prog_DropUnseenGoTo(state);
    Prog_DropUnseenThumbnails(state);
    result |= Prog_NoticesSettle(state);
    result |= Prog_FilesSettle(state);
    Prog_RecentsSettle(state);
    return result;
}

function b32 Prog_ProcessCommands(Prog_State *state)
{
    b32 changed = state->commandFirst != NULL;
    // A closed split's panel goes once it has slid out.
    if (state->browser.closingPanel && UI->nowMicroseconds - state->browser.closingSince >= Prog_Microseconds(Prog_Motion_PanelClose)) {
        Prog_FinishClosingPanel(state);
        changed = true;
    }
    for (Prog_Command *command = state->commandFirst; command; command = command->next) {
        // Input in another panel's UI makes that panel active first; input in a panel gone or sliding out goes nowhere.
        u32 from = command->panel ? Prog_PanelIndex(state, command->panel) : UINT32_MAX;
        if (command->panel && (from == UINT32_MAX || command->panel == state->browser.closingPanel)) continue;
        if (from != UINT32_MAX && from != state->activePanel) Prog_ActivatePanel(state, from);
        Assert(command->kind > Prog_CommandKind_None && command->kind < Prog_CommandKind_Count);
        Prog_CommandHandlers[command->kind].run(state, command);
    }
    state->commandFirst = NULL;
    state->commandLast = NULL;
    return Prog__Settle(state) || changed;
}

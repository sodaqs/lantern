// The commands: their texts, when each can be done, and the queue the views put them in. What each does is its feature's (App/RunCommands.c runs them).

#define Prog_CommandsTable
#include "Meta/Commands.meta.h"

function u64 Prog_PanelId(const Prog_State *state)
{
    return state->panelCount ? state->panels[state->currentPanel].id : 0;
}

// Commands' labels and descriptions, made once, with the bin named as this system names it where Commands.txt names Windows' Recycle Bin.
global Arena Prog__CommandTextArena;
global String Prog__CommandTexts[Prog_CommandKind_Count][2];

function String Prog__CommandText(Prog_CommandKind kind, u32 which)
{
    if (kind >= Prog_CommandKind_Count) return (String){0};
    String *text = &Prog__CommandTexts[kind][which];
    if (!text->value) {
        String source = Prog_Tr(which ? Prog_Commands[kind].tooltip : Prog_Commands[kind].label), bin = P_TrashName();
        Index at = StrIndexStr(source, NoTr("Recycle Bin"), SSF_None);
        *text = !at.exists || StrIsEqual(bin, NoTr("Recycle Bin")) ? source
              : StrFormat(&Prog__CommandTextArena, "%S%S%S", StrFromTo(source, 0, (i64)at.value), bin, StrFrom(source, at.value + NoTr("Recycle Bin").length));
        if (!text->value) *text = S("");
    }
    return *text;
}

function String Prog_CommandLabel(Prog_CommandKind kind) { return Prog__CommandText(kind, 0); }
function String Prog_CommandTooltip(Prog_CommandKind kind) { return Prog__CommandText(kind, 1); }

// Whether `kind` does anything on this system; the palette leaves out those that do not, as system files where files are never marked so.
function b32 Prog_CommandApplies(Prog_CommandKind kind)
{
    if (kind == Prog_CommandKind_SetupOpen) return P_CanInstall();
    if (kind == Prog_CommandKind_GoToAnywhere) return PlatformHasPanel();
    return kind != Prog_CommandKind_ToggleSystemFiles || P_HasSystemFiles();
}

function Prog_Command *Prog_QueueCommand(Prog_State *state, Prog_CommandKind kind, u64 row, u32 pressCount, u64 inputOrder)
{
    Assert(kind > Prog_CommandKind_None && kind < Prog_CommandKind_Count);
    Prog_Command *command = ArenaPushStruct(&state->frameArena, Prog_Command);
    command->kind = (u16)kind;
    command->panel = Prog_PanelId(state);
    command->row = row;
    command->pressCount = pressCount;
    command->inputOrder = inputOrder;
    // Widgets are built in tree order; input commands execute in event order.
    Prog_Command **link = &state->commandFirst;
    while (*link && (*link)->inputOrder <= inputOrder) {
        link = &(*link)->next;
    }
    command->next = *link;
    *link = command;
    if (command->next == NULL) {
        state->commandLast = command;
    }
    return command;
}

// The quick actions' names in menus.quick.order, and their commands, which label them.
global const String Prog_QuickActionNames[Prog_QuickAction_Count] = { SInit("cut"), SInit("copy"), SInit("rename"), SInit("delete") };

// Whether `kind` would do anything now, which the palette dims the rows of those that would not; a command without a function that says so always would.
function b32 Prog_CommandAvailable(const Prog_State *state, Prog_CommandKind kind)
{
    const Prog_CommandHandler *handler = &Prog_CommandHandlers[kind];
    return !handler->available || handler->available(state, kind);
}

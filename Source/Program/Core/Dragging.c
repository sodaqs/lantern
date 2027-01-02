// What the views ask to be dragged, and which folder under the pointer would take a drag.

// Asks for the folder `path` to be dragged, or for the selection with an empty one.
function void Prog_AskDrag(Prog_State *state, String path)
{
    state->drop.from = StrCopy(&state->drop.placeArena, path);
    state->drop.asked = true;
}

// The folder asked to be dragged, in `arena`, or an empty one for the selection; it is asked for no longer.
function String Prog_TakeDrag(Prog_State *state, Arena *arena)
{
    String result = StrCopy(arena, state->drop.from);
    state->drop.from = (String){0};
    state->drop.asked = false;
    return result;
}

// Has what is dropped now go into the folder `path`, which the view being drawn found under the pointer.
function void Prog_DropInto(Prog_State *state, String path) { state->drop.place = StrCopy(&state->drop.placeArena, path); }

// What in a list would take a drag, which shows there: the folder of `panel` itself, 0 for none, or the item under the pointer.
function void Prog_DropOverPanel(Prog_State *state, u64 panel, b32 ontoItem)
{
    state->drop.panel = panel;
    state->drop.ontoItem = ontoItem;
}

// Whether the drag held over `folder`, or over none, has been for long enough to open it: once only, until the drag moves to another.
function b32 Prog_DropSpring(Prog_State *state, String folder)
{
    if (!StrIsEqual(folder, state->drop.springPath)) {
        ArenaClear(&state->drop.springArena);
        state->drop.springPath = StrCopy(&state->drop.springArena, folder);
        state->drop.springSince = UI->nowMicroseconds;
        state->drop.springFired = false;
    }
    if (!folder.length || state->drop.springFired) return false;
    if (UI->nowMicroseconds - state->drop.springSince < Prog_Microseconds(Prog_Wait_DragOpen)) {
        UI_WakeAt(state->drop.springSince + Prog_Microseconds(Prog_Wait_DragOpen));
        return false;
    }
    state->drop.springFired = true;
    return true;
}

// Forgets the folder the last frame found under the pointer, for this one to find it again.
function void Prog_DragFrameBegin(Prog_State *state)
{
    ArenaClear(&state->drop.placeArena);
    state->drop.place = (String){0};
}

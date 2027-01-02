#pragma once

// Every time and spring the window moves by, each named for the job it does, so that what does the same job moves alike and no view has a number
// of its own. What only eases toward its target does so at the UI layer's one rate (UI_AnimationRate) and has no time here; how often the jobs
// look at the disk or ask a program is theirs, as nothing moves by it.

// How long a move takes, in milliseconds; for a decay, which never quite ends, its time constant.
enum {
    // What floats over the rest.
    Prog_Motion_PaletteCome = 250,    // the palette and Go To rising into place
    Prog_Motion_PaletteGo = 120,      // and fading out once closed
    Prog_Motion_NoticeGo = 220,       // a notice on its way out, along Prog_Spring_ToastGo, before it is over
    // What answers the pointer.
    Prog_Motion_Row = 100,            // a row of a list or a menu lighting up and going out
    Prog_Motion_Hover = 140,          // a button, a field's edge or a tab doing the same
    // What folds and turns.
    Prog_Motion_Turn = 150,           // a fold's arrow
    Prog_Motion_PaletteFold = 180,    // a group of the palette
    Prog_Motion_SidebarFold = 80,     // a section of the sidebar
    Prog_Motion_InspectorFold = 120,  // the inspector's line that converts audio
    // The panels.
    Prog_Motion_DropZone = 120,       // the place a dragged tab would split off, growing out of the zone under the pointer
    Prog_Motion_PanelClose = 160,     // a closed split's panel sliding out
    Prog_Motion_PanelGrow = 38,       // a new one's growing into place, a decay
    Prog_Motion_PanelSettle = 400,    // what a panel does as the keyboard comes to it or leaves it, over by then:
    Prog_Motion_StatusCome = 60,      // its status bar coming, a decay
    Prog_Motion_StatusGo = 28,        // and going
    Prog_Motion_PanelDim = 25,        // the panel left dimming
    Prog_Motion_ItemsGlide = 500,     // the icons gliding to where a new zoom or width puts them
    Prog_Motion_ColumnSlide = 400,    // the columns sliding to their new places once one is dropped
    // What lights up for a moment.
    Prog_Motion_CopyFlash = 450,      // the wash over what was copied
    Prog_Motion_MarkFade = 900,       // the setting a search found, going out
    // The rest.
    Prog_Motion_VideoControls = 180,  // a video's controls fading in and out
    Prog_Motion_GlassClear = 200,     // a window opened opaque turning to glass
    Prog_Motion_SetupLogo = 600,      // the logo of Lantern Setup coming in
    Prog_Motion_SetupName = 400,      // and its name
    Prog_Motion_SetupBounce = 400,    // and the logo's bounce as the pointer comes onto it
    Prog_Motion_SpinnerTurn = 1200,   // one turn of the disc of work under way
    Prog_Motion_CaretOut = 340,       // the caret going out
    Prog_Motion_CaretIn = 385,        // and lighting up
};

// How long something is waited for before it moves, or holds still before it goes, in milliseconds.
enum {
    Prog_Wait_Tooltip = 700,          // the pointer resting before its tip comes
    Prog_Wait_TipNext = 300,          // the pointer off a button with a tip before the next one is waited for again
    Prog_Wait_DragOpen = 700,         // a drag held over a folder before the folder opens under it
    Prog_Wait_Notice = 6000,          // a notice read and gone
    Prog_Wait_NoticeWarning = 10000,
    Prog_Wait_Progress = 400,         // work under way before it says how far it is, as most is done by then
    Prog_Wait_SlowListing = 1000,     // a listing before it shows its spinner and its clock
    Prog_Wait_ProgressFrame = 50,     // from a frame to the next while only the progress of work changes, as often as a number can be read
    Prog_Wait_PlayingFrame = 33,      // while only a picture plays or the caret fades
    Prog_Wait_ClockFrame = 100,       // while only a sound's clock runs or a folder's use is counted
    Prog_Wait_ZoomPopup = 450,        // the zoom's popup after the last step of the wheel
    Prog_Wait_VideoControls = 2000,   // a video's controls after the pointer last moved
    Prog_Wait_VideoPeek = 80,         // the pointer resting on a video's bar before the frame right there is read
    Prog_Wait_Mark = 1400,            // the setting a search found staying lit
    Prog_Wait_SetupName = 200,        // the name of Lantern Setup after its logo
    Prog_Wait_Caret = 325,            // the caret staying lit
    Prog_Wait_CaretStart = 150,       // of which a change to the text leaves out this much
};

// A spring, as Apple's interface springs move: `response` seconds for a swing, and `damping` 1 to come to rest without going past its target,
// less to go a little past it and settle back.
typedef struct Prog_Spring { f32 response, damping; } Prog_Spring;

#define Prog_Spring_Press ((Prog_Spring){ 0.26f, 0.88f })     // a button giving under a press
#define Prog_Spring_Switch ((Prog_Spring){ 0.4f, 1.0f })      // a switch's knob crossing over
#define Prog_Spring_Check ((Prog_Spring){ 0.26f, 0.78f })     // a tick or a radio's dot coming, a touch past its size
#define Prog_Spring_Uncheck ((Prog_Spring){ 0.26f, 1.0f })    // and going
#define Prog_Spring_Lead ((Prog_Spring){ 0.26f, 1.0f })       // the edge in front of what slides to the choice just made, which stretches it
#define Prog_Spring_Trail ((Prog_Spring){ 0.42f, 0.86f })     // and the edge behind, which draws it in again
#define Prog_Spring_Glide ((Prog_Spring){ 0.42f, 0.84f })     // the shown tab's face going over to the tab just chosen
#define Prog_Spring_PopupCome ((Prog_Spring){ 0.28f, 1.0f })  // a menu, a list of choices or a popup coming
#define Prog_Spring_DialogCome ((Prog_Spring){ 0.34f, 1.0f }) // a dialog
#define Prog_Spring_TipCome ((Prog_Spring){ 0.2f, 1.0f })     // a tip
#define Prog_Spring_TipMove ((Prog_Spring){ 0.32f, 0.92f })   // and the tip going over to the next button
#define Prog_Spring_SideOpen ((Prog_Spring){ 0.28f, 1.0f })   // the sidebar and the inspector coming
#define Prog_Spring_SideShut ((Prog_Spring){ 0.24f, 1.0f })   // and going
#define Prog_Spring_ToastCome ((Prog_Spring){ 0.38f, 1.0f })  // a notice rising into place
#define Prog_Spring_ToastGo ((Prog_Spring){ 0.22f, 1.0f })    // and going back down
#define Prog_Spring_ToastMove ((Prog_Spring){ 0.4f, 1.0f })   // the notices making room for one another, and the stack opening

// How long what floats takes to go once it is closed, in seconds: one spring for all that leaves, quicker than it came.
#define Prog_Leave_Popup 0.16f
#define Prog_Leave_Tip 0.12f

// Motion.c
function u64 Prog_Microseconds(u32 milliseconds);
function f32 Prog_Passed(u64 since, u32 milliseconds);
function f32 Prog_Decayed(u64 since, u32 milliseconds);
function f32 Prog_Steady(UI_Key key, f32 target, u32 milliseconds);
function f32 Prog_SpringTo(UI_Key key, f32 target, f32 initial, Prog_Spring spring);
function f32 Prog_Lit(UI_Key key, b32 on, u32 milliseconds);
function f32 Prog_Sprung(UI_Key key, b32 on, Prog_Spring spring);
function f32 Prog_EaseOut(f32 t);
function f32 Prog_Bezier(f32 t, f32 x1, f32 y1, f32 x2, f32 y2);

# Architecture

How Lantern's code is divided, why it is divided that way, and where new code goes. `README.md` is for people who use Lantern; `AGENTS.md` holds the working rules, the toolchain and what each feature does.

## In short

**Feature modules on shared layers, with data going one way.**

- Below, the code is divided by *level*: the operating system, drawing, blocks, widgets. Each level knows only the ones under it.
- Above, it is divided by *feature*: Git, Servers, Inspector. One folder holds all of a feature: its state, its background work, its commands and its view.
- The window is a function of the state. Drawing reads it; commands, finished jobs and the ticks of the features change it.

```text
App         the window, the order of a frame, which key goes where, State.h   knows every feature
Features    Browser Sidebar Inspector GoTo Files Menus Settings Servers       know Core and each other's public functions
            Git Torrents Notices Updates Mcp
Core        jobs, commands, hotkeys, saved lists, file icons                  knows no feature
Widgets     button, field, switch, menu panel, dialog, motion                 knows no Prog_State
Common  Formats    paths, text, numbers  |  models, media, documents          no state, no window
UI          keyed blocks, layout, input
Renderer    quads, text, blur
Platform    files, threads, window, clipboard: Win/ and Linux/ behind one contract
Base        arenas, strings, arrays, maps
```

## The rules

1. **Dependencies point down.** Nothing below Features names a feature. Core calls a feature only through what the feature registered with it. The one exception is a header: `App/State.h` puts the features' parts together into `Prog_State`, and every `.c` file sees it.
2. **A feature is a folder.** Nearly all of it is there: its state, jobs, commands and view. Outside are only its line in `App/State.h`, its entries in `Commands.txt`, its tick in `App/`, and the calls that other features make to it. Browser, which owns the panels, the open folder and the selection, is the feature the others may build on; between the rest a call is a cost.
3. **A feature's state is its own.** Others read it, and to change it they call the functions its header declares. They do not write its fields. App makes the parts as the program starts, loads the saved lists into them and releases them at its end.
4. **Views show, commands act.** A view queues commands. It never blocks, reads a file or starts a job, and it writes only what belongs to showing: how far a list is scrolled, what the pointer is over, where something was laid out.
5. **Slow work is a job.** It gets copies of its input in an arena of its own, and touches no state. Its `done` runs on the main thread and is where the result enters the state.
6. **The OS is behind `P_` and `Platform`.** No `_WIN32` above the platform layer. What one system lacks, its platform functions answer with "no".
7. **A file is one topic, a function one task.** Above 800 lines a file is probably two topics. Above 200 lines a function needs dividing: along what it does, and what its parts share goes into a struct of the file that it fills in and hands them, as `Prog__ListLayout` of `Browser/ListView.c`.
8. **The second copy is a coincidence, the third is a function.** Do not build an abstraction for a use that is not there yet.

Everything is still one compilation unit (`Source/Unity.c`), so these files cost nothing at run time or at start: there are no interfaces, no dynamic loading, and the only calls through pointers are one for each job, each command run and each look at whether a command can be done. It also means that the compiler does not enforce the rules. `Tools/Codegen.c` does, in every build, as far as reading the text can tell. It fails on:

- what a layer names of one above it: a function, type, value or macro. `App/State.h` is open from Core up;
- `_WIN32` and `__linux__` above the platform;
- a name with two underscores, as `Prog__PullDone`, outside its folder. What other folders use has one, and its prototype in the folder's header;
- a new function of more than 200 lines;
- more calls from one feature to another, Browser excepted, than `Tools/Exceptions.txt` counts for that pair;
- a write to a field of another folder's part of the state, as `state->git.branchesOpen = …` outside `Git/`.

What broke a rule before the check existed is in `Tools/Exceptions.txt`, a line for each kind with its count, which may only come down: a build with the tests fails when a line allows more than there is, and `Bin/debug/codegen Source lower` brings them all down. The check itself is `Tools/Rules.c`. A write through a pointer or a macro is not seen: that one is for the review.

## One way round

```text
 input ──► App/Input ──► command ──► handler ──► state ──► view ──► frame
                            ▲            │          ▲
                            │            ▼          │
                            └─ view     job ──► done
```

A click in a view queues a command. The command's handler changes the state or starts a job. The job works on another thread and wakes the window; its `done` puts the result into the state. The next frame draws the state as it is.

Some things happen by themselves: a watched folder changed, a notice's time is up, pictures not shown for 15 seconds are dropped. A feature that has such things declares `Prog_<Feature>Tick`, and `App/App.c` calls the ticks once a frame in an order that is written there and matters. A tick is cheap when it has nothing to do, and asks for a later frame with `Prog_WakeAt` rather than keeping the window awake.

What follows from whatever the commands did, as the inspector reading the item that is selected now, is not in every command: a feature declares `Prog_<Feature>Settle`, and `Prog_ProcessCommands` in `App/RunCommands.c` calls these after the commands, twice a frame, before the window is laid out and after.

So "why did this change?" has one of three answers: a command, a finished job or a tick, with what settled after it.

## What a feature holds

Git, as the example:

```text
Program/Git/
├─ Git.h           Prog_GitState, and the functions others may call
├─ Git.c           what git is asked, and reading what it answers
├─ GitJobs.c       its jobs and its tick, and what changes the state
├─ GitCommands.c   what its commands do, and when they can be done
└─ GitViews.c      what is drawn
```

One that takes the keyboard for a box or a popup of its own has a function for that, `Prog_BranchesInput`, which says whether it took the event. `App/Input.c` asks them in turn, in an order that is written there and matters: what is over the rest comes first. Several of them have a file, `Menus/MenuInput.c`.

A small feature has fewer files: `Updates/` has two, one for its commands and one for its jobs, its tick and its notices. A large one has more, each a topic: `Inspector/HexView.c`, `Inspector/VideoView.c`. File names are unique in the whole tree, but for the tests', so that a search by name finds one file. Where the feature's own header would share its name with the platform's, as `Files.h`, it has another: `FileWork.h`.

### A job describes itself

```c
typedef struct Prog__GitInput { String folder, root; } Prog__GitInput;

function void Prog__GitPullRun(P_Job *job);                       // on a worker, no state: puts what it finds in job->result
function b32 Prog__GitPullDone(Prog_State *state, P_Job *job);    // on the main thread, its panel current: whether what is shown changed
function void Prog__GitPullGone(Prog_State *state, P_Job *job);   // instead, when that panel was closed meanwhile

global const Prog_JobType Prog_GitPullJob = {
    .name = "GitPull", .queue = Prog_Queue_Tools, .run = Prog__GitPullRun, .done = Prog__GitPullDone, .gone = Prog__GitPullGone,
};

function void Prog_GitPull(Prog_State *state)
{
    P_Job *job = Prog_JobCreate(state, &Prog_GitPullJob, Prog_PanelId(state));   // or Prog_JobOwner_Window
    Prog__GitInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GitInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->root = StrCopy(&job->arena, state->gitPanel.status.root);
    state->git.pullJob = job;
    P_JobSubmit(job);
}
```

- **The input is made in the job's arena, strings copied.** What a string of the state points to can be cleared while the worker reads it. After `P_JobSubmit` nobody changes the input; the main thread may read it.
- **The type names its queue.** There are five, and it matters which: `Prog_Queue_Tags` has one worker, so that saves of tags come in order, and a download of an hour may not hold up a listing. Work that runs in one queue or another by what it does, as a transfer, has a type for each.
- **The caller names the owner,** a panel or the window, as it can depend on the input.
- **Exactly one of `done` and `gone` runs.** A feature that keeps a pointer to its job lets go of it in both. Without a `gone` the result is just released.
- **The result may be missing.** A job cancelled before its turn came never ran, so `done` looks whether there is a result. One that keeps the result rather than copying it takes the job's arena (`state->goTo.arena = job->arena; job->arena = (Arena){0};`).

The job carries a pointer to its type, so Core runs it without knowing what it is, and there is no list of kinds to extend. `Tests/Jobs.c` runs the jobs in the tests' world, started as the window starts them; a new one gets its lines there.

### A command names its handler

`Commands.txt` stays one list, as it is where hotkeys that clash are seen. Codegen makes the table from it:

```text
command GitPull {
    label     = "Pull^git"
    tooltip   = "Bring the new commits of the branch here."
    available = "Prog_CanPull"
}
```

```c
function b32 Prog_CanPull(const Prog_State *state, Prog_CommandKind kind) { ... }
function void Prog_OnGitPull(Prog_State *state, const Prog_Command *command) { Prog_GitPull(state); }
```

- **A command without its `Prog_On…` function does not build.** Codegen declares them all and makes the table that `App/RunCommands.c` runs the commands from (`Meta/CommandHandlers.meta.h`), as App may name every feature. Core asks the table, and names none.
- **Commands that share a handler name it** with `handler = "MoveCursor"`, and it tells them apart by `command->kind`.
- **`available` names the function that says whether it would do anything now,** which dims its button and its row in the palette. Without it the command always can. The function gets the kind, as several commands may share it, and takes the state as it is: it is called for every row that is drawn. What draws a button asks `Prog_CommandAvailable`, whichever feature the command is of.
- **A handler looks at the state itself.** A command can come from a hotkey, the palette or a program's request, so it may be run when it cannot be done.

`Tests/Commands.c` tries every command in the tests' world, in one situation after another, until it has done something; a new one that needs a situation of its own gets it there.

### State by feature

A feature has up to three parts: the window's, each panel's and each tab's.

```c
typedef struct Prog_GitState { P_Job *pullJob; u64 pullHash; ... } Prog_GitState;                    // one for the window
typedef struct Prog_GitPanel { Arena arena; Prog_GitStatus status; P_Job *job; ... } Prog_GitPanel;  // one for each panel

// App/State.h
#define Prog_TabFields(X)   X(Prog_BrowserTab, tab) X(Prog_InspectorTab, preview) X(Prog_TorrentTab, torrent)
#define Prog_PanelFields(X) X(Prog_BrowserPanel, panel) X(Prog_GitPanel, gitPanel)

typedef struct Prog_State {
    Prog_GitState git;
    Prog_ServersState servers;
    ...
    Prog_TabFields(Prog__StateField)     // the current panel's and its shown tab's: Prog_UsePanel and a switch of tabs swap them
    Prog_PanelFields(Prog__StateField)
} Prog_State;
```

Which part a field goes to is decided by how many of it there are. The panels' and the tabs' parts are swapped as panels and tabs become current: with two panels open, a panel's field put into the window's part shows one panel's data in the other. A large feature has several parts for the window, one for each topic, as the Inspector's `inspector`, `player` and `usage`. Core has parts too, the same way: `hotkeys`, `drop`, `notices`.

`{0}` is a valid value of every part. A function that needs one part takes that part: `Prog_ReleaseGitPanel(Prog_GitPanel *git)` cannot depend on anything else, and can be called for a panel that is not the current one.

What another feature is to change gets a function that is named for what happens, not for the field: `Prog_CloseMuted(state)`, `Prog_LookAtDrives(state)`, `Prog_HoldPreview(state)`. One that only sets a field, as `Prog_SetInspectorTextSize`, is the last choice: what the caller wants to happen is then known to the caller alone.

The parts a new line in `App/State.h` adds are checked from the next build on: Codegen reads them there, and whose each is from where its type is defined.

### Widgets know nothing about Lantern

A widget takes values and returns what happened. Its caller queues the command.

```c
UI_Interaction pull = Prog_IconButton(S("GitPull"), Icon_Download, theme->icon, Prog_CommandAvailable(state, Prog_CommandKind_GitPull), m);
if (pull.clicked) Prog_QueueCommand(state, Prog_CommandKind_GitPull, 0, 0, pull.clickOrder);
```

What many views do with a widget, such as running a command from a toolbar's button, giving it its tip or closing a popup, is in `Core/CommandWidgets.c`, which knows both the state and the widgets.

Every popup is opened the same way. `Prog_PopupBox` draws its shadow and its box, `Prog_CloseOutside` runs the command that closes it when the press is beside it, and only what is in the box is the popup's own:

```c
Prog_CloseOutside(state, S("BranchesCatcher"), Prog_CommandKind_GitBranchesOpen, 0);
Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("BranchesReveal")), m);
Prog_Popup popup = { .x = x, .y = y, .width = width, .height = height, .radius = m->panel, .opacity = look.opacity, .scale = look.scale,
                     .lift = look.lift, .edge = m->stroke, .fill = theme->menu };
UI_Parent(Prog_PopupBox(UI_KeyFromStr(0, S("Branches")), &popup, UI_Flag_LeftMouseClickable, m)) { ... }
```

A question over the whole window is a `Prog_DialogBox` over a `Prog_DialogBackdrop`.

Once a popup is no longer built, its last frame fades away by itself: `UI_SetNextLeave`, which `Prog_PopupBox` sets, keeps a copy of it, and the feature that closed it has nothing to remember. A popup that goes by an animation of its own, as the palette, says `.stays`.

Every time and spring is a name in `Widgets/Motion.h`, one for each job it does (a popup coming, a popup leaving, a fold). A view never writes a number of milliseconds; what only eases toward its target does so at the UI layer's one rate, and how often a job looks at the disk is the job's own. The shapes and the motion follow [CUI](https://github.com/yappologistic/CUI) (MIT), written anew on Lantern's own blocks.

## Adding something

| To add | Write | Nothing else |
|---|---|---|
| A source file | The file with a line on its topic at its head, its line in `Program/Sources.inc`, and in its folder's header what other files call | A table of its own that files above it read has to be in the header or come before them |
| A command | Its entry in `Commands.txt` and `Prog_On<Name>` in the feature's `*Commands.c`, with the function its `available` names if it cannot always be done | Codegen fills the table, the palette and the Shortcuts tab |
| Background work | A `Prog_JobType` with `run` and `done` in the feature | Core is not touched |
| An option | Its line in `Prog_Options` and in `Prog_SettingsRows` | A test checks that it is shown once |
| A widget | A file in `Widgets/`, its line in `Program/Sources.inc`, and its states on the widget sheet, `Widgets/Sheet.c` | What runs a command with it goes to `Core/CommandWidgets.c`, or stays in the view when only one does |
| A file format | A reader in `Formats/` that takes bytes and an arena | The inspector's view of it in `Inspector/` |
| A field of the state | It in the feature's part, in its header, and a function there for each thing that others make happen to it | Codegen finds who else writes it |
| A box or a popup that takes the keyboard | `Prog_<What>Input` in the feature, which says whether it took the event, and its place in the order in `App/Input.c` | |
| An OS call | A `P_` function in `Platform/Files.h` and both systems' files | |
| A test | It in its folder's file in `Tests/`, with a state and an arena of its own, and its call in `Tests/Tests.c`: in `TestOnFiles` when it needs files, else in `main` | |
| A feature | A folder with its header, its parts' lines in `App/State.h`, its tick in `App/App.c` and its `Settle` in `App/RunCommands.c` if it has them | |

Where code goes when it is not obvious: does it need `Prog_State`? If not, it is Common, Formats or Widgets. If so, which feature's folder would be deleted together with it? If several would, it is Core when it knows none of them, and App when it knows all of them.

## Why this, and not something else

What decided it is how the code changes: nearly every change is to one feature, from its command to its pixels. Before the division, the Git pull button was 13 places in 5 files: its entry in `Commands.txt`, the kind of job, two fields and a prototype in `Program.h`, two cases in `Commands.c`, five places in `Directory.c` and the button in `Program.c`. Now it is the entry in `Commands.txt` and three files of its folder.

| Other way | What it is good at | Why not here |
|---|---|---|
| **A few large files,** as it was | Nothing to decide | The four largest held 88% of the lines in `Program/*.c`. Three functions of 1,000 to 2,100 lines knew every feature, so that every feature changed them |
| **Layers all the way up** (MVC: models, views, controllers) | Familiar, easy to start | One feature is spread over all the folders. That is what there was, with three files for folders |
| **Ports and adapters** (Clean, Hexagonal) | Replacing databases and frameworks; testing with fakes | Every call through an interface. The one border that has two sides, the operating system, already is such a port: `Platform/` with `Win/` and `Linux/` |
| **Objects and a tree of components** (Qt, retained UI) | Large teams, ready designers | The state is there twice, in the program and in the widgets, and has to be kept in step. An immediate UI cannot be out of step |
| **Event bus** | Parts that do not know each other | What a click leads to can no longer be found by searching for a call, and the order of the listeners matters |
| **Entities and components** (ECS) | Thousands of things of a few kinds | Lantern has one of nearly everything. The one large set, a folder's entries, is an array already |
| **Plugins in libraries** | Features by others | Files to find and load at start, a stable binary interface to keep. A feature folder can become one later |
| **Separately compiled modules** | The compiler enforces the borders | Headers for everything internal, and calls that are not inlined. Codegen's check enforces the same borders |

What it takes from them: the port from Hexagonal, where there really are two systems; the array from ECS, for entries; one direction of data from the Elm and Redux family.

What it costs: a change to what several features share, as a new kind of panel, goes through several folders. The features still know each other. Besides their calls to Browser there are 332 between 54 pairs, and 16 pairs call each other both ways, so a folder cannot simply be deleted or read alone. That is accepted as the starting point: the check counts the calls of every pair, and a count may only fall.

### The principles, in C

| | Here it means |
|---|---|
| **S**ingle responsibility | A file is one topic, a function one task |
| **O**pen for extension, closed for change | A new job, command or feature does not edit Core |
| **L**iskov substitution | `Win/` and `Linux/` answer the same contract the same way; shared code does not ask which it is |
| **I**nterface segregation | A function takes the part of the state it needs |
| **D**ependency inversion | Core defines `Prog_JobType`; features fill it in |
| **DRY** | One popup, one dropdown, one place for times. Not: one function for two things that only look alike |
| **YAGNI** | No interface with one implementation, no setting nobody asked for |

## Where things are

```text
Source/
├─ Base/ Platform/ Win/ Linux/ Renderer/ UI/      the layers below the program
├─ Common/     Paths Format Fuzzy Tr
├─ Formats/    Syntax Media AudioTags Convert Office Blp Zip
│  └─ Model/   Mesh Obj Stl Ply Gltf Fbx Blend BlendModifiers Usd UsdText Collada 3mf 3ds Model Draw
├─ Widgets/    Theme Metrics Icon Label Button Toggle Field Edit Dropdown Popup Dialog ScrollBar Progress Motion Toast Sheet
├─ Program/
│  ├─ Commands.txt  the commands, which each feature does in its <Feature>Commands.c
│  ├─ Core/      Jobs Commands Hotkeys CommandWidgets EditKeys Look Dragging Notify Storage Language Programs FileIcons
│  ├─ App/       State.h App Window Input RunCommands Drops WindowCommands
│  ├─ Browser/   the open folder: Listing Sort Filter Grouping Selection Navigation Tabs SettingsTab Panels Columns FolderViews Recents Measure Session
│  │             Layouts, what its commands do: SelectionCommands NavigationCommands TabCommands ViewCommands,
│  │             TakeListing, its views: ListView IconView MillerView TreeView Cells PanelView TabStrip TabSearch Toolbar Breadcrumbs TypesPopup StatusBar Zoom
│  │             LayoutViews Tooltips, with SplitView and DropZones, which put the panels in the window, and BrowserInput, the keys its boxes take
│  ├─ Sidebar/   Places Groups Drives FolderTree Keys Sidebar SidebarRow
│  ├─ Inspector/ Preview ReadPreview TakePreview Playback TextFile Usage, and a view for each kind: TextView HexView ImageView AudioView VideoView ModelView
│  │             PdfView FolderList UsageView, put together by Tools Details Inspector, and InspectorInput
│  ├─ GoTo/      Index IndexJobs Search Palette GoToView PaletteView
│  ├─ Files/     FileWork.h; FileCommands FileJobs Transfers Archives Undo Rename Moved Open Drag, and TransferCards Questions
│  ├─ Menus/     Menu MenuItems ContextMenu MenuPanel MenuEditor MenuInput
│  ├─ Settings/  Settings Options Themes Fonts Setup, and SettingsScreen SettingsRows ColorPicker HotkeyChips SettingsInput
│  ├─ Servers/   Servers Connect ServerFiles ServerViews ServerInput
│  ├─ Git/  Torrents/  Notices/  Updates/  Mcp/
│  ├─ Program.h     the program's name, and the list of every folder's header
│  └─ Sources.inc   the list of files, which Unity.c, the tests and Codegen share
├─ Tests/      a file for each folder above that has tests of its own; Tests.c, which runs them; World Fixture Window, the computer, the folder and the window they
│              are given; and Screens Jobs Commands, which go through all of the program
└─ Tools/
```

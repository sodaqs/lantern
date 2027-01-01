#pragma once

// What is done to files: copied, moved, renamed, deleted, packed, opened and dragged.

typedef struct Prog_JobInput Prog_JobInput;

// File operations that Undo reverses: a rename goes back, new items and copies go to the trash, and moved items return.
typedef enum Prog_UndoKind {
    Prog_UndoKind_Rename,
    Prog_UndoKind_Create,
    Prog_UndoKind_Copy,
    Prog_UndoKind_Move,
    Prog_UndoKind_Trash,  // `to` the items sent to the bin, which undoing takes back out
    Prog_UndoKind_Count,
} Prog_UndoKind;

// Items that were at `from` and are now at `to`; new items and copies have no `from`, and an empty `to` was skipped.
typedef struct Prog_Undo {
    enum8(Prog_UndoKind) kind;
    String *from;
    String *to;
    u64 count;
} Prog_Undo;

typedef struct Prog_ArrayUndo { ArrayHeader header; Prog_Undo *v; } Prog_ArrayUndo;

// ponytail: older steps are dropped past this, and their strings stay in undoArena until the stack empties.
#define Prog_MaxUndo 32

// What a Transfer does with archives instead of copying: packs `paths` into the new archive `name` in `path`, or takes the archive `paths[0]`
// out into `path` itself or into the new folder `name` there.
typedef enum Prog_TransferOp {
    Prog_TransferOp_None,
    Prog_TransferOp_Pack,
    Prog_TransferOp_ExtractHere,
    Prog_TransferOp_ExtractToFolder,
    Prog_TransferOp_CompressVideo,  // encodes the videos `paths` again, each beside itself as "<name> (compressed).mp4"
    Prog_TransferOp_Download,       // downloads the video at the web address `paths[0]` into `path` with yt-dlp
    Prog_TransferOp_Torrent,        // downloads the torrent file `paths[0]` beside itself with Aria2 Next, the files `name` chooses, as --select-file takes them, or all
    Prog_TransferOp_TorrentFetch,   // fetches the torrent `paths[0]`, a magnet link or a .torrent's web address, into `path` as a .torrent file
    Prog_TransferOp_AudioTags,      // writes the tags `name`, a "key\tvalue" line each, into the audio file `paths[0]`, and the picture `paths[1]` as its cover when given
    Prog_TransferOp_ExtractCover,   // saves the cover of the audio file `paths[0]` beside it
    Prog_TransferOp_ConvertAudio,   // converts the audio files `paths` to `audioFormat`, each into the folder `name` beside it
    Prog_TransferOp_Count,
} Prog_TransferOp;

// A copy or move on its way, shown with its progress; the job writes `progress` in place, so the slot stays put until the job is taken back.
typedef struct Prog_Transfer {
    P_Job *job;          // NULL for a free slot
    P_Progress progress;
    b32 move;
    b32 opening;         // a file taken out of an archive to open it, rather than a copy
    b32 server;          // `opening` one from a server
    b32 answerAll;       // the next answer about a taken name answers the rest too
    u64 started;         // quick ones finish before they would show
    u8 target[256];      // the target folder's name
    u32 targetLength;
    enum8(Prog_TransferOp) op;
    u64 sourceHash;      // a torrent's: the hash of its .torrent file's path, by which the inspector finds its download
    u64 targetHash;      // the hash of the target folder's path, whose panel shows the transfer's card
} Prog_Transfer;

#define Prog_MaxTransfers 4
// Torrents download in slots of their own after those, this many at once, and the rest wait in Torrents.conf's order.
#define Prog_TorrentsAtOnce 5
#define Prog_TransferSlots (Prog_MaxTransfers + Prog_TorrentsAtOnce)

// A copy or move's result: where each item went, for undoing it.
typedef struct Prog_Transferred {
    P_FileError error;  // first, as for the other file operations' results
    ArrayStr placed;
    u64 sizeBefore, sizeAfter;  // the compressed videos' bytes before and after
} Prog_Transferred;

typedef struct Prog_Created {
    P_FileError error;
    String name;
} Prog_Created;

// FileCommands.c
function Prog_Transfer *Prog__FileJobOp(Prog_State *state, Prog_JobKind kind, const String *paths, u64 count, String directory, b32 flag, String name, Prog_TransferOp op);
function String Prog__FreeName(Arena *arena, String directory, String stem, String extension);
function void Prog__FileJob(Prog_State *state, Prog_JobKind kind, const String *paths, u64 count, String directory, b32 flag, String name);
function ArrayStr Prog__OpenFolders(Prog_State *state, Arena *arena);
function void Prog__FileCommand(Prog_State *state, Prog_CommandKind kind);
function b32 Prog__RunsDropped(const Prog_Entry *entry);

// Transfers.c
function P_FileError Prog__Transfer(Arena *arena, const Prog_JobInput *input, ArrayStr *placed, const P_CancelToken *cancel);

// Archives.c
function String Prog_ArchiveListing(Arena *arena, const P_FileArray *items, b32 cut);
function P_DirectoryTotals Prog_ArchiveTotals(const P_FileArray *items);
function b32 Prog_PreviewsArchive(const Prog_State *state, const Prog_Entry *entry);
function b32 Prog__IsArchive(String path);
function b32 Prog_IsArchiveName(String name);
function b32 Prog_ArchiveSplit(String path, String *archive, String *inner);
function b32 Prog_InArchive(String path, String *archive, String *inner);
function String Prog__WatchedFolder(Prog_State *state);
function b32 Prog_ArchiveNested(String path);
function b32 Prog_ResolveArchive(Arena *arena, String path, String *archive, String *inner, const P_CancelToken *cancel);
function String Prog_ArchiveCopy(Arena *arena, String path, P_Progress *progress, const P_CancelToken *cancel);
function void Prog_AskArchivePassword(Prog_State *state, String archive);
function void Prog_ClosePassword(Prog_State *state);

// Undo.c
function void Prog_PushUndo(Prog_State *state, Prog_UndoKind kind, const String *from, const String *to, u64 count);
function void Prog_UndoLast(Prog_State *state);
function void Prog_RedoLast(Prog_State *state);
function void Prog__PushReversed(Prog_State *state, b32 redo, b32 overtaken, u64 at, Prog_UndoKind kind, const String *from, const String *to, u64 count);
function b32 Prog__SamePath(String a, String b);
function void Prog__ReverseLast(Prog_State *state, b32 redo);

// Rename.c
function void Prog_BeginRename(Prog_State *state, u64 row);
function void Prog__EndRename(Prog_State *state, b32 commit);
function void Prog__RenamePath(Prog_State *state, String path, String name);
function void Prog__RenameInsert(Prog_State *state, Prog_CommandKind kind);
function void Prog__RenameBox(Prog_State *state, UI_Size width, b32 icons, const Prog_Metrics *m);

// Moved.c
function void Prog__NoteFolders(Prog_State *state, String path, const Prog_Entry *entries, u64 count);
function String Prog__MovedPath(Arena *arena, String path, const String *from, const String *to, u64 count);
function void Prog__FollowMoved(Prog_State *state, const String *from, const String *to, u64 count);

// Open.c
function void Prog_OpenRow(Prog_State *state, u64 row);
function void Prog_OpenFile(Prog_State *state, String path);
function void Prog__Reveal(Prog_State *state, String folder, String item, b32 inspect);

// Drag.c
function void Prog_DragSelection(Prog_State *state);
function void Prog__OpenInTabs(Prog_State *state, u64 row);
function b32 Prog__Dragged(const Prog_State *state, String path);
function b32 Prog_InspectorSelection(const Prog_State *state, Arena *arena, String *text);

// TransferCards.c
function String Prog__TransferName(Arena *arena, P_Progress *progress);
function String Prog__Clock(Arena *arena, u64 milliseconds);
function Prog__CardStack Prog__Transfers(Prog_State *state, f32 sidebar, const Prog_Metrics *m);

// DropZones.c
function void Prog__DropZones(Prog_State *state, R_Rect panel, f32 top, const Prog_Metrics *m);

// Questions.c
function const Prog_TextEdit *Prog__SecretEdit(Prog_State *state, const Prog_TextEdit *typed);
function void Prog__PasswordBox(Prog_State *state, const Prog_Metrics *m);
function void Prog__DeleteConfirmation(Prog_State *state, const Prog_Metrics *m);

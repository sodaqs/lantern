#pragma once

// What is done to files: copied, moved, renamed, deleted, packed, opened and dragged.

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

// What a transfer is to do, for its worker.
typedef struct Prog_TransferInput {
    enum8(Prog_TransferOp) op;
    u8 archiveLevel;              // how hard what goes into an archive is compressed, 0 to 9
    u8 videoCodec, videoQuality;  // what a video is compressed to
    u8 audioFormat;               // what audio is converted to, a Prog_AudioFormats index
    b32 downloadAudio;            // a download is the sound alone
    b32 downloadPlaylist;         // a video's address in a playlist downloads the whole playlist
    b32 move;                     // rather than copied
    String *paths;                // what is copied, moved or made into something else
    u64 pathCount;
    String path;                  // the folder it goes into
    String name;                  // what `op` says
    String cache;                 // a torrent's: the cache folder, where how far it is is kept
    String focusedAtStart;        // the item focused as it started, by its path: what it made is selected in place of that one only if it is still focused
    P_Progress *progress;         // its slot's, or NULL without one
} Prog_TransferInput;

// A copy or move's result: where each item went, for undoing it.
typedef struct Prog_Transferred {
    P_FileError error;  // first, as for the other file operations' results
    ArrayStr placed;
    u64 sizeBefore, sizeAfter;  // the compressed videos' bytes before and after
} Prog_Transferred;

// What is done with files: dragged, renamed, moved and copied, undone, deleted and cut.
typedef struct Prog_FilesState {
    // The system's drag loop is modal, so a drag is requested during a frame and run between frames by Prog_DragSelection.
    b32 dragRequested;
    b32 dragging;
    // The paths of what Lantern's own drag carries, in draggedArena, which cannot be dropped into themselves wherever the drag goes.
    Arena draggedArena;
    String *draggedPaths;
    u64 draggedCount;
    // Inline rename of the entry named renameFrom.
    b32 renaming;
    u8 renameFrom[1024];
    u32 renameFromLength;
    Prog_TextEdit rename;
    R_Rect renameRect;        // last layout of the edit box
    Prog_Transfer transfers[Prog_TransferSlots];
    // File operations Undo can reverse, newest last, and the renames and moves it reversed, which Redo makes again until another operation.
    Arena undoArena;
    Prog_ArrayUndo undo;
    Arena redoArena;
    Prog_ArrayUndo redo;
    P_Job *undoJob;  // the step being reversed, until which Undo and Redo wait
    b32 undoJobRedo; // whether it is a Redo, kept here as the job's input is the worker's
    u32 undoMore;   // the presses that came meanwhile, of Redo when undoMoreRedo, which go on once it is done
    b32 undoMoreRedo;
    // A new step was made while undoJob ran, when the undo stack held undoOvertakenAt steps.
    b32 undoOvertaken;
    u64 undoOvertakenAt;
    // Permanent delete waits for this confirmation; the paths live in confirmArena.
    b32 confirmingDelete;
    b32 confirmEmptyTrash;    // the confirmation is for emptying the Recycle Bin or the Trash rather than for confirmPaths
    Arena confirmArena;
    String *confirmPaths;
    u64 confirmCount;
    // The box asking for an encrypted archive's password: the archive, the password typed and the dots shown for it, whether the last one
    // tried was wrong and one is being tried, and a hash of the archive the box was dismissed for last, which it does not ask for again.
    Arena passwordArena;
    String passwordArchive;
    Prog_TextEdit password, passwordShown;
    b8 passwordWrong, passwordTrying;
    u64 passwordDismissed;
    // The files cut to the clipboard, by their paths, dimmed in the lists until the clipboard is set again or they are pasted.
    Arena cutArena;
    struct { MapHeader header; struct { String key; b32 value; } *v; } cutPaths;
    u32 cutSequence;
} Prog_FilesState;

// FileCommands.c
function String Prog_FreeName(Arena *arena, String directory, String stem, String extension);
function ArrayStr Prog_OpenFolders(Prog_State *state, Arena *arena);
function void Prog_FileCommand(Prog_State *state, Prog_CommandKind kind);
function b32 Prog_RunsDropped(const Prog_Entry *entry);

// FileJobs.c
function void Prog_TrashPaths(Prog_State *state, String *paths, u64 count, String folder);
function void Prog_DeletePaths(Prog_State *state, String *paths, u64 count, String folder, b32 confirm);
function void Prog_EmptyTrash(Prog_State *state, String bin, b32 confirm);
function void Prog_RestorePaths(Prog_State *state, String *paths, u64 count, String bin);
function void Prog_AwaitLeftBin(Prog_State *state, String *paths, u64 count, String bin);
function void Prog_CreateItem(Prog_State *state, String folder, String name, b32 directory);
function void Prog_LinkPaths(Prog_State *state, String *paths, u64 count, String folder);

// Transfers.c
function b32 Prog_FilesSettle(Prog_State *state);
function P_FileError Prog_RunTransfer(Arena *arena, const Prog_TransferInput *input, ArrayStr *placed, const P_CancelToken *cancel);
function void Prog_FreeTransfer(Prog_State *state, const P_Job *job);
function void Prog_TransferPaths(Prog_State *state, const String *paths, u64 count, String directory, b32 move);
function Prog_Transfer *Prog_StartTransfer(Prog_State *state, Prog_TransferOp op, const String *paths, u64 count, String directory, String name);

// Archives.c
function String Prog_ArchiveListing(Arena *arena, const P_FileArray *items, b32 cut);
function P_DirectoryTotals Prog_ArchiveTotals(const P_FileArray *items);
function b32 Prog_PreviewsArchive(const Prog_State *state, const Prog_Entry *entry);
function b32 Prog_IsArchive(String path);
function b32 Prog_IsArchiveName(String name);
function b32 Prog_ArchiveSplit(String path, String *archive, String *inner);
function b32 Prog_InArchive(String path, String *archive, String *inner);
function String Prog_WatchedFolder(Prog_State *state);
function b32 Prog_ArchiveNested(String path);
function b32 Prog_ResolveArchive(Arena *arena, String path, String *archive, String *inner, const P_CancelToken *cancel);
function String Prog_ArchiveCopy(Arena *arena, String path, P_Progress *progress, const P_CancelToken *cancel);
function void Prog_AskArchivePassword(Prog_State *state, String archive);
function void Prog_ClosePassword(Prog_State *state);
function void Prog_TryArchivePassword(Prog_State *state);

// Undo.c
function void Prog_PushUndo(Prog_State *state, Prog_UndoKind kind, const String *from, const String *to, u64 count);
function void Prog_UndoLast(Prog_State *state);
function void Prog_RedoLast(Prog_State *state);
function b32 Prog_SamePath(String a, String b);

// Rename.c
function void Prog_BeginRename(Prog_State *state, u64 row);
function void Prog_EndRename(Prog_State *state, b32 commit);
function void Prog_RenamePath(Prog_State *state, String path, String name);
function void Prog_RenameInsert(Prog_State *state, Prog_CommandKind kind);
function void Prog_RenameBox(Prog_State *state, UI_Size width, b32 icons, const Prog_Metrics *m);

// Moved.c
function void Prog_NoteFolders(Prog_State *state, String path, const Prog_Entry *entries, u64 count);
function String Prog_MovedPath(Arena *arena, String path, const String *from, const String *to, u64 count);
function void Prog_FollowMoved(Prog_State *state, const String *from, const String *to, u64 count);

// Open.c
function void Prog_OpenRow(Prog_State *state, u64 row);
function void Prog_OpenFile(Prog_State *state, String path);
function void Prog_OpenInExplorer(Prog_State *state, String folder);
function void Prog_ShowTarget(Prog_State *state, String path, b32 inTab);
function void Prog_Reveal(Prog_State *state, String folder, String item, b32 inspect);

// Drag.c
function void Prog_DragSelection(Prog_State *state);
function void Prog_OpenInTabs(Prog_State *state, u64 row);
function b32 Prog_Dragged(const Prog_State *state, String path);
function b32 Prog_InspectorSelection(const Prog_State *state, Arena *arena, String *text);

// TransferCards.c
function String Prog_TransferName(Arena *arena, P_Progress *progress);
function String Prog_Clock(Arena *arena, u64 milliseconds);
function Prog_CardStack Prog_Transfers(Prog_State *state, f32 sidebar, const Prog_Metrics *m);

// DropZones.c
function void Prog_DropZones(Prog_State *state, R_Rect panel, f32 top, const Prog_Metrics *m);

// Questions.c
function const Prog_TextEdit *Prog_SecretEdit(Prog_State *state, const Prog_TextEdit *typed);
function void Prog_PasswordBox(Prog_State *state, const Prog_Metrics *m);
function void Prog_DeleteConfirmation(Prog_State *state, const Prog_Metrics *m);

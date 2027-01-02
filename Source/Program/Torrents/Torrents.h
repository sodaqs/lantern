#pragma once

// Torrents and downloads by web address.

// A torrent's file: its path inside the torrent's folder, its size, and whether it is padding that lines the next file up with the pieces,
// which the inspector leaves out and nothing downloads.
typedef struct Prog_TorrentFile {
    String path;
    u64 size;
    b32 pad;
} Prog_TorrentFile;

// What a .torrent holds: its name and size, and its files in the order Aria2 Next numbers them from 1; one of a single file, which its name names,
// downloads as that file rather than into a folder of its name.
typedef struct Prog_TorrentInfo {
    String name;
    u64 size;
    Prog_TorrentFile *files;
    u32 fileCount;
    b32 single;
} Prog_TorrentInfo;

// The file in a download's state that says the files it writes are its own: none of them was there before it began.
#define Prog__TorrentMark "Own"

// The torrent downloads.
typedef struct Prog_TorrentsState {
    // The torrent downloads under way, running or waiting for a slot, and those a quit left, which the next run starts again, in the order they
    // start: "<.torrent path>\t<files chosen>" a line, from Torrents.conf.
    Arena arena;
    ArrayStr v;
    P_Job *progressJob;  // the read of how far the files of the torrent an inspector shows are, and when the last one started
    u64 progressAt;
} Prog_TorrentsState;

// The .torrent each tab's inspector shows: its files, in the preview's arena, and those unticked, which its download leaves out.
typedef struct Prog_TorrentTab {
    Prog_TorrentInfo info;
    b8 *skip;
    u64 *done;  // each file's bytes downloaded, NULL until known
    b32 read;   // asked for once already
} Prog_TorrentTab;

// TorrentFile.c

// Removes what a torrent's download stopped short left in `folder`: the files it was writing, and the folders that held them once they are
// empty, with what the folder `cache` keeps of it. Files that were there before the download began stay, and so do those of a finished one.
function void Prog_DiscardTorrent(Arena *arena, String cache, String source, String folder);
// The folder in `cache` where Aria2 Next keeps how far the download of `source`, a .torrent's path, is, and the file there that says which
// pieces it has; there while the download is under way or stopped short, and empty without a cache folder.
function String Prog_TorrentState(Arena *arena, String cache, String source);
function String Prog_TorrentResume(Arena *arena, String cache, String source);
// Removes what `cache` keeps of downloads given up a month ago or more, those of the .torrents `sources` aside.
function void Prog_TidyTorrents(Arena *arena, String cache, const String *sources, u64 count);
// Where the torrent's file downloads to in `folder`, by the names Aria2 Next gives it and its folders.
function String Prog_TorrentFilePath(Arena *arena, const Prog_TorrentInfo *info, String folder, u32 file);
function b32 Prog_ReadTorrent(Arena *arena, String bytes, Prog_TorrentInfo *info);
function String Prog_TorrentSelection(Arena *arena, const Prog_TorrentInfo *info, const b8 *skip);
function void Prog_TorrentSkip(String selection, const Prog_TorrentInfo *info, b8 *skip);
// Each file's bytes downloaded, by what Aria2 Next keeps of a torrent's download, `resume`; false for bytes that are not that, or are of a
// torrent whose files are not the `count` files `sizes` long. A piece under way counts once it is whole.
function b32 Prog_TorrentResumeDone(String resume, const u64 *sizes, u64 count, u64 *done);
function String Prog__BencodeString(String b, u64 at);
function u64 Prog__BencodeEnd(String b, u64 at, u32 depth);
function u64 Prog__BencodeFind(String b, u64 at, String key);
function String Prog__TorrentPartName(Arena *arena, String part);
function String Prog__TorrentId(Arena *arena, String source);
function String Prog__MakeTorrentState(Arena *arena, String cache, String source);
function void Prog__DropTorrentState(Arena *arena, String cache, String source, String folder);

// Download.c
function b32 Prog_IsWebUrl(String text);
function b32 Prog_IsMagnet(String text);
function b32 Prog_IsTorrent(String text);
function P_FileError Prog_DownloadTorrent(Arena *arena, String cache, String source, String folder, String selection, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed);
function P_FileError Prog_FetchTorrent(Arena *arena, String cache, String source, String folder, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed);
function P_FileError Prog_DownloadUrl(Arena *arena, String url, String folder, b32 audio, b32 playlist, P_Progress *progress, const P_CancelToken *cancel, ArrayStr *placed);

// Torrents.c
function void Prog_DownloadTorrentFile(Prog_State *state, String path);
function void Prog_ResumeTorrents(Prog_State *state);
function void Prog_TorrentOver(Prog_State *state, String path);
function void Prog_TorrentDone(Prog_State *state, String path, String selection, b32 finished);
function u32 Prog_TorrentSlot(const Prog_State *state, String path);
function u64 Prog_TorrentWaiting(const Prog_State *state, String path);
function void Prog_NoteTorrent(Prog_State *state, String path, String selection, b32 keep);
function b32 Prog_TorrentWhole(String path, String selection);
function void Prog_TorrentsTick(Prog_State *state);
function void Prog_TakeTorrent(Prog_State *state, Arena *arena, String path, const Prog_TorrentInfo *torrent);
function void Prog_ForgetTorrent(Prog_State *state);

// TorrentView.c
function void Prog_InspectorTorrent(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m);

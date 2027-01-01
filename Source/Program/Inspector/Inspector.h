#pragma once

// The inspector: what it shows of each kind of item.

// What the inspector works out of a line of text by going through all of it: the kind of each byte's token, the bytes its filter marks, and where
// each of its rows starts once wrapped. NULL for what is not wanted.
typedef struct Prog_LineLook {
    u8 *tokens, *matched;
    u32 *starts;
    u32 rows;
} Prog_LineLook;

// A line this long, as all of a minified script is, keeps its look from one frame to the next. Two of them can be partly in sight in an inspector.
#define Prog_LongLineBytes 8192
#define Prog_LongLines 4
typedef struct Prog_LongLine {
    Arena arena;
    Prog_LineLook look;
    // What it was made of.
    const char *text;
    u64 length;
    u32 textVersion, filterVersion, columns;
    b8 finding, plain;
    u64 wrapAt;  // where the rows' starts are in the arena, after the rest, as they alone are worked out again for another width
    u64 drawn, unseen;  // the frame it was last drawn in, and when it was first found not drawn any more, 0 while it is
} Prog_LongLine;

// A folder's disk usage, which the inspector's usage view shows: the folders below it by size, the largest files in each one, and the kinds of file by extension. Each folder keeps its Prog_UsageKeptFiles largest files by name; the rest count together as its smaller files.
#define Prog_UsageKeptFiles 32
typedef struct Prog_UsageFolder {
    String name;          // the root's is its whole path
    u32 parent;           // UINT32_MAX for the root, the first folder
    u32 firstChild;       // its largest folder, UINT32_MAX for none; the others follow by nextSibling, largest first
    u32 nextSibling;
    u32 firstFile;        // its largest files, fileCount of them in Prog_Usage.files, largest first
    u32 fileCount;
    u64 restFiles;        // its files too small to keep one by one, and their bytes
    u64 restBytes;
    u64 bytes;            // everything below it, at any depth
    u64 files, folders;
    i64 modified;         // the newest change below it
    b8 hidden, system;
    b8 unreadable;        // its listing failed, as without the rights to read it
} Prog_UsageFolder;
typedef struct Prog_UsageFile {
    String name;
    u64 bytes;
    u32 type;  // in Prog_Usage.types
} Prog_UsageFile;
// Files by extension, lowercase and without its dot; an empty one is the files without one. `name` is the system's name of the type.
typedef struct Prog_UsageType {
    String extension;
    String name;
    u64 bytes;
    u64 files;
} Prog_UsageType;
typedef struct Prog_Usage {
    Arena arena;  // holds everything here once it is taken from its job
    String path;
    Prog_UsageFolder *folders;
    u32 folderCount;
    Prog_UsageFile *files;
    u32 fileCount;
    Prog_UsageType *types;  // largest first
    u32 typeCount;
    u64 microseconds;  // how long the scan took
} Prog_Usage;
// What a scan has found so far, read while it runs.
typedef struct Prog_UsageProgress {
    atomic_uint_fast64_t folders, files, bytes;
} Prog_UsageProgress;
typedef struct Prog_UsageInput {
    String path;
    Prog_UsageProgress found;
} Prog_UsageInput;
// A treemap's cell: a folder's frame, which its contents are drawn over, a file, or a folder's files too small to show or a folder too small to go into, which have no file (UINT32_MAX). `type` colors a file, UINT32_MAX for none.
typedef struct Prog_UsageCell {
    R_Rect rect;
    u32 folder;
    u32 file;
    u32 type;
    b8 frame;
    b8 rest;  // a folder's smaller files, rather than a folder too small to go into
} Prog_UsageCell;

// A video playing in the inspector: the frames ffmpeg decodes ahead into a ring of Prog_VideoRing, each `width` by `height` in RGBA, `fps`
// a second from `start` milliseconds in, which the window takes as their time comes and the decoding waits for room in. The job writes and
// counts `written`, the window counts `taken`; `filled` is how much of the frame being written has come.
enum { Prog_VideoRing = 6 };
typedef struct Prog_VideoFrames {
    i32 width, height;
    f64 fps;
    u64 start;
    u8 *pixels;
    u64 filled;
    atomic_uint_fast64_t written, taken;
    atomic_uint ended;  // ffmpeg is done, and the frames in the ring are the last
} Prog_VideoFrames;

// The small pictures over a video's bar, which show what is where in it: Prog_StripTiles along it, each from the middle of its share of the video,
// its longer side Prog_StripSide pixels. Each comes from the keyframe before its time first, many of which ffmpeg reads in a second however long
// the video is, but which can be ten seconds early; and where that is more than the share is long, from its very time once the pointer comes to it.
#define Prog_StripTiles 100
#define Prog_StripColumns 10
#define Prog_StripSide 240
#define Prog_StripBatch 16
// A share this long, in seconds, is as far as keyframes are from one another, and so many seconds of a video are read at the pointer at once.
#define Prog_StripKeyframeSeconds 10.0
#define Prog_StripSpanSeconds 4.0
typedef enum Prog_StripTile {
    Prog_StripTile_None,
    Prog_StripTile_Unkeyed,  // no keyframe of it is found, as in a recording without an index, so that only its very time can be read
    Prog_StripTile_Near,     // from the keyframe before its time
    Prog_StripTile_Exact,    // as good as it gets
    Prog_StripTile_Missing,  // ffmpeg gave none
} Prog_StripTile;

// Some of them read at once: `count` of them, by their places, in the order of the pictures in `pixels`, each `width` by `height` in RGBA; exact ones
// one after another along the video, `seconds` long from `start`, as its times count. As a result, as many as came.
typedef struct Prog_VideoTiles {
    i32 width, height;
    f64 start, seconds;
    b32 exact;
    u32 count;
    u8 tiles[Prog_StripBatch];
    u32 *pixels;
} Prog_VideoTiles;

// Those of the video last pointed at in the inspector, by the hash of its path, in one texture, Prog_StripColumns in a row; let go of once that
// video is no longer shown. `coarse` and `exact` read on, `exact` the `exactCount` from `exactFrom`, around `at`, where the pointer has been
// since `atSince`; `frame` is the last that drew its bar.
typedef struct Prog_VideoStrip {
    u64 hash, frame;
    R_TextureHandle texture;
    i32 width, height;
    u8 states[Prog_StripTiles];  // Prog_StripTile
    P_Job *coarse, *exact;
    u32 exactFrom, exactCount, at;
    u64 atSince;
} Prog_VideoStrip;

// What the preview pane shows of a file: a picture of Prog_PreviewSize squared, or the start of its text.
#define Prog_PreviewSize 512

#define Prog_PreviewBytes (1 << 20)
// A text file is held whole up to Prog_TextWindow; a bigger one shows that much of itself at a time, its window, which moves along as the
// view does, and its lines are counted once in steps of Prog_TextStep for the numbers and the scroll bar of the whole file.
#define Prog_TextWindow (16 << 20)

#define Prog_TextStep (1 << 20)

// A big text file's lines in steps of Prog_TextStep bytes: where the first line starting in each step starts, its number, and what the
// highlighter is inside of there, for `count` steps, and the file's `lines`.
typedef struct Prog_TextIndex {
    u64 *offsets, *numbers;
    u8 *states;
    u64 count, lines;
    b32 done;
} Prog_TextIndex;

// Lines of text, `count` of them, each starting at its place in `lines` and the last ending at `lines[count]`, with what the highlighter is
// inside of at each start. A big file's lines its filter keeps, found through the whole file, have their numbers in it, from 0; those for
// the filter's version `version`, all of them unless `cut`, when they would have been more than a window holds.
typedef struct Prog_FoundLines {
    String text;
    u32 *lines;
    u8 *states;
    u64 *numbers;
    u32 count, version;
    b32 cut, done;
} Prog_FoundLines;
// The largest file inside an archive that is taken out to be previewed.
#define Prog_ArchivePreviewBytes (UINT64_C(256) << 20)
// And the largest file on a server the inspector brings down by itself; a larger one shows its size and a button that does.
#define Prog_ServerPreviewBytes (UINT64_C(10) << 20)
// A file shown as hex is read a page at a time as its rows come into sight, into Prog_HexSlots pages kept at once. The view holds up to
// Prog_HexRows rows of it at a time, which is as far as the precision of its float scroll offset goes, and moves them along as it scrolls.
// Up to Prog_HexCopyBytes of it are copied as hex.
#define Prog_HexPageBytes (1 << 20)
#define Prog_HexRows (1 << 20)
#define Prog_HexSlots 32
#define Prog_HexCopyBytes (4 << 20)
// The inspector's text size in points, unless changed.
#define Prog_InspectorFontSize 10
#define Prog_InspectorFontMin 8
#define Prog_InspectorFontMax 16

// A picture is the file's own at up to Prog_PreviewImageSide on its longer side when it is an image,
// else the system's thumbnail of Prog_PreviewSize squared.
#define Prog_PreviewImageSide 4096
// Before a file of this many bytes or more, a rough copy of its picture shows, of about this side where it can be chosen, as fills an inspector.
#define Prog_DraftBytes (UINT64_C(512) << 10)
#define Prog_DraftSide 900
// An SVG is drawn this large on its longer side, which fitting the view may enlarge it to, whatever its own size.
#define Prog_PreviewSvgSide 2048
// An audio file's cover is drawn at up to this on its longer side, for the inspector's square beside its name.
#define Prog_CoverSide 512

// The fields typed in for audio: the tags of the file shown (1 to Prog_AudioTagCount), the folder converted audio goes into, and the tags
// of several files at once, from Prog_TagFieldBulk on.
#define Prog_TagFieldFolder (Prog_AudioTagCount + 1)
#define Prog_TagFieldBulk (Prog_AudioTagCount + 2)

typedef struct Prog_Preview {
    u32 *pixels;
    i32 width, height;              // of pixels
    i32 sourceWidth, sourceHeight;  // the image's own size, for an image
    b32 image;
    String text;
    b32 hex;                        // the text is the first page of a file that is neither text nor a picture, shown as hex
    b32 archive;                    // the text lists what an archive holds
    b32 document;                   // the text is a Word document's, whose prose wraps
    // An archive the inspector's panel lists: all it holds, not complete when there was more than was counted.
    P_DirectoryTotals archiveTotals;
    b32 archiveCounted;
    u32 pdfPages;                   // a PDF's pages, with each one's width and height in points
    f32 *pdfSizes;
    Prog_ModelShape model;          // a 3D model's mesh, when it has indices
    String media;                   // an audio or video file's details from ffprobe, a "label\tvalue" line each
    f64 seconds;                    // and its length
    f64 fps, start;                 // and a video's frames a second, and where its times start
    Prog_AudioTags tags;            // an audio file's tags
    u32 *coverPixels;               // and its cover's picture
    i32 coverWidth, coverHeight;
    Prog_TorrentInfo torrent;       // a .torrent's files; none for any other file
    b32 offered;                    // a server's file too large to bring down unasked, which the inspector has a button for
    String copy;                    // where a server's file is on disk
    u32 links;                      // the file's names in its file system, more than 1 for a hard link; 0 for a folder or unknown
    // The text's lines, where each starts and one past its end, and with its syntax what each starts inside of; `windowed` when the text
    // is the start of a file too big to hold, read from `readPath`, its copy taken out when it is inside an archive.
    u32 *lines;
    u8 *lineStates;
    u32 lineCount;
    u8 syntax;
    b32 windowed;
    String readPath;
} Prog_Preview;

// What an item is read with for the inspector.
typedef struct Prog_PreviewInput {
    String path;
    u64 size;              // the file's
    b32 folder;
    b32 archive;           // an archive the inspector's panel lists, which the job counts
    b32 hex;               // the file's bytes, whatever it holds
    b32 again;             // the item shown already, which changed; the view stays where it is
    b32 whole;             // a server's file is brought down whatever its size
    P_Progress *progress;  // of a file inside an archive as it is taken out, or of one on a server as it comes down, which the inspector shows
} Prog_PreviewInput;

// Pages of a PDF read at most, and drawn ones kept at once, each in a texture of its own.
#define Prog_MaxPdfPages 5000
#define Prog_PdfDrawn 6

// A page of the inspector's PDF drawn `width` pixels wide; a {0} texture for a free slot.
typedef struct Prog_PdfPage {
    u32 page;
    i32 width, height;
    R_TextureHandle texture;
    u64 used;  // the last frame it was in sight, the least recent of which a new page replaces
} Prog_PdfPage;

// How the inspector sizes an image: shrunk to fit its view, at its own size, or at a scale set with the zoom commands.
typedef enum Prog_ImageScale {
    Prog_ImageScale_Fit,
    Prog_ImageScale_Original,
    Prog_ImageScale_Custom,
    Prog_ImageScale_Count,
} Prog_ImageScale;

// What a sidebar item's tip shows of its folder.
typedef struct Prog_Inspected {
    P_DirectoryTotals totals;
    i64 created;
} Prog_Inspected;

// A 3D model a tab's inspector shows, turned by dragging and zoomed by the wheel: its mesh on the GPU, its parts and its pictures' textures,
// in previewArena, its bounds, whether the file's Z was up, the view's turn about the up axis and tip toward the view in radians and its
// zoom, the rotation as last drawn, which the axes in its corner follow, and the texture it is drawn into, redrawn as the view or its size
// changes.
typedef struct Prog_ModelView {
    R_MeshHandle mesh;
    R_MeshPart *parts;
    u32 partCount;
    // The see-through parts' triangles, in the parts' order, and each one's middle, put in order from the farthest each time it is drawn.
    u32 *seeIndices;
    f32 *seeMiddles;
    u64 seeTriangles;
    R_TextureHandle *images;
    u32 imageCount;
    f32 center[3], radius;
    b32 zUp;
    f32 turn[3][3];
    f32 yaw, pitch, zoom;                 // the turn and zoom asked for
    f32 shownYaw, shownPitch, shownZoom;  // and those shown, easing to them
    UI_Vec2 dragFrom;
    R_TextureHandle texture;
    i32 textureWidth, textureHeight;
    f32 drawn[3];
    b32 stale;
    Arena arena;  // the parts, the pictures and the see-through triangles, which stay with the mesh while the next file is read
} Prog_ModelView;

// A PDF a tab's inspector scrolls through: its pages' sizes in points, in previewArena, the pages in sight drawn the view's width wide, and
// the page on its way, one at a time.
typedef struct Prog_PdfView {
    u32 pageCount;
    f32 *sizes;
    Prog_PdfPage drawn[Prog_PdfDrawn];
    P_Job *job;
} Prog_PdfView;

// The inspector each tab has of its own, beside its list while shown, previewing its focused item, so that tabs of one panel and other panels
// each keep theirs:
//   previewShown: open; previewPath: the item shown or on its way, loaded by previewJob into previewArena; previewText, previewTexture: what it is
//   previewPicture: the texture holds previewPath's picture, previewTextureWidth by previewTextureHeight; previewImage: it is an
//     image file's own, previewImageWidth by previewImageHeight; previewDraft: only a rough copy of it so far, with previewJob reading it whole;
//     previewFolder: a folder, which the inspector's panel lists
//   previewHeld: the bytes its picture and model take, which go once it has been out of sight a while, since previewUnseen, and previewDropped
//     has them read again as it shows (Prog_DropUnseen)
//   previewHex: the file shows as hex from hexPages, its pages kept, NULL for the rest, hexPageCount of them out of hexSize bytes, each in
//     one of the hexSlots, which hold the pages hexSlotPage says, in previewArena; hexPageJob the page on its way, one at a time; hexBase the
//     byte the view's rows start from; previewAnchor to previewCaret the bytes selected, from the one pressed, hexPress; hexFindJob a find
//     on its way, and hexJumpTo the place it found, which the view goes to
//   previewArchive: previewText lists an archive's contents; previewArchiveTotals, once previewArchiveCounted, what the inspector's panel lists of
//     one; previewStamp: its size and modified time as counted, or a file's as read, so that a change counts or reads it again
//   previewDocument: previewText is a Word document's, which wraps unless documentUnwrapped; previewSubmitted: when the job started, so that a quick
//     one shows no progress; previewTook: how long it then took, which a file that keeps changing is read again by
//   imageScaleMode, imageScale (for Custom), imageFit (the scale Fit last showed, where the zoom commands start from and stop going down),
//     imagePan (of the image's center from the view's, in pixels) and imageDragFrom: the image view
//   previewLines: where each line of previewText starts, and one past its end; previewSyntax, previewLineStates: its code coloring, what each line
//     starts inside of; previewRows: the first wrapped row of each line, and the total, at previewRowColumns characters across
//   previewAnchor to previewCaret: the text selected, as offsets into previewText, previewClicks those of the press that made it, previewTextFocus
//     pressed on last, so that Select All selects it; inspectorTextRect: the text view's last layout, a press outside which drops the selection
//   previewOffered: a server's file too large to bring down unasked, which a button does; previewCopy: where one brought down is
//   inspectorResetScroll: a new file starts at its top
//   torrent, torrentSkip: a .torrent's files, in previewArena, and those unticked, which its download leaves out; torrentDone: each file's bytes
//     downloaded, NULL until known, torrentRead: asked for once already
//   inspectorFilter, inspectorFiltering: the text view's filter, with the keyboard in its box, which keeps previewKept, previewKeptCount lines,
//     picked for its version previewKeptVersion
//   inspectorFind: the box finds instead, keeping every line; findMatches, findCount: where its matches start, found with the lines kept; findPick: the first match from the selection on is selected once they are found; findSteps: the matches Enter and Shift+Enter went on and back since, taken once they are; findJump: the view scrolls to it
//   previewWindowed: previewText is the window of a text file too big to hold, previewSize bytes, read from textReadPath: its bytes from
//     previewOffset, the lines from previewFirstLine, in textWindowArena; textWindowJob reads the next window, from textWindowFrom, the line textWindowLine, which starts inside textWindowOpen, asked for again with textWindowAgain as the tab shows after a switch stopped it, and
//     with textKeepTop, once it is in place, the same line stays at the top, or with textJump it starts at its top, gone to from the scroll
//     bar; textIndex, from textIndexJob, in textIndexArena, counts the whole file's lines; textTopLine and
//     textTopPart: the line at the view's top and how far into it, which a new window keeps there, its rows wrapped or not
//   textFind: the lines the filter keeps out of the whole of a big file, from textFindJob, asked for the filter's version textFindAsked, in
//     textFindArena; textFound: they show in place of the window, kept meanwhile in textSaved and textSavedScroll, and previewNumbers is
//     their lines' numbers
#define Prog_PreviewFields(X) \
    X(b32, inspectorDetails) X(b32, previewShown) X(Arena, previewArena) X(String, previewPath) X(P_Job *, previewJob) X(String, previewText) X(String, previewMedia) X(f64, previewSeconds) X(f64, previewStart) X(f64, previewFps) X(R_TextureHandle, previewTexture) \
    X(Prog_AudioTags, previewTags) X(R_TextureHandle, previewCover) \
    X(Prog_ModelView, model) X(Prog_PdfView, pdf) \
    X(b32, previewPicture) X(i32, previewTextureWidth) X(i32, previewTextureHeight) X(b32, previewImage) X(b32, previewDraft) X(b32, previewWaveform) X(b32, previewVector) X(i32, previewImageWidth) X(i32, previewImageHeight) X(u32, previewLinks) \
    X(b32, previewOffered) X(String, previewCopy) \
    X(u64, previewHeld) X(u64, previewUnseen) X(b32, previewDropped) \
    X(b32, previewFolder) X(b32, previewHex) X(u64, hexSize) X(u8 **, hexPages) X(u64, hexPageCount) X(P_Job *, hexPageJob) \
    X(u8 **, hexSlots) X(u64 *, hexSlotPage) X(u64, hexBase) X(u64, hexPress) X(P_Job *, hexFindJob) X(b32, hexFindAgain) X(u64, hexJumpTo) \
    X(b32, previewArchive) X(b32, previewDocument) X(P_DirectoryTotals, previewArchiveTotals) X(b32, previewArchiveCounted) X(u64, previewStamp) \
    X(u64, previewSubmitted) X(u64, previewTook) \
    X(enum8(Prog_ImageScale), imageScaleMode) X(f32, imageScale) X(f32, imageFit) X(UI_Vec2, imagePan) X(UI_Vec2, imageDragFrom) \
    X(u32 *, previewLines) X(enum8(Prog_Syntax), previewSyntax) X(u8 *, previewLineStates) X(u32, previewLineCount) X(u32 *, previewRows) \
    X(u32, previewRowColumns) X(u64, previewAnchor) X(u64, previewCaret) X(u32, previewClicks) X(b32, previewTextFocus) X(R_Rect, inspectorTextRect) X(R_Rect, inspectorFilterRect) \
    X(b32, inspectorResetScroll) X(Prog_TextEdit, inspectorFilter) X(b32, inspectorFiltering) X(u32 *, previewKept) X(u32, previewKeptCount) \
    X(u32, previewKeptVersion) X(b32, inspectorFind) X(u64 *, findMatches) X(u32, findCount) X(b32, findPick) X(b32, findJump) X(i32, findSteps) X(Prog_TorrentInfo, torrent) X(b8 *, torrentSkip) X(u64 *, torrentDone) X(b32, torrentRead) \
    X(b32, previewWindowed) X(u64, previewSize) X(u64, previewOffset) X(u64, previewFirstLine) X(String, textReadPath) X(Arena, textWindowArena) \
    X(P_Job *, textWindowJob) X(u64, textWindowFrom) X(u64, textWindowLine) X(u8, textWindowOpen) X(b32, textWindowAgain) X(b32, textKeepTop) X(b32, textJump) X(Prog_TextIndex, textIndex) X(P_Job *, textIndexJob) X(Arena, textIndexArena) \
    X(u64, textTopLine) X(f32, textTopPart) X(Prog_FoundLines, textFind) X(P_Job *, textFindJob) X(u32, textFindAsked) X(Arena, textFindArena) X(b32, textFound) \
    X(Prog_FoundLines, textSaved) X(f32, textSavedScroll) X(u64 *, previewNumbers)

// The most an emptied arena keeps for the next contents, past which its memory goes back (ArenaReset).
#define Prog_IdleArenaBytes (UINT64_C(1) << 20)

// Preview.c
function void Prog_InspectorSettle(Prog_State *state);
function void Prog_InspectFolder(Prog_State *state, String path);
function void Prog_DropModel(Prog_ModelView *model);
function void Prog_ReleaseTextWindow(Arena *window, Arena *index, Arena *find, P_Job *windowJob, P_Job *indexJob, P_Job *findJob);
function void Prog_ReleasePreview(Arena *arena, R_TextureHandle texture, R_TextureHandle cover, Prog_ModelView *model, Prog_PdfView *pdf, P_Job *job, P_Job *hexJob);
function void Prog__KeepPdfPage(Prog_State *state, u32 page, P_Image image);
function void Prog__KeepPicture(Prog_State *state, const Prog_Preview *preview);
function b32 Prog_PreviewComing(const Prog_State *state);
function void Prog_ClearPreview(Prog_State *state, String path);
function void Prog_UpdatePreview(Prog_State *state);
function void Prog_DropUnseen(Prog_State *state);
function f32 Prog__FittedScale(const Prog_State *state, f32 fit);
function void Prog_ScaleImage(Prog_State *state, b32 up);

// ReadPreview.c
function void Prog__DraftRun(P_Job *job);
function void Prog__PreviewRun(P_Job *job);

// TakePreview.c
function void Prog_SubmitPreviewJob(Prog_State *state, String path, b32 folder, b32 archive, u64 size, b32 again, b32 draft, b32 whole);

// TextFile.c
function b32 Prog_LooksLikeText(String start);
function void Prog_RequestTextIndex(Prog_State *state);
function void Prog_RequestTextFind(Prog_State *state);
function void Prog_ShowTextWindow(Prog_State *state);
function void Prog__ReadTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump);
function void Prog_RequestTextWindow(Prog_State *state, u64 offset, u64 line, u8 open, b32 jump);

// Playback.c
function b32 Prog_PlayVideo(Arena *arena, String path, Prog_VideoFrames *video, const P_CancelToken *cancel);
function b32 Prog_ReadVideoTiles(Arena *arena, String path, Prog_VideoTiles *tiles, const P_CancelToken *cancel);
function u32 Prog_StripNear(const u8 *states, u8 *tiles);
function u32 Prog_StripExact(const u8 *states, u32 at, f64 share, u8 *tiles);
function u32 Prog_StripShown(const u8 *states, u32 at, f64 share);
function b32 Prog_PlayAudio(Arena *arena, String path, u64 start, const atomic_uint *volume, const atomic_bool *held, P_Progress *progress, P_CancelToken *cancel);
function String Prog_AudioFolder(u32 format, String folder);
function u64 Prog_SeekTarget(u64 at, u64 length, b32 back);
function b32 Prog_NoteHash(u64 *seen, u64 *count, u64 hash);

// Usage.c
function b32 Prog_ScanUsage(Arena *arena, String path, Prog_UsageProgress *progress, const P_CancelToken *cancel, Prog_Usage *usage);
function void Prog_RequestUsage(Prog_State *state, String path, b32 again);
function u32 Prog_UsageLayout(Arena *arena, const Prog_Usage *usage, u32 root, R_Rect rect, Prog_UsageCell **cells);
function u32 Prog_UsageRemove(Prog_Usage *usage, String path);
function String Prog_UsageFolderPath(Arena *arena, const Prog_Usage *usage, u32 index);

// Tools.c
function void Prog__ToolbarRowButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, u64 row, String tip, const Prog_Metrics *m);
function b32 Prog__HasFfmpeg(Prog_State *state);
function void Prog__InspectorTools(Prog_State *state, const Prog_Entry *entry, f32 tight, b32 footer, f32 room, const Prog_Metrics *m);

// Details.c
function void Prog__PermissionChips(Prog_State *state, const Prog_Entry *entry, f32 height, const Prog_Metrics *m);
function void Prog__ConvertLine(Prog_State *state, f32 room, f32 height, const Prog_Metrics *m);
function void Prog__InspectorDetails(Prog_State *state, const Prog_Entry *entry, f32 paneWidth, f32 paneHeight, f32 under, const Prog_Metrics *m);
function String Prog__FactsLine(Prog_State *state, const Prog_Entry *entry);
function void Prog__InspectorFacts(Prog_State *state, const Prog_Entry *entry, const Prog_Metrics *m);

// TextView.c
function void Prog__InspectorText(Prog_State *state, const Prog_Metrics *m);

// HexView.c
function void Prog__KeepHexPage(Prog_State *state, u64 page, String bytes);
function void Prog_FindHex(Prog_State *state);
function b32 Prog__WholeScrollBar(UI_Block *view, f32 share, f32 visible, String name, f32 *target, const Prog_Metrics *m);
function void Prog__InspectorHex(Prog_State *state, const Prog_Metrics *m);

// ImageView.c
function void Prog__InspectorImage(Prog_State *state, const Prog_Metrics *m);

// AudioView.c
function void Prog_EndTagEdit(Prog_State *state, b32 keep);
function void Prog_SetCover(Prog_State *state, const String *paths, u64 count, String picture);
function void Prog_TagsSaved(Prog_State *state, const String *paths, u64 count, String changes, b32 failed);
function void Prog_PickCover(Prog_State *state, const String *paths, u64 count);
function u32 Prog_InspectorConvertFormat(const Prog_State *state);
function b32 Prog_TagFieldLocked(const Prog_State *state, u32 field);
function void Prog_UpdateBulk(Prog_State *state);
function void Prog__InspectorCover(Prog_State *state, R_TextureHandle texture, b32 shared, f32 side, const Prog_Metrics *m);

// VideoView.c
function u64 Prog_VideoClock(Prog_State *state, u64 now);
function void Prog_InspectorTick(Prog_State *state);
function void Prog_ShowVideoFrame(Prog_State *state, const Prog_VideoFrames *video, const u8 *pixels, u64 hash);
function u64 Prog_VideoDue(const Prog_VideoFrames *video, u64 taken, u64 written, u64 clock);
function u64 Prog_VideoNext(const Prog_VideoFrames *video, u64 taken, u64 written, u64 clock, u64 now);
function void Prog_StopPlayer(Prog_State *state);
function void Prog_DropStrip(Prog_State *state);
function void Prog_StartPlayer(Prog_State *state, String path, u64 start);
function void Prog__VideoControls(Prog_State *state, UI_Block *view, f32 x, f32 y, f32 shownWidth, f32 shownHeight, f32 roomWidth, f32 roomHeight,
                                  const Prog_Metrics *m);
function void Prog_VideoAdvance(Prog_State *state);

// ModelView.c
function void Prog__InspectorModel(Prog_State *state, f32 height, const Prog_Metrics *m);

// PdfView.c
function void Prog_WarmPdf(Prog_State *state);
function void Prog__InspectorPdf(Prog_State *state, const Prog_Metrics *m);

// FolderList.c
function String Prog_ArchiveSummary(Arena *arena, P_DirectoryTotals totals, u64 packed);
function void Prog__InspectorList(Prog_State *state, const Prog_Metrics *m);
function void Prog__InspectorFilterBox(Prog_State *state, String prompt, const Prog_Metrics *m);

// UsageView.c
function String Prog_UsageChosen(Prog_State *state, Arena *arena, b32 any);
function b32 Prog_UsageHasChoice(const Prog_State *state);
function u64 Prog_GroupedLineStep(const Prog_State *state, u64 position, u64 step, b32 down);
function void Prog__InspectorUsage(Prog_State *state, const Prog_Metrics *m);

// Inspector.c
function u32 Prog_InspectorAt(const Prog_State *state, f32 x, f32 y);
function void Prog_Inspector(Prog_State *state, f32 size, b32 below, const Prog_Metrics *m);

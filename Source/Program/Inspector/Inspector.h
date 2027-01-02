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
// in the preview's arena, its bounds, whether the file's Z was up, the view's turn about the up axis and tip toward the view in radians and its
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

// A PDF a tab's inspector scrolls through: its pages' sizes in points, in its arena, the pages in sight drawn the view's width wide, and
// the page on its way, one at a time.
typedef struct Prog_PdfView {
    u32 pageCount;
    f32 *sizes;
    Prog_PdfPage drawn[Prog_PdfDrawn];
    P_Job *job;
} Prog_PdfView;

// The most an emptied arena keeps for the next contents, past which its memory goes back (ArenaReset).
#define Prog_IdleArenaBytes (UINT64_C(1) << 20)

// The inspector each tab has of its own, beside its list while shown, previewing its focused item, so that tabs of one panel and other panels
// each keep theirs.
typedef struct Prog_InspectorTab {
    b32 details;
    b32 shown;                // the inspector is open
    Arena arena;
    String path;              // the item shown or on its way, loaded by job into arena
    P_Job *job;
    String text;              // what it is, as its texture is
    String media;
    f64 seconds, start, fps;
    R_TextureHandle texture;
    Prog_AudioTags tags;
    R_TextureHandle cover;
    Prog_ModelView model;
    Prog_PdfView pdf;
    b32 picture;              // the texture holds path's picture, textureWidth by textureHeight
    i32 textureWidth, textureHeight;
    b32 image;                // it is an image file's own, imageWidth by imageHeight
    b32 draft;                // only a rough copy of it so far, with job reading it whole
    b32 waveform;
    b32 vector;
    i32 imageWidth, imageHeight;
    u32 links;
    b32 offered;              // a server's file too large to bring down unasked, which a button does
    String copy;              // where one brought down is
    // The bytes its picture and model take, which go once it has been out of sight a while, since unseen, and dropped has them read again as it
    // shows (Prog_DropUnseen).
    u64 held, unseen;
    b32 dropped;
    b32 folder;               // a folder, which the inspector's panel lists
    // The file shows as hex from hexPages, its pages kept, NULL for the rest, hexPageCount of them out of hexSize bytes, each in one of the
    // hexSlots, which hold the pages hexSlotPage says, in arena; hexPageJob the page on its way, one at a time; hexBase the byte the view's rows
    // start from; anchor to caret the bytes selected, from the one pressed, hexPress; hexFindJob a find on its way, and hexJumpTo the place it
    // found, which the view goes to.
    b32 hex;
    u64 hexSize;
    u8 **hexPages;
    u64 hexPageCount;
    P_Job *hexPageJob;
    u8 **hexSlots;
    u64 *hexSlotPage;
    u64 hexBase;
    u64 hexPress;
    P_Job *hexFindJob;
    b32 hexFindAgain;
    u64 hexJumpTo;
    b32 archive;              // text lists an archive's contents
    b32 document;             // text is a Word document's, which wraps unless documentUnwrapped
    P_DirectoryTotals archiveTotals;  // once archiveCounted, what the inspector's panel lists of an archive
    b32 archiveCounted;
    u64 stamp;                // its size and modified time as counted, or a file's as read, so that a change counts or reads it again
    u64 submitted;            // when the job started, so that a quick one shows no progress
    u64 took;                 // how long it then took, which a file that keeps changing is read again by
    // The image view: the scale for Custom, the one Fit last showed, where the zoom commands start from and stop going down, and how far the
    // image's center is from the view's, in pixels.
    enum8(Prog_ImageScale) imageScaleMode;
    f32 imageScale, imageFit;
    UI_Vec2 imagePan, imageDragFrom;
    u32 *lines;               // where each line of text starts, and one past its end
    enum8(Prog_Syntax) syntax;  // its code coloring, and what each line starts inside of
    u8 *lineStates;
    u32 lineCount;
    u32 *rows;                // the first wrapped row of each line, and the total, at rowColumns characters across
    u32 rowColumns;
    u64 anchor, caret;        // the text selected, as offsets into text
    u32 clicks;               // those of the press that made it
    b32 textFocus;            // pressed on last, so that Select All selects it
    R_Rect textRect;          // the text view's last layout, a press outside which drops the selection
    R_Rect filterRect;
    b32 resetScroll;          // a new file starts at its top
    // The text view's filter, with the keyboard in its box, which keeps the keptCount lines of kept, picked for its version keptVersion.
    Prog_TextEdit filter;
    b32 filtering;
    u32 *kept;
    u32 keptCount, keptVersion;
    // The box finds instead, keeping every line: where its matches start, found with the lines kept; findPick: the first match from the
    // selection on is selected once they are found; findSteps: the matches Enter and Shift+Enter went on and back since, taken once they are;
    // findJump: the view scrolls to it.
    b32 finding;
    u64 *findMatches;
    u32 findCount;
    b32 findPick, findJump;
    i32 findSteps;
    // text is the window of a text file too big to hold, size bytes, read from textReadPath: its bytes from offset, the lines from firstLine, in
    // textWindowArena. textWindowJob reads the next window, from textWindowFrom, the line textWindowLine, which starts inside textWindowOpen,
    // asked for again with textWindowAgain as the tab shows after a switch stopped it, and with textKeepTop, once it is in place, the same line
    // stays at the top, or with textJump it starts at its top, gone to from the scroll bar.
    b32 windowed;
    u64 size, offset, firstLine;
    String textReadPath;
    Arena textWindowArena;
    P_Job *textWindowJob;
    u64 textWindowFrom, textWindowLine;
    u8 textWindowOpen;
    b32 textWindowAgain, textKeepTop, textJump;
    Prog_TextIndex textIndex; // from textIndexJob, counts the whole file's lines
    P_Job *textIndexJob;
    Arena textIndexArena;
    u64 textTopLine;          // the line at the view's top and how far into it, which a new window keeps there, its rows wrapped or not
    f32 textTopPart;
    // The lines the filter keeps out of the whole of a big file, from textFindJob, asked for the filter's version textFindAsked; textFound: they
    // show in place of the window, kept meanwhile in textSaved and textSavedScroll, and numbers is their lines' numbers.
    Prog_FoundLines textFind;
    P_Job *textFindJob;
    u32 textFindAsked;
    Arena textFindArena;
    b32 textFound;
    Prog_FoundLines textSaved;
    f32 textSavedScroll;
    u64 *numbers;
} Prog_InspectorTab;

// What the inspectors of all the tabs share: how they show things, the tags and covers being edited, and the sidebar's tips.
typedef struct Prog_InspectorState {
    // The long lines of text last drawn. Every text taken by an inspector counts textVersion up, as its memory may be where another's was.
    Prog_LongLine longLines[Prog_LongLines];
    u32 textVersion;
    // The picture's pixel last read out under the pointer: of which texture, as which preview filled it, where and what.
    struct { u64 texture, filled; i32 x, y; u32 color; } pixelRead;
    // A sidebar item's tip: its folder, inspected by tipJob into tipArena.
    String tipPath;
    Arena tipArena;
    P_Job *tipJob;
    b32 tipKnown;
    Prog_Inspected tip;
    String permissionsPath;   // the item whose permissions the inspector shows this frame, which its letters change
    // The tag of the inspector's audio file being typed in, plus one, or 0, the file's path, and the value it had.
    u8 tagField;
    R_Rect tagFieldRect;  // where it was in the last build, which a press inside leaves it typing
    u8 tagPath[1024];
    u32 tagPathLength;
    Prog_TextEdit tagEdit, tagBefore;
    u8 detailCopy[8192];  // the value clicked in the inspector's details, for InspectorCopyDetail to put on the clipboard, a long path's too
    u32 detailCopyLength;
    // The audio file whose cover a drag is over in the last build, which a drop there replaces, and the one the drop goes to as this frame
    // takes it.
    u8 coverDropShown[1024], coverDrop[1024];
    u32 coverDropShownLength, coverDropLength;
    b8 coverDropBulkShown, coverDropBulk;  // it is over the cover several files share, as coverDrop is over a file's
    b8 pickingCover;  // the system's dialog for a cover is open, which a job waits on, so that another click opens no second one
    // The tags the audio files the active panel's inspector is on share: those selected, or those of the folder it shows, from bulkJob, for
    // the set whose hash is bulkKey, in bulkArena, with their cover.
    P_Job *bulkJob;
    u64 bulkKey;
    b8 bulkStale;     // a write changed them, so they are read again
    Arena bulkArena;
    Prog_BulkTags bulk;
    R_TextureHandle bulkCover;
    b8 warmPdf;       // the app's, not the tests': the system's PDF renderer is to be started ahead, as the first folder with a PDF in it shows
    b32 hex;  // every file shows as hex
    // The inspector's image view: the checkered grid behind a picture and the minimap of where the view is while it does not fit.
    b32 imageHideGrid;
    b32 imageHideMinimap;
    // The inspector's text view: wrapped at its width, with line numbers unless hidden, its spaces and tabs as marks,
    // in fontSize points (0 for Prog_InspectorFontSize).
    b32 wrap;
    b32 documentUnwrapped;
    b32 hideNumbers;
    b32 whitespace;
    u32 fontSize;
    enum8(Prog_InspectorLayout) layout;
    f32 share;  // the inspector's share of its panel, 0 for half
} Prog_InspectorState;

// The audio file or the video the inspector plays.
typedef struct Prog_PlayerState {
    // The audio file the inspector plays, by the hash of its path: its job, and the progress that counts the milliseconds played and pauses
    // it, two in turn, so that a job stopped for a seek does not write over the next one's.
    P_Job *job;
    P_Progress progress[2];
    u32 slot;
    u64 hash;
    atomic_uint volume;  // what it plays at, which the inspector's volume bar sets as it moves
    atomic_bool held;    // a video's sound waiting for its first frame, decoded ahead meanwhile
    // A video playing in the inspector, the player's file, its sound played by the player: the job decoding its frames into video, a ring
    // in the job's arena; the texture the frame shown is in, of the file videoHash; and its clock, the sound's as it plays, smoothed from
    // what it last said (videoHeard at videoHeardAt), or without sound, from videoClockBase milliseconds at videoClockAt.
    P_Job *videoJob;
    Prog_VideoFrames *video;
    R_TextureHandle videoTexture;
    i32 videoTextureWidth, videoTextureHeight;
    u64 videoHash;
    b32 videoPaused, videoWall, videoHeardMoved;
    // Waiting for the first frame where it starts or was sought to, with the sound and the clock held for it.
    b32 videoWaiting;
    Prog_VideoStrip strip;
    u64 videoHeard, videoHeardAt, videoClockBase, videoClockAt, videoClock;
    b32 muted;         // the speaker button's, for the session
    b32 videoUnmuted;  // and the video's playing, which starts as video.muted says
    u64 autoplayedHash;  // the video the inspector shows that has started playing by itself, which it does once each time it is shown
    u64 videoPointerAt;  // when the pointer last moved over the video, whose controls show for a while after over it
    UI_Vec2 videoPointer;  // and where it was
    b32 volumeDragging;  // the volume follows the pointer along its bar until the press ends
    u8 volumeDragged;
    b32 scrubbing;  // the playhead follows the pointer over the waveform until the press ends
    u64 playheadHeard, playheadAt;  // the milliseconds last heard and when that came, which the playhead goes on from smoothly
} Prog_PlayerState;

// The inspector's disk usage view, while shown, of scan.path.
typedef struct Prog_UsageState {
    b32 shown;
    Prog_Usage scan;
    P_Job *job;
    b8 *open;     // its tree's folders that are
    u32 selected, type, hover;  // the folder and the type chosen, UINT32_MAX for none, and the one pointed at
    b32 reveal;   // the chosen folder's row scrolls into sight
    // The file chosen in the treemap, in scan.files, UINT32_MAX while the folder is; and the press that chose it, which while it is the last
    // press the keys that trash and delete files act on the chosen item rather than the list's.
    u32 file;
    u64 press;
    b32 menu;     // its menu's Trash or Delete runs, which acts on the item chosen whatever was pressed last
    // The treemap's cells as last laid out, for cellsFor.
    Arena cellsArena;
    Prog_UsageCell *cells;
    u32 cellCount;
    R_Rect cellsFor;
} Prog_UsageState;

// Preview.c
function void Prog_InspectorSettle(Prog_State *state);
function void Prog_InspectFolder(Prog_State *state, String path);
function void Prog_KeepFolderTip(Prog_State *state, String path);
function void Prog_DropModel(Prog_ModelView *model);
function void Prog_ReleasePreview(Prog_InspectorTab *preview);
function void Prog__KeepPdfPage(Prog_State *state, u32 page, P_Image image);
function void Prog__KeepPicture(Prog_State *state, const Prog_Preview *preview);
function b32 Prog_PreviewComing(const Prog_State *state);
function void Prog_ClearPreview(Prog_State *state, String path);
function void Prog_ShowInspector(Prog_InspectorTab *preview, b32 shown);
function void Prog_InspectAgain(Prog_State *state, String path);
function void Prog_LeaveInspector(Prog_State *state);
function b32 Prog_TakeScrollReset(Prog_State *state);
function void Prog_HoldPreview(Prog_State *state);
function void Prog_ResumePreview(Prog_State *state);
function void Prog_SetInspectorTextSize(Prog_State *state, u32 points);
function void Prog_SetInspectorLayout(Prog_State *state, u8 layout);
function void Prog_InspectorFrameBegin(Prog_State *state);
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
function void Prog_UsageLeft(Prog_State *state, const String *paths, u64 count);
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
function b32 Prog_SelectAllText(Prog_State *state);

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
function b32 Prog_TakeCoverDrop(Prog_State *state, String picture);
function b32 Prog_KeepCoverDrop(Prog_State *state);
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

// InspectorInput.c
function void Prog_InspectorPress(Prog_State *state, const PlatformEvent *event);
function b32 Prog_TagInput(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_InspectorFilterInput(Prog_State *state, const PlatformEvent *event, u64 order);

#pragma once

// Readers of files: they take bytes or a path, and an arena for what they make.

// The languages the inspector colors the text of, by the file's extension.
typedef enum Prog_Syntax {
    Prog_Syntax_None,
    Prog_Syntax_C,         // C, C++, shaders
    Prog_Syntax_CSharp,
    Prog_Syntax_Script,    // JavaScript and TypeScript
    Prog_Syntax_Rust,
    Prog_Syntax_Go,
    Prog_Syntax_Java,      // Java and Kotlin
    Prog_Syntax_Python,
    Prog_Syntax_Lua,
    Prog_Syntax_Shell,
    Prog_Syntax_PowerShell,
    Prog_Syntax_Batch,     // Windows .bat and .cmd
    Prog_Syntax_Json,
    Prog_Syntax_Ini,       // INI, TOML, YAML and other key files
    Prog_Syntax_Markdown,
    Prog_Syntax_Markup,    // XML, HTML, SVG and the project files written in XML
    Prog_Syntax_CMake,
    Prog_Syntax_Make,      // Makefiles
    Prog_Syntax_Count,
} Prog_Syntax;

// What each byte of a line is, for its color.
typedef enum Prog_Token {
    Prog_Token_Plain,
    Prog_Token_Keyword,    // a keyword, a JSON key, a preprocessor line's directive
    Prog_Token_String,
    Prog_Token_Comment,
    Prog_Token_Number,
    Prog_Token_Heading,    // a Markdown heading, an INI section
    Prog_Token_Count,
} Prog_Token;

// An audio file's tags as the inspector edits them, by Prog_AudioTagKeys, and its cover's codec, empty without one; `read` once ffprobe read them.
#define Prog_AudioTagCount 8
// The tags the inspector shows and edits, by FFmpeg's names, which it maps to each format's own, as ID3's TPE2 or Vorbis' ALBUMARTIST.
global const String Prog_AudioTagKeys[Prog_AudioTagCount] = {
    SInit("title"), SInit("artist"), SInit("album"), SInit("album_artist"), SInit("date"), SInit("track"), SInit("genre"), SInit("comment"),
};
// A bit of `cut` set for a value of more lines or bytes than the inspector edits, which it shows but leaves as it is.
typedef struct Prog_AudioTags {
    String values[Prog_AudioTagCount];
    String cover;
    u32 cut;
    b32 read;
} Prog_AudioTags;

// The tags several audio files share: where they all have the same value, it, and where they differ, a bit of `mixed` set; with the first
// cover among them, how many have a cover and how many can take one.
typedef struct Prog_BulkTags {
    String *paths;
    u64 count;
    String values[Prog_AudioTagCount];
    u32 mixed, cut;
    u64 covered, coverable;
    u32 *coverPixels;
    i32 coverWidth, coverHeight;
} Prog_BulkTags;

// The most audio files whose tags are edited at once, past which a folder or a selection has none, as reading each takes a moment.
#define Prog_MaxBulkFiles 200

// Syntax.c
function Prog_Syntax Prog_SyntaxForPath(String path);
function b32 Prog__StartsAt(String line, u64 at, String with);
function u32 Prog_TextLines(Arena *arena, String text, Prog_Syntax syntax, u8 open, u32 **lines, u8 **states);
function String Prog__WholeLines(String text, b32 atEnd);
// Marks what each byte of `line` is in `syntax` into `classes` when it is not NULL (a byte each), starting inside what `open` says the lines
// before left open; returns what this one leaves open. A line at a time, so that only the lines in sight are worked out, after one pass that
// keeps only what each line starts inside of.
function u8 Prog_SyntaxLine(Prog_Syntax syntax, String line, u8 open, u8 *classes);

// Media.c

// An audio or video file by its extension, the details ffprobe reads of it with its length in seconds, an audio file's waveform and a video's frame
// from ffmpeg; nothing without the tools, or once `cancel` is set.
function b32 Prog_IsAudio(String path);
function b32 Prog_IsVideo(String path);
function b32 Prog_IsPlayable(String path);
function String Prog_MediaDetails(Arena *arena, String path, const P_CancelToken *cancel, f64 *seconds, f64 *fps, f64 *start);
function b32 Prog_MediaWaveform(Arena *arena, String path, const P_CancelToken *cancel, i32 side, P_Image *image, i32 *width, i32 *height);
function b32 Prog_MediaFrame(Arena *arena, String path, f64 duration, const P_CancelToken *cancel, i32 side, P_Image *image, i32 *width, i32 *height);
function u64 Prog_MediaLength(Arena *arena, String path, const P_CancelToken *cancel);
function b32 Prog__HasExtension(String path, const String *extensions, u32 count);
function f64 Prog__MediaNumber(String text);
function String Prog__MediaClock(Arena *arena, u64 seconds);

// AudioTags.c
function b32 Prog_AudioHoldsCover(String path);
function b32 Prog_AudioTagsWritable(String path);
function b32 Prog_ReadAudioTags(Arena *arena, String path, const P_CancelToken *cancel, Prog_AudioTags *tags);
function b32 Prog_AudioCover(Arena *arena, String path, const P_CancelToken *cancel, i32 side, P_Image *image, i32 *width, i32 *height);
function P_FileError Prog_WriteAudioTags(Arena *arena, String path, String changes, String cover, const P_CancelToken *cancel);
function P_FileError Prog_ExtractCover(Arena *arena, String path, const P_CancelToken *cancel, String *placed);
function void Prog_ReadBulkTags(Arena *arena, const String *paths, u64 count, const P_CancelToken *cancel, i32 side, Prog_BulkTags *bulk);
function u64 Prog_FolderAudio(Arena *arena, String path, const P_CancelToken *cancel, String **paths);
function b32 Prog__AudioStreamTags(String path);

// Convert.c
function P_FileError Prog_CompressVideo(Arena *arena, String path, u32 codec, u32 quality, u64 base, P_Progress *progress, const P_CancelToken *cancel, String *output);
function u32 Prog_ConvertFormat(u32 format, const String *paths, u64 count);
function P_FileError Prog_ConvertAudio(Arena *arena, String path, u32 format, String folder, u64 base, P_Progress *progress, const P_CancelToken *cancel, String *placed);

// Office.c

// A Word document's or a spreadsheet's text for the inspector, from the zip archive of XML a .docx or an .xlsx is; empty when it has none.
function b32 Prog_IsOffice(String path);
function String Prog_OfficeText(Arena *arena, String path, u64 size);

// Blp.c
function b32 Prog_IsBlp(String path);
function b32 Prog_DecodeBlp(Arena *arena, String data, i32 maxSide, P_Image *out, i32 *fullWidth, i32 *fullHeight);
function b32 Prog_LoadBlp(Arena *arena, String path, i32 maxSide, P_Image *out, i32 *fullWidth, i32 *fullHeight);

// Zip.c
function String Prog__ZipView(Arena *arena, String zip, String name);

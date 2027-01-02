#pragma once

// What needs neither the state nor a window: text in the shown language, paths, numbers and finding.

#include <inttypes.h>
#include <math.h>

#include "Platform/Files.h"

#define Tr(text) Prog_Tr(S(text))
#define TrF(text) Prog_TrFormat(text)
#define TrInit(text) SInit(text)
#define TrN(count, one, other) Prog_TrPlural(count, one, other)
// A text made where it cannot be translated, as on a worker thread, which is translated where it is shown.
#define TrMark(text) S(text)
// Text kept as it is on purpose, as a saved name or a file's, which the build's check for untranslated text passes over.
#define NoTr(text) S(text)
#define NoTrInit(text) SInit(text)
#define NoTrF(text) text

// The folder that lists the drives, as Explorer's This PC does; no real path looks like it.
#define Prog_ThisPC S("This PC")

// The bytes a single-line text field holds with its end, which tell too whether a file's tag can be typed in one whole.
#define Prog_TextEditBytes 1024

typedef struct Prog_ArrayFlag { ArrayHeader header; b8 *v; } Prog_ArrayFlag;

typedef struct Prog_ArrayU32 { ArrayHeader header; u32 *v; } Prog_ArrayU32;

// A set of paths.
typedef struct Prog_PathSet { MapHeader header; struct { String key; b32 value; } *v; } Prog_PathSet;

// How the chosen language picks a counted text's form, which its file names on a line "# plural: french" or "# plural: polish".
typedef enum Prog_Plural {
    Prog_Plural_Forms,   // by how many forms there are: one for every count, two as English's, three as Russian's for one, a few and many
    Prog_Plural_French,  // two, the first for 0 and 1, as French and Brazilian Portuguese have
    Prog_Plural_Polish,  // three, for 1 alone, a few (2 to 4, 22 to 24, but not 12 to 14) and many, as Polish has
    Prog_Plural_Count,
} Prog_Plural;

// Tr.c

// Translation: the text shown for `english` in the chosen language, English where the language has none. Tr() takes a literal, TrF() a
// format for StrFormat, whose translation keeps its conversions; TrInit() marks a literal in a table as one to translate where it shows. The
// build lists every one of them (Meta/Strings.meta.h) for new language files.
function String Prog_Tr(String english);
function String Prog_Untr(String shown);
function const char *Prog_TrFormat(const char *english);
function const char *Prog_TrPlural(u64 count, const char *one, const char *other);

// Paths.c
function u64 Prog_SchemeLength(String text);
function String Prog_ServerRoot(String address);
function String Prog_ParentPath(String path);
function String Prog_JoinPath(Arena *arena, String path, String name);
function String Prog_FolderName(String path);
function String Prog_NameStem(String name);
function String Prog_EntryLeaf(String name);
function String Prog_NameProblem(String name);
function String Prog_EntryParent(String name);
function b32 Prog_IsUnder(String path, String root);
function String Prog_MovedPath(Arena *arena, String path, const String *from, const String *to, u64 count);
function String Prog_HomePath(Arena *arena);
function b32 Prog_PathInside(String path, String folder);

// Format.c
function String Prog_CutUtf8(String text, u64 most);
function String Prog_FormatSize(Arena *arena, u64 bytes);
function String Prog_FormatSizeTenths(Arena *arena, u64 bytes, b32 keepTenths);
function b32 Prog_EvaluateExpression(String text, f64 *value);
function String Prog_TrimSpaces(String text);
function void Prog_UseUnits(void);
function String Prog_UrlEncode(Arena *arena, String text);
function b32 Prog_TakeNumber(String *text, u64 *value);
function b32 Prog_TakeSigned(String *text, i64 *value);
function String Prog_FormatCount(Arena *arena, u64 count);

// Fuzzy.c
function i32 Prog_CompareNames(String a, String b);
function b32 Prog_FilterMatch(String name, String filter, u8 *marks);
function i32 Prog_FuzzyScore(String name, String path, String typed, u8 *nameMarks, u8 *pathMarks);
function u8 Prog_FoldAscii(u8 c);
function rune Prog_FoldRune(rune c);
function String Prog_OtherLayout(Arena *arena, String typed);
function i32 Prog_PaletteScore(String label, String tooltip, String typed, String other, u8 *labelMarks, u8 *tooltipMarks);
function b32 Prog_FilterMatchEither(String name, String filter, u8 *marks);
function b32 Prog_EqualFolded(String a, String b);
function b32 Prog_ContainsFolded(String text, String needle);
function b32 Prog_StartsFolded(String text, String needle);

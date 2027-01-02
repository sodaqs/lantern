// What the inspector's highlighter makes of a line of code: its keywords, strings, comments and numbers, by the file's extension.

typedef struct Prog__SyntaxDesc {
    String comment, comment2;      // to the end of the line
    String blockStart, blockEnd;   // comments over several lines
    String keywords;               // separated and surrounded by spaces
} Prog__SyntaxDesc;

global const Prog__SyntaxDesc Prog__Syntaxes[Prog_Syntax_Count] = {
    // Batch keywords are matched lowercased, as the language ignores case.
    [Prog_Syntax_Batch] = { {0}, {0}, {0}, {0},
        SInit(" if else for in do goto call exit set setlocal endlocal echo not exist defined errorlevel equ neq lss leq gtr geq shift pushd popd cd chdir "
          "start pause cls title mkdir md rmdir rd del erase copy move ren rename type choice timeout nul on off enabledelayedexpansion enableextensions ") },
    [Prog_Syntax_C] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" alignas alignof auto bool break case catch char char8_t char16_t char32_t class const consteval constexpr constinit const_cast continue co_await co_return "
          "co_yield decltype default delete do double dynamic_cast else enum explicit export extern false final float for friend goto if inline int long mutable "
          "namespace new noexcept nullptr operator override private protected public register reinterpret_cast restrict return short signed sizeof static "
          "static_assert static_cast struct switch template this thread_local throw true try typedef typeid typename union unsigned using virtual void volatile "
          "wchar_t while _Alignas _Alignof _Atomic _Bool _Generic _Noreturn _Static_assert _Thread_local UCLASS USTRUCT UENUM UFUNCTION UPROPERTY UINTERFACE "
          "UMETA UPARAM GENERATED_BODY GENERATED_UCLASS_BODY GENERATED_USTRUCT_BODY ") },
    [Prog_Syntax_CSharp] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" abstract as async await base bool break byte case catch char checked class const continue decimal default delegate do double else enum event "
          "explicit extern false finally fixed float for foreach get goto if implicit in init int interface internal is lock long namespace new null object "
          "operator out override params private protected public readonly record ref return sbyte sealed set short sizeof stackalloc static string struct "
          "switch this throw true try typeof uint ulong unchecked unsafe ushort using value var virtual void volatile while yield ") },
    [Prog_Syntax_Script] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" abstract any as async await boolean break case catch class const continue debugger declare default delete do else enum export extends false "
          "finally for from function get if implements import in instanceof interface keyof let namespace never new null number of private protected public "
          "readonly return set static string super switch this throw true try type typeof undefined unknown var void while with yield ") },
    [Prog_Syntax_Rust] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" as async await bool break char const continue crate dyn else enum extern f32 f64 false fn for i8 i16 i32 i64 i128 if impl in isize let loop match "
          "mod move mut pub ref return self Self static str struct super trait true type u8 u16 u32 u64 u128 unsafe use usize where while Some None Ok Err ") },
    [Prog_Syntax_Go] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" any bool break byte case chan const continue default defer else error fallthrough false float32 float64 for func go goto if import int int8 int16 "
          "int32 int64 interface iota map nil package range return rune select string struct switch true type uint uint8 uint16 uint32 uint64 uintptr var ") },
    [Prog_Syntax_Java] = { SInit("//"), {0}, SInit("/*"), SInit("*/"),
        SInit(" abstract assert boolean break byte case catch char class companion const continue data default do double else enum extends false final finally "
          "float for fun if implements import in instanceof int interface is lateinit long native new null object open override package private protected public "
          "return sealed short static super switch synchronized this throw throws transient true try val var void volatile when while ") },
    [Prog_Syntax_Python] = { SInit("#"), {0}, {0}, {0},
        SInit(" and as assert async await break case class continue def del elif else except False finally for from global if import in is lambda match None "
          "nonlocal not or pass raise return self True try while with yield ") },
    [Prog_Syntax_Lua] = { SInit("--"), {0}, SInit("--[["), SInit("]]"),
        SInit(" and break do else elseif end false for function goto if in local nil not or repeat return self then true until while ") },
    [Prog_Syntax_Shell] = { SInit("#"), {0}, {0}, {0},
        SInit(" case declare do done echo elif else esac exit export fi for function if in local readonly return select set source then until unset while ") },
    [Prog_Syntax_PowerShell] = { SInit("#"), {0}, SInit("<#"), SInit("#>"),
        SInit(" begin break catch class continue data do dynamicparam else elseif end exit filter finally for foreach function if in param process return "
          "switch throw trap try until using while ") },
    [Prog_Syntax_Json] = { SInit("//"), {0}, SInit("/*"), SInit("*/"), SInit(" true false null ") },
    [Prog_Syntax_Ini] = { {0}, {0}, {0}, {0}, SInit(" true false yes no on off null ") },
    [Prog_Syntax_Markdown] = { {0}, {0}, {0}, {0}, {0} },
    [Prog_Syntax_Markup] = { {0}, {0}, SInit("<!--"), SInit("-->"), {0} },
    // CMake's commands are matched as written, which is lowercase in most files, and the arguments it knows in capitals.
    [Prog_Syntax_CMake] = { SInit("#"), {0}, SInit("#[["), SInit("]]"),
        SInit(" add_compile_definitions add_compile_options add_custom_command add_custom_target add_definitions add_dependencies add_executable add_library "
          "add_link_options add_subdirectory add_test cmake_minimum_required cmake_policy configure_file else elseif endforeach endfunction endif endmacro "
          "endwhile enable_language enable_testing file find_library find_package find_path find_program foreach function get_filename_component get_property "
          "get_target_property if include include_directories install link_directories link_libraries list macro message option project return set "
          "set_property set_target_properties string target_compile_definitions target_compile_features target_compile_options target_include_directories "
          "target_link_libraries target_link_options target_sources unset while AND OR NOT DEFINED EQUAL LESS GREATER STREQUAL MATCHES VERSION_LESS "
          "VERSION_GREATER VERSION_EQUAL EXISTS IS_DIRECTORY PUBLIC PRIVATE INTERFACE REQUIRED COMPONENTS STATIC SHARED MODULE OBJECT IMPORTED ALIAS ON OFF "
          "TRUE FALSE YES NO CACHE FORCE PARENT_SCOPE APPEND STATUS WARNING FATAL_ERROR SEND_ERROR ") },
    [Prog_Syntax_Make] = { SInit("#"), {0}, {0}, {0},
        SInit(" ifeq ifneq ifdef ifndef else endif include sinclude define endef export unexport override undefine vpath private ") },
};

// The language of `path`, by its extension or, for a few, its whole name.
function Prog_Syntax Prog_SyntaxForPath(String path)
{
    String name = Prog_EntryLeaf(path);
    if (Prog_EqualFolded(name, S("CMakeLists.txt"))) return Prog_Syntax_CMake;
    if (Prog_EqualFolded(name, S("Makefile")) || Prog_EqualFolded(name, S("GNUmakefile"))) return Prog_Syntax_Make;
    Index dot = StrIndexChar(name, '.', SSF_SearchBackwards);
    String extension = dot.exists ? StrFrom(name, dot.value + 1) : (String){0};
    char lower[16];
    if (!extension.length || extension.length > sizeof(lower)) return Prog_Syntax_None;
    for (u64 i = 0; i < extension.length; ++i) lower[i] = extension.value[i] >= 'A' && extension.value[i] <= 'Z' ? (char)(extension.value[i] + 32) : extension.value[i];
    String e = StrMake(lower, extension.length);
    local_persist const struct { const char *extensions; Prog_Syntax syntax; } table[] = {
        { " c h cpp cc cxx c++ hpp hh hxx h++ inl ipp ino m mm cu cuh glsl vert frag geom comp tesc tese hlsl hlsli fx fxh usf ush metal ", Prog_Syntax_C },
        { " cs csx ", Prog_Syntax_CSharp },
        { " js mjs cjs jsx ts mts cts tsx ", Prog_Syntax_Script },
        { " rs ", Prog_Syntax_Rust },
        { " go ", Prog_Syntax_Go },
        { " java kt kts gradle scala ", Prog_Syntax_Java },
        { " py pyw pyi ", Prog_Syntax_Python },
        { " lua ", Prog_Syntax_Lua },
        { " sh bash zsh fish ksh ", Prog_Syntax_Shell },
        { " ps1 psm1 psd1 ", Prog_Syntax_PowerShell },
        { " bat cmd ", Prog_Syntax_Batch },
        { " json jsonc json5 uproject uplugin code-workspace ", Prog_Syntax_Json },
        { " ini toml cfg conf properties yaml yml editorconfig gitignore gitattributes gitconfig gitmodules desktop ", Prog_Syntax_Ini },
        { " md markdown ", Prog_Syntax_Markdown },
        { " xml html htm xhtml svg xaml axaml csproj vcxproj vbproj fsproj vcxitems filters props targets nuspec plist resx xsd xsl xslt manifest storyboard xib ", Prog_Syntax_Markup },
        { " cmake ", Prog_Syntax_CMake },
        { " mk mak make ", Prog_Syntax_Make },
    };
    for (u64 i = 0; i < CArrayCount(table); ++i) {
        String list = StrFromCStr(table[i].extensions);
        for (u64 at = 0; at + e.length + 2 <= list.length; ++at) {
            if (list.value[at] == ' ' && list.value[at + e.length + 1] == ' ' && StrIsEqual(StrFromTo(list, at + 1, (i64)(at + 1 + e.length)), e)) return table[i].syntax;
        }
    }
    return Prog_Syntax_None;
}

function b32 Prog__IdentChar(u8 c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c >= 0x80;
}

function b32 Prog_StartsAt(String line, u64 at, String with)
{
    return with.length && at + with.length <= line.length && line.value[at] == with.value[0] && StrIsEqual(StrFromTo(line, at, (i64)(at + with.length)), with);
}

// Where each keyword of a syntax starts in its list, plus one, by its hash; 0 for none. Made the first time a line in that syntax is colored, which
// only the window's thread does.
typedef struct Prog__KeywordPlaces {
    b32 made;
    u16 at[512];
} Prog__KeywordPlaces;
global Prog__KeywordPlaces Prog__Keywords[Prog_Syntax_Count];

function u32 Prog__KeywordSlot(String word)
{
    u32 hash = 2166136261u;
    for (u64 i = 0; i < word.length; ++i) hash = (hash ^ (u8)word.value[i]) * 16777619u;
    return (hash ^ (hash >> 15)) % CArrayCount(Prog__Keywords[0].at);
}

function b32 Prog__IsKeyword(Prog_Syntax syntax, String word)
{
    Prog__KeywordPlaces *places = &Prog__Keywords[syntax];
    String list = Prog__Syntaxes[syntax].keywords;
    if (!places->made) {
        places->made = true;
        for (u64 at = 1, end; at < list.length; at = end + 1) {
            for (end = at; list.value[end] != ' '; ++end) {}
            u32 slot = Prog__KeywordSlot(StrFromTo(list, at, (i64)end));
            while (places->at[slot]) slot = (slot + 1) % CArrayCount(places->at);
            places->at[slot] = (u16)(at + 1);
        }
    }
    for (u32 slot = Prog__KeywordSlot(word); places->at[slot]; slot = (slot + 1) % CArrayCount(places->at)) {
        u64 at = places->at[slot] - 1u;
        if (at + word.length < list.length && list.value[at + word.length] == ' ' && !MemCompare(list.value + at, word.value, word.length)) return true;
    }
    return false;
}

function void Prog__MarkTokens(u8 *classes, u64 from, u64 to, Prog_Token kind)
{
    if (classes) for (u64 i = from; i < to; ++i) classes[i] = (u8)kind;
}

// What a line can leave open for the next ones: a comment over several lines, Python's triple-quoted strings, a Markdown code fence.
enum { Prog__Open_None, Prog__Open_Comment, Prog__Open_Triple2, Prog__Open_Triple1, Prog__Open_Fence, Prog__Open_Tag };

// Where each line of `text` starts, and one past its end, and with `syntax` what each starts inside of, from `open` at the first; a last
// newline ends a line rather than starting one.
function u32 Prog_TextLines(Arena *arena, String text, Prog_Syntax syntax, u8 open, u32 **lines, u8 **states)
{
    u32 count = 0;
    for (u64 i = 0; i < text.length; ++i) count += text.value[i] == '\n';
    if (text.length && text.value[text.length - 1] != '\n') ++count;
    *lines = ArenaPushArrayNoZero(arena, count + 1, u32);
    u32 line = 0;
    if (count) (*lines)[line++] = 0;
    for (u64 i = 0; i + 1 < text.length; ++i) if (text.value[i] == '\n') (*lines)[line++] = (u32)(i + 1);
    (*lines)[count] = (u32)text.length;
    *states = NULL;
    if (syntax) {
        *states = ArenaPushArrayNoZero(arena, count + 1, u8);
        for (u32 i = 0; i < count; ++i) {
            (*states)[i] = open;
            open = Prog_SyntaxLine(syntax, StrFromTo(text, (*lines)[i], (i64)(*lines)[i + 1]), open, NULL);
        }
        (*states)[count] = open;
    }
    return count;
}

// `text` up to its last line break, unless it reaches the file's end; a line longer than all of it stays whole.
function String Prog_WholeLines(String text, b32 atEnd)
{
    if (atEnd) return text;
    Index last = StrIndexChar(text, '\n', SSF_SearchBackwards);
    return last.exists ? StrFromTo(text, 0, (i64)last.value + 1) : text;
}

// A line of Markdown: a heading, a code block's between its fences, or text with its code between backticks. `lead` is where it starts after its spaces,
// here and below.
function u8 Prog__MarkdownLine(String line, u64 lead, u8 open, u8 *classes)
{
    const u8 *t = (const u8 *)line.value;
    u64 n = line.length;
    b32 fence = Prog_StartsAt(line, lead, S("```")) || Prog_StartsAt(line, lead, S("~~~"));
    if (open == Prog__Open_Fence || fence) {
        Prog__MarkTokens(classes, 0, n, Prog_Token_String);
        return open == Prog__Open_Fence ? (fence ? Prog__Open_None : Prog__Open_Fence) : Prog__Open_Fence;
    }
    if (lead < n && t[lead] == '#') {
        Prog__MarkTokens(classes, 0, n, Prog_Token_Heading);
        return Prog__Open_None;
    }
    // Inline code between backticks.
    for (u64 at = 0; at < n; ++at) {
        if (t[at] != '`') continue;
        u64 end = at + 1;
        while (end < n && t[end] != '`') ++end;
        if (end >= n) break;
        Prog__MarkTokens(classes, at, end + 1, Prog_Token_String);
        at = end;
    }
    return Prog__Open_None;
}

// A line of HTML or XML: comments, and tags with their names as headings, their attributes as keywords and their values as strings; entities are
// numbers. A comment or a tag may go on over lines.
function u8 Prog__MarkupLine(const Prog__SyntaxDesc *desc, String line, u8 open, u8 *classes)
{
    const u8 *t = (const u8 *)line.value;
    u64 n = line.length;
    for (u64 at = 0; at < n;) {
        if (open == Prog__Open_Comment) {
            u64 stop = at;
            while (stop < n && !Prog_StartsAt(line, stop, desc->blockEnd)) ++stop;
            b32 closed = stop < n;
            stop = closed ? stop + desc->blockEnd.length : n;
            Prog__MarkTokens(classes, at, stop, Prog_Token_Comment);
            at = stop;
            if (closed) open = Prog__Open_None;
            continue;
        }
        u8 c = t[at];
        if (open == Prog__Open_Tag) {
            u64 end = at + 1;
            if (c == '>' || (c == '/' && at + 1 < n && t[at + 1] == '>')) {
                end = c == '>' ? at + 1 : at + 2;
                Prog__MarkTokens(classes, at, end, Prog_Token_Heading);
                open = Prog__Open_None;
            } else if (c == '"' || c == '\'') {
                while (end < n && t[end] != c) ++end;
                end = Min(end + 1, n);
                Prog__MarkTokens(classes, at, end, Prog_Token_String);
            } else if (Prog__IdentChar(c)) {
                while (end < n && (Prog__IdentChar(t[end]) || t[end] == ':' || t[end] == '-' || t[end] == '.')) ++end;
                Prog__MarkTokens(classes, at, end, Prog_Token_Keyword);
            }
            at = end;
            continue;
        }
        if (Prog_StartsAt(line, at, desc->blockStart)) {
            Prog__MarkTokens(classes, at, at + desc->blockStart.length, Prog_Token_Comment);
            at += desc->blockStart.length;
            open = Prog__Open_Comment;
            continue;
        }
        if (c == '<' && at + 1 < n && (Prog__IdentChar(t[at + 1]) || t[at + 1] == '/' || t[at + 1] == '!' || t[at + 1] == '?')) {
            u64 end = at + 2;
            while (end < n && (Prog__IdentChar(t[end]) || t[end] == ':' || t[end] == '-' || t[end] == '.')) ++end;
            Prog__MarkTokens(classes, at, end, Prog_Token_Heading);
            open = Prog__Open_Tag;
            at = end;
            continue;
        }
        if (c == '&') {
            u64 end = at + 1;
            while (end < n && end - at < 12 && (Prog__IdentChar(t[end]) || t[end] == '#')) ++end;
            if (end < n && t[end] == ';' && end > at + 1) {
                Prog__MarkTokens(classes, at, end + 1, Prog_Token_Number);
                at = end + 1;
                continue;
            }
        }
        ++at;
    }
    return open;
}

// A Makefile's target, the name before a colon at the start of a line that is no assignment, is a heading.
function void Prog__MakeTarget(String line, u8 *classes)
{
    const u8 *t = (const u8 *)line.value;
    u64 n = line.length;
    u64 colon = 0;
    while (colon < n && t[colon] != ':' && t[colon] != '=' && t[colon] != '#') ++colon;
    b32 target = colon < n && t[colon] == ':' && !(colon + 1 < n && t[colon + 1] == '=') && colon > 0;
    b32 directive = Prog_StartsAt(line, 0, S("ifeq")) || Prog_StartsAt(line, 0, S("ifneq")) || Prog_StartsAt(line, 0, S("define"));
    if (target && !directive) Prog__MarkTokens(classes, 0, colon, Prog_Token_Heading);
}

// A line of a batch file, which leaves nothing open.
function u8 Prog__BatchLine(String line, u64 lead, u8 *classes)
{
    const u8 *t = (const u8 *)line.value;
    u64 n = line.length;
    // REM and :: lines are comments, :name lines labels; a leading @ only keeps the line from being echoed.
    u64 start = lead < n && t[lead] == '@' ? lead + 1 : lead;
    b32 rem = start + 3 <= n && (t[start] | 0x20) == 'r' && (t[start + 1] | 0x20) == 'e' && (t[start + 2] | 0x20) == 'm' &&
              (start + 3 == n || t[start + 3] == ' ' || t[start + 3] == '\t');
    if (rem || Prog_StartsAt(line, start, S("::"))) {
        Prog__MarkTokens(classes, 0, n, Prog_Token_Comment);
        return Prog__Open_None;
    }
    if (start < n && t[start] == ':') {
        Prog__MarkTokens(classes, 0, n, Prog_Token_Heading);
        return Prog__Open_None;
    }
    for (u64 at = 0; at < n;) {
        u8 c = t[at];
        u64 end = at + 1;
        Prog_Token kind = Prog_Token_Plain;
        if (c == '"') {
            while (end < n && t[end] != '"') ++end;
            end = Min(end + 1, n);
            kind = Prog_Token_String;
        } else if (c == '%' && end < n) {
            // %% before a loop's letter, %1, %* and %~dp0 for arguments, %name% for a variable; a lone % is plain.
            if (t[end] == '%') end = Min(end + 2, n);
            else if ((t[end] >= '0' && t[end] <= '9') || t[end] == '*') end += 1;
            else if (t[end] == '~') {
                for (++end; end < n && Prog__IdentChar(t[end]) && !(t[end] >= '0' && t[end] <= '9'); ++end) {}
                end = Min(end + 1, n);
            } else {
                while (end < n && t[end] != '%' && t[end] != ' ') ++end;
                end = end < n && t[end] == '%' ? end + 1 : at + 1;
            }
            kind = end > at + 1 ? Prog_Token_Number : Prog_Token_Plain;
        } else if (c == '!') {
            while (end < n && t[end] != '!' && t[end] != ' ') ++end;
            if (end < n && t[end] == '!' && end > at + 1) kind = Prog_Token_Number, ++end;
            else end = at + 1;
        } else if (Prog__IdentChar(c)) {
            while (end < n && Prog__IdentChar(t[end])) ++end;
            char word[32];
            if (classes && end - at < 32) {
                for (u64 i = at; i < end; ++i) word[i - at] = (char)(t[i] >= 'A' && t[i] <= 'Z' ? t[i] + 32 : t[i]);
                if (Prog__IsKeyword(Prog_Syntax_Batch, StrMake(word, end - at))) kind = Prog_Token_Keyword;
            }
        }
        Prog__MarkTokens(classes, at, end, kind);
        at = end;
    }
    return Prog__Open_None;
}

function u8 Prog_SyntaxLine(Prog_Syntax syntax, String line, u8 open, u8 *classes)
{
    Prog__MarkTokens(classes, 0, line.length, Prog_Token_Plain);
    if (syntax <= Prog_Syntax_None || syntax >= Prog_Syntax_Count) return Prog__Open_None;
    const Prog__SyntaxDesc *desc = &Prog__Syntaxes[syntax];
    const u8 *t = (const u8 *)line.value;
    u64 n = line.length, lead = 0;
    while (lead < n && (t[lead] == ' ' || t[lead] == '	')) ++lead;
    if (syntax == Prog_Syntax_Markdown) return Prog__MarkdownLine(line, lead, open, classes);
    if (syntax == Prog_Syntax_Markup) return Prog__MarkupLine(desc, line, open, classes);
    if (syntax == Prog_Syntax_Make && n && t[0] != '\t' && t[0] != '#') Prog__MakeTarget(line, classes);
    if (syntax == Prog_Syntax_Batch) return Prog__BatchLine(line, lead, classes);
    u64 at = 0;
    if (syntax == Prog_Syntax_Ini) {
        if (lead < n && (t[lead] == '#' || t[lead] == ';')) {
            Prog__MarkTokens(classes, 0, n, Prog_Token_Comment);
            return Prog__Open_None;
        }
        if (lead < n && t[lead] == '[') {
            Prog__MarkTokens(classes, 0, n, Prog_Token_Heading);
            return Prog__Open_None;
        }
        // The key is plain; what it is set to is read like code.
        while (at < n && t[at] != '=' && t[at] != ':') ++at;
    }
    b32 cLike = syntax == Prog_Syntax_C || syntax == Prog_Syntax_CSharp || syntax == Prog_Syntax_Script || syntax == Prog_Syntax_Rust ||
                syntax == Prog_Syntax_Go || syntax == Prog_Syntax_Java;
    while (at < n) {
        if (open == Prog__Open_Comment || open == Prog__Open_Triple2 || open == Prog__Open_Triple1) {
            String end = open == Prog__Open_Comment ? desc->blockEnd : open == Prog__Open_Triple2 ? S("\"\"\"") : S("'''");
            u64 stop = at;
            while (stop < n && !Prog_StartsAt(line, stop, end)) ++stop;
            b32 closed = stop < n;
            stop = closed ? stop + end.length : n;
            Prog__MarkTokens(classes, at, stop, open == Prog__Open_Comment ? Prog_Token_Comment : Prog_Token_String);
            at = stop;
            if (closed) open = Prog__Open_None;
            continue;
        }
        u8 c = t[at];
        if (Prog_StartsAt(line, at, desc->blockStart)) {
            Prog__MarkTokens(classes, at, at + desc->blockStart.length, Prog_Token_Comment);
            at += desc->blockStart.length;
            open = Prog__Open_Comment;
            continue;
        }
        // A shell's # starts a comment only as a word of its own, not in $# or ${#name}.
        b32 wordStart = at == 0 || t[at - 1] == ' ' || t[at - 1] == '\t';
        if ((Prog_StartsAt(line, at, desc->comment) || Prog_StartsAt(line, at, desc->comment2)) &&
            (wordStart || (syntax != Prog_Syntax_Shell && syntax != Prog_Syntax_PowerShell))) {
            Prog__MarkTokens(classes, at, n, Prog_Token_Comment);
            break;
        }
        if (syntax == Prog_Syntax_Python && (Prog_StartsAt(line, at, S("\"\"\"")) || Prog_StartsAt(line, at, S("'''")))) {
            Prog__MarkTokens(classes, at, at + 3, Prog_Token_String);
            open = c == '"' ? Prog__Open_Triple2 : Prog__Open_Triple1;
            at += 3;
            continue;
        }
        if (c == '"' || c == '\'' || (c == '`' && syntax == Prog_Syntax_Script)) {
            u64 end = at + 1;
            b32 escapes = !(c == '\'' && (syntax == Prog_Syntax_Shell || syntax == Prog_Syntax_PowerShell));
            while (end < n && t[end] != c) end += escapes && t[end] == '\\' ? 2 : 1;
            // In C-like languages a quote starts a string only as a character: one byte, an escape or one character in UTF-8, not a Rust lifetime.
            b32 character = end < n && (end - at == 2 || (t[at + 1] == '\\' && end - at <= 12) || (t[at + 1] >= 0x80 && end - at <= 5));
            if (c == '\'' && cLike && !character) {
                ++at;
                continue;
            }
            end = Min(end + 1, n);
            Prog_Token kind = Prog_Token_String;
            // A JSON key is the string before a colon.
            if (syntax == Prog_Syntax_Json) {
                u64 next = end;
                while (next < n && (t[next] == ' ' || t[next] == '\t')) ++next;
                if (next < n && t[next] == ':') kind = Prog_Token_Keyword;
            }
            Prog__MarkTokens(classes, at, end, kind);
            at = end;
            continue;
        }
        // A variable, $(name) or ${name}, in a Makefile, CMake and the shell.
        if (c == '$' && at + 1 < n && (t[at + 1] == '(' || t[at + 1] == '{') && (syntax == Prog_Syntax_Make || syntax == Prog_Syntax_CMake || syntax == Prog_Syntax_Shell)) {
            u8 close = t[at + 1] == '(' ? ')' : '}';
            u64 end = at + 2;
            while (end < n && t[end] != close) ++end;
            end = Min(end + 1, n);
            Prog__MarkTokens(classes, at, end, Prog_Token_Number);
            at = end;
            continue;
        }
        if (((c >= '0' && c <= '9') || (c == '.' && at + 1 < n && t[at + 1] >= '0' && t[at + 1] <= '9')) && (at == 0 || !Prog__IdentChar(t[at - 1]))) {
            u64 end = at + 1;
            while (end < n && (Prog__IdentChar(t[end]) || t[end] == '.' || (t[end] == '\'' && cLike))) ++end;
            Prog__MarkTokens(classes, at, end, Prog_Token_Number);
            at = end;
            continue;
        }
        // A preprocessor line's directive, and an include's <path> as a string.
        if (c == '#' && at == lead && (syntax == Prog_Syntax_C || syntax == Prog_Syntax_CSharp)) {
            u64 end = at + 1;
            while (end < n && (t[end] == ' ' || t[end] == '\t')) ++end;
            while (end < n && Prog__IdentChar(t[end])) ++end;
            Prog__MarkTokens(classes, at, end, Prog_Token_Keyword);
            at = end;
            while (at < n && (t[at] == ' ' || t[at] == '\t')) ++at;
            if (at < n && t[at] == '<') {
                for (end = at + 1; end < n && t[end] != '>'; ++end) {}
                end = Min(end + 1, n);
                Prog__MarkTokens(classes, at, end, Prog_Token_String);
                at = end;
            }
            continue;
        }
        if (Prog__IdentChar(c)) {
            u64 end = at + 1;
            while (end < n && Prog__IdentChar(t[end])) ++end;
            if (classes && end - at < 32 && Prog__IsKeyword(syntax, StrFromTo(line, at, (i64)end))) Prog__MarkTokens(classes, at, end, Prog_Token_Keyword);
            at = end;
            continue;
        }
        ++at;
    }
    return open;
}

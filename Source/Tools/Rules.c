// The rules of ARCHITECTURE.md that the text of the source files shows, which Codegen checks in every build: which folder may name what of
// which, that the fields of a feature's part of the state are written by it alone, how long a function may be, and that only the platform's
// files ask which system they are for.
// What broke them before they were checked is in Tools/Exceptions.txt, a line for each way: more than it allows fails the build. Less than
// it allows fails a build with the tests, until `codegen <Source directory> lower` has brought its lines down.

#define Rules_FunctionLines 200
#define Rules_PlacesListed 12

typedef struct Rules_File {
    String path;  // below Source/, as "Program/Git/Git.c"
    String text;
} Rules_File;

typedef struct Rules_ArrayFile {
    ArrayHeader header;
    Rules_File *v;
} Rules_ArrayFile;

typedef struct Rules_Token {
    String text;      // a name, or one character of anything else; a literal is its quote
    u32 line;
    b8 isName;
    b8 inDirective;   // of a # line, which is outside the braces around it
    b8 defined;       // the name a #define gives
} Rules_Token;

typedef struct Rules_ArrayToken {
    ArrayHeader header;
    Rules_Token *v;
} Rules_ArrayToken;

// Where a name is defined.
typedef struct Rules_Definition {
    String folder;
    u32 rank;
    b8 isFunction;
    b8 isState;       // in App/State.h, which everything from Core up may name
} Rules_Definition;

typedef struct Rules_Definitions { MapHeader header; struct { String key; Rules_Definition value; } *v; } Rules_Definitions;

// How often a rule is broken in one way, by the exception's words for it, as "up Core Git", and the places.
typedef struct Rules_Count {
    u32 count;
    StrBuilder places;
} Rules_Count;

typedef struct Rules_Counts { MapHeader header; struct { String key; Rules_Count value; } *v; } Rules_Counts;
typedef struct Rules_Allowed { MapHeader header; struct { String key; u32 value; } *v; } Rules_Allowed;

// The layers below the features, from the bottom up, and the features' and App's own places after them.
enum { Rules_RankPlatform = 1, Rules_RankCore = 7, Rules_RankFeature, Rules_RankApp };

#define Rules__Is(text, word) StrIsEqual(text, S(word))

// The folder a file counts to: that of Program/ it is in, or the one of Source/. Both systems' files are the platform's, and the generated
// tables belong to those who include them.
function String Rules__Folder(String path)
{
    Index slash = StrIndexChar(path, '/', SSF_None);
    String folder = slash.exists ? StrFromTo(path, 0, (i64)slash.value) : path;
    if (Rules__Is(folder, "Win") || Rules__Is(folder, "Linux")) return S("Platform");
    if (Rules__Is(folder, "Meta")) return Rules__Is(path, "Meta/Icons.meta.h") ? S("Widgets") : Rules__Is(path, "Meta/CommandHandlers.meta.h") ? S("App") : S("Core");
    if (!Rules__Is(folder, "Program")) return folder;
    String rest = StrFrom(path, slash.value + 1);
    slash = StrIndexChar(rest, '/', SSF_None);
    return slash.exists ? StrFromTo(rest, 0, (i64)slash.value) : S("Core");
}

function u32 Rules__Rank(String folder)
{
    const String layers[] = { S("Base"), S("Platform"), S("Renderer"), S("UI"), S("Common"), S("Formats"), S("Widgets"), S("Core") };
    static_assert(CArrayCount(layers) == Rules_RankFeature);
    for (u32 i = 0; i < CArrayCount(layers); ++i) if (StrIsEqual(folder, layers[i])) return i;
    return Rules__Is(folder, "App") ? Rules_RankApp : Rules_RankFeature;
}

function b32 Rules__IsNameByte(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

// The names and marks of a source file, without its comments and the insides of its literals.
function Rules_ArrayToken Rules__Tokens(Arena *arena, String text)
{
    Rules_ArrayToken result = {0};
    u32 line = 1;
    b32 directive = false, defines = false, lineStart = true;
    for (u64 at = 0; at < text.length;) {
        char c = text.value[at], next = at + 1 < text.length ? text.value[at + 1] : 0;
        if (c == '\n') {
            ++line;
            ++at;
            lineStart = true;
            directive = false;
            continue;
        }
        if (c == '\\' && (next == '\n' || next == '\r')) {  // the directive goes on
            at += next == '\r' ? 3 : 2;
            ++line;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') {
            ++at;
            continue;
        }
        if (c == '/' && next == '/') {
            while (at < text.length && text.value[at] != '\n') ++at;
            continue;
        }
        if (c == '/' && next == '*') {
            for (at += 2; at + 1 < text.length && !(text.value[at] == '*' && text.value[at + 1] == '/'); ++at) line += text.value[at] == '\n';
            at += 2;
            continue;
        }
        if (c == '#' && lineStart) {
            directive = true;
            for (++at; at < text.length && (text.value[at] == ' ' || text.value[at] == '\t'); ++at) {}
            u64 start = at;
            while (at < text.length && Rules__IsNameByte(text.value[at])) ++at;
            defines = Rules__Is(StrFromTo(text, start, (i64)at), "define");
            lineStart = false;
            continue;
        }
        lineStart = false;
        u64 start = at++;
        b32 isName = false;
        if (c == '"' || c == '\'') {
            while (at < text.length && text.value[at] != c && text.value[at] != '\n') at += text.value[at] == '\\' ? 2 : 1;
            if (at < text.length && text.value[at] == c) ++at;
            ArrayPush(arena, result, ((Rules_Token){ .text = StrFromTo(text, start, (i64)start + 1), .line = line, .inDirective = (b8)directive }));
            continue;
        }
        if (c >= '0' && c <= '9') {
            while (at < text.length && (Rules__IsNameByte(text.value[at]) || text.value[at] == '.')) ++at;
            continue;
        }
        if (Rules__IsNameByte(c)) {
            while (at < text.length && Rules__IsNameByte(text.value[at])) ++at;
            isName = true;
        }
        ArrayPush(arena, result, ((Rules_Token){ .text = StrFromTo(text, start, (i64)at), .line = line, .isName = (b8)isName, .inDirective = (b8)directive, .defined = (b8)defines }));
        defines = false;
    }
    return result;
}

function void Rules__Count(Arena *arena, Rules_Counts *counts, String key, String place)
{
    Rules_Count *value = MapsGetPtrNull(*counts, key);
    if (!value) {
        MapsPut(arena, *counts, key, (Rules_Count){0});
        value = MapsGetPtrNull(*counts, key);
    }
    if (++value->count <= Rules_PlacesListed) StrBuildStr(arena, &value->places, place);
}

// Notes where `name` is defined: the lowest of its places, as the C++ adapter repeats Base's types.
function void Rules__Note(Arena *arena, Rules_Definitions *definitions, String name, Rules_Definition definition)
{
    const Rules_Definition *before = MapsGetPtrNull(*definitions, name);
    if (!before || before->rank > definition.rank) MapsPut(arena, *definitions, name, definition);
}

// Adds what `file` defines at its top level to `definitions`, and its functions of too many lines to `counts`.
// False when its braces do not match, as in two branches of an #if that open one each.
function b32 Rules__Define(Arena *arena, const Rules_File *file, Rules_ArrayToken tokens, Rules_Definitions *definitions, Rules_Counts *counts)
{
    String folder = Rules__Folder(file->path);
    Rules_Definition made = { .folder = folder, .rank = Rules__Rank(folder), .isState = (b8)Rules__Is(file->path, "Program/App/State.h") };
    Rules_Definition called = made;
    called.isFunction = true;
    // The item being read: its first token, its first name before a parenthesis and the one in "(*Name)", and its last name outside them.
    String first = {0}, before = {0}, pointed = {0}, last = {0}, declared = {0}, tag = {0};
    String back[2] = {0};  // the two tokens before this one
    u32 startLine = 0, depth = 0, nested = 0, count = 0;
    b32 body = false, values = false, braced = false;  // `values` of an enum
    for (u64 i = 0; i < tokens.header.count; ++i) {
        const Rules_Token *token = &tokens.v[i];
        if (token->defined) Rules__Note(arena, definitions, token->text, made);
        if (token->inDirective) continue;
        String text = token->text;
        char mark = token->isName ? 0 : text.value[0];
        if (!count++) {
            first = text;
            startLine = token->line;
        }
        b32 opens = mark == '(' || mark == '[', closes = mark == ')' || mark == ']', ended = false;
        if (!depth && !nested && token->isName) {
            last = text;
            if (count <= 3 && (Rules__Is(back[0], "struct") || Rules__Is(back[0], "union") || Rules__Is(back[0], "enum"))) tag = text;
            if (count <= 2 && Rules__Is(text, "enum")) values = true;
        }
        if (!depth && mark == '(' && !nested && !before.length && !Rules__Is(last, "__attribute__") && !Rules__Is(last, "__declspec")) before = last;
        if (!depth && nested == 1 && token->isName && Rules__Is(back[0], "*") && Rules__Is(back[1], "(") && !pointed.length) pointed = text;
        if (!depth && !nested && (mark == '=' || mark == '[' || mark == ';') && !declared.length) declared = last;
        // An enum's values come after its brace and its commas.
        if (values && depth == 1 && !nested && token->isName && (Rules__Is(back[0], "{") || Rules__Is(back[0], ","))) Rules__Note(arena, definitions, text, made);
        if (opens) ++nested;
        if (closes && nested) --nested;
        if (mark == '{') {
            if (!depth) {
                b32 data = Rules__Is(first, "typedef") || Rules__Is(first, "global") || Rules__Is(first, "struct") || Rules__Is(first, "union") || Rules__Is(first, "enum");
                body = !data && Rules__Is(back[0], ")");
                braced = true;
            }
            ++depth;
        }
        if (mark == '}' && depth && !--depth) {
            values = false;
            if (body) {
                Rules__Note(arena, definitions, before, called);
                u32 lines = token->line - startLine + 1;
                if (lines > Rules_FunctionLines) {
                    Rules__Count(arena, counts, StrFormat(arena, "long %S", before), StrFormat(arena, "    %S:%u, %u lines\n", file->path, startLine, lines));
                }
                ended = true;
            }
        }
        if (mark == ';' && !depth && !nested) {
            ended = true;
            if (Rules__Is(first, "typedef")) {
                // A struct only named ahead is defined elsewhere.
                b32 ahead = !braced && StrIsEqual(tag, last);
                String name = pointed.length ? pointed : before.length && !braced ? before : last;
                if (!ahead) Rules__Note(arena, definitions, name, made);
                if (!ahead && braced && tag.length) Rules__Note(arena, definitions, tag, made);
            } else if (Rules__Is(first, "global")) {
                Rules__Note(arena, definitions, pointed.length ? pointed : declared, made);
            } else if (braced && tag.length) {
                Rules__Note(arena, definitions, tag, made);
            }
        }
        back[1] = back[0];
        back[0] = text;
        if (ended) {
            first = before = pointed = last = declared = tag = back[0] = back[1] = (String){0};
            count = 0;
            body = values = braced = false;
        }
    }
    return depth == 0 && nested == 0;
}

// Whether `name` is one a layer keeps to itself, as Prog__SidebarRow.
function b32 Rules__IsInternal(String name)
{
    Index marks = StrIndexStr(name, S("__"), SSF_None);
    return marks.exists && marks.value && marks.value + 2 < name.length;
}

function String Rules__Place(Arena *arena, const Rules_File *file, const Rules_Token *token)
{
    return StrFormat(arena, "    %S:%u %S\n", file->path, token->line, token->text);
}

// Whether the name at `at` is a field, as in `line.length`, `line->length` or `{ .length = 0 }`, and so no name of its own.
function b32 Rules__IsField(Rules_ArrayToken tokens, u64 at)
{
    return at && (Rules__Is(tokens.v[at - 1].text, ".") || (at > 1 && Rules__Is(tokens.v[at - 1].text, ">") && Rules__Is(tokens.v[at - 2].text, "-")));
}

// Counts what `file` names of other folders that it may not, or that is to grow less.
function void Rules__Use(Arena *arena, const Rules_File *file, Rules_ArrayToken tokens, Rules_Definitions definitions, Rules_Counts *counts)
{
    String folder = Rules__Folder(file->path);
    u32 rank = Rules__Rank(folder);
    Rules_Allowed own = {0};  // the macros it defines itself, which another file may have under the same name
    for (u64 i = 0; i < tokens.header.count; ++i) if (tokens.v[i].defined) MapsPut(arena, own, tokens.v[i].text, 1);
    for (u64 i = 0; i < tokens.header.count; ++i) {
        const Rules_Token *token = &tokens.v[i];
        if (!token->isName || token->defined) continue;
        String name = token->text;
        if (rank > Rules_RankPlatform && (Rules__Is(name, "_WIN32") || Rules__Is(name, "_WIN64") || Rules__Is(name, "__linux__"))) {
            Rules__Count(arena, counts, StrFormat(arena, "system %S", file->path), Rules__Place(arena, file, token));
        }
        if (Rules__IsField(tokens, i)) continue;
        const Rules_Definition *of = MapsGetPtrNull(definitions, name);
        if (!of || StrIsEqual(of->folder, folder) || MapsGet(own, u32, name)) continue;
        const char *kind = of->rank > rank && !(of->isState && rank >= Rules_RankCore) ? "up"
                         : of->isFunction && of->rank == Rules_RankFeature && rank == Rules_RankFeature && !Rules__Is(of->folder, "Browser") ? "call"
                         : NULL;
        if (kind) Rules__Count(arena, counts, StrFormat(arena, "%s %S %S", kind, folder, of->folder), Rules__Place(arena, file, token));
        if (Rules__IsInternal(name)) Rules__Count(arena, counts, StrFormat(arena, "internal %S %S", folder, of->folder), Rules__Place(arena, file, token));
    }
}

// The parts of the state by name, and the folder each is of, where its type is defined: `git` of Git.
typedef struct Rules_Parts { MapHeader header; struct { String key; String value; } *v; } Rules_Parts;

// Adds the parts App/State.h puts together: its fields of a type from Core up, and those its lists give as X(Prog_GitPanel, gitPanel).
function void Rules__FindParts(Arena *arena, Rules_ArrayToken tokens, Rules_Definitions definitions, Rules_Parts *parts)
{
    for (u64 i = 1; i + 3 < tokens.header.count; ++i) {
        const Rules_Token *type = &tokens.v[i];
        b32 listed = Rules__Is(tokens.v[i - 1].text, "(") && Rules__Is(tokens.v[i + 1].text, ",") && Rules__Is(tokens.v[i + 3].text, ")");
        const Rules_Token *name = type + (listed ? 2 : 1);
        if (!type->isName || !name->isName || (!listed && !Rules__Is(tokens.v[i + 2].text, ";"))) continue;
        const Rules_Definition *of = MapsGetPtrNull(definitions, type->text);
        if (of && !of->isFunction && of->rank >= Rules_RankCore) MapsPut(arena, *parts, name->text, of->folder);
    }
}

// The place after a `.` or a `->` at `at`, or `at` where there is none.
function u64 Rules__PastDot(Rules_ArrayToken tokens, u64 at)
{
    if (at < tokens.header.count && Rules__Is(tokens.v[at].text, ".")) return at + 1;
    return at + 1 < tokens.header.count && Rules__Is(tokens.v[at].text, "-") && Rules__Is(tokens.v[at + 1].text, ">") ? at + 2 : at;
}

// Whether an assignment begins at `at`, or a step by one, past the field it changes.
function b32 Rules__Assigns(Rules_ArrayToken tokens, u64 at)
{
    char marks[4] = {0};
    for (u64 i = 0; i < CArrayCount(marks) && at + i < tokens.header.count && !tokens.v[at + i].isName; ++i) marks[i] = tokens.v[at + i].text.value[0];
    if ((marks[0] == '+' || marks[0] == '-') && marks[1] == marks[0]) return marks[2] != 0 && marks[2] != '(';
    if ((marks[0] == '<' || marks[0] == '>') && marks[1] == marks[0]) return marks[2] == '=';
    if (marks[0] == '=') return marks[1] != '=';
    return marks[0] && marks[1] == '=' && StrIndexChar(S("+-*/%&|^"), marks[0], SSF_None).exists;
}

// Counts where `file` writes a field of a part of the state that is not its folder's, as `state->git.pulling = true`. What it does through a
// pointer to one is not seen. The layers below the core know no state, and the names of its parts are others' there.
function void Rules__Write(Arena *arena, const Rules_File *file, Rules_ArrayToken tokens, Rules_Parts parts, Rules_Counts *counts)
{
    String folder = Rules__Folder(file->path);
    if (Rules__Rank(folder) < Rules_RankCore) return;
    for (u64 i = 0; i < tokens.header.count; ++i) {
        // The whole of what is written begins with a name that is no field: `state` of `state->panel.tabs[i].preview.shown`, where the part is the
        // tab's in the list. Otherwise a part's field may have another part's name, as `state->opened.files`.
        if (!tokens.v[i].isName || Rules__IsField(tokens, i)) continue;
        u64 at = i + 1;
        const Rules_Token *part = NULL;
        String owner = {0};
        for (u64 field; at < tokens.header.count; at = field + 1) {
            for (u32 depth = 0; at < tokens.header.count && (depth || Rules__Is(tokens.v[at].text, "[")); ++at) {
                depth += Rules__Is(tokens.v[at].text, "[") ? 1 : Rules__Is(tokens.v[at].text, "]") ? UINT32_MAX : 0;
            }
            field = Rules__PastDot(tokens, at);
            if (field == at || field >= tokens.header.count || !tokens.v[field].isName) break;
            b32 dotted = Rules__PastDot(tokens, field + 1) == field + 2, inList = Rules__Is(tokens.v[at - 1].text, "]");
            const String *of = dotted && (!part || inList) ? MapsGetPtrNull(parts, tokens.v[field].text) : NULL;
            if (of) part = &tokens.v[field], owner = *of;
        }
        b32 stepped = i > 1 && (Rules__Is(tokens.v[i - 1].text, "+") || Rules__Is(tokens.v[i - 1].text, "-")) && StrIsEqual(tokens.v[i - 1].text, tokens.v[i - 2].text);
        if (!part || StrIsEqual(owner, folder) || (!stepped && !Rules__Assigns(tokens, at))) continue;
        Rules__Count(arena, counts, StrFormat(arena, "write %S %S", folder, owner), Rules__Place(arena, file, part));
    }
}

// A line of Exceptions.txt: a rule's words, as "up Core Git", how often it may be broken so, once without a number, and after // why.
typedef struct Rules_Exception {
    String key;      // empty for a line that says nothing, or only why
    u32 allowed;
    b32 isCounted;   // it has a number
    String reason;   // with its //
} Rules_Exception;

function b32 Rules__ExceptionLine(String line, Rules_Exception *exception)
{
    *exception = (Rules_Exception){0};
    Index why = StrIndexStr(line, S("//"), SSF_None);
    if (why.exists) {
        exception->reason = Codegen__Trim(StrFrom(line, why.value));
        line = StrFromTo(line, 0, (i64)why.value);
    }
    line = Codegen__Trim(line);
    if (!line.length) return true;
    u64 digits = line.length;
    while (digits && line.value[digits - 1] >= '0' && line.value[digits - 1] <= '9') --digits;
    exception->isCounted = digits < line.length && digits && line.value[digits - 1] == ' ';
    for (u64 i = digits; exception->isCounted && i < line.length; ++i) exception->allowed = exception->allowed * 10 + (u32)(line.value[i] - '0');
    if (!exception->isCounted) exception->allowed = 1;
    exception->key = exception->isCounted ? StrFromTo(line, 0, (i64)digits - 1) : line;
    String kind = StrFromTo(exception->key, 0, (i64)StrIndexChar(exception->key, ' ', SSF_None).value);
    return exception->allowed && (Rules__Is(kind, "up") || Rules__Is(kind, "call") || Rules__Is(kind, "internal") || Rules__Is(kind, "write") || Rules__Is(kind, "long") || Rules__Is(kind, "system"));
}

function String Rules__Meaning(Arena *arena, String key)
{
    switch (key.value[0]) {
    case 'u': return S("the first folder names what the second, in a layer above it, defines. It comes from above as a value, or what needs both belongs above");
    case 'c': return S("calls from one feature to another, which are to get fewer");
    case 'i': return S("a name with two underscores is its folder's own. One that other folders call has a single one, and its prototype in the folder's header");
    case 'w': return S("the first folder writes a field of the second's part of the state. What it is to do is a function of the second's, which its header declares");
    case 'l': return StrFormat(arena, "a function of more than %u lines is to be divided", Rules_FunctionLines);
    default: return S("only the platform layer asks which system it is for. What differs is the answer of a P_ function");
    }
}

// What `files` break of the rules beyond what `exceptions`, the text of Exceptions.txt, allows, a message each. `lowered` gets that text
// with no more allowed than there is, and the reasons kept: where nothing is to come down, the same text.
function ArrayStr Rules_Broken(Arena *arena, Rules_ArrayFile files, String exceptions, String *lowered)
{
    ArrayStr result = {0};
    Rules_Definitions definitions = {0};
    Rules_Counts counts = {0};
    Rules_ArrayToken *tokens = ArenaPushArray(arena, files.header.count, Rules_ArrayToken);
    for (u64 i = 0; i < files.header.count; ++i) {
        tokens[i] = Rules__Tokens(arena, files.v[i].text);
        if (!Rules__Define(arena, &files.v[i], tokens[i], &definitions, &counts)) {
            ArrayPush(arena, result, StrFormat(arena, "%S: its braces do not match when every line is read, those of each branch of an #if too\n", files.v[i].path));
        }
    }
    Rules_Parts parts = {0};
    for (u64 i = 0; i < files.header.count; ++i) if (Rules__Is(files.v[i].path, "Program/App/State.h")) Rules__FindParts(arena, tokens[i], definitions, &parts);
    for (u64 i = 0; i < files.header.count; ++i) {
        Rules__Use(arena, &files.v[i], tokens[i], definitions, &counts);
        Rules__Write(arena, &files.v[i], tokens[i], parts, &counts);
    }

    Rules_Allowed allowed = {0};
    StrBuilder kept = {0};
    u32 number = 0;
    for (u64 at = 0; at < exceptions.length;) {
        u64 end = at;
        while (end < exceptions.length && exceptions.value[end] != '\n') ++end;
        String line = StrFromTo(exceptions, at, (i64)Min(end + 1, exceptions.length));
        at = end + 1;
        ++number;
        u64 ending = line.length;
        while (ending && (line.value[ending - 1] == '\n' || line.value[ending - 1] == '\r')) --ending;
        Rules_Exception exception;
        if (!Rules__ExceptionLine(StrFromTo(line, 0, (i64)ending), &exception)) {
            ArrayPush(arena, result, StrFormat(arena, "Tools/Exceptions.txt:%u: expected a rule's words and a count, as `up Core Git 43`\n", number));
            continue;
        }
        const Rules_Count *found = exception.key.length ? MapsGetPtrNull(counts, exception.key) : NULL;
        u32 count = found ? found->count : 0;
        if (exception.key.length) MapsPut(arena, allowed, exception.key, exception.allowed);
        if (!exception.key.length || count >= exception.allowed) StrBuildStr(arena, &kept, line);
        else if (count) StrBuildF(arena, &kept, "%S %u%s%S%S", exception.key, count, exception.reason.length ? "  " : "", exception.reason, StrFrom(line, ending));
    }
    *lowered = kept.buffer;

    for (u64 i = 0; i < counts.header.count; ++i) {
        String key = counts.v[i].key;
        const Rules_Count *found = &counts.v[i].value;
        u32 most = MapsGet(allowed, u32, key);
        if (found->count <= most) continue;
        StrBuilder message = {0};
        StrBuildF(arena, &message, "%S: %u, where Tools/Exceptions.txt allows %u: %S\n", key, found->count, most, Rules__Meaning(arena, key));
        // Of many, the change that was made tells which are new.
        if (found->count <= Rules_PlacesListed || !most) StrBuildStr(arena, &message, found->places.buffer);
        if (found->count > Rules_PlacesListed && !most) StrBuildF(arena, &message, "    and %u more\n", found->count - Rules_PlacesListed);
        ArrayPush(arena, result, message.buffer);
    }
    return result;
}

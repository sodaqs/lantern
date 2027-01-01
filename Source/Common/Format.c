// Numbers and text for people: sizes, addresses, expressions typed into a number's box.

// The units sizes and counts are shown in and the mark before their tenths, as the shown language writes them. The language sets them, and
// jobs read them too, so they are kept in place rather than pointing into the language's arena.
typedef struct Prog_Unit { char text[16]; u64 length; } Prog_Unit;
typedef enum Prog_UnitKind { Prog_Unit_Bytes, Prog_Unit_Kilobytes, Prog_Unit_Megabytes, Prog_Unit_Gigabytes, Prog_Unit_Terabytes, Prog_Unit_Thousands, Prog_Unit_Millions, Prog_Unit_Count } Prog_UnitKind;
global Prog_Unit Prog_Units[Prog_Unit_Count] = { { "B", 1 }, { "kB", 2 }, { "MB", 2 }, { "GB", 2 }, { "TB", 2 }, { "K", 1 }, { "M", 1 } };
global char Prog_DecimalMark = '.';

function String Prog_UnitText(Prog_UnitKind kind) { return StrMake(Prog_Units[kind].text, Prog_Units[kind].length); }

// Takes the units from the shown language; a number with tenths, "1.5", is translated to show its decimal mark.
function void Prog_UseUnits(void)
{
    local_persist const String english[Prog_Unit_Count] = { TrInit("B"), TrInit("kB"), TrInit("MB"), TrInit("GB"), TrInit("TB"), TrInit("K"), TrInit("M") };
    for (u32 i = 0; i < Prog_Unit_Count; ++i) {
        String shown = Prog_Tr(english[i]);
        if (shown.length >= sizeof(Prog_Units[i].text)) shown = english[i];
        MemCopy(Prog_Units[i].text, shown.value, shown.length);
        Prog_Units[i].length = shown.length;
    }
    String sample = Tr("1.5");
    Prog_DecimalMark = sample.length == 3 && sample.value[0] == '1' && sample.value[2] == '5' ? sample.value[1] : '.';
}

// 1024-based with one decimal, cut rather than rounded, and dropped when zero: "1010 B", "1 kB", "1023.9 kB", "11.7 MB".
// `keepTenths` shows a whole unit's tenth too, as "36.0 GB", so that a size counting up keeps its width.
function String Prog_FormatSizeTenths(Arena *arena, u64 bytes, b32 keepTenths)
{
    if (bytes < 1024) return StrFormat(arena, "%" PRIu64 " %S", bytes, Prog_UnitText(Prog_Unit_Bytes));
    // In whole numbers: the whole units, then the tenths the rest holds.
    // A tenth is the unit over ten cut to a whole byte, which makes the rest of a nearly full unit ten tenths, shown as nine.
    u32 unit = Prog_Unit_Kilobytes, shift = 10;
    while (unit < Prog_Unit_Terabytes && bytes >> (shift + 10)) {
        shift += 10;
        ++unit;
    }
    u64 whole = bytes >> shift, tenths = Min((bytes & ((UINT64_C(1) << shift) - 1)) / ((UINT64_C(1) << shift) / 10), UINT64_C(9));
    return tenths || keepTenths ? StrFormat(arena, "%" PRIu64 "%c%" PRIu64 " %S", whole, Prog_DecimalMark, tenths, Prog_UnitText((Prog_UnitKind)unit)) : StrFormat(arena, "%" PRIu64 " %S", whole, Prog_UnitText((Prog_UnitKind)unit));
}

function String Prog_FormatSize(Arena *arena, u64 bytes) { return Prog_FormatSizeTenths(arena, bytes, false); }

// `text` with every byte but letters, digits and -._~ written as %XX, for a web address.
function String Prog_UrlEncode(Arena *arena, String text)
{
    StrBuilder out = {0};
    for (u64 i = 0; i < text.length; ++i) {
        u8 c = (u8)text.value[i];
        b32 plain = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.' || c == '_' || c == '~';
        if (plain) StrBuildChar(arena, &out, (char)c);
        else StrBuildStr(arena, &out, StrFormat(arena, "%%%02X", c));
    }
    return out.buffer;
}

// The digits at the start of `*text`, which moves past them and one space.
function b32 Prog_TakeNumber(String *text, u64 *value)
{
    u64 at = 0, result = 0;
    while (at < text->length && text->value[at] >= '0' && text->value[at] <= '9' && at < 19) result = result * 10 + (u64)(text->value[at++] - '0');
    if (!at) return false;
    *value = result;
    *text = StrFrom(*text, Min(at + 1, text->length));
    return true;
}

// A whole number, negative after a minus, as a window left of the main display has; as Prog_TakeNumber, past the character after it.
function b32 Prog_TakeSigned(String *text, i64 *value)
{
    b32 minus = text->length && text->value[0] == '-';
    String rest = minus ? StrFrom(*text, 1) : *text;
    u64 number = 0;
    if (!Prog_TakeNumber(&rest, &number) || number > INT32_MAX) return false;
    *value = minus ? -(i64)number : (i64)number;
    *text = rest;
    return true;
}

// `text` without the spaces around it.
function String Prog_TrimSpaces(String text)
{
    while (text.length && text.value[0] == ' ') text = StrFrom(text, 1);
    while (text.length && text.value[text.length - 1] == ' ') --text.length;
    return text;
}

// Arithmetic typed into a number's box, as in Unreal's: numbers, + - * / and parentheses, with the usual precedence and signs in front.
typedef struct Prog__Expression {
    String text;
    u64 at;
    u32 depth;
} Prog__Expression;

function void Prog__ExpressionSkip(Prog__Expression *e)
{
    while (e->at < e->text.length && (e->text.value[e->at] == ' ' || e->text.value[e->at] == '\t')) ++e->at;
}

function b32 Prog__ExpressionSum(Prog__Expression *e, f64 *value);

function b32 Prog__ExpressionAtom(Prog__Expression *e, f64 *value)
{
    Prog__ExpressionSkip(e);
    b32 negative = false;
    while (e->at < e->text.length && (e->text.value[e->at] == '+' || e->text.value[e->at] == '-')) {
        negative ^= e->text.value[e->at++] == '-';
        Prog__ExpressionSkip(e);
    }
    if (e->at < e->text.length && e->text.value[e->at] == '(') {
        if (++e->depth > 32) return false;
        ++e->at;
        if (!Prog__ExpressionSum(e, value)) return false;
        Prog__ExpressionSkip(e);
        --e->depth;
        if (e->at >= e->text.length || e->text.value[e->at] != ')') return false;
        ++e->at;
    } else {
        // Digits with a point or a comma between them, as the decimal separator is typed either way.
        f64 number = 0, scale = 0;
        u64 start = e->at;
        for (; e->at < e->text.length; ++e->at) {
            char c = e->text.value[e->at];
            if (c >= '0' && c <= '9') {
                if (scale > 0) number += (f64)(c - '0') * scale, scale *= 0.1;
                else number = number * 10 + (f64)(c - '0');
            } else if ((c == '.' || c == ',') && scale == 0) {
                scale = 0.1;
            } else {
                break;
            }
        }
        if (e->at == start || (e->at == start + 1 && scale > 0)) return false;
        *value = number;
    }
    if (negative) *value = -*value;
    return true;
}

function b32 Prog__ExpressionTerm(Prog__Expression *e, f64 *value)
{
    if (!Prog__ExpressionAtom(e, value)) return false;
    for (;;) {
        Prog__ExpressionSkip(e);
        if (e->at >= e->text.length || (e->text.value[e->at] != '*' && e->text.value[e->at] != '/')) return true;
        b32 divide = e->text.value[e->at++] == '/';
        f64 right = 0;
        if (!Prog__ExpressionAtom(e, &right) || (divide && right == 0)) return false;
        *value = divide ? *value / right : *value * right;
    }
}

function b32 Prog__ExpressionSum(Prog__Expression *e, f64 *value)
{
    if (!Prog__ExpressionTerm(e, value)) return false;
    for (;;) {
        Prog__ExpressionSkip(e);
        if (e->at >= e->text.length || (e->text.value[e->at] != '+' && e->text.value[e->at] != '-')) return true;
        b32 subtract = e->text.value[e->at++] == '-';
        f64 right = 0;
        if (!Prog__ExpressionTerm(e, &right)) return false;
        *value = subtract ? *value - right : *value + right;
    }
}

function b32 Prog_EvaluateExpression(String text, f64 *value)
{
    Prog__Expression e = { .text = text };
    f64 result = 0;
    if (text.length > 256 || !Prog__ExpressionSum(&e, &result)) return false;
    Prog__ExpressionSkip(&e);
    if (e.at != text.length || !isfinite(result)) return false;
    *value = result;
    return true;
}

// After the pointer rests on a button for a moment, a tip under it with the command the button runs and its hotkeys, fading in.
// "1.5K" for 1599, cut off rather than rounded as sizes are.
function String Prog_FormatCount(Arena *arena, u64 count)
{
    if (count < 1000) return StrFormat(arena, "%" PRIu64, count);
    u64 unit = count < 1000000 ? 1000 : 1000000, tenths = count * 10 / unit;
    String suffix = Prog_UnitText(unit == 1000 ? Prog_Unit_Thousands : Prog_Unit_Millions);
    // A whole number goes without its ".0", as "1M".
    return tenths < 1000 && tenths % 10 ? StrFormat(arena, "%" PRIu64 "%c%" PRIu64 "%S", tenths / 10, Prog_DecimalMark, tenths % 10, suffix) : StrFormat(arena, "%" PRIu64 "%S", tenths / 10, suffix);
}

// At most `most` bytes of `text`, cut where a character starts rather than inside one.
function String Prog_CutUtf8(String text, u64 most)
{
    u64 kept = Min(text.length, most);
    while (kept < text.length && kept && ((u8)text.value[kept] & 0xC0) == 0x80) --kept;
    return StrFromTo(text, 0, (i64)kept);
}

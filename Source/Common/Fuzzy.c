// Finding what was typed in names: without case or accents, word by word, and typed in another keyboard layout.

function u8 Prog__FoldAscii(u8 c)
{
    return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c;
}

// The lowercase form of `c` for matching.
// Accents stay, so "e" does not match "é".
// ponytail: Latin, Greek and Cyrillic only; add a generated case table if other scripts need it.
function rune Prog__FoldRune(rune c)
{
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c < 0xC0) return c;
    if (c <= 0xDE && c != 0xD7) return c + 32;
    if (c >= 0x100 && c <= 0x137 && c != 0x130) return c | 1;
    if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) return c + (c & 1);
    if (c >= 0x14A && c <= 0x177) return c | 1;
    if (c == 0x178) return 0xFF;
    if (c >= 0x391 && c <= 0x3AB && c != 0x3A2) return c + 32;
    if (c >= 0x410 && c <= 0x42F) return c + 32;
    if (c >= 0x400 && c <= 0x40F) return c + 80;
    return c;
}

// Whether the letters of `filter` appear in `name` in order, ignoring case.
// Each letter takes its first occurrence after the previous one.
// `marks`, when not NULL, flags the bytes of `name` that matched.
function b32 Prog_FilterMatch(String name, String filter, u8 *marks)
{
    if (marks) MemZero(marks, name.length);
    u64 at = 0;
    for (u64 from = 0; from < filter.length;) {
        rune want = Prog__FoldRune(StrDecodeUtf8(filter, &from));
        for (;;) {
            if (at >= name.length) return false;
            u64 start = at;
            if (Prog__FoldRune(StrDecodeUtf8(name, &at)) == want) {
                if (marks) for (u64 i = start; i < at; ++i) marks[i] = 1;
                break;
            }
        }
    }
    return true;
}

enum { Prog_FuzzyText = 512, Prog_FuzzyTerm = 64 };

// A text's letters for scoring, decoded once the first term may match it.
typedef struct Prog__FuzzyText {
    String text;
    rune original[Prog_FuzzyText], folded[Prog_FuzzyText];
    u32 offsets[Prog_FuzzyText + 1];  // each letter's first byte, and the end
    u32 count;
    b32 decoded;
} Prog__FuzzyText;

typedef struct Prog__Fuzzy {
    const rune *term, *text, *folded;
    u32 termCount, count, calls;
} Prog__Fuzzy;

// The score for the letters of a term placed at `at` in `text`: placed letters that follow one another, start the text,
// follow a lowercase letter as an uppercase one or follow "_" or a space score; letters before the first, letters left over and gaps cost.
function i32 Prog__FuzzyScore(const Prog__Fuzzy *f, const u32 *at)
{
    i32 score = 100 + ((i32)f->termCount - (i32)f->count) * 3 - (i32)at[0];
    for (u32 i = 0; i < f->termCount; ++i) {
        u32 place = at[i];
        if (i) {
            i32 gap = (i32)(place - at[i - 1]);
            if (gap > 5) score += (5 - gap) * 50;
            if (gap == 1) score += 200;
        }
        if (place == 0) {
            score += 50;
            continue;
        }
        rune previous = f->text[place - 1], current = f->text[place];
        b32 lower = (previous >= 'a' && previous <= 'z') || (previous >= 0xE0 && previous <= 0xFF && previous != 0xF7) || (previous >= 0x430 && previous <= 0x45F);
        if (lower && Prog__FoldRune(current) != current) score += 30;
        if (previous == '_' || previous == ' ') score += 25;
    }
    return score;
}

// Places the term's letters from `placed` on in the text from `from` on, the best of the ways tried.
function b32 Prog__FuzzyPlace(Prog__Fuzzy *f, u32 placed, u32 from, u32 *at, i32 *score)
{
    // It gives up after ten tries.
    if (++f->calls >= 10) return false;
    u32 own[Prog_FuzzyTerm], other[Prog_FuzzyTerm], best[Prog_FuzzyTerm];
    MemCopy(own, at, placed * sizeof(u32));
    b32 retried = false;
    i32 retriedScore = 0;
    for (u32 t = from; placed < f->termCount && t < f->count; ++t) {
        if (f->folded[t] != f->term[placed]) continue;
        // The same letter placed further on instead.
        i32 otherScore = 0;
        MemCopy(other, own, placed * sizeof(u32));
        if (Prog__FuzzyPlace(f, placed, t + 1, other, &otherScore) && (!retried || otherScore > retriedScore)) {
            MemCopy(best, other, f->termCount * sizeof(u32));
            retriedScore = otherScore;
            retried = true;
        }
        own[placed++] = t;
    }
    b32 matched = placed == f->termCount;
    i32 ownScore = matched ? Prog__FuzzyScore(f, own) : 0;
    if (retried && (!matched || retriedScore > ownScore)) {
        MemCopy(at, best, f->termCount * sizeof(u32));
        *score = retriedScore;
        return true;
    }
    if (!matched) return false;
    MemCopy(at, own, f->termCount * sizeof(u32));
    *score = ownScore;
    return true;
}

// The score of one term in `t`, or 0 when it does not hold the term's letters in order; `marks` flags the bytes of the letters placed.
function i32 Prog__FuzzyTerm(Prog__FuzzyText *t, const rune *term, u32 termCount, String termText, u8 *marks)
{
    String text = t->text;
    // Most texts do not hold the letters at all, which this finds without scoring; bytes for a term of ASCII letters, which no other letter folds to.
    b32 ascii = true;
    for (u32 i = 0; i < termCount; ++i) ascii &= term[i] < 0x80;
    if (ascii) {
        u32 found = 0;
        for (u64 i = 0; i < text.length && found < termCount; ++i) found += (rune)Prog__FoldAscii((u8)text.value[i]) == term[found];
        if (found < termCount) return 0;
    } else {
        // A letter beyond ASCII folds to none in it, so a text all of ASCII cannot hold it, which bytes tell sooner than letters.
        b32 wide = false;
        for (u64 i = 0; i < text.length && !wide; ++i) wide = (u8)text.value[i] >= 0x80;
        if (!wide || !Prog_FilterMatch(text, termText, NULL)) return 0;
    }
    if (!t->decoded) {
        for (u64 from = 0; from < text.length && t->count < Prog_FuzzyText;) {
            t->offsets[t->count] = (u32)from;
            t->original[t->count] = StrDecodeUtf8(text, &from);
            t->folded[t->count] = Prog__FoldRune(t->original[t->count]);
            t->offsets[++t->count] = (u32)from;
        }
        t->decoded = true;
    }
    Prog__Fuzzy f = { term, t->original, t->folded, termCount, t->count, 0 };
    u32 places[Prog_FuzzyTerm];
    i32 score = 0;
    if (!Prog__FuzzyPlace(&f, 0, 0, places, &score)) return 0;
    if (marks) for (u32 i = 0; i < termCount; ++i) for (u32 b = t->offsets[places[i]]; b < t->offsets[places[i] + 1]; ++b) marks[b] = 1;
    return score;
}

// The score of a name and its path for `typed`: for each of its space-separated terms, the name's score and three quarters of the path's, rounded, where a text that does not hold the term's letters in order, ignoring case, scores 0.
// A path whose letters lie far apart adds nothing rather than taking from the name's, as "hide ui" scattered through Hide UI's description would rank it under weaker names.
// `nameMarks` and `pathMarks`, when not NULL, flag the bytes of the letters placed.
function i32 Prog_FuzzyScore(String name, String path, String typed, u8 *nameMarks, u8 *pathMarks)
{
    if (nameMarks) MemZero(nameMarks, name.length);
    if (pathMarks) MemZero(pathMarks, path.length);
    Prog__FuzzyText names, paths;
    names.text = name, names.count = 0, names.decoded = false;
    paths.text = path, paths.count = 0, paths.decoded = false;
    rune term[Prog_FuzzyTerm];
    i32 result = 0;
    // Each term's letters in the path, kept only where they add to the score, so that letters lying far apart are not lit.
    // Only a call that marks the path takes the scratch, as the filter's lanes call this for every item.
    Scratch scratch = pathMarks && path.length ? GetScratch() : (Scratch){0};
    u8 *termMarks = scratch.arena ? ArenaPushArray(scratch.arena, path.length, u8) : NULL;
    for (u64 at = 0; at < typed.length;) {
        u32 termCount = 0;
        while (at < typed.length && typed.value[at] == ' ') ++at;
        u64 termStart = at;
        while (at < typed.length && typed.value[at] != ' ') {
            rune c = Prog__FoldRune(StrDecodeUtf8(typed, &at));
            if (termCount < Prog_FuzzyTerm) term[termCount++] = c;
        }
        if (!termCount) continue;
        String termText = StrFromTo(typed, termStart, (i64)at);
        result += Prog__FuzzyTerm(&names, term, termCount, termText, nameMarks);
        if (path.length) {
            if (termMarks) MemZero(termMarks, path.length);
            i32 scaled = (i32)((f32)Prog__FuzzyTerm(&paths, term, termCount, termText, termMarks) * 0.75f + 0.5f);
            result += Max(scaled, 0);
            for (u64 b = 0; termMarks && scaled > 0 && b < path.length; ++b) pathMarks[b] |= termMarks[b];
        }
    }
    if (scratch.arena) ReleaseScratch(scratch);
    return result;
}

// The keys of the US layout that type letters, and what the same keys type in the Russian one.
global const String Prog__LatinKeys = SInit("qwertyuiop[]asdfghjkl;'zxcvbnm,.`QWERTYUIOP{}ASDFGHJKL:\"ZXCVBNM<>~");
global const String Prog__RussianKeys = SInit("йцукенгшщзхъфывапролджэячсмитьбюёЙЦУКЕНГШЩЗХЪФЫВАПРОЛДЖЭЯЧСМИТЬБЮЁ");

// `typed` as the same keys type it in the other of the US and Russian layouts, for text typed with the wrong one on: the letters of either become the other's, and the rest stays.
// Empty when nothing changes.
// ponytail: these two layouts only; the layouts the system has installed would bring the others.
function String Prog_OtherLayout(Arena *arena, String typed)
{
    StrBuilder out = {0};
    b32 changed = false;
    for (u64 at = 0; at < typed.length;) {
        rune c = StrDecodeUtf8(typed, &at), swapped = c;
        for (u64 latin = 0, russian = 0; russian < Prog__RussianKeys.length && swapped == c; ++latin) {
            rune key = StrDecodeUtf8(Prog__RussianKeys, &russian);
            if (c == (rune)(u8)Prog__LatinKeys.value[latin]) swapped = key;
            else if (c == key) swapped = (rune)(u8)Prog__LatinKeys.value[latin];
        }
        changed |= swapped != c;
        u8 bytes[4];
        StrBuildBytes(arena, &out, bytes, StrEncodeUtf8(swapped, bytes));
    }
    return changed ? out.buffer : (String){0};
}

// The palette's score for a label and its description: the better of the text as typed and `other`, it in the other layout (Prog_OtherLayout), whose letters `marks` light when it scored more.
// A match through the other layout scores half, so that one as typed ranks first.
function i32 Prog_PaletteScore(String label, String tooltip, String typed, String other, u8 *labelMarks, u8 *tooltipMarks)
{
    i32 result = Prog_FuzzyScore(label, tooltip, typed, labelMarks, tooltipMarks);
    i32 swapped = other.length ? Prog_FuzzyScore(label, tooltip, other, NULL, NULL) / 2 : 0;
    if (swapped <= result) return result;
    if (labelMarks || tooltipMarks) Prog_FuzzyScore(label, tooltip, other, labelMarks, tooltipMarks);
    return swapped;
}

// Whether the letters of `filter`, or of it typed with the other keyboard layout on (Prog_OtherLayout), appear in `name` in order; `marks` light those of the one that does.
function b32 Prog_FilterMatchEither(String name, String filter, u8 *marks)
{
    if (Prog_FilterMatch(name, filter, marks)) return true;
    Scratch scratch = GetScratch();
    String other = Prog_OtherLayout(scratch.arena, filter);
    b32 result = other.length && Prog_FilterMatch(name, other, marks);
    ReleaseScratch(scratch);
    return result;
}

function i32 Prog_CompareNames(String a, String b)
{
    u64 ai = 0, bi = 0;
    while (ai < a.length && bi < b.length) {
        u8 ac = Prog__FoldAscii((u8)a.value[ai]);
        u8 bc = Prog__FoldAscii((u8)b.value[bi]);
        if (ac >= '0' && ac <= '9' && bc >= '0' && bc <= '9') {
            u64 ae = ai, be = bi;
            while (ae < a.length && a.value[ae] >= '0' && a.value[ae] <= '9') ++ae;
            while (be < b.length && b.value[be] >= '0' && b.value[be] <= '9') ++be;
            u64 az = ai, bz = bi;
            while (az < ae && a.value[az] == '0') ++az;
            while (bz < be && b.value[bz] == '0') ++bz;
            if (ae - az != be - bz) return ae - az < be - bz ? -1 : 1;
            for (u64 i = 0; i < ae - az; ++i) {
                if (a.value[az + i] != b.value[bz + i]) return a.value[az + i] < b.value[bz + i] ? -1 : 1;
            }
            ai = ae;
            bi = be;
        } else {
            if (ac != bc) return ac < bc ? -1 : 1;
            ++ai;
            ++bi;
        }
    }
    if (ai != a.length || bi != b.length) return ai == a.length ? -1 : 1;
    // shortcut: Unicode names use UTF-8 byte order; add locale collation when its behavior is specified.
    u64 count = Min(a.length, b.length);
    for (u64 i = 0; i < count; ++i) {
        if ((u8)a.value[i] != (u8)b.value[i]) return (u8)a.value[i] < (u8)b.value[i] ? -1 : 1;
    }
    return a.length == b.length ? 0 : a.length < b.length ? -1 : 1;
}

function b32 Prog__EqualFolded(String a, String b)
{
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) {
        if (Prog__FoldAscii((u8)a.value[i]) != Prog__FoldAscii((u8)b.value[i])) return false;
    }
    return true;
}

// Whether `needle` appears in `text` as one run, ignoring case: byte by byte for an ASCII needle, else letter by letter as the filter folds them.
function b32 Prog__ContainsFolded(String text, String needle)
{
    b32 ascii = true, wide = false;
    for (u64 i = 0; i < needle.length && ascii; ++i) ascii = (u8)needle.value[i] < 0x80;
    // A letter beyond ASCII folds to none in it, so a text all of ASCII holds no such needle.
    for (u64 i = 0; !ascii && i < text.length && !wide; ++i) wide = (u8)text.value[i] >= 0x80;
    if (!ascii && !wide) return false;
    for (u64 start = 0; !ascii && start < text.length; StrDecodeUtf8(text, &start)) {
        u64 t = start, n = 0;
        b32 same = true;
        while (same && n < needle.length) same = t < text.length && Prog__FoldRune(StrDecodeUtf8(text, &t)) == Prog__FoldRune(StrDecodeUtf8(needle, &n));
        if (same) return true;
    }
    if (!ascii) return false;
    // Its first letter rules out most places at a glance.
    u8 lead = needle.length ? Prog__FoldAscii((u8)needle.value[0]) : 0;
    for (u64 start = 0; start + needle.length <= text.length; ++start) {
        if (needle.length && Prog__FoldAscii((u8)text.value[start]) != lead) continue;
        u64 i = 0;
        while (i < needle.length && Prog__FoldAscii((u8)text.value[start + i]) == Prog__FoldAscii((u8)needle.value[i])) ++i;
        if (i == needle.length) return true;
    }
    return false;
}

// Whether `text` starts with `needle`, apart from case.
function b32 Prog__StartsFolded(String text, String needle)
{
    return text.length >= needle.length && Prog__ContainsFolded(StrFromTo(text, 0, (i64)needle.length), needle);
}

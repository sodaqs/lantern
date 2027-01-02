// The languages: those built in, those in the settings folder, and the template of a new one.

#include "Meta/Strings.meta.h"

// The languages built into Lantern: their names as they call themselves, and their text, as a language file has it.
global const u8 Prog__GermanLanguage[] = {
#embed "../../Resources/Languages/German.lang"
};
global const u8 Prog__SpanishLanguage[] = {
#embed "../../Resources/Languages/Spanish.lang"
};
global const u8 Prog__FrenchLanguage[] = {
#embed "../../Resources/Languages/French.lang"
};
global const u8 Prog__PolishLanguage[] = {
#embed "../../Resources/Languages/Polish.lang"
};
global const u8 Prog__PortugueseLanguage[] = {
#embed "../../Resources/Languages/Portuguese.lang"
};
global const u8 Prog__RussianLanguage[] = {
#embed "../../Resources/Languages/Russian.lang"
};
global const u8 Prog__ChineseLanguage[] = {
#embed "../../Resources/Languages/Chinese.lang"
};

global const struct { String name; String code; const u8 *text; u64 size; } Prog_BuiltInLanguages[] = {
    { NoTrInit("Deutsch"), SInit("de"), Prog__GermanLanguage, sizeof(Prog__GermanLanguage) },
    { SInit("Espa\u00F1ol"), SInit("es"), Prog__SpanishLanguage, sizeof(Prog__SpanishLanguage) },
    { SInit("Fran\u00E7ais"), SInit("fr"), Prog__FrenchLanguage, sizeof(Prog__FrenchLanguage) },
    { NoTrInit("Polski"), SInit("pl"), Prog__PolishLanguage, sizeof(Prog__PolishLanguage) },
    { SInit("Portugu\u00EAs"), SInit("pt"), Prog__PortugueseLanguage, sizeof(Prog__PortugueseLanguage) },
    { SInit("\u0420\u0443\u0441\u0441\u043A\u0438\u0439"), SInit("ru"), Prog__RussianLanguage, sizeof(Prog__RussianLanguage) },
    { SInit("\u7B80\u4F53\u4E2D\u6587"), SInit("zh"), Prog__ChineseLanguage, sizeof(Prog__ChineseLanguage) },
};

// The built-in language the system shows its text in, which is the one chosen until the settings choose another; English for none.
function String Prog_SystemLanguage(void)
{
    local_persist String result;
    local_persist b32 known;
    if (!known) {
        Scratch scratch = GetScratch();
        String code = P_SystemLanguage(scratch.arena);
        for (u64 i = 0; i < CArrayCount(Prog_BuiltInLanguages); ++i) if (StrIsEqual(code, Prog_BuiltInLanguages[i].code)) result = Prog_BuiltInLanguages[i].name;
        ReleaseScratch(scratch);
        known = true;
    }
    return result.length ? result : NoTr("English");
}

// The chosen language's translations by their English text, each ending in a zero for TrF.
global Arena Prog_LanguageArena;

global const char *const Prog_PluralNames[Prog_Plural_Count] = { "", "french", "polish" };

// The next conversion of a format from `*at`, as "%u" or "%.2f", past any "%%"; false at the end.
function b32 Prog__NextConversion(String s, u64 *at, String *conversion)
{
    while (*at < s.length) {
        if (s.value[*at] != '%') {
            ++*at;
            continue;
        }
        if (*at + 1 < s.length && s.value[*at + 1] == '%') {
            *at += 2;
            continue;
        }
        u64 end = *at + 1;
        while (end < s.length && !((s.value[end] >= 'a' && s.value[end] <= 'z') || (s.value[end] >= 'A' && s.value[end] <= 'Z'))) ++end;
        *conversion = StrFromTo(s, *at, (i64)Min(end + 1, s.length));
        *at = end + 1;
        return true;
    }
    return false;
}

// Whether `a` and `b` have the same conversions in the same order, which a translated format must keep.
function b32 Prog__SameConversions(String a, String b)
{
    u64 i = 0, j = 0;
    for (;;) {
        String x = {0}, y = {0};
        b32 more = Prog__NextConversion(a, &i, &x), other = Prog__NextConversion(b, &j, &y);
        if (more != other) return false;
        if (!more) return true;
        if (!StrIsEqual(x, y)) return false;
    }
}

// `text` with each "\\n" a line break, as a language file writes those of its one-line entries.
function String Prog__Unescape(Arena *arena, String text)
{
    char *out = ArenaPushArray(arena, text.length + 1, char);
    u64 length = 0;
    for (u64 i = 0; i < text.length; ++i) {
        b32 brk = text.value[i] == '\\' && i + 1 < text.length && text.value[i + 1] == 'n';
        out[length++] = brk ? '\n' : text.value[i];
        i += brk ? 1 : 0;
    }
    out[length] = 0;
    return StrMake(out, length);
}

// `text` with each line break written "\\n", for a language file.
function String Prog__Escape(Arena *arena, String text)
{
    StrBuilder out = {0};
    for (u64 i = 0; i < text.length; ++i) {
        if (text.value[i] == '\n') StrBuildStr(arena, &out, S("\\n"));
        else StrBuildChar(arena, &out, text.value[i]);
    }
    return out.buffer.value ? out.buffer : S("");
}

// Adds the entries of a language file's `text` over those there: each an English line, then its translation on a line of its own after "= ";
// lines starting with '#' are comments. A translation left empty, or one whose conversions differ from its English text's, is left out; a
// counted text's forms are separated by " | ", each with those conversions.
function void Prog_AddLanguageText(String text)
{
    String english = {0};
    for (u64 at = 0; at < text.length;) {
        Index end = StrIndexChar(StrFrom(text, at), '\n', SSF_CountOnFail);
        String line = StrFromTo(text, at, (i64)(at + end.value));
        at += end.value + 1;
        if (line.length && line.value[line.length - 1] == '\r') --line.length;
        if (line.length > 9 && StrIsEqual(StrFromTo(line, 0, 9), S("# plural:"))) {
            String rule = StrFrom(line, 9);
            while (rule.length && rule.value[0] == ' ') rule = StrFrom(rule, 1);
            while (rule.length && rule.value[rule.length - 1] == ' ') --rule.length;
            for (u32 r = 0; r < Prog_Plural_Count; ++r) if (StrIsEqual(rule, StrFromCStr(Prog_PluralNames[r]))) Prog_LanguagePlural = (Prog_Plural)r;
        }
        if (!line.length || line.value[0] == '#') continue;
        if (line.length >= 1 && line.value[0] == '=') {
            String translation = Prog__Unescape(&Prog_LanguageArena, StrFrom(line, line.length >= 2 && line.value[1] == ' ' ? 2 : 1));
            char *copy = ArenaPushArray(&Prog_LanguageArena, translation.length + 1, char);
            u64 length = 0;
            b32 kept = english.length && translation.length;
            for (u64 from = 0; kept && from <= translation.length;) {
                Index split = StrIndexStr(StrFrom(translation, from), S(" | "), SSF_None);
                String form = StrFromTo(translation, from, split.exists ? (i64)(from + split.value) : (i64)translation.length);
                kept = form.length && Prog__SameConversions(english, form);
                MemCopy(copy + length, form.value, form.length);
                length += form.length;
                copy[length] = 0;
                length += split.exists ? 1 : 0;
                from = split.exists ? from + split.value + 3 : translation.length + 1;
            }
            if (kept) {
                String key = Prog__Unescape(&Prog_LanguageArena, english);
                MapsPut(&Prog_LanguageArena, Prog_LanguageMap, key, StrMake(copy, length));
                if (length == translation.length) MapsPut(&Prog_LanguageArena, Prog_LanguageEnglish, StrMake(copy, length), key);
            }
            english = (String){0};
        } else {
            english = line;
        }
    }
}

// The menu items pinned, hidden and moved, which are kept by the text shown, from the shown language to English or back.
function void Prog__TranslateMenuLists(Prog_State *state, b32 toEnglish)
{
    struct { Arena *arena; ArrayStr *list; } lists[] = { { &state->menu.pinArena, &state->menu.pins }, { &state->menu.hiddenArena, &state->menu.hidden }, { &state->menu.orderArena, &state->menu.order } };
    Scratch scratch = GetScratch();
    for (u32 l = 0; l < CArrayCount(lists); ++l) {
        String *items = ArenaPushArray(scratch.arena, lists[l].list->header.count + 1, String);
        for (u64 i = 0; i < lists[l].list->header.count; ++i) items[i] = toEnglish ? Prog_Untr(lists[l].list->v[i]) : Prog_Tr(lists[l].list->v[i]);
        Prog_SetList(lists[l].arena, lists[l].list, items, lists[l].list->header.count);
    }
    ReleaseScratch(scratch);
}

function void Prog__LoadLanguage(Prog_State *state, String name);

// Makes `name` the language shown: a built-in one, then a custom file of that name in the settings folder over it; English for none.
function void Prog_UseLanguage(Prog_State *state, String name)
{
    Prog__TranslateMenuLists(state, true);
    Prog__LoadLanguage(state, name);
    Prog__TranslateMenuLists(state, false);
    Prog_UseUnits();
    String code = {0};
    for (u64 i = 0; i < CArrayCount(Prog_BuiltInLanguages); ++i) if (StrIsEqual(name, Prog_BuiltInLanguages[i].name)) code = Prog_BuiltInLanguages[i].code;
    P_SetTypeWords(code, Tr("Folder"), Tr("File"), StrFromCStr(TrF("%S file")));
}

function void Prog__LoadLanguage(Prog_State *state, String name)
{
    ArenaClear(&Prog_LanguageArena);
    Prog_LanguageMap = (typeof(Prog_LanguageMap)){0};
    Prog_LanguageEnglish = (typeof(Prog_LanguageEnglish)){0};
    Prog_LanguagePlural = Prog_Plural_Forms;
    ArenaClear(&Prog__CommandTextArena);
    MemZero(Prog__CommandTexts, sizeof(Prog__CommandTexts));
    if (!name.length || Prog_EqualFolded(name, S("English"))) return;
    for (u64 i = 0; i < CArrayCount(Prog_BuiltInLanguages); ++i) {
        if (StrIsEqual(name, Prog_BuiltInLanguages[i].name)) Prog_AddLanguageText(StrMake((const char *)Prog_BuiltInLanguages[i].text, Prog_BuiltInLanguages[i].size));
    }
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    String text = {0};
    if (P_ReadFile(scratch.arena, Prog_JoinPath(scratch.arena, state->configDirectory, StrFormat(scratch.arena, "%S.lang", name)), &text)) Prog_AddLanguageText(text);
    ReleaseScratch(scratch);
}

// Any other name than English's and a built-in language's is a custom language's.
function b32 Prog_LanguageIsCustom(String name)
{
    b32 result = name.length && !Prog_EqualFolded(name, S("English"));
    for (u64 i = 0; i < CArrayCount(Prog_BuiltInLanguages); ++i) result &= !StrIsEqual(name, Prog_BuiltInLanguages[i].name);
    return result;
}

// The custom languages in the settings folder by name, those named as a built-in one left out, as they only add to it.
function void Prog_ListLanguages(Prog_State *state)
{
    ArenaClear(&state->languages.arena);
    state->languages.names = (ArrayStr){0};
    if (!state->configDirectory.length) return;
    Scratch scratch = GetScratch();
    P_DirectoryResult listing = P_EnumerateDirectory(scratch.arena, state->configDirectory, NULL);
    for (u64 i = 0; i < listing.files.header.count; ++i) {
        String file = listing.files.v[i].name;
        if (listing.files.v[i].kind != P_FileKind_File || file.length <= 5 || !Prog_EqualFolded(StrFrom(file, file.length - 5), S(".lang"))) continue;
        String name = StrFromTo(file, 0, (i64)file.length - 5);
        if (Prog_LanguageIsCustom(name)) ArrayPush(&state->languages.arena, state->languages.names, StrCopy(&state->languages.arena, name));
    }
    ReleaseScratch(scratch);
}

// A language file of every translatable string, each with the shown language's translation where it has one, for a translation of one's own.
function String Prog_LanguageTemplate(Arena *arena, String name)
{
    StrBuilder text = {0};
    StrBuildStr(arena, &text, StrFormat(arena, "# Lantern language: %S\n"
                                               "# Each entry is Lantern's English text on one line and its translation on the next, after \"= \".\n"
                                               "# An entry left empty shows in English. Keep the %%u, %%S and other conversions of a line, in their order.\n"
                                               "# Saved, the file applies at once while this language is chosen in Settings.\n", name));
    // The rule the shown language counts by, which a translation into another may change: "french", for two forms with 0 counted as one,
    // or "polish", for three told apart as Polish does.
    if (Prog_LanguagePlural != Prog_Plural_Forms) StrBuildStr(arena, &text, StrFormat(arena, "# plural: %s\n", Prog_PluralNames[Prog_LanguagePlural]));
    StrBuildStr(arena, &text, S("\n"));
    for (u64 i = 0; i + 1 < CArrayCount(Prog_Strings); ++i) {
        String english = StrFromCStr(Prog_Strings[i]), shown = Prog_Tr(english);
        StrBuildStr(arena, &text, StrFormat(arena, "%S\n= %S\n\n", Prog__Escape(arena, english), shown.value == english.value ? S("") : Prog__Escape(arena, shown)));
    }
    StrBuildStr(arena, &text, S("# Counted texts: one form for every count, or the forms for one and for the rest, or for one, a few and many as Russian has, separated by \" | \".\n"
                                "# A \"# plural: french\" line at the top counts 0 as one; \"# plural: polish\" tells three forms apart as Polish does.\n\n"));
    for (u64 i = 0; i + 1 < CArrayCount(Prog_PluralStrings); ++i) {
        String english = StrFromCStr(Prog_PluralStrings[i]), shown = Prog_Tr(english);
        StrBuildStr(arena, &text, StrFormat(arena, "%S\n= ", english));
        for (u64 c = 0; shown.value != english.value && c < shown.length; ++c) {
            if (shown.value[c]) StrBuildChar(arena, &text, shown.value[c]);
            else StrBuildStr(arena, &text, S(" | "));
        }
        StrBuildStr(arena, &text, S("\n\n"));
    }
    return text.buffer;
}

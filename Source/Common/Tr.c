// The text shown for the English one in the chosen language.

global struct { MapHeader header; struct { String key; String value; } *v; } Prog_LanguageMap;
// The English text of each translation, for what is saved by the text shown, as the menus' items are.
// ponytail: two English texts translated alike come back as the one put last; files of names, not texts, if that ever matters.
global struct { MapHeader header; struct { String key; String value; } *v; } Prog_LanguageEnglish;

function String Prog_Tr(String english)
{
    if (!Prog_LanguageMap.header.count) return english;
    String *found = MapsGetPtrNull(Prog_LanguageMap, english);
    return found ? *found : english;
}

function String Prog_Untr(String shown)
{
    if (!Prog_LanguageEnglish.header.count) return shown;
    String *found = MapsGetPtrNull(Prog_LanguageEnglish, shown);
    return found ? *found : shown;
}

function const char *Prog_TrFormat(const char *english)
{
    String found = Prog_Tr(StrFromCStr(english));
    return found.value;
}

global Prog_Plural Prog_LanguagePlural;

// The format of a counted text for `count`: a translation lists its forms apart by zeros, as its file separates them by " | ", and the
// language's rule picks one.
function const char *Prog_TrPlural(u64 count, const char *one, const char *other)
{
    String found = Prog_Tr(StrFromCStr(other));
    if (found.value == other) return count == 1 ? one : other;
    u32 forms = 1;
    for (u64 i = 0; i < found.length; ++i) forms += found.value[i] == 0;
    u64 last = count % 10, tens = count % 100;
    b32 few = last >= 2 && last <= 4 && (tens < 12 || tens > 14);
    u32 form = forms == 1 ? 0
             : forms == 2 ? (Prog_LanguagePlural == Prog_Plural_French ? count > 1 : count != 1)
             : Prog_LanguagePlural == Prog_Plural_Polish ? (count == 1 ? 0 : few ? 1 : 2)
             : (last == 1 && tens != 11 ? 0 : few ? 1 : 2);
    const char *result = found.value;
    while (form--) result += strlen(result) + 1;
    return result;
}

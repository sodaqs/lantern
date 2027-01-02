// Widgets/: what the views are put together from.

// An icon's name breaks after a space, dash, dot or underscore that fits, or where the room runs out, and its last line is ellipsized.
function void TestIconNameWrap(void)
{
    Arena arena = {0};
    String lines[2];
    // The test font is 8 pixels a character, so 80 pixels hold ten.
    Check(Prog_WrapName(&arena, &TestUIFont, S("short.txt"), 80, lines, 2) == 1 && StrIsEqual(lines[0], S("short.txt")));
    Check(Prog_WrapName(&arena, &TestUIFont, S("A rather long name"), 80, lines, 2) == 2 && StrIsEqual(lines[0], S("A rather")) && StrIsEqual(lines[1], S("long name")));
    Check(Prog_WrapName(&arena, &TestUIFont, S("report-2026-final.pdf"), 80, lines, 2) == 2 && StrIsEqual(lines[0], S("report-")) && StrIsEqual(lines[1], S("2026-fi...")));
    Check(Prog_WrapName(&arena, &TestUIFont, S("Supercalifragilistic"), 80, lines, 2) == 2 && StrIsEqual(lines[0], S("Supercalif")) && StrIsEqual(lines[1], S("ragilistic")));
    ArenaRelease(&arena);
}

// A sentence breaks at its spaces, and inside a word only where the word is longer than a line, as a path or a Chinese sentence is.
function void TestSentenceWrap(void)
{
    Arena arena = {0};
    String lines[4];
    Check(Prog_WrapLines(&arena, &TestUIFont, S("The disk is full"), 80, 80, lines, 4) == 2 && StrIsEqual(lines[0], S("The disk")) && StrIsEqual(lines[1], S("is full")));
    Check(Prog_WrapLines(&arena, &TestUIFont, S("No C:/Supercalifragilistic here"), 80, 80, lines, 4) == 4 && StrIsEqual(lines[0], S("No C:/Supe")) &&
          StrIsEqual(lines[1], S("rcalifragi")) && StrIsEqual(lines[2], S("listic")) && StrIsEqual(lines[3], S("here")));
    Check(Prog_WrapLines(&arena, &TestUIFont, S("Supercalifragilistic"), 80, 80, lines, 1) == 1 && StrIsEqual(lines[0], S("Superca...")));
    // The first line may be shorter, and no letter is cut in two where not even one fits.
    Check(Prog_WrapLines(&arena, &TestUIFont, S("Copy failed"), 24, 80, lines, 4) == 2 && StrIsEqual(lines[0], S("Cop")) && StrIsEqual(lines[1], S("y failed")));
    Check(Prog_WrapLines(&arena, &TestUIFont, S("\u6587\u4EF6"), 1, 1, lines, 4) == 2 && StrIsEqual(lines[1], S("\u4EF6")));
    ArenaRelease(&arena);
}

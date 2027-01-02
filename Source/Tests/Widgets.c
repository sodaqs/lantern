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

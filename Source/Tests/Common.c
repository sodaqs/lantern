// Common/: what needs neither the state nor a window.

// The folder a path is in, a drive's and a share's root being their own, and names compared with the numbers in them as numbers.
function void TestPaths(void)
{
    Check(StrIsEqual(Prog_ParentPath(S("/")), S("/")));
    Check(StrIsEqual(Prog_ParentPath(S("/alpha/beta/")), S("/alpha")));
    Check(StrIsEqual(Prog_ParentPath(S("C:/")), S("C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("C:/alpha")), S("C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("//host/share/")), S("//host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//host/share/folder")), S("//host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/C:/")), S("//?/C:/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/UNC/host/share/folder")), S("//?/UNC/host/share/")));
    Check(StrIsEqual(Prog_ParentPath(S("//?/uNc/host/share/folder")), S("//?/uNc/host/share/")));
    Check(!Prog_ParentPath((String){0}).length);
    Check(Prog_CompareNames(S("file2.txt"), S("file10.txt")) < 0);
    Check(Prog_CompareNames(S("file10.txt"), S("file2.txt")) > 0);
    Check(Prog_CompareNames(S("file9"), S("file1844674407370955161600")) < 0);
    Check(Prog_CompareNames(S("file1000000000000000000001"), S("file1000000000000000000002")) < 0);
    Check(Prog_CompareNames(S("same"), S("same")) == 0);
    Check(Prog_CompareNames(S("Item2"), S("item10")) < 0);
    // Paths that differ only in case are the same where the system says so, and two on Linux.
    Check(Prog_SamePath(S("/home/Music/"), S("/home/music")) == P_PathsIgnoreCase() && Prog_SamePath(S("/home/Music/"), S("/home/Music")));
    Check(Prog_PathsEqual(S("Music"), S("music")) == P_PathsIgnoreCase() && Prog_PathsEqual(S("Music"), S("Music")));
    // Text cut short is cut where a character starts.
    Check(Prog_CutUtf8(S("aéb"), 2).length == 1 && Prog_CutUtf8(S("aéb"), 3).length == 3 && Prog_CutUtf8(S("ab"), 9).length == 2);
}

// Arithmetic typed into a slider's box, worked out; what does not read is none.
function void TestExpressions(void)
{
    f64 worked = 0;
    Check(Prog_EvaluateExpression(S("2*2"), &worked) && worked == 4);
    Check(Prog_EvaluateExpression(S(" 1 + 2 * (3 - 1) / 4 "), &worked) && worked == 2);
    Check(Prog_EvaluateExpression(S("-(2.5+0,5)"), &worked) && worked == -3);
    Check(Prog_EvaluateExpression(S("--3"), &worked) && worked == 3);
    Check(!Prog_EvaluateExpression(S(""), &worked) && !Prog_EvaluateExpression(S("1/0"), &worked) && !Prog_EvaluateExpression(S("2*"), &worked));
    Check(!Prog_EvaluateExpression(S("(1+2"), &worked) && !Prog_EvaluateExpression(S("abc"), &worked) && !Prog_EvaluateExpression(S("."), &worked));
}

// Counts and sizes as they are shown.
function void TestSizes(void)
{
    Arena arena = {0};
    Check(StrIsEqual(Prog_FormatCount(&arena, 999), S("999")) && StrIsEqual(Prog_FormatCount(&arena, 1599), S("1.5K")));
    Check(StrIsEqual(Prog_FormatCount(&arena, 250000), S("250K")) && StrIsEqual(Prog_FormatCount(&arena, 3210000), S("3.2M")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 0), S("0 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1010), S("1010 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1024), S("1 kB")));
    // A size counting up keeps its tenths, so that it holds its width.
    Check(StrIsEqual(Prog_FormatSizeTenths(&arena, 1024, true), S("1.0 kB")) && StrIsEqual(Prog_FormatSizeTenths(&arena, 1010, true), S("1010 B")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1200), S("1.1 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1842), S("1.8 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 2047), S("1.9 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 9420), S("9.2 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 2097151), S("1.9 MB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 150000), S("146.4 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 1048575), S("1023.9 kB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, 3200000), S("3 MB")));
    Check(StrIsEqual(Prog_FormatSize(&arena, UINT64_C(12268339)), S("11.7 MB")));
    ArenaRelease(&arena);
}

// Go To scores, worked out by hand from its rules.
function void TestGoToScore(void)
{
    Check(Prog_FuzzyScore(S("Downloads"), (String){0}, S("down"), NULL, NULL) == 735);
    Check(Prog_FuzzyScore(S("Someone12\\Downloads"), (String){0}, S("DOWN"), NULL, NULL) == 645);
    Check(Prog_FuzzyScore(S("Windows NT"), (String){0}, S("down"), NULL, NULL) == 504);
    Check(Prog_FuzzyScore(S("Downloads\\That"), (String){0}, S("down"), NULL, NULL) == 720);
    Check(Prog_FuzzyScore(S("That"), (String){0}, S("down"), NULL, NULL) == 0);
    // Each word scores on its own, and the later "n" right after the space beats the earlier one.
    Check(Prog_FuzzyScore(S("Windows NT"), (String){0}, S("win nt"), NULL, NULL) == 529 + 293);
    // The filter's cases, in order: the best place of the letters, and its folder in a listing of the subfolders.
    u8 marks[16];
    Check(Prog_EntryScore(S("abc.txt"), S("abc"), NULL) == 538);
    Check(Prog_EntryScore(S("aXbXc_abc.txt"), S("abc"), marks) == 489 && !marks[0] && marks[6] && marks[7] && marks[8] && !marks[9]);
    Check(Prog_EntryScore(S("xxabc.txt"), S("abc"), NULL) == 480 && Prog_EntryScore(S("a1b2c3.txt"), S("abc"), NULL) == 129);
    Check(Prog_EntryScore(S("a_________b_________c.txt"), S("abc"), NULL) <= 0);
    Check(Prog_EntryScore(S("act.txt"), S("c a"), NULL) == 213 && Prog_EntryScore(S("abc.txt"), S("c a"), NULL) == 212);
    Check(Prog_EntryScore(S("abc/zzz.txt"), S("abc"), marks) == 413 && marks[0] && marks[2] && !marks[3] && !marks[4]);
}

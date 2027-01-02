// Tools/: the table generator and the check of the architecture's rules.

#define CodegenNoMain
#include "Tools/Codegen.c"

function b32 TestCodegenContains(String haystack, String needle)
{
    return StrIndexStr(haystack, needle, SSF_None).exists;
}

function void TestCodegenParse(void)
{
    Arena arena = {0};
    String input = S(
        "// comment\n"
        "command Open {\r\n"
        "    label   = \"Open^enter,run\"\n"
        "    tooltip = \"Open it.\"\n"
        "    hotkey  = \"Enter\"\n"
        "    hotkey  = \"Ctrl+Shift+0\"\n"
        "    repeat  = \"false\"\n"
        "}\n"
        "\n"
        "command Internal {\n"
        "}");
    Codegen_ArrayCommand commands = {0};
    String error = {0};
    Check(Codegen_ParseCommands(&arena, input, &commands, &error));
    Check(commands.header.count == 2);
    if (commands.header.count == 2) {
        Codegen_Command *open = &commands.v[0];
        Check(StrIsEqual(open->name, S("Open")) && StrIsEqual(open->label, S("Open")) && StrIsEqual(open->aliases, S("enter,run")));
        Check(StrIsEqual(open->tooltip, S("Open it.")) && open->noRepeat && open->hotkeys.header.count == 2);
        Check(StrIsEqual(open->hotkeys.v[1].key, S("0")) && open->hotkeys.v[1].mods == (KeyMod_Control | KeyMod_Shift));
        Check(StrIsEqual(commands.v[1].name, S("Internal")) && commands.v[1].label.length == 0);
    }

    String output = Codegen_EmitCommands(&arena, commands);
    Check(TestCodegenContains(output, S("    Prog_CommandKind_Open,\n    Prog_CommandKind_Internal,\n    Prog_CommandKind_Count,")));
    Check(TestCodegenContains(output, S("[Prog_CommandKind_Open] = { .name = { \"Open\", 4 }, .label = { \"Open\", 4 }, "
                                        ".aliases = { \"enter,run\", 9 }, .tooltip = { \"Open it.\", 8 }, .noRepeat = true },")));
    Check(TestCodegenContains(output, S("[Prog_CommandKind_Internal] = { .name = { \"Internal\", 8 } },")));
    Check(TestCodegenContains(output, S("{ .key = Key_0, .mods = KeyMod_Control | KeyMod_Shift, .command = Prog_CommandKind_Open }")));
    Check(TestCodegenContains(output, S("{ .key = Key_Enter, .mods = 0, .command = Prog_CommandKind_Open }")));

    // A sequence keeps its first key, and a scope lets another command take the same key.
    {
        Codegen_ArrayCommand scoped = {0};
        Check(Codegen_ParseCommands(&arena, S("command A {\n    hotkey = \"G G\"\n    hotkey = \"Tab\"\n}\ncommand B {\n    hotkey = \"Tab\"\n    scope = \"Rename\"\n}"), &scoped, &error));
        String emitted = Codegen_EmitCommands(&arena, scoped);
        Check(TestCodegenContains(emitted, S("{ .key = Key_G, .mods = 0, .lead = Key_G, .command = Prog_CommandKind_A }")));
        Check(TestCodegenContains(emitted, S(".scope = Prog_HotkeyScope_Rename }")));
    }

    // Each command names its function, its own unless Commands.txt says another, and what says whether it can be done; each is declared once.
    {
        Codegen_ArrayCommand handled = {0};
        Check(Codegen_ParseCommands(&arena, S("command A {\n    available = \"Prog_CanMove\"\n}\ncommand B {\n    handler = \"A\"\n    available = \"Prog_CanMove\"\n}\ncommand C {\n}"), &handled, &error));
        String emitted = Codegen_EmitHandlers(&arena, handled);
        Check(TestCodegenContains(emitted, S("\nfunction void Prog_OnA(Prog_State *state, const Prog_Command *command);\nfunction b32 Prog_CanMove(const Prog_State *state, Prog_CommandKind kind);\n"
                                             "function void Prog_OnC(Prog_State *state, const Prog_Command *command);\n\n")));
        Check(TestCodegenContains(emitted, S("    [Prog_CommandKind_A] = { Prog_OnA, Prog_CanMove },\n    [Prog_CommandKind_B] = { Prog_OnA, Prog_CanMove },\n    [Prog_CommandKind_C] = { Prog_OnC, NULL },\n};\n")));
    }

    // The translatable strings are the literals of Tr, TrF and TrInit as written, each once, and TrN's other form; neither a macro's own #define nor a
    // longer name counts.
    {
        ArrayStr strings = {0}, plurals = {0};
        Codegen_CollectStrings(&arena, S("#define Tr(text) Prog_Tr(S(text))\nx = Tr(\"Open\"); y = TrF(\"%u \\\"items\\\"\"); z = TrInit(\"Open\"); w = NoTr(\"Skip\");\n"
                                         "v = TrN(Count(a), \"%S file\", \"%S files\"); u = TrN(1, \"%S file\", \"%S files\");\n"), &strings, &plurals);
        Check(strings.header.count == 2 && StrIsEqual(strings.v[0], S("Open")) && StrIsEqual(strings.v[1], S("%u \\\"items\\\"")));
        Check(plurals.header.count == 1 && StrIsEqual(plurals.v[0], S("%S files")));
        // Text that looks shown to the user fails the build unless translated or kept with NoTr, and comments and keys pass.
        // A word alone fails as a string made of it, but not as a block's key, a word compared with or a bare literal of a table.
        ArrayStr untranslated = Codegen_UntranslatedStrings(&arena, S("a = S(\"Shown text\");\nb = Tr(\"Shown text\"); c = NoTr(\"Kept text\"); d = S(\"Word\");\n"
                                                                     "// \"Comment text\"\ne = TrN(n, \"One file\", \"Many files\"); f = S(\"Key/Name\"); g = StrFormat(x, \"Moved %u items\", n);\n"
                                                                     "h = UI_KeyFromStr(k, S(\"Close\")); i = StrIsEqual(n, S(\"Desktop\")); j = { \"Escape\" }; l = Tr(\"Copy\"); o = NoTrInit(\"Kept\");\n"));
        Check(untranslated.header.count == 3 && StrIsEqual(untranslated.v[0], S("1: Shown text")) && StrIsEqual(untranslated.v[1], S("2: Word")) &&
              StrIsEqual(untranslated.v[2], S("4: Moved %u items")));
        Check(TestCodegenContains(Codegen_EmitStrings(&arena, strings, plurals), S("    \"Open\",\n")));
    }

    // Each malformed input reports the offending line.
    struct { String input; String error; } failures[] = {
        { S("comand Open {\n}"), S("line 1: expected `command Name {`") },
        { S("command 1Open {\n}"), S("line 1: command names are letters and digits") },
        { S("command A {\n}\ncommand A {\n}"), S("line 3: duplicate command") },
        { S("command A {\n    label = Open\n}"), S("line 2: expected `key = \"value\"` without quotes or backslashes inside the value") },
        { S("command A {\n    colour = \"red\"\n}"), S("line 2: unknown key; expected label, tooltip, hotkey, repeat, scope, handler or available") },
        { S("command A {\n    hotkey = \"Ctrl+Ctrl+A\"\n}"), S("line 2: hotkeys look like \"Ctrl+Shift+Key\"") },
        { S("command A {\n    repeat = \"maybe\"\n}"), S("line 2: repeat is \"true\" or \"false\"") },
        { S("command A {\n"), S("line 1: missing `}` for command A") },
        { S("command A {\n    hotkey = \"F5\"\n}\ncommand B {\n    hotkey = \"F5\"\n}"), S("hotkey F5 is bound twice (A, B)") },
        { S("command A {\n    scope = \"Browser\"\n}"), S("line 2: scope is \"Text\", \"Rename\", \"GoTo\", \"Files\" or \"Global\"") },
        { S("command A {\n    handler = \"Prog_OnA\"\n}"), S("line 2: a handler is letters and digits, the rest of Prog_On<handler>") },
        { S("command A {\n    available = \"CanPaste\"\n}"), S("line 2: available names a function, as Prog_CanPaste") },
    };
    for (u32 i = 0; i < CArrayCount(failures); ++i) {
        Codegen_ArrayCommand ignored = {0};
        String message = {0};
        Check(!Codegen_ParseCommands(&arena, failures[i].input, &ignored, &message));
        Check(StrIsEqual(message, failures[i].error));
    }
    ArenaRelease(&arena);
}

// What the rules' check says of `files`, a path and its text in turn, with `exceptions` allowed: its messages one after another.
function String TestRulesBroken(Arena *arena, const String *files, u32 count, String exceptions, String *lowered)
{
    Rules_ArrayFile list = {0};
    for (u32 i = 0; i + 1 < count; i += 2) ArrayPush(arena, list, ((Rules_File){ .path = files[i], .text = files[i + 1] }));
    ArrayStr broken = Rules_Broken(arena, list, exceptions, lowered);
    StrBuilder result = {0};
    for (u64 i = 0; i < broken.header.count; ++i) StrBuildStr(arena, &result, broken.v[i]);
    return result.buffer;
}

function void TestRules(void)
{
    Arena arena = {0};
    String lowered = {0};

    // What a layer names of one above it, and what a feature calls of another's. Comments, literals, fields and a macro of the file's own
    // are no uses, nor is the types' place in App/State.h to Core and the features.
    const String tree[] = {
        S("Program/Git/Git.h"), S("typedef struct Prog_Repo {\n    u32 count;\n} Prog_Repo;\nfunction void Prog_GitPull(void);\n"),
        S("Program/Git/Git.c"), S("#define Prog_Piece(x) \\\n    (x)\nenum { Prog_Git_A, Prog_Git_B = 2 };\nfunction void Prog_GitPull(void)\n{\n}\n"),
        S("Program/Browser/Browser.c"), S("function void Prog_Reload(void) {}\n"),
        S("Program/App/State.h"), S("typedef struct Prog_State { u32 Prog_GitPull; } Prog_State;\n"),
        S("Program/Core/Jobs.c"), S("function void Prog_Take(Prog_State *state)\n{\n    Prog_GitPull(); // Prog_GitPull\n    u32 b = Prog_Git_B;\n}\n"),
        S("Program/Sidebar/Sidebar.c"), S("#define Prog_Piece(x) x\nfunction void Prog_Side(Prog_Repo *repo) { Prog_Piece(1); Prog_Reload(); Prog_GitPull(); }\n"),
        S("Widgets/Button.c"), S("/* Prog_GitPull\n*/ function void Prog_Button(void)\n{\n    x.Prog_GitPull = S(\"Prog_GitPull\");\n    y->Prog_GitPull = (Prog_State *)0;\n}\n"),
    };
    String said = TestRulesBroken(&arena, tree, CArrayCount(tree), (String){0}, &lowered);
    Check(TestCodegenContains(said, S("up Core Git: 2, where Tools/Exceptions.txt allows 0")));
    Check(TestCodegenContains(said, S("    Program/Core/Jobs.c:3 Prog_GitPull\n    Program/Core/Jobs.c:4 Prog_Git_B\n")));
    Check(TestCodegenContains(said, S("call Sidebar Git: 1,")));
    Check(TestCodegenContains(said, S("up Widgets App: 1,")) && TestCodegenContains(said, S("    Widgets/Button.c:5 Prog_State\n")));
    Check(!TestCodegenContains(said, S("Browser")) && !TestCodegenContains(said, S("Prog_Piece")) && !TestCodegenContains(said, S("up Widgets Git")));

    // What the exceptions allow passes, and they come down to what there is, with their reasons.
    String exact = S("// Why.\n\nup Core Git 2\ncall Sidebar Git 1  // soon\nup Widgets App 1\n");
    Check(!TestRulesBroken(&arena, tree, CArrayCount(tree), exact, &lowered).length && StrIsEqual(lowered, exact));
    String wide = S("// Why.\r\n\r\nup Core Git 7  // until then\r\ncall Sidebar Git 1\r\ncall Git Sidebar 4\r\nup Widgets App 1\r\n");
    Check(!TestRulesBroken(&arena, tree, CArrayCount(tree), wide, &lowered).length);
    Check(StrIsEqual(lowered, S("// Why.\r\n\r\nup Core Git 2  // until then\r\ncall Sidebar Git 1\r\nup Widgets App 1\r\n")));
    Check(TestCodegenContains(TestRulesBroken(&arena, tree, CArrayCount(tree), S("up Core Git 1\ncall Sidebar Git 1\nup Widgets App 1\n"), &lowered),
                              S("up Core Git: 2, where Tools/Exceptions.txt allows 1")));
    Check(TestCodegenContains(TestRulesBroken(&arena, tree, CArrayCount(tree), S("\nupward Core Git 1\n"), &lowered), S("Tools/Exceptions.txt:2: expected")));

    // Another folder's internal names, a system named above the platform layer, and a function of more than 200 lines.
    StrBuilder text = {0};
    StrBuildCStr(&arena, &text, "#if defined(_WIN32)\n#endif\nfunction void Prog_Long(void)\n{\n");
    for (u32 i = 0; i < 197; ++i) StrBuildCStr(&arena, &text, "    Prog_Short();\n");
    u64 head = text.buffer.length;
    StrBuildCStr(&arena, &text, "    Prog__Own();\n}\n");
    const String more[] = {
        S("Win/WinFiles.c"), S("#if defined(_WIN32)\n#endif\nfunction void P__Own(void) {}\n"),
        S("Common/Paths.c"), S("function void Prog__Own(void) { P__Own(); }\n"),
        S("Formats/Zip.c"), text.buffer,
    };
    said = TestRulesBroken(&arena, more, CArrayCount(more), (String){0}, &lowered);
    Check(TestCodegenContains(said, S("internal Common Platform: 1,")) && TestCodegenContains(said, S("internal Formats Common: 1,")));
    Check(TestCodegenContains(said, S("system Formats/Zip.c: 1,")) && !TestCodegenContains(said, S("system Win")));
    Check(TestCodegenContains(said, S("long Prog_Long: 1,")) && TestCodegenContains(said, S("    Formats/Zip.c:3, 201 lines\n")));
    const String shorter[] = { S("Formats/Zip.c"), StrFormat(&arena, "%S}\n", StrFromTo(text.buffer, 0, (i64)head)) };
    Check(!TestCodegenContains(TestRulesBroken(&arena, shorter, CArrayCount(shorter), (String){0}, &lowered), S("long ")));

    // A field of another feature's part of the state written, in each way there is, and not one read, compared, of the feature's own part or of
    // something else of the same name. In a list in a part, as a panel's tabs, the part is that of the list's own.
    const String parts[] = {
        S("UI/UI.h"), S("typedef struct UI_Context { u32 frame; } UI_Context;\n"),
        S("Program/Git/Git.h"), S("typedef struct Prog_GitState { u32 pulls, flags[2]; } Prog_GitState;\ntypedef struct Prog_GitPanel { u32 status; } Prog_GitPanel;\n"),
        S("Program/Browser/Browser.h"), S("typedef struct Prog_BrowserPanel { u32 rect; } Prog_BrowserPanel;\n"),
        S("Program/App/State.h"), S("#define Prog_PanelFields(X) X(Prog_GitPanel, gitPanel) X(Prog_BrowserPanel, panel)\n"
                                    "typedef struct Prog_State {\n    UI_Context ui;\n    Prog_GitState git;\n    Prog_PanelFields(Prog__Field)\n} Prog_State;\n"),
        S("Program/Git/Git.c"), S("function void Prog_GitPull(Prog_State *state)\n{\n    ++state->git.pulls;\n}\n"),
        S("Program/Sidebar/Sidebar.c"), S("function void Prog_Side(Prog_State *state)\n{\n    state->git.pulls = 1;\n    state->git.pulls |= 2;\n    state->git.pulls <<= 1;\n"
                                          "    state->git.flags[state->git.pulls]++;\n    --state->git.pulls;\n    u32 a = state->git.pulls == 1 || state->git.pulls <= 2;\n"
                                          "    a = state->git.pulls + state->git.flags[a = 1];\n    state->ui.frame = a;\n    result->git[a] = state->git.pulls - -a;\n}\n"),
        S("Program/Menus/Menu.c"), S("function void Prog_Menu(Prog_State *state)\n{\n    state->panel.tabs[1].gitPanel.status = 1, state->panel.git.count = 1;\n}\n"),
        S("UI/Draw.c"), S("function void UI_Draw(void)\n{\n    theme.git.a = 1;\n}\n"),
    };
    said = TestRulesBroken(&arena, parts, CArrayCount(parts), (String){0}, &lowered);
    Check(TestCodegenContains(said, S("write Sidebar Git: 5,")) && TestCodegenContains(said, S("    Program/Sidebar/Sidebar.c:3 git\n    Program/Sidebar/Sidebar.c:4 git\n"
                                                                                              "    Program/Sidebar/Sidebar.c:5 git\n    Program/Sidebar/Sidebar.c:6 git\n    Program/Sidebar/Sidebar.c:7 git\n")));
    Check(TestCodegenContains(said, S("write Menus Git: 1,")) && TestCodegenContains(said, S("write Menus Browser: 1,")));
    Check(!TestCodegenContains(said, S("write Git")) && !TestCodegenContains(said, S("write Sidebar UI")));
    Check(!TestRulesBroken(&arena, parts, CArrayCount(parts), S("write Sidebar Git 5\nwrite Menus Git 1\nwrite Menus Browser 1\n"), &lowered).length);

    // A file whose braces do not match is not checked half.
    const String open[] = { S("Base/Base.c"), S("#if A\nfunction void F(void) {\n#else\nfunction void F(u32 a) {\n#endif\n}\n") };
    Check(TestCodegenContains(TestRulesBroken(&arena, open, CArrayCount(open), (String){0}, &lowered), S("Base/Base.c: its braces do not match")));
    ArenaRelease(&arena);
}

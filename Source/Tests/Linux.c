// Linux/: what only Linux has.

#if defined(__linux__)
// The system's language is the first of the variables gettext reads, by its two letters.
function void TestSystemLanguage(void)
{
    Arena arena = {0};
    const char *was = getenv("LANGUAGE");
    setenv("LANGUAGE", "ru_RU:en", 1);
    Check(StrIsEqual(P_SystemLanguage(&arena), S("ru")));
    setenv("LANGUAGE", "C", 1);
    Check(P_SystemLanguage(&arena).length == 0);
    if (was) setenv("LANGUAGE", was, 1);
    else unsetenv("LANGUAGE");
    ArenaRelease(&arena);
}

// The inspector's font is the terminal's, from its settings: kitty's, quoted or not, and foot's before its size.
function void TestFixedFont(TestFileFixture *fixture)
{
    const char *was = getenv("XDG_CONFIG_HOME");
    Arena arena = {0};
    String config = Prog_JoinPath(&arena, fixture->path, S("TerminalConfig"));
    setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, config), 1);
    Check(StrIsEqual(P_FixedFont(&arena), S("monospace")));
    Check(mkdir(P__FilePathCString(&arena, config), 0700) == 0 && mkdir(P__FilePathCString(&arena, Prog_JoinPath(&arena, config, S("foot"))), 0700) == 0);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("foot/foot.ini")), S("[main]\nfont=Iosevka Term:size=11, Noto Color Emoji\n")).code);
    Check(StrIsEqual(P_FixedFont(&arena), S("Iosevka Term")));
    // foot's without a font gives way to the next terminal's.
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("foot/foot.ini")), S("[main]\n")).code);
    Check(mkdir(P__FilePathCString(&arena, Prog_JoinPath(&arena, config, S("kitty"))), 0700) == 0);
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("kitty/kitty.conf")), S("# font_family Wrong\nfont_family   family=\"Fira Code\" style=Retina\n")).code);
    Check(StrIsEqual(P_FixedFont(&arena), S("Fira Code")));
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("kitty/kitty.conf")), S("font_family JetBrainsMono Nerd Font\n")).code);
    Check(StrIsEqual(P_FixedFont(&arena), S("JetBrainsMono Nerd Font")));
    if (was) setenv("XDG_CONFIG_HOME", was, 1);
    else unsetenv("XDG_CONFIG_HOME");
    Check(P__TestRemovePath(fixture, S("TerminalConfig/foot/foot.ini"), false) && P__TestRemovePath(fixture, S("TerminalConfig/kitty/kitty.conf"), false) &&
          P__TestRemovePath(fixture, S("TerminalConfig/foot"), true) && P__TestRemovePath(fixture, S("TerminalConfig/kitty"), true) &&
          P__TestRemovePath(fixture, S("TerminalConfig"), true));
    ArenaRelease(&arena);
}

// A walk of the root counts /proc as a folder but stays out of it, a file system of its own; a plain folder it goes into.
function void TestCountProc(void)
{
    Arena arena = {0};
    P_DirectoryTotals counted = {0};
    ArrayStr below = {0};
    Check(P_CountFolder(&arena, S("/"), &counted, &below, &arena, &(P_LinkedFiles){0}) && counted.folders > 0);
    b32 proc = false, usr = false;
    for (u64 i = 0; i < below.header.count; ++i) proc |= StrIsEqual(below.v[i], S("/proc")), usr |= StrIsEqual(below.v[i], S("/usr"));
    Check(!proc && usr);
    // /proc's own walk counts its files, kcore among them, but none of their sizes, which are not data.
    P_DirectoryTotals kernel = {0};
    ArrayStr inside = {0};
    Check(P_CountFolder(&arena, S("/proc"), &kernel, &inside, &arena, &(P_LinkedFiles){0}) && kernel.files > 0 && kernel.bytes == 0);
    ArenaRelease(&arena);
}

// What a drive is called, and which are looked into.
function void TestDriveNames(void)
{
    Arena arena = {0};
    // A drive mounted under its UUID is named by its disk's size where the disk has no model; neither is made up for what is not a disk.
    Check(StrIsEqual(P__ShortSize(&arena, UINT64_C(3960000000000)), S("3.6 TB")) && StrIsEqual(P__ShortSize(&arena, 512), S("512.0 B")));
    Check(!P__NamedByUuid(&arena, S("not-a-uuid"), S("/dev/sda1")) && !P__DiskModel(&arena, S("/dev/not-a-disk")).length);
    // Only a drive on a local device is looked into for Windows; /proc's source is no device.
    Check(StrIsEqual(P__MountPoint(&arena, S("/mnt/My\\040Disk")), S("/mnt/My Disk")) && !P__LocalMount(&arena, S("/proc")));
    ArenaRelease(&arena);
}

function void TestWriteText(Arena *arena, TestFileFixture *fixture, String relative, String text, u32 mode)
{
    Check(!P_WriteFile(arena, Prog_JoinPath(arena, fixture->path, relative), text).code);
    Check(chmod(P__FilePathCString(arena, Prog_JoinPath(arena, fixture->path, relative)), mode) == 0);
}

// Reads `relative` once something has written it.
function String TestWaitText(Arena *arena, TestFileFixture *fixture, String relative)
{
    String text = {0};
    for (u64 start = PlatformNowMicroseconds(); PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) {
        if (P_ReadFile(arena, Prog_JoinPath(arena, fixture->path, relative), &text) && text.length && text.value[text.length - 1] == '\n') break;
    }
    return text;
}

// The folders GTK's bookmarks name are places too, those that are there.
function void TestGtkBookmarks(TestFileFixture *fixture)
{
    Arena arena = {0};
    String config = Prog_JoinPath(&arena, fixture->path, S("gtk-config")), created = {0};
    Check(!P_CreateItem(&arena, fixture->path, S("gtk-config"), true, &created).code && !P_CreateItem(&arena, config, S("gtk-3.0"), true, &created).code);
    String folder = Prog_JoinPath(&arena, fixture->path, S("Folder2"));
    Check(!P_WriteFile(&arena, Prog_JoinPath(&arena, config, S("gtk-3.0/bookmarks")), StrFormat(&arena, "file://%S Second\nfile:///nowhere/gone\nsftp://host/x\n", folder)).code);
    const char *previous = getenv("XDG_CONFIG_HOME");
    String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
    setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, config), 1);
    P_ArrayPlace places = P_UserPlaces(&arena);
    b32 found = false;
    for (u64 i = 0; i < places.header.count; ++i) found |= StrIsEqual(places.v[i].path, folder) && StrIsEqual(places.v[i].name, S("Second"));
    Check(found);
    if (saved.length) setenv("XDG_CONFIG_HOME", P__FilePathCString(&arena, saved), 1);
    else unsetenv("XDG_CONFIG_HOME");
    TestRemoveTree(&arena, fixture, S("gtk-config"));
    ArenaRelease(&arena);
}

// Desktop entries, mimeapps.list and launching, against entries, a terminal and an opener made in the fixture.
function void TestApps(TestFileFixture *fixture)
{
    // Nemo's actions show where they apply and run their command; those with Conditions, inactive or for other types do not show, and the
    // scripts folder's programs run on the items with Nemo's variables.
    {
        Arena extras = {0};
        String data = Prog_JoinPath(&extras, fixture->path, S("ExtrasData")), actions = Prog_JoinPath(&extras, data, S("nemo/actions"));
        String scripts = Prog_JoinPath(&extras, data, S("nemo/scripts")), work = Prog_JoinPath(&extras, fixture->path, S("Extras"));
        String created = {0};
        Check(!P_CreateItem(&extras, fixture->path, S("ExtrasData"), true, &created).code && !P_CreateItem(&extras, fixture->path, S("Extras"), true, &created).code);
        Check(!P_CreateItem(&extras, data, S("nemo"), true, &created).code && !P_CreateItem(&extras, Prog_JoinPath(&extras, data, S("nemo")), S("actions"), true, &created).code);
        Check(!P_CreateItem(&extras, Prog_JoinPath(&extras, data, S("nemo")), S("scripts"), true, &created).code);
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, actions, S("a.nemo_action")), S("[Nemo Action]\nName=Mark %f\nExec=touch %P/marked\nSelection=s\nExtensions=txt;\n")).code);
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, actions, S("b.nemo_action")), S("[Nemo Action]\nName=Cinnamon\nExec=true\nSelection=s\nExtensions=any;\nConditions=desktop;\n")).code);
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, actions, S("c.nemo_action")), S("[Nemo Action]\nName=Off\nExec=true\nSelection=s\nExtensions=any;\nActive=false\n")).code);
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, actions, S("d.nemo_action")), S("[Nemo Action]\nName=Pictures\nExec=true\nSelection=s\nExtensions=png;\n")).code);
        String script = Prog_JoinPath(&extras, scripts, S("record"));
        Check(!P_WriteFile(&extras, script, S("#!/bin/sh\nprintf '%s' \"$NEMO_SCRIPT_SELECTED_FILE_PATHS\" > recorded\n")).code && !P_SetMode(&extras, script, 0755).code);
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, work, S("note.txt")), S("x")).code);
        String dataHome = StrCopy(&extras, StrFromCStr(getenv("XDG_DATA_HOME") ? getenv("XDG_DATA_HOME") : ""));
        setenv("XDG_DATA_HOME", P__FilePathCString(&extras, data), 1);
        String names[] = { S("note.txt") };
        P_ContextMenu menu = {0};
        Check(P_ContextMenuOpen(&extras, work, names, 1, &menu));
        u32 mark = 0, record = 0, others = 0;
        for (u32 i = 0; i < menu.count; ++i) {
            if (StrIsEqual(menu.items[i].label, S("Mark note.txt"))) mark = menu.items[i].id;
            if (StrIsEqual(menu.items[i].label, S("record"))) record = menu.items[i].id;
            others += StrIsEqual(menu.items[i].label, S("Cinnamon")) || StrIsEqual(menu.items[i].label, S("Off")) || StrIsEqual(menu.items[i].label, S("Pictures"));
        }
        Check(mark && record && !others);
        Check(mark && !P_ContextMenuInvoke(&extras, &menu, mark).code && record && !P_ContextMenuInvoke(&extras, &menu, record).code);
        P_ContextMenuClose(&menu);
        if (dataHome.length) setenv("XDG_DATA_HOME", P__FilePathCString(&extras, dataHome), 1);
        else unsetenv("XDG_DATA_HOME");
        String recorded = {0};
        for (u64 start = PlatformNowMicroseconds(); !(TestHasFile(&extras, fixture, S("Extras"), S("marked")) && P_ReadFile(&extras, Prog_JoinPath(&extras, work, S("recorded")), &recorded) && recorded.length) &&
                                                    PlatformNowMicroseconds() - start < Millions(5);) P__TestPause();
        Check(TestHasFile(&extras, fixture, S("Extras"), S("marked")) && StrIsEqual(recorded, StrFormat(&extras, "%S\n", Prog_JoinPath(&extras, work, S("note.txt")))));
        // A file's name goes into the command quoted for the shell, and for the quotes it is in, a shell's command inside them too.
        // Each command prints what it was given; a name taken as code would run its $(x), or end its quotes or split at its space and print something else.
        String quoting = Prog_JoinPath(&extras, actions, S("e.nemo_action")), odd[] = { Prog_JoinPath(&extras, work, S("a \"$(x)' b.txt")) };
        String oddName = S("a \"$(x)' b.txt"), printed = Prog_JoinPath(&extras, work, S("printed"));
        Check(!P_WriteFile(&extras, Prog_JoinPath(&extras, work, S("show.sh")), S("printf %s \"$1\" > printed\n")).code);
        struct { String exec, printed; } runs[] = {
            { S("sh -c \"printf %%s %f > printed\""), oddName },
            { S("sh -c \"printf %%s \\\"%f\\\" > printed\""), oddName },
            { S("sh -c 'printf %%s \"%f\" > printed'"), oddName },
            { S("bash -o pipefail -c \"printf %%s %f > printed\""), oddName },
            { S("sh -c -e \"printf %%s %f > printed\""), oddName },
            { S("env sh -c \"printf %%s %f > printed\""), oddName },
            { S("sh -c \"printf %%s \"\\'%f\\'\" > printed\""), oddName },
            { S("printf %%s \"%f.bak\" > printed"), StrFormat(&extras, "%S.bak", oddName) },
            { S("printf %%s '%f' \\%f > printed"), StrFormat(&extras, "%S%S", oddName, oddName) },
            // A -c of a program that is not a shell is only an option of its own.
            { S("printf -c 2>/dev/null; printf %%s \"%f\" > printed"), oddName },
        };
        for (u32 r = 0; r < CArrayCount(runs); ++r) {
            P__Action quoted = {0};
            Check(!P_WriteFile(&extras, quoting, StrFormat(&extras, "[Nemo Action]\nName=Q\nExec=%S\nSelection=s\nExtensions=any;\n", runs[r].exec)).code);
            Check(P__ReadAction(&extras, quoting, actions, work, odd, 1, (String){0}, &quoted));
            P__TestRemovePath(fixture, S("Extras/printed"), false);
            char *args[] = { "/bin/sh", "-c", P__FilePathCString(&extras, quoted.command), NULL };
            Check(!P__SpawnWith(args[0], args, P__FilePathCString(&extras, work), true, NULL));
            String got = {0};
            for (u64 start = PlatformNowMicroseconds(); !(P_ReadFile(&extras, printed, &got) && got.length) && PlatformNowMicroseconds() - start < Millions(5);) P__TestPause();
            Check(StrIsEqual(got, runs[r].printed));
            if (!StrIsEqual(got, runs[r].printed)) fprintf(stderr, "action %u: %.*s -> %.*s\n", r, (int)quoted.command.length, quoted.command.value, (int)got.length, got.value);
        }
        // A command that would hand a value on to a shell the quoting cannot follow, through a shell in a shell's command, eval, a command substituted with a shell in it,
        // a shell's command line for another program, a program that runs its arguments in a shell or a backtick, is not offered.
        String refusedExecs[] = {
            // Anything that expands, as a variable, a positional parameter or a command substituted, which the quoting does not follow.
            S("sh -c 'printf %%s \"$1\" > printed' sh %f"), S("printf %%s \"$( (true); printf %%s %f)\" > printed"), S("printf %%s \"$(basename %f)\" > printed"),
            // A bare shell in a line that writes a file, which it may read as it starts, a shell fed by a < written first, and one running a
            // file the line wrote, with tee or inside a shell's command.
            S("sh -c \"printf %%s %f > printed; true || exec bash\""), S("printf %%s %f > printed || bash"), S("printf %%s %f > x; < x sh"),
            S("printf %%s %f | tee x; sh x"), S("sh -c \"printf %%s %f > x\"; sh x"), S("printf %%s %f > x; sh -c \"sh x\""),
            // A shell reading startup files in a line that writes one, a bare one inside a shell's script after the line wrote, and programs
            // that run their arguments as a command behind a terminal's -e or a wrapper not known here.
            S("printf %%s %f > x; bash -i --rcfile x -c true"), S("printf %%s %f > x; sh -c \"exec bash\""), S("xterm -e watch less %f"), S("timeout 9 su -c \"cat %f\""),
            // A shell that reads a file as it starts: a login's startup files, a script file, and zsh, which reads ~/.zshenv always.
            S("bash -l -c \"printf %%s '%f' > printed\""), S("sh ./show.sh %f"), S("bash -e ./show.sh %f"), S("zsh -c \"cat %f\""),
            // Other ways a line writes a file a shell then reads, and script, which runs its -c in a shell.
            S("printf %%s %f >> x; exec bash"), S("printf %%s %f >\"&\"; exec bash"), S("printf %%s %f >&x; exec bash"), S("cp %f x; sh x"),
            S("xterm -e script -qc \"less %f\" /dev/null"), S("timeout 9 script -c \"cat %f\""),
            // A shell after another command or with a pipe, a bare one, as one keeping a terminal open, and one fed through a group.
            S("true;sh -c \"printf %%s %f > printed\""), S("printf %%s %f; exec bash"), S("printf %%s %f | (sh -c sh)"), S("sed -i \"1i %f\" x; exec bash"),
            S("exec bash --rcfile %f"),
            // script with its option after the file, bash's commands that evaluate names and expressions, and a line break that ends a command.
            S("timeout 9 script /dev/null -c \"cat %f\""), S("xterm -e script out --command=\"less %f\""), S("sh -c \"cat %f\nsh -c 'cat %f'\""),
            // A here-document's <<, whose body the shell expands though the value in it is quoted, a comment a line break in a value would end, and a shell after && or &.
            S("bash -c \"cat <<< %f\""), S("sh -c \"true # %f\""), S("true && sh -c \"printf %%s %f > printed\""), S("x & sh -c \"cat %f\""),
            // A line continuation, a redirection splitting a command, a backslash inside double quotes, a shell's commands that run or evaluate
            // a name, script's long option abbreviated, and a shell that evaluates more.
            S("sh -c \"cat <\\\\\\n<E %f\""), S("timeout 9 script /dev/null >x -c \"cat %f\""), S("sh -c \"echo \\' ; sh -c 'cat %f' \\'\""),
            S("sh -c \"trap %f EXIT\""), S("bash -c \"unset %f\""), S("bash -c \"printf -vx %%s %f\""), S("timeout 9 script /dev/null --com \"cat %f\""),
            // A redirection between a shell and its script, a field code Nemo drops inside a name, and a lone &.
            S("sh >/dev/null -c \"cat %f\""), S("sh -c 2>/dev/null \"cat %f\""), S("ev%Xal %f"), S("s%Xh -c \"s%Xh -c 'cat %f'\""), S("cat %f &"),
            // A value as the program, as a shell's option, or after a separator that ends the command.
            S("%N -c \"ls %P\""), S("sh -%ec \"cat %f\""), S("X=%f sh -c \"cat %f\""),
            // A value in a variable a program could run, and one by a path to a program that hands it to bash.
            S("env GIT_SSH_COMMAND=%f git fetch"), S("PAGER=%f man ls"), S("/usr/bin/read %f"),
            // Shells and runners known by other names, and a loop setting a variable to the value.
            S("rbash -c \"cat %f\""), S("echo %f | ksh93"), S("echo cat %f | at now"), S("sg users -c \"cat %f\""), S("entr -s \"cat %f\""),
            S("echo %f | crontab -"), S("echo cat %f | timeout 9 at now"), S("timeout 9 entr -s \"cat %f\""), S("timeout 9 sg users \"cat %f\""), S("timeout 9 crontab job %f"), S("busybox sh -c \"cat %f\""), S("for PAGER in %f; do man ls; done"),
            S("ksh -c \"cat %f\""), S("sh -c \"cat %f\" 2>&1"), S("sh -c \"cat %f\" <<E"), S("timeout 9 script /dev/null --c=\"cat %f\""),
            // An assignment before a command, which the strict reading does not take.
            S("env LANG=C sh -c \"cat %f\""), S("LC_ALL=C bash -c \"wc -l %f\""),
            S("sh -c \"sh -c 'printf %%s %f'\""), S("eval printf %%s %f"), S("env -S \"sh -c 'printf %%s %f'\""), S("env -S \"printf %%s %f\""),
            S("sh -c '$SHELL -c \"printf %%s %f\"'"), S("watch -g \"true %f\""), S("printf %%s \"`basename %f`\""), S("printf %%s %f | sh"),
            S("printf %%s \"${x:-\"%f\"}\""), S("printf %%s $'it\\'s' %f"), S("printf %%s \"$(case x in x) printf %%s %f;; esac)\""),
            S("printf %%s %f | exec sh"), S("printf %%s %f |& bash"), S("printf %%s %f | (sh)"),
            // A shell inside a group a pipe feeds, a shell given a file to read, and a program that sources a file, all run what the value was written into.
            S("printf %%s %f | { true; sh; }"), S("printf %%s %f | if true; then sh; fi"), S("printf %%s %f > y; sh y"), S("printf %%s %f > y; . ./y"), S("printf %%s %f | sh -s x"), S("printf %%s %f | bash - x"),
            // A shell inside a substitution inside a shell's command is nested, even past a quoted ).
            S("sh -c \"x=$(echo ')'; sh -c 'true %f')\""),
            // A value the outer shell substitutes into a shell's command, one in a substitution the inner shell runs, a shell a < feeds, one
            // started through a wrapper not known here inside a shell's command, and a terminal's -e string.
            S("sh -c \"cat $(dirname %f)\""), S("sh -c 'echo \"$(basename %f)\"'"), S("printf %%s %f > y; sh < y"), S("printf %%s %f > y; bash -s < y"),
            S("sh -c \"timeout 9 sh -c 'cat %f'\""), S("xterm -e \"less '%f'\""),
            // A shell's command beside any command substitution, whose quotes start anew where the tracking here does not follow them.
            S("sh -c \"a $(true) %f\""), S("sh -c $(basename %f)"), S("printf %%s \"$(sh -c 'printf %%s %f')\""), S("sh -c \"timeout 9 bash --norc -c 'cat %f'\""),
            // Past a shell's options that take an argument, a value as a terminal's program, and a terminal's string joined to its option or before another.
            S("sh -c \"timeout 9 bash -o pipefail -c 'cat %f'\""), S("bash -O extglob -c \"a $(true) %f\""), S("xterm -e %f"),
            S("xfce4-terminal --command=\"less '%f'\""), S("xfce4-terminal -e \"less '%f'\" --hold"),
            // A shell's command behind a wrapper or a terminal not known here, at the top, and other shells' ways of being given one.
            S("timeout 9 sh -c \"sh -c 'cat %f'\""), S("xterm -e sh -c \"sh -c 'cat %f'\""), S("sh -c \"timeout 9 fish --command 'cat %f'\""),
            S("sh -c \"timeout 9 pwsh -Command 'cat %f'\""), S("sh -c \"timeout 9 fish -C 'cat %f'\""),
            // Shells that quote otherwise, and a terminal's string joined to its -e.
            S("fish -c \"cat %f\""), S("pwsh -NoLogo -Command \"Get-Item '%f'\""), S("fish -C init -c \"cat %f\""), S("gnome-terminal -e\"less %f\""),
            // A shell given, after "--", a file the command wrote, and another shell that quotes otherwise.
            S("printf %%s %f > ./-run; sh -- -run"), S("ysh -c \"cat %f\""),
            // A shell behind a wrapper not known here fed by a pipe or a file, a variable's shell, and one that quotes otherwise behind one.
            S("printf %%s %f | timeout 9 sh"), S("printf %%s %f > y; timeout 9 sh y"), S("$SHELL -c \"cat '%f'\""), S("printf %%s %f | timeout 9 fish"),
            // A shell named in an argument, one whose name is a common word given an option, one in a script's $0, a variable's shell given
            // options, and a shell with -c and an operator after it.
            S("notify-send fish %f"), S("kitty rc -c \"cat %f\""), S("sh -c 'timeout 9 \"$0\" \"$@\"' fish -c \"cat %f\""),
            S("kitty $MYSHELL -c \"cat %f\""), S("$MYSHELL -c \"cat %f\""), S("printf %%s %f > y; timeout 9 sh -c ; sh y"),
        };
        for (u32 r = 0; r < CArrayCount(refusedExecs); ++r) {
            P__Action refused = {0};
            Check(!P_WriteFile(&extras, quoting, StrFormat(&extras, "[Nemo Action]\nName=Q\nExec=%S\nSelection=s\nExtensions=any;\n", refusedExecs[r])).code);
            Check(!P__ReadAction(&extras, quoting, actions, work, odd, 1, (String){0}, &refused));
        }
        // A terminal given the command as several words runs them as they are, so that is offered.
        {
            P__Action argv = {0};
            String offered[] = { S("xterm -e less %f"), S("xterm -en UTF-8 -e less %f"), S("xfce4-terminal -x %f"), S("trans es %f"), S("sh -c \"cat %f | wc -l\""), S("convert %f out.png"), S("cp %F ."), S("convert %f script"), S("sh -c \"cat %f\" 2>/dev/null"), S("cat %f >> log; notify-send done"), S("sh -c \"cp %f x && notify-send done\""), S("cd %P && make"), S("X=1 cat %f"), S("cp %f %f.bak"), S("sh -c \"printf %%s -v %f\"") };
            for (u32 o = 0; o < CArrayCount(offered); ++o) {
                Check(!P_WriteFile(&extras, quoting, StrFormat(&extras, "[Nemo Action]\nName=Q\nExec=%S\nSelection=s\nExtensions=any;\n", offered[o])).code);
                Check(P__ReadAction(&extras, quoting, actions, work, odd, 1, (String){0}, &argv));
            }
        }
        // A script beside the action runs from the actions folder, quoted for the shell, its % no field code.
        {
            P__Action beside = {0};
            String oddFolder = S("/no where/it's %f");
            Check(!P_WriteFile(&extras, quoting, S("[Nemo Action]\nName=Q\nExec=<printf %%s %f>\nSelection=s\nExtensions=any;\n")).code);
            Check(P__ReadAction(&extras, quoting, oddFolder, work, odd, 1, (String){0}, &beside));
            Check(StrIsEqual(beside.command, StrFormat(&extras, "%S/printf %%s %S", P__ShellQuote(&extras, oddFolder), P__ShellQuote(&extras, oddName))));
        }
        TestRemoveTree(&extras, fixture, S("ExtrasData"));
        TestRemoveTree(&extras, fixture, S("Extras"));
        ArenaRelease(&extras);
    }
    // Set as Default writes the type's line in the user's mimeapps.list, replacing the one it had and keeping the rest.
    {
        Arena defaults = {0};
        String configHome = StrCopy(&defaults, StrFromCStr(getenv("XDG_CONFIG_HOME") ? getenv("XDG_CONFIG_HOME") : ""));
        setenv("XDG_CONFIG_HOME", P__FilePathCString(&defaults, fixture->path), 1);
        String list = Prog_JoinPath(&defaults, fixture->path, S("mimeapps.list")), contents = {0};
        Check(!P_WriteFile(&defaults, list, S("[Added Associations]\ntext/plain=a.desktop;\n\n[Default Applications]\nimage/png=viewer.desktop;\ntext/plain=old.desktop;\n")).code);
        Check(!P__SetDefaultApp(&defaults, S("text/plain"), S("new.desktop")).code && !P__SetDefaultApp(&defaults, S("text/x-c"), S("code.desktop")).code);
        Check(P_ReadFile(&defaults, list, &contents) && StrIsEqual(contents, S("[Added Associations]\ntext/plain=a.desktop;\n\n[Default Applications]\nimage/png=viewer.desktop;\ntext/plain=new.desktop;\ntext/x-c=code.desktop;\n")));
        if (configHome.length) setenv("XDG_CONFIG_HOME", P__FilePathCString(&defaults, configHome), 1);
        else unsetenv("XDG_CONFIG_HOME");
        P_CancelToken token = {0};
        Check(!P_DeleteItems(&defaults, &list, 1, false, &token).code);
        P__chosenDefaultCount = 0;
        ArenaRelease(&defaults);
    }
    // The New menu offers the templates folder's files, and one chosen is copied in under a free name.
    {
        Arena templates = {0};
        String created = {0};
        Check(!P_CreateItem(&templates, fixture->path, S("Templates"), true, &created).code && !P_CreateItem(&templates, fixture->path, S("Fresh"), true, &created).code);
        Check(!P_WriteFile(&templates, Prog_JoinPath(&templates, fixture->path, S("Templates/Note.txt")), S("template text")).code);
        String home = StrCopy(&templates, StrFromCStr(getenv("HOME"))), configHome = StrCopy(&templates, StrFromCStr(getenv("XDG_CONFIG_HOME") ? getenv("XDG_CONFIG_HOME") : ""));
        setenv("HOME", P__FilePathCString(&templates, fixture->path), 1);
        unsetenv("XDG_CONFIG_HOME");
        String fresh = Prog_JoinPath(&templates, fixture->path, S("Fresh"));
        for (u32 round = 0; round < 2; ++round) {
            P_ContextMenu menu = {0};
            Check(P_ContextMenuOpen(&templates, fresh, NULL, 0, &menu));
            u32 note = 0;
            for (u32 i = 0; i < menu.count; ++i) if (StrIsEqual(menu.items[i].label, S("Note")) && StrIsEqual(menu.items[i].verb, S("template"))) note = menu.items[i].id;
            Check(note && !P_ContextMenuInvoke(&templates, &menu, note).code);
            P_ContextMenuClose(&menu);
        }
        setenv("HOME", P__FilePathCString(&templates, home), 1);
        if (configHome.length) setenv("XDG_CONFIG_HOME", P__FilePathCString(&templates, configHome), 1);
        String contents = {0};
        Check(P_ReadFile(&templates, Prog_JoinPath(&templates, fresh, S("Note.txt")), &contents) && StrIsEqual(contents, S("template text")));
        Check(TestListing(&templates, fixture, S("Fresh")).header.count == 2);
        TestRemoveTree(&templates, fixture, S("Templates"));
        TestRemoveTree(&templates, fixture, S("Fresh"));
        ArenaRelease(&templates);
    }
    // A phone's GVFS folder is ejected by its address, and a folder that is no drive's own has no Eject.
    {
        Arena ejects = {0};
        Check(StrIsEqual(P__EjectTarget(&ejects, S("/run/user/1000/gvfs/mtp:host=SAMSUNG_Android_R58N")), S("mtp://SAMSUNG_Android_R58N/")));
        Check(!P__EjectTarget(&ejects, fixture->path).length && !P__EjectTarget(&ejects, S("/")).length);
        ArenaRelease(&ejects);
    }
    Arena arena = {0};
    String root = Prog_JoinPath(&arena, fixture->path, S("Apps"));
    Check(P__TestMakeDirectory(fixture, S("Apps")));
    Check(P__TestMakeDirectory(fixture, S("Apps/data")));
    Check(P__TestMakeDirectory(fixture, S("Apps/data/applications")));
    Check(P__TestMakeDirectory(fixture, S("Apps/data/applications/vendor")));
    Check(P__TestMakeDirectory(fixture, S("Apps/config")));
    Check(P__TestMakeDirectory(fixture, S("Apps/bin")));
    String opener = Prog_JoinPath(&arena, root, S("bin/opener"));
    TestWriteText(&arena, fixture, S("Apps/data/applications/test.desktop"),
                  StrFormat(&arena, "[Desktop Entry]\nType=Application\nName=Test Opener\nExec=%S --flag \"two words\" 100%%%% %%F\nMimeType=inode/directory;text/plain;image/png;\n", opener), 0600);
    TestWriteText(&arena, fixture, S("Apps/data/applications/vendor/other.desktop"),
                  S("[Desktop Entry]\nType=Application\nName=Another\nExec=other %u\nMimeType=inode/directory;\n"), 0600);
    TestWriteText(&arena, fixture, S("Apps/data/applications/hidden.desktop"),
                  S("[Desktop Entry]\nType=Application\nName=Hidden\nExec=hidden %f\nHidden=true\nMimeType=inode/directory;\n"), 0600);
    TestWriteText(&arena, fixture, S("Apps/data/applications/helper.desktop"),
                  S("[Desktop Entry]\nType=Application\nName=Helper\nExec=helper %f\nNoDisplay=true\nMimeType=inode/directory;\n"), 0600);
    TestWriteText(&arena, fixture, S("Apps/config/mimeapps.list"), S("[Default Applications]\ninode/directory=missing.desktop;vendor-other.desktop;\ntext/plain=test.desktop;\n"), 0600);
    TestWriteText(&arena, fixture, S("Apps/bin/opener"), S("#!/bin/sh\n{ pwd; printf '%s|' \"$@\"; echo; } > \"${0%/*}/../opened.tmp\" && /bin/mv \"${0%/*}/../opened.tmp\" \"${0%/*}/../opened\"\n"), 0700);
    TestWriteText(&arena, fixture, S("Apps/bin/kitty"), S("#!/bin/sh\n{ pwd; } > \"${0%/*}/../terminal.tmp\" && /bin/mv \"${0%/*}/../terminal.tmp\" \"${0%/*}/../terminal\"\n"), 0700);

    const char *names[] = { "XDG_DATA_HOME", "XDG_DATA_DIRS", "XDG_CONFIG_HOME", "XDG_CONFIG_DIRS", "PATH", "TERMINAL" };
    String saved[CArrayCount(names)] = {0};
    b32 had[CArrayCount(names)] = {0};
    for (u32 i = 0; i < CArrayCount(names); ++i) {
        const char *value = getenv(names[i]);
        had[i] = value != NULL;
        if (value) saved[i] = StrCopy(&arena, StrFromCStr(value));
    }
    String values[CArrayCount(names)] = {
        Prog_JoinPath(&arena, root, S("data")), Prog_JoinPath(&arena, root, S("none")), Prog_JoinPath(&arena, root, S("config")),
        Prog_JoinPath(&arena, root, S("none")), Prog_JoinPath(&arena, root, S("bin")), {0},
    };
    for (u32 i = 0; i < CArrayCount(names); ++i) {
        if (values[i].length) Check(setenv(names[i], P__FilePathCString(&arena, values[i]), 1) == 0);
        else Check(unsetenv(names[i]) == 0);
    }

    P__AppData data = {0};
    P__LoadApps(&data);
    P__App *apps[8];
    u64 count = P__AppsFor(&data, S("inode/directory"), false, apps, CArrayCount(apps));
    // The default comes first, past the missing one; hidden and NoDisplay entries are left out.
    Check(count == 2 && StrIsEqual(apps[0]->id, S("vendor-other.desktop")) && StrIsEqual(apps[1]->name, S("Test Opener")));
    P__App *textApps[8];
    Check(P__AppsFor(&data, S("text/plain"), false, textApps, CArrayCount(textApps)) == 1);

    String paths[2] = { Prog_JoinPath(&arena, fixture->path, S("plain.txt")), Prog_JoinPath(&arena, fixture->path, S("Zażółć 1.txt")) };
    ArrayStr args = {0};
    u64 used = P__ExpandExec(&arena, apps[0], paths, 2, &args);
    Check(used == 1 && args.header.count == 2 && StrIsEqual(args.v[0], S("other")) && TestEndsWith(args.v[1], S("/plain.txt")));
    Check(args.header.count == 2 && StrIsEqual(StrFromTo(args.v[1], 0, 8), S("file:///")));
    P__App *test = P__FindApp(&data, S("test.desktop"));
    Check(test != NULL);
    if (test) {
        used = P__ExpandExec(&arena, test, paths, 2, &args);
        Check(used == 2 && args.header.count == 6 && StrIsEqual(args.v[1], S("--flag")) && StrIsEqual(args.v[2], S("two words")) && StrIsEqual(args.v[3], S("100%")));
        Check(StrIsEqual(args.v[4], paths[0]) && StrIsEqual(args.v[5], paths[1]));
        // A path in quotes goes in as it is, but in a shell's command quoted for that shell, for the quotes of that command it is in.
        P__App quoting = { .exec = S("app --open=\"%f\"") };
        P__ExpandExec(&arena, &quoting, paths, 1, &args);
        Check(args.header.count == 2 && StrIsEqual(args.v[1], StrFormat(&arena, "--open=%S", paths[0])));
        quoting.exec = S("sh -c \"cat %f\"");
        P__ExpandExec(&arena, &quoting, paths, 1, &args);
        Check(args.header.count == 3 && StrIsEqual(args.v[2], StrFormat(&arena, "cat %S", P__ShellQuote(&arena, paths[0]))));
        quoting.exec = S("env bash -c \"cat %f '%f' \\\"%f\\\"\"");
        P__ExpandExec(&arena, &quoting, paths, 1, &args);
        Check(args.header.count == 4 && StrIsEqual(args.v[3], StrFormat(&arena, "cat %S '%S' \"%S\"", P__ShellQuote(&arena, paths[0]), paths[0], P__ShellQuoteInside(&arena, paths[0], '"'))));
        // Shell options with values of their own, and -c among others, still leave the next word the shell's command; one without quotes too, and %F stands for the first file.
        quoting.exec = S("bash -o pipefail -c -e %F");
        P__ExpandExec(&arena, &quoting, paths, 2, &args);
        Check(args.header.count == 6 && StrIsEqual(args.v[5], P__ShellQuote(&arena, paths[0])));
        // The shell's own arguments after its command go in as they are.
        quoting.exec = S("sh -c \"cat ./notes\" sh %f");
        P__ExpandExec(&arena, &quoting, paths, 1, &args);
        Check(args.header.count == 5 && StrIsEqual(args.v[2], S("cat ./notes")) && StrIsEqual(args.v[4], paths[0]));
        // One that would hand the value on to a shell the quoting cannot follow is not run.
        String refusedExecs[] = {
            S("sh -c \"sh -c 'cat %f'\""), S("env -S \"sh -c 'cat %f'\""), S("env -S \"cat %f\""), S("sh -c \"cat $(dirname %f)\""), S("watch \"cat %f\""), S("sh -c \"cat ${x:-%f}\""), S("sh -c \"cat %f | exec sh\""),
            S("sh -c \"a $(true) %f\""), S("sh -c $(basename %f)"), S("sh -c \"timeout 9 bash --norc -c 'cat %f'\""), S("xterm -e \"less '%f'\""),
            // A shell given as another program's argument, which may run it in ways not followed here.
            S("app --open=\"%f\" sh -c \"cat %f\""),
            // The app's name alone in a shell's command inside another's, checked as a value is.
            S("sh -c \"sh -c 'echo %c'\""),
            // Words a desktop entry takes as they are that a shell would not, which the check reads as the entry splits them.
            S("alacritty --title='x -e sh -c \"y; sh -c %f\" '"), S("timeout 9 env -u > sh -c \"y; sh -c %f\""),
            // The app's name in a terminal's one string.
            S("xterm -e \"echo %c\""), S("read %f"), S("%f --help"), S("env %f -x"),
        };
        for (u32 r = 0; r < CArrayCount(refusedExecs); ++r) {
            quoting.exec = refusedExecs[r];
            P__ExpandExec(&arena, &quoting, paths, 1, &args);
            Check(!args.header.count);
        }
        // Variables env sets for the program, as Snap's entries have.
        String plainExecs[] = { S("env BAMF_DESKTOP_FILE_HINT=/x.desktop /snap/bin/app %u"), S("env A=1 B=2 app %f") };
        for (u32 r = 0; r < CArrayCount(plainExecs); ++r) {
            quoting.exec = plainExecs[r];
            P__ExpandExec(&arena, &quoting, paths, 1, &args);
            Check(args.header.count);
        }
        // The app's name in a shell's command is quoted for that shell, as a value is.
        P__App named = { .exec = S("sh -c \"echo %c %f\""), .name = S("Tom's Viewer") };
        P__ExpandExec(&arena, &named, paths, 1, &args);
        Check(args.header.count == 3 && StrIsEqual(args.v[2], StrFormat(&arena, "echo %S %S", P__ShellQuote(&arena, S("Tom's Viewer")), P__ShellQuote(&arena, paths[0]))));
        // A single quote is a letter to a desktop entry, so a name with one is offered.
        quoting.exec = S("app --label=Bob's %f");
        P__ExpandExec(&arena, &quoting, paths, 1, &args);
        Check(args.header.count == 3 && StrIsEqual(args.v[2], paths[0]));
        // Opening one with a refused command says why, rather than giving a format error.
        quoting.exec = refusedExecs[0];
        quoting.name = S("Refused");
        P_FileError refusedLaunch = P__LaunchApp(&arena, &quoting, paths, 1, root);
        Check(refusedLaunch.code && StrIndexStr(refusedLaunch.message, S("The app's command could run"), SSF_None).exists);
        Check(!P__LaunchApp(&arena, test, paths, 2, root).code);
        String opened = TestWaitText(&arena, fixture, S("Apps/opened"));
        Check(StrIsEqual(opened, StrFormat(&arena, "%S\n--flag|two words|100%%|%S|%S|\n", root, paths[0], paths[1])));
        // Opening a file starts its default application in the file's folder.
        Check(P__TestRemovePath(fixture, S("Apps/opened"), false));
        Check(!P__OpenPath(&arena, &data, paths[0]).code);
        opened = TestWaitText(&arena, fixture, S("Apps/opened"));
        Check(StrIsEqual(opened, StrFormat(&arena, "%S\n--flag|two words|100%%|%S|\n", fixture->path, paths[0])));
        // A patch is a kind of text/plain, so the text application opens it too.
        Check(P__TestRemovePath(fixture, S("Apps/opened"), false));
        String patch = Prog_JoinPath(&arena, fixture->path, S("fix.patch"));
        Check(!P__OpenPath(&arena, &data, patch).code);
        opened = TestWaitText(&arena, fixture, S("Apps/opened"));
        Check(StrIsEqual(opened, StrFormat(&arena, "%S\n--flag|two words|100%%|%S|\n", fixture->path, patch)));
        // A type that mimeapps.list chooses nothing for goes to xdg-open, which PATH lacks here, even though the application lists it.
        Check(P__OpenPath(&arena, &data, Prog_JoinPath(&arena, fixture->path, S("picture.png"))).code == ENOENT);
    }
    Check(!P__OpenTerminal(&arena, Prog_JoinPath(&arena, fixture->path, S("Empty"))).code);
    Check(StrIsEqual(TestWaitText(&arena, fixture, S("Apps/terminal")), StrFormat(&arena, "%S/Empty\n", fixture->path)));

    for (u32 i = 0; i < CArrayCount(names); ++i) {
        if (had[i]) Check(setenv(names[i], P__FilePathCString(&arena, saved[i]), 1) == 0);
        else Check(unsetenv(names[i]) == 0);
    }
    ArenaRelease(&data.arena);
    TestRemoveTree(&arena, fixture, S("Apps"));
    ArenaRelease(&arena);
}

// Where stb_image_write's writers put what they write, for pictures the tests make.
typedef struct TestSink {
    Arena *arena;
    StrBuilder out;
} TestSink;

function void TestSinkWrite(void *context, void *data, int size)
{
    TestSink *sink = context;
    StrBuildStr(sink->arena, &sink->out, StrMake((const char *)data, (u64)size));
}

// Thumbnails that installed thumbnailers make, through the cache Nautilus and Nemo share, kept inside the fixture here.
function void TestThumbnailers(TestFileFixture *fixture)
{
    Arena arena = {0};
    // The cache's names are the MD5 of the file's URI, as the thumbnail spec's own example has it, and its URIs are escaped as GLib does.
    Check(StrIsEqual(P__ThumbnailName(&arena, S("")), S("d41d8cd98f00b204e9800998ecf8427e.png")));
    Check(StrIsEqual(P__ThumbnailName(&arena, S("file:///home/jens/photos/me.png")), S("c6ee772d9e49320e97ec29a7eb5b1697.png")));
    Check(StrIsEqual(P__FileUri(&arena, S("/a b/Gold & Co (1).mp4")), S("file:///a%20b/Gold%20&%20Co%20(1).mp4")));
    // A cached picture is tagged with the file's URI and modification time, which the PNG keeps readable.
    local_persist const u8 dot[] = {
        0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
        0x08, 0x06, 0x00, 0x00, 0x00, 0x1F, 0x15, 0xC4, 0x89, 0x00, 0x00, 0x00, 0x0D, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9C, 0x63, 0xF8, 0xCF, 0xC0, 0xF0,
        0x1F, 0x00, 0x05, 0x00, 0x01, 0xFF, 0x89, 0x99, 0x3D, 0x1D, 0x00, 0x00, 0x00, 0x00, 0x49, 0x45, 0x4E, 0x44, 0xAE, 0x42, 0x60, 0x82,
    };
    String png = StrMake((const char *)dot, sizeof(dot)), keywords[] = { S("Thumb::URI"), S("Thumb::MTime") }, texts[] = { S("file:///x"), S("42") };
    String tagged = P__PngWithText(&arena, png, keywords, texts, 2);
    Check(StrIsEqual(P__PngText(tagged, S("Thumb::MTime")), S("42")) && StrIsEqual(P__PngText(tagged, S("Thumb::URI")), S("file:///x")));
    i32 width = 0, height = 0, channels = 0;
    u8 *pixels = stbi_load_from_memory((const u8 *)tagged.value, (i32)tagged.length, &width, &height, &channels, 4);
    Check(pixels && width == 1 && height == 1);
    stbi_image_free(pixels);
    // A thumbnailer's picture goes into the cache, which answers the next look without it.
    String source = Prog_JoinPath(&arena, fixture->path, S("made.png")), video = Prog_JoinPath(&arena, fixture->path, S("clip.mp4"));
    String cache = Prog_JoinPath(&arena, fixture->path, S("cache"));
    Check(!P_WriteFile(&arena, source, png).code && !P_WriteFile(&arena, video, S("not really a video")).code);
    const char *previous = getenv("XDG_CACHE_HOME");
    String saved = previous ? StrCopy(&arena, StrFromCStr(previous)) : (String){0};
    setenv("XDG_CACHE_HOME", P__FilePathCString(&arena, cache), 1);
    P_Image image = {0};
    Check(P__LoadThumbnailerPicture(&arena, video, StrFormat(&arena, "cp %S %%o", source), 200, NULL, &image) && image.width == 1);
    String cached = StrFormat(&arena, "%S/thumbnails/large/%S", cache, P__ThumbnailName(&arena, P__FileUri(&arena, video))), contents = {0};
    Check(P_ReadFile(&arena, cached, &contents) && P__PngText(contents, S("Thumb::URI")).length && TestListing(&arena, fixture, S("cache/thumbnails/large")).header.count == 1);
    image = (P_Image){0};
    Check(P__LoadThumbnailerPicture(&arena, video, S("false"), 200, NULL, &image) && image.width == 1);
    // A picture larger than the cache's size is shrunk into it, with its PNG written as stb_image reads it, and the next look takes it from there.
    u32 *gradient = ArenaPushArray(&arena, 300 * 200, u32);
    for (u32 i = 0; i < 300 * 200; ++i) gradient[i] = 0xFF000000u | (i % 300) | (i / 300) << 8;
    String encoded = P__EncodePng(&arena, gradient, 300, 200), photo = Prog_JoinPath(&arena, fixture->path, S("photo.png"));
    pixels = stbi_load_from_memory((const u8 *)encoded.value, (i32)encoded.length, &width, &height, &channels, 4);
    Check(pixels && width == 300 && height == 200 && MemCompare(pixels, gradient, 300 * 200 * 4) == 0 && encoded.length < 300 * 200);
    stbi_image_free(pixels);
    Check(!P_WriteFile(&arena, photo, encoded).code);
    image = (P_Image){0};
    Check(P_LoadFileThumbnail(&arena, photo, P_FileKind_File, 100, true, NULL, &image) && image.width == 128 && image.height == 85);
    String shrunk = StrFormat(&arena, "%S/thumbnails/normal/%S", cache, P__ThumbnailName(&arena, P__FileUri(&arena, photo)));
    Check(P_ReadFile(&arena, shrunk, &contents) && P__PngText(contents, S("Thumb::MTime")).length);
    image = (P_Image){0};
    Check(P_LoadFileThumbnail(&arena, photo, P_FileKind_File, 100, true, NULL, &image) && image.width == 128);
    // Formats past PNG and JPEG that stb_image reads go the same way, as a TGA here.
    TestSink sink = { .arena = &arena };
    String targa = Prog_JoinPath(&arena, fixture->path, S("photo.tga"));
    Check(stbi_write_tga_to_func(TestSinkWrite, &sink, 300, 200, 4, gradient) && !P_WriteFile(&arena, targa, sink.out.buffer).code);
    image = (P_Image){0};
    Check(P_LoadFileThumbnail(&arena, targa, P_FileKind_File, 100, true, NULL, &image) && image.width == 128 && image.height == 85);
    // One still running when its job is cancelled is stopped rather than waited for.
    P_CancelToken stop = {0};
    P_RequestCancel(&stop);
    u32 error = 0;
    char *sleeper[] = { P__FindExecutable(&arena, S("sleep"), &error), "30", NULL };
    u64 started = PlatformNowMicroseconds();
    Check(sleeper[0] && !P__RunAndWait(sleeper, 15, &stop) && PlatformNowMicroseconds() - started < 1000000);
    // One that fails leaves nothing behind.
    Check(!P__LoadThumbnailerPicture(&arena, source, S("false %o"), 200, NULL, &image) && TestListing(&arena, fixture, S("cache/thumbnails/large")).header.count == 1);
    if (saved.length) setenv("XDG_CACHE_HOME", P__FilePathCString(&arena, saved), 1);
    else unsetenv("XDG_CACHE_HOME");
    TestRemoveTree(&arena, fixture, S("cache"));
    P_CancelToken token = {0};
    String made[] = { source, video, photo, targa };
    Check(!P_DeleteItems(&arena, made, 4, false, &token).code);
    ArenaRelease(&arena);
}
#endif

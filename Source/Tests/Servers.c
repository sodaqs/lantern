// The servers' part of the program, which is the same on both systems, and SFTP itself: Windows' own client, and GVFS on Linux.

// What is typed for a server: every way to write its address, and what is none.
function void TestServerAddresses(void)
{
    Arena arena = {0};
    const struct { const char *typed, *root, *folder, *keyFile; } good[] = {
        { "web.example.org", "sftp://web.example.org", "", "" },
        { "  deploy@web ", "sftp://deploy@web", "", "" },
        { "deploy@web:2222/srv/www/", "sftp://deploy@web:2222", "/srv/www", "" },
        { "deploy@web:/srv", "sftp://deploy@web", "/srv", "" },
        { "sftp://deploy@web:22/a%20b", "sftp://deploy@web", "/a b", "" },
        { "SSH://web/", "sftp://web", "/", "" },
        { "ssh -p 2222 -i ~/.ssh/id deploy@web", "sftp://deploy@web:2222", "", "~/.ssh/id" },
        { "ssh web -l root -p22", "sftp://root@web", "", "" },
        { "sftp -P 8022 -v me@phone", "sftp://me@phone:8022", "", "" },
        { "me@[fe80::1]:2222/x", "sftp://me@[fe80::1]:2222", "/x", "" },
        { "WORK\\me@web", "sftp://WORK\\me@web", "", "" },
        { "sftp://web/%zz%00", "sftp://web", "/%zz%00", "" },
    };
    for (u32 i = 0; i < CArrayCount(good); ++i) {
        Prog_ServerAddress address = {0};
        Check(Prog_ParseServer(&arena, StrFromCStr(good[i].typed), &address));
        Check(StrIsEqual(address.root, StrFromCStr(good[i].root)) && StrIsEqual(address.folder, StrFromCStr(good[i].folder)) && StrIsEqual(address.keyFile, StrFromCStr(good[i].keyFile)));
    }
    const char *bad[] = { "", " ", "@web", "me@", "-oProxyCommand=calc", "me@-web", "web:", "web:0", "web:65536", "web:port", "web:22x", "ssh -p 22x web", "a b", "http://web", "[fe80::1", "[]", "[zz]", "ssh -", "ssh web ls", "me@we;b", "sftp://", "sftp:///srv", "[::1]x" };
    for (u32 i = 0; i < CArrayCount(bad); ++i) {
        Prog_ServerAddress address = {0};
        Check(!Prog_ParseServer(&arena, StrFromCStr(bad[i]), &address));
    }
    Check(Prog_IsServerAddress(S("sftp://web")) && Prog_IsServerAddress(S("smb://nas/share")) && !Prog_IsServerAddress(S("sftp://")) && !Prog_IsServerAddress(S("C:/a")) && !Prog_IsServerAddress(S("file:///a")));
    Check(StrIsEqual(Prog_PercentEncoded(&arena, S("sftp://me@web/a b/\xD1\x8F#1%")), S("sftp://me@web/a%20b/%D1%8F%231%25")));
    Check(StrIsEqual(Prog_PercentDecoded(&arena, S("%D1%8F%20%0A%")), S("\xD1\x8F %0A%")));
    // Whatever is typed, it is read to its end and no further.
    u32 seed = 7;
    const char letters[] = "sfthp:/@[]%.-0123 \\\"=#\tHost*?\n";
    for (u32 i = 0; i < 20000; ++i) {
        ArenaMark mark = ArenaGetMark(&arena);
        seed = seed * 1664525 + 1013904223;
        u32 length = seed >> 27;
        char *text = ArenaPushArray(&arena, length + 1, char);
        for (u32 c = 0; c < length; ++c) seed = seed * 1664525 + 1013904223, text[c] = letters[(seed >> 16) % (sizeof(letters) - 1)];
        Prog_ServerAddress address = {0};
        // What is taken for an address gives the same one again.
        if (Prog_ParseServer(&arena, StrMake(text, length), &address)) {
            Prog_ServerAddress again = {0};
            Check(Prog_ParseServer(&arena, address.root, &again) && StrIsEqual(again.root, address.root) && !again.folder.length);
        }
        Prog_SshHosts hosts = { .v = ArenaPushArray(&arena, Prog_MaxSshHosts, Prog_SshHost) };
        ArrayStr includes = {0};
        Prog_ParseSshHosts(&arena, StrFormat(&arena, "Host %S", StrMake(text, length)), &hosts, &includes);
        ArenaRestore(mark);
    }
    ArenaRelease(&arena);
}

// The hosts of ~/.ssh/config, with those of the files it includes.
function void TestSshHosts(String folder)
{
    Arena arena = {0};
    String made = {0};
    Check(!P_CreateItem(&arena, folder, S("more"), true, &made).code);
    P_WriteFile(&arena, StrFormat(&arena, "%S/config", folder),
                S("# mine\r\nInclude more/*.conf\nHost web-prod web\n  HostName web.example.org\n  User=deploy\n\tport 2222\n  Port 99\n\nHost *.corp !bad ?x\n  User nobody\n"
                  "HOST \"quoted\"\n  hostname %h\n  Port 22\nMatch host web\n  User matched\nHost web\n  User late\n"));
    P_WriteFile(&arena, StrFormat(&arena, "%S/more/a.conf", folder), S("Host pi\n HostName 10.0.0.7 # at home\nInclude config\n"));
    P_WriteFile(&arena, StrFormat(&arena, "%S/more/b.txt", folder), S("Host unseen\n"));
    Prog_SshHosts hosts = {0};
    Prog_ReadSshHosts(&arena, folder, &hosts);
    Check(hosts.count == 4 && StrIsEqual(hosts.v[0].name, S("web-prod")) && StrIsEqual(hosts.v[1].name, S("web")) && StrIsEqual(hosts.v[2].name, S("quoted")) && StrIsEqual(hosts.v[3].name, S("pi")));
    for (u32 i = 0; i < 2 && hosts.count == 4; ++i) Check(StrIsEqual(hosts.v[i].host, S("web.example.org")) && StrIsEqual(hosts.v[i].user, S("deploy")) && hosts.v[i].port == 2222);
    if (hosts.count == 4) Check(StrIsEqual(hosts.v[2].host, S("quoted")) && hosts.v[2].port == 22 && StrIsEqual(hosts.v[3].host, S("10.0.0.7")));
    Prog_ReadSshHosts(&arena, StrFormat(&arena, "%S/none", folder), &hosts);
    Check(!hosts.count);
    ArenaRelease(&arena);
}

// Whether the dialog about a server has these in its boxes.
function b32 TestServerFields(const Prog_State *state, String address, String port, String user)
{
    return StrIsEqual(Prog_EditText(&state->servers.fields[Prog_ServerField_Address]), address) && StrIsEqual(Prog_EditText(&state->servers.fields[Prog_ServerField_Port]), port) &&
           StrIsEqual(Prog_EditText(&state->servers.fields[Prog_ServerField_User]), user);
}

// The dialog that connects to a server: an address put into its boxes however it is written, what is no address, and the hosts offered.
function void TestServerForm(Prog_State *state)
{
    local_persist const struct { String typed, port, user, address, shownPort, shownUser, root, folder; } forms[] = {
        // Box by box, the port at its usual one, with a scheme and without.
        { SInit("web.example.org"), SInit("22"), SInit("deploy"), SInit("web.example.org"), SInit("22"), SInit("deploy"), SInit("sftp://deploy@web.example.org"), SInit("") },
        { SInit("sftp://web.example.org"), SInit("7477"), SInit("a.b"), SInit("web.example.org"), SInit("7477"), SInit("a.b"), SInit("sftp://a.b@web.example.org:7477"), SInit("") },
        { SInit(" web.example.org "), SInit(""), SInit(" me "), SInit("web.example.org"), SInit(""), SInit(" me "), SInit("sftp://me@web.example.org"), SInit("") },
        // Whole, over what the other boxes had.
        { SInit("sftp://web.example.org:7477"), SInit("22"), SInit("me"), SInit("web.example.org"), SInit("7477"), SInit("me"), SInit("sftp://me@web.example.org:7477"), SInit("") },
        { SInit("web.example.org:22"), SInit("7477"), SInit(""), SInit("web.example.org"), SInit("22"), SInit(""), SInit("sftp://web.example.org"), SInit("") },
        { SInit("sftp://deploy@web.example.org:2222/var/my%20www/"), SInit("22"), SInit("me"), SInit("web.example.org/var/my www"), SInit("2222"), SInit("deploy"), SInit("sftp://deploy@web.example.org:2222"),
          SInit("/var/my www") },
        { SInit("ssh -p 2222 deploy@web.example.org"), SInit("22"), SInit(""), SInit("web.example.org"), SInit("2222"), SInit("deploy"), SInit("sftp://deploy@web.example.org:2222"), SInit("") },
        { SInit("me@[fe80::1]:99"), SInit("22"), SInit(""), SInit("[fe80::1]"), SInit("99"), SInit("me"), SInit("sftp://me@[fe80::1]:99"), SInit("") },
        // A host of ~/.ssh/config brings its user and port, which are left to it, and what is typed instead of them counts.
        { SInit("web-prod"), SInit("22"), SInit(""), SInit("web-prod"), SInit("2222"), SInit("deploy"), SInit("sftp://web-prod"), SInit("") },
        { SInit("web-prod"), SInit("99"), SInit("me"), SInit("web-prod"), SInit("99"), SInit("me"), SInit("sftp://me@web-prod:99"), SInit("") },
        // Another scheme's is left as it is, but for the user.
        { SInit("smb://nas/share/a"), SInit("22"), SInit("me"), SInit("smb://nas/share/a"), SInit("22"), SInit("me"), SInit("smb://me@nas"), SInit("/share/a") },
    };
    Prog__ServerForm(state, (String){0}, (String){0});
    Check(state->servers.ask == Prog_ServerAsk_Connect && state->servers.field == Prog_ServerField_Address && TestServerFields(state, S(""), S("22"), S("")));
    Prog_TextEdit *address = &state->servers.fields[Prog_ServerField_Address], *port = &state->servers.fields[Prog_ServerField_Port], *user = &state->servers.fields[Prog_ServerField_User];
    for (u32 i = 0; i < CArrayCount(forms); ++i) {
        Prog__SetEdit(address, forms[i].typed);
        Prog__SetEdit(port, forms[i].port);
        Prog__SetEdit(user, forms[i].user);
        // Leaving the box spreads it.
        state->servers.field = Prog_ServerField_Address;
        Prog_ServerFieldStep(state, 1);
        Check(state->servers.field == Prog_ServerField_Port && TestServerFields(state, forms[i].address, forms[i].shownPort, forms[i].shownUser));
        Prog_ServerAddress parts = {0};
        Check(Prog__ServerTyped(state, &parts) && StrIsEqual(parts.root, forms[i].root) && StrIsEqual(parts.folder, forms[i].folder));
        // The same from the start, with Enter.
        Prog__SetEdit(address, forms[i].typed);
        Prog__SetEdit(port, forms[i].port);
        Prog__SetEdit(user, forms[i].user);
        Check(Prog__ServerTyped(state, &parts) && StrIsEqual(parts.root, forms[i].root) && StrIsEqual(parts.folder, forms[i].folder));
        // And filled in again from the address it makes.
        Prog__SetEdit(user, (String){0});
        Prog__ServerFill(state, StrFormat(&state->frameArena, "%S%S", parts.root, parts.folder), (String){0});
        Check(Prog__ServerTyped(state, &parts) && StrIsEqual(parts.root, forms[i].root) && StrIsEqual(parts.folder, forms[i].folder));
    }
    // One the list has in full keeps its address, though ~/.ssh/config would do without the user and the port.
    Prog_Server *full = Prog__ServerMake(state, S("sftp://deploy@web-prod:2222"));
    Prog_EditServer(state, full);
    Prog_ServerAddress same = {0};
    Check(TestServerFields(state, S("web-prod"), S("2222"), S("deploy")) && Prog__ServerTyped(state, &same) && StrIsEqual(same.root, full->root));
    Prog__ServerDrop(state, state->servers.count - 1);
    Prog__ServerForm(state, (String){0}, (String){0});
    // What is wrong is marked and the dialog stays.
    local_persist const struct { String typed, port, user; u32 wrong; } wrongs[] = {
        { SInit("what is this"), SInit("22"), SInit(""), Prog_ServerField_Address }, { SInit("sftp://"), SInit("22"), SInit(""), Prog_ServerField_Address },
        { SInit(""), SInit("22"), SInit("me"), Prog_ServerField_Address },           { SInit("web"), SInit("0"), SInit(""), Prog_ServerField_Port },
        { SInit("web"), SInit("65536"), SInit(""), Prog_ServerField_Port },          { SInit("web"), SInit("2x"), SInit(""), Prog_ServerField_Port },
        { SInit("web"), SInit("22"), SInit("a/b"), Prog_ServerField_User },          { SInit("web"), SInit("22"), SInit("-oProxyCommand=x"), Prog_ServerField_User },
    };
    for (u32 i = 0; i < CArrayCount(wrongs); ++i) {
        Prog__SetEdit(address, wrongs[i].typed);
        Prog__SetEdit(port, wrongs[i].port);
        Prog__SetEdit(user, wrongs[i].user);
        Prog_ServerAnswer(state, 1);
        Check(state->servers.ask == Prog_ServerAsk_Connect && state->servers.wrong == wrongs[i].wrong && state->servers.field == wrongs[i].wrong);
    }
    // Tab goes round the boxes, the key's among them only once it holds one.
    u32 fields[Prog_ServerField_Count], without = Prog_ServerFields(state, fields);
    Check(without == 4 && fields[0] == Prog_ServerField_Address && fields[3] == Prog_ServerField_Password);
    state->servers.field = Prog_ServerField_Password;
    Prog_ServerFieldStep(state, 1);
    Check(state->servers.field == Prog_ServerField_Address);
    Prog_ServerFieldStep(state, -1);
    Check(state->servers.field == Prog_ServerField_Password);
    Prog__KeyPicked(state, S("C:/keys/web"));
    Check(Prog_ServerFields(state, fields) == without + (P_ServerTakesKeys() ? 1u : 0u));
    // The hosts offered: all but those in the list, narrowed by the address.
    u32 found[Prog_ShownSshHosts];
    Prog__SetEdit(address, (String){0});
    Check(Prog_SshMatches(state, found, Prog_ShownSshHosts) == 3 && found[0] == 0 && found[1] == 1 && Prog_SshMatches(state, found, 1) == 3);
    Prog__SetEdit(address, S("EXAMPLE"));
    Check(Prog_SshMatches(state, found, Prog_ShownSshHosts) == 1 && found[0] == 0);
    Prog__SetEdit(address, S("sftp://nowhere"));
    Check(!Prog_SshMatches(state, found, Prog_ShownSshHosts));
    // With the keyboard: an address pasted spreads at once, a port takes digits only, and Down chooses a host, which typing leaves again.
    Prog__ServerForm(state, (String){0}, (String){0});
    PlatformClipboardSetText(S("sftp://a.b@web.example.org:7477"));
    TestRenameKey(state, Key_V, KeyMod_Control);
    Check(TestServerFields(state, S("web.example.org"), S("7477"), S("a.b")) && state->servers.field == Prog_ServerField_Address);
    TestRenameKey(state, Key_Tab, 0);
    PlatformEvent digits[] = { { .kind = PlatformEventKind_Text, .codepoint = '2' }, { .kind = PlatformEventKind_Text, .codepoint = 'x' }, { .kind = PlatformEventKind_Text, .codepoint = '3' } };
    TestRenameInput(state, digits, CArrayCount(digits));
    Check(state->servers.field == Prog_ServerField_Port && StrIsEqual(Prog_EditText(port), S("23")));
    Prog__ServerForm(state, (String){0}, (String){0});
    TestRenameKey(state, Key_Down, 0);
    TestRenameKey(state, Key_Down, 0);
    Check(state->servers.pick == 2);
    PlatformEvent letter[] = { { .kind = PlatformEventKind_Text, .codepoint = 'p' } };
    TestRenameInput(state, letter, 1);
    Check(!state->servers.pick && Prog_EditText(address).length == 1);
    TestRenameKey(state, Key_Escape, 0);
    Prog_ProcessCommands(state);
    Check(!state->servers.ask);
    Prog__ServerForm(state, (String){0}, (String){0});
    Prog_ServerAnswer(state, 0);
    Check(!state->servers.ask && !address->length && !state->servers.wrong);
}

// The list of servers: read as written, saved, renamed, moved to another address and emptied.
function void TestServerList(String folder)
{
    Arena arena = {0};
    String file = StrFormat(&arena, "%S/Servers.conf", folder), text = {0};
    P_WriteFile(&arena, file, S("Shop\tsftp://deploy@web:2222/srv\tC:/keys/web\nnas\nnonsense here\nTwice\tsftp://deploy@web:2222\nPi\tsftp://pi@10.0.0.7\t\n"));
    Prog_State state = {0};
    Check(Prog_Init(&state, folder, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    state.configDirectory = folder;
    Prog_LoadServers(&state);
    Check(state.servers.count == 3);
    if (state.servers.count == 3) {
        Check(StrIsEqual(state.servers.v[0].name, S("Shop")) && StrIsEqual(state.servers.v[0].root, S("sftp://deploy@web:2222")) && StrIsEqual(state.servers.v[0].folder, S("/srv")) &&
              StrIsEqual(state.servers.v[0].keyFile, S("C:/keys/web")));
        Check(StrIsEqual(state.servers.v[1].name, S("nas")) && StrIsEqual(state.servers.v[1].root, S("sftp://nas")) && StrIsEqual(state.servers.v[2].name, S("Pi")));
        Check(StrIsEqual(Prog_ServerPath(&state, &state.servers.v[0]), S("sftp://deploy@web:2222/srv")) && Prog_SavedServer(&state, 2) == &state.servers.v[2] && !Prog_SavedServer(&state, 3));
        Check(Prog_ServerOf(&state, S("sftp://nas/any/folder")) == &state.servers.v[1] && !Prog_ServerOf(&state, S("sftp://nas:23/")));
        // Given a new name and address, which one of the list already has it does not take.
        Prog_EditServer(&state, &state.servers.v[1]);
        Check(state.servers.ask == Prog_ServerAsk_Edit && TestServerFields(&state, S("nas"), S("22"), S("")));
        Prog__SetEdit(&state.servers.fields[Prog_ServerField_Address], S("pi@10.0.0.7"));
        Prog_ServerAnswer(&state, 1);
        Check(state.servers.ask == Prog_ServerAsk_Edit && state.servers.wrong == Prog_ServerField_Address);
        Prog__SetEdit(&state.servers.fields[Prog_ServerField_Name], S("Box"));
        Prog__SetEdit(&state.servers.fields[Prog_ServerField_Address], S("nas/data"));
        Prog__SetEdit(&state.servers.fields[Prog_ServerField_Port], S("2022"));
        Prog__SetEdit(&state.servers.fields[Prog_ServerField_User], S("me"));
        Prog_ServerAnswer(&state, 1);
        Check(!state.servers.ask && state.servers.count == 3);
        Prog_RemoveServer(&state, Prog_ServerOf(&state, S("sftp://pi@10.0.0.7")));
        u32 slot = Prog__SaveSlot(Prog_ServersFile);
        for (u64 start = PlatformNowMicroseconds(); state.saves.saving[slot] && PlatformNowMicroseconds() - start < Millions(5); P__TestPause()) Prog_Tick(&state);
        Check(P_ReadFile(&arena, file, &text) && StrIndexStr(text, S("Box\tsftp://me@nas:2022/data"), SSF_None).exists && StrIndexStr(text, S("Shop\tsftp://deploy@web:2222/srv\tC:/keys/web"), SSF_None).exists &&
              !StrIndexStr(text, S("10.0.0.7"), SSF_None).exists && !StrIndexStr(text, S("nonsense"), SSF_None).exists);
        // The dialog that connects offers the hosts of ~/.ssh/config that are not in the list, by what is typed.
        Prog_SshHost known[] = { { .name = S("web-prod"), .host = S("web.example.org"), .user = S("deploy"), .port = 2222 }, { .name = S("pi") }, { .name = S("nas") } };
        state.servers.sshHosts = (Prog_SshHosts){ known, 3 };
        TestServerForm(&state);
        state.servers.sshHosts = (Prog_SshHosts){0};
    }
    state.configDirectory = (String){0};
    Prog_Release(&state);
    ArenaRelease(&arena);
}

function void TestServers(void)
{
    Arena arena = {0};
    String folder = StrFormat(&arena, "%S/servers", P_RunFolder(&arena)), made = {0};
    P_DeleteItems(&arena, &folder, 1, false, NULL);
    Check(!P_CreateItem(&arena, P_RunFolder(&arena), S("servers"), true, &made).code);
    TestServerAddresses();
    TestSshHosts(folder);
    TestServerList(folder);
    P_DeleteItems(&arena, &folder, 1, false, NULL);
    ArenaRelease(&arena);
}

#if defined(_WIN32)
// The SFTP client, against Git for Windows' sftp-server, which this program starts in ssh's place: LANTERN_SSH names it, and LANTERN_FAKE_SSH says
// what it asks and how it fails first. Where Git is not installed, only what needs no server is tested.

#define TestSftpServer S("C:/Program Files/Git/usr/lib/ssh/sftp-server.exe")
#define TestSftpKey "SHA256:Zm9ydHktdHdvIGlzIHRoZSBhbnN3ZXIgdG8gYWxsIG9m"

// Asks `question` as ssh does, through the program SSH_ASKPASS names, and gives its answer; empty when it gave none.
function String TestFakeAsk(Arena *arena, String question)
{
    String program = P_EnvironmentValue(arena, S("SSH_ASKPASS")), arguments[] = { program, question }, output = {0};
    if (!P_RunCommand(arena, S("C:/"), arguments, CArrayCount(arguments), 10000, &output, false)) return (String){0};
    while (output.length && (output.value[output.length - 1] == '\n' || output.value[output.length - 1] == '\r')) --output.length;
    return output;
}

// Whether this run stands in for ssh, which is then over with the exit code `code`.
function b32 TestFakeSsh(i32 *code)
{
    Arena arena = {0};
    String script = P_EnvironmentValue(&arena, S("LANTERN_FAKE_SSH"));
    i32 count = 0;
    LPWSTR *arguments = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!script.length || count < 6 || lstrcmpW(arguments[1], L"-o")) return false;
    *code = 255;
    // It ends as ssh's own arguments do: -s -- <host> sftp.
    if (lstrcmpW(arguments[count - 4], L"-s") || lstrcmpW(arguments[count - 3], L"--") || lstrcmpW(arguments[count - 1], L"sftp")) return true;
    ArrayStr steps = StrSplit(&arena, script, ';');
    String command = StrFormat(&arena, "\"%S\"", TestSftpServer);
    for (u64 i = 0; i < steps.header.count; ++i) {
        Index equals = StrIndexChar(steps.v[i], '=', SSF_None);
        String step = equals.exists ? StrFromTo(steps.v[i], 0, (i64)equals.value) : steps.v[i], value = equals.exists ? StrFrom(steps.v[i], equals.value + 1) : (String){0};
        if (StrIsEqual(step, S("if"))) {
            // The next step only while the file is there, for a manual run.
            if (!P_PathExists(value)) ++i;
        } else if (StrIsEqual(step, S("trust")) && !P_PathExists(value)) {
            String answer = TestFakeAsk(&arena, S("The authenticity of host 'fake (127.0.0.1)' can't be established.\nED25519 key fingerprint is " TestSftpKey ".\n"
                                                  "This key is not known by any other names.\nAre you sure you want to continue connecting (yes/no/[fingerprint])? "));
            if (!StrIsEqual(answer, S(TestSftpKey))) {
                fprintf(stderr, "Host key verification failed.\r\n");
                return true;
            }
            P_WriteFile(&arena, value, S("known"));
        } else if (StrIsEqual(step, S("changed"))) {
            fprintf(stderr, "@@@@@@@@@@\r\n@    WARNING: REMOTE HOST IDENTIFICATION HAS CHANGED!     @\r\nThe fingerprint for the ED25519 key sent by the remote host is\n" TestSftpKey ".\r\n"
                            "Offending ED25519 key in %.*s:1\r\nHost key for [fake]:2222 has changed and you have requested strict checking.\r\nHost key verification failed.\r\n", (i32)value.length, value.value);
            return true;
        } else if (StrIsEqual(step, S("password")) || StrIsEqual(step, S("code"))) {
            b32 password = StrIsEqual(step, S("password"));
            if (!StrIsEqual(TestFakeAsk(&arena, password ? S("me@fake's password: ") : S("(me@fake) Verification code: ")), value)) {
                fprintf(stderr, "me@fake: Permission denied (publickey,password).\r\n");
                return true;
            }
        } else if (StrIsEqual(step, S("denied"))) {
            fprintf(stderr, "me@fake: Permission denied (publickey).\r\n");
            return true;
        } else if (StrIsEqual(step, S("refused"))) {
            fprintf(stderr, "ssh: connect to host fake port 22: Connection refused\r\n");
            return true;
        } else if (StrIsEqual(step, S("folder"))) {
            // Where the server starts, for a manual run.
            command = StrFormat(&arena, "%S -d \"%S\"", command, value);
        } else if (StrIsEqual(step, S("readonly"))) {
            command = StrFormat(&arena, "%S -R", command);
        } else if (StrIsEqual(step, S("greets"))) {
            HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD written = 0;
            WriteFile(out, "Welcome to fake!\n", 17, &written, NULL);
        } else if (StrIsEqual(step, S("hangs"))) {
            Sleep(20000);
            return true;
        }
    }
    STARTUPINFOW startup = { .cb = sizeof(startup), .dwFlags = STARTF_USESTDHANDLES, .hStdInput = GetStdHandle(STD_INPUT_HANDLE), .hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE),
                             .hStdError = GetStdHandle(STD_ERROR_HANDLE) };
    PROCESS_INFORMATION process = {0};
    // The library it runs on is in Git's own folder of programs, which is on the PATH only in Git's shell.
    String path = StrFormat(&arena, "%S/usr/bin;%S", Prog_ParentPath(Prog_ParentPath(Prog_ParentPath(Prog_ParentPath(TestSftpServer)))), P_EnvironmentValue(&arena, S("PATH")));
    SetEnvironmentVariableW(L"PATH", P__FilePathWide(&arena, path));
    if (!CreateProcessW(P__FilePathWide(&arena, TestSftpServer), P__FilePathWide(&arena, command), NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, NULL, &startup, &process)) return true;
    WaitForSingleObject(process.hProcess, INFINITE);
    *code = 0;
    return true;
}

// A path of this computer as its sftp-server names it, "/c/folder" for "C:/folder".
function String TestSftpPath(Arena *arena, String path)
{
    char drive = path.value[0];
    return StrFormat(arena, "/%c%S", drive >= 'A' && drive <= 'Z' ? drive + 32 : drive, StrFrom(path, 2));
}

// What an attempt that was to go well came back with, as it depends on the computer it runs on.
function void TestSftpTell(const P_ServerReply *reply)
{
    if (!reply->error.code) return;
    fprintf(stderr, "sftp: error %u \"%.*s\", need %u, question \"%.*s\"\n", (u32)reply->error.code, (i32)reply->error.message.length, reply->error.message.value ? reply->error.message.value : "",
            (u32)reply->need, (i32)reply->question.length, reply->question.value ? reply->question.value : "");
}

function void TestSftpScript(String script)
{
    Scratch scratch = GetScratch();
    SetEnvironmentVariableW(L"LANTERN_FAKE_SSH", P__FilePathWide(scratch.arena, script));
    ReleaseScratch(scratch);
}

typedef struct TestSftpCancel {
    P_CancelToken *cancel;
    P_Progress *progress;
} TestSftpCancel;

// Cancels once a megabyte has gone.
function DWORD WINAPI TestSftpCancelThread(void *user)
{
    TestSftpCancel *input = user;
    for (u32 i = 0; i < 2000 && atomic_load(&input->progress->doneBytes) < (1u << 20); ++i) P_Sleep(1);
    P_RequestCancel(input->cancel);
    return 0;
}

// The parsing of what a server sends, which may be anything.
function void TestSftpParsing(void)
{
    Arena arena = {0};
    Check(P_IsServerPath(S("sftp://host")) && P_IsServerPath(S("sftp://me@host:22/a")) && !P_IsServerPath(S("sftp://")) && !P_IsServerPath(S("C:/sftp://a")));
    Check(StrIsEqual(P__ServerAbsolute(&arena, S("sftp://host/a//b/./../c/")), S("sftp://host/a/c")));
    Check(StrIsEqual(P__ServerAbsolute(&arena, S("sftp://host/../..")), S("sftp://host/")));
    Check(StrIsEqual(P__ServerAbsolute(&arena, S("sftp://host")), S("sftp://host/")));
    String inside = {0};
    Check(StrIsEqual(P__ServerRootOf(S("sftp://me@host:22/a/b/"), &inside), S("sftp://me@host:22")) && StrIsEqual(inside, S("/a/b")));
    Check(StrIsEqual(P__ServerRootOf(S("sftp://host/"), &inside), S("sftp://host")) && StrIsEqual(inside, S("/")));
    Check(!P__SftpNameSafe(S("..")) && !P__SftpNameSafe(S("a/b")) && !P__SftpNameSafe(S("")) && P__SftpNameSafe(S("a:b")));
    Check(StrIsEqual(P__LocalName(&arena, S("a:b?.txt")), S("a_b_.txt")) && StrIsEqual(P__LocalName(&arena, S("dot.")), S("dot_")) && StrIsEqual(P__LocalName(&arena, S("con")), S("_con")));
    Check(StrIsEqual(P__LocalName(&arena, S("a\\b")), S("a_b")));
    Check(StrIsEqual(P__NumberedLeaf(&arena, S("a.txt"), false, 2), S("a (2).txt")) && StrIsEqual(P__NumberedLeaf(&arena, S(".profile"), false, 3), S(".profile (3)")));
    Check(StrIsEqual(P__NumberedLeaf(&arena, S("v1.2"), true, 2), S("v1.2 (2)")));
    Check(StrIsEqual(P__KeyFingerprint(S("ED25519 key fingerprint is " TestSftpKey ".\n")), S(TestSftpKey)) && !P__KeyFingerprint(S("SHA256:")).length);
    // Answers cut short, too long and out of nowhere.
    P__SftpServer server = {0};
    P__SftpSlot slots[P__SftpSlots] = {0};
    server.slots = slots;
    b32 garbled = false;
    Check(P__SftpTakeAnswers(&server, S("\0\0"), &garbled) == 0 && !garbled);
    Check(P__SftpTakeAnswers(&server, S("Welcome to fake!"), &garbled) == 0 && garbled);
    garbled = false;
    Check(P__SftpTakeAnswers(&server, S("\0\0\0\5\2\0\0\0\3"), &garbled) == 9 && server.ready && !garbled);
    slots[7] = (P__SftpSlot){ .id = 9 }, slots[8] = (P__SftpSlot){ .id = 10, .left = true };
    Check(P__SftpTakeAnswers(&server, S("\0\0\0\5\x65\0\0\0\x0a\0\0\0\6\x67\0\0\0\x09z\0\0"), &garbled) == 19 && !slots[8].id && slots[7].done && StrIsEqual(slots[7].answer, S("z")));
    ArenaRelease(&slots[7].arena);
    // A listing that says it holds more than it does.
    P__SftpReader reader = { .left = S("\0\0\0\2ab\0\0\0\xff") };
    Check(StrIsEqual(P__SftpTakeText(&reader), S("ab")) && !P__SftpTakeText(&reader).length && reader.bad && !P__SftpTake32(&reader));
    ArenaRelease(&arena);
}

// A drag of a server's items, and one of files into a server's folder: what each does by the keys held, and what the program is given to do.
function void TestSftpDrops(String local)
{
    Arena arena = {0};
    String names[] = { S("one.txt"), S("two") }, folder = S("sftp://me@fake/a"), paths[2], directory = {0};
    for (u32 i = 0; i < 2; ++i) paths[i] = StrFormat(&arena, "%S/%S", folder, names[i]);
    IDataObject *data = P__ServerDataObject(paths, 2);
    Check(data && !P__ServerDataObject(&local, 1));
    if (!data) return;
    const DWORD all = DROPEFFECT_COPY | DROPEFFECT_MOVE | DROPEFFECT_LINK;
    const struct { String into; DWORD keys, effect; } cases[] = {
        { local, 0, DROPEFFECT_COPY }, { local, MK_SHIFT, DROPEFFECT_MOVE },
        { S("sftp://me@fake/b"), 0, DROPEFFECT_MOVE }, { S("sftp://me@fake/b"), MK_CONTROL, DROPEFFECT_COPY }, { S("sftp://me@fake/"), 0, DROPEFFECT_MOVE },
        { S("sftp://me@fake/a"), 0, DROPEFFECT_NONE }, { S("sftp://me@fake/a/"), 0, DROPEFFECT_NONE }, { S("sftp://me@fake/a"), MK_CONTROL, DROPEFFECT_COPY },
        { S("sftp://other/a"), 0, DROPEFFECT_COPY }, { S(""), 0, DROPEFFECT_NONE },
    };
    for (u32 i = 0; i < CArrayCount(cases); ++i) {
        P_SetDropDirectory(cases[i].into);
        P__DropEnter(data);
        DWORD effect = all;
        P__DropOver(cases[i].keys, (POINTL){0}, &effect);
        Check(effect == cases[i].effect);
        effect = all;
        b32 move = false, taken = P__DropDrop(cases[i].keys, (POINTL){0}, &effect);
        ArrayStr files = P_TakeDroppedFiles(&arena, &directory, &move);
        Check(taken == (cases[i].effect != DROPEFFECT_NONE) && files.header.count == (taken ? 2u : 0u) && effect != DROPEFFECT_MOVE);
        if (taken && files.header.count == 2) Check(move == (cases[i].effect == DROPEFFECT_MOVE) && StrIsEqual(directory, cases[i].into) && StrIsEqual(files.v[1], paths[1]));
    }
    data->lpVtbl->Release(data);
    // Files on disk go to a server as copies, or moved with Shift, which the source of the drag is not told, as it would delete them at once.
    P_WriteFile(&arena, StrFormat(&arena, "%S/dragged.txt", local), S("x"));
    String dragged = StrFormat(&arena, "%S/dragged.txt", local);
    data = P__ShellDataObject(&dragged, 1);
    Check(data != NULL);
    if (data) {
        P_SetDropDirectory(folder);
        for (u32 shift = 0; shift < 2; ++shift) {
            P__DropEnter(data);
            DWORD effect = all;
            b32 move = false, taken = P__DropDrop(shift ? MK_SHIFT : 0, (POINTL){0}, &effect);
            ArrayStr files = P_TakeDroppedFiles(&arena, &directory, &move);
            Check(taken && effect == DROPEFFECT_COPY && move == (shift != 0) && files.header.count == 1 && StrIsEqual(directory, folder) && Prog_SamePath(files.v[0], dragged));
        }
        data->lpVtbl->Release(data);
    }
    P_SetDropDirectory((String){0});
    // The menu, icon and kind of drive of what is there need no server.
    P_ContextMenu menu = {0};
    Check(P_ContextMenuOpen(&arena, folder, names, 2, &menu) && menu.rootCount == menu.count && StrIsEqual(menu.items[0].verb, S("open")));
    for (u32 i = 0; i < menu.rootCount; ++i) Check(!StrIsEqual(menu.items[i].verb, S("rename")));
    P_ContextMenuClose(&menu);
    Check(P_ContextMenuOpen(&arena, folder, NULL, 0, &menu) && menu.items[menu.rootCount - 1].childCount == 2 && menu.items[menu.rootCount - 1].firstChild + 2 == menu.count);
    P_ContextMenuClose(&menu);
    Check(StrIsEqual(P_FileIconKey(&arena, S("sftp://me@fake/a/setup.EXE"), P_FileKind_File), S(".exe")) && P_PathDriveKind(folder) == P_DriveKind_Network);
    P_Image image = {0};
    Check(P_LoadFileIcon(&arena, S("sftp://me@fake/a/x.txt"), P_FileKind_File, 16, 1, true, &image) && !P_LoadFileThumbnail(&arena, S("sftp://me@fake/a/x.png"), P_FileKind_File, 64, true, NULL, &image));
    String who = {0};
    Check(Prog_AsksPassword(S("me@web's password: "), &who) && StrIsEqual(who, S("me@web")) && Prog_AsksPassword(S("(me@web) Password: "), &who) && StrIsEqual(who, S("me@web")));
    Check(!Prog_AsksPassword(S("(me@web) Verification code: "), &who) && !Prog_AsksPassword(S("Enter passphrase for key 'C:/Users/me/.ssh/id': "), &who) && !Prog_AsksPassword(S("("), &who));
    ArenaRelease(&arena);
}

function void TestSftpTransfers(Arena *arena, String local, String remote)
{
    P_FileError error = {0};
    P_CancelToken cancel = {0};
    ArrayStr placed = {0};
    // New items, whose taken names are numbered, and what is in them.
    String made = {0};
    Check(!P_CreateItem(arena, remote, S("Sub"), true, &made).code && StrIsEqual(made, S("Sub")));
    Check(!P_CreateItem(arena, remote, S("Sub"), true, &made).code && StrIsEqual(made, S("Sub (2)")));
    Check(!P_CreateItem(arena, remote, S("empty.txt"), false, &made).code && !P_CreateItem(arena, remote, S("empty.txt"), false, &made).code && StrIsEqual(made, S("empty (2).txt")));
    Check(P_CreateItem(arena, remote, S("a/b"), true, &made).code);
    String subfolder = StrFormat(arena, "%S/Sub", remote), again = StrFormat(arena, "%S/Sub (2)", remote);
    Check(P_IsDirectory(subfolder) && P_IsDirectory(again) && !P_IsDirectory(StrFormat(arena, "%S/empty.txt", remote)) && !P_PathExists(StrFormat(arena, "%S/none", remote)));
    Check(!P_RenamePath(arena, remote, S("Sub (2)"), S("Имя 🙂")).code && P_RenamePath(arena, remote, S("Имя 🙂"), S("Sub")).code);
    P_DirectoryResult listing = P_EnumerateDirectory(arena, remote, NULL);
    P_File *named = TestFindFile(listing.files, S("Имя 🙂"));
    Check(!listing.errorCode && listing.files.header.count == 4 && named && named->kind == P_FileKind_Directory && named->metadataValid);
    // A folder goes there with everything in it: a file larger than all the writes under way at once, an empty one and one whose name has spaces.
    String source = StrFormat(arena, "%S/up", local), inner = StrFormat(arena, "%S/up/in ner", local);
    Check(!P_CreateItem(arena, local, S("up"), true, &made).code && !P_CreateItem(arena, source, S("in ner"), true, &made).code);
    u64 size = Megabytes(5) + 123;
    char *bytes = ArenaPushArrayNoZero(arena, size, char);
    for (u64 i = 0; i < size; ++i) bytes[i] = (char)(i * 2654435761u >> 13);
    String large = StrMake(bytes, size);
    Check(!P_WriteFile(arena, StrFormat(arena, "%S/large.bin", inner), large).code && !P_WriteFile(arena, StrFormat(arena, "%S/none", source), S("")).code);
    for (u32 i = 0; i < 40; ++i) Check(!P_WriteFile(arena, StrFormat(arena, "%S/small %u.txt", source, i), StrFormat(arena, "%u", i)).code);
    P_Progress progress = {0};
    error = P_TransferItems(arena, &source, 1, subfolder, false, &progress, &placed, &cancel);
    Check(!error.code && placed.header.count == 1 && StrIsEqual(placed.v[0], StrFormat(arena, "%S/up", subfolder)));
    Check(atomic_load(&progress.doneBytes) == atomic_load(&progress.totalBytes) && atomic_load(&progress.totalBytes) > size && atomic_load(&progress.doneItems) == 1);
    P_DirectoryTotals totals = {0};
    ArrayStr below = {0};
    Check(P_CountFolder(arena, placed.v[0], &totals, &below, NULL, NULL) && totals.files == 41 && totals.folders == 1 && below.header.count == 1);
    u64 there = 0;
    Check(P_FileSize(StrFormat(arena, "%S/up/in ner/large.bin", subfolder), &there) && there == size);
    // And back beside itself, the same bytes and times.
    String back = StrFormat(arena, "%S/up", subfolder), wrote = {0};
    error = P_TransferItems(arena, &back, 1, local, false, &(P_Progress){ .policy = P_Conflict_KeepBoth }, &placed, &cancel);
    Check(!error.code && placed.header.count == 1 && StrIsEqual(placed.v[0], StrFormat(arena, "%S/up (2)", local)));
    Check(P_ReadFile(arena, StrFormat(arena, "%S/up (2)/in ner/large.bin", local), &wrote) && StrIsEqual(wrote, large));
    i64 before = P_FileModifiedTime(StrFormat(arena, "%S/large.bin", inner)), after = P_FileModifiedTime(StrFormat(arena, "%S/up (2)/in ner/large.bin", local));
    Check(before && before == after);
    // Over a file that is there: skipped, both kept and replaced, by what the program answers.
    String note = StrFormat(arena, "%S/note.txt", local), noteThere = StrFormat(arena, "%S/note.txt", remote);
    Check(!P_WriteFile(arena, note, S("one")).code && !P_TransferItems(arena, &note, 1, remote, false, NULL, NULL, &cancel).code);
    Check(!P_WriteFile(arena, note, S("two!")).code);
    Check(!P_TransferItems(arena, &note, 1, remote, false, &(P_Progress){ .policy = P_Conflict_Skip }, &placed, &cancel).code && !placed.v[0].length && P_FileSize(noteThere, &there) && there == 3);
    Check(!P_TransferItems(arena, &note, 1, remote, false, &(P_Progress){ .policy = P_Conflict_KeepBoth }, &placed, &cancel).code && StrIsEqual(placed.v[0], StrFormat(arena, "%S/note (2).txt", remote)));
    Check(!P_TransferItems(arena, &note, 1, remote, false, &(P_Progress){ .policy = P_Conflict_Replace }, &placed, &cancel).code && StrIsEqual(placed.v[0], noteThere) && P_FileSize(noteThere, &there) && there == 4);
    // Moves: within the server by its name, and off it.
    Check(!P_TransferItems(arena, &noteThere, 1, subfolder, true, NULL, &placed, &cancel).code && StrIsEqual(placed.v[0], StrFormat(arena, "%S/note.txt", subfolder)) && !P_PathExists(noteThere));
    noteThere = placed.v[0];
    Check(!P_TransferItems(arena, &noteThere, 1, inner, true, NULL, &placed, &cancel).code && !P_PathExists(noteThere) && P_ReadFile(arena, StrFormat(arena, "%S/note.txt", inner), &wrote) && StrIsEqual(wrote, S("two!")));
    Check(P_TransferItems(arena, &subfolder, 1, StrFormat(arena, "%S/up", subfolder), false, NULL, NULL, &cancel).code);
    // A copy on the server itself goes through this computer.
    String empties[] = { StrFormat(arena, "%S/note (2).txt", remote), StrFormat(arena, "%S/empty.txt", remote) };
    Check(!P_TransferItems(arena, empties, 2, subfolder, false, NULL, &placed, &cancel).code && P_FileSize(StrFormat(arena, "%S/note (2).txt", subfolder), &there) && there == 4 && P_PathExists(empties[0]));
    // One given up partway leaves nothing behind.
    String big = StrFormat(arena, "%S/big.bin", local);
    char *zeros = ArenaPushArray(arena, Megabytes(64), char);
    Check(!P_WriteFile(arena, big, StrMake(zeros, Megabytes(64))).code);
    P_Progress stopped = {0};
    TestSftpCancel cancels = { &cancel, &stopped };
    HANDLE thread = CreateThread(NULL, 0, TestSftpCancelThread, &cancels, 0, NULL);
    error = P_TransferItems(arena, &big, 1, remote, false, &stopped, &placed, &cancel);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    Check(error.code == ERROR_CANCELLED && !placed.v[0].length);
    listing = P_EnumerateDirectory(arena, remote, NULL);
    Check(!listing.errorCode && !TestFindFile(listing.files, S("big.bin")));
    for (u64 i = 0; i < listing.files.header.count; ++i) Check(!StrIndexStr(listing.files.v[i].name, S(".part"), SSF_None).exists);
    // Deleting takes everything in a folder, and the bin is refused.
    Check(P_TrashItems(arena, &subfolder, 1).code && P_PathExists(subfolder));
    Check(!P_DeleteItems(arena, &subfolder, 1, true, NULL).code && !P_PathExists(subfolder));
    Check(P_DeleteItems(arena, &subfolder, 1, true, NULL).code);
}

// Whether `*done` comes to be within a few seconds, the program running meanwhile.
#define TestSftpUntil(state, done) \
    do { \
        for (u64 start = PlatformNowMicroseconds(); !(done) && PlatformNowMicroseconds() - start < Millions(8); P__TestPause()) { \
            Prog_Tick(state); \
        } \
        Check(done); \
    } while (0)

// Connecting through the dialog: the password typed in it is given once the server is trusted, a wrong one is asked for again, and a server
// that cannot be reached brings the dialog back as it was filled in.
function void TestSftpForm(Prog_State *state, String remote, String known)
{
    Arena arena = {0};
    String shown = Prog_ServerShown(remote);
    for (u32 wrong = 0; wrong < 2; ++wrong) {
        Prog_RemoveServer(state, Prog_ServerOf(state, remote));
        P_DeleteItems(&arena, &known, 1, false, NULL);
        TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame", known));
        Prog__ServerForm(state, (String){0}, (String){0});
        Prog__SetEdit(&state->servers.fields[Prog_ServerField_Address], shown);
        Prog__SetEdit(&state->servers.fields[Prog_ServerField_Password], wrong ? S("wrong") : S("open sesame"));
        Prog_ServerAnswer(state, 1);
        Prog_Server *server = Prog_ServerOf(state, remote);
        Check(!state->servers.ask && server && server->opens && server->password.length && !state->servers.fields[Prog_ServerField_Password].length);
        if (!server) break;
        // Nothing is sent before the server is trusted.
        TestSftpUntil(state, state->servers.ask == Prog_ServerAsk_Trust);
        Check(!server->answerCount && server->password.length);
        Prog_ServerAnswer(state, 1);
        if (wrong) {
            TestSftpUntil(state, state->servers.ask == Prog_ServerAsk_Password);
            Check(state->servers.wrong == Prog_ServerField_Password && !server->password.length);
            Prog__SetEdit(&state->servers.fields[Prog_ServerField_Password], S("open sesame"));
            Prog_ServerAnswer(state, 1);
        }
        TestSftpUntil(state, state->servers.ask == Prog_ServerAsk_Password || P_ServerStateOf(remote) == P_ServerState_On);
        TestSftpUntil(state, !server->job && !state->panel.directoryJob);
        Check(!state->servers.ask && server->saved && !server->answerCount && !server->password.length && StrIsEqual(state->tab.directory.path, remote));
    }
    Prog_RemoveServer(state, Prog_ServerOf(state, remote));
    TestSftpScript(S("refused"));
    Prog__ServerForm(state, remote, (String){0});
    Prog__SetEdit(&state->servers.fields[Prog_ServerField_Password], S("typed"));
    Prog_ServerAnswer(state, 1);
    TestSftpUntil(state, state->servers.ask == Prog_ServerAsk_Connect);
    Check(state->servers.error.length && StrIsEqual(Prog_EditText(&state->servers.fields[Prog_ServerField_Password]), S("typed")) && StrIsEqual(Prog_EditText(&state->servers.fields[Prog_ServerField_User]), S("me")));
    Prog_ServerAnswer(state, 0);
    Check(!state->servers.ask && !Prog_SavedServer(state, 0));
    ArenaRelease(&arena);
}

// The program's side of connecting: the questions, the folder that opens, the list it is kept in, a connection that goes and comes back,
// and one that the user ends.
function void TestSftpProgram(String local, String remote, String known)
{
    Arena arena = {0};
    Prog_State state = {0};
    Check(Prog_Init(&state, local, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    state.configDirectory = local;
    Check(TestWaitDirectory(&state));
    P_DeleteItems(&arena, &known, 1, false, NULL);
    TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame", known));
    // Given up at the first question, it is neither kept nor asked about again.
    Prog_OpenServer(&state, remote, (String){0}, false);
    Check(state.servers.count == 1 && Prog_SavedServer(&state, 0));
    TestSftpUntil(&state, state.servers.ask == Prog_ServerAsk_Trust);
    Prog_ServerAnswer(&state, 0);
    Check(!state.servers.ask && !Prog_SavedServer(&state, 0) && StrIsEqual(state.tab.directory.path, local));
    Prog_OpenServer(&state, remote, (String){0}, false);
    TestSftpUntil(&state, state.servers.ask == Prog_ServerAsk_Trust);
    Prog_ServerAnswer(&state, 1);
    TestSftpUntil(&state, state.servers.ask == Prog_ServerAsk_Password);
    Prog__SetEdit(&state.servers.fields[Prog_ServerField_Password], S("wrong"));
    Prog_ServerAnswer(&state, 1);
    TestSftpUntil(&state, state.servers.wrong);
    Check(state.servers.ask == Prog_ServerAsk_Password);
    Prog__SetEdit(&state.servers.fields[Prog_ServerField_Password], S("open sesame"));
    Prog_ServerAnswer(&state, 1);
    TestSftpUntil(&state, !state.servers.ask && StrIsEqual(state.tab.directory.path, remote) && !state.panel.directoryJob);
    Prog_Server *server = Prog_ServerOf(&state, remote);
    Check(server && server->saved && !server->answerCount && !state.panel.error.length && !state.servers.fields[Prog_ServerField_Password].length);
    if (server && server->saved) {
        String text = {0};
        TestSftpUntil(&state, P_ReadFile(&arena, StrFormat(&arena, "%S/Servers.conf", local), &text) && text.length);
        Check(StrIndexStr(text, S("fake\tsftp://me@fake"), SSF_None).exists);
        // Lost, it is made again by itself, and what was shown stays meanwhile.
        u64 count = state.tab.directory.count;
        P__SftpServer *connection = P__SftpFind(remote, false);
        TerminateJobObject(connection->group, 1);
        TestSftpUntil(&state, server->lost);
        Check(server->retryAt && state.tab.directory.count == count);
        server->retryAt = 1;
        TestSftpUntil(&state, !server->lost && P_ServerStateOf(remote) == P_ServerState_On && !state.panel.directoryJob);
        Check(!state.panel.error.length && state.tab.directory.count == count);
        // Ended by the user, it stays so until it is asked for.
        Prog_DisconnectServer(&state, server);
        for (u32 i = 0; i < 30; ++i, P__TestPause()) {
            Prog_Tick(&state);
            Prog_ServersTick(&state, PlatformNowMicroseconds());
        }
        Check(server->parted && !server->job && !server->retryAt && P_ServerStateOf(remote) == P_ServerState_Off);
        TestSftpForm(&state, remote, known);
    }
    state.configDirectory = (String){0};
    Prog_Release(&state);
    P_ServerDisconnect(remote);
    ArenaRelease(&arena);
}

// The server's file `path`, as it is.
function String TestSftpText(Arena *arena, String path)
{
    String result = {0};
    P_ReadFile(arena, path, &result);
    return result;
}

// Opening a server's file, and what is saved in its copy going back: at once, once the connection is back, and only as the user says where the
// server's changed meanwhile; and the window that stays open until it is there. `folder` is the server's on disk.
function void TestSftpEditing(String local, String remote, String folder)
{
    Arena arena = {0};
    Prog_State state = {0};
    Check(Prog_Init(&state, remote, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    TestSftpUntil(&state, !state.panel.directoryJob && state.tab.directory.count);
    wchar opener[MAX_PATH] = {0};
    u32 length = GetSystemDirectoryW(opener, CArrayCount(opener) - 12);
    MemCopy(opener + length, L"\\where.exe", sizeof(L"\\where.exe"));
    SetEnvironmentVariableW(L"LANTERN_OPEN", opener);
    String path = StrFormat(&arena, "%S/site.conf", remote), there = StrFormat(&arena, "%S/site.conf", folder), beside = StrFormat(&arena, "%S/site (2).conf", folder);
    P_WriteFile(&arena, there, S("one"));
    // One that is not there is told of, and forgotten.
    Prog_OpenFile(&state, StrFormat(&arena, "%S/none.conf", remote));
    Check(state.opened.files.header.count == 1 && state.opened.files.v[0].job);
    TestSftpUntil(&state, !state.opened.files.header.count && state.notices.count);
    Prog_OpenFile(&state, path);
    Prog_OpenFile(&state, path);
    Check(state.opened.files.header.count == 1);
    TestSftpUntil(&state, state.opened.files.header.count && !state.opened.files.v[0].job);
    Prog_OpenedFile *file = &state.opened.files.v[0];
    Check(StrIsEqual(TestSftpText(&arena, file->copy), S("one")) && StrIsEqual(Prog_FolderName(file->copy), S("site.conf")) && !file->unsent);
    // Brought down to preview, it is one file until the server's changes, and not brought down unasked.
    String shown = Prog_ServerCopy(&arena, path, false, NULL, NULL);
    Check(!shown.length);
    shown = Prog_ServerCopy(&arena, path, true, NULL, NULL);
    Check(shown.length && !StrIsEqual(shown, file->copy) && StrIsEqual(Prog_ServerCopy(&arena, path, false, NULL, NULL), shown));
    // A save goes back, in place, and is the version known from then on.
    P_WriteFile(&arena, file->copy, S("one and two"));
    TestSftpUntil(&state, file->unsent);
    Check(!Prog_MayClose(&state));
    u32 closed = TestWindowCalls[2];
    TestSftpUntil(&state, !file->unsent && !file->job);
    Check(StrIsEqual(TestSftpText(&arena, there), S("one and two")) && !file->asks);
    // The window asked to close meanwhile does, now that it is there.
    TestSftpUntil(&state, TestWindowCalls[2] == closed + 1);
    Check(Prog_MayClose(&state) && !state.opened.quitAsked);
    Check(!Prog_ServerCopy(&arena, path, false, NULL, NULL).length);
    // Changed on the server too, it asks; neither, then its own version beside, which later saves go to.
    P_WriteFile(&arena, there, S("another's"));
    P_WriteFile(&arena, file->copy, S("mine"));
    TestSftpUntil(&state, file->asks);
    Check(StrIsEqual(TestSftpText(&arena, there), S("another's")) && file->theirs.size == 9 && Prog_OpenedAsked(&state) == file);
    Prog_AnswerOpened(&state, 0);
    for (u32 i = 0; i < 60; ++i, P__TestPause()) Prog_Tick(&state);
    Check(!file->asks && !file->job && file->unsent && StrIsEqual(TestSftpText(&arena, there), S("another's")) && !Prog_MayClose(&state));
    Prog_AnswerQuit(&state, false);
    Check(!state.opened.quitAsked && !state.opened.quitAnyway);
    P_WriteFile(&arena, file->copy, S("mine again"));
    TestSftpUntil(&state, file->asks);
    Prog_AnswerOpened(&state, 2);
    TestSftpUntil(&state, !file->unsent && !file->job);
    Check(StrIsEqual(TestSftpText(&arena, there), S("another's")) && StrIsEqual(TestSftpText(&arena, beside), S("mine again")) && StrIsEqual(Prog_FolderName(file->path), S("site (2).conf")));
    P_WriteFile(&arena, file->copy, S("mine once more"));
    TestSftpUntil(&state, file->unsent);
    TestSftpUntil(&state, !file->unsent && !file->job);
    Check(StrIsEqual(TestSftpText(&arena, there), S("another's")) && StrIsEqual(TestSftpText(&arena, beside), S("mine once more")));
    // The first one opened anew is a copy of its own, whose version goes over the server's when so asked.
    Prog_OpenFile(&state, path);
    Check(state.opened.files.header.count == 2);
    file = &state.opened.files.v[1];
    TestSftpUntil(&state, !file->job);
    Check(StrIsEqual(TestSftpText(&arena, file->copy), S("another's")) && StrIsEqual(TestSftpText(&arena, state.opened.files.v[0].copy), S("mine once more")));
    P_WriteFile(&arena, there, S("changed there"));
    P_WriteFile(&arena, file->copy, S("changed here"));
    TestSftpUntil(&state, file->asks);
    Prog_AnswerOpened(&state, 1);
    TestSftpUntil(&state, !file->unsent && !file->job);
    Check(StrIsEqual(TestSftpText(&arena, there), S("changed here")));
    // Opened again as it is, the copy serves; changed on the server and not here, it is brought down anew.
    String before = file->copy;
    Prog_OpenFile(&state, path);
    TestSftpUntil(&state, !file->job);
    Check(StrIsEqual(file->copy, before) && state.opened.files.header.count == 2);
    P_WriteFile(&arena, there, S("newer there"));
    Prog_OpenFile(&state, path);
    TestSftpUntil(&state, !file->job);
    Check(StrIsEqual(TestSftpText(&arena, file->copy), S("newer there")) && !file->unsent);
    // Saved without a connection, it goes once that is back, with no folder of the server shown.
    Prog_RequestDirectory(&state, local, true, 0);
    TestSftpUntil(&state, !state.panel.directoryJob && StrIsEqual(state.tab.directory.path, local));
    P__SftpServer *connection = P__SftpFind(remote, false);
    TerminateJobObject(connection->group, 1);
    for (u32 i = 0; i < 200 && P_ServerStateOf(remote) == P_ServerState_On; ++i) P_Sleep(10);
    P_WriteFile(&arena, file->copy, S("saved on the train"));
    TestSftpUntil(&state, StrIsEqual(TestSftpText(&arena, there), S("saved on the train")) && !file->unsent && !file->job);
    // Quit all the same, it closes at once.
    P_ServerDisconnect(remote);
    P_WriteFile(&arena, file->copy, S("lost"));
    Check(!Prog_MayClose(&state) && Prog_OpenedUnsent(&state, NULL) == 1);
    Prog_AnswerQuit(&state, true);
    Check(Prog_MayClose(&state));
    SetEnvironmentVariableW(L"LANTERN_OPEN", NULL);
    Prog_Release(&state);
    Check(StrIsEqual(TestSftpText(&arena, there), S("saved on the train")));
    ArenaRelease(&arena);
}

// A server tells of no changes: what is done from here shows in every panel at once, and what others do once the folder is looked at again,
// from the moment it was listed on. `folder` is the server's on disk.
function void TestSftpLists(String remote, String folder)
{
    Arena arena = {0};
    Prog_State state = {0};
    DWORD pause = P__serverPause;
    P__serverPause = 60000;
    String mine = StrFormat(&arena, "%S/mine.txt", remote);
    P_WriteFile(&arena, StrFormat(&arena, "%S/mine.txt", folder), S("mine"));
    Check(Prog_Init(&state, remote, NULL, NULL));
    if (!state.queues[Prog_Queue_Quick].initialized) return;
    TestSftpUntil(&state, !state.panel.directoryJob && state.tab.directory.count);
    TestBrowsingCommand(&state, Prog_CommandKind_SplitRight, 0);
    Check(state.panelCount == 2 && state.activePanel == 1);
    P__serverPause = 50;
    Prog_RequestDirectory(&state, remote, true, 0);
    TestSftpUntil(&state, !state.panel.directoryJob && StrIsEqual(state.tab.directory.path, remote));
    u64 count = state.tab.directory.count;
    Prog_UsePanel(&state, 0);
    Check(state.tab.directory.count == count);
    Prog_UsePanel(&state, 1);
    // The other panel's own look at it is a minute away.
    Prog_DeletePaths(&state, &mine, 1, remote, false);
    TestSftpUntil(&state, state.tab.directory.count == count - 1);
    Prog_UsePanel(&state, 0);
    TestSftpUntil(&state, state.tab.directory.count == count - 1);
    Prog_UsePanel(&state, 1);
    // Listed anew, and changed before the first look at it.
    String inner = StrFormat(&arena, "%S/inner", folder), made = {0};
    P_CreateItem(&arena, folder, S("inner"), true, &made);
    Prog_RequestDirectory(&state, StrFormat(&arena, "%S/inner", remote), true, 0);
    TestSftpUntil(&state, !state.panel.directoryJob && StrIsEqual(Prog_FolderName(state.tab.directory.path), S("inner")) && !state.tab.directory.count);
    P_WriteFile(&arena, StrFormat(&arena, "%S/late.txt", inner), S("late"));
    TestSftpUntil(&state, state.tab.directory.count == 1);
    Prog_Release(&state);
    P__serverPause = pause;
    P_DeleteItems(&arena, &inner, 1, false, NULL);
    ArenaRelease(&arena);
}

function void TestSftp(void)
{
    TestSftpParsing();
    if (!P_PathExists(TestSftpServer)) return;
    Arena arena = {0};
    String local = StrFormat(&arena, "%S/sftp", P_RunFolder(&arena)), made = {0};
    P_DeleteItems(&arena, &local, 1, false, NULL);
    Check(!P_CreateItem(&arena, P_RunFolder(&arena), S("sftp"), true, &made).code && !P_CreateItem(&arena, local, S("server"), true, &made).code);
    // The server gives paths in full, which TEMP does not always, as "C:/Users/RUNNER~1".
    wchar full[1024] = {0};
    DWORD length = GetLongPathNameW(P__FilePathWide(&arena, local), full, CArrayCount(full));
    if (length && length < CArrayCount(full)) local = P_AbsolutePath(&arena, P__FileStringWide(&arena, full, (i32)length));
    SetEnvironmentVariableW(L"LANTERN_SSH", P__FilePathWide(&arena, P_ExecutablePath(&arena)));
    String folder = StrFormat(&arena, "%S/server", local), remote = StrFormat(&arena, "sftp://me@fake%S", TestSftpPath(&arena, folder)), known = StrFormat(&arena, "%S/known", local);

    TestSftpDrops(local);
    // Nothing is reached before connecting.
    Check(P_EnumerateDirectory(&arena, remote, NULL).errorCode == P_ServerOffline && !P_PathExists(remote) && P_ServerStateOf(remote) == P_ServerState_Off);
    // A new server's key is asked about, then the password, each attempt starting anew with what is answered by then.
    TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame;code=123456", known));
    P_ServerAnswer answers[2] = {0};
    P_ServerLogin login = { .address = remote, .answers = answers };
    P_ServerReply reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.error.code == P_ServerOffline && reply.need == P_ServerNeed_Trust && StrIsEqual(reply.fingerprint, S(TestSftpKey)) && P_ServerStateOf(remote) == P_ServerState_Off);
    login.trusted = S("SHA256:another");
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Trust && !P_PathExists(known));
    login.trusted = S(TestSftpKey);
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Answer && StrIsEqual(reply.question, S("me@fake's password: ")) && !reply.refused && P_PathExists(known));
    answers[0] = (P_ServerAnswer){ reply.question, S("wrong") }, login.answerCount = 1;
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Answer && StrIsEqual(reply.question, S("me@fake's password: ")) && reply.refused);
    answers[0].answer = S("open sesame");
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Answer && StrIsEqual(reply.question, S("(me@fake) Verification code: ")) && !reply.refused);
    answers[1] = (P_ServerAnswer){ reply.question, S("123456") }, login.answerCount = 2;
    reply = P_ServerConnect(&arena, &login, NULL);
    TestSftpTell(&reply);
    Check(!reply.error.code && !reply.need && StrIsEqual(reply.folder, remote) && P_ServerStateOf(remote) == P_ServerState_On);
    if (!reply.error.code) {
        // The password is kept for the run, a code is not.
        P__SftpServer *server = P__SftpFind(remote, false);
        Check(server && server->keptCount == 1 && StrIsEqual(server->kept[0].answer, S("open sesame")));
        reply = P_ServerConnect(&arena, &(P_ServerLogin){ .address = S("sftp://me@fake") }, NULL);
        Check(!reply.error.code && reply.folder.length > 15 && P_IsDirectory(reply.folder));
        Check(!P_EnumerateDirectory(&arena, S("sftp://me@fake/"), NULL).errorCode && P_EnumerateDirectory(&arena, StrFormat(&arena, "%S/none", remote), NULL).errorCode == ERROR_PATH_NOT_FOUND);
        TestSftpTransfers(&arena, local, remote);

        // A connection that goes is noticed at once, and what works before connects again without a question.
        TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame", known));
        TerminateJobObject(server->group, 1);
        for (u32 i = 0; i < 200 && P_ServerStateOf(remote) == P_ServerState_On; ++i) P_Sleep(10);
        Check(P_ServerStateOf(remote) == P_ServerState_Lost && P_EnumerateDirectory(&arena, remote, NULL).errorCode == P_ServerOffline);
        reply = P_ServerConnect(&arena, &(P_ServerLogin){ .address = remote, .again = true }, NULL);
        Check(!reply.error.code && P_ServerStateOf(remote) == P_ServerState_On && !P_EnumerateDirectory(&arena, remote, NULL).errorCode);
        P_ServerDisconnect(remote);
        Check(P_ServerStateOf(remote) == P_ServerState_Off && !server->keptCount && P_ServerConnect(&arena, &(P_ServerLogin){ .address = remote }, NULL).need == P_ServerNeed_Answer);
    }

    TestSftpProgram(local, remote, known);

    TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame", known));
    P_ServerAnswer given = { S("me@fake's password: "), S("open sesame") };
    Check(!P_ServerConnect(&arena, &(P_ServerLogin){ .address = remote, .answers = &given, .answerCount = 1 }, NULL).error.code && P_ServerStateOf(remote) == P_ServerState_On);
    TestSftpEditing(local, remote, folder);
    TestSftpScript(StrFormat(&arena, "trust=%S;password=open sesame", known));
    Check(!P_ServerConnect(&arena, &(P_ServerLogin){ .address = remote, .answers = &given, .answerCount = 1 }, NULL).error.code);
    TestSftpLists(remote, folder);
    P_ServerDisconnect(remote);

    // A key that is not the known one, a server that takes only keys, one that greets, one that refuses and one that says nothing.
    String keys = StrFormat(&arena, "%S/known_hosts", local);
    P_WriteFile(&arena, keys, S("[fake]:2222 ssh-ed25519 AAAAC3NzaC1lZDI1NTE5AAAAIOMqqnkVzrm0SdG6UOoqKLsabgH5C9okWi0dh2l9GKJl\n"));
    TestSftpScript(StrFormat(&arena, "changed=%S", keys));
    login = (P_ServerLogin){ .address = remote };
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_NewKey && StrIsEqual(reply.fingerprint, S(TestSftpKey)) && reply.known.length == 50);
    login.trusted = reply.fingerprint;
    TestSftpScript(S("denied"));
    reply = P_ServerConnect(&arena, &login, NULL);
    String left = {0};
    Check(reply.need == P_ServerNeed_Key && P_ReadFile(&arena, keys, &left) && !StrIndexStr(left, S("fake"), SSF_None).exists);
    login.trusted = (String){0};
    TestSftpScript(S("greets"));
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.error.code && !reply.need && StrIndexStr(reply.error.message, S("SFTP"), SSF_None).exists);
    TestSftpScript(S("refused"));
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.error.code && !reply.need && StrIndexStr(reply.error.message, S("refuses connections"), SSF_None).exists);
    TestSftpScript(S("hangs"));
    P_CancelToken cancel = {0};
    P_Progress none = {0};
    atomic_store(&none.doneBytes, 2u << 20);
    u64 start = PlatformNowMicroseconds();
    HANDLE thread = CreateThread(NULL, 0, TestSftpCancelThread, &(TestSftpCancel){ &cancel, &none }, 0, NULL);
    reply = P_ServerConnect(&arena, &login, &cancel);
    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    Check(reply.error.code == ERROR_CANCELLED && PlatformNowMicroseconds() - start < Millions(3) && P_ServerStateOf(remote) == P_ServerState_Off);
    Check(P_ServerConnect(&arena, &(P_ServerLogin){ .address = S("ftp://host") }, NULL).error.code && P_ServerConnect(&arena, &(P_ServerLogin){ .address = S("sftp://host:port/") }, NULL).error.code);

    SetEnvironmentVariableW(L"LANTERN_SSH", NULL);
    SetEnvironmentVariableW(L"LANTERN_FAKE_SSH", NULL);
    P_DeleteItems(&arena, &local, 1, false, NULL);
    ArenaRelease(&arena);
}

#elif defined(__linux__)
// Servers through GVFS, with a gio, an ssh and an ssh-keygen of the test's own on the PATH, whose server is a folder: it is new until "known" is
// there, mounted while "mounted" is, and refuses connections with "down".
#define TestGvfsGio \
    "#!/bin/sh\n" \
    "d=\"$LANTERN_TEST_GVFS\"\n" \
    "case \"$1 $2\" in\n" \
    "\"info \"*) [ -e \"$d/mounted\" ] || exit 1; echo \"uri: $2\"; echo \"local path: $d/root${2#sftp://me@fake}\"; echo \"unix mount: x\"; exit 0;;\n" \
    "\"mount -li\") echo 'Mount(0): fake -> sftp://me@fake/'; echo '  default_location=sftp://me@fake/home/me'; exit 0;;\n" \
    "\"mount -u\") rm -f \"$d/mounted\"; exit 0;;\n" \
    "esac\n" \
    "[ -e \"$d/down\" ] && { echo \"gio: $2: Connection refused\"; exit 2; }\n" \
    "if [ ! -e \"$d/known\" ]; then\n" \
    "  printf 'Der Rechner hat den Schl\303\274ssel \342\200\234SHA256:abc+/1\342\200\235.\\n[1] Trotzdem anmelden\\n[2] Abbrechen\\nChoice: '\n" \
    "  read -r choice\n" \
    "  [ \"$choice\" = 1 ] || { echo \"gio: $2: Login dialog cancelled\"; exit 2; }\n" \
    "  touch \"$d/known\"\n" \
    "fi\n" \
    "printf 'Authentication Required\\nEnter password for me@fake\\nPassword: '\n" \
    "read -r word\n" \
    "[ \"$word\" = 'open sesame' ] || { printf 'Password: '; echo; echo \"gio: $2: Permission denied\"; exit 2; }\n" \
    "touch \"$d/mounted\"\n"

function void TestSftp(void)
{
    Arena arena = {0};
    String folder = StrFormat(&arena, "%S/gvfs", P_RunFolder(&arena)), made = {0};
    P_DeleteItems(&arena, &folder, 1, false, NULL);
    Check(!P_CreateItem(&arena, P_RunFolder(&arena), S("gvfs"), true, &made).code);
    const String folders[] = { S("bin"), S("root"), S("root/home"), S("root/home/me"), S("root/srv") };
    for (u32 i = 0; i < CArrayCount(folders); ++i) Check(mkdir(P__FilePathCString(&arena, StrFormat(&arena, "%S/%S", folder, folders[i])), 0755) == 0);
    const struct { String name, text; } programs[] = {
        { S("gio"), S(TestGvfsGio) },
        { S("ssh"), S("#!/bin/sh\necho 'hostname fake'\necho 'port 22'\necho \"userknownhostsfile $LANTERN_TEST_GVFS/known\"\n") },
        { S("ssh-keygen"), S("#!/bin/sh\n[ \"$2\" = fake ] && [ -e \"$4\" ] && echo '# Host fake found'\n") },
    };
    for (u32 i = 0; i < CArrayCount(programs); ++i) {
        String path = StrFormat(&arena, "%S/bin/%S", folder, programs[i].name);
        Check(!P_WriteFile(&arena, path, programs[i].text).code && chmod(P__FilePathCString(&arena, path), 0755) == 0);
    }
    const char *before = getenv("PATH");
    char *path = P__FilePathCString(&arena, StrFormat(&arena, "%S/bin:%s", folder, before ? before : "/bin:/usr/bin")), *old = before ? P__FilePathCString(&arena, StrFromCStr(before)) : NULL;
    setenv("PATH", path, 1);
    setenv("LANTERN_TEST_GVFS", P__FilePathCString(&arena, folder), 1);

    // The key is asked about, whatever language GVFS asks in, then the password.
    P_ServerAnswer answer = {0};
    P_ServerLogin login = { .address = S("sftp://me@fake"), .answers = &answer };
    P_ServerReply reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.error.code == P_ServerOffline && reply.need == P_ServerNeed_Trust && StrIsEqual(reply.fingerprint, S("SHA256:abc+/1")));
    login.trusted = reply.fingerprint;
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Answer && StrIsEqual(reply.question, S("me@fake's password: ")) && !reply.refused);
    answer = (P_ServerAnswer){ reply.question, S("wrong") }, login.answerCount = 1;
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.need == P_ServerNeed_Answer && reply.refused);
    answer.answer = S("open sesame");
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(!reply.error.code && !reply.need && StrIsEqual(reply.folder, StrFormat(&arena, "%S/root/home/me", folder)));
    // One mounted already opens at once, at the folder its address names.
    reply = P_ServerConnect(&arena, &(P_ServerLogin){ .address = S("sftp://me@fake/srv") }, NULL);
    Check(!reply.error.code && !reply.need && StrIsEqual(reply.folder, StrFormat(&arena, "%S/root/srv", folder)));
    P_ServerDisconnect(S("sftp://me@fake/srv"));
    String mounted = StrFormat(&arena, "%S/mounted", folder);
    for (u32 i = 0; i < 300 && P_PathExists(mounted); ++i) P_Sleep(10);
    Check(!P_PathExists(mounted));
    P_WriteFile(&arena, StrFormat(&arena, "%S/down", folder), S("x"));
    reply = P_ServerConnect(&arena, &login, NULL);
    Check(reply.error.code && !reply.need && StrIsEqual(reply.error.message, S("Connection refused")));

    if (old) setenv("PATH", old, 1); else unsetenv("PATH");
    unsetenv("LANTERN_TEST_GVFS");
    P_DeleteItems(&arena, &folder, 1, false, NULL);
    ArenaRelease(&arena);
}
#endif

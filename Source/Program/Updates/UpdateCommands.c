// What the commands of updates and crash reports do.

function void Prog_OnCheckForUpdates(Prog_State *state, const Prog_Command *command) { Prog_CheckForUpdates(state, true); }

function void Prog_OnUpdateInstall(Prog_State *state, const Prog_Command *command)
{
    // From the notice's button, which goes with it.
    for (u32 i = 0; i < state->notices.count; ++i) {
        if (state->notices.v[i].id != command->row || state->notices.v[i].action != Prog_CommandKind_UpdateInstall) continue;
        MemMove(&state->notices.v[i], &state->notices.v[i + 1], (state->notices.count - i - 1) * sizeof(Prog_Notice));
        --state->notices.count;
        break;
    }
    Prog_InstallUpdate(state);
}

function void Prog_OnCrashReport(Prog_State *state, const Prog_Command *command)
{
    for (u32 i = 0; i < state->notices.count; ++i) {
        if (state->notices.v[i].id != command->row) continue;
        MemMove(&state->notices.v[i], &state->notices.v[i + 1], (state->notices.count - i - 1) * sizeof(Prog_Notice));
        --state->notices.count;
        break;
    }
    if (!state->updates.crashReport.length) return;
    Arena *frame = &state->frameArena;
    String folder = Prog_CrashFolder(frame, state), name = state->updates.crashReport;
    // A text report, as Linux writes, goes into the issue itself; a minidump is attached by hand.
    String details = {0};
    if (Prog_ContainsFolded(name, S(".txt")) && P_ReadFile(frame, Prog_JoinPath(frame, folder, name), &details)) details = StrFromTo(details, 0, (i64)Min(details.length, (u64)3000));
#if defined(_WIN32)
    String system = NoTr("Windows");
#else
    String system = NoTr("Linux");
#endif
    // A minidump goes in a zip, as GitHub takes no .dmp files, which is put on the clipboard to paste into the issue and selected in the
    // tab below to drag there instead.
    String attached = {0};
    if (!details.length) {
        String zip = StrFormat(frame, "%S.zip", name), dump = Prog_JoinPath(frame, folder, name), zipPath = Prog_JoinPath(frame, folder, zip);
        if (P_PathExists(zipPath) || !P_AddToArchive(frame, zipPath, (String){0}, &dump, 1, 9, NULL, NULL).code) {
            attached = zip;
            PlatformClipboardSetFiles(&zipPath, 1, false);
        }
    }
    String attach = attached.length ? StrFormat(frame, NoTrF("Paste the crash report here (Ctrl+V): Lantern copied `%S`. Or drag it here from the tab Lantern opened.\n\n"), attached)
                                    : NoTr("Please attach the crash report: drag it here from the tab Lantern just opened.\n\n");
    String body = StrFormat(frame, "**Lantern version:** %s\n**System:** %S\n\n%S**What were you doing when Lantern closed?**\n\n",
                            LANTERN_VERSION, system, details.length ? StrFormat(frame, "```\n%S\n```\n\n", details) : attach);
    String url = StrFormat(frame, "%s?title=%S&body=%S", Prog_IssuesUrl, Prog_UrlEncode(frame, S("Crash: ")), Prog_UrlEncode(frame, body));
    P_FileError error = P_OpenUrl(frame, url);
    if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("crash.open"), Tr("Couldn't open the issue page"), error.message);
    // The report's folder in a new tab, the report selected, ready to be dragged onto the issue.
    Prog_OpenTab(state, folder, state->panel.activeTab + 1, true);
    ArenaClear(&state->panel.pickArena);
    state->panel.pickNames = (ArrayStr){0};
    ArrayPush(&state->panel.pickArena, state->panel.pickNames, StrCopy(&state->panel.pickArena, attached.length ? attached : name));
}

function b32 Prog_CanUpdate(const Prog_State *state, Prog_CommandKind kind) { return state->updates.latest.version.length && !state->updates.job && !state->updates.ready; }

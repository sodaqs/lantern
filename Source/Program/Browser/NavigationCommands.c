// What the commands that open items and go from folder to folder do.

function void Prog_OnOpenInTab(Prog_State *state, const Prog_Command *command) { Prog_OpenInTabs(state, UINT64_MAX); }

function void Prog_OnOpenInWindow(Prog_State *state, const Prog_Command *command)
{
    P_FileError error = {0};
    ArrayStr folders = Prog_OpenFolders(state, &state->frameArena);
    for (u64 i = 0; i < folders.header.count && !error.code; ++i) error = Prog_OpenWindow(state, folders.v[i], (String){0});
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
    }
}

function void Prog_OnOpenInSplit(Prog_State *state, const Prog_Command *command)
{
    // Each folder in a panel of its own, split off the last one; the paths are taken first, as a split moves to the new panel.
    if (state->panel.loading) return;
    Arena *frame = &state->frameArena;
    String *paths = ArenaPushArray(frame, Max(state->tab.directory.count, (u64)1), String);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        if (!(state->tab.selectedCount ? entry->selected : state->tab.hasFocus && i == state->tab.focusedRow)) continue;
        String name = entry->file.kind == P_FileKind_Directory ? entry->file.name : Prog_EntryParent(entry->file.name);
        paths[count++] = name.length ? Prog_JoinPath(frame, state->tab.directory.path, name) : state->tab.directory.path;
    }
    Prog_SplitKind kind = command->kind == Prog_CommandKind_OpenInRightSplit ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical;
    for (u64 i = 0; i < count; ++i) Prog_SplitPanel(state, state->activePanel, kind, false, paths[i]);
}

function void Prog_OnOpenContaining(Prog_State *state, const Prog_Command *command)
{
    // The focused item shown in its own folder, selected; an expanded listing's items are in subfolders of the one shown.
    // The containing path is where it really is, a shortcut's or link's target, which a job finds, as a slow drive may take a while to say.
    if (state->panel.loading || !state->tab.hasFocus || state->tab.focusedRow >= state->tab.directory.count) return;
    b32 inTab = command->kind == Prog_CommandKind_OpenContainingPathInTab || command->kind == Prog_CommandKind_OpenRelativePathInTab;
    String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name);
    if (command->kind == Prog_CommandKind_OpenRelativePath || command->kind == Prog_CommandKind_OpenRelativePathInTab) {
        Prog_ShowInFolder(state, path, inTab);
        return;
    }
    // With no room for its tab, that is said now rather than after the job.
    if (inTab && !Prog_RoomForTab(state)) return;
    Prog_ShowTarget(state, path, inTab);
}

function void Prog_OnOpenRowInTab(Prog_State *state, const Prog_Command *command) { if (command->row < state->tab.directory.count) Prog_OpenInTabs(state, command->row); }

function void Prog_OnRecentsClear(Prog_State *state, const Prog_Command *command)
{
    Prog_SetRecents(state, NULL, NULL, 0);
    Prog_SaveRecents(state);
}

function void Prog_OnOpenFocused(Prog_State *state, const Prog_Command *command) { if (state->tab.hasFocus) Prog_OpenRow(state, state->tab.focusedRow); }

function void Prog_OnRefresh(Prog_State *state, const Prog_Command *command)
{
    Prog_Reload(state);
}

function void Prog_OnBack(Prog_State *state, const Prog_Command *command)
{
    Prog_GoBack(state);
}

function void Prog_OnForward(Prog_State *state, const Prog_Command *command)
{
    if (state->tab.historyAt + 1 < state->tab.history.header.count) Prog_RequestDirectory(state, state->tab.history.v[state->tab.historyAt + 1], false, state->tab.historyAt + 1);
}

function void Prog_OnUp(Prog_State *state, const Prog_Command *command)
{
    String up = Prog_UpPath(state->tab.directory.path);
    if (up.length) Prog_PassToDirectory(state, up);
}

function void Prog_OnNavigatePrefix(Prog_State *state, const Prog_Command *command)
{
    String target = Prog_CrumbTarget(state, command->row);
    if (!target.length) return;
    if (command->kind == Prog_CommandKind_PanelHeaderDirInTab) Prog_OpenTab(state, StrCopy(&state->frameArena, target), state->panel.activeTab + 1, false);
    else if (!StrIsEqual(target, state->tab.directory.path)) Prog_PassToDirectory(state, target);
}

function void Prog_OnPathOpen(Prog_State *state, const Prog_Command *command)
{
    String target = StrCopy(&state->frameArena, Prog_CrumbTarget(state, command->row));
    if (!target.length) return;
    if (command->kind == Prog_CommandKind_PathOpenInWindow) {
        P_FileError error = Prog_OpenWindow(state, target, (String){0});
        if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
    } else {
        Prog_SplitPanel(state, state->activePanel, command->kind == Prog_CommandKind_PathOpenInRightSplit ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical, false, target);
    }
}

function void Prog_OnPathCopy(Prog_State *state, const Prog_Command *command)
{
    String target = Prog_CrumbTarget(state, command->row);
    if (!target.length || StrIsEqual(target, Prog_ThisPC)) return;
    PlatformClipboardSetText(P_NativePath(&state->frameArena, target));
    state->panel.pathFlashTime = PlatformNowMicroseconds();
}

function void Prog_OnExplorerOpen(Prog_State *state, const Prog_Command *command)
{
    // A folder inside an archive opens the archive's folder, and This PC the system's own start.
    String folder = state->tab.directory.path, archive = {0}, inner = {0};
    if (state->tab.directory.archive && Prog_ArchiveSplit(folder, &archive, &inner)) folder = Prog_ParentPath(archive);
    if (StrIsEqual(folder, Prog_ThisPC)) folder = (String){0};
    Prog_OpenInExplorer(state, folder);
}

function void Prog_OnConsoleOpen(Prog_State *state, const Prog_Command *command)
{
    P_FileError error = state->tab.directory.path.length && !StrIsEqual(state->tab.directory.path, Prog_ThisPC) ? P_OpenConsole(&state->frameArena, state->tab.directory.path) : (P_FileError){0};
    if (error.code) {
        Prog_Notify(state, Prog_NoticeKind_Error, S("console.failed"), Tr("Couldn't open the console"), error.message);
    }
}

function void Prog_OnHistoryGo(Prog_State *state, const Prog_Command *command)
{
    if (command->row < state->tab.history.header.count) Prog_RequestDirectory(state, state->tab.history.v[command->row], false, command->row);
}

function void Prog_OnFilesPopupOpen(Prog_State *state, const Prog_Command *command)
{
    String path;
    u64 shownEnd, *ends = NULL;
    u32 count = state->panel.loading ? 0 : Prog_CrumbEnds(state, &state->frameArena, &path, &shownEnd, &ends), open = UINT32_MAX, want = UINT32_MAX;
    for (u32 i = 0; state->browser.filesOpen && i < count; ++i) if (StrIsEqual(Prog_CrumbFolder(path, ends[i]), state->browser.filesFolder)) open = i;
    // This PC's, before a drive's crumbs, lists the drives with the one shown marked; the crumbs' Prev and Next reach it too.
    b32 drive = false, thisOpen = state->browser.filesOpen && StrIsEqual(state->browser.filesFolder, Prog_ThisPC);
    if (count) Prog_CrumbStart(state, path, &drive);
    b32 toThisPC = (command->kind == Prog_CommandKind_FilesPopupOpen && command->target == Prog_ThisPCCrumb) ||
                   (command->kind == Prog_CommandKind_FilesPopupPrev && drive && open == 0);
    if (toThisPC) {
        if (thisOpen) Prog_CloseFilesPopup(state);
        else if (drive) Prog_OpenFilesFolder(state, Prog_ThisPC, Prog_CrumbFolder(path, ends[0]));
        return;
    }
    if (command->kind == Prog_CommandKind_FilesPopupNext && thisOpen && count) {
        Prog_OpenFilesPopup(state, path, ends, count, 0);
        return;
    }
    if (command->kind == Prog_CommandKind_FilesPopupOpen) {
        // Its hotkey, or a click on the separator after the open crumb, closes it again.
        for (u32 i = 0; i < count && want == UINT32_MAX; ++i) if (ends[i] == (command->target ? command->target : shownEnd)) want = i;
        if (!command->target && want == UINT32_MAX && count) want = count - 1;
        if (state->browser.filesOpen && (!command->target || want == open)) {
            want = UINT32_MAX;
            Prog_CloseFilesPopup(state);
        }
    } else if (open != UINT32_MAX) {
        want = command->kind == Prog_CommandKind_FilesPopupPrev ? (open ? open - 1 : UINT32_MAX) : (open + 1 < count ? open + 1 : UINT32_MAX);
    }
    if (want != UINT32_MAX) Prog_OpenFilesPopup(state, path, ends, count, want);
}

function void Prog_OnFilesPopupActivate(Prog_State *state, const Prog_Command *command)
{
    if (!state->browser.filesOpen || !state->browser.filesListed) return;
    u32 *rows = ArenaPushArray(&state->frameArena, Max(state->browser.filesCount, (u64)1), u32);
    u32 found = Prog_FilesMatches(state, rows);
    u64 row = command->row != UINT64_MAX ? command->row : state->browser.filesHighlight < found ? rows[state->browser.filesHighlight] : UINT64_MAX;
    if (row >= state->browser.filesCount) return;
    const P_File *file = &state->browser.filesItems[row].file;
    Prog_GoToItem item = { .path = Prog_JoinPath(&state->frameArena, state->browser.filesFolder, file->name), .file = file->kind != P_FileKind_Directory };
    Prog_CloseFilesPopup(state);
    Prog_GoToOpen(state, item);
}

function void Prog_OnFilesPopupClose(Prog_State *state, const Prog_Command *command) { Prog_CloseFilesPopup(state); }

// An expanded listing has items of the folders below it.
function b32 Prog_CanOpenRelative(const Prog_State *state, Prog_CommandKind kind) { return Prog_HasFocusedItem(state, kind) && state->tab.directory.expanded; }
function b32 Prog_CanGoBack(const Prog_State *state, Prog_CommandKind kind) { return Prog_BackPath(state).length != 0; }
function b32 Prog_CanGoForward(const Prog_State *state, Prog_CommandKind kind) { return state->tab.historyAt + 1 < state->tab.history.header.count; }
function b32 Prog_CanGoUp(const Prog_State *state, Prog_CommandKind kind) { return Prog_UpPath(state->tab.directory.path).length != 0; }
function b32 Prog_HasRecents(const Prog_State *state, Prog_CommandKind kind) { return state->browser.recents.header.count != 0; }
function b32 Prog_HasFilesPopup(const Prog_State *state, Prog_CommandKind kind) { return state->browser.filesOpen; }

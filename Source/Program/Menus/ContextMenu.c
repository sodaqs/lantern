// The system's context menu: built ahead for the item in focus, opened, and its choice carried out.

typedef struct Prog__WarmMenuInput {
    String folder, name;
} Prog__WarmMenuInput;

function void Prog__WarmMenuRun(P_Job *job)
{
    const Prog__WarmMenuInput *input = job->input;
    P_ContextMenuWarm(input->folder, input->name);
}

global const Prog_JobType Prog_WarmMenuJob = { .name = "WarmMenu", .queue = Prog_Queue_Long, .run = Prog__WarmMenuRun };

// The first folder listed in the run has a menu of it built and dropped, off this thread, as what the system loads for its first one takes a while.
function void Prog_WarmMenu(Prog_State *state)
{
    if (state->opening || !state->menu.warm || !state->tab.directory.count) return;
    state->menu.warm = false;
    u64 file = 0;
    while (file + 1 < state->tab.directory.count && state->tab.directory.entries[file].file.kind == P_FileKind_Directory) ++file;
    P_Job *job = Prog_JobCreate(state, &Prog_WarmMenuJob, Prog_JobOwner_Window);
    Prog__WarmMenuInput *input = job->input = ArenaPushStruct(&job->arena, Prog__WarmMenuInput);
    input->folder = StrCopy(&job->arena, state->tab.directory.path);
    input->name = StrCopy(&job->arena, state->tab.directory.entries[file].file.name);
    P_JobSubmit(job);
}

// The menu a right-click would open now is built ahead of time, where the platform does that, so that it opens at once: a sidebar place's
// or a Miller column item's under the pointer; the hovered row's, with the rest of the selection when it is in it; the folder's own over
// the list's empty space; else what the keyboard's menu acts on, as Prog_OpenMenu picks them. Big selections, a menu open and folders
// inside archives are left out.
function void Prog_PrepareMenu(Prog_State *state)
{
    if (state->menu.open || state->setup.open) return;
    String folder = {0}, name = {0};
    if (state->browser.hoverMenuPath.length) {
        if (Prog_PathMenuArgs(state->browser.hoverMenuPath, &folder, &name)) P_ContextMenuPrepare(folder, &name, 1);
        return;
    }
    if (state->panel.loading || Prog_Distant(state) || !state->tab.directory.path.length) return;
    enum { most = 64 };
    u64 rows[most], count = 0;
    b32 hovered = state->browser.hasHoverRow && state->browser.hoverPanel == state->panels[state->activePanel].id && state->browser.hoverRow < state->tab.directory.count;
    b32 space = !hovered && state->browser.hoverSpacePanel == state->panels[state->activePanel].id;
    b32 selection = !space && (hovered ? state->tab.directory.entries[state->browser.hoverRow].selected && state->tab.selectedCount > 1 : state->tab.selectedCount != 0);
    if (selection) {
        if (state->tab.selectedCount > most) return;
        for (u64 i = 0; i < state->tab.directory.count && count < state->tab.selectedCount; ++i) if (state->tab.directory.entries[i].selected) rows[count++] = i;
    } else if (hovered) {
        rows[count++] = state->browser.hoverRow;
    } else if (!space && state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count) {
        rows[count++] = state->tab.focusedRow;
    }
    String names[most];
    folder = Prog_RowsFolder(state, &state->frameArena, rows, &count, names);
    P_ContextMenuPrepare(folder, names, count);
}

function void Prog_OpenMenu(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    if (state->panel.loading) return;
    b32 mouse = command->kind == Prog_CommandKind_ContextMenuAt;
    b32 background = mouse && command->row >= state->tab.directory.count;
    if (mouse && !background && !state->tab.directory.entries[command->row].selected) Prog_SelectRow(state, command->row, 0);
    if (background) {
        for (u64 i = 0; i < state->tab.directory.count; ++i) state->tab.directory.entries[i].selected = false;
        state->tab.selectedCount = 0;
    }
    // The keyboard acts on the selection, else on the focused row, else on the folder.
    u64 count = background ? 0 : state->tab.selectedCount ? state->tab.selectedCount : state->tab.hasFocus ? 1 : 0;
    state->menu.rows = ArenaPushArray(&state->menu.arena, Max(count, (u64)1), u64);
    String *names = ArenaPushArray(&state->menu.arena, Max(count, (u64)1), String);
    if (count && !state->tab.selectedCount) {
        state->menu.rows[state->menu.rowCount++] = state->tab.focusedRow;
    } else if (count) {
        for (u64 i = 0; i < state->tab.directory.count; ++i) {
            if (state->tab.directory.entries[i].selected) state->menu.rows[state->menu.rowCount++] = i;
        }
    }
    String folder = Prog_RowsFolder(state, &state->menu.arena, state->menu.rows, &state->menu.rowCount, names);
    ProfileScope("OpenContextMenu") {
        state->menu.open = P_ContextMenuOpen(&state->menu.arena, folder, names, state->menu.rowCount, &state->menu.content);
    }
    Prog_TranslateOwnItems(state);
    if (!state->menu.open) {
        Prog_CloseMenu(state);
        return;
    }
    Prog_MenuDropRepeats(state);
    // In the bin its items start with putting them back, and its background with putting everything back, as in Explorer.
    b32 restores = false;
    for (u32 i = 0; i < state->menu.content.rootCount; ++i) restores |= StrIsEqual(state->menu.content.items[i].verb, S("undelete"));
    if (P_IsTrashFolder(state->tab.directory.path) && !restores && (state->menu.rowCount || state->tab.directory.count)) {
        Prog_MenuPrepend(state, state->menu.rowCount ? (P_MenuItem){ .label = Tr("Restore"), .action = P_MenuAction_Restore }
                                                     : (P_MenuItem){ .label = Tr("Restore all items"), .action = P_MenuAction_RestoreAll }, (String){0});
    }
    Prog__MenuAddArchive(state);
    Prog__MenuAddVideo(state);
    b32 folders = state->menu.rowCount != 0 && !Prog_Distant(state) && !P_IsTrashFolder(state->tab.directory.path);
    for (u32 i = 0; i < state->menu.rowCount; ++i) folders &= state->tab.directory.entries[state->menu.rows[i]].file.kind == P_FileKind_Directory;
    Prog_MenuAddGroups(state, folders);
    if (state->menu.open) Prog__MenuAddViews(state);
    // A menu left with nothing in it does not open.
    if (!state->menu.content.count) {
        Prog_CloseMenu(state);
        return;
    }
    // With the quick actions on, the selection's menu leaves their items to the row of buttons at its edge.
    // Not in an archive, the bin or This PC, whose items are not cut, copied, renamed and deleted as files are.
    state->menu.quick = state->options.menuQuickActions && state->menu.rowCount && !Prog_Distant(state) && !P_IsTrashFolder(state->tab.directory.path) &&
                       !StrIsEqual(state->tab.directory.path, Prog_ThisPC) && !P_IsVirtualFolder(state->tab.directory.path);
    Prog_ApplyMenuPins(state);
    b32 atRow = !mouse && state->menu.rowCount;
    state->menu.at = atRow ? (UI_Vec2){ state->panel.focusedRowRect.x0 + 24, state->panel.focusedRowRect.y1 } : state->ui.mouse;
    state->menu.flips = true;
    state->menu.above = atRow ? state->panel.focusedRowRect.y0 : state->menu.at.y;
    // It starts on its first item, from the mouse too.
    state->menu.highlight = UINT32_MAX;
    Prog_MenuMove(state, 1);
}

function void Prog_InvokeMenu(Prog_State *state, u32 index)
{
    if (!state->menu.open || index >= state->menu.content.count) return;
    P_MenuItem item = state->menu.content.items[index];
    if (item.separator || item.disabled || item.childCount) return;
    if (item.action == P_MenuAction_Command) {
        Prog_CloseMenu(state);
        // The choice already made is kept, rather than a sort chosen again turning around.
        if (!(item.choice && item.isDefault)) Prog_QueueCommand(state, (Prog_CommandKind)item.id, 0, 0, UINT64_MAX);
        return;
    }
    if (state->menu.commands) {
        Prog_MenuCommand chosen = state->menu.commands[index];
        Prog_CloseMenu(state);
        // Where the menu was, for what opens a box of its own there.
        Prog_Command *queued = Prog_QueueCommand(state, chosen.kind, chosen.row, 0, UINT64_MAX);
        queued->at = state->menu.at;
        if (chosen.panel) queued->panel = chosen.panel;
        return;
    }
    // A sidebar folder's menu: Open shows it here, and of Lantern's own items, which act on the list's selection, only Copy As Path applies.
    // Its Rename edits its row, and a Miller column's item is renamed in its folder's list, gone to with it picked.
    if (state->menu.target.length && state->menu.sidebar && StrIsEqual(item.verb, S("rename"))) {
        u32 group = state->menu.sidebar - 1;
        u64 row = state->menu.sidebarIndex;
        Prog_CloseMenu(state);
        Prog_QueueCommand(state, Prog_CommandKind_SidebarRename, group, 0, UINT64_MAX)->target = row;
        return;
    }
    if (state->menu.target.length && state->menu.miller && StrIsEqual(item.verb, S("rename"))) {
        String target = StrCopy(&state->frameArena, state->menu.target);
        Prog_CloseMenu(state);
        if (Prog_SelectNext(state, Prog_FolderName(target))) {
            state->browser.selectRename = true;
            Prog_RequestDirectory(state, Prog_ParentPath(target), true, 0);
        }
        return;
    }
    if (state->menu.target.length && (item.action || StrIsEqual(item.verb, S("open")))) {
        String target = StrCopy(&state->frameArena, state->menu.target);
        Prog_CloseMenu(state);
        if (item.action == P_MenuAction_EmptyTrash) Prog_QueueCommand(state, Prog_CommandKind_EmptyTrash, 0, 0, UINT64_MAX);
        else if (item.action == P_MenuAction_CopyAsPath) PlatformClipboardSetText(P_NativePath(&state->frameArena, target));
        else if (item.action == P_MenuAction_AddToGroup) {
            ArrayStr folders = {0};
            ArrayPush(&state->frameArena, folders, target);
            Prog_UserGroupAdd(state, item.id, &folders, UINT64_MAX);
        }
        else if (!item.action) Prog_RequestDirectory(state, target, true, 0);
        return;
    }
    // "Open" stays inside Lantern: folders open here and files go through the same job as double-click.
    // The shell's Rename needs an Explorer view to edit in, so Lantern edits the name itself.
    if (StrIsEqual(item.verb, S("rename")) && state->menu.rowCount == 1) {
        u64 row = state->menu.rows[0];
        Prog_CloseMenu(state);
        Prog_BeginRename(state, row);
        return;
    }
    if (item.action == P_MenuAction_Restore || item.action == P_MenuAction_RestoreAll) {
        Prog_CloseMenu(state);
        Prog_QueueCommand(state, item.action == P_MenuAction_Restore ? Prog_CommandKind_SelectionRestore : Prog_CommandKind_TrashRestoreAll, 0, 0, UINT64_MAX);
        return;
    }
    if (item.action == P_MenuAction_AddToGroup) {
        ArrayStr folders = {0};
        for (u32 i = 0; i < state->menu.rowCount; ++i) ArrayPush(&state->frameArena, folders, Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->menu.rows[i]].file.name));
        Prog_CloseMenu(state);
        Prog_UserGroupAdd(state, item.id, &folders, UINT64_MAX);
        return;
    }
    // Items Lantern implements itself, which are all of them on Linux.
    if (item.action) {
        static_assert(P_MenuAction_Count == 22);
        local_persist const Prog_CommandKind actions[P_MenuAction_Count] = {
            [P_MenuAction_CompressZip] = Prog_CommandKind_CompressZip,
            [P_MenuAction_Compress7z] = Prog_CommandKind_Compress7z,
            [P_MenuAction_CompressVideo] = Prog_CommandKind_CompressVideo,
            [P_MenuAction_ConvertAudio] = Prog_CommandKind_ConvertAudio,
            [P_MenuAction_DownloadTorrent] = Prog_CommandKind_DownloadTorrent,
            [P_MenuAction_ExtractHere] = Prog_CommandKind_ExtractHere,
            [P_MenuAction_ExtractToFolder] = Prog_CommandKind_ExtractToFolder,
            [P_MenuAction_Cut] = Prog_CommandKind_CutSelection,
            [P_MenuAction_Copy] = Prog_CommandKind_CopySelection,
            [P_MenuAction_Paste] = Prog_CommandKind_Paste,
            [P_MenuAction_Duplicate] = Prog_CommandKind_Duplicate,
            [P_MenuAction_CopyAsPath] = Prog_CommandKind_CopyAsPath,
            [P_MenuAction_Trash] = Prog_CommandKind_Trash,
            [P_MenuAction_Delete] = Prog_CommandKind_SelectionDelete,
            [P_MenuAction_NewFolder] = Prog_CommandKind_CreateFolder,
            [P_MenuAction_NewFile] = Prog_CommandKind_CreateFile,
        };
        Prog_CloseMenu(state);
        if (item.action < P_MenuAction_Count) Prog_FileCommand(state, actions[item.action]);
        return;
    }
    if (StrIsEqual(item.verb, S("open")) && state->menu.rowCount) {
        if (state->menu.rowCount == 1) {
            Prog_OpenRow(state, state->menu.rows[0]);
        } else {
            for (u64 i = 0; i < state->menu.rowCount; ++i) {
                if (state->tab.directory.entries[state->menu.rows[i]].file.kind != P_FileKind_Directory) Prog_OpenRow(state, state->menu.rows[i]);
            }
        }
    } else {
        // The one item a command creates, such as an archiver's Add to, is selected; the New submenu's, such as New > Folder, are renamed too,
        // as Explorer does.
        u32 owner = Prog_MenuOwner(state, index);
        b32 creates = !StrIsEqual(item.verb, S("paste")) && !StrIsEqual(item.verb, S("openwith")) && !StrIsEqual(item.verb, S("eject")) && !StrIsEqual(item.verb, S("setdefault")) && !StrIsEqual(item.verb, S("action")) && !StrIsEqual(item.verb, S("script")) && !StrIsEqual(item.verb, S("openroot"));
        state->panel.renameCreatedUntil = creates ? PlatformNowMicroseconds() + Millions(5) : 0;
        state->panel.createdRenames = owner != UINT32_MAX && StrIsEqual(state->menu.content.items[owner].verb, S("new"));
        P_FileError error = P_ContextMenuInvoke(&state->frameArena, &state->menu.content, item.id);
        ArenaClear(&state->panel.errorArena);
        if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("menu.failed"), StrFormat(&state->frameArena, TrF("%S failed"), item.label), error.message);
        // The watch would catch the change too; reloading now shows it without waiting.
        Prog_Reload(state);
        // The bin has no watch, and the shell moves its items on after the command returns, so a job waits for them to leave it.
        if (!error.code && state->menu.rowCount && P_IsTrashFolder(state->tab.directory.path)) {
            String *paths = ArenaPushArray(&state->frameArena, state->menu.rowCount, String);
            for (u64 i = 0; i < state->menu.rowCount; ++i) paths[i] = Prog_JoinPath(&state->frameArena, state->tab.directory.path, state->tab.directory.entries[state->menu.rows[i]].file.name);
            Prog_AwaitLeftBin(state, paths, state->menu.rowCount, state->tab.directory.path);
        }
    }
    Prog_CloseMenu(state);
}

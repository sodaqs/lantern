// What is dragged over the window and dropped on it: the folder it would go into, which the system asks for as the pointer moves, and what was
// dropped, for the panels, the sidebar and the inspector's covers alike.

// Tells the system where a drop would go now: the folder under the pointer, a place of the sidebar or the path bar, or a panel's own folder.
// Held over a folder, the drag opens it.
function void Prog_AimDrop(Prog_State *state)
{
    // Files dragged onto the window go into the folder under the pointer, else into the folder of the panel under it. The Settings screen takes
    // none: the folders are out of sight behind it.
    b32 settings = state->browser.settingsTab.shown;
    u32 dropPanel = settings ? UINT32_MAX : Prog_PanelIndex(state, state->browser.hasHoverRow ? state->browser.hoverPanel : state->browser.pointerPanel);
    if (dropPanel != UINT32_MAX) Prog_UsePanel(state, dropPanel);
    String drop = state->panel.loading || settings ? (String){0} : state->tab.directory.path;
    b32 intoPanel = drop.length && !StrIsEqual(drop, Prog_ThisPC), onFile = false, ontoItem = false;
    if (!state->panel.loading && !settings && state->browser.hasHoverRow && state->browser.hoverRow < state->tab.directory.count) {
        const Prog_Entry *entry = &state->tab.directory.entries[state->browser.hoverRow];
        // A dragged folder cannot take itself; a program or a script takes the files to start with, as in Explorer.
        b32 runs = Prog_RunsDropped(entry) && !Prog_Distant(state);
        String path = Prog_JoinPath(&state->frameArena, state->tab.directory.path, entry->file.name);
        if ((entry->file.kind == P_FileKind_Directory || runs) && !Prog_Dragged(state, path)) {
            drop = path;
            intoPanel = false;
            ontoItem = true;
            onFile = runs;
        }
    }
    Prog_UsePanel(state, state->activePanel);
    if (state->drop.place.length) drop = state->drop.place, intoPanel = ontoItem = false, onFile = false;
    // Nothing goes into what is being dragged, nor into a folder inside it.
    for (u64 i = 0; state->files.dragging && drop.length && i < state->files.draggedCount; ++i) {
        if (Prog_EqualFolded(drop, state->files.draggedPaths[i]) || Prog_IsUnder(drop, state->files.draggedPaths[i])) drop = (String){0}, intoPanel = false;
    }
    // Held over a folder for a moment, a drag opens it, in the panel under the pointer, else the active one, and goes on into it.
    String spring = P_DropPending() && !intoPanel && !onFile ? drop : (String){0};
    if (Prog_DropSpring(state, spring)) {
        Prog_UsePanel(state, dropPanel != UINT32_MAX ? dropPanel : state->activePanel);
        Prog_ShowFolder(state, spring);
        Prog_UsePanel(state, state->activePanel);
    }
    String archive = {0}, inner = {0};
    if (Prog_ArchiveSplit(drop, &archive, &inner) && (!P_ArchiveWritable(archive) || Prog_ArchiveNested(drop))) drop = (String){0}, intoPanel = false;
    P_SetDropOnFile(onFile);
    P_SetDropDirectory(drop);
    Prog_DropOverPanel(state, intoPanel && dropPanel != UINT32_MAX && P_DropPending() ? state->panels[dropPanel].id : 0, ontoItem && drop.length && P_DropPending());
}

// Takes what was dropped since the last time, and tells the system which drops over the bookmarks, the user's groups and the covers are
// Lantern's own to take. True when something was dropped.
function b32 Prog_TakeDrops(Prog_State *state)
{
    b32 result = false;
    // Files dropped where the system leaves them to Lantern go as a paste does, with its progress, questions about taken names and undo.
    String dropFolder = {0};
    b32 dropMove = false;
    ArrayStr dropped = P_TakeDroppedFiles(&state->frameArena, &dropFolder, &dropMove);
    if (dropped.header.count) {
        Prog_TransferPaths(state, dropped.v, dropped.header.count, dropFolder, dropMove);
        result = true;
    }
    // What the system's shell dropped into a panel's folder, as items dragged out of an archive, is selected once its listing holds it, as a
    // paste's is.
    ArrayStr landed = P_TakeShellDropped(&state->frameArena, &dropFolder);
    if (landed.header.count) {
        u32 current = state->currentPanel;
        for (u32 panel = 0; panel < state->panelCount; ++panel) {
            Prog_UsePanel(state, panel);
            if (!Prog_SamePath(state->tab.directory.path, dropFolder)) continue;
            Prog_PickNone(state);
            for (u64 i = 0; i < landed.header.count; ++i) Prog_PickNext(state, landed.v[i]);
        }
        Prog_UsePanel(state, current);
        result = true;
    }
    // Folders dropped on the bookmarks, or on a group of the user's, go where the last build showed the drop would go; a picture dropped on an
    // audio file's cover takes its place.
    ArrayStr pinned = P_TakeDroppedKept(&state->frameArena);
    if (pinned.header.count) {
        if (!Prog_TakeCoverDrop(state, pinned.v[0])) Prog_TakeSidebarDrop(state, &pinned);
        result = true;
    }
    b32 sidebar = Prog_KeepSidebarDrop(state), cover = Prog_KeepCoverDrop(state);
    P_SetDropKeeps(cover ? P_DropKeep_Files : sidebar ? P_DropKeep_Folders : P_DropKeep_None);
    return result;
}

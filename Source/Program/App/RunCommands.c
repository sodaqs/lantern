// Runs the commands queued, each by its feature's function, which Commands.txt names, and does what follows from them.

#include "Meta/CommandHandlers.meta.h"

function b32 Prog_ProcessCommands(Prog_State *state)
{
    b32 changed = state->commandFirst != NULL;
    // A closed split's panel goes once it has slid out.
    if (state->closingPanel && UI->nowMicroseconds - state->closingSince >= Prog_ClosingMicroseconds) {
        Prog_FinishClosingPanel(state);
        changed = true;
    }
    for (Prog_Command *command = state->commandFirst; command; command = command->next) {
        // Input in another panel's UI makes that panel active first; input in a panel gone or sliding out goes nowhere.
        u32 from = command->panel ? Prog_PanelIndex(state, command->panel) : UINT32_MAX;
        if (command->panel && (from == UINT32_MAX || command->panel == state->closingPanel)) continue;
        if (from != UINT32_MAX && from != state->activePanel) Prog_ActivatePanel(state, from);
        Assert(command->kind > Prog_CommandKind_None && command->kind < Prog_CommandKind_Count);
        Prog_CommandHandlers[command->kind].run(state, command);
    }
    state->commandFirst = NULL;
    state->commandLast = NULL;
    // Groups held by a menu or a drag come once they are done, but not while folders are still being measured, whose last measure groups them.
    if (state->sortPending && !Prog_SortByTotals(state) && !state->measureJob) Prog_RegroupByTotals(state);
    // A view of another kind, as a zoom to the icons, shows a tree's nested items or leaves them out.
    if (state->directory.tree && state->treeNested != Prog_TreeShowsNested(state)) Prog_ApplyFilter(state, false);
    // Files dragged onto the window go into the folder under the pointer, else into the folder of the panel under it.
    u32 dropPanel = Prog_PanelIndex(state, state->hasHoverRow ? state->hoverPanel : state->pointerPanel);
    if (dropPanel != UINT32_MAX) Prog_UsePanel(state, dropPanel);
    String drop = state->loading ? (String){0} : state->directory.path;
    b32 intoPanel = drop.length && !StrIsEqual(drop, Prog_ThisPC), onFile = false;
    if (!state->loading && state->hasHoverRow && state->hoverRow < state->directory.count) {
        const Prog_Entry *entry = &state->directory.entries[state->hoverRow];
        // A dragged folder cannot take itself; a program or a script takes the files to start with, as in Explorer.
        b32 runs = Prog_RunsDropped(entry) && !Prog_Distant(state);
        String path = Prog_JoinPath(&state->frameArena, state->directory.path, entry->file.name);
        if ((entry->file.kind == P_FileKind_Directory || runs) && !Prog_Dragged(state, path)) {
            drop = path;
            intoPanel = false;
            onFile = runs;
        }
    }
    Prog_UsePanel(state, state->activePanel);
    if (state->dropPlace.length) drop = state->dropPlace, intoPanel = false, onFile = false;
    // Nothing goes into what is being dragged, nor into a folder inside it.
    for (u64 i = 0; state->dragging && drop.length && i < state->draggedCount; ++i) {
        if (Prog_EqualFolded(drop, state->draggedPaths[i]) || Prog_IsUnder(drop, state->draggedPaths[i])) drop = (String){0}, intoPanel = false;
    }
    // Held over a folder for a moment, a drag opens it, in the panel under the pointer, else the active one, and goes on into it.
    String spring = P_DropPending() && !intoPanel && !onFile ? drop : (String){0};
    if (!StrIsEqual(spring, state->springPath)) {
        ArenaClear(&state->springArena);
        state->springPath = StrCopy(&state->springArena, spring);
        state->springSince = UI->nowMicroseconds;
        state->springFired = false;
    }
    if (spring.length && !state->springFired && UI->nowMicroseconds - state->springSince >= Prog_SpringMicroseconds) {
        u32 into = dropPanel != UINT32_MAX ? dropPanel : state->activePanel;
        Prog_UsePanel(state, into);
        if (!StrIsEqual(spring, state->directory.path)) Prog_RequestDirectory(state, spring, true, 0);
        Prog_UsePanel(state, state->activePanel);
        // Once only, until the drag moves to another folder.
        state->springFired = true;
    } else if (spring.length && !state->springFired) {
        UI_WakeAt(state->springSince + Prog_SpringMicroseconds);
    }
    String archive = {0}, inner = {0};
    if (Prog_ArchiveSplit(drop, &archive, &inner) && (!P_ArchiveWritable(archive) || Prog_ArchiveNested(drop))) drop = (String){0}, intoPanel = false;
    P_SetDropOnFile(onFile);
    P_SetDropDirectory(drop);
    state->dropPanel = intoPanel && dropPanel != UINT32_MAX && P_DropPending() ? state->panels[dropPanel].id : 0;
    // The Types popup lists the active panel's types, the new ones once the listing changes under it.
    if (state->typesOpen) Prog_GatherTypes(state);
    // The folder dropdown closes once its crumb is gone from the path bar, as after going to another folder.
    if (state->filesOpen && !state->loading) {
        String path;
        u64 shownEnd, *ends;
        u32 count = Prog_CrumbEnds(state, &state->frameArena, &path, &shownEnd, &ends);
        // This PC's crumb is there before a drive's.
        b32 there = false;
        if (count && StrIsEqual(state->filesFolder, Prog_ThisPC)) Prog_CrumbStart(state, path, &there);
        for (u32 i = 0; i < count && !there; ++i) there = StrIsEqual(Prog_CrumbFolder(path, ends[i]), state->filesFolder);
        if (!there) Prog_CloseFilesPopup(state);
    }
    // Files dropped where the system leaves them to Lantern go as a paste does, with its progress, questions about taken names and undo.
    String dropFolder = {0};
    b32 dropMove = false;
    ArrayStr dropped = P_TakeDroppedFiles(&state->frameArena, &dropFolder, &dropMove);
    if (dropped.header.count) {
        Prog_TransferPaths(state, dropped.v, dropped.header.count, dropFolder, dropMove);
        changed = true;
    }
    // What the system's shell dropped into a panel's folder, as items dragged out of an archive, is selected once its listing holds it, as a
    // paste's is.
    ArrayStr landed = P_TakeShellDropped(&state->frameArena, &dropFolder);
    if (landed.header.count) {
        u32 current = state->currentPanel;
        for (u32 panel = 0; panel < state->panelCount; ++panel) {
            Prog_UsePanel(state, panel);
            if (!Prog_SamePath(state->directory.path, dropFolder)) continue;
            ArenaClear(&state->pickArena);
            state->pickNames = (ArrayStr){0};
            for (u64 i = 0; i < landed.header.count; ++i) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, landed.v[i]));
        }
        Prog_UsePanel(state, current);
        changed = true;
    }
    // Folders dropped on the bookmarks, or on a group of the user's, go where the last build showed the drop would go; a picture dropped on an
    // audio file's cover takes its place.
    ArrayStr pinned = P_TakeDroppedKept(&state->frameArena);
    if (pinned.header.count) {
        String dropped = StrMake((const char *)state->coverDrop, state->coverDropLength);
        if (state->coverDropBulk) Prog_SetCover(state, state->bulk.paths, state->bulk.count, pinned.v[0]);
        else if (state->coverDropLength) Prog_SetCover(state, &dropped, 1, pinned.v[0]);
        else if (state->userGroupDropIn) Prog_UserGroupAdd(state, state->userGroupDropIn - 1, &pinned, state->userGroupDrop - 1);
        else Prog_PinBookmarks(state, &pinned, state->bookmarkDrop ? state->bookmarkDrop - 1 : state->bookmarks.header.count);
        changed = true;
    }
    state->bookmarkDrop = state->bookmarkDropShown;
    state->userGroupDrop = state->userGroupDropShown;
    state->userGroupDropIn = state->userGroupDropShownIn;
    MemCopy(state->coverDrop, state->coverDropShown, state->coverDropShownLength);
    state->coverDropLength = state->coverDropShownLength;
    state->coverDropBulk = state->coverDropBulkShown;
    P_SetDropKeeps(state->coverDropLength || state->coverDropBulk ? P_DropKeep_Files : state->bookmarkDrop != 0 || state->userGroupDropIn != 0 ? P_DropKeep_Folders : P_DropKeep_None);
    // The schemes' dropdown goes with the Settings screen it opened from.
    if (!state->settingsOpen) state->schemesOpen = 0, state->mutedOpen = false;
    Prog_SubmitIconRequests(state);
    // Each panel's shown tab previews its own item, or its folder's list's while the keyboard is in that list.
    for (u32 i = 0; i < state->panelCount; ++i) {
        if (state->panels[i].inspectorOf) continue;
        b32 inList = state->panels[state->activePanel].inspectorOf == state->panels[i].id;
        Prog_UsePanel(state, inList ? state->activePanel : i);
        Prog_UpdatePreview(state);
    }
    Prog_UsePanel(state, state->activePanel);
    Prog_DropUnseen(state);
    Prog_UpdateBulk(state);
    Prog_KeepLockedView(state);
    for (u32 i = 0; i < state->noticeCount;) {
        if (Prog_NoticeLeft(&state->notices[i], PlatformNowMicroseconds())) {
            ++i;
            continue;
        }
        MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
        --state->noticeCount;
        changed = true;
    }
    // Cut files stay dimmed only while the clipboard still holds them.
    if (state->cutPaths.header.count && PlatformClipboardSequence() != state->cutSequence) {
        ArenaClear(&state->cutArena);
        state->cutPaths = (typeof(state->cutPaths)){0};
        changed = true;
    }
    // The recents are checked for folders gone at the start and every minute after; opening Go To checks them at once.
    if (!state->recentsCheckTime || PlatformNowMicroseconds() - state->recentsCheckTime > Millions(60)) Prog_CheckRecents(state);
    // Transfers and the measuring of folders redraw while they run, for their progress and questions, as often as a number can be read.
    b32 running = Prog_AnyMeasuring(state);
    for (u32 i = 0; i < Prog_TransferSlots; ++i) running |= state->transfers[i].job != NULL;
    if (running) Prog_WakeAt(state, PlatformNowMicroseconds() + Prog_ProgressMicroseconds);
    return changed;
}

// The commands: their texts, when each can be done, the queue the views put them in, and what each does.

#define Prog_CommandsTable
#include "Meta/Commands.meta.h"

function u64 Prog__PanelId(const Prog_State *state)
{
    return state->panelCount ? state->panels[state->currentPanel].id : 0;
}

// Commands' labels and descriptions, made once, with the bin named as this system names it where Commands.txt names Windows' Recycle Bin.
global Arena Prog__CommandTextArena;
global String Prog__CommandTexts[Prog_CommandKind_Count][2];

function String Prog__CommandText(Prog_CommandKind kind, u32 which)
{
    if (kind >= Prog_CommandKind_Count) return (String){0};
    String *text = &Prog__CommandTexts[kind][which];
    if (!text->value) {
        String source = Prog_Tr(which ? Prog_Commands[kind].tooltip : Prog_Commands[kind].label), bin = P_TrashName();
        Index at = StrIndexStr(source, NoTr("Recycle Bin"), SSF_None);
        *text = !at.exists || StrIsEqual(bin, NoTr("Recycle Bin")) ? source
              : StrFormat(&Prog__CommandTextArena, "%S%S%S", StrFromTo(source, 0, (i64)at.value), bin, StrFrom(source, at.value + NoTr("Recycle Bin").length));
        if (!text->value) *text = S("");
    }
    return *text;
}

function String Prog_CommandLabel(Prog_CommandKind kind) { return Prog__CommandText(kind, 0); }
function String Prog_CommandTooltip(Prog_CommandKind kind) { return Prog__CommandText(kind, 1); }

// Whether `kind` does anything on this system; the palette leaves out those that do not, as system files where files are never marked so.
function b32 Prog_CommandApplies(Prog_CommandKind kind)
{
    if (kind == Prog_CommandKind_SetupOpen) return P_CanInstall();
    if (kind == Prog_CommandKind_GoToAnywhere) return PlatformHasPanel();
    return kind != Prog_CommandKind_ToggleSystemFiles || P_HasSystemFiles();
}

function Prog_Command *Prog_QueueCommand(Prog_State *state, Prog_CommandKind kind, u64 row, u32 pressCount, u64 inputOrder)
{
    Assert(kind > Prog_CommandKind_None && kind < Prog_CommandKind_Count);
    Prog_Command *command = ArenaPushStruct(&state->frameArena, Prog_Command);
    command->kind = (u16)kind;
    command->panel = Prog__PanelId(state);
    command->row = row;
    command->pressCount = pressCount;
    command->inputOrder = inputOrder;
    // Widgets are built in tree order; input commands execute in event order.
    Prog_Command **link = &state->commandFirst;
    while (*link && (*link)->inputOrder <= inputOrder) {
        link = &(*link)->next;
    }
    command->next = *link;
    *link = command;
    if (command->next == NULL) {
        state->commandLast = command;
    }
    return command;
}

// The quick actions' names in menus.quick.order, and their commands, which label them.
global const String Prog_QuickActionNames[Prog_QuickAction_Count] = { SInit("cut"), SInit("copy"), SInit("rename"), SInit("delete") };

// The palette's rows: with nothing typed, each group's title and the commands of the groups open;
// otherwise the commands the text finds by the score of their label and description, best first, then those only their search words find.
// `out` has room for Prog_MaxPaletteRows; returns how many it holds.
// Whether `kind` would do anything now, which the palette dims the rows of those that would not; commands this does not know of always can.
function b32 Prog_CommandAvailable(const Prog_State *state, Prog_CommandKind kind)
{
    b32 item = !state->loading && (state->selectedCount || (state->hasFocus && state->focusedRow < state->directory.count));
    b32 focused = !state->loading && state->hasFocus && state->focusedRow < state->directory.count;
    u64 order[Prog_MaxPanels];
    u32 panels = Prog__PanelsInOrder(state, 0, order, 0);
    switch (kind) {
        case Prog_CommandKind_UpdateInstall: return state->update.version.length && !state->updateJob && !state->updateReady;
        case Prog_CommandKind_OpenFocused: case Prog_CommandKind_OpenInTab: case Prog_CommandKind_OpenInRightSplit: case Prog_CommandKind_OpenInBottomSplit:
        case Prog_CommandKind_OpenInWindow:
        case Prog_CommandKind_CopySelection: case Prog_CommandKind_CutSelection: case Prog_CommandKind_Trash: case Prog_CommandKind_SelectionDelete:
        case Prog_CommandKind_CalcDirsContents:
            return item;
        // What is in the bin is put back or deleted, not copied beside itself or renamed there.
        case Prog_CommandKind_Duplicate: return item && !P_IsTrashFolder(state->directory.path);
        case Prog_CommandKind_CompressZip: case Prog_CommandKind_Compress7z: return item && !P_IsTrashFolder(state->directory.path) && !Prog_Distant(state);
        case Prog_CommandKind_CompressVideo: return item && !P_IsTrashFolder(state->directory.path) && !Prog_Distant(state);
        case Prog_CommandKind_ConvertAudio: return item && state->hasFfmpeg && !P_IsTrashFolder(state->directory.path) && !Prog_Distant(state);
        case Prog_CommandKind_GitPull: return Prog_CanPull(state);
        case Prog_CommandKind_DownloadTorrent: return item && !P_IsTrashFolder(state->directory.path) && !Prog_Distant(state);
        case Prog_CommandKind_ExtractHere: case Prog_CommandKind_ExtractToFolder:
            return focused && !Prog_Distant(state) && Prog_IsArchiveName(state->directory.entries[state->focusedRow].file.name);
        case Prog_CommandKind_Rename: return focused && !P_IsTrashFolder(state->directory.path);
        case Prog_CommandKind_SelectionRestore: return item && P_IsTrashFolder(state->directory.path);
        case Prog_CommandKind_GroupByDateDeleted: case Prog_CommandKind_GroupByOriginalLocation: case Prog_CommandKind_GroupByFreeSpace:
        case Prog_CommandKind_GroupByFileSystem: case Prog_CommandKind_GroupByPercentFull:
            return Prog_GroupingApplies(state->directory.path, Prog_GroupingOf(kind));
        case Prog_CommandKind_ToggleCursorSelection: case Prog_CommandKind_OpenContainingPath:
        case Prog_CommandKind_OpenContainingPathInTab:
            return focused;
        case Prog_CommandKind_OpenRelativePath: case Prog_CommandKind_OpenRelativePathInTab: return focused && state->directory.expanded;
        case Prog_CommandKind_TextMoveLeft: case Prog_CommandKind_TextExtendLeft: case Prog_CommandKind_TextMoveRight: case Prog_CommandKind_TextExtendRight:
        case Prog_CommandKind_TextMoveLeftWord: case Prog_CommandKind_TextExtendLeftWord: case Prog_CommandKind_TextMoveRightWord:
        case Prog_CommandKind_TextExtendRightWord: case Prog_CommandKind_TextMoveHome: case Prog_CommandKind_TextExtendHome: case Prog_CommandKind_TextMoveEnd:
        case Prog_CommandKind_TextExtendEnd: case Prog_CommandKind_TextDeleteLeft: case Prog_CommandKind_TextDeleteLeftWord: case Prog_CommandKind_TextDeleteRight:
        case Prog_CommandKind_TextDeleteRightWord: case Prog_CommandKind_TextSelectAll: case Prog_CommandKind_TextCopySelection: case Prog_CommandKind_TextCutSelection:
        case Prog_CommandKind_TextPaste: case Prog_CommandKind_TextUppercase: case Prog_CommandKind_TextLowercase: case Prog_CommandKind_TextAutocomplete:
        case Prog_CommandKind_TextUndo: case Prog_CommandKind_TextRedo: case Prog_CommandKind_TextDeleteLeftToSpace: case Prog_CommandKind_TextDeleteToStart: case Prog_CommandKind_TextDeleteToEnd: case Prog_CommandKind_TextSwapCharacters:
        case Prog_CommandKind_TextSwapWords: case Prog_CommandKind_TextUppercaseWord: case Prog_CommandKind_TextLowercaseWord: case Prog_CommandKind_TextCapitalizeWord:
            return state->renaming || state->filtering || state->inspectorFiltering;
        case Prog_CommandKind_SelectionInspect: return item;
        case Prog_CommandKind_SelectionCopyPrevPanel: case Prog_CommandKind_SelectionCopyNextPanel: case Prog_CommandKind_SelectionMovePrevPanel:
        case Prog_CommandKind_SelectionMoveNextPanel:
            return item && panels > 1;
        case Prog_CommandKind_PanelEvenSiblings: case Prog_CommandKind_PanelEvenAll: case Prog_CommandKind_PanelSwap: return panels > 1;
        case Prog_CommandKind_PanelResetLayout: return state->panelCount > 1 || state->zoomedPanel;
        case Prog_CommandKind_PanelIncreaseViewport: case Prog_CommandKind_PanelDecreaseViewport: return panels > 1;
        case Prog_CommandKind_PanelInspectorIncreaseViewport: case Prog_CommandKind_PanelInspectorDecreaseViewport: return state->previewShown;
        case Prog_CommandKind_QuickAccessIncreaseViewport: case Prog_CommandKind_QuickAccessDecreaseViewport: return !state->sidebarHidden && !state->uiHidden;
        case Prog_CommandKind_FilesPopupPrev: case Prog_CommandKind_FilesPopupNext: return state->filesOpen;
        case Prog_CommandKind_Back: return Prog_BackPath(state).length != 0;
        case Prog_CommandKind_Forward: return state->historyAt + 1 < state->history.header.count;
        case Prog_CommandKind_Up: return Prog_UpPath(state->directory.path).length != 0;
        case Prog_CommandKind_Undo: return state->undo.header.count != 0;
        case Prog_CommandKind_Redo: return state->redo.header.count != 0;
        case Prog_CommandKind_ApplyFilter: case Prog_CommandKind_RemoveFilter: return state->filter.length || state->filtering;
        case Prog_CommandKind_RecentsClear: return state->recents.header.count != 0;
        case Prog_CommandKind_NoticesUnmuteAll: return state->mutedNotices.header.count != 0;
        case Prog_CommandKind_BookmarksClear: return state->bookmarks.header.count != 0;
        case Prog_CommandKind_FolderViewsClear: return state->folderViews.header.count != 0;
        case Prog_CommandKind_PanelSelectNext: case Prog_CommandKind_PanelSelectPrev: case Prog_CommandKind_PanelLeft: case Prog_CommandKind_PanelRight:
        case Prog_CommandKind_PanelUp: case Prog_CommandKind_PanelDown:
            return panels > 1;
        case Prog_CommandKind_TogglePanelZoom: return panels > 1 || state->zoomedPanel;
        case Prog_CommandKind_TabCloseOthers: case Prog_CommandKind_TabSelectNext: case Prog_CommandKind_TabSelectPrev: case Prog_CommandKind_TabSelectLast:
            return state->tabCount > 1;
        case Prog_CommandKind_TabCloseLeftTabs: case Prog_CommandKind_TabShiftLeft: return state->activeTab > 0;
        case Prog_CommandKind_TabCloseRightTabs: case Prog_CommandKind_TabShiftRight: return state->activeTab + 1 < state->tabCount;
        case Prog_CommandKind_TabReopen: return state->closedTabs.header.count != 0;
        case Prog_CommandKind_TabSelect1: case Prog_CommandKind_TabSelect2: case Prog_CommandKind_TabSelect3: case Prog_CommandKind_TabSelect4:
        case Prog_CommandKind_TabSelect5: case Prog_CommandKind_TabSelect6: case Prog_CommandKind_TabSelect7: case Prog_CommandKind_TabSelect8:
            return state->tabCount > (u32)(kind - Prog_CommandKind_TabSelect1);
        case Prog_CommandKind_InspectorToggleDetails: case Prog_CommandKind_InspectorChangeLayout: case Prog_CommandKind_InspectorIncreaseContentsSize:
        case Prog_CommandKind_InspectorDecreaseContentsSize: case Prog_CommandKind_InspectorToggleHex: case Prog_CommandKind_InspectorToggleUsage:
            return state->previewShown;
        case Prog_CommandKind_InspectorUsageRescan: return state->previewShown && state->inspectorUsage && state->usage.path.length;
        case Prog_CommandKind_InspectorUsageShowInFolder: return Prog__UsageHasChoice(state);
        case Prog_CommandKind_InspectorToggleWordWrap: case Prog_CommandKind_InspectorToggleLineNumbers: case Prog_CommandKind_InspectorToggleWhitespace:
        case Prog_CommandKind_InspectorStartFilter:
            return state->previewShown && state->previewText.length;
        case Prog_CommandKind_InspectorStartFind: return state->previewShown && state->previewText.length && !state->previewFolder && !state->previewHex;
        case Prog_CommandKind_InspectorToggleImageGrid: case Prog_CommandKind_InspectorToggleImageMinimap: case Prog_CommandKind_InspectorToggleImageScale:
        case Prog_CommandKind_InspectorScaleImageUp: case Prog_CommandKind_InspectorScaleImageDown:
            return state->previewShown && state->previewImage;
        case Prog_CommandKind_RenameInsertIncrementalID: case Prog_CommandKind_RenameInsertCurrentDate: case Prog_CommandKind_RenameInsertCreateDate:
        case Prog_CommandKind_RenameInsertModifiedDate: case Prog_CommandKind_RenamePrev: case Prog_CommandKind_RenameNext:
            return state->renaming;
        default: return true;
    }
}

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
        if (from != UINT32_MAX && from != state->activePanel) Prog__ActivatePanel(state, from);
        switch (command->kind) {
            case Prog_CommandKind_SelectRow: {
                if (!state->loading) {
                    Prog_SelectRow(state, command->row, command->mods);
                    // Ctrl+double-click opens the item in a new tab instead.
                    if (command->pressCount == 2 && (command->mods & KeyMod_Control)) Prog__OpenInTabs(state, command->row);
                    else if (command->pressCount == 2) Prog_OpenRow(state, command->row);
                }
            } break;
            case Prog_CommandKind_OpenInTab: Prog__OpenInTabs(state, UINT64_MAX); break;
        case Prog_CommandKind_OpenInWindow: {
            P_FileError error = {0};
            ArrayStr folders = Prog__OpenFolders(state, &state->frameArena);
            for (u64 i = 0; i < folders.header.count && !error.code; ++i) error = Prog_OpenWindow(state, folders.v[i], (String){0});
            if (error.code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
            }
        } break;
            case Prog_CommandKind_OpenInRightSplit:
            case Prog_CommandKind_OpenInBottomSplit: {
                // Each folder in a panel of its own, split off the last one; the paths are taken first, as a split moves to the new panel.
                if (state->loading) break;
                Arena *frame = &state->frameArena;
                String *paths = ArenaPushArray(frame, Max(state->directory.count, (u64)1), String);
                u64 count = 0;
                for (u64 i = 0; i < state->directory.count; ++i) {
                    const Prog_Entry *entry = &state->directory.entries[i];
                    if (!(state->selectedCount ? entry->selected : state->hasFocus && i == state->focusedRow)) continue;
                    String name = entry->file.kind == P_FileKind_Directory ? entry->file.name : Prog_EntryParent(entry->file.name);
                    paths[count++] = name.length ? Prog_JoinPath(frame, state->directory.path, name) : state->directory.path;
                }
                Prog_SplitKind kind = command->kind == Prog_CommandKind_OpenInRightSplit ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical;
                for (u64 i = 0; i < count; ++i) Prog_SplitPanel(state, state->activePanel, kind, false, paths[i]);
            } break;
            case Prog_CommandKind_SelectionCopyPrevPanel:
            case Prog_CommandKind_SelectionCopyNextPanel:
            case Prog_CommandKind_SelectionMovePrevPanel:
            case Prog_CommandKind_SelectionMoveNextPanel: {
                if (state->loading || state->renaming) break;
                u64 order[Prog_MaxPanels];
                u32 count = Prog__PanelsInOrder(state, 0, order, 0), at = count;
                for (u32 i = 0; i < count; ++i) if (order[i] == state->panels[state->activePanel].id) at = i;
                if (count < 2 || at == count) break;
                b32 next = command->kind == Prog_CommandKind_SelectionCopyNextPanel || command->kind == Prog_CommandKind_SelectionMoveNextPanel;
                b32 move = command->kind == Prog_CommandKind_SelectionMovePrevPanel || command->kind == Prog_CommandKind_SelectionMoveNextPanel;
                u32 target = Prog_PanelIndex(state, order[next ? (at + 1) % count : (at + count - 1) % count]);
                if (target == UINT32_MAX) break;
                String folder = target == state->currentPanel ? state->directory.path : state->panels[target].directory.path;
                String *paths = NULL;
                u64 selected = Prog__SelectedPaths(state, &state->frameArena, &paths);
                if (folder.length && !StrIsEqual(folder, state->directory.path) && !StrIsEqual(folder, Prog_ThisPC)) {
                    Prog__FileJob(state, Prog_JobKind_Transfer, paths, selected, folder, move, (String){0});
                }
            } break;
            case Prog_CommandKind_ToggleCursorSelection: {
                if (state->loading || !state->hasFocus || state->focusedRow >= state->directory.count) break;
                Prog_Entry *entry = &state->directory.entries[state->focusedRow];
                entry->selected = !entry->selected;
                state->selectedCount = entry->selected ? state->selectedCount + 1 : state->selectedCount - 1;
                state->anchorRow = state->focusedRow;
                state->hasAnchor = true;
            } break;
            case Prog_CommandKind_OpenContainingPath:
            case Prog_CommandKind_OpenContainingPathInTab:
            case Prog_CommandKind_OpenRelativePath:
            case Prog_CommandKind_OpenRelativePathInTab: {
                // The focused item shown in its own folder, selected; an expanded listing's items are in subfolders of the one shown.
                // The containing path is where it really is, a shortcut's or link's target, which a job finds, as a slow drive may take a while to say.
                if (state->loading || !state->hasFocus || state->focusedRow >= state->directory.count) break;
                b32 inTab = command->kind == Prog_CommandKind_OpenContainingPathInTab || command->kind == Prog_CommandKind_OpenRelativePathInTab;
                String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
                if (command->kind == Prog_CommandKind_OpenRelativePath || command->kind == Prog_CommandKind_OpenRelativePathInTab) {
                    Prog_ShowInFolder(state, path, inTab);
                    break;
                }
                // With no room for its tab, that is said now rather than after the job.
                if (inTab && !Prog_RoomForTab(state)) break;
                P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->kind = Prog_JobKind_Reveal;
                input->panel = Prog__PanelId(state);
                input->generation = state->generation;
                input->path = StrCopy(&job->arena, path);
                input->inTab = inTab;
                job->input = input;
                P_JobSubmit(job);
            } break;
            case Prog_CommandKind_CalcDirsContents: {
                if (state->loading) break;
                for (u64 i = 0; i < state->directory.count; ++i) {
                    Prog_Entry *entry = &state->directory.entries[i];
                    b32 wanted = state->selectedCount ? entry->selected : state->hasFocus && i == state->focusedRow;
                    if (wanted && entry->file.kind == P_FileKind_Directory && !entry->drive) entry->remeasure = true;
                }
                Prog__MeasureFolders(state);
            } break;
            case Prog_CommandKind_OpenRowInTab: if (command->row < state->directory.count) Prog__OpenInTabs(state, command->row); break;
            case Prog_CommandKind_SelectTab: {
                // A tab shown from the strip over the Settings screen leaves it.
                state->settingsOpen = false;
                Prog_SelectTab(state, (u32)command->row);
            } break;
            case Prog_CommandKind_CloseTabAt: Prog_CloseTab(state, (u32)command->row); break;
            case Prog_CommandKind_MoveTab: Prog_MoveTab(state, (u32)command->row, (u32)command->target); break;
            case Prog_CommandKind_TabNew:
            case Prog_CommandKind_TabDuplicate: {
                state->settingsOpen = false;
                // A new tab shows what the settings say, after all the others, and a duplicate the current tab's folder, beside it.
                String path = Prog_TabPath(state, state->activeTab);
                b32 fresh = command->kind == Prog_CommandKind_TabNew;
                if (fresh) path = Prog_NewTabPath(state, &state->frameArena, path);
                Prog_OpenTab(state, path, fresh ? state->tabCount : state->activeTab + 1, true);
            } break;
            case Prog_CommandKind_TabShiftLeft: if (state->activeTab) Prog_MoveTab(state, state->activeTab, state->activeTab - 1); break;
            case Prog_CommandKind_TabShiftRight: Prog_MoveTab(state, state->activeTab, state->activeTab + 1); break;
            case Prog_CommandKind_TabClose: Prog_CloseTab(state, state->activeTab); break;
            // The panel goes with all its tabs, which Reopen Closed Tab brings back; the last panel takes the window with it.
            case Prog_CommandKind_TabCloseAll: {
                if (Prog_LayoutPanels(state) <= 1) {
                    PlatformWindowClose();
                    break;
                }
                for (u32 i = 0; i < state->tabCount; ++i) {
                    String path = Prog_TabPath(state, i);
                    if (path.length) ArrayPush(&state->closedArena, state->closedTabs, StrCopy(&state->closedArena, path));
                }
                Prog_ClosePanelSliding(state, state->currentPanel);
            } break;
            case Prog_CommandKind_TabCloseOthers:
            case Prog_CommandKind_TabCloseLeftTabs:
            case Prog_CommandKind_TabCloseRightTabs: {
                b32 left = command->kind != Prog_CommandKind_TabCloseRightTabs, right = command->kind != Prog_CommandKind_TabCloseLeftTabs;
                while (right && state->activeTab + 1 < state->tabCount) Prog_CloseTab(state, state->tabCount - 1);
                while (left && state->activeTab > 0) Prog_CloseTab(state, 0);
            } break;
            case Prog_CommandKind_TabReopen: {
                if (state->closedTabs.header.count) {
                    String path = state->closedTabs.v[--state->closedTabs.header.count];
                    Prog_OpenTab(state, path, state->activeTab + 1, true);
                }
            } break;
            case Prog_CommandKind_TabSelectNext:
            case Prog_CommandKind_TabSelectPrev: {
                // Wraps around at either end.
                u32 count = Max(state->tabCount, 1u);
                Prog_SelectTab(state, (state->activeTab + (command->kind == Prog_CommandKind_TabSelectNext ? 1 : count - 1)) % count);
            } break;
            case Prog_CommandKind_TabSelect1:
            case Prog_CommandKind_TabSelect2:
            case Prog_CommandKind_TabSelect3:
            case Prog_CommandKind_TabSelect4:
            case Prog_CommandKind_TabSelect5:
            case Prog_CommandKind_TabSelect6:
            case Prog_CommandKind_TabSelect7:
            case Prog_CommandKind_TabSelect8: Prog_SelectTab(state, (u32)(command->kind - Prog_CommandKind_TabSelect1)); break;
            case Prog_CommandKind_TabSelectLast: if (state->tabCount) Prog_SelectTab(state, state->tabCount - 1); break;
            case Prog_CommandKind_ToggleQuickAccess: {
                // Out of Hide UI, the sidebar comes back with the rest.
                state->sidebarHidden = state->uiHidden ? false : !state->sidebarHidden;
                state->uiHidden = false;
                if (state->sidebarHidden) state->sidebarFiltering = false;
            } break;
            case Prog_CommandKind_FocusSidebar: {
                if (state->sidebarKeys || state->renaming) {
                    state->sidebarKeys = false;
                    break;
                }
                Prog_CloseMenu(state);
                // The list's and the inspector's boxes give up the keyboard, keeping what they hold, as does the inspector's text.
                state->filtering = state->inspectorFiltering = state->previewTextFocus = false;
                state->sidebarHidden = state->uiHidden = state->sidebarFiltering = false;
                state->sidebarKeys = true;
                state->sidebarKeysTime = PlatformNowMicroseconds();
                // On the folder shown, where the sidebar has it, or the first item.
                state->sidebarAtGroup = UINT32_MAX;
                for (u32 i = 0; i < state->sidebarStopCount; ++i) {
                    if (state->sidebarStops[i].title || !Prog__PathsEqual(state->sidebarStops[i].path, state->directory.path)) continue;
                    Prog__SidebarGo(state, i);
                    break;
                }
                state->sidebarReveal = true;
            } break;
            case Prog_CommandKind_BookmarkMove: {
                if (command->row >= state->bookmarks.header.count) break;
                ArrayStr one = {0};
                ArrayPush(&state->frameArena, one, StrCopy(&state->frameArena, state->bookmarks.v[command->row]));
                Prog_PinBookmarks(state, &one, command->target);
            } break;
            case Prog_CommandKind_StartQuickAccessFilter: {
                Prog_CloseMenu(state);
                state->sidebarHidden = false;
                state->uiHidden = false;
                if (!state->sidebarFiltering) state->sidebarFilterBefore = state->sidebarFilter;
                state->sidebarFiltering = true;
                // The keyboard goes from the sidebar's rows to the box.
                state->sidebarKeys = false;
            } break;
            case Prog_CommandKind_QuickAccessFilterRevert: {
                state->sidebarFiltering = false;
                u32 version = state->sidebarFilter.version;
                state->sidebarFilter = state->sidebarFilterBefore;
                state->sidebarFilter.version = version + 1;
            } break;
            case Prog_CommandKind_QuickAccessFilterApply: {
                state->sidebarFiltering = false;
                // With the keyboard in the sidebar, it goes on to the first item found.
                if (state->sidebarKeys) {
                    state->sidebarAtGroup = UINT32_MAX;
                    state->sidebarReveal = true;
                }
            } break;
            case Prog_CommandKind_QuickAccessFilterCancel: {
                state->sidebarFiltering = false;
                state->groupsFilterFolded = 0;
                state->sidebarFilter.length = state->sidebarFilter.cursor = state->sidebarFilter.anchor = 0;
                ++state->sidebarFilter.version;
            } break;
            case Prog_CommandKind_TogglePreview: {
                // The shown tab's own; from inside an inspector's folder list, its owner's.
                u64 owner = state->panels[state->currentPanel].inspectorOf;
                u32 back = state->currentPanel;
                if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog__UsePanel(state, Prog_PanelIndex(state, owner));
                state->previewShown = !state->previewShown;
                // What the inspector played stops with it, as nothing else shows it or pauses it.
                if (!state->previewShown) Prog__StopPlayer(state);
                Prog__UsePanel(state, back);
            } break;
            // A document's prose wraps by its own switch, so that unwrapping one leaves code files as they were.
            case Prog_CommandKind_InspectorToggleWordWrap: {
                if (state->previewDocument) state->documentUnwrapped = !state->documentUnwrapped;
                else state->inspectorWrap = !state->inspectorWrap;
            } break;
            // The usage of the folder shown is scanned as it shows, and again when asked.
            case Prog_CommandKind_InspectorToggleUsage: state->inspectorUsage = !state->inspectorUsage; break;
            case Prog_CommandKind_InspectorUsageShowInFolder: {
                String chosen = Prog_UsageChosen(state, &state->frameArena, true);
                if (chosen.length) Prog_ShowInFolder(state, chosen, true);
            } break;
            case Prog_CommandKind_InspectorUsageTrash:
            case Prog_CommandKind_InspectorUsageDelete: {
                state->usageMenu = true;
                Prog__FileCommand(state, command->kind == Prog_CommandKind_InspectorUsageTrash ? Prog_CommandKind_Trash : Prog_CommandKind_SelectionDelete);
                state->usageMenu = false;
            } break;
            case Prog_CommandKind_InspectorUsageRescan: {
                u64 owner = state->panels[state->currentPanel].inspectorOf;
                u32 back = state->currentPanel;
                if (owner && Prog_PanelIndex(state, owner) != UINT32_MAX) Prog__UsePanel(state, Prog_PanelIndex(state, owner));
                if (state->usage.path.length) Prog_RequestUsage(state, state->usage.path, true);
                Prog__UsePanel(state, back);
            } break;
            case Prog_CommandKind_InspectorToggleHex: {
                // The file is read again, the other way.
                state->inspectorHex = !state->inspectorHex;
                state->previewPath = (String){0};
            } break;
            case Prog_CommandKind_InspectorToggleDetails: state->inspectorDetails = !state->inspectorDetails; break;
            case Prog_CommandKind_InspectorChangeLayout: state->inspectorLayout = state->inspectorBelow ? Prog_InspectorLayout_Right : Prog_InspectorLayout_Below; break;
            case Prog_CommandKind_InspectorSetLayout: if (command->row < Prog_InspectorLayout_Count) state->inspectorLayout = (u8)command->row; break;
            case Prog_CommandKind_InspectorStartFilter:
            case Prog_CommandKind_InspectorStartFind: {
                // A folder's list filters as the panel's does, with the keyboard in it.
                u32 inner = state->previewFolder ? Prog_InspectorPanel(state, state->panels[state->currentPanel].id, false) : UINT32_MAX;
                if (inner != UINT32_MAX) {
                    Prog__ActivatePanel(state, inner);
                    state->filtering = true;
                    break;
                }
                // A click in the box, row 1, keeps whichever it does.
                b32 find = command->kind == Prog_CommandKind_InspectorStartFind || (command->row == 1 && state->inspectorFind);
                if (find != state->inspectorFind) {
                    state->inspectorFind = find;
                    state->findPick = find;
                    state->previewKept = state->previewRows = NULL;
                }
                state->inspectorFiltering = true;
                state->inspectorFilter.anchor = 0;
                state->inspectorFilter.cursor = state->inspectorFilter.length;
            } break;
            // In the hex view the box finds, and keeps the keyboard for the next one.
            case Prog_CommandKind_InspectorApplyFilter: {
                if (state->previewHex) Prog_FindHex(state);
                // Counted, and gone through once the matches are found for what the box holds by then, which typing in the same moment may have changed.
                else if (state->inspectorFind) ++state->findSteps;
                else state->inspectorFiltering = false;
            } break;
            case Prog_CommandKind_InspectorFindPrev: --state->findSteps; break;
            case Prog_CommandKind_InspectorToggleFind: {
                state->inspectorFind = !state->inspectorFind;
                state->findPick = state->inspectorFind;
                state->previewKept = state->previewRows = NULL;
            } break;
            case Prog_CommandKind_InspectorRemoveFilter: {
                state->findSteps = 0;
                state->inspectorFilter = (Prog_TextEdit){ .version = state->inspectorFilter.version + 1 };
                state->inspectorFiltering = false;
            } break;
            case Prog_CommandKind_InspectorToggleLineNumbers: state->inspectorHideNumbers = !state->inspectorHideNumbers; break;
            case Prog_CommandKind_InspectorToggleWhitespace: state->inspectorWhitespace = !state->inspectorWhitespace; break;
            case Prog_CommandKind_InspectorToggleImageGrid: state->imageHideGrid = !state->imageHideGrid; break;
            case Prog_CommandKind_InspectorToggleImageMinimap: state->imageHideMinimap = !state->imageHideMinimap; break;
            case Prog_CommandKind_InspectorToggleImageScale: {
                state->imageScaleMode = state->imageScaleMode == Prog_ImageScale_Fit ? Prog_ImageScale_Original : Prog_ImageScale_Fit;
                state->imagePan = (UI_Vec2){0};
            } break;
            case Prog_CommandKind_InspectorSetImageScale: {
                if (command->row < Prog_ImageScale_Count) state->imageScaleMode = (u8)command->row;
                if (state->imageScaleMode == Prog_ImageScale_Custom && state->imageScale <= 0) state->imageScale = 1;
                state->imagePan = (UI_Vec2){0};
            } break;
            case Prog_CommandKind_InspectorScaleImageUp:
            case Prog_CommandKind_InspectorScaleImageDown: Prog__ScaleImage(state, command->kind == Prog_CommandKind_InspectorScaleImageUp); break;
            case Prog_CommandKind_InspectorIncreaseContentsSize:
            case Prog_CommandKind_InspectorDecreaseContentsSize: {
                // An image zooms instead of the text growing, and a folder's list zooms as a panel's does.
                u64 owner = state->panels[state->currentPanel].inspectorOf ? state->panels[state->currentPanel].inspectorOf : state->panels[state->currentPanel].id;
                u32 inner = state->previewFolder ? Prog_InspectorPanel(state, owner, false) : UINT32_MAX;
                if (inner != UINT32_MAX) {
                    b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
                    u32 back = state->currentPanel;
                    Prog__UsePanel(state, inner);
                    state->zoom = Prog_ZoomStepped(state->zoom, up);
                    state->revealFocus = true;
                    Prog__UsePanel(state, back);
                    break;
                }
                if (state->previewImage) {
                    Prog__ScaleImage(state, command->kind == Prog_CommandKind_InspectorIncreaseContentsSize);
                    break;
                }
                u32 size = state->inspectorFontSize ? state->inspectorFontSize : Prog_InspectorFontSize;
                b32 up = command->kind == Prog_CommandKind_InspectorIncreaseContentsSize;
                state->inspectorFontSize = up ? Min(size + 1, (u32)Prog_InspectorFontMax) : Max(size - 1, (u32)Prog_InspectorFontMin);
            } break;
            case Prog_CommandKind_LanguageCreate: {
                // Named after the language shown, as its own; an existing file of that name is opened as it is.
                if (!state->configDirectory.length) break;
                Arena *frame = &state->frameArena;
                String shown = StrMake(state->language.text, state->language.length);
                // A custom language chosen is opened again, its file made anew if it has gone.
                String name = Prog_LanguageIsCustom(shown) ? shown : StrFormat(frame, "%S (custom)", shown.length ? shown : NoTr("English"));
                String path = Prog_JoinPath(frame, state->configDirectory, StrFormat(frame, "%S.lang", name)), existing = {0};
                if (!P_ReadFile(frame, path, &existing)) P_WriteFile(frame, path, Prog_LanguageTemplate(frame, name));
                Prog_ListLanguages(state);
                Prog_SetOptionText(state, Prog_Option_Language, name);
                // The file selected in its folder in a new tab, to open in the editor of one's choice, as no program opens .lang files yet.
                String file = StrFormat(frame, "%S.lang", name);
                Prog_OpenTab(state, state->configDirectory, state->activeTab + 1, true);
                ArenaClear(&state->pickArena);
                state->pickNames = (ArrayStr){0};
                ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, file));
                Prog_Notify(state, Prog_NoticeKind_Info, S("language.created"), Tr("Custom language ready"),
                            StrFormat(frame, TrF("Open %S in a text editor and write the translations; each save shows at once."), file));
            } break;
            case Prog_CommandKind_OpenSettings: {
                // A first open writes every setting there is, commented out at its default.
                if (!state->configDirectory.length) break;
                String path = Prog_JoinPath(&state->frameArena, state->configDirectory, S("Settings.conf"));
                String existing = {0};
                if (!P_ReadFile(&state->frameArena, path, &existing)) P_WriteFile(&state->frameArena, path, Prog_SettingsTemplate(&state->frameArena, state));
                P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->kind = Prog_JobKind_Open;
                input->generation = state->generation;
                input->path = StrCopy(&job->arena, path);
                job->input = input;
                P_JobSubmit(job);
            } break;
            case Prog_CommandKind_Undo: if (!state->renaming) Prog_UndoLast(state); break;
            case Prog_CommandKind_Redo: if (!state->renaming) Prog_RedoLast(state); break;
            case Prog_CommandKind_BookmarksToggle: Prog_ToggleBookmark(state, state->directory.path); break;
            case Prog_CommandKind_FolderViewToggle: Prog_ToggleFolderView(state); break;
            // A folder kept by one above it starts as one kept by none.
            case Prog_CommandKind_FolderViewCycle: {
                if (!state->directory.path.length) break;
                Prog_ViewSettings kept;
                Prog_ViewScope scope = Prog_FolderViewScope(state, state->directory.path, &kept, NULL);
                Prog_SetFolderViewScope(state, scope == Prog_ViewScope_Folder ? Prog_ViewScope_Tree : scope == Prog_ViewScope_Tree ? Prog_ViewScope_None : Prog_ViewScope_Folder);
            } break;
            case Prog_CommandKind_FolderViewScope: if (command->row < Prog_ViewScope_Inherited) Prog_SetFolderViewScope(state, (Prog_ViewScope)command->row); break;
            case Prog_CommandKind_FolderViewsClear: Prog_ClearFolderViews(state); break;
            case Prog_CommandKind_BookmarksClear: {
                Prog__SetList(&state->bookmarkArena, &state->bookmarks, NULL, 0);
                Prog__SaveList(state, Prog_BookmarksFile, state->bookmarks);
            } break;
            case Prog_CommandKind_RecentsClear: {
                Prog__SetRecents(state, NULL, NULL, 0);
                Prog__SaveList(state, Prog_RecentsFile, state->recents);
            } break;
            case Prog_CommandKind_SidebarOpen:
            case Prog_CommandKind_SidebarOpenInTab: {
                String path = Prog__SidebarPath(state, (Prog_Group)command->row, command->target);
                if (!path.length) break;
                if (command->kind == Prog_CommandKind_SidebarOpenInTab) Prog_OpenTab(state, path, state->activeTab + 1, false);
                else if (!StrIsEqual(path, state->directory.path)) Prog_RequestDirectory(state, path, true, 0);
            } break;
            case Prog_CommandKind_SidebarTreeToggle: Prog_SidebarTreeToggle(state, (u32)command->row); break;
            case Prog_CommandKind_SidebarMenu:
            case Prog_CommandKind_MillerMenu: {
                // A Miller column's item, or a sidebar place: the menu of the item itself, acting on it rather than on the list's selection.
                b32 miller = command->kind == Prog_CommandKind_MillerMenu;
                u64 places = state->drives.header.count + state->shares.header.count;
                if (!miller && command->row == Prog_Group_Storage && command->target >= places) {
                    command->kind = Prog_CommandKind_ServerMenu;
                    command->row = command->target - places;
                    if (command->at.x == 0 && command->at.y == 0) command->at = state->ui.mouse;
                    Prog__OpenProgramMenu(state, command);
                    break;
                }
                const Prog_MillerColumn *column = miller && state->millerColumns && command->target < Prog_MillerSlots ? &state->millerColumns->v[command->target] : NULL;
                String path = !miller ? Prog__SidebarPath(state, (Prog_Group)command->row, command->target)
                            : column && command->row < column->count ? Prog_JoinPath(&state->frameArena, column->path, column->items[command->row].file.name) : (String){0};
                b32 file = column && command->row < column->count && column->items[command->row].file.kind != P_FileKind_Directory;
                if (!path.length) break;
                Prog_CloseMenu(state);
                state->menuTarget = StrCopy(&state->menuArena, path);
                state->menuMiller = (b8)miller;
                b32 renamable = !miller && Prog__SidebarRenamable((Prog_Group)command->row, path) && !Prog__PinnedRow(state, (Prog_Group)command->row, command->target);
                state->menuSidebar = renamable ? (u32)command->row + 1 : 0;
                state->menuSidebarIndex = command->target;
                String folder = {0}, name = {0};
                if (!Prog__PathMenuArgs(path, &folder, &name)) {
                    Prog_CloseMenu(state);
                    break;
                }
                state->menuOpen = P_ContextMenuOpen(&state->menuArena, folder, &name, 1, &state->menu);
                Prog__TranslateOwnItems(state);
                if (!state->menuOpen) {
                    Prog_CloseMenu(state);
                    break;
                }
                Prog__MenuDropRepeats(state);
                // The bin's menu starts with emptying it, while it holds anything.
                if (P_IsTrashFolder(path) && P_TrashHasItems()) {
                    Prog__MenuPrepend(state, (P_MenuItem){ .label = StrFormat(&state->menuArena, TrF("Empty %S"), Prog_PathName(state, path)), .action = P_MenuAction_EmptyTrash }, path);
                }
                Prog__MenuAddGroups(state, !file && !StrIsEqual(path, Prog_ThisPC) && !P_IsTrashFolder(path));
                // Lantern's own cut, copy, duplicate and delete act on the list's selection, so for a sidebar folder they are shown disabled,
                // and its rename, which edits its row, is left out where it does not rename; a Miller column's item is renamed in its folder's list.
                // That is done before the pins order the menu, whose items a pin's toggle orders again, so that it keeps them.
                for (u32 i = 0; i < state->menu.count; ++i) {
                    P_MenuItem *item = &state->menu.items[i];
                    if (StrIsEqual(item->verb, S("rename")) && !miller && !renamable) item->label = (String){0};
                    b32 selection = StrIsEqual(item->verb, S("cut")) || StrIsEqual(item->verb, S("copy")) || StrIsEqual(item->verb, S("delete")) ||
                                    item->action == P_MenuAction_Cut || item->action == P_MenuAction_Copy || item->action == P_MenuAction_Duplicate ||
                                    item->action == P_MenuAction_Trash || item->action == P_MenuAction_Delete;
                    if (selection) item->disabled = true;
                }
                Prog__ApplyMenuPins(state);
                state->menuAt = command->at.x != 0 || command->at.y != 0 ? command->at : state->ui.mouse;
                state->menuFlips = true;
                state->menuAbove = command->above > 0 ? command->above : state->menuAt.y;
                state->menuQuick = false;
                state->menuHighlight = UINT32_MAX;
                Prog__MenuMove(state, 1);
            } break;
            case Prog_CommandKind_ToggleGroup: {
                // While the filter shows every group, a fold lasts until it is cleared.
                if (state->sidebarFilter.length) {
                    if (command->row < 32) state->groupsFilterFolded ^= 1u << command->row;
                    break;
                }
                if (command->row < Prog_Group_Count) state->groupToggled[command->row] = !state->groupToggled[command->row];
                else Prog_UserGroupFold(state, (u32)(command->row - Prog_Group_Count));
            } break;
            case Prog_CommandKind_RemoveBookmark: {
                if (command->row < state->bookmarks.header.count) Prog_ToggleBookmark(state, state->bookmarks.v[command->row]);
            } break;
            case Prog_CommandKind_OpenFocused: if (state->hasFocus) Prog_OpenRow(state, state->focusedRow); break;
            case Prog_CommandKind_Refresh: {
                Prog_Reload(state);
            } break;
            case Prog_CommandKind_Back: {
                Prog_GoBack(state);
            } break;
            case Prog_CommandKind_Forward: {
                if (state->historyAt + 1 < state->history.header.count) Prog_RequestDirectory(state, state->history.v[state->historyAt + 1], false, state->historyAt + 1);
            } break;
            case Prog_CommandKind_Up: {
                String up = Prog_UpPath(state->directory.path);
                if (up.length) Prog__PassToDirectory(state, up);
            } break;
            case Prog_CommandKind_SortByName:
            case Prog_CommandKind_SortBySize:
            case Prog_CommandKind_SortByDateCreated:
            case Prog_CommandKind_SortByDateModified:
            case Prog_CommandKind_SortByDateAccessed:
            case Prog_CommandKind_SortByItemCount:
            case Prog_CommandKind_SortByType:
            case Prog_CommandKind_SortByDateDeleted:
            case Prog_CommandKind_SortByOriginalLocation:
            case Prog_CommandKind_SortByFreeSpace:
            case Prog_CommandKind_SortByPercentFull:
            case Prog_CommandKind_SortByFileSystem: {
                local_persist const Prog_Sort sorts[] = { Prog_Sort_Name, Prog_Sort_Size, Prog_Sort_Created, Prog_Sort_Modified, Prog_Sort_Accessed, Prog_Sort_Items, Prog_Sort_Type,
                                                          Prog_Sort_Deleted, Prog_Sort_Original, Prog_Sort_FreeSpace, Prog_Sort_PercentFull, Prog_Sort_FileSystem };
                static_assert(Prog_CommandKind_SortByFileSystem - Prog_CommandKind_SortByName + 1 == CArrayCount(sorts), "a sort for every Sort By command");
                command->row = (u64)sorts[command->kind - Prog_CommandKind_SortByName];
            }
                [[fallthrough]];
            case Prog_CommandKind_Sort: {
                // A new sort starts with the biggest and newest first, names and types from A; the same sort again turns it around.
                if (command->row < Prog_Sort_Count) {
                    b32 alphabetic = Prog_SortByText(command->row);
                    state->descending = state->sort == command->row ? !state->descending : !alphabetic;
                    state->sort = (u8)command->row;
                    Prog_Reload(state);
                }
            } break;
            case Prog_CommandKind_ToggleRecents: Prog_SetOption(state, Prog_Option_ShowRecents, !state->showRecents); break;
            case Prog_CommandKind_IncreaseFontSize: Prog_SetOption(state, Prog_Option_FontSize, Prog_OptionValue(state, Prog_Option_FontSize) + 1); break;
            case Prog_CommandKind_DecreaseFontSize: Prog_SetOption(state, Prog_Option_FontSize, Prog_OptionValue(state, Prog_Option_FontSize) - 1); break;
            case Prog_CommandKind_ResetFontSize: Prog_SetOption(state, Prog_Option_FontSize, (i32)Prog_FontPixels); break;
            case Prog_CommandKind_IncreaseSpacing: Prog_SetOption(state, Prog_Option_Spacing, Prog_OptionValue(state, Prog_Option_Spacing) + 1); break;
            case Prog_CommandKind_DecreaseSpacing: Prog_SetOption(state, Prog_Option_Spacing, Prog_OptionValue(state, Prog_Option_Spacing) - 1); break;
            case Prog_CommandKind_ToggleFileExtension: Prog_SetOption(state, Prog_Option_ShowFileExtension, state->hideExtensions); break;
            case Prog_CommandKind_ToggleSystemFiles: if (Prog_CommandApplies(Prog_CommandKind_ToggleSystemFiles)) Prog_SetOption(state, Prog_Option_ShowSystemFiles, !state->showSystem); break;
            case Prog_CommandKind_ToggleSortRecents: Prog_SetOption(state, Prog_Option_SortRecents, !state->sortRecents); break;
            case Prog_CommandKind_CycleFolderSort: {
                state->folderSort = (u8)((state->folderSort + 1) % Prog_FolderSort_Count);
                Prog_Reload(state);
            } break;
            case Prog_CommandKind_NavigatePrefix:
            case Prog_CommandKind_PanelHeaderDirInTab: {
                String target = Prog__CrumbTarget(state, command->row);
                if (!target.length) break;
                if (command->kind == Prog_CommandKind_PanelHeaderDirInTab) Prog_OpenTab(state, StrCopy(&state->frameArena, target), state->activeTab + 1, false);
                else if (!StrIsEqual(target, state->directory.path)) Prog__PassToDirectory(state, target);
            } break;
            case Prog_CommandKind_PathOpenInWindow:
            case Prog_CommandKind_PathOpenInRightSplit:
            case Prog_CommandKind_PathOpenInBottomSplit: {
                String target = StrCopy(&state->frameArena, Prog__CrumbTarget(state, command->row));
                if (!target.length) break;
                if (command->kind == Prog_CommandKind_PathOpenInWindow) {
                    P_FileError error = Prog_OpenWindow(state, target, (String){0});
                    if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
                } else {
                    Prog_SplitPanel(state, state->activePanel, command->kind == Prog_CommandKind_PathOpenInRightSplit ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical, false, target);
                }
            } break;
            case Prog_CommandKind_PathCopy: {
                String target = Prog__CrumbTarget(state, command->row);
                if (!target.length || StrIsEqual(target, Prog_ThisPC)) break;
                PlatformClipboardSetText(P_NativePath(&state->frameArena, target));
                state->pathFlashTime = PlatformNowMicroseconds();
            } break;
            case Prog_CommandKind_ToggleCompactPath: Prog_SetOption(state, Prog_Option_ShortenedPaths, state->fullPaths ? 1 : 0); break;
            case Prog_CommandKind_ToggleBreadcrumbs: Prog_SetOption(state, Prog_Option_Breadcrumbs, state->noTrail ? 1 : 0); break;
            case Prog_CommandKind_ToggleHidden: {
                state->showHidden = !state->showHidden;
                Prog_Reload(state);
            } break;
            case Prog_CommandKind_MarqueeStart: {
                state->marqueeAdds = command->mods & (KeyMod_Control | KeyMod_Shift);
                for (u64 i = 0; i < state->directory.count; ++i) state->directory.entries[i].marqueeBase = state->directory.entries[i].selected;
            } break;
            case Prog_CommandKind_MarqueeSelect: {
                if (state->loading) break;
                b32 toggles = (state->marqueeAdds & KeyMod_Control) != 0;
                for (u64 i = 0; i < state->directory.count; ++i) {
                    Prog_Entry *entry = &state->directory.entries[i];
                    entry->selected = state->marqueeAdds && entry->marqueeBase;
                }
                // Items whose box the selection box touches, found from the grid of the last layout.
                R_Rect box = state->marqueeBox, item = state->gridItem;
                UI_Vec2 pitch = state->gridPitch;
                u64 columns = Max(state->gridColumns, (u64)1), first = UINT64_MAX, last = 0;
                // A grouped list's groups each start their lines under their heading; one without groups is a single group without one.
                Prog_ListGroup whole = { .count = state->viewCount };
                const Prog_ListGroup *groups = state->groupCount ? state->groups : &whole;
                for (u32 g = 0; pitch.x > 0 && pitch.y > 0 && g < Max(state->groupCount, 1u); ++g) {
                    const Prog_ListGroup *group = &groups[g];
                    f32 below = state->groupCount ? group->top + state->groupHeading : 0;
                    u64 lines = (group->count + columns - 1) / columns;
                    if (!lines) continue;
                    u64 line0 = (u64)MaxF32(0, floorf((box.y0 - below - item.y1) / pitch.y)), line1 = Min(lines - 1, (u64)MaxF32(0, floorf((box.y1 - below - item.y0) / pitch.y)) + 1);
                    for (u64 line = line0; line <= line1 && line < lines; ++line) {
                        for (u64 column = 0; column < columns; ++column) {
                            u64 at = group->start + line * columns + column;
                            if (at >= group->start + group->count) break;
                            f32 x = (f32)column * pitch.x, y = below + (f32)line * pitch.y;
                            if (!(item.x0 + x < box.x1 && box.x0 < item.x1 + x && item.y0 + y < box.y1 && box.y0 < item.y1 + y)) continue;
                            Prog_Entry *entry = &state->directory.entries[state->view[at]];
                            entry->selected = toggles ? !entry->marqueeBase : true;
                            first = Min(first, at);
                            last = Max(last, at);
                        }
                    }
                }
                state->selectedCount = 0;
                for (u64 i = 0; i < state->directory.count; ++i) state->selectedCount += state->directory.entries[i].selected != 0;
                // Focus follows the moving corner; the corner the box began at becomes the anchor for Shift.
                if (first != UINT64_MAX) {
                    b32 down = command->pressCount != 0;
                    state->focusedRow = state->view[down ? last : first];
                    state->anchorRow = state->view[down ? first : last];
                    state->hasFocus = state->hasAnchor = true;
                }
            } break;
            case Prog_CommandKind_SplitRight:
            case Prog_CommandKind_SplitBottom: {
                // The new panel's tab opens where a new tab would.
                String path = Prog_NewTabPath(state, &state->frameArena, Prog_TabPath(state, state->activeTab));
                Prog_SplitPanel(state, state->activePanel, command->kind == Prog_CommandKind_SplitRight ? Prog_SplitKind_Horizontal : Prog_SplitKind_Vertical, false, path);
            } break;
            case Prog_CommandKind_PanelEvenSiblings: Prog_EvenPanels(state, false); break;
            case Prog_CommandKind_PanelEvenAll: Prog_EvenPanels(state, true); break;
            case Prog_CommandKind_PanelSwap: Prog_SwapPanels(state); break;
            // A step a press: the sidebar by 24 pixels, a split or the inspector by a twentieth.
            case Prog_CommandKind_QuickAccessIncreaseViewport:
            case Prog_CommandKind_QuickAccessDecreaseViewport: {
                f32 step = command->kind == Prog_CommandKind_QuickAccessIncreaseViewport ? 24.0f : -24.0f;
                state->sidebarWidth = UI__Clamp((state->sidebarWidth > 0 ? state->sidebarWidth : Prog_SidebarDefault) + step, Prog_SidebarMin, Prog_SidebarMax);
            } break;
            case Prog_CommandKind_PanelIncreaseViewport:
            case Prog_CommandKind_PanelDecreaseViewport: {
                const Prog_Panel *panel = &state->panels[state->activePanel];
                u32 leaf = Prog__SplitOf(state, panel->inspectorOf ? panel->inspectorOf : panel->id), parent = Prog__SplitParent(state, leaf);
                if (parent == UINT32_MAX) break;
                Prog_Split *split = &state->splits[parent];
                f32 step = (command->kind == Prog_CommandKind_PanelIncreaseViewport) == (split->first == leaf) ? 0.05f : -0.05f;
                split->ratio = UI__Clamp((split->ratio > 0 ? split->ratio : 0.5f) + step, 0.1f, 0.9f);
            } break;
            case Prog_CommandKind_PanelInspectorIncreaseViewport:
            case Prog_CommandKind_PanelInspectorDecreaseViewport: {
                f32 step = command->kind == Prog_CommandKind_PanelInspectorIncreaseViewport ? 0.05f : -0.05f;
                state->inspectorShare = UI__Clamp((state->inspectorShare > 0 ? state->inspectorShare : 0.5f) + step, 0.2f, 0.8f);
            } break;
            case Prog_CommandKind_PanelResetLayout: Prog_KeepOnePanel(state, true); break;
            case Prog_CommandKind_ToggleHideUI: state->uiHidden = !state->uiHidden; break;
            case Prog_CommandKind_TogglePanelZoom: {
                // The panel the keyboard is in, or the one whose inspector it is in.
                u64 owner = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
                state->zoomedPanel = state->zoomedPanel ? 0 : owner;
            } break;
            case Prog_CommandKind_TabDrop: Prog_DropTab(state, state->tabDropped); break;
            case Prog_CommandKind_PanelSelectNext:
            case Prog_CommandKind_PanelSelectPrev: {
                u64 order[Prog_MaxPanels];
                u32 count = Prog__PanelsInOrder(state, 0, order, 0), at = 0;
                if (count < 2) break;
                for (u32 i = 0; i < count; ++i) if (order[i] == state->panels[state->activePanel].id) at = i;
                at = command->kind == Prog_CommandKind_PanelSelectNext ? (at + 1) % count : (at + count - 1) % count;
                u32 index = Prog_PanelIndex(state, order[at]);
                if (index != UINT32_MAX) Prog__ActivatePanel(state, index);
            } break;
            case Prog_CommandKind_PanelHover: break;
            case Prog_CommandKind_PanelLeft: Prog_FocusPanelToward(state, -1, 0); break;
            case Prog_CommandKind_PanelRight: Prog_FocusPanelToward(state, 1, 0); break;
            case Prog_CommandKind_PanelUp: Prog_FocusPanelToward(state, 0, -1); break;
            case Prog_CommandKind_PanelDown: Prog_FocusPanelToward(state, 0, 1); break;
            case Prog_CommandKind_ResizeSidebar: state->sidebarWidth = UI__Clamp((f32)command->target / 1000.0f, Prog_SidebarMin, Prog_SidebarMax); break;
            case Prog_CommandKind_ResizeSplit: {
                if (command->row < Prog_MaxSplits) state->splits[command->row].ratio = UI__Clamp((f32)command->target / 1e6f, 0.1f, 0.9f);
            } break;
            case Prog_CommandKind_ZoomIn:
            case Prog_CommandKind_ZoomOut: {
                u32 zoom = Prog_ZoomStepped(state->zoom, command->kind == Prog_CommandKind_ZoomIn);
                if (zoom != state->zoom) { state->zoom = zoom; state->revealFocus = true; }
            } break;
            case Prog_CommandKind_ViewDetails: state->zoom = 0; state->revealFocus = true; break;
            case Prog_CommandKind_ZoomSet: if (command->row <= Prog_ZoomMax) { state->zoom = (u32)command->row; state->revealFocus = true; } break;
            case Prog_CommandKind_ViewList: state->zoom = Prog_ZoomList; state->revealFocus = true; break;
            case Prog_CommandKind_ViewColumns: state->zoom = Prog_ZoomColumns; state->revealFocus = true; break;
            case Prog_CommandKind_ViewMediumIcons: state->zoom = Prog_ZoomIcons; state->revealFocus = true; break;
            case Prog_CommandKind_ViewLargeIcons: state->zoom = Prog_ZoomLarge; state->revealFocus = true; break;
            case Prog_CommandKind_ViewXLIcons: state->zoom = Prog_ZoomXL; state->revealFocus = true; break;
            case Prog_CommandKind_ToggleMillerColumns: state->miller = !state->miller; state->revealFocus = true; break;
            case Prog_CommandKind_ToggleTreeView: {
                // Turned off, it folds everything, which turning it on again starts from.
                state->tree = !state->tree;
                if (!state->tree) Prog__SetList(&state->treeArena, &state->treeOpen, NULL, 0), Prog__SetList(&state->treeAllArena, &state->treeAll, NULL, 0);
                state->revealFocus = true;
                Prog_Reload(state);
            } break;
            case Prog_CommandKind_OpenInTree:
            case Prog_CommandKind_CloseInTree:
            case Prog_CommandKind_OpenAllInTree:
            case Prog_CommandKind_CloseAllInTree: Prog_TreeCommand(state, (Prog_CommandKind)command->kind); break;
            case Prog_CommandKind_TreeToggle: {
                if (state->loading || command->row >= state->directory.count || state->directory.entries[command->row].file.kind != P_FileKind_Directory) break;
                Prog_TreeToggle(state, state->directory.entries[command->row].file.name);
            } break;
            case Prog_CommandKind_GroupByNone: case Prog_CommandKind_GroupByType: case Prog_CommandKind_GroupByDateModified: case Prog_CommandKind_GroupBySize:
            case Prog_CommandKind_GroupByName: case Prog_CommandKind_GroupByDateCreated: case Prog_CommandKind_GroupByDateAccessed: case Prog_CommandKind_GroupByItemCount:
            case Prog_CommandKind_GroupByDateDeleted: case Prog_CommandKind_GroupByOriginalLocation: case Prog_CommandKind_GroupByFreeSpace:
            case Prog_CommandKind_GroupByFileSystem: case Prog_CommandKind_GroupByPercentFull: case Prog_CommandKind_GroupByVolumeUsage:
            case Prog_CommandKind_GroupByFolderUsage: {
                // Those of the bin and This PC only there, whatever hotkey asks.
                if (!Prog_CommandAvailable(state, (Prog_CommandKind)command->kind)) break;
                // Another grouping starts with every group shown.
                state->groupBy = (u8)Prog_GroupingOf((Prog_CommandKind)command->kind);
                Prog__SetList(&state->groupArena, &state->groupsFolded, NULL, 0);
                Prog_ApplyFilter(state, false);
                state->revealFocus = true;
            } break;
            case Prog_CommandKind_GroupCollapseAll:
            case Prog_CommandKind_GroupExpandAll: {
                if (state->loading || !state->groupCount) break;
                Scratch scratch = GetScratch();
                String *labels = ArenaPushArray(scratch.arena, state->groupCount, String);
                for (u32 g = 0; g < state->groupCount; ++g) labels[g] = state->groups[g].label;
                Prog__SetList(&state->groupArena, &state->groupsFolded, labels, command->kind == Prog_CommandKind_GroupCollapseAll ? state->groupCount : 0);
                ReleaseScratch(scratch);
                Prog_ApplyFilter(state, false);
                state->revealFocus = true;
            } break;
            case Prog_CommandKind_GroupToggle: if (!state->loading && command->row < state->groupCount) Prog_GroupToggle(state, (u32)command->row); break;
            case Prog_CommandKind_GroupFoldSettle: {
                state->groupEaseStart = 0;
                Prog_ApplyFilter(state, false);
            } break;
            case Prog_CommandKind_LayoutsSave: {
                Prog_CloseMenu(state);
                state->paletteOpen = false;
                state->layoutSaving = true;
                state->layoutName = (Prog_TextEdit){0};
            } break;
            case Prog_CommandKind_LayoutsLoad: {
                Prog_CloseMenu(state);
                state->paletteOpen = true;
                state->paletteMode = Prog_PaletteMode_Layouts;
                state->palette = (Prog_TextEdit){0};
                state->paletteHighlight = 0;
                state->paletteWheeled = false;
                state->paletteWheelRows = 0;
            } break;
            case Prog_CommandKind_ConnectToServer: Prog_AskServer(state); break;
            case Prog_CommandKind_ServerHost: Prog_ConnectSshHost(state, command->row); break;
            case Prog_CommandKind_ServerOpen:
            case Prog_CommandKind_ServerOpenInTab:
            case Prog_CommandKind_ServerCopyAddress:
            case Prog_CommandKind_ServerEdit:
            case Prog_CommandKind_ServerDisconnect:
            case Prog_CommandKind_ServerRemove: {
                Prog_Server *server = Prog_SavedServer(state, command->row);
                if (!server) break;
                String path = StrCopy(&state->frameArena, Prog_ServerPath(state, server));
                if (command->kind == Prog_CommandKind_ServerOpen) Prog_RequestDirectory(state, path, true, 0);
                else if (command->kind == Prog_CommandKind_ServerOpenInTab) Prog_OpenTab(state, path, state->activeTab + 1, true);
                else if (command->kind == Prog_CommandKind_ServerEdit) Prog_EditServer(state, server);
                else if (command->kind == Prog_CommandKind_ServerDisconnect) Prog_DisconnectServer(state, server);
                else if (command->kind == Prog_CommandKind_ServerRemove) Prog_RemoveServer(state, server);
                else PlatformClipboardSetText(Prog_PercentEncoded(&state->frameArena, StrFormat(&state->frameArena, "%S%S", server->root, server->folder)));
            } break;
            case Prog_CommandKind_ServerConnectNow: {
                Prog_Server *server = Prog_ServerOf(state, state->directory.path);
                if (!server) break;
                // What it wants to know is asked now, rather than first found out again.
                server->asks = true;
                if (server->waiting && server->reply.need != P_ServerNeed_None) Prog__ServerAskUser(state, server);
                else Prog__ServerConnect(state, server, true);
            } break;
            case Prog_CommandKind_ServerAnswer: Prog__ServerAnswer(state, (u32)command->row); break;
            case Prog_CommandKind_ServerField: {
                if (!command->target || command->target > CArrayCount(state->serverFields)) break;
                if (state->serverField == Prog_ServerField_Address && command->target - 1 != Prog_ServerField_Address) Prog__ServerSpread(state);
                state->serverField = (u32)command->target - 1;
                Prog_TextEdit *field = &state->serverFields[state->serverField];
                b32 secret = state->serverField == Prog_ServerField_Password;
                u32 at = (u32)command->row;
                // The dots of a password stand three bytes each for a character of it.
                if (secret) {
                    u32 characters = at / 3;
                    for (at = 0; at < field->length && (characters || (field->text[at] & 0xC0) == 0x80); ++at) if ((field->text[at] & 0xC0) != 0x80) --characters;
                }
                Prog__EditClick(field, at, command->mods, secret && command->pressCount == 2 ? 3 : command->pressCount);
            } break;
            case Prog_CommandKind_ServerRemember: state->serverRemember = !state->serverRemember; break;
            case Prog_CommandKind_ServerPickKey: Prog_PickServerKey(state); break;
            case Prog_CommandKind_OpenedAnswer: Prog_AnswerOpened(state, (u32)command->row); break;
            case Prog_CommandKind_QuitAnswer: Prog_AnswerQuit(state, command->row != 0); break;
            case Prog_CommandKind_InspectorDownload:
                if (!state->previewOffered || state->previewJob) break;
                Prog__SubmitPreviewJob(state, state->previewPath, false, false, state->hexSize, false, false, true);
                break;
            case Prog_CommandKind_SetupOpen: Prog__OpenSetup(state); break;
            case Prog_CommandKind_SetupToggle: {
                if (command->row == 0) state->setupDesktop = !state->setupDesktop;
                if (command->row == 1) state->setupOnPath = !state->setupOnPath;
                if (command->row == 2) state->setupDefault = !state->setupDefault;
                if (command->row == 3) state->setupMenu = !state->setupMenu;
            } break;
            case Prog_CommandKind_SetupInstall:
            case Prog_CommandKind_SetupUninstall: {
                b32 install = command->kind == Prog_CommandKind_SetupInstall;
                // The right-click entries are written in the language shown.
                P_MenuLabels labels = { Tr("Show in Lantern"), Tr("Open in Lantern"), Tr("Open Lantern here") };
                P_FileError error = install ? P_InstallApply(&state->frameArena, state->setupDesktop, state->setupOnPath, state->setupDefault, state->setupMenu, labels)
                                            : P_Uninstall(&state->frameArena);
                if (error.code) {
                    Prog_Notify(state, Prog_NoticeKind_Error, install ? S("install.failed") : S("uninstall.failed"), install ? Tr("Install failed") : Tr("Uninstall failed"), error.message);
                } else if (install && P_WinEKeyWaits()) {
                    Prog_NotifyWinEKey(state);
                }
                Prog__ReadSetup(state);
            } break;
            case Prog_CommandKind_SetupBack: state->setupOpen = false; break;
            case Prog_CommandKind_SetupHomepage: {
                P_FileError error = P_OpenUrl(&state->frameArena, S(Prog_RepositoryUrl));
                if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("setup.homepage"), Tr("Couldn't open the page"), error.message);
            } break;
            case Prog_CommandKind_ExplorerOpen: {
                // A folder inside an archive opens the archive's folder, and This PC the system's own start.
                String folder = state->directory.path, archive = {0}, inner = {0};
                if (state->directory.archive && Prog_ArchiveSplit(folder, &archive, &inner)) folder = Prog_ParentPath(archive);
                if (StrIsEqual(folder, Prog_ThisPC)) folder = (String){0};
                P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->panel = Prog__PanelId(state);
                input->kind = Prog_JobKind_Open;
                input->explorer = true;
                input->path = StrCopy(&job->arena, folder);
                job->input = input;
                P_JobSubmit(job);
            } break;
            case Prog_CommandKind_LayoutSaveButton: Prog__LayoutSaveButton(state, (u32)command->row); break;
            case Prog_CommandKind_ArchivePasswordButton: {
                if (!state->passwordArchive.length) break;
                if (command->row == 1) {
                    state->passwordDismissed = MapHashBytes(state->passwordArchive.value, state->passwordArchive.length);
                    Prog_ClosePassword(state);
                    break;
                }
                if (state->passwordTrying || !state->password.length) break;
                P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
                Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
                input->kind = Prog_JobKind_ArchivePassword;
                input->path = StrCopy(&job->arena, state->passwordArchive);
                input->name = StrCopy(&job->arena, Prog_EditText(&state->password));
                job->input = input;
                P_JobSubmit(job);
                state->passwordTrying = true;
                state->passwordWrong = false;
            } break;
            case Prog_CommandKind_LayoutDelete: {
                u32 matches[Prog_MaxLayouts];
                u32 count = Prog_LayoutMatches(state, matches);
                if (command->row < count) Prog__LayoutAsk(state, Prog_LayoutAsk_Delete, state->layoutNames.v[matches[command->row]]);
            } break;
            case Prog_CommandKind_LayoutAnswer: Prog__LayoutAnswer(state, command->row != 0); break;
            case Prog_CommandKind_FontPickerOpen: Prog__OpenFontPicker(state, (Prog_Option)command->row); break;
            case Prog_CommandKind_ColorPickerOpen: Prog__OpenColorPicker(state, (Prog_Option)command->row); break;
            case Prog_CommandKind_ColorPickerSet: if (state->colorPicking) Prog_PickColor(state, (u32)command->row, (f32)((f64)command->target / 1e6)); break;
            case Prog_CommandKind_ColorPickerClose: Prog_CloseColorPicker(state); break;
            case Prog_CommandKind_GitBranchesOpen: Prog_ToggleBranches(state); break;
            case Prog_CommandKind_GitPull: Prog_GitPull(state); break;
            case Prog_CommandKind_NoticeMute: {
                // Its kind joins the muted ones, and every notice of that kind goes.
                String key = {0};
                for (u32 i = 0; i < state->noticeCount; ++i) {
                    if (state->notices[i].id == command->row) key = StrCopy(&state->frameArena, StrMake((const char *)state->notices[i].key, state->notices[i].keyLength));
                }
                if (!key.length) break;
                u64 count = state->mutedNotices.header.count;
                String *names = ArenaPushArray(&state->frameArena, count + 1, String);
                b32 known = false;
                for (u64 i = 0; i < count; ++i) known |= StrIsEqual(names[i] = state->mutedNotices.v[i], key);
                if (!known) names[count++] = key;
                Prog__SetList(&state->mutedArena, &state->mutedNotices, names, count);
                Prog__SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
                for (u32 i = 0; i < state->noticeCount;) {
                    if (!StrIsEqual(StrMake((const char *)state->notices[i].key, state->notices[i].keyLength), key)) {
                        ++i;
                        continue;
                    }
                    MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
                    --state->noticeCount;
                }
            } break;
            case Prog_CommandKind_NoticesUnmuteAll: {
                Prog__SetList(&state->mutedArena, &state->mutedNotices, NULL, 0);
                Prog__SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
                state->mutedOpen = false;
            } break;
            case Prog_CommandKind_MutedNoticesOpen: state->mutedOpen = !state->mutedOpen && state->mutedNotices.header.count; break;
            case Prog_CommandKind_NoticeUnmute: {
                u64 count = state->mutedNotices.header.count;
                if (command->row >= count) break;
                String *names = ArenaPushArray(&state->frameArena, count, String);
                u64 kept = 0;
                for (u64 i = 0; i < count; ++i) if (i != command->row) names[kept++] = state->mutedNotices.v[i];
                Prog__SetList(&state->mutedArena, &state->mutedNotices, names, kept);
                Prog__SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
                // The last one shown again closes it.
                if (!kept) state->mutedOpen = false;
            } break;
            case Prog_CommandKind_CheckForUpdates: Prog_CheckForUpdates(state, true); break;
            case Prog_CommandKind_PlaceHiddenToggle: Prog_TogglePlaceHidden(state, command->row); break;
            case Prog_CommandKind_PlaceMove: Prog_MovePlace(state, command->row, command->target); break;
            case Prog_CommandKind_PlacesShowHidden: state->placesShowHidden = !state->placesShowHidden; break;
            case Prog_CommandKind_PlacesRestore: Prog_RestorePlaces(state); break;
            case Prog_CommandKind_GroupMove: if (command->row < Prog_SidebarGroupCount(state)) Prog_MoveGroup(state, (u32)command->row, (u32)command->target); break;
            case Prog_CommandKind_GroupNew: {
                // Made at once, with its name in its title to be typed over, as a new folder's is; the sidebar shows to hold it.
                if (state->userGroupCount >= Prog_MaxUserGroups) break;
                Prog_UserGroupNew(state, Prog__NewGroupName(state));
                state->sidebarHidden = state->uiHidden = state->sidebarFiltering = false;
                state->sidebarFilter = (Prog_TextEdit){0};
                u32 group = state->userGroupCount - 1;
                Prog__BeginSidebarName(state, 1, group, 0, state->userGroups[group].name, (String){0});
            } break;
            case Prog_CommandKind_GroupRename: {
                if (command->row < Prog_Group_Count || command->row - Prog_Group_Count >= state->userGroupCount) break;
                u32 group = (u32)(command->row - Prog_Group_Count);
                Prog__BeginSidebarName(state, 1, group, 0, state->userGroups[group].name, (String){0});
            } break;
            case Prog_CommandKind_SidebarRename: {
                String path = Prog__SidebarPath(state, (Prog_Group)command->row, command->target);
                if (Prog__SidebarRenamable((Prog_Group)command->row, path) && !Prog__PinnedRow(state, (Prog_Group)command->row, command->target)) Prog__BeginSidebarName(state, 2, (u32)command->row, command->target, Prog__FolderName(path), path);
            } break;
            case Prog_CommandKind_GroupDelete: if (command->row >= Prog_Group_Count) Prog_UserGroupDelete(state, (u32)(command->row - Prog_Group_Count)); break;
            case Prog_CommandKind_GroupItemRemove: if (command->row >= Prog_Group_Count) Prog_UserGroupRemove(state, (u32)(command->row - Prog_Group_Count), command->target); break;
            case Prog_CommandKind_GroupItemMove: {
                if (command->row >= Prog_Group_Count) Prog_UserGroupMove(state, (u32)(command->row - Prog_Group_Count), command->target & UINT32_MAX, command->target >> 32);
            } break;
            case Prog_CommandKind_GroupsRestore: state->groupsOrdered = false; break;
            case Prog_CommandKind_UpdateInstall: {
                // From the notice's button, which goes with it.
                for (u32 i = 0; i < state->noticeCount; ++i) {
                    if (state->notices[i].id != command->row || state->notices[i].action != Prog_CommandKind_UpdateInstall) continue;
                    MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
                    --state->noticeCount;
                    break;
                }
                Prog_InstallUpdate(state);
            } break;
            case Prog_CommandKind_CrashReport: {
                for (u32 i = 0; i < state->noticeCount; ++i) {
                    if (state->notices[i].id != command->row) continue;
                    MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
                    --state->noticeCount;
                    break;
                }
                if (!state->crashReport.length) break;
                Arena *frame = &state->frameArena;
                String folder = Prog_CrashFolder(frame, state), name = state->crashReport;
                // A text report, as Linux writes, goes into the issue itself; a minidump is attached by hand.
                String details = {0};
                if (Prog__ContainsFolded(name, S(".txt")) && P_ReadFile(frame, Prog_JoinPath(frame, folder, name), &details)) details = StrFromTo(details, 0, (i64)Min(details.length, (u64)3000));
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
                Prog_OpenTab(state, folder, state->activeTab + 1, true);
                ArenaClear(&state->pickArena);
                state->pickNames = (ArrayStr){0};
                ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, attached.length ? attached : name));
            } break;
            case Prog_CommandKind_NoticeCopy:
            case Prog_CommandKind_NoticeClose: {
                for (u32 i = 0; i < state->noticeCount; ++i) {
                    Prog_Notice *notice = &state->notices[i];
                    if (notice->id != command->row) continue;
                    if (command->kind == Prog_CommandKind_NoticeCopy) {
                        String title = StrMake((const char *)notice->title, notice->titleLength), message = StrMake((const char *)notice->message, notice->messageLength);
                        PlatformClipboardSetText(message.length ? StrFormat(&state->frameArena, "%S: %S", title, message) : title);
                        break;
                    }
                    MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
                    --state->noticeCount;
                    break;
                }
            } break;
            case Prog_CommandKind_GitBranchSwitch: {
                if (command->row >= state->branches.header.count) break;
                String branch = StrCopy(&state->frameArena, state->branches.v[command->row]);
                state->branchesOpen = false;
                if (StrIsEqual(branch, state->git.branch)) break;
                // With changes not committed it asks first, as they go along to the other branch.
                if (state->git.changes) Prog__LayoutAsk(state, Prog_LayoutAsk_SwitchBranch, branch);
                else Prog_SwitchBranch(state, branch);
            } break;
            case Prog_CommandKind_ColorPickerCancel: {
                if (state->colorPicking) Prog_PickHex(state, state->pickerOriginal);
                Prog_CloseColorPicker(state);
            } break;
            case Prog_CommandKind_PermissionsSet: {
                // ponytail: chmod on the main thread, a quick call on local disks; a job if a slow network mount ever shows it.
                if (!state->permissionsPath.length) break;
                P_FileError error = P_SetMode(&state->frameArena, state->permissionsPath, (u16)command->target);
                if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("permissions.failed"), Tr("Couldn't change permissions"), error.message);
                else Prog_Reload(state);
            } break;
            case Prog_CommandKind_OptionSliderEdit: {
                if (command->row >= Prog_Option_Count) break;
                Prog_BeginSliderEdit(state, (Prog_Option)command->row);
            } break;
            case Prog_CommandKind_ColorHexEdit: {
                Prog_Option option = (Prog_Option)command->row;
                if (Prog_ShownScheme(state, NULL) < Prog_BuiltInSchemes || option < Prog_Option_ColorClear || option > Prog_Option_ColorCodeHeading) break;
                state->hexOption = (u8)option;
                state->hexEdit = (Prog_TextEdit){0};
                String text = StrFormat(&state->frameArena, "%06X", state->schemeGroups[option - Prog_Option_ColorClear]);
                Prog__EditReplace(&state->hexEdit, (const u8 *)text.value, (u32)text.length);
                state->hexEdit.anchor = state->hexEdit.cursor;
            } break;
            case Prog_CommandKind_ColorPickerEdit: {
                if (!state->colorPicking || command->row < 1 || command->row > 7) break;
                state->pickerField = (u8)command->row;
                state->pickerEdit = (Prog_TextEdit){0};
                String text = Prog_PickerFieldText(state, &state->frameArena, state->pickerField);
                Prog__EditReplace(&state->pickerEdit, (const u8 *)text.value, (u32)text.length);
                state->pickerEdit.anchor = 0;
            } break;
            case Prog_CommandKind_SchemesOpen: Prog__OpenSchemes(state, (Prog_Option)command->row); break;
            case Prog_CommandKind_SchemesPick: {
                u32 count = 0;
                const String *names = state->schemesOpen ? Prog_OptionChoices(state, (Prog_Option)(state->schemesOpen - 1), &state->frameArena, &count) : NULL;
                if (command->row < count) Prog_SetOptionText(state, (Prog_Option)(state->schemesOpen - 1), names[command->row]);
                state->schemesOpen = 0;
            } break;
            case Prog_CommandKind_SchemeFork: {
                // From the dropdown for its option, or from the Settings screen's Theme Colors for the theme shown, whose colors then open.
                if (Prog_ForkScheme(state, (u32)command->row, state->schemesOpen ? (Prog_Option)(state->schemesOpen - 1) : Prog_Option_ColorScheme) && !state->schemesOpen) {
                    state->colorsExpanded = true;
                }
                state->schemesOpen = 0;
            } break;
            case Prog_CommandKind_SchemeDelete: {
                u64 custom = command->row - Min(command->row, (u64)Prog_BuiltInSchemes);
                if (command->row >= Prog_BuiltInSchemes && custom < state->schemeNames.header.count) Prog__LayoutAsk(state, Prog_LayoutAsk_DeleteScheme, state->schemeNames.v[custom]);
                state->schemesOpen = 0;
            } break;
            case Prog_CommandKind_MillerSelect: Prog__MillerSelect(state, (u32)command->target, command->row, command->pressCount >= 2); break;
            case Prog_CommandKind_DeselectAll: {
                for (u64 i = 0; i < state->directory.count; ++i) state->directory.entries[i].selected = false;
                state->selectedCount = 0;
            } break;
            case Prog_CommandKind_SelectAll:
            case Prog_CommandKind_ToggleSelectAll: {
                // All of the inspector's text, after a press on it.
                if (command->kind == Prog_CommandKind_SelectAll && state->previewTextFocus && state->previewShown && !state->previewHex && state->previewText.length) {
                    state->previewAnchor = 0;
                    state->previewCaret = state->previewText.length;
                    break;
                }
                if (!state->loading) {
                    b32 select = command->kind == Prog_CommandKind_SelectAll || state->selectedCount < state->viewCount || !state->viewCount;
                    for (u64 i = 0; i < state->viewCount; ++i) state->directory.entries[state->view[i]].selected = select;
                    state->selectedCount = select ? state->viewCount : 0;
                }
            } break;
            case Prog_CommandKind_ScrollSelectPrev: case Prog_CommandKind_ScrollSelectNext: case Prog_CommandKind_ScrollSelectLeft:
            case Prog_CommandKind_ScrollSelectRight: case Prog_CommandKind_ScrollSelectFirst: case Prog_CommandKind_ScrollSelectLast:
            case Prog_CommandKind_ScrollScrollSelectUp: case Prog_CommandKind_ScrollScrollSelectDown: case Prog_CommandKind_ScrollMoveCursorPrev:
            case Prog_CommandKind_ScrollMoveCursorNext: case Prog_CommandKind_ScrollMoveCursorLeft: case Prog_CommandKind_ScrollMoveCursorRight:
            case Prog_CommandKind_ScrollExtendSelectPrev: case Prog_CommandKind_ScrollExtendSelectNext: case Prog_CommandKind_ScrollExtendSelectLeft:
            case Prog_CommandKind_ScrollExtendSelectRight: case Prog_CommandKind_ScrollExtendSelectFirst: case Prog_CommandKind_ScrollExtendSelectLast:
            case Prog_CommandKind_ScrollScrollExtendSelectUp: case Prog_CommandKind_ScrollScrollExtendSelectDown: {
                // Each command's way, and how it treats the selection, as a click with these modifiers would: Shift extends it, Ctrl moves the
                // file cursor alone. In Commands.txt's order, from ScrollSelectPrev.
                enum { Up, Down, Left, Right, First, Last, PageUp, PageDown };
                local_persist const struct { u8 way; KeyMods how; } moves[] = {
                    { Up, 0 }, { Down, 0 }, { Left, 0 }, { Right, 0 }, { First, 0 }, { Last, 0 }, { PageUp, 0 }, { PageDown, 0 },
                    { Up, KeyMod_Control }, { Down, KeyMod_Control }, { Left, KeyMod_Control }, { Right, KeyMod_Control },
                    { Up, KeyMod_Shift }, { Down, KeyMod_Shift }, { Left, KeyMod_Shift }, { Right, KeyMod_Shift }, { First, KeyMod_Shift }, { Last, KeyMod_Shift },
                    { PageUp, KeyMod_Shift }, { PageDown, KeyMod_Shift },
                };
                static_assert(CArrayCount(moves) == Prog_CommandKind_ScrollScrollExtendSelectDown - Prog_CommandKind_ScrollSelectPrev + 1, "a move for each command");
                u8 way = moves[command->kind - Prog_CommandKind_ScrollSelectPrev].way;
                KeyMods how = moves[command->kind - Prog_CommandKind_ScrollSelectPrev].how;
                // Miller columns go up to the parent with Left and into the focused folder with Right.
                if (state->miller && !how && (way == Left || way == Right) && !state->loading) {
                    if (way == Left) {
                        String up = Prog_UpPath(state->directory.path);
                        if (up.length) Prog__PassToDirectory(state, up);
                    } else if (state->hasFocus && state->focusedRow < state->directory.count) {
                        const Prog_Entry *entry = &state->directory.entries[state->focusedRow];
                        if (entry->file.kind == P_FileKind_Directory || Prog_PreviewsArchive(state, entry)) Prog_OpenRow(state, state->focusedRow);
                    }
                    break;
                }
                // A tree's rows: Right unfolds the focused folder, or goes into its first item once it is open; Left folds it, or goes up to the
                // folder the item is in.
                if (state->directory.tree && !how && (way == Left || way == Right) && !state->loading && Max(state->gridColumns, (u64)1) == 1) {
                    if (!state->hasFocus || state->focusedRow >= state->directory.count) break;
                    String name = state->directory.entries[state->focusedRow].file.name;
                    b32 folder = state->directory.entries[state->focusedRow].file.kind == P_FileKind_Directory, open = folder && Prog_TreeIsOpen(state, name);
                    u64 to = UINT64_MAX;
                    if (way == Right && folder && !open) Prog_TreeToggle(state, name);
                    else if (way == Left && open) Prog_TreeToggle(state, name);
                    else if (way == Right && open && state->focusedRow + 1 < state->directory.count &&
                             StrIsEqual(Prog_EntryParent(state->directory.entries[state->focusedRow + 1].file.name), name)) to = state->focusedRow + 1;
                    else if (way == Left) {
                        String parent = Prog_EntryParent(name);
                        for (u64 i = state->focusedRow; parent.length && i-- > 0;) if (StrIsEqual(state->directory.entries[i].file.name, parent)) { to = i; break; }
                    }
                    if (to != UINT64_MAX && Prog_ViewPosition(state, to) != UINT64_MAX) {
                        Prog_SelectRow(state, to, 0);
                        state->revealFocus = true;
                    }
                    break;
                }
                if (!state->loading && state->viewCount) {
                    // Moves through the rows the filter shows.
                    u64 row = state->hasFocus ? Prog_ViewPosition(state, state->focusedRow) : 0;
                    if (row == UINT64_MAX) row = 0;
                    // In a grid, up and down move a whole line and left and right one item; a line's worth of a page is a line of items.
                    u64 step = Max(state->gridColumns, (u64)1);
                    if ((way == Left || way == Right) && step == 1) break;
                    u64 page = (state->pageRows > 1 ? state->pageRows - 1 : 1) * step;
                    u64 last = state->viewCount - 1;
                    switch (way) {
                        case Up: row = state->groupCount ? Prog__GroupedLineStep(state, row, step, false) : row >= step ? row - step : row; break;
                        // Down from a line with nothing under it goes to the last item, as in Explorer.
                        case Down: {
                            if (!state->hasFocus) break;
                            if (state->groupCount) row = Prog__GroupedLineStep(state, row, step, true);
                            else row = row + step <= last ? row + step : row / step < last / step ? last : row;
                        } break;
                        case Left: if (row) --row; break;
                        case Right: if (state->hasFocus && row < last) ++row; break;
                        case First: row = 0; break;
                        case Last: row = last; break;
                        case PageUp: row = row > page ? row - page : 0; break;
                        case PageDown: row = Min(row + page, last); break;
                        default: InvalidPath;
                    }
                    row = state->view[row];
                    if (how & KeyMod_Control) { state->focusedRow = row; state->hasFocus = true; }
                    else Prog_SelectRow(state, row, how);
                    state->revealFocus = true;
                }
            } break;
            case Prog_CommandKind_ScrollCenterCamera: state->revealFocus = state->centerFocus = true; break;
            case Prog_CommandKind_SelectTyped: {
                if (state->loading || !state->viewCount || !state->typed.length) break;
                // A first character looks from the item after the focused one, so typing it again goes on to the next item it begins.
                String typed = Prog_EditText(&state->typed);
                b32 first = Prog__EditStep(&state->typed, 0, 1) == state->typed.length;
                u64 from = state->hasFocus ? Prog_ViewPosition(state, state->focusedRow) : UINT64_MAX;
                from = from == UINT64_MAX ? 0 : from + (first ? 1 : 0);
                for (u64 i = 0; i < state->viewCount; ++i) {
                    u64 row = state->view[(from + i) % state->viewCount];
                    String name = state->directory.entries[row].file.name;
                    if (name.length < typed.length || !Prog__EqualFolded(StrFromTo(name, 0, (i64)typed.length), typed)) continue;
                    Prog_SelectRow(state, row, 0);
                    state->revealFocus = true;
                    break;
                }
            } break;
            case Prog_CommandKind_ContextMenu:
            case Prog_CommandKind_ContextMenuAt: Prog__OpenMenu(state, command); break;
            case Prog_CommandKind_ContextMenuInvoke: Prog__InvokeMenu(state, (u32)command->row); break;
            case Prog_CommandKind_ContextMenuClose: Prog_CloseMenu(state); break;
            case Prog_CommandKind_ContextMenuExpand: {
                if (state->menuOpen && command->row < state->menu.count) {
                    Prog_MenuToggleExpanded(state, (u32)command->row);
                    state->menuHighlight = (u32)command->row;
                }
            } break;
            // A text command run from the palette works on the box that has the keyboard; Autocomplete is Go To's own.
            case Prog_CommandKind_TextMoveLeft: case Prog_CommandKind_TextExtendLeft: case Prog_CommandKind_TextMoveRight: case Prog_CommandKind_TextExtendRight:
            case Prog_CommandKind_TextMoveLeftWord: case Prog_CommandKind_TextExtendLeftWord: case Prog_CommandKind_TextMoveRightWord:
            case Prog_CommandKind_TextExtendRightWord: case Prog_CommandKind_TextMoveHome: case Prog_CommandKind_TextExtendHome: case Prog_CommandKind_TextMoveEnd:
            case Prog_CommandKind_TextExtendEnd: case Prog_CommandKind_TextDeleteLeft: case Prog_CommandKind_TextDeleteLeftWord: case Prog_CommandKind_TextDeleteRight:
            case Prog_CommandKind_TextDeleteRightWord: case Prog_CommandKind_TextSelectAll: case Prog_CommandKind_TextCopySelection: case Prog_CommandKind_TextCutSelection:
            case Prog_CommandKind_TextPaste: case Prog_CommandKind_TextUppercase: case Prog_CommandKind_TextLowercase: case Prog_CommandKind_TextAutocomplete:
            case Prog_CommandKind_TextUndo: case Prog_CommandKind_TextRedo: case Prog_CommandKind_TextDeleteLeftToSpace: case Prog_CommandKind_TextDeleteToStart: case Prog_CommandKind_TextDeleteToEnd: case Prog_CommandKind_TextSwapCharacters:
            case Prog_CommandKind_TextSwapWords: case Prog_CommandKind_TextUppercaseWord: case Prog_CommandKind_TextLowercaseWord: case Prog_CommandKind_TextCapitalizeWord: {
                Prog_TextEdit *box = state->renaming ? &state->rename : state->filtering ? &state->filter : state->inspectorFiltering ? &state->inspectorFilter : NULL;
                u32 version = box ? box->version : 0;
                if (box && Prog__EditCommand(box, (Prog_CommandKind)command->kind) && box == &state->filter && box->version != version) Prog_ApplyFilter(state, true);
            } break;
            // Go To's key runs its row instead, as Ctrl+Enter does; from the palette it has nothing to select.
            case Prog_CommandKind_GoToSelectInPanel: break;
            case Prog_CommandKind_HotkeyRecord:
            case Prog_CommandKind_HotkeyDeleteAsk: {
                if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) break;
                state->hotkeyKind = (u16)command->row;
                state->hotkeySlot = (u8)Min(command->target, (u64)UINT8_MAX);
                state->hotkeyAsking = command->kind == Prog_CommandKind_HotkeyDeleteAsk;
                state->hotkeyAskAt = command->at;
            } break;
            case Prog_CommandKind_HotkeyCancel: state->hotkeyKind = Prog_CommandKind_None, state->hotkeyAsking = false; break;
            case Prog_CommandKind_HotkeyBind:
            case Prog_CommandKind_HotkeyDelete:
            case Prog_CommandKind_HotkeyRestore: {
                state->hotkeyKind = Prog_CommandKind_None;
                state->hotkeyAsking = false;
                if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) break;
                Prog_CommandKind kind = (Prog_CommandKind)command->row;
                // The command's hotkeys with the one rebound in its place, or after them for a new one, or left out.
                const Prog_Hotkey *found[16];
                Prog_Hotkey list[CArrayCount(found) + 1];
                u32 count = Prog_CommandHotkeys(state, kind, found, CArrayCount(found)), n = 0;
                Prog_Hotkey bound = { .key = (Key)command->pressCount, .mods = command->mods, .command = (u16)kind };
                b32 bind = command->kind == Prog_CommandKind_HotkeyBind;
                for (u32 i = 0; i < count; ++i) {
                    if (i != command->target) list[n++] = *found[i];
                    else if (bind) list[n++] = bound;
                }
                if (bind && command->target >= count) list[n++] = bound;
                if (command->kind == Prog_CommandKind_HotkeyRestore) n = Prog_DefaultHotkeysOf(kind, list, CArrayCount(list));
                Prog_SetHotkeys(state, kind, list, n);
            } break;
            case Prog_CommandKind_PaletteQuickToggle: {
                if (command->row <= Prog_CommandKind_None || command->row >= Prog_CommandKind_Count) break;
                // A star adds the command at Quick's end; taken out, it goes back to its own group.
                String name = Prog_Commands[command->row].name;
                b32 was = Prog_IsQuick(state, (Prog_CommandKind)command->row);
                String *names = ArenaPushArray(&state->frameArena, state->quickCommands.header.count + 1, String);
                u64 count = 0;
                for (u64 i = 0; i < state->quickCommands.header.count; ++i) if (!StrIsEqual(state->quickCommands.v[i], name)) names[count++] = state->quickCommands.v[i];
                if (!was) names[count++] = name;
                Prog__SetList(&state->quickArena, &state->quickCommands, names, count);
                Prog__SaveList(state, Prog_QuickCommandsFile, state->quickCommands);
            } break;
            case Prog_CommandKind_MenuEditOpen: {
                // The top level of the menu as the system gave it, each label once, then in the order the editor keeps.
                if (!state->menuOpen || state->menuCommands) break;
                P_ContextMenu base = state->menuBase.items ? state->menuBase : state->menu;
                ArenaClear(&state->menuEditArena);
                state->menuEditLabels = state->menuEditSystem = (ArrayStr){0};
                state->menuEditSubs = ArenaPushArray(&state->menuEditArena, base.rootCount + 1, b8);
                state->menuEditIcons = ArenaPushArray(&state->menuEditArena, base.rootCount + 1, P_Image);
                for (u32 i = 0; i < base.rootCount; ++i) {
                    const P_MenuItem *item = &base.items[i];
                    if (item->separator || !item->label.length || Prog__ListPlace(&state->menuEditSystem, item->label) >= 0) continue;
                    state->menuEditSubs[state->menuEditSystem.header.count] = item->childCount != 0;
                    // The icon outlives the menu, which closes as the editor opens.
                    if (item->icon.pixels) {
                        P_Image *icon = &state->menuEditIcons[state->menuEditSystem.header.count];
                        u64 size = (u64)item->icon.width * (u64)item->icon.height;
                        *icon = (P_Image){ ArenaPushArrayNoZero(&state->menuEditArena, size, u32), item->icon.width, item->icon.height };
                        MemCopy(icon->pixels, item->icon.pixels, size * sizeof(u32));
                    }
                    ArrayPush(&state->menuEditArena, state->menuEditSystem, StrCopy(&state->menuEditArena, item->label));
                }
                u64 total = state->menuEditSystem.header.count;
                String *ordered = ArenaPushArray(&state->frameArena, total + 1, String);
                b8 *subs = ArenaPushArray(&state->frameArena, total + 1, b8);
                u64 at = 0;
                for (u64 o = 0; o < state->menuOrder.header.count; ++o) {
                    i64 found = Prog__ListPlace(&state->menuEditSystem, state->menuOrder.v[o]);
                    if (found >= 0 && Prog__ListPlace(&(ArrayStr){ .header.count = at, .v = ordered }, state->menuOrder.v[o]) < 0) subs[at] = state->menuEditSubs[found], ordered[at++] = state->menuEditSystem.v[found];
                }
                for (u64 i = 0; i < total; ++i) {
                    if (Prog__ListPlace(&(ArrayStr){ .header.count = at, .v = ordered }, state->menuEditSystem.v[i]) < 0) subs[at] = state->menuEditSubs[i], ordered[at++] = state->menuEditSystem.v[i];
                }
                for (u64 i = 0; i < at; ++i) {
                    ArrayPush(&state->menuEditArena, state->menuEditLabels, ordered[i]);
                    state->menuEditSubs[i] = subs[i];
                }
                state->menuEditAt = state->menuRects[0];
                state->menuEditDrag = 0;
                Prog_CloseMenu(state);
                state->menuEditing = at != 0;
            } break;
            case Prog_CommandKind_MenuEditClose: state->menuEditing = false, state->menuEditDrag = 0; break;
            case Prog_CommandKind_MenuEditToggle: {
                if (!state->menuEditing || command->row >= state->menuEditLabels.header.count) break;
                String label = state->menuEditLabels.v[command->row];
                String *hidden = ArenaPushArray(&state->frameArena, state->menuHidden.header.count + 1, String);
                u64 count = 0;
                b32 was = Prog__ListPlace(&state->menuHidden, label) >= 0;
                for (u64 i = 0; i < state->menuHidden.header.count; ++i) if (!StrIsEqual(state->menuHidden.v[i], label)) hidden[count++] = state->menuHidden.v[i];
                if (!was) hidden[count++] = label;
                Prog__SetList(&state->menuHiddenArena, &state->menuHidden, hidden, count);
                Prog__SaveList(state, Prog_MenuHiddenFile, state->menuHidden);
            } break;
            case Prog_CommandKind_MenuEditQuickToggle:
            case Prog_CommandKind_MenuEditQuickMove: {
                // Hides a shown quick action (row, its place) or shows a hidden one (row, the action) at the end; or moves the shown one at
                // `row` to before the one at `target`.
                u8 order[Prog_QuickAction_Count];
                u32 count = state->quickCount;
                MemCopy(order, state->quickOrder, sizeof(order));
                if (command->kind == Prog_CommandKind_MenuEditQuickMove) {
                    u32 from = (u32)command->row, to = (u32)Min(command->target, (u64)count);
                    if (from >= count || to == from || to == from + 1) break;
                    u8 moved = order[from];
                    if (to > from) { MemMove(&order[from], &order[from + 1], to - from - 1); order[to - 1] = moved; }
                    else           { MemMove(&order[to + 1], &order[to], from - to); order[to] = moved; }
                } else if (command->target) {
                    if (command->row >= count) break;
                    MemMove(&order[command->row], &order[command->row + 1], count - command->row - 1);
                    --count;
                } else {
                    b32 shown = false;
                    for (u32 k = 0; k < count; ++k) shown |= order[k] == command->row;
                    if (shown || command->row >= Prog_QuickAction_Count) break;
                    order[count++] = (u8)command->row;
                }
                StrBuilder text = {0};
                for (u32 k = 0; k < count; ++k) {
                    if (k) StrBuildCStr(&state->frameArena, &text, ", ");
                    StrBuildStr(&state->frameArena, &text, Prog_QuickActionNames[order[k]]);
                }
                Prog__WriteSetting(state, S("menus.quick.order"), text.buffer);
            } break;
            case Prog_CommandKind_MenuEditMove: {
                u64 total = state->menuEditLabels.header.count, from = command->row, to = Min(command->target, total);
                if (!state->menuEditing || from >= total || to == from || to == from + 1) break;
                String label = state->menuEditLabels.v[from];
                b8 sub = state->menuEditSubs[from];
                if (to > from) --to;
                for (u64 i = from; i + 1 < total; ++i) state->menuEditLabels.v[i] = state->menuEditLabels.v[i + 1], state->menuEditSubs[i] = state->menuEditSubs[i + 1];
                for (u64 i = total - 1; i > to; --i) state->menuEditLabels.v[i] = state->menuEditLabels.v[i - 1], state->menuEditSubs[i] = state->menuEditSubs[i - 1];
                state->menuEditLabels.v[to] = label, state->menuEditSubs[to] = sub;
                // The whole top level in its new order, which the items of other menus keep places around.
                Prog__SetList(&state->menuOrderArena, &state->menuOrder, state->menuEditLabels.v, total);
                Prog__SaveList(state, Prog_MenuOrderFile, state->menuOrder);
            } break;
            case Prog_CommandKind_MenuEditReset: {
                if (!state->menuEditing) break;
                Prog__SetList(&state->menuHiddenArena, &state->menuHidden, NULL, 0);
                Prog__SetList(&state->menuOrderArena, &state->menuOrder, NULL, 0);
                Prog__SaveList(state, Prog_MenuHiddenFile, state->menuHidden);
                Prog__SaveList(state, Prog_MenuOrderFile, state->menuOrder);
                if (!Prog_QuickActionsDefault(state)) Prog__WriteSetting(state, S("menus.quick.order"), S("cut, copy, rename, delete"));
                // The list in the system's order; its submenus' marks follow the labels.
                u64 total = state->menuEditSystem.header.count;
                b8 *subs = ArenaPushArray(&state->frameArena, total + 1, b8);
                for (u64 i = 0; i < total; ++i) {
                    i64 was = Prog__ListPlace(&state->menuEditLabels, state->menuEditSystem.v[i]);
                    subs[i] = was >= 0 ? state->menuEditSubs[was] : false;
                }
                for (u64 i = 0; i < total; ++i) state->menuEditLabels.v[i] = state->menuEditSystem.v[i], state->menuEditSubs[i] = subs[i];
            } break;
            case Prog_CommandKind_MenuPinToggle: {
                if (state->menuOpen && command->row < state->menu.count) {
                    String label = StrCopy(&state->frameArena, state->menu.items[command->row].label);
                    String *pins = ArenaPushArray(&state->frameArena, state->menuPins.header.count + 1, String);
                    u64 count = 0;
                    b32 was = Prog_MenuPinned(state, label);
                    for (u64 i = 0; i < state->menuPins.header.count; ++i) if (!StrIsEqual(state->menuPins.v[i], label)) pins[count++] = state->menuPins.v[i];
                    if (!was) pins[count++] = label;
                    Prog__SetList(&state->menuPinArena, &state->menuPins, pins, count);
                    Prog__SaveList(state, Prog_MenuPinsFile, state->menuPins);
                    // The menu takes its new order at once, the item sliding to its place, and nothing is highlighted until the pointer moves.
                    state->menuMoved = StrCopy(&state->menuArena, label);
                    Prog__ApplyMenuPins(state);
                    state->menuHighlight = UINT32_MAX;
                    state->menuDepth = 0;
                }
            } break;
            case Prog_CommandKind_TransferAnswer: {
                Prog_Transfer *transfer = command->row < Prog_MaxTransfers ? &state->transfers[command->row] : NULL;
                if (!transfer || !transfer->job || !atomic_load(&transfer->progress.asking) || command->target >= P_Conflict_Count) break;
                atomic_store(&transfer->progress.answer, (u32)command->target);
                if (transfer->answerAll) atomic_store(&transfer->progress.policy, (u32)command->target);
                atomic_store(&transfer->progress.asking, false);
            } break;
            case Prog_CommandKind_TransferAnswerAll: {
                if (command->row < Prog_MaxTransfers) state->transfers[command->row].answerAll = !state->transfers[command->row].answerAll;
            } break;
            case Prog_CommandKind_TransferCancel: {
                Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->transfers[command->row] : NULL;
                if (!transfer || !transfer->job) break;
                atomic_store(&transfer->progress.discard, true);
                P_RequestCancel(&transfer->job->cancelToken);
            } break;
            case Prog_CommandKind_TransferReveal: {
                Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->transfers[command->row] : NULL;
                if (!transfer || !transfer->job || transfer->opening) break;
                // What it writes there: what a copy or move brings, or what it reads beside its target, as a torrent's .torrent file or a video
                // being compressed; a download's file has no name yet.
                const Prog_JobInput *input = transfer->job->input;
                String first = input->pathCount ? input->paths[0] : (String){0};
                b32 shown = first.length && (input->transferOp == Prog_TransferOp_None || Prog__SamePath(Prog_ParentPath(first), input->path));
                Prog__Reveal(state, input->path, shown ? Prog__FolderName(first) : (String){0}, input->transferOp == Prog_TransferOp_Torrent);
            } break;
            case Prog_CommandKind_TorrentReveal: {
                if (command->row >= state->torrents.header.count) break;
                String line = state->torrents.v[command->row];
                String path = StrFromTo(line, 0, (i64)StrIndexChar(line, '\t', SSF_CountOnFail).value);
                Prog__Reveal(state, Prog_ParentPath(path), Prog__FolderName(path), true);
            } break;
            case Prog_CommandKind_TransferPause: {
                Prog_Transfer *transfer = command->row < Prog_TransferSlots ? &state->transfers[command->row] : NULL;
                if (transfer && transfer->job) atomic_store(&transfer->progress.paused, !atomic_load(&transfer->progress.paused));
            } break;
            case Prog_CommandKind_CommandPalette:
            case Prog_CommandKind_QuickCommandsOpen: {
                Prog_CloseMenu(state);
                b32 quick = command->kind == Prog_CommandKind_QuickCommandsOpen;
                state->paletteOpen = !state->paletteOpen || state->paletteMode != Prog_PaletteMode_Commands || state->paletteQuick != quick;
                state->paletteMode = Prog_PaletteMode_Commands;
                state->paletteQuick = (b8)quick;
                state->palette = (Prog_TextEdit){0};
                state->paletteHighlight = 0;
                state->paletteScroll = 0;
                state->paletteWheeled = false;
                state->paletteWheelRows = 0;
            } break;
            case Prog_CommandKind_GoTo:
            case Prog_CommandKind_GoToAnywhere:
            case Prog_CommandKind_EditPath: {
                Prog_CloseMenu(state);
                b32 edit = command->kind == Prog_CommandKind_EditPath;
                if (!edit) Prog_CheckRecents(state);
                Prog_RefreshSshHosts(state);
                state->gotoDrives = false;
                // A window of its own is Go To's alone: the shown folder's path is edited where it shows.
                b32 open = edit || !(state->gotoApart || (state->paletteOpen && state->paletteMode == Prog_PaletteMode_GoTo));
                b32 apart = !edit && !state->gotoInside && PlatformHasPanel();
                state->gotoApart = open && apart;
                state->paletteOpen = open && !apart;
                state->gotoOutside = command->kind == Prog_CommandKind_GoToAnywhere && command->row;
                // Nor does a palette that was open or closing show behind it.
                if (state->gotoApart) state->paletteShown = false, state->paletteClosedAt = 0;
                else if (open && command->kind == Prog_CommandKind_GoToAnywhere) PlatformWindowRaise();
                state->paletteMode = Prog_PaletteMode_GoTo;
                state->palette = (Prog_TextEdit){0};
                state->paletteHighlight = 0;
                state->gotoScroll = 0;
                state->paletteWheelRows = 0;
                ArenaClear(&state->gotoHistoryArena);
                state->gotoHistory = (ArrayStr){0};
                state->gotoHistoryAt = 0;
                if (edit && state->directory.path.length) {
                    Prog__GoToSetText(state, P_NativePath(&state->frameArena, Prog_JoinPath(&state->frameArena, state->directory.path, S(""))), false);
                    state->palette.anchor = 0;
                    state->paletteHighlight = UINT32_MAX;
                }
            } break;
            case Prog_CommandKind_GoToBack:
            case Prog_CommandKind_GoToForward: {
                b32 back = command->kind == Prog_CommandKind_GoToBack;
                if (back ? state->gotoHistoryAt == 0 : state->gotoHistoryAt + 1 >= state->gotoHistory.header.count) break;
                state->gotoHistoryAt = back ? state->gotoHistoryAt - 1 : state->gotoHistoryAt + 1;
                Prog__GoToSetText(state, state->gotoHistory.v[state->gotoHistoryAt], false);
            } break;
            case Prog_CommandKind_GoToUp: {
                u32 count;
                String folder;
                Prog_GoToMatches(state, &count, &folder);
                String parent = Prog_ParentPath(folder);
                // Above a root there are only the recent folders and the bookmarks again.
                if (!folder.length) break;
                if (!parent.length || StrIsEqual(parent, folder)) Prog__GoToSetText(state, S(""), true);
                else Prog__GoToExpand(state, parent);
            } break;
            case Prog_CommandKind_GoToFold: {
                if (command->row < Prog_GoToSection_Folder) state->gotoFolded[command->row] = !state->gotoFolded[command->row];
                else if (command->row >= Prog_GoToSection_Count && command->row < Prog_GoToSection_Count + Prog_MaxUserGroups) state->gotoGroupsFolded ^= 1u << (command->row - Prog_GoToSection_Count);
                state->paletteHighlight = 0;
                state->gotoEaseSection = (u32)command->row;
                state->gotoEaseStart = PlatformNowMicroseconds();
                state->gotoEaseFolding = Prog_GoToFolded(state, (u32)command->row);
            } break;
            case Prog_CommandKind_TabList: {
                Prog_CloseMenu(state);
                state->paletteOpen = !(state->paletteOpen && state->paletteMode == Prog_PaletteMode_Tabs);
                state->paletteMode = Prog_PaletteMode_Tabs;
                state->palette = (Prog_TextEdit){0};
                state->paletteHighlight = 0;
            } break;
            case Prog_CommandKind_PaletteClose: state->paletteOpen = state->gotoApart = false; break;
            case Prog_CommandKind_PaletteToggleDetails: state->paletteCompact = !state->paletteCompact; break;
            case Prog_CommandKind_PaletteRun: {
                if (!state->paletteOpen && !state->gotoApart) break;
                if (state->paletteMode == Prog_PaletteMode_GoTo) {
                    u32 count;
                    String folder;
                    Prog_GoToItem *found = Prog_GoToMatches(state, &count, &folder);
                    u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
                    // With nothing found, the text itself is the place to go.
                    Prog_GoToItem item = chosen < count ? found[chosen] : (Prog_GoToItem){ .path = Prog__GoToPath(state, Prog_EditText(&state->palette)), .section = Prog_GoToSection_Folder };
                    item.path = Prog__GoToResolved(state, item.path);
                    b32 outside = state->gotoApart && state->gotoOutside;
                    state->paletteOpen = state->gotoApart = false;
                    // Ctrl shows it in the panel instead: its folder, with it selected.
                    String name = Prog__FolderName(item.path), parent = Prog_ParentPath(item.path);
                    b32 inPanel = (command->mods & KeyMod_Control) && parent.length && !StrIsEqual(parent, item.path);
                    // A file asked for over another program opens in its app, and Lantern stays where it is; a folder brings Lantern forward with
                    // it in a tab of its own, unless the shown one has it.
                    if (!outside || inPanel || !item.file) state->settingsOpen = false;
                    if (outside && (inPanel || !item.file)) {
                        PlatformWindowRaise();
                        if (inPanel) Prog_ShowInFolder(state, item.path, true);
                        else if (item.path.length && !StrIsEqual(item.path, state->directory.path)) Prog_OpenTab(state, item.path, state->activeTab + 1, true);
                    } else if (inPanel && Prog_SelectNext(state, name)) {
                        Prog_RequestDirectory(state, parent, !StrIsEqual(parent, state->directory.path), 0);
                    } else {
                        Prog__GoToOpen(state, item);
                    }
                    break;
                }
                if (state->paletteMode == Prog_PaletteMode_Tabs) {
                    u32 tabs[Prog_MaxTabs];
                    u32 count = Prog_TabMatches(state, tabs);
                    u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
                    state->paletteOpen = false;
                    // A tab shown leaves the Settings screen, as a click on it in the strip does.
                    if (chosen < count) state->settingsOpen = false, Prog_SelectTab(state, tabs[chosen]);
                    break;
                }
                if (state->paletteMode == Prog_PaletteMode_Fonts) {
                    u32 *found = ArenaPushArray(&state->frameArena, state->fontCount + 1, u32);
                    u32 count = Prog_FontMatches(state, found);
                    u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
                    if (chosen >= count) break;
                    // The default's own family clears the setting, which keeps it the default.
                    Prog_Option option = (Prog_Option)state->fontOption;
                    String name = state->fontNames[found[chosen]];
                    Prog_SetOptionText(state, option, Prog__EqualFolded(name, Prog__FontDefault(state, option)) ? (String){0} : name);
                    Prog__CloseFontPicker(state);
                    break;
                }
                if (state->paletteMode == Prog_PaletteMode_Layouts) {
                    u32 found[Prog_MaxLayouts];
                    u32 count = Prog_LayoutMatches(state, found);
                    u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
                    state->paletteOpen = false;
                    if (chosen < count) state->settingsOpen = false, Prog_ApplyLayout(state, StrCopy(&state->frameArena, state->layoutNames.v[found[chosen]]));
                    break;
                }
                Prog_PaletteRow rows[Prog_MaxPaletteRows];
                u32 count = Prog_PaletteMatches(state, rows);
                u64 chosen = command->row == UINT64_MAX ? state->paletteHighlight : command->row;
                if (chosen >= count) break;
                // A group's title opens or closes the group.
                if (rows[chosen].kind == Prog_CommandKind_None) {
                    Prog__PaletteFold(state, rows[chosen].group, (state->paletteFolded & (1u << rows[chosen].group)) != 0);
                    state->paletteHighlight = (u32)chosen;
                    break;
                }
                state->paletteOpen = false;
                // A command for the panels, run over the Settings screen, shows them for what it does.
                if (!Prog__SettingsHotkey(rows[chosen].kind)) state->settingsOpen = false;
                Prog_QueueCommand(state, rows[chosen].kind, 0, 0, UINT64_MAX);
            } break;
            case Prog_CommandKind_ColumnShiftLeft:
            case Prog_CommandKind_ColumnShiftRight:
            case Prog_CommandKind_ColumnClose:
            case Prog_CommandKind_ColumnToggle:
            case Prog_CommandKind_ColumnMove:
            case Prog_CommandKind_ColumnResize:
            case Prog_CommandKind_ColumnsRestore: Prog_EditColumns(state, command->kind, command->row, command->target); break;
            // Fitting measures the values, which the next build of the header does.
            case Prog_CommandKind_ColumnFit: state->fitColumn = (u32)command->row + 1; break;
            case Prog_CommandKind_SizeAllColumnsToFit: state->fitColumn = UINT32_MAX; break;
            case Prog_CommandKind_InspectorUsageMenu:
            case Prog_CommandKind_InspectorAudioFormatMenu:
            case Prog_CommandKind_InspectorLayoutMenu:
            case Prog_CommandKind_InspectorMenu:
            case Prog_CommandKind_FolderViewMenu:
            case Prog_CommandKind_ColumnMenu:
            case Prog_CommandKind_ViewMenu:
            case Prog_CommandKind_HistoryMenu:
            case Prog_CommandKind_CrumbsMenu:
            case Prog_CommandKind_PanelMenu:
            case Prog_CommandKind_PathMenu:
            case Prog_CommandKind_GroupMenu:
            case Prog_CommandKind_SidebarBackgroundMenu:
            case Prog_CommandKind_ServerMenu:
            case Prog_CommandKind_TabMenu: {
                // From a hotkey they open where their button or tab would open them, the path's for the shown folder.
                if (command->at.x == 0 && command->at.y == 0 && command->kind != Prog_CommandKind_PanelMenu) {
                    command->at = command->kind == Prog_CommandKind_TabMenu ? state->tabMenuAt : command->kind == Prog_CommandKind_PathMenu ? state->pathMenuAt : state->hotkeyMenuAt;
                    if (command->kind != Prog_CommandKind_TabMenu && command->kind != Prog_CommandKind_PathMenu) command->atRight = state->hotkeyMenuRight;
                    if (command->kind == Prog_CommandKind_PathMenu) Prog__CrumbsPath(state, &command->row);
                }
                Prog__OpenProgramMenu(state, command);
            } break;
            case Prog_CommandKind_SelectionInspect: {
                if (state->loading) break;
                Scratch scratch = GetScratch();
                u64 count = 0;
                String *names = ArenaPushArray(scratch.arena, Max(state->directory.count, (u64)1), String);
                for (u64 i = 0; i < state->directory.count; ++i) {
                    b32 wanted = state->selectedCount ? state->directory.entries[i].selected : state->hasFocus && i == state->focusedRow;
                    if (wanted) names[count++] = state->directory.entries[i].file.name;
                }
                // Without a properties window of the system's, the inspector shows the details.
                if (count && !P_ShowProperties(state->directory.path, names, count)) {
                    state->previewShown = true;
                    state->inspectorDetails = true;
                }
                ReleaseScratch(scratch);
            } break;
            case Prog_CommandKind_ConsoleOpen: {
                P_FileError error = state->directory.path.length && !StrIsEqual(state->directory.path, Prog_ThisPC) ? P_OpenConsole(&state->frameArena, state->directory.path) : (P_FileError){0};
                if (error.code) {
                    Prog_Notify(state, Prog_NoticeKind_Error, S("console.failed"), Tr("Couldn't open the console"), error.message);
                }
            } break;
            case Prog_CommandKind_ToggleFullscreen: PlatformWindowToggleFullscreen(); break;
            case Prog_CommandKind_HistoryGo: {
                if (command->row < state->history.header.count) Prog_RequestDirectory(state, state->history.v[command->row], false, command->row);
            } break;
            case Prog_CommandKind_NewWindow: {
                P_FileError error = Prog_OpenWindow(state, Prog_TabPath(state, state->activeTab), Prog__TabTraits(state, state->activeTab));
                if (error.code) {
                    Prog_Notify(state, Prog_NoticeKind_Error, S("window.failed"), Tr("Couldn't open a new window"), error.message);
                }
            } break;
            case Prog_CommandKind_OpenOptions: Prog__ToggleSettings(state); break;
            case Prog_CommandKind_SettingsTab: {
                if (command->row >= Prog_SettingsTab_Count || command->row == state->settingsTab) break;
                state->settingsTab = (u8)command->row;
                state->settingsScroll = 0;
                state->settingsTyping = false;
                state->schemesOpen = 0;
                state->mutedOpen = false;
            } break;
            case Prog_CommandKind_SettingsGo: {
                // The row's tab, scrolled to bring it into the middle, where it is lit for a moment.
                u32 row = (u32)command->row, group = 0;
                state->settingsTab = (u8)Prog_SettingsRowTab(row, &group);
                state->settingsJump = row + 1;
                state->settingsMarked = row + 1;
                state->settingsMarkedAt = PlatformNowMicroseconds();
                state->settingsTyping = false;
                state->settingsHighlight = 0;
                // A color of the theme shows with the others open.
                if (row >= Prog_Option_ColorClear && row <= Prog_Option_ColorCodeHeading) state->colorsExpanded = true;
            } break;
            case Prog_CommandKind_SettingsType: {
                state->settingsTyping = command->row != 0;
                state->settingsHighlight = 0;
                if (state->settingsTyping) state->schemesOpen = 0, state->mutedOpen = false;
            } break;
            case Prog_CommandKind_OptionSet: {
                // Theme Colors opens or closes the custom theme's colors.
                if (command->row == Prog_Option_ColorGroups) state->colorsExpanded = !state->colorsExpanded;
                else if (command->pressCount) Prog_PreviewOption(state, (Prog_Option)command->row, (i32)(i64)command->target);
                else Prog_SetOption(state, (Prog_Option)command->row, (i32)(i64)command->target);
            } break;
            case Prog_CommandKind_OptionRestore: if (command->row < Prog_Option_Count) Prog_RestoreOption(state, (Prog_Option)command->row); break;
            case Prog_CommandKind_WindowMove: state->moveRequested = true; break;
            case Prog_CommandKind_WindowMinimize: PlatformWindowMinimize(); break;
            case Prog_CommandKind_WindowToggleMaximize: PlatformWindowToggleMaximize(); break;
            case Prog_CommandKind_WindowClose: PlatformWindowClose(); break;
            case Prog_CommandKind_Rename: if (state->hasFocus) Prog_BeginRename(state, state->focusedRow); break;
            case Prog_CommandKind_RenameCommit: Prog__EndRename(state, true); break;
            case Prog_CommandKind_RenamePrev:
            case Prog_CommandKind_RenameNext: {
                if (!state->renaming) break;
                // The row being renamed, by its name, since a reload after the last rename may have moved it.
                String renamed = StrMake((const char *)state->renameFrom, state->renameFromLength);
                u64 at = UINT64_MAX;
                for (u64 i = 0; i < state->viewCount && at == UINT64_MAX; ++i) {
                    if (StrIsEqual(state->directory.entries[state->view[i]].file.name, renamed)) at = i;
                }
                Prog__EndRename(state, true);
                if (at == UINT64_MAX) break;
                b32 next = command->kind == Prog_CommandKind_RenameNext;
                if (next ? at + 1 >= state->viewCount : at == 0) break;
                u64 row = state->view[next ? at + 1 : at - 1];
                Prog_SelectRow(state, row, 0);
                Prog_BeginRename(state, row);
            } break;
            case Prog_CommandKind_RenameInsertIncrementalID:
            case Prog_CommandKind_RenameInsertCurrentDate:
            case Prog_CommandKind_RenameInsertCreateDate:
            case Prog_CommandKind_RenameInsertModifiedDate: Prog__RenameInsert(state, command->kind); break;
            case Prog_CommandKind_RenameCancel: Prog__EndRename(state, false); break;
            case Prog_CommandKind_StartFilter: {
                // After a press on the inspector's text, its own box finds in it, as Select All selects it; in hex it finds bytes.
                if (state->previewTextFocus && state->previewShown && state->previewText.length && !state->renaming) {
                    Prog_QueueCommand(state, state->previewHex ? Prog_CommandKind_InspectorStartFilter : Prog_CommandKind_InspectorStartFind, 0, 0, command->inputOrder);
                    break;
                }
                if (!state->renaming) {
                    state->filtering = true;
                    state->filter.anchor = 0;
                    state->filter.cursor = state->filter.length;
                }
            } break;
            case Prog_CommandKind_RenameCaret: {
                if (state->renaming) Prog__EditClick(&state->rename, (u32)command->row, command->mods, command->pressCount);
            } break;
            case Prog_CommandKind_FilterCaret: {
                if (!state->renaming) {
                    state->filtering = true;
                    Prog__EditClick(&state->filter, (u32)command->row, command->mods, command->pressCount);
                }
            } break;
            case Prog_CommandKind_ToggleExpandFolder:
            case Prog_CommandKind_StartExpandedSearch: {
                // Both toggle: the search ends as it started, back to the folder's own items with the filter kept.
                b32 expand = !state->expanded;
                state->expanded = expand;
                Prog_Reload(state);
                if (command->kind == Prog_CommandKind_StartExpandedSearch && expand && !state->renaming) {
                    state->filtering = true;
                    state->filter.anchor = 0;
                    state->filter.cursor = state->filter.length;
                }
            } break;
            case Prog_CommandKind_ApplyFilter: state->filtering = false; break;
            case Prog_CommandKind_RemoveFilter: {
                Prog_ClearFilter(state);
                Prog_ApplyFilter(state, false);
                state->revealFocus = true;
            } break;
            case Prog_CommandKind_ToggleFilterPin: state->filterSticky = !state->filterSticky; break;
            case Prog_CommandKind_TypesPopupOpen: {
                // Its hotkey closes it again.
                if (state->typesOpen || state->loading) {
                    state->typesOpen = false;
                    break;
                }
                Prog_CloseMenu(state);
                state->typesOpen = true;
                state->typesSearch.length = state->typesSearch.cursor = state->typesSearch.anchor = 0;
                ++state->typesSearch.version;
                state->typesHighlight = 0;
                state->typesListing = 0;
                Prog_GatherTypes(state);
            } break;
            case Prog_CommandKind_TypesPopupClose: state->typesOpen = false; break;
            case Prog_CommandKind_TypesToggle:
            case Prog_CommandKind_TypesToggleAll:
            case Prog_CommandKind_TypesUntoggleAll: {
                // Checked types are the ones shown; none checked shows every type.
                if (command->kind == Prog_CommandKind_TypesToggle && command->row < state->typeCount) Prog_ToggleType(&state->types, state->typeNames[command->row]);
                if (command->kind != Prog_CommandKind_TypesToggle) state->types.length = 0;
                for (u32 t = 0; command->kind == Prog_CommandKind_TypesToggleAll && t < state->typeCount; ++t) Prog_ToggleType(&state->types, state->typeNames[t]);
                Prog_ApplyFilter(state, false);
                if (command->target) state->typesOpen = false;
            } break;
            case Prog_CommandKind_FilesPopupOpen:
            case Prog_CommandKind_FilesPopupPrev:
            case Prog_CommandKind_FilesPopupNext: {
                String path;
                u64 shownEnd, *ends = NULL;
                u32 count = state->loading ? 0 : Prog_CrumbEnds(state, &state->frameArena, &path, &shownEnd, &ends), open = UINT32_MAX, want = UINT32_MAX;
                for (u32 i = 0; state->filesOpen && i < count; ++i) if (StrIsEqual(Prog__CrumbFolder(path, ends[i]), state->filesFolder)) open = i;
                // This PC's, before a drive's crumbs, lists the drives with the one shown marked; the crumbs' Prev and Next reach it too.
                b32 drive = false, thisOpen = state->filesOpen && StrIsEqual(state->filesFolder, Prog_ThisPC);
                if (count) Prog__CrumbStart(state, path, &drive);
                b32 toThisPC = (command->kind == Prog_CommandKind_FilesPopupOpen && command->target == Prog_ThisPCCrumb) ||
                               (command->kind == Prog_CommandKind_FilesPopupPrev && drive && open == 0);
                if (toThisPC) {
                    if (thisOpen) Prog__CloseFilesPopup(state);
                    else if (drive) Prog__OpenFilesFolder(state, Prog_ThisPC, Prog__CrumbFolder(path, ends[0]));
                    break;
                }
                if (command->kind == Prog_CommandKind_FilesPopupNext && thisOpen && count) {
                    Prog__OpenFilesPopup(state, path, ends, count, 0);
                    break;
                }
                if (command->kind == Prog_CommandKind_FilesPopupOpen) {
                    // Its hotkey, or a click on the separator after the open crumb, closes it again.
                    for (u32 i = 0; i < count && want == UINT32_MAX; ++i) if (ends[i] == (command->target ? command->target : shownEnd)) want = i;
                    if (!command->target && want == UINT32_MAX && count) want = count - 1;
                    if (state->filesOpen && (!command->target || want == open)) {
                        want = UINT32_MAX;
                        Prog__CloseFilesPopup(state);
                    }
                } else if (open != UINT32_MAX) {
                    want = command->kind == Prog_CommandKind_FilesPopupPrev ? (open ? open - 1 : UINT32_MAX) : (open + 1 < count ? open + 1 : UINT32_MAX);
                }
                if (want != UINT32_MAX) Prog__OpenFilesPopup(state, path, ends, count, want);
            } break;
            case Prog_CommandKind_FilesPopupActivate: {
                if (!state->filesOpen || !state->filesListed) break;
                u32 *rows = ArenaPushArray(&state->frameArena, Max(state->filesCount, (u64)1), u32);
                u32 found = Prog_FilesMatches(state, rows);
                u64 row = command->row != UINT64_MAX ? command->row : state->filesHighlight < found ? rows[state->filesHighlight] : UINT64_MAX;
                if (row >= state->filesCount) break;
                const P_File *file = &state->filesItems[row].file;
                Prog_GoToItem item = { .path = Prog_JoinPath(&state->frameArena, state->filesFolder, file->name), .file = file->kind != P_FileKind_Directory };
                Prog__CloseFilesPopup(state);
                Prog__GoToOpen(state, item);
            } break;
            case Prog_CommandKind_FilesPopupClose: Prog__CloseFilesPopup(state); break;
            case Prog_CommandKind_CopyVersion: {
                PlatformClipboardSetText(S(LANTERN_VERSION));
                Prog_Notify(state, Prog_NoticeKind_Info, S("version.copied"), Tr("Version copied"), StrFormat(&state->frameArena, TrF("%S is on the clipboard."), S(LANTERN_VERSION)));
            } break;
            case Prog_CommandKind_ToggleFolders:
            case Prog_CommandKind_ToggleFiles: {
                if (command->kind == Prog_CommandKind_ToggleFolders) state->hideFolders = !state->hideFolders;
                else state->hideFiles = !state->hideFiles;
                Prog_ApplyFilter(state, false);
            } break;
            case Prog_CommandKind_CopySelection: {
                // The inspector's selected text, while it has some, rather than the files.
                String selected;
                // Not from the quick actions' button, row 1, which stands for the menu's Copy of the items.
                if (!command->row && Prog_InspectorSelection(state, &state->frameArena, &selected)) PlatformClipboardSetText(selected);
                else Prog__FileCommand(state, command->kind);
            } break;
            case Prog_CommandKind_CutSelection:
            case Prog_CommandKind_Paste:
            case Prog_CommandKind_Trash:
            case Prog_CommandKind_SelectionDelete:
            case Prog_CommandKind_Duplicate:
            case Prog_CommandKind_CompressZip:
            case Prog_CommandKind_Compress7z:
            case Prog_CommandKind_CompressVideo:
            case Prog_CommandKind_ConvertAudio:
            case Prog_CommandKind_DownloadTorrent:
            case Prog_CommandKind_ExtractHere:
            case Prog_CommandKind_ExtractToFolder:
            case Prog_CommandKind_CopyAsPath:
            case Prog_CommandKind_CopyAsPathSmart:
            case Prog_CommandKind_PasteLink:
            case Prog_CommandKind_CreateFolder:
            case Prog_CommandKind_CreateFile: Prog__FileCommand(state, command->kind); break;
            case Prog_CommandKind_InspectorPlay: {
                // The shown audio or video file plays, or pauses and goes on where it is; one played to its end starts again.
                if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) break;
                String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
                P_Progress *progress = &state->playerProgress[state->playerSlot];
                b32 mine = (state->playerJob || state->videoJob) && state->playerHash == MapHashBytes(path.value, path.length);
                if (!mine) {
                    Prog__StartPlayer(state, path, 0);
                    break;
                }
                b32 pause = state->videoJob ? !state->videoPaused : !atomic_load(&progress->paused);
                atomic_store(&progress->paused, pause);
                if (state->videoJob) {
                    // The video's clock holds where it is while paused, and goes on from there.
                    u64 now = PlatformNowMicroseconds();
                    Prog_VideoClock(state, now);
                    state->videoPaused = pause;
                    state->videoClockBase = state->videoClock;
                    state->videoClockAt = state->videoHeardAt = now;
                }
            } break;
            case Prog_CommandKind_InspectorSaveCover: {
                // With 1, the covers of the folder's or the selection's audio files, a picture for each that differs.
                if (command->row == 1) {
                    if (state->bulk.count && !Prog_Distant(state)) {
                        Prog__FileJobOp(state, Prog_JobKind_Transfer, state->bulk.paths, state->bulk.count, Prog_ParentPath(state->bulk.paths[0]), false, (String){0}, Prog_TransferOp_ExtractCover);
                    }
                    break;
                }
                if (state->focusedRow >= state->directory.count || !state->previewTags.cover.length || Prog_Distant(state)) break;
                String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
                if (StrIsEqual(path, state->previewPath)) Prog__FileJobOp(state, Prog_JobKind_Transfer, &path, 1, state->directory.path, false, (String){0}, Prog_TransferOp_ExtractCover);
            } break;
            case Prog_CommandKind_InspectorTagEdit: {
                // A file's tag, the folder converted audio goes into, or a tag several files share, as Prog_TagFieldFolder tells; not one too
                // long to edit.
                u32 field = (u32)command->row + 1, bulk = field >= Prog_TagFieldBulk ? field - Prog_TagFieldBulk : UINT32_MAX;
                b32 known = field <= Prog_AudioTagCount ? state->previewTags.read : field == Prog_TagFieldFolder || (bulk < Prog_AudioTagCount && state->bulk.count);
                if (!known || !state->previewPath.length || Prog__TagFieldLocked(state, field)) break;
                if (state->tagField) Prog_EndTagEdit(state, true);
                state->tagField = (u8)field;
                state->tagPathLength = (u32)Min(state->previewPath.length, sizeof(state->tagPath));
                MemCopy(state->tagPath, state->previewPath.value, state->tagPathLength);
                // Its whole value selected, to be typed over or added to; one the files differ in starts empty.
                String value = field <= Prog_AudioTagCount ? state->previewTags.values[field - 1]
                             : field == Prog_TagFieldFolder ? Prog_AudioFolder(Prog__InspectorConvertFormat(state), StrMake((const char *)state->audioFolder, state->audioFolderLength))
                                                            : state->bulk.values[bulk];
                state->tagEdit = (Prog_TextEdit){0};
                Prog__EditReplace(&state->tagEdit, (const u8 *)value.value, (u32)Min(value.length, (u64)sizeof(state->tagEdit.text)));
                state->tagEdit.anchor = 0;
                state->tagBefore = state->tagEdit;
            } break;
            case Prog_CommandKind_InspectorAudioFormat: Prog_SetOption(state, Prog_Option_AudioFormat, (i32)command->row); break;
            case Prog_CommandKind_InspectorCopyDetail: {
                String value = StrMake((const char *)state->detailCopy, state->detailCopyLength);
                if (!value.length) break;
                PlatformClipboardSetText(value);
                // A long one, as lyrics, shows its start, so that the notice stays small and still says where it went.
                String shown = Prog_CutUtf8(value, 160);
                if (shown.length < value.length) shown = StrFormat(&state->frameArena, "%S…", shown);
                Prog_Notify(state, Prog_NoticeKind_Info, S("detail.copied"), Tr("Copied"), StrFormat(&state->frameArena, TrF("%S is on the clipboard."), shown));
            } break;
            case Prog_CommandKind_InspectorPickCover: {
                if (Prog_Distant(state) || state->pickingCover) break;
                if (command->row) Prog_PickCover(state, state->bulk.paths, state->bulk.count);
                else if (state->previewPath.length && Prog_AudioHoldsCover(state->previewPath)) Prog_PickCover(state, &state->previewPath, 1);
            } break;
            case Prog_CommandKind_InspectorMute:
            case Prog_CommandKind_InspectorVolume: {
                // A video's speaker is its own, its sound off until it turns it on; setting how loud turns it on.
                b32 video = state->focusedRow < state->directory.count && Prog_IsVideo(state->directory.entries[state->focusedRow].file.name);
                b32 *off = video ? NULL : &state->audioMuted;
                if (command->kind == Prog_CommandKind_InspectorMute) {
                    if (video) state->videoUnmuted = !state->videoUnmuted;
                    else *off = !*off;
                } else {
                    if (video) state->videoUnmuted = true;
                    else *off = false;
                    Prog_SetOption(state, Prog_Option_AudioVolume, (i32)Min(command->target, (u64)100));
                }
                b32 muted = video ? !state->videoUnmuted : state->audioMuted;
                atomic_store(&state->playerVolume, muted ? 0u : state->audioVolume);
            } break;
            case Prog_CommandKind_TorrentDrop: {
                if (command->row >= state->torrents.header.count) break;
                String line = state->torrents.v[command->row];
                Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
                String path = StrCopy(&state->frameArena, StrFromTo(line, 0, (i64)tab.value));
                if (Prog_TorrentSlot(state, path) == UINT32_MAX) Prog__NoteTorrent(state, path, (String){0}, false);
            } break;
            case Prog_CommandKind_InspectorTorrentToggle: {
                // All of them untick once they all are ticked, and tick otherwise.
                const Prog_TorrentInfo *torrent = &state->torrent;
                if (!state->torrentSkip) break;
                if (command->row < torrent->fileCount) {
                    state->torrentSkip[command->row] = !state->torrentSkip[command->row];
                } else if (command->row == UINT64_MAX) {
                    b32 all = true;
                    for (u32 i = 0; i < torrent->fileCount; ++i) all &= torrent->files[i].pad || !state->torrentSkip[i];
                    for (u32 i = 0; i < torrent->fileCount; ++i) if (!torrent->files[i].pad) state->torrentSkip[i] = (b8)all;
                }
            } break;
            case Prog_CommandKind_InspectorSeek: {
                if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) break;
                String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
                // A video holds the frame it shows until the one there is decoded.
                Prog__StartPlayer(state, path, command->target);
            } break;
            case Prog_CommandKind_InspectorSeekBack:
            case Prog_CommandKind_InspectorSeekForward: {
                // Five seconds either way in the file that plays, not past its ends.
                if (state->focusedRow >= state->directory.count || !Prog_IsPlayable(state->directory.entries[state->focusedRow].file.name)) break;
                String path = Prog_JoinPath(&state->frameArena, state->directory.path, state->directory.entries[state->focusedRow].file.name);
                if ((!state->playerJob && !state->videoJob) || state->playerHash != MapHashBytes(path.value, path.length)) break;
                u64 at = state->videoJob ? state->videoClock : atomic_load(&state->playerProgress[state->playerSlot].doneBytes), length = (u64)(state->previewSeconds * 1000);
                u64 target = Prog_SeekTarget(at, length, command->kind == Prog_CommandKind_InspectorSeekBack);
                Prog__StartPlayer(state, path, target);
            } break;
            case Prog_CommandKind_InspectorVideoCodec: Prog_SetOption(state, Prog_Option_VideoCodec, (i32)command->row); break;
            case Prog_CommandKind_InspectorVideoQuality: Prog_SetOption(state, Prog_Option_VideoQuality, (i32)state->videoQuality + (command->row ? 1 : -1)); break;
            case Prog_CommandKind_SelectionRestore: {
                // Only the bin's items have somewhere to go back to.
                if (state->loading || !P_IsTrashFolder(state->directory.path)) break;
                String *paths = NULL;
                u64 count = Prog__SelectedPaths(state, &state->frameArena, &paths);
                if (count) Prog__FileJob(state, Prog_JobKind_Restore, paths, count, state->directory.path, false, (String){0});
            } break;
            case Prog_CommandKind_TrashRestoreAll: {
                // The bin shown, else the system drive's.
                String bin = P_IsTrashFolder(state->directory.path) ? state->directory.path : P_TrashFolder(&state->frameArena);
                Prog__FileJob(state, Prog_JobKind_Restore, NULL, 0, bin, false, (String){0});
            } break;
            case Prog_CommandKind_EmptyTrash: {
                // Asked first, as a permanent delete is: by the system where it asks itself, else here.
                if (P_EmptyTrashAsks() || state->noTrashConfirm) {
                    String bin = P_TrashFolder(&state->frameArena);
                    Prog__FileJob(state, Prog_JobKind_EmptyTrash, &bin, 1, bin, !state->noTrashConfirm, (String){0});
                    break;
                }
                ArenaClear(&state->confirmArena);
                state->confirmPaths = ArenaPushArray(&state->confirmArena, 1, String);
                state->confirmPaths[0] = P_TrashFolder(&state->confirmArena);
                state->confirmCount = 1;
                state->confirmEmptyTrash = state->confirmingDelete = true;
                state->filtering = false;
            } break;
            case Prog_CommandKind_DeleteConfirm:
            case Prog_CommandKind_DeleteCancel: {
                if (state->confirmingDelete && command->kind == Prog_CommandKind_DeleteConfirm) {
                    Prog__FileJob(state, state->confirmEmptyTrash ? Prog_JobKind_EmptyTrash : Prog_JobKind_Delete, state->confirmPaths, state->confirmCount,
                                  state->confirmEmptyTrash ? state->confirmPaths[0] : state->directory.path, false, (String){0});
                }
                state->confirmingDelete = state->confirmEmptyTrash = false;
                state->confirmCount = 0;
                ArenaClear(&state->confirmArena);
            } break;
            case Prog_CommandKind_DragSelection: if (!state->dragging && !state->loading) state->dragRequested = true; break;
            default: InvalidPath;
        }
    }
    state->commandFirst = NULL;
    state->commandLast = NULL;
    // Groups held by a menu or a drag come once they are done, but not while folders are still being measured, whose last measure groups them.
    if (state->sortPending && !Prog__SortByTotals(state) && !state->measureJob) Prog__RegroupByTotals(state);
    // A view of another kind, as a zoom to the icons, shows a tree's nested items or leaves them out.
    if (state->directory.tree && state->treeNested != Prog_TreeShowsNested(state)) Prog_ApplyFilter(state, false);
    // Files dragged onto the window go into the folder under the pointer, else into the folder of the panel under it.
    u32 dropPanel = Prog_PanelIndex(state, state->hasHoverRow ? state->hoverPanel : state->pointerPanel);
    if (dropPanel != UINT32_MAX) Prog__UsePanel(state, dropPanel);
    String drop = state->loading ? (String){0} : state->directory.path;
    b32 intoPanel = drop.length && !StrIsEqual(drop, Prog_ThisPC), onFile = false;
    if (!state->loading && state->hasHoverRow && state->hoverRow < state->directory.count) {
        const Prog_Entry *entry = &state->directory.entries[state->hoverRow];
        // A dragged folder cannot take itself; a program or a script takes the files to start with, as in Explorer.
        b32 runs = Prog__RunsDropped(entry) && !Prog_Distant(state);
        String path = Prog_JoinPath(&state->frameArena, state->directory.path, entry->file.name);
        if ((entry->file.kind == P_FileKind_Directory || runs) && !Prog__Dragged(state, path)) {
            drop = path;
            intoPanel = false;
            onFile = runs;
        }
    }
    Prog__UsePanel(state, state->activePanel);
    if (state->dropPlace.length) drop = state->dropPlace, intoPanel = false, onFile = false;
    // Nothing goes into what is being dragged, nor into a folder inside it.
    for (u64 i = 0; state->dragging && drop.length && i < state->draggedCount; ++i) {
        if (Prog__EqualFolded(drop, state->draggedPaths[i]) || Prog__IsUnder(drop, state->draggedPaths[i])) drop = (String){0}, intoPanel = false;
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
        Prog__UsePanel(state, into);
        if (!StrIsEqual(spring, state->directory.path)) Prog_RequestDirectory(state, spring, true, 0);
        Prog__UsePanel(state, state->activePanel);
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
        if (count && StrIsEqual(state->filesFolder, Prog_ThisPC)) Prog__CrumbStart(state, path, &there);
        for (u32 i = 0; i < count && !there; ++i) there = StrIsEqual(Prog__CrumbFolder(path, ends[i]), state->filesFolder);
        if (!there) Prog__CloseFilesPopup(state);
    }
    // Files dropped where the system leaves them to Lantern go as a paste does, with its progress, questions about taken names and undo.
    String dropFolder = {0};
    b32 dropMove = false;
    ArrayStr dropped = P_TakeDroppedFiles(&state->frameArena, &dropFolder, &dropMove);
    if (dropped.header.count) {
        Prog__FileJob(state, Prog_JobKind_Transfer, dropped.v, dropped.header.count, dropFolder, dropMove, (String){0});
        changed = true;
    }
    // What the system's shell dropped into a panel's folder, as items dragged out of an archive, is selected once its listing holds it, as a
    // paste's is.
    ArrayStr landed = P_TakeShellDropped(&state->frameArena, &dropFolder);
    if (landed.header.count) {
        u32 current = state->currentPanel;
        for (u32 panel = 0; panel < state->panelCount; ++panel) {
            Prog__UsePanel(state, panel);
            if (!Prog__SamePath(state->directory.path, dropFolder)) continue;
            ArenaClear(&state->pickArena);
            state->pickNames = (ArrayStr){0};
            for (u64 i = 0; i < landed.header.count; ++i) ArrayPush(&state->pickArena, state->pickNames, StrCopy(&state->pickArena, landed.v[i]));
        }
        Prog__UsePanel(state, current);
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
        Prog__UsePanel(state, inList ? state->activePanel : i);
        Prog__UpdatePreview(state);
    }
    Prog__UsePanel(state, state->activePanel);
    Prog__DropUnseen(state);
    Prog__UpdateBulk(state);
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
    b32 running = Prog__AnyMeasuring(state);
    for (u32 i = 0; i < Prog_TransferSlots; ++i) running |= state->transfers[i].job != NULL;
    if (running) Prog_WakeAt(state, PlatformNowMicroseconds() + Prog_ProgressMicroseconds);
    return changed;
}

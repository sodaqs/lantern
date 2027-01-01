// The commands: their texts, when each can be done, and the queue the views put them in. What each does is its feature's (App/RunCommands.c runs them).

#define Prog_CommandsTable
#include "Meta/Commands.meta.h"

function u64 Prog_PanelId(const Prog_State *state)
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
    command->panel = Prog_PanelId(state);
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

// Whether `kind` would do anything now, which the palette dims the rows of those that would not; commands this does not know of always can.
function b32 Prog_CommandAvailable(const Prog_State *state, Prog_CommandKind kind)
{
    b32 item = !state->loading && (state->selectedCount || (state->hasFocus && state->focusedRow < state->directory.count));
    b32 focused = !state->loading && state->hasFocus && state->focusedRow < state->directory.count;
    u64 order[Prog_MaxPanels];
    u32 panels = Prog_PanelsInOrder(state, 0, order, 0);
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
        case Prog_CommandKind_InspectorUsageShowInFolder: return Prog_UsageHasChoice(state);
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

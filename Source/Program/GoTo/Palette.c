// The command palette's rows, and the keys of the palettes.

// The palette's groups and their commands. Quick holds the starred commands, Prog_State.quickCommands, which their own groups then leave out.
#define Prog__PaletteGroup(name) ((u32)Prog_CommandKind_Count + (u32)Prog_CommandGroup_##name)
global const u16 Prog_PaletteTree[] = {
    Prog__PaletteGroup(Quick),
    Prog__PaletteGroup(Folder),
    Prog_CommandKind_ToggleCursorSelection, Prog_CommandKind_OpenFocused, Prog_CommandKind_OpenInTab, Prog_CommandKind_OpenInRightSplit,
    Prog_CommandKind_OpenInBottomSplit, Prog_CommandKind_OpenInWindow, Prog_CommandKind_CopySelection, Prog_CommandKind_CutSelection, Prog_CommandKind_Paste,
    Prog_CommandKind_PasteLink,
    Prog_CommandKind_Trash, Prog_CommandKind_SelectionDelete, Prog_CommandKind_SelectionRestore, Prog_CommandKind_TrashRestoreAll,
    Prog_CommandKind_EmptyTrash, Prog_CommandKind_Duplicate, Prog_CommandKind_CompressZip, Prog_CommandKind_Compress7z, Prog_CommandKind_ExtractHere, Prog_CommandKind_ExtractToFolder, Prog_CommandKind_CompressVideo, Prog_CommandKind_ConvertAudio, Prog_CommandKind_DownloadTorrent, Prog_CommandKind_GitPull, Prog_CommandKind_Undo, Prog_CommandKind_Redo, Prog_CommandKind_Rename, Prog_CommandKind_SelectionInspect,
    Prog_CommandKind_SelectionCopyPrevPanel, Prog_CommandKind_SelectionCopyNextPanel, Prog_CommandKind_SelectionMovePrevPanel,
    Prog_CommandKind_SelectionMoveNextPanel, Prog_CommandKind_CopyAsPath, Prog_CommandKind_CopyAsPathSmart, Prog_CommandKind_OpenContainingPath, Prog_CommandKind_OpenContainingPathInTab,
    Prog_CommandKind_OpenRelativePath, Prog_CommandKind_OpenRelativePathInTab,
    Prog_CommandKind_CalcDirsContents, Prog_CommandKind_CreateFile, Prog_CommandKind_CreateFolder, Prog_CommandKind_ToggleFolders, Prog_CommandKind_ToggleFiles,
    Prog_CommandKind_TypesPopupOpen, Prog_CommandKind_FilesPopupOpen, Prog_CommandKind_FilesPopupPrev, Prog_CommandKind_FilesPopupNext,
    Prog_CommandKind_EditPath, Prog_CommandKind_ConnectToServer, Prog_CommandKind_PathMenu, Prog_CommandKind_ToggleCompactPath, Prog_CommandKind_ToggleBreadcrumbs, Prog_CommandKind_StartFilter, Prog_CommandKind_ToggleExpandFolder, Prog_CommandKind_StartExpandedSearch, Prog_CommandKind_ApplyFilter, Prog_CommandKind_RemoveFilter,
    Prog_CommandKind_ToggleFilterPin, Prog_CommandKind_Refresh, Prog_CommandKind_Back, Prog_CommandKind_Forward, Prog_CommandKind_Up,
    Prog_CommandKind_BookmarksToggle,
    Prog__PaletteGroup(View),
    Prog_CommandKind_ZoomIn, Prog_CommandKind_ZoomOut, Prog_CommandKind_ViewDetails, Prog_CommandKind_ViewList, Prog_CommandKind_ViewColumns,
    Prog_CommandKind_ViewMediumIcons, Prog_CommandKind_ViewLargeIcons, Prog_CommandKind_ViewXLIcons, Prog_CommandKind_ToggleMillerColumns, Prog_CommandKind_ToggleTreeView,
    Prog_CommandKind_OpenInTree, Prog_CommandKind_CloseInTree, Prog_CommandKind_OpenAllInTree, Prog_CommandKind_CloseAllInTree, Prog_CommandKind_GroupByNone,
    Prog_CommandKind_GroupByType, Prog_CommandKind_GroupByDateModified, Prog_CommandKind_GroupBySize, Prog_CommandKind_GroupByName, Prog_CommandKind_GroupByDateCreated,
    Prog_CommandKind_GroupByDateAccessed, Prog_CommandKind_GroupByItemCount, Prog_CommandKind_GroupByDateDeleted, Prog_CommandKind_GroupByOriginalLocation,
    Prog_CommandKind_GroupByFreeSpace, Prog_CommandKind_GroupByFileSystem, Prog_CommandKind_GroupByPercentFull, Prog_CommandKind_GroupByVolumeUsage,
    Prog_CommandKind_GroupByFolderUsage, Prog_CommandKind_GroupCollapseAll, Prog_CommandKind_GroupExpandAll, Prog_CommandKind_FolderViewToggle, Prog_CommandKind_FolderViewCycle,
    Prog_CommandKind_SizeAllColumnsToFit, Prog_CommandKind_CycleFolderSort,
    Prog__PaletteGroup(Sort),
    Prog_CommandKind_SortByName, Prog_CommandKind_SortBySize, Prog_CommandKind_SortByDateCreated, Prog_CommandKind_SortByDateModified,
    Prog_CommandKind_SortByDateAccessed, Prog_CommandKind_SortByItemCount, Prog_CommandKind_SortByType, Prog_CommandKind_SortByDateDeleted,
    Prog_CommandKind_SortByOriginalLocation, Prog_CommandKind_SortByFreeSpace, Prog_CommandKind_SortByPercentFull, Prog_CommandKind_SortByFileSystem,
    Prog_CommandKind_PaletteToggleDetails,
    Prog__PaletteGroup(Inspector),
    Prog_CommandKind_TogglePreview, Prog_CommandKind_InspectorToggleDetails, Prog_CommandKind_InspectorChangeLayout, Prog_CommandKind_InspectorIncreaseContentsSize,
    Prog_CommandKind_InspectorDecreaseContentsSize, Prog_CommandKind_InspectorToggleWordWrap, Prog_CommandKind_InspectorToggleLineNumbers,
    Prog_CommandKind_InspectorToggleWhitespace, Prog_CommandKind_InspectorToggleHex, Prog_CommandKind_InspectorToggleUsage, Prog_CommandKind_InspectorUsageRescan, Prog_CommandKind_InspectorUsageShowInFolder, Prog_CommandKind_InspectorPlay, Prog_CommandKind_InspectorMute, Prog_CommandKind_InspectorSeekBack, Prog_CommandKind_InspectorSeekForward, Prog_CommandKind_InspectorSaveCover, Prog_CommandKind_InspectorStartFilter, Prog_CommandKind_InspectorStartFind, Prog_CommandKind_InspectorToggleImageGrid,
    Prog_CommandKind_InspectorToggleImageMinimap, Prog_CommandKind_InspectorToggleImageScale, Prog_CommandKind_InspectorScaleImageUp,
    Prog_CommandKind_InspectorScaleImageDown,
    Prog__PaletteGroup(Panels),
    Prog_CommandKind_SplitRight, Prog_CommandKind_SplitBottom, Prog_CommandKind_PanelEvenSiblings, Prog_CommandKind_PanelEvenAll, Prog_CommandKind_PanelSwap, Prog_CommandKind_PanelResetLayout, Prog_CommandKind_TogglePanelZoom, Prog_CommandKind_ToggleHideUI, Prog_CommandKind_PanelSelectNext, Prog_CommandKind_PanelSelectPrev, Prog_CommandKind_PanelLeft, Prog_CommandKind_PanelRight, Prog_CommandKind_PanelUp,
    Prog_CommandKind_PanelDown,
    Prog__PaletteGroup(Tabs),
    Prog_CommandKind_TabNew, Prog_CommandKind_TabClose, Prog_CommandKind_TabDuplicate, Prog_CommandKind_TabShiftLeft, Prog_CommandKind_TabShiftRight, Prog_CommandKind_TabCloseOthers, Prog_CommandKind_TabCloseLeftTabs,
    Prog_CommandKind_TabCloseRightTabs, Prog_CommandKind_TabCloseAll, Prog_CommandKind_TabReopen, Prog_CommandKind_TabSelectNext, Prog_CommandKind_TabSelectPrev, Prog_CommandKind_TabSelect1,
    Prog_CommandKind_TabSelect2, Prog_CommandKind_TabSelect3, Prog_CommandKind_TabSelect4, Prog_CommandKind_TabSelect5, Prog_CommandKind_TabSelect6,
    Prog_CommandKind_TabSelect7, Prog_CommandKind_TabSelect8, Prog_CommandKind_TabSelectLast, Prog_CommandKind_TabMenu, Prog_CommandKind_TabList,
    Prog__PaletteGroup(GoTo),
    Prog_CommandKind_GoToSelectInPanel, Prog_CommandKind_GoToBack, Prog_CommandKind_GoToForward, Prog_CommandKind_GoToUp,
    Prog__PaletteGroup(Misc),
    Prog_CommandKind_ToggleQuickAccess, Prog_CommandKind_StartQuickAccessFilter, Prog_CommandKind_FocusSidebar, Prog_CommandKind_GoTo, Prog_CommandKind_GoToAnywhere, Prog_CommandKind_CommandPalette, Prog_CommandKind_QuickCommandsOpen, Prog_CommandKind_ContextMenu,
    Prog_CommandKind_ConsoleOpen, Prog_CommandKind_WindowMinimize, Prog_CommandKind_ToggleFullscreen, Prog_CommandKind_OpenSettings, Prog_CommandKind_LanguageCreate, Prog_CommandKind_BookmarksClear, Prog_CommandKind_FolderViewsClear,
    Prog_CommandKind_RecentsClear, Prog_CommandKind_PlacesShowHidden, Prog_CommandKind_PlacesRestore, Prog_CommandKind_GroupNew, Prog_CommandKind_GroupsRestore, Prog_CommandKind_NoticeDismiss, Prog_CommandKind_NoticesUnmuteAll, Prog_CommandKind_NewWindow, Prog_CommandKind_WindowClose,
    Prog_CommandKind_LayoutsSave, Prog_CommandKind_LayoutsLoad, Prog_CommandKind_ExplorerOpen, Prog_CommandKind_SetupOpen, Prog_CommandKind_CopyVersion,
    Prog_CommandKind_QuickAccessIncreaseViewport, Prog_CommandKind_QuickAccessDecreaseViewport, Prog_CommandKind_PanelIncreaseViewport, Prog_CommandKind_PanelDecreaseViewport,
    Prog_CommandKind_PanelInspectorIncreaseViewport, Prog_CommandKind_PanelInspectorDecreaseViewport,
    Prog_CommandKind_CheckForUpdates, Prog_CommandKind_UpdateInstall,
    Prog__PaletteGroup(Options),
    Prog_CommandKind_OpenOptions, Prog_CommandKind_IncreaseFontSize, Prog_CommandKind_DecreaseFontSize, Prog_CommandKind_ResetFontSize, Prog_CommandKind_IncreaseSpacing,
    Prog_CommandKind_DecreaseSpacing, Prog_CommandKind_ToggleFileExtension, Prog_CommandKind_ToggleHidden, Prog_CommandKind_ToggleSystemFiles, Prog_CommandKind_ToggleRecents,
    Prog_CommandKind_ToggleSortRecents,
    Prog__PaletteGroup(Rename),
    Prog_CommandKind_RenameInsertIncrementalID, Prog_CommandKind_RenameInsertCurrentDate, Prog_CommandKind_RenameInsertCreateDate,
    Prog_CommandKind_RenameInsertModifiedDate, Prog_CommandKind_RenamePrev, Prog_CommandKind_RenameNext,
    Prog__PaletteGroup(Text),
    Prog_CommandKind_TextMoveLeft, Prog_CommandKind_TextExtendLeft, Prog_CommandKind_TextMoveRight, Prog_CommandKind_TextExtendRight,
    Prog_CommandKind_TextMoveLeftWord, Prog_CommandKind_TextExtendLeftWord, Prog_CommandKind_TextMoveRightWord, Prog_CommandKind_TextExtendRightWord,
    Prog_CommandKind_TextMoveHome, Prog_CommandKind_TextExtendHome, Prog_CommandKind_TextMoveEnd, Prog_CommandKind_TextExtendEnd, Prog_CommandKind_TextDeleteLeft,
    Prog_CommandKind_TextDeleteLeftWord, Prog_CommandKind_TextDeleteRight, Prog_CommandKind_TextDeleteRightWord, Prog_CommandKind_TextSelectAll,
    Prog_CommandKind_TextCopySelection, Prog_CommandKind_TextCutSelection, Prog_CommandKind_TextPaste, Prog_CommandKind_TextUppercase, Prog_CommandKind_TextLowercase,
    Prog_CommandKind_TextAutocomplete, Prog_CommandKind_TextUndo, Prog_CommandKind_TextRedo, Prog_CommandKind_TextDeleteLeftToSpace, Prog_CommandKind_TextDeleteToStart, Prog_CommandKind_TextDeleteToEnd, Prog_CommandKind_TextSwapCharacters,
    Prog_CommandKind_TextSwapWords, Prog_CommandKind_TextUppercaseWord, Prog_CommandKind_TextLowercaseWord, Prog_CommandKind_TextCapitalizeWord,
    Prog__PaletteGroup(Scroll),
    Prog_CommandKind_ScrollSelectPrev, Prog_CommandKind_ScrollSelectNext, Prog_CommandKind_ScrollSelectLeft, Prog_CommandKind_ScrollSelectRight,
    Prog_CommandKind_ScrollSelectFirst, Prog_CommandKind_ScrollSelectLast, Prog_CommandKind_ScrollScrollSelectUp, Prog_CommandKind_ScrollScrollSelectDown,
    Prog_CommandKind_ScrollCenterCamera, Prog_CommandKind_ScrollMoveCursorPrev, Prog_CommandKind_ScrollMoveCursorNext, Prog_CommandKind_ScrollMoveCursorLeft,
    Prog_CommandKind_ScrollMoveCursorRight, Prog_CommandKind_ScrollExtendSelectPrev, Prog_CommandKind_ScrollExtendSelectNext, Prog_CommandKind_ScrollExtendSelectLeft,
    Prog_CommandKind_ScrollExtendSelectRight, Prog_CommandKind_ScrollExtendSelectFirst, Prog_CommandKind_ScrollExtendSelectLast,
    Prog_CommandKind_ScrollScrollExtendSelectUp, Prog_CommandKind_ScrollScrollExtendSelectDown, Prog_CommandKind_SelectAll,
};
static_assert((u32)Prog_CommandKind_Count + (u32)Prog_CommandGroup_Count <= UINT16_MAX, "commands and groups fit Prog_PaletteTree");

// Whether the palette's group `group` is easing shut, whose rows are listed until it has.
function b32 Prog__PaletteFolding(const Prog_State *state, u32 group)
{
    return state->palette.easeStart && state->palette.easeFolding && state->palette.easeGroup == group;
}

// Opens or closes the palette's group `group`, easing its rows into sight or out of it.
function void Prog_PaletteFold(Prog_State *state, u32 group, b32 open)
{
    b32 wasOpen = !(state->palette.folded & (1u << group));
    if (wasOpen == open) return;
    state->palette.folded = open ? (u16)(state->palette.folded & ~(1u << group)) : (u16)(state->palette.folded | (1u << group));
    state->palette.easeStart = PlatformNowMicroseconds();
    state->palette.easeGroup = (u8)group;
    state->palette.easeFolding = !open;
}

// Opens the palette over the window in `mode`, with nothing typed and its first row lit.
function void Prog_OpenPalette(Prog_State *state, Prog_PaletteMode mode)
{
    state->palette.open = true;
    state->palette.mode = (u8)mode;
    state->palette.text = (Prog_TextEdit){0};
    state->palette.highlight = 0;
    state->palette.wheeled = false;
    state->palette.wheelRows = 0;
}

function void Prog_ClosePalette(Prog_State *state)
{
    state->palette.open = false;
    state->palette.wheelRows = 0;
}

// Closes the palette, and Go To in a window of its own too.
function void Prog_CloseGoTo(Prog_State *state)
{
    Prog_ClosePalette(state);
    state->goTo.apart = false;
}

// Lights `row` of the palette's list, or with a list of `count` rows that is shorter now, its last one.
function void Prog_LightRow(Prog_State *state, u32 row, u32 count) { state->palette.highlight = count ? Min(row, count - 1) : 0; }

// Scrolls the palette's list of `count` rows, of which `visible` fit, to the one lit, unless the wheel scrolled it last.
function void Prog_RevealLit(Prog_State *state, u32 count, u32 visible)
{
    u32 lit = state->palette.highlight, *scroll = &state->palette.scroll;
    if (!state->palette.wheeled && lit < *scroll) *scroll = lit;
    if (!state->palette.wheeled && lit >= *scroll + visible) *scroll = lit - visible + 1;
    *scroll = count > visible ? Min(*scroll, count - visible) : 0;
}

// The command named `name`, or None.
function Prog_CommandKind Prog_CommandNamed(String name)
{
    for (u32 kind = Prog_CommandKind_None + 1; kind < Prog_CommandKind_Count; ++kind) if (StrIsEqual(Prog_Commands[kind].name, name)) return (Prog_CommandKind)kind;
    return Prog_CommandKind_None;
}

function b32 Prog_IsQuick(const Prog_State *state, Prog_CommandKind kind)
{
    for (u64 i = 0; i < state->palette.quickCommands.header.count; ++i) if (StrIsEqual(state->palette.quickCommands.v[i], Prog_Commands[kind].name)) return true;
    return false;
}

// The palette's Quick group before anything is starred: the most used commands.
function void Prog_DefaultQuick(Prog_State *state)
{
    local_persist const String quick[] = {
        SInit("ToggleExpandFolder"), SInit("TogglePreview"), SInit("SplitRight"), SInit("SplitBottom"), SInit("TabNew"), SInit("TabClose"), SInit("OpenOptions"), SInit("ToggleHidden"),
    };
    Prog_SetList(&state->palette.quickArena, &state->palette.quickCommands, quick, CArrayCount(quick));
}

// The palette's rows: with nothing typed, each group's title and the commands of the groups open;
// otherwise the commands the text finds by the score of their label and description, best first, then those only their search words find.
// `out` has room for Prog_MaxPaletteRows; returns how many it holds.
function u32 Prog_PaletteMatches(const Prog_State *state, Prog_PaletteRow *out)
{
    String text = Prog_EditText(&state->palette.text);
    Scratch scratch = GetScratch();
    String other = Prog_OtherLayout(scratch.arena, text);
    i32 scores[Prog_MaxPaletteRows];
    u32 count = 0, group = 0;
    // The tree, with the starred commands in Quick, its first group, and out of their own.
    u16 items[CArrayCount(Prog_PaletteTree) + 64];
    u32 itemCount = 0;
    for (u32 i = 0; i < CArrayCount(Prog_PaletteTree); ++i) {
        u32 item = Prog_PaletteTree[i];
        if (item < Prog_CommandKind_Count && Prog_IsQuick(state, (Prog_CommandKind)item)) continue;
        // Quick Commands shows that group alone, open.
        if (state->palette.quick && item != Prog__PaletteGroup(Quick)) continue;
        items[itemCount++] = (u16)item;
        for (u64 q = 0; item == Prog__PaletteGroup(Quick) && q < state->palette.quickCommands.header.count && q < 64; ++q) {
            Prog_CommandKind kind = Prog_CommandNamed(state->palette.quickCommands.v[q]);
            if (kind && Prog_Commands[kind].label.length) items[itemCount++] = (u16)kind;
        }
    }
    for (u32 i = 0; i < itemCount; ++i) {
        u32 item = items[i];
        if (item >= Prog_CommandKind_Count) {
            group = item - Prog_CommandKind_Count;
            if (!text.length && !state->palette.quick) out[count++] = (Prog_PaletteRow){ (u8)group, Prog_CommandKind_None };
            continue;
        }
        if (!Prog_CommandApplies((Prog_CommandKind)item)) continue;
        if (!text.length) {
            if (state->palette.quick || !(state->palette.folded & (1u << group)) || Prog__PaletteFolding(state, group)) out[count++] = (Prog_PaletteRow){ (u8)group, (u16)item };
            continue;
        }
        // The English label, tooltip and aliases find a command in any language, and so does what was typed with the other keyboard layout on.
        String label = Prog_CommandLabel((Prog_CommandKind)item), tooltip = Prog_CommandTooltip((Prog_CommandKind)item);
        i32 score = Prog_PaletteScore(label, tooltip, text, other, NULL, NULL);
        if (!StrIsEqual(label, Prog_Commands[item].label) || !StrIsEqual(tooltip, Prog_Commands[item].tooltip)) {
            score = Max(score, Prog_PaletteScore(Prog_Commands[item].label, Prog_Commands[item].tooltip, text, other, NULL, NULL));
        }
        if (score <= 0) {
            if (!Prog_FilterMatch(Prog_Commands[item].aliases, text, NULL) && !(other.length && Prog_FilterMatch(Prog_Commands[item].aliases, other, NULL))) continue;
            score = INT32_MIN;
        }
        u32 at = count++;
        for (; at && scores[at - 1] < score; --at) {
            out[at] = out[at - 1];
            scores[at] = scores[at - 1];
        }
        out[at] = (Prog_PaletteRow){ (u8)group, (u16)item };
        scores[at] = score;
    }
    ReleaseScratch(scratch);
    return count;
}

// After the typed text changes, the first row is highlighted, but Go To may have none.
function void Prog__KeepHighlight(Prog_State *state)
{
    state->palette.highlight = state->palette.mode == Prog_PaletteMode_GoTo ? Prog__GoToFirstRow(state) : 0;
}

// An event for the palette, which takes the keyboard and the wheel while it is open, here or in Go To's own window.
function void Prog_PaletteInput(Prog_State *state, PlatformEvent *event, u64 order)
{
    // A key that alone neither types nor moves, a modifier or one without a code such as Caps Lock, leaves the list as it is.
    b32 modifier = event->key == Key_None || event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
    if (event->kind == PlatformEventKind_Text || (event->kind == PlatformEventKind_KeyDown && !modifier)) state->palette.keyed = true;
    // The wheel scrolls the list three rows a notch, leaving the highlight where it is until the keyboard moves it; over a slider
    // that takes the wheel, it is the slider's alone. The list's end is kept when it is built.
    if (event->kind == PlatformEventKind_MouseWheel && state->palette.mode != Prog_PaletteMode_Tabs) {
        UI_Block *hot = UI_Find(UI->hotKey);
        if (hot && FlagExists(hot->flags, UI_Flag_TakesWheel) && !FlagExists(hot->flags, UI_Flag_Floating)) return;
        // A turn of less than a row waits for the rest of it, rather than moving a whole row each step.
        f32 turn = state->options.reverseScroll ? -1.0f : 1.0f;
        // A turn the other way starts afresh, rather than first taking back what was left of the last one.
        f32 step = event->wheelY * 3 * turn;
        if (step * state->palette.wheelRows < 0) state->palette.wheelRows = 0;
        state->palette.wheelRows += step;
        i64 rows = (i64)state->palette.wheelRows;
        state->palette.wheelRows -= (f32)rows;
        u32 *scroll = state->palette.mode == Prog_PaletteMode_GoTo ? &state->goTo.scroll : &state->palette.scroll;
        *scroll = (u32)Max((i64)*scroll - rows, (i64)0);
        // Only a turn that moved the list keeps it from following the highlight.
        if (rows) state->palette.wheeled = true;
        return;
    }
    if (event->kind == PlatformEventKind_Text || (event->kind == PlatformEventKind_KeyDown && !modifier)) state->palette.wheeled = false, state->palette.wheelRows = 0;
    if (event->kind == PlatformEventKind_Text) {
        Prog_EditInsert(&state->palette.text, event->codepoint);
        Prog__KeepHighlight(state);
        Prog__GoToExpandVariables(state);
    } else if (event->kind == PlatformEventKind_KeyDown) {
        Prog_PaletteRow matches[Prog_MaxPaletteRows];
        u32 tabs[Prog_MaxTabs + 1];
        b32 goTo = state->palette.mode == Prog_PaletteMode_GoTo;
        u32 count = 0;
        String folder = {0};
        Prog_GoToItem *found = goTo ? Prog_GoToMatches(state, &count, &folder) : NULL;
        u32 layouts[Prog_MaxLayouts];
        if (!goTo && state->palette.mode == Prog_PaletteMode_Layouts) count = Prog_LayoutMatches(state, layouts);
        else if (!goTo && state->palette.mode == Prog_PaletteMode_Fonts) count = Prog_FontMatches(state, ArenaPushArray(&state->frameArena, state->settings.fontCount + 1, u32));
        else if (!goTo) count = state->palette.mode == Prog_PaletteMode_Tabs ? Prog_TabMatches(state, tabs) : Prog_PaletteMatches(state, matches);
        u32 version = state->palette.text.version;
        // Go To's own hotkeys, such as Alt+Left for its back button.
        const Prog_Hotkey *own = goTo ? Prog_FindHotkey(state, Prog_HotkeyScope_GoTo, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super)) : NULL;
        if (own) {
            // Select In Panel runs the highlighted row as Ctrl+Enter does.
            if (own->command == Prog_CommandKind_GoToSelectInPanel && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, UINT64_MAX, 0, order)->mods = KeyMod_Control;
            else if (!event->isRepeat || !Prog_Commands[own->command].noRepeat) Prog_QueueCommand(state, own->command, 0, 0, order);
            return;
        }
        // Alt+E, which expands a folder in the lists, searches the drives as well, and again only the short list.
        if (goTo && event->key == Key_E && (event->mods & KeyMod_Alt) && !(event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Super))) {
            state->goTo.drives = !state->goTo.drives;
            state->palette.highlight = 0;
            state->goTo.scroll = 0;
            state->swallowText = true;
            return;
        }
        // Tab goes on to the next folder down the list and Shift+Tab back up, around the ends; the character the key also types is
        // not typed.
        b32 tab = event->key == Key_Tab && !(event->mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Super));
        if (goTo && tab) {
            state->swallowText = true;
            for (u32 step = 1; step <= count; ++step) {
                u32 at = (event->mods & KeyMod_Shift) ? (state->palette.highlight + count - step % count) % count : (state->palette.highlight + step) % count;
                if (found[at].file) continue;
                state->palette.highlight = at;
                state->palette.wheeled = false;
                state->palette.wheelRows = 0;
                break;
            }
            return;
        }
        // Right at the end of the text goes into the highlighted folder; anywhere else it moves the caret.
        b32 atEnd = state->palette.text.cursor == state->palette.text.length && state->palette.text.anchor == state->palette.text.cursor;
        if (goTo && event->key == Key_Right && !(event->mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Shift | KeyMod_Super)) && atEnd &&
            state->palette.highlight < count && !found[state->palette.highlight].file) {
            Prog_GoToExpand(state, Prog_GoToResolved(state, found[state->palette.highlight].path));
            return;
        }
        // Autocomplete in Go To puts the highlighted folder in the box, to go on into it.
        const Prog_Hotkey *boxKey = goTo ? Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super)) : NULL;
        if (boxKey && boxKey->command == Prog_CommandKind_TextAutocomplete) {
            state->swallowText = true;
            if (state->palette.highlight < count && !found[state->palette.highlight].file) Prog_GoToExpand(state, Prog_GoToResolved(state, found[state->palette.highlight].path));
            return;
        }
        // Its own hotkeys close it again.
        if (goTo && (event->key == Key_F4 || (event->key == Key_P && (event->mods & KeyMod_Control) && !(event->mods & KeyMod_Shift)))) {
            Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, order);
            return;
        }
        // With nothing typed, Right opens the highlighted group and Left closes the group of the highlighted row, moving to its title.
        b32 tree = state->palette.mode == Prog_PaletteMode_Commands && !state->palette.text.length && state->palette.highlight < count;
        if (tree && (event->key == Key_Right || event->key == Key_Left)) {
            Prog_PaletteRow at = matches[state->palette.highlight];
            if (event->key == Key_Right && at.kind == Prog_CommandKind_None) Prog_PaletteFold(state, at.group, true);
            if (event->key == Key_Left) {
                Prog_PaletteFold(state, at.group, false);
                // Quick commands have no group titles, so the walk stops at the first row.
                while (state->palette.highlight && matches[state->palette.highlight].kind != Prog_CommandKind_None) --state->palette.highlight;
            }
            return;
        }
        // Escape closes at once, with the text typed, which Ctrl+U clears instead.
        if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, order);
        else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_PaletteRun, UINT64_MAX, 0, order)->mods = event->mods;
        // The command list wraps around; Go To stops at its ends.
        else if (event->key == Key_Up || Prog_ListCursorKey(state, event) < 0) state->palette.highlight = state->palette.highlight && state->palette.highlight != UINT32_MAX ? state->palette.highlight - 1 : (count && !goTo ? count - 1 : 0);
        else if (event->key == Key_Down || Prog_ListCursorKey(state, event) > 0) state->palette.highlight = state->palette.highlight + 1 < count ? state->palette.highlight + 1 : (goTo && count ? count - 1 : 0);
        else if ((event->key == (state->palette.mode == Prog_PaletteMode_Tabs ? Key_A : Key_P)) && (event->mods & KeyMod_Control) && (event->mods & KeyMod_Shift)) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, order);
        else Prog_EditKey(state, &state->palette.text, event);
        if (state->palette.text.version != version) Prog__KeepHighlight(state), Prog__GoToExpandVariables(state);
    }
}

// The input of Go To's own window: the palette's, and another window taking the keyboard, which closes it.
function void Prog_HandleGoToInput(Prog_State *state, PlatformEventList events)
{
    u64 order = 0;
    for (PlatformEvent *event = events.first; event; event = event->next) {
        ++order;
        if (event->kind == PlatformEventKind_FocusChanged && !event->focused) Prog_QueueCommand(state, Prog_CommandKind_PaletteClose, 0, 0, order);
        if (event->kind == PlatformEventKind_Text && state->swallowText) {
            state->swallowText = false;
            continue;
        }
        if (event->kind == PlatformEventKind_KeyDown) state->swallowText = false;
        Prog_PaletteInput(state, event, order);
    }
}

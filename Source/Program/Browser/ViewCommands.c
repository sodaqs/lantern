// What the commands that say how a folder is listed do: its sort, groups, view, tree, columns and filter.

function void Prog_OnFolderViewToggle(Prog_State *state, const Prog_Command *command) { Prog_ToggleFolderView(state); }

// A folder kept by one above it starts as one kept by none.
function void Prog_OnFolderViewCycle(Prog_State *state, const Prog_Command *command)
{
    if (!state->tab.directory.path.length) return;
    Prog_ViewSettings kept;
    Prog_ViewScope scope = Prog_FolderViewScope(state, state->tab.directory.path, &kept, NULL);
    Prog_SetFolderViewScope(state, scope == Prog_ViewScope_Folder ? Prog_ViewScope_Tree : scope == Prog_ViewScope_Tree ? Prog_ViewScope_None : Prog_ViewScope_Folder);
}

function void Prog_OnFolderViewScope(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_ViewScope_Inherited) Prog_SetFolderViewScope(state, (Prog_ViewScope)command->row);
}

function void Prog_OnFolderViewsClear(Prog_State *state, const Prog_Command *command) { Prog_ClearFolderViews(state); }

function void Prog_OnSort(Prog_State *state, const Prog_Command *command)
{
    // A new sort starts with the biggest and newest first, names and types from A; the same sort again turns it around.
    if (command->row < Prog_Sort_Count) {
        b32 alphabetic = Prog_SortByText(command->row);
        state->tab.descending = state->tab.sort == command->row ? !state->tab.descending : !alphabetic;
        state->tab.sort = (u8)command->row;
        Prog_Reload(state);
    }
}

function void Prog_OnSortBy(Prog_State *state, const Prog_Command *command)
{
    local_persist const Prog_Sort sorts[] = { Prog_Sort_Name, Prog_Sort_Size, Prog_Sort_Created, Prog_Sort_Modified, Prog_Sort_Accessed, Prog_Sort_Items, Prog_Sort_Type,
                                              Prog_Sort_Deleted, Prog_Sort_Original, Prog_Sort_FreeSpace, Prog_Sort_PercentFull, Prog_Sort_FileSystem };
    static_assert(Prog_CommandKind_SortByFileSystem - Prog_CommandKind_SortByName + 1 == CArrayCount(sorts), "a sort for every Sort By command");
    Prog_Command sort = *command;
    sort.row = (u64)sorts[command->kind - Prog_CommandKind_SortByName];
    Prog_OnSort(state, &sort);
}

function void Prog_OnCycleFolderSort(Prog_State *state, const Prog_Command *command)
{
    state->tab.folderSort = (u8)((state->tab.folderSort + 1) % Prog_FolderSort_Count);
    Prog_Reload(state);
}

function void Prog_OnToggleHidden(Prog_State *state, const Prog_Command *command)
{
    state->tab.showHidden = !state->tab.showHidden;
    Prog_Reload(state);
}

function void Prog_OnZoom(Prog_State *state, const Prog_Command *command)
{
    u32 zoom = Prog_ZoomStepped(state->tab.zoom, command->kind == Prog_CommandKind_ZoomIn);
    if (zoom != state->tab.zoom) { state->tab.zoom = zoom; state->panel.revealFocus = true; }
}

function void Prog_OnViewDetails(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = 0;
    state->panel.revealFocus = true;
}

function void Prog_OnZoomSet(Prog_State *state, const Prog_Command *command)
{
    if (command->row <= Prog_ZoomMax) { state->tab.zoom = (u32)command->row; state->panel.revealFocus = true; }
}

function void Prog_OnViewList(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = Prog_ZoomList;
    state->panel.revealFocus = true;
}

function void Prog_OnViewColumns(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = Prog_ZoomColumns;
    state->panel.revealFocus = true;
}

function void Prog_OnViewMediumIcons(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = Prog_ZoomIcons;
    state->panel.revealFocus = true;
}

function void Prog_OnViewLargeIcons(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = Prog_ZoomLarge;
    state->panel.revealFocus = true;
}

function void Prog_OnViewXLIcons(Prog_State *state, const Prog_Command *command)
{
    state->tab.zoom = Prog_ZoomXL;
    state->panel.revealFocus = true;
}

function void Prog_OnToggleMillerColumns(Prog_State *state, const Prog_Command *command)
{
    state->panel.miller = !state->panel.miller;
    state->panel.revealFocus = true;
}

function void Prog_OnToggleTreeView(Prog_State *state, const Prog_Command *command)
{
    // Turned off, it folds everything, which turning it on again starts from.
    state->tab.tree = !state->tab.tree;
    if (!state->tab.tree) Prog_SetList(&state->tab.treeArena, &state->tab.treeOpen, NULL, 0), Prog_SetList(&state->tab.treeAllArena, &state->tab.treeAll, NULL, 0);
    state->panel.revealFocus = true;
    Prog_Reload(state);
}

function void Prog_OnTree(Prog_State *state, const Prog_Command *command) { Prog_TreeCommand(state, (Prog_CommandKind)command->kind); }

function void Prog_OnTreeToggle(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading || command->row >= state->tab.directory.count || state->tab.directory.entries[command->row].file.kind != P_FileKind_Directory) return;
    Prog_TreeToggle(state, state->tab.directory.entries[command->row].file.name);
}

function void Prog_OnGroupBy(Prog_State *state, const Prog_Command *command)
{
    // Those of the bin and This PC only there, whatever hotkey asks.
    if (!Prog_CommandAvailable(state, (Prog_CommandKind)command->kind)) return;
    // Another grouping starts with every group shown.
    state->tab.groupBy = (u8)Prog_GroupingOf((Prog_CommandKind)command->kind);
    Prog_SetList(&state->tab.groupArena, &state->tab.groupsFolded, NULL, 0);
    Prog_ApplyFilter(state, false);
    state->panel.revealFocus = true;
}

function void Prog_OnGroupFoldAll(Prog_State *state, const Prog_Command *command)
{
    if (state->panel.loading || !state->tab.groupCount) return;
    Scratch scratch = GetScratch();
    String *labels = ArenaPushArray(scratch.arena, state->tab.groupCount, String);
    for (u32 g = 0; g < state->tab.groupCount; ++g) labels[g] = state->tab.groups[g].label;
    Prog_SetList(&state->tab.groupArena, &state->tab.groupsFolded, labels, command->kind == Prog_CommandKind_GroupCollapseAll ? state->tab.groupCount : 0);
    ReleaseScratch(scratch);
    Prog_ApplyFilter(state, false);
    state->panel.revealFocus = true;
}

function void Prog_OnGroupToggle(Prog_State *state, const Prog_Command *command)
{
    if (!state->panel.loading && command->row < state->tab.groupCount) Prog_GroupToggle(state, (u32)command->row);
}

function void Prog_OnGroupFoldSettle(Prog_State *state, const Prog_Command *command)
{
    state->browser.groupEaseStart = 0;
    Prog_ApplyFilter(state, false);
}

function void Prog_OnColumnEdit(Prog_State *state, const Prog_Command *command) { Prog_EditColumns(state, command->kind, command->row, command->target); }

// Fitting measures the values, which the next build of the header does.
function void Prog_OnColumnFit(Prog_State *state, const Prog_Command *command) { state->browser.fitColumn = (u32)command->row + 1; }

function void Prog_OnSizeAllColumnsToFit(Prog_State *state, const Prog_Command *command) { state->browser.fitColumn = UINT32_MAX; }

function void Prog_OnStartFilter(Prog_State *state, const Prog_Command *command)
{
    // After a press on the inspector's text, its own box finds in it, as Select All selects it; in hex it finds bytes.
    if (state->preview.textFocus && state->preview.shown && state->preview.text.length && !state->files.renaming) {
        Prog_QueueCommand(state, state->preview.hex ? Prog_CommandKind_InspectorStartFilter : Prog_CommandKind_InspectorStartFind, 0, 0, command->inputOrder);
        return;
    }
    if (!state->files.renaming) {
        state->panel.filtering = true;
        state->tab.filter.anchor = 0;
        state->tab.filter.cursor = state->tab.filter.length;
    }
}

function void Prog_OnFilterCaret(Prog_State *state, const Prog_Command *command)
{
    if (!state->files.renaming) {
        state->panel.filtering = true;
        Prog_EditClick(&state->tab.filter, (u32)command->row, command->mods, command->pressCount);
    }
}

function void Prog_OnToggleExpandFolder(Prog_State *state, const Prog_Command *command)
{
    // Both toggle: the search ends as it started, back to the folder's own items with the filter kept.
    b32 expand = !state->tab.expanded;
    state->tab.expanded = expand;
    Prog_Reload(state);
    if (command->kind == Prog_CommandKind_StartExpandedSearch && expand && !state->files.renaming) {
        state->panel.filtering = true;
        state->tab.filter.anchor = 0;
        state->tab.filter.cursor = state->tab.filter.length;
    }
}

function void Prog_OnApplyFilter(Prog_State *state, const Prog_Command *command) { state->panel.filtering = false; }

function void Prog_OnRemoveFilter(Prog_State *state, const Prog_Command *command)
{
    Prog_ClearFilter(state);
    Prog_ApplyFilter(state, false);
    state->panel.revealFocus = true;
}

function void Prog_OnToggleFilterPin(Prog_State *state, const Prog_Command *command) { state->tab.filterSticky = !state->tab.filterSticky; }

function void Prog_OnTypesPopupOpen(Prog_State *state, const Prog_Command *command)
{
    // Its hotkey closes it again.
    if (state->browser.typesOpen || state->panel.loading) {
        state->browser.typesOpen = false;
        return;
    }
    Prog_CloseMenu(state);
    state->browser.typesOpen = true;
    state->browser.typesSearch.length = state->browser.typesSearch.cursor = state->browser.typesSearch.anchor = 0;
    ++state->browser.typesSearch.version;
    state->browser.typesHighlight = 0;
    state->browser.typesListing = 0;
    Prog_GatherTypes(state);
}

function void Prog_OnTypesPopupClose(Prog_State *state, const Prog_Command *command) { state->browser.typesOpen = false; }

function void Prog_OnTypesToggle(Prog_State *state, const Prog_Command *command)
{
    // Checked types are the ones shown; none checked shows every type.
    if (command->kind == Prog_CommandKind_TypesToggle && command->row < state->browser.typeCount) Prog_ToggleType(&state->tab.types, state->browser.typeNames[command->row]);
    if (command->kind != Prog_CommandKind_TypesToggle) state->tab.types.length = 0;
    for (u32 t = 0; command->kind == Prog_CommandKind_TypesToggleAll && t < state->browser.typeCount; ++t) Prog_ToggleType(&state->tab.types, state->browser.typeNames[t]);
    Prog_ApplyFilter(state, false);
    if (command->target) state->browser.typesOpen = false;
}

function void Prog_OnToggleKinds(Prog_State *state, const Prog_Command *command)
{
    if (command->kind == Prog_CommandKind_ToggleFolders) state->tab.hideFolders = !state->tab.hideFolders;
    else state->tab.hideFiles = !state->tab.hideFiles;
    Prog_ApplyFilter(state, false);
}

// The bin and This PC have groups of their own.
function b32 Prog_CanGroupBy(const Prog_State *state, Prog_CommandKind kind) { return Prog_GroupingApplies(state->tab.directory.path, Prog_GroupingOf(kind)); }
function b32 Prog_HasFilter(const Prog_State *state, Prog_CommandKind kind) { return state->tab.filter.length || state->panel.filtering; }
function b32 Prog_HasFolderViews(const Prog_State *state, Prog_CommandKind kind) { return state->browser.folderViews.header.count != 0; }

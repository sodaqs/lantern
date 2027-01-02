// What the commands that say how a folder is listed do: its sort, groups, view, tree, columns and filter.

function void Prog_OnFolderViewToggle(Prog_State *state, const Prog_Command *command) { Prog_ToggleFolderView(state); }

// A folder kept by one above it starts as one kept by none.
function void Prog_OnFolderViewCycle(Prog_State *state, const Prog_Command *command)
{
    if (!state->directory.path.length) return;
    Prog_ViewSettings kept;
    Prog_ViewScope scope = Prog_FolderViewScope(state, state->directory.path, &kept, NULL);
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
        state->descending = state->sort == command->row ? !state->descending : !alphabetic;
        state->sort = (u8)command->row;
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
    state->folderSort = (u8)((state->folderSort + 1) % Prog_FolderSort_Count);
    Prog_Reload(state);
}

function void Prog_OnToggleHidden(Prog_State *state, const Prog_Command *command)
{
    state->showHidden = !state->showHidden;
    Prog_Reload(state);
}

function void Prog_OnZoom(Prog_State *state, const Prog_Command *command)
{
    u32 zoom = Prog_ZoomStepped(state->zoom, command->kind == Prog_CommandKind_ZoomIn);
    if (zoom != state->zoom) { state->zoom = zoom; state->revealFocus = true; }
}

function void Prog_OnViewDetails(Prog_State *state, const Prog_Command *command)
{
    state->zoom = 0;
    state->revealFocus = true;
}

function void Prog_OnZoomSet(Prog_State *state, const Prog_Command *command)
{
    if (command->row <= Prog_ZoomMax) { state->zoom = (u32)command->row; state->revealFocus = true; }
}

function void Prog_OnViewList(Prog_State *state, const Prog_Command *command)
{
    state->zoom = Prog_ZoomList;
    state->revealFocus = true;
}

function void Prog_OnViewColumns(Prog_State *state, const Prog_Command *command)
{
    state->zoom = Prog_ZoomColumns;
    state->revealFocus = true;
}

function void Prog_OnViewMediumIcons(Prog_State *state, const Prog_Command *command)
{
    state->zoom = Prog_ZoomIcons;
    state->revealFocus = true;
}

function void Prog_OnViewLargeIcons(Prog_State *state, const Prog_Command *command)
{
    state->zoom = Prog_ZoomLarge;
    state->revealFocus = true;
}

function void Prog_OnViewXLIcons(Prog_State *state, const Prog_Command *command)
{
    state->zoom = Prog_ZoomXL;
    state->revealFocus = true;
}

function void Prog_OnToggleMillerColumns(Prog_State *state, const Prog_Command *command)
{
    state->miller = !state->miller;
    state->revealFocus = true;
}

function void Prog_OnToggleTreeView(Prog_State *state, const Prog_Command *command)
{
    // Turned off, it folds everything, which turning it on again starts from.
    state->tree = !state->tree;
    if (!state->tree) Prog_SetList(&state->treeArena, &state->treeOpen, NULL, 0), Prog_SetList(&state->treeAllArena, &state->treeAll, NULL, 0);
    state->revealFocus = true;
    Prog_Reload(state);
}

function void Prog_OnTree(Prog_State *state, const Prog_Command *command) { Prog_TreeCommand(state, (Prog_CommandKind)command->kind); }

function void Prog_OnTreeToggle(Prog_State *state, const Prog_Command *command)
{
    if (state->loading || command->row >= state->directory.count || state->directory.entries[command->row].file.kind != P_FileKind_Directory) return;
    Prog_TreeToggle(state, state->directory.entries[command->row].file.name);
}

function void Prog_OnGroupBy(Prog_State *state, const Prog_Command *command)
{
    // Those of the bin and This PC only there, whatever hotkey asks.
    if (!Prog_CommandAvailable(state, (Prog_CommandKind)command->kind)) return;
    // Another grouping starts with every group shown.
    state->groupBy = (u8)Prog_GroupingOf((Prog_CommandKind)command->kind);
    Prog_SetList(&state->groupArena, &state->groupsFolded, NULL, 0);
    Prog_ApplyFilter(state, false);
    state->revealFocus = true;
}

function void Prog_OnGroupFoldAll(Prog_State *state, const Prog_Command *command)
{
    if (state->loading || !state->groupCount) return;
    Scratch scratch = GetScratch();
    String *labels = ArenaPushArray(scratch.arena, state->groupCount, String);
    for (u32 g = 0; g < state->groupCount; ++g) labels[g] = state->groups[g].label;
    Prog_SetList(&state->groupArena, &state->groupsFolded, labels, command->kind == Prog_CommandKind_GroupCollapseAll ? state->groupCount : 0);
    ReleaseScratch(scratch);
    Prog_ApplyFilter(state, false);
    state->revealFocus = true;
}

function void Prog_OnGroupToggle(Prog_State *state, const Prog_Command *command)
{
    if (!state->loading && command->row < state->groupCount) Prog_GroupToggle(state, (u32)command->row);
}

function void Prog_OnGroupFoldSettle(Prog_State *state, const Prog_Command *command)
{
    state->groupEaseStart = 0;
    Prog_ApplyFilter(state, false);
}

function void Prog_OnColumnEdit(Prog_State *state, const Prog_Command *command) { Prog_EditColumns(state, command->kind, command->row, command->target); }

// Fitting measures the values, which the next build of the header does.
function void Prog_OnColumnFit(Prog_State *state, const Prog_Command *command) { state->fitColumn = (u32)command->row + 1; }

function void Prog_OnSizeAllColumnsToFit(Prog_State *state, const Prog_Command *command) { state->fitColumn = UINT32_MAX; }

function void Prog_OnStartFilter(Prog_State *state, const Prog_Command *command)
{
    // After a press on the inspector's text, its own box finds in it, as Select All selects it; in hex it finds bytes.
    if (state->preview.textFocus && state->preview.shown && state->preview.text.length && !state->files.renaming) {
        Prog_QueueCommand(state, state->preview.hex ? Prog_CommandKind_InspectorStartFilter : Prog_CommandKind_InspectorStartFind, 0, 0, command->inputOrder);
        return;
    }
    if (!state->files.renaming) {
        state->filtering = true;
        state->filter.anchor = 0;
        state->filter.cursor = state->filter.length;
    }
}

function void Prog_OnFilterCaret(Prog_State *state, const Prog_Command *command)
{
    if (!state->files.renaming) {
        state->filtering = true;
        Prog_EditClick(&state->filter, (u32)command->row, command->mods, command->pressCount);
    }
}

function void Prog_OnToggleExpandFolder(Prog_State *state, const Prog_Command *command)
{
    // Both toggle: the search ends as it started, back to the folder's own items with the filter kept.
    b32 expand = !state->expanded;
    state->expanded = expand;
    Prog_Reload(state);
    if (command->kind == Prog_CommandKind_StartExpandedSearch && expand && !state->files.renaming) {
        state->filtering = true;
        state->filter.anchor = 0;
        state->filter.cursor = state->filter.length;
    }
}

function void Prog_OnApplyFilter(Prog_State *state, const Prog_Command *command) { state->filtering = false; }

function void Prog_OnRemoveFilter(Prog_State *state, const Prog_Command *command)
{
    Prog_ClearFilter(state);
    Prog_ApplyFilter(state, false);
    state->revealFocus = true;
}

function void Prog_OnToggleFilterPin(Prog_State *state, const Prog_Command *command) { state->filterSticky = !state->filterSticky; }

function void Prog_OnTypesPopupOpen(Prog_State *state, const Prog_Command *command)
{
    // Its hotkey closes it again.
    if (state->typesOpen || state->loading) {
        state->typesOpen = false;
        return;
    }
    Prog_CloseMenu(state);
    state->typesOpen = true;
    state->typesSearch.length = state->typesSearch.cursor = state->typesSearch.anchor = 0;
    ++state->typesSearch.version;
    state->typesHighlight = 0;
    state->typesListing = 0;
    Prog_GatherTypes(state);
}

function void Prog_OnTypesPopupClose(Prog_State *state, const Prog_Command *command) { state->typesOpen = false; }

function void Prog_OnTypesToggle(Prog_State *state, const Prog_Command *command)
{
    // Checked types are the ones shown; none checked shows every type.
    if (command->kind == Prog_CommandKind_TypesToggle && command->row < state->typeCount) Prog_ToggleType(&state->types, state->typeNames[command->row]);
    if (command->kind != Prog_CommandKind_TypesToggle) state->types.length = 0;
    for (u32 t = 0; command->kind == Prog_CommandKind_TypesToggleAll && t < state->typeCount; ++t) Prog_ToggleType(&state->types, state->typeNames[t]);
    Prog_ApplyFilter(state, false);
    if (command->target) state->typesOpen = false;
}

function void Prog_OnToggleKinds(Prog_State *state, const Prog_Command *command)
{
    if (command->kind == Prog_CommandKind_ToggleFolders) state->hideFolders = !state->hideFolders;
    else state->hideFiles = !state->hideFiles;
    Prog_ApplyFilter(state, false);
}

// The bin and This PC have groups of their own.
function b32 Prog_CanGroupBy(const Prog_State *state, Prog_CommandKind kind) { return Prog_GroupingApplies(state->directory.path, Prog_GroupingOf(kind)); }
function b32 Prog_HasFilter(const Prog_State *state, Prog_CommandKind kind) { return state->filter.length || state->filtering; }
function b32 Prog_HasFolderViews(const Prog_State *state, Prog_CommandKind kind) { return state->folderViews.header.count != 0; }

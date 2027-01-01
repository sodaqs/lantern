// What the commands of the sidebar do, its bookmarks, places and groups.

function void Prog_OnToggleQuickAccess(Prog_State *state, const Prog_Command *command)
{
    // Out of Hide UI, the sidebar comes back with the rest.
    state->sidebarHidden = state->uiHidden ? false : !state->sidebarHidden;
    state->uiHidden = false;
    if (state->sidebarHidden) state->sidebarFiltering = false;
}

function void Prog_OnFocusSidebar(Prog_State *state, const Prog_Command *command)
{
    if (state->sidebarKeys || state->renaming) {
        state->sidebarKeys = false;
        return;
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
        if (state->sidebarStops[i].title || !Prog_PathsEqual(state->sidebarStops[i].path, state->directory.path)) continue;
        Prog_SidebarGo(state, i);
        break;
    }
    state->sidebarReveal = true;
}

function void Prog_OnBookmarkMove(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= state->bookmarks.header.count) return;
    ArrayStr one = {0};
    ArrayPush(&state->frameArena, one, StrCopy(&state->frameArena, state->bookmarks.v[command->row]));
    Prog_PinBookmarks(state, &one, command->target);
}

function void Prog_OnStartQuickAccessFilter(Prog_State *state, const Prog_Command *command)
{
    Prog_CloseMenu(state);
    state->sidebarHidden = false;
    state->uiHidden = false;
    if (!state->sidebarFiltering) state->sidebarFilterBefore = state->sidebarFilter;
    state->sidebarFiltering = true;
    // The keyboard goes from the sidebar's rows to the box.
    state->sidebarKeys = false;
}

function void Prog_OnQuickAccessFilterRevert(Prog_State *state, const Prog_Command *command)
{
    state->sidebarFiltering = false;
    u32 version = state->sidebarFilter.version;
    state->sidebarFilter = state->sidebarFilterBefore;
    state->sidebarFilter.version = version + 1;
}

function void Prog_OnQuickAccessFilterApply(Prog_State *state, const Prog_Command *command)
{
    state->sidebarFiltering = false;
    // With the keyboard in the sidebar, it goes on to the first item found.
    if (state->sidebarKeys) {
        state->sidebarAtGroup = UINT32_MAX;
        state->sidebarReveal = true;
    }
}

function void Prog_OnQuickAccessFilterCancel(Prog_State *state, const Prog_Command *command)
{
    state->sidebarFiltering = false;
    state->groupsFilterFolded = 0;
    state->sidebarFilter.length = state->sidebarFilter.cursor = state->sidebarFilter.anchor = 0;
    ++state->sidebarFilter.version;
}

function void Prog_OnBookmarksToggle(Prog_State *state, const Prog_Command *command) { Prog_ToggleBookmark(state, state->directory.path); }

function void Prog_OnBookmarksClear(Prog_State *state, const Prog_Command *command)
{
    Prog_SetList(&state->bookmarkArena, &state->bookmarks, NULL, 0);
    Prog_SaveList(state, Prog_BookmarksFile, state->bookmarks);
}

function void Prog_OnSidebarOpen(Prog_State *state, const Prog_Command *command)
{
    String path = Prog_SidebarPath(state, (Prog_Group)command->row, command->target);
    if (!path.length) return;
    if (command->kind == Prog_CommandKind_SidebarOpenInTab) Prog_OpenTab(state, path, state->activeTab + 1, false);
    else if (!StrIsEqual(path, state->directory.path)) Prog_RequestDirectory(state, path, true, 0);
}

function void Prog_OnSidebarTreeToggle(Prog_State *state, const Prog_Command *command) { Prog_SidebarTreeToggle(state, (u32)command->row); }

function void Prog_OnToggleGroup(Prog_State *state, const Prog_Command *command)
{
    // While the filter shows every group, a fold lasts until it is cleared.
    if (state->sidebarFilter.length) {
        if (command->row < 32) state->groupsFilterFolded ^= 1u << command->row;
        return;
    }
    if (command->row < Prog_Group_Count) state->groupToggled[command->row] = !state->groupToggled[command->row];
    else Prog_UserGroupFold(state, (u32)(command->row - Prog_Group_Count));
}

function void Prog_OnRemoveBookmark(Prog_State *state, const Prog_Command *command)
{
    if (command->row < state->bookmarks.header.count) Prog_ToggleBookmark(state, state->bookmarks.v[command->row]);
}

// The sidebar grows by 24 pixels a press.
function void Prog_OnQuickAccessViewport(Prog_State *state, const Prog_Command *command)
{
    f32 step = command->kind == Prog_CommandKind_QuickAccessIncreaseViewport ? 24.0f : -24.0f;
    state->sidebarWidth = UI_Clamp((state->sidebarWidth > 0 ? state->sidebarWidth : Prog_SidebarDefault) + step, Prog_SidebarMin, Prog_SidebarMax);
}

function void Prog_OnResizeSidebar(Prog_State *state, const Prog_Command *command)
{
    state->sidebarWidth = UI_Clamp((f32)command->target / 1000.0f, Prog_SidebarMin, Prog_SidebarMax);
}

function void Prog_OnPlaceHiddenToggle(Prog_State *state, const Prog_Command *command) { Prog_TogglePlaceHidden(state, command->row); }
function void Prog_OnPlaceMove(Prog_State *state, const Prog_Command *command) { Prog_MovePlace(state, command->row, command->target); }
function void Prog_OnPlacesShowHidden(Prog_State *state, const Prog_Command *command) { state->placesShowHidden = !state->placesShowHidden; }
function void Prog_OnPlacesRestore(Prog_State *state, const Prog_Command *command) { Prog_RestorePlaces(state); }

function void Prog_OnGroupMove(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_SidebarGroupCount(state)) Prog_MoveGroup(state, (u32)command->row, (u32)command->target);
}

function void Prog_OnGroupNew(Prog_State *state, const Prog_Command *command)
{
    // Made at once, with its name in its title to be typed over, as a new folder's is; the sidebar shows to hold it.
    if (state->userGroupCount >= Prog_MaxUserGroups) return;
    Prog_UserGroupNew(state, Prog_NewGroupName(state));
    state->sidebarHidden = state->uiHidden = state->sidebarFiltering = false;
    state->sidebarFilter = (Prog_TextEdit){0};
    u32 group = state->userGroupCount - 1;
    Prog_BeginSidebarName(state, 1, group, 0, state->userGroups[group].name, (String){0});
}

function void Prog_OnGroupRename(Prog_State *state, const Prog_Command *command)
{
    if (command->row < Prog_Group_Count || command->row - Prog_Group_Count >= state->userGroupCount) return;
    u32 group = (u32)(command->row - Prog_Group_Count);
    Prog_BeginSidebarName(state, 1, group, 0, state->userGroups[group].name, (String){0});
}

function void Prog_OnSidebarRename(Prog_State *state, const Prog_Command *command)
{
    String path = Prog_SidebarPath(state, (Prog_Group)command->row, command->target);
    if (Prog_SidebarRenamable((Prog_Group)command->row, path) && !Prog_PinnedRow(state, (Prog_Group)command->row, command->target)) Prog_BeginSidebarName(state, 2, (u32)command->row, command->target, Prog_FolderName(path), path);
}

function void Prog_OnGroupDelete(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= Prog_Group_Count) Prog_UserGroupDelete(state, (u32)(command->row - Prog_Group_Count));
}

function void Prog_OnGroupItemRemove(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= Prog_Group_Count) Prog_UserGroupRemove(state, (u32)(command->row - Prog_Group_Count), command->target);
}

function void Prog_OnGroupItemMove(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= Prog_Group_Count) Prog_UserGroupMove(state, (u32)(command->row - Prog_Group_Count), command->target & UINT32_MAX, command->target >> 32);
}

function void Prog_OnGroupsRestore(Prog_State *state, const Prog_Command *command) { state->groupsOrdered = false; }

function b32 Prog_HasSidebar(const Prog_State *state, Prog_CommandKind kind) { return !state->sidebarHidden && !state->uiHidden; }
function b32 Prog_HasBookmarks(const Prog_State *state, Prog_CommandKind kind) { return state->bookmarks.header.count != 0; }

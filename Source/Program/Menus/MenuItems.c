// Lantern's own items and menus: what each holds and which are checked.

// The grouping a Group By command picks, Prog_GroupBy_Count for other commands.
function Prog_GroupBy Prog_GroupingOf(Prog_CommandKind kind)
{
    switch (kind) {
        case Prog_CommandKind_GroupByNone: return Prog_GroupBy_None;
        case Prog_CommandKind_GroupByType: return Prog_GroupBy_Type;
        case Prog_CommandKind_GroupByDateModified: return Prog_GroupBy_Modified;
        case Prog_CommandKind_GroupBySize: return Prog_GroupBy_Size;
        case Prog_CommandKind_GroupByName: return Prog_GroupBy_Name;
        case Prog_CommandKind_GroupByDateCreated: return Prog_GroupBy_Created;
        case Prog_CommandKind_GroupByDateAccessed: return Prog_GroupBy_Accessed;
        case Prog_CommandKind_GroupByItemCount: return Prog_GroupBy_Items;
        case Prog_CommandKind_GroupByDateDeleted: return Prog_GroupBy_Deleted;
        case Prog_CommandKind_GroupByOriginalLocation: return Prog_GroupBy_Original;
        case Prog_CommandKind_GroupByFreeSpace: return Prog_GroupBy_FreeSpace;
        case Prog_CommandKind_GroupByFileSystem: return Prog_GroupBy_FileSystem;
        case Prog_CommandKind_GroupByPercentFull: return Prog_GroupBy_PercentFull;
        case Prog_CommandKind_GroupByVolumeUsage: return Prog_GroupBy_VolumeUsage;
        case Prog_CommandKind_GroupByFolderUsage: return Prog_GroupBy_FolderUsage;
        default: return Prog_GroupBy_Count;
    }
}

// The Group By commands a menu offers for the shown folder: the ones for every folder, then the bin's own there and This PC's there.
function u32 Prog_GroupingCommands(const Prog_State *state, u16 *kinds)
{
    u32 count = 0;
    local_persist const u16 all[] = { Prog_CommandKind_GroupByNone, Prog_CommandKind_GroupByName, Prog_CommandKind_GroupByType, Prog_CommandKind_GroupBySize,
                                      Prog_CommandKind_GroupByDateModified, Prog_CommandKind_GroupByDateCreated, Prog_CommandKind_GroupByDateAccessed,
                                      Prog_CommandKind_GroupByItemCount, Prog_CommandKind_GroupByVolumeUsage, Prog_CommandKind_GroupByFolderUsage,
                                      Prog_CommandKind_GroupByDateDeleted, Prog_CommandKind_GroupByOriginalLocation, Prog_CommandKind_GroupByFreeSpace,
                                      Prog_CommandKind_GroupByFileSystem, Prog_CommandKind_GroupByPercentFull };
    for (u32 i = 0; i < CArrayCount(all); ++i) {
        if (Prog_GroupingApplies(state->directory.path, Prog_GroupingOf((Prog_CommandKind)all[i]))) kinds[count++] = all[i];
    }
    return count;
}

// Whether a command that picks one of a set or turns something on stands for what the panel shows now, as the view, the sort and the
// grouping, which the view menu and the palette check; false for the rest.
function b32 Prog_CommandChecked(const Prog_State *state, Prog_CommandKind kind)
{
    u32 zoom = state->zoom;
    switch (kind) {
        case Prog_CommandKind_ViewDetails: return zoom == 0;
        case Prog_CommandKind_ViewList: return zoom == Prog_ZoomList;
        case Prog_CommandKind_ViewColumns: return zoom == Prog_ZoomColumns;
        case Prog_CommandKind_ViewMediumIcons: return zoom >= Prog_ZoomIcons && zoom < Prog_ZoomLarge;
        case Prog_CommandKind_ViewLargeIcons: return zoom >= Prog_ZoomLarge && zoom < Prog_ZoomXL;
        case Prog_CommandKind_ViewXLIcons: return zoom >= Prog_ZoomXL;
        case Prog_CommandKind_ToggleMillerColumns: return state->miller;
        case Prog_CommandKind_ToggleTreeView: return state->tree;
        case Prog_CommandKind_GroupByNone: case Prog_CommandKind_GroupByType: case Prog_CommandKind_GroupByDateModified: case Prog_CommandKind_GroupBySize:
        case Prog_CommandKind_GroupByName: case Prog_CommandKind_GroupByDateCreated: case Prog_CommandKind_GroupByDateAccessed: case Prog_CommandKind_GroupByItemCount:
        case Prog_CommandKind_GroupByDateDeleted: case Prog_CommandKind_GroupByOriginalLocation: case Prog_CommandKind_GroupByFreeSpace:
        case Prog_CommandKind_GroupByFileSystem: case Prog_CommandKind_GroupByPercentFull: case Prog_CommandKind_GroupByVolumeUsage:
        case Prog_CommandKind_GroupByFolderUsage: return state->groupBy == Prog_GroupingOf(kind);
        case Prog_CommandKind_SortByName: return state->sort == Prog_Sort_Name;
        case Prog_CommandKind_SortBySize: return state->sort == Prog_Sort_Size;
        case Prog_CommandKind_SortByDateCreated: return state->sort == Prog_Sort_Created;
        case Prog_CommandKind_SortByDateModified: return state->sort == Prog_Sort_Modified;
        case Prog_CommandKind_SortByDateAccessed: return state->sort == Prog_Sort_Accessed;
        case Prog_CommandKind_SortByItemCount: return state->sort == Prog_Sort_Items;
        case Prog_CommandKind_SortByType: return state->sort == Prog_Sort_Type;
        case Prog_CommandKind_SortByDateDeleted: return state->sort == Prog_Sort_Deleted;
        case Prog_CommandKind_SortByOriginalLocation: return state->sort == Prog_Sort_Original;
        case Prog_CommandKind_SortByFreeSpace: return state->sort == Prog_Sort_FreeSpace;
        case Prog_CommandKind_SortByPercentFull: return state->sort == Prog_Sort_PercentFull;
        case Prog_CommandKind_SortByFileSystem: return state->sort == Prog_Sort_FileSystem;
        default: return false;
    }
}

// The folder of the crumb a path command carries, the length of its path in the crumbs' path, as a crumb's click does: the trail's while it
// goes on from the shown folder; 0 is This PC, before a drive's name.
function String Prog__CrumbTarget(Prog_State *state, u64 row)
{
    String trail = state->noTrail ? (String){0} : Prog_TrailText(state);
    String path = trail.length ? trail : state->directory.path;
    if (row == 0) return Prog_ThisPC;
    if (row == Prog_NetworkCrumb) return P_NetworkFolder();
    if (row > path.length) return (String){0};
    // A drive prefix needs its slash: "C:" is the drive's current directory, "C:/" its root.
    if (P_IsServerPath(path) && row == Prog_ServerRoot(path).length) return StrFromTo(path, 0, (i64)Min(row + 1, path.length));
    return StrFromTo(path, 0, (i64)(path.value[row - 1] == ':' ? row + 1 : row));
}

// Lantern's menus beside the views and tabs: the view, the folder's history, the tabs and everything else.
function void Prog__OpenProgramMenu(Prog_State *state, Prog_Command *command)
{
    Scratch scratch = GetScratch();
    u32 crumbs = command->kind == Prog_CommandKind_CrumbsMenu ? (u32)Min(command->row, (u64)UINT32_MAX - 64) : 0;
    u32 capacity = Max(Max(Prog_MaxTabs, (u32)state->history.header.count), crumbs) + 32, count = 0;
    Prog_MenuCommand *items = ArenaPushArray(scratch.arena, capacity, Prog_MenuCommand);
#define Prog__Item(...) (count < capacity ? (void)(items[count++] = (Prog_MenuCommand){ __VA_ARGS__ }) : (void)0)
    switch (command->kind) {
        case Prog_CommandKind_ViewMenu: {
            u16 kinds[] = { Prog_CommandKind_ViewDetails, Prog_CommandKind_ViewList, Prog_CommandKind_ViewColumns, Prog_CommandKind_ViewMediumIcons, Prog_CommandKind_ViewLargeIcons,
                            Prog_CommandKind_ViewXLIcons, Prog_CommandKind_None, Prog_CommandKind_ToggleMillerColumns, Prog_CommandKind_ToggleTreeView, Prog_CommandKind_None };
            for (u32 i = 0; i < CArrayCount(kinds); ++i) Prog__Item(.kind = kinds[i], .checked = Prog_CommandChecked(state, (Prog_CommandKind)kinds[i]));
            u16 groupings[Prog_GroupBy_Count];
            u32 groupingCount = Prog_GroupingCommands(state, groupings);
            for (u32 i = 0; i < groupingCount; ++i) Prog__Item(.kind = groupings[i], .checked = Prog_CommandChecked(state, (Prog_CommandKind)groupings[i]));
            if (state->groupCount) {
                Prog__Item(.kind = Prog_CommandKind_GroupCollapseAll);
                Prog__Item(.kind = Prog_CommandKind_GroupExpandAll);
            }
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_ZoomIn);
            Prog__Item(.kind = Prog_CommandKind_ZoomOut);
        } break;
        // The shown tab's: moving it, copies of it, and closing tabs.
        case Prog_CommandKind_TabMenu: {
            Prog__Item(.kind = Prog_CommandKind_TabShiftLeft, .icon = Icon_ChevronsLeft, .disabled = !Prog_CommandAvailable(state, Prog_CommandKind_TabShiftLeft));
            Prog__Item(.kind = Prog_CommandKind_TabShiftRight, .icon = Icon_ChevronsRight, .disabled = !Prog_CommandAvailable(state, Prog_CommandKind_TabShiftRight));
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_TabDuplicate, .icon = Icon_Copy);
            Prog__Item(.kind = Prog_CommandKind_NewWindow, .icon = Icon_AppWindow, .label = Tr("Duplicate Tab To New Window"));
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_TabClose, .icon = Icon_SquareX, .mouse = Tr("Middle Click"));
            u16 closers[] = { Prog_CommandKind_TabCloseOthers, Prog_CommandKind_TabCloseLeftTabs, Prog_CommandKind_TabCloseRightTabs, Prog_CommandKind_TabCloseAll };
            for (u32 i = 0; i < CArrayCount(closers); ++i) Prog__Item(.kind = closers[i], .icon = Icon_SquareX, .disabled = !Prog_CommandAvailable(state, (Prog_CommandKind)closers[i]));
        } break;
        // The path bar's crumbs left out for room, the nearest last, as they read.
        case Prog_CommandKind_CrumbsMenu: {
            String path;
            u64 shownEnd, *ends;
            u32 total = Prog_CrumbEnds(state, scratch.arena, &path, &shownEnd, &ends);
            b32 drive;
            Prog__CrumbStart(state, path, &drive);
            if (drive || StrIsEqual(state->directory.path, Prog_ThisPC)) Prog__Item(.kind = Prog_CommandKind_NavigatePrefix, .row = 0, .label = Tr("This PC"), .icon = Icon_Monitor);
            if (Prog_PathServer(path).length && P_NetworkFolder().length) Prog__Item(.kind = Prog_CommandKind_NavigatePrefix, .row = Prog_NetworkCrumb, .label = Tr("Network"), .icon = Icon_FolderFilled);
            for (u32 i = 0; i < total && i < command->row; ++i) {
                Prog__Item(.kind = Prog_CommandKind_NavigatePrefix, .row = ends[i], .label = Prog_CrumbLabel(state, path, ends[i], drive, i == 0), .icon = Icon_FolderFilled);
            }
        } break;
        case Prog_CommandKind_HistoryMenu: {
            // Newest first, as browsers list it.
            for (u64 i = state->history.header.count; i-- > 0;) Prog__Item(.kind = Prog_CommandKind_HistoryGo, .row = i, .label = state->history.v[i], .checked = i == state->historyAt);
        } break;
        // The inspector's: its details and a folder's disk usage, where it goes, then the bookmark and the kept view of the folder it shows, which
        // act on the inspector's own panel for that folder.
        case Prog_CommandKind_InspectorMenu: {
            const Prog_Entry *entry = !state->loading && state->hasFocus && state->focusedRow < state->directory.count ? &state->directory.entries[state->focusedRow] : NULL;
            b32 archive = entry && Prog_PreviewsArchive(state, entry);
            b32 measurable = entry && !archive && (entry->file.kind == P_FileKind_Directory || entry->file.kind == P_FileKind_Drive);
            b32 folder = entry && (entry->file.kind == P_FileKind_Directory || archive);
            if (entry) Prog__Item(.kind = Prog_CommandKind_InspectorToggleDetails, .icon = Icon_Info, .toggle = true, .checked = state->inspectorDetails);
            if (measurable) Prog__Item(.kind = Prog_CommandKind_InspectorToggleUsage, .icon = Icon_LayoutDashboard, .toggle = true, .checked = state->inspectorUsage);
            if (entry) Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_InspectorMenu, .label = Tr("Inspector Layout"), .disabled = true);
            const String layouts[Prog_InspectorLayout_Count] = { Tr("Automatic, by the room there is"), Tr("On the right"), Tr("Below") };
            const String layoutIcons[Prog_InspectorLayout_Count] = { Icon_PanelsTopLeft, Icon_PanelLeft, Icon_PanelTop };
            for (u32 i = 0; i < Prog_InspectorLayout_Count; ++i) {
                Prog__Item(.kind = Prog_CommandKind_InspectorSetLayout, .row = i, .label = layouts[i], .icon = layoutIcons[i], .toggle = true, .radio = true,
                           .checked = i == (u32)state->inspectorLayout);
            }
            // A folder's list shows in the inspector's own panel, whose folder its bookmark and kept view are; not while its disk usage shows.
            u32 owner = state->currentPanel, inner = folder && !(state->inspectorUsage && !archive) ? Prog_InspectorPanel(state, state->panels[owner].id, false) : UINT32_MAX;
            if (inner != UINT32_MAX) {
                u64 id = state->panels[inner].id;
                Prog__UsePanel(state, inner);
                String path = state->directory.path;
                b32 bookmarked = Prog_IsBookmarked(state, path);
                Prog_ViewSettings kept;
                Prog_ViewScope scope = path.length ? Prog_FolderViewScope(state, path, &kept, NULL) : Prog_ViewScope_None;
                Prog__UsePanel(state, owner);
                Prog__Item(.kind = Prog_CommandKind_None);
                Prog__Item(.kind = Prog_CommandKind_BookmarksToggle, .icon = Icon_Bookmark, .toggle = true, .checked = bookmarked, .disabled = (b8)!path.length, .panel = id);
                Prog__Item(.kind = Prog_CommandKind_FolderViewMenu, .label = Tr("Saved view settings"), .disabled = true);
                Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_None, .label = Tr("None"), .icon = Icon_LockKeyholeOpen, .toggle = true, .radio = true,
                           .checked = scope == Prog_ViewScope_None, .disabled = (b8)(!path.length || scope == Prog_ViewScope_Inherited), .panel = id);
                Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Folder, .label = Tr("This folder"), .icon = Icon_LockKeyhole, .toggle = true, .radio = true,
                           .checked = scope == Prog_ViewScope_Folder, .disabled = (b8)!path.length, .panel = id);
                Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Tree, .label = Tr("This folder and subfolders"), .icon = Icon_FolderTree, .toggle = true,
                           .radio = true, .checked = scope == Prog_ViewScope_Tree || scope == Prog_ViewScope_Inherited, .disabled = (b8)!path.length, .panel = id);
            }
        } break;
        // The panel's views, its splits, its tabs, the app, then what the listing shows.
        case Prog_CommandKind_PanelMenu: {
            Prog__Item(.kind = Prog_CommandKind_ToggleExpandFolder, .icon = Icon_FolderTree, .toggle = true, .checked = state->directory.expanded);
            Prog__Item(.kind = Prog_CommandKind_TogglePreview, .icon = Icon_ScanEye, .toggle = true, .checked = state->previewShown);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_SplitRight, .icon = Icon_UnfoldHorizontal);
            Prog__Item(.kind = Prog_CommandKind_SplitBottom, .icon = Icon_UnfoldVertical);
            Prog__Item(.kind = Prog_CommandKind_TogglePanelZoom, .icon = Icon_Maximize2, .toggle = true, .checked = state->zoomedPanel != 0);
            Prog__Item(.kind = Prog_CommandKind_ToggleHideUI, .icon = Icon_Eye, .toggle = true, .checked = state->uiHidden);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_TabNew, .icon = Icon_SquarePlus);
            Prog__Item(.kind = Prog_CommandKind_TabClose, .icon = Icon_SquareX, .mouse = Tr("Middle Click"));
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_OpenOptions, .icon = Icon_Settings);
            Prog__Item(.kind = Prog_CommandKind_CopyAsPath, .icon = Icon_Copy);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_ToggleHidden, .icon = Icon_Eye, .toggle = true, .checked = state->showHidden);
            Prog__Item(.kind = Prog_CommandKind_ToggleQuickAccess, .icon = Icon_PanelLeft, .toggle = true, .checked = !state->sidebarHidden);
            // The shown folder's bookmark and how its view is kept, which the toolbar no longer has buttons for.
            b32 folder = state->directory.path.length != 0;
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_BookmarksToggle, .icon = Icon_Bookmark, .toggle = true, .checked = Prog_IsBookmarked(state, state->directory.path), .disabled = (b8)!folder);
            Prog_ViewSettings kept;
            Prog_ViewScope scope = folder ? Prog_FolderViewScope(state, state->directory.path, &kept, NULL) : Prog_ViewScope_None;
            Prog__Item(.kind = Prog_CommandKind_FolderViewMenu, .label = Tr("Saved view settings"), .disabled = true);
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_None, .label = Tr("None"), .icon = Icon_LockKeyholeOpen, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_None, .disabled = (b8)(!folder || scope == Prog_ViewScope_Inherited));
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Folder, .label = Tr("This folder"), .icon = Icon_LockKeyhole, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_Folder, .disabled = (b8)!folder);
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Tree, .label = Tr("This folder and subfolders"), .icon = Icon_FolderTree, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_Tree || scope == Prog_ViewScope_Inherited, .disabled = (b8)!folder);
        } break;
        // A server's in the sidebar.
        case Prog_CommandKind_ServerMenu: {
            const Prog_Server *server = Prog_SavedServer(state, command->row);
            if (!server) break;
            u64 at = command->row;
            b32 off = Prog_ServerStateOf(state, server) == P_ServerState_Off;
            Prog__Item(.kind = Prog_CommandKind_ServerOpen, .row = at, .label = Tr("Open"), .icon = Icon_FolderFilled);
            Prog__Item(.kind = Prog_CommandKind_ServerOpenInTab, .row = at, .label = Tr("Open in New Tab"), .icon = Icon_SquarePlus, .mouse = Tr("Middle Click"));
            Prog__Item(.kind = Prog_CommandKind_ServerCopyAddress, .row = at, .label = Tr("Copy Address"), .icon = Icon_Copy);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_ServerEdit, .row = at, .label = Tr("Edit..."), .icon = Icon_Pencil);
            Prog__Item(.kind = Prog_CommandKind_ServerDisconnect, .row = at, .label = Tr("Disconnect"), .icon = Icon_CircleMinus, .disabled = (b8)off);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_ServerRemove, .row = at, .label = Tr("Remove from List"), .icon = Icon_X, .danger = true);
        } break;
        // The sidebar's empty space's: a new group, and putting the places and the groups back as they were.
        case Prog_CommandKind_SidebarBackgroundMenu: {
            Prog__Item(.kind = Prog_CommandKind_GroupNew, .label = Tr("New Group"), .icon = Icon_Plus, .disabled = (b8)(state->userGroupCount >= Prog_MaxUserGroups));
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_PlacesShowHidden, .label = Tr("Show Hidden Places"), .icon = Icon_Eye, .toggle = true, .checked = state->placesShowHidden,
                       .disabled = (b8)(!state->placesHidden.header.count && !state->placesShowHidden));
            Prog__Item(.kind = Prog_CommandKind_GroupsRestore, .icon = Icon_RotateCcw, .disabled = (b8)!state->groupsOrdered);
        } break;
        // A sidebar group's: its own commands, then a new group and the groups' order put back; a group moves by dragging its title.
        case Prog_CommandKind_GroupMenu: {
            u32 groups = Prog_SidebarGroupCount(state), group = (u32)Min(command->row, (u64)groups - 1);
            if (group >= Prog_Group_Count) {
                Prog__Item(.kind = Prog_CommandKind_GroupRename, .row = group, .label = Tr("Rename Group"), .icon = Icon_Pencil);
                Prog__Item(.kind = Prog_CommandKind_GroupDelete, .row = group, .label = Tr("Delete Group"), .icon = Icon_X);
            }
            if (group == Prog_Group_Places) {
                Prog__Item(.kind = Prog_CommandKind_PlacesShowHidden, .label = Tr("Show Hidden Places"), .icon = Icon_Eye, .toggle = true, .checked = state->placesShowHidden,
                           .disabled = (b8)(!state->placesHidden.header.count && !state->placesShowHidden));
                Prog__Item(.kind = Prog_CommandKind_PlacesRestore, .icon = Icon_RotateCcw, .disabled = (b8)(!state->placesHidden.header.count && !state->placesOrder.header.count));
            }
            if (group == Prog_Group_Bookmarks) Prog__Item(.kind = Prog_CommandKind_BookmarksClear, .icon = Icon_X, .disabled = (b8)!state->bookmarks.header.count);
            if (group == Prog_Group_Recents) Prog__Item(.kind = Prog_CommandKind_RecentsClear, .icon = Icon_X, .disabled = (b8)!state->recents.header.count);
            if (group == Prog_Group_Storage) Prog__Item(.kind = Prog_CommandKind_ConnectToServer, .icon = Icon_Server);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_GroupNew, .label = Tr("New Group"), .icon = Icon_Plus, .disabled = (b8)(state->userGroupCount >= Prog_MaxUserGroups));
            Prog__Item(.kind = Prog_CommandKind_GroupsRestore, .icon = Icon_RotateCcw, .disabled = (b8)!state->groupsOrdered);
        } break;
        // The path bar's, for the crumb right-clicked or the shown folder: opening it elsewhere, its path, and how paths show.
        case Prog_CommandKind_PathMenu: {
            u64 at = command->row;
            String target = Prog__CrumbTarget(state, at);
            b32 folder = target.length && !StrIsEqual(target, Prog_ThisPC);
            Prog__Item(.kind = Prog_CommandKind_NavigatePrefix, .row = at, .label = Tr("Open"), .icon = Icon_FolderFilled, .disabled = (b8)(!target.length || StrIsEqual(target, state->directory.path)));
            Prog__Item(.kind = Prog_CommandKind_PanelHeaderDirInTab, .row = at, .label = Tr("Open in New Tab"), .icon = Icon_SquarePlus, .disabled = (b8)!target.length, .mouse = Tr("Middle Click"));
            Prog__Item(.kind = Prog_CommandKind_PathOpenInWindow, .row = at, .label = Tr("Open in New Window"), .icon = Icon_AppWindow, .disabled = (b8)!target.length);
            Prog__Item(.kind = Prog_CommandKind_PathOpenInRightSplit, .row = at, .label = Tr("Open in Right Split"), .icon = Icon_UnfoldHorizontal, .disabled = (b8)!target.length);
            Prog__Item(.kind = Prog_CommandKind_PathOpenInBottomSplit, .row = at, .label = Tr("Open in Bottom Split"), .icon = Icon_UnfoldVertical, .disabled = (b8)!target.length);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_EditPath, .icon = Icon_Pencil);
            // Copy As Path's hotkey copies the shown folder's path while nothing is selected, so it shows for that one then.
            b32 copies = folder && !state->selectedCount && StrIsEqual(target, state->directory.path);
            Prog__Item(.kind = Prog_CommandKind_PathCopy, .row = at, .label = Tr("Copy Path"), .icon = Icon_Copy, .disabled = (b8)!folder,
                       .hotkeysOf = copies ? Prog_CommandKind_CopyAsPath : Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_ToggleCompactPath, .label = Tr("Compact Path"), .toggle = true, .checked = !state->fullPaths);
            Prog__Item(.kind = Prog_CommandKind_ToggleBreadcrumbs, .label = Tr("Path Breadcrumbs"), .toggle = true, .checked = !state->noTrail);
        } break;
        // The lock button's: how the shown folder's view is kept, chosen as a radio button; a kept view takes in what is changed in it.
        case Prog_CommandKind_FolderViewMenu: {
            Prog_ViewSettings kept;
            Prog_ViewScope scope = Prog_FolderViewScope(state, state->directory.path, &kept, NULL);
            Prog__Item(.kind = Prog_CommandKind_FolderViewMenu, .label = Tr("Saved view settings"), .disabled = true);
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_None, .label = Tr("None"), .icon = Icon_LockKeyholeOpen, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_None, .disabled = (b8)(scope == Prog_ViewScope_Inherited));
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Folder, .label = Tr("This folder"), .icon = Icon_LockKeyhole, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_Folder);
            Prog__Item(.kind = Prog_CommandKind_FolderViewScope, .row = Prog_ViewScope_Tree, .label = Tr("This folder and subfolders"), .icon = Icon_FolderTree, .toggle = true, .radio = true,
                       .checked = scope == Prog_ViewScope_Tree || scope == Prog_ViewScope_Inherited);
        } break;
        // Where the inspector goes: by the room there is, or always to the right or below.
        case Prog_CommandKind_InspectorLayoutMenu: {
            const String labels[Prog_InspectorLayout_Count] = { Tr("Automatic, by the room there is"), Tr("On the right"), Tr("Below") };
            const String icons[Prog_InspectorLayout_Count] = { Icon_PanelsTopLeft, Icon_PanelLeft, Icon_PanelTop };
            for (u32 i = 0; i < Prog_InspectorLayout_Count; ++i) {
                Prog__Item(.kind = Prog_CommandKind_InspectorSetLayout, .row = i, .label = labels[i], .icon = icons[i], .toggle = true, .radio = true, .checked = i == (u32)state->inspectorLayout);
            }
        } break;
        // Convert Audio's formats, the one chosen checked; the one the files are all in already cannot be chosen.
        case Prog_CommandKind_InspectorAudioFormatMenu: {
            const String *paths = state->bulk.count ? state->bulk.paths : &state->previewPath;
            u64 files = state->bulk.count ? state->bulk.count : 1;
            u32 chosen = Prog_ConvertFormat(state->audioFormat, paths, files);
            for (u32 i = 0; i < CArrayCount(Prog_AudioFormats); ++i) {
                Prog__Item(.kind = Prog_CommandKind_InspectorAudioFormat, .row = i, .label = Prog_AudioFormatLabels[i], .toggle = true, .radio = true, .checked = i == chosen,
                           .disabled = (b8)(Prog_ConvertFormat(i, paths, files) != i));
            }
        } break;
        // The disk usage's, for the item chosen.
        case Prog_CommandKind_InspectorUsageMenu: {
            b32 none = !Prog__UsageHasChoice(state);
            Prog__Item(.kind = Prog_CommandKind_InspectorUsageShowInFolder, .icon = Icon_FolderSearch, .disabled = (b8)none);
            Prog__Item(.kind = Prog_CommandKind_None);
            // Delete sends it to the bin, as Explorer's does, and Delete Permanently removes it for good.
            Prog__Item(.kind = Prog_CommandKind_InspectorUsageTrash, .label = Tr("Delete"), .hotkeysOf = Prog_CommandKind_Trash, .disabled = (b8)none);
            Prog__Item(.kind = Prog_CommandKind_InspectorUsageDelete, .label = Tr("Delete Permanently"), .hotkeysOf = Prog_CommandKind_SelectionDelete, .disabled = (b8)none);
        } break;
        // The header's, for the column right-clicked: moving it, its width, then which columns there are.
        case Prog_CommandKind_ColumnMenu: {
            Prog_ColumnSet set = Prog_PanelColumns(state);
            u64 at = command->row;
            // Name stays first and cannot be closed, and the last column has nowhere to go right.
            b32 name = at < set.count && set.kinds[at] == Prog_ColumnKind_Name;
            Prog__Item(.kind = Prog_CommandKind_ColumnShiftLeft, .row = at, .label = Tr("Shift Column Left"), .icon = Icon_ChevronsLeft);
            Prog__Item(.kind = Prog_CommandKind_ColumnShiftRight, .row = at, .label = Tr("Shift Column Right"), .icon = Icon_ChevronsRight, .disabled = (b8)(name || at + 1 >= set.count));
            Prog__Item(.kind = Prog_CommandKind_ColumnFit, .row = at, .label = Tr("Size Column To Fit"), .icon = Icon_MoveHorizontal);
            Prog__Item(.kind = Prog_CommandKind_ColumnClose, .row = at, .label = Tr("Close Column"), .icon = Icon_X, .disabled = (b8)name, .mouse = Tr("Middle Click"));
            Prog__Item(.kind = Prog_CommandKind_None);
            Prog__Item(.kind = Prog_CommandKind_SizeAllColumnsToFit, .icon = Icon_MoveHorizontal);
            Prog__Item(.kind = Prog_CommandKind_ColumnsRestore, .label = Tr("Restore Default Columns"), .icon = Icon_RotateCcw);
            Prog__Item(.kind = Prog_CommandKind_None);
            local_persist const String names[Prog_FolderColumnKinds] = {
                TrInit("Name"), TrInit("Type"), TrInit("Size"), TrInit("Total Items"), TrInit("Date Created"), TrInit("Date Modified"), TrInit("Date Accessed"), TrInit("Volume Usage"), TrInit("Folder Usage"), TrInit("Git"),
            };
            for (u32 kind = 0; kind < Prog_FolderColumnKinds; ++kind) {
                b32 shown = false;
                for (u32 i = 0; i < set.count; ++i) shown |= set.kinds[i] == kind;
                Prog__Item(.kind = Prog_CommandKind_ColumnToggle, .row = kind, .label = Prog_Tr(names[kind]), .toggle = true, .checked = shown, .disabled = kind == Prog_ColumnKind_Name);
            }
        } break;
        default: break;
    }
#undef Prog__Item
    Prog_OpenCommandMenu(state, items, count, command->at);
    if (state->menuOpen) {
        state->menuOpener = command->kind;
        state->menuRight = command->atRight;
    }
    ReleaseScratch(scratch);
}

// Leaves out the system menu's top-level items that repeat one before them, as some handlers add theirs twice; those with submenus stay, as do those that do something else, and a disabled copy does not hide one that works.
function void Prog__MenuDropRepeats(Prog_State *state)
{
    P_MenuItem *items = state->menu.items;
    u32 roots = state->menu.rootCount, kept = 0;
    b8 *drop = ArenaPushArray(&state->frameArena, roots + 1, b8);
    for (u32 i = 0; i < roots; ++i) {
        for (u32 j = 0; j < i && !drop[i]; ++j) {
            drop[i] = !items[i].separator && !items[i].childCount && !items[j].childCount && !drop[j] && (items[i].disabled || !items[j].disabled) && items[i].action == items[j].action && StrIsEqual(items[i].verb, items[j].verb) && items[i].label.length &&
                      StrIsEqual(items[i].label, items[j].label);
        }
        kept += !drop[i];
    }
    if (kept == roots) return;
    P_MenuItem *result = ArenaPushArray(&state->menuArena, state->menu.count - (roots - kept), P_MenuItem);
    u32 at = 0;
    for (u32 i = 0; i < state->menu.count; ++i) if (i >= roots || !drop[i]) result[at++] = items[i];
    for (u32 i = 0; i < at; ++i) if (result[i].childCount) result[i].firstChild -= roots - kept;
    state->menu.items = result;
    state->menu.count = at;
    state->menu.rootCount = kept;
}

// Puts Lantern's own `item`, with `icon` when one is given, and a line after it at the top of the open menu.
function void Prog__MenuPrepend(Prog_State *state, P_MenuItem item, String icon)
{
    // A line parts it from the rest, where there is any.
    u32 shift = state->menu.count ? 2 : 1;
    P_MenuItem *items = ArenaPushArray(&state->menuArena, state->menu.count + shift, P_MenuItem);
    items[0] = item;
    if (icon.length) P_LoadFileIcon(&state->menuArena, icon, P_FileKind_Directory, Max(state->iconSize, 16), state->iconScale, true, &items[0].icon);
    if (shift == 2) items[1] = (P_MenuItem){ .separator = true };
    for (u32 i = 0; i < state->menu.count; ++i) {
        items[i + shift] = state->menu.items[i];
        if (items[i + shift].childCount) items[i + shift].firstChild += shift;
    }
    state->menu.items = items;
    state->menu.count += shift;
    state->menu.rootCount += shift;
}

// Adds the Archive submenu to the items' menu, before Properties: packing them into a zip or 7z named as Add To would, and for one archive,
// taking it out here or into a folder named after it.
function void Prog__MenuAddArchive(Prog_State *state)
{
    if (!state->menuRowCount || Prog_Distant(state) || P_IsTrashFolder(state->directory.path) || !P_ArchiveWritable(S("a.zip"))) return;
    Arena *arena = &state->menuArena;
    const Prog_Entry *first = &state->directory.entries[state->menuRows[0]];
    String stem = state->menuRowCount == 1 ? (first->file.kind == P_FileKind_Directory ? first->file.name : Prog__NameStem(first->file.name)) : Prog_EntryLeaf(state->directory.path);
    b32 archive = state->menuRowCount == 1 && first->file.kind != P_FileKind_Directory && Prog_IsArchiveName(first->file.name);
    P_MenuItem children[4];
    u32 childCount = 0;
    if (archive) {
        children[childCount++] = (P_MenuItem){ .label = Tr("Extract Here"), .action = P_MenuAction_ExtractHere };
        children[childCount++] = (P_MenuItem){ .label = StrFormat(arena, TrF("Extract to \"%S\""), Prog__NameStem(first->file.name)), .action = P_MenuAction_ExtractToFolder };
    }
    children[childCount++] = (P_MenuItem){ .label = StrFormat(arena, TrF("Add to \"%S.zip\""), stem), .action = P_MenuAction_CompressZip };
    children[childCount++] = (P_MenuItem){ .label = StrFormat(arena, TrF("Add to \"%S.7z\""), stem), .action = P_MenuAction_Compress7z };
    // At the end of the top level, but before the system's Properties.
    u32 at = state->menu.rootCount;
    if (at && StrIsEqual(state->menu.items[at - 1].verb, S("properties"))) --at;
    u32 count = state->menu.count + 1 + childCount;
    P_MenuItem *items = ArenaPushArray(arena, count, P_MenuItem);
    for (u32 i = 0, j = 0; i < state->menu.count; ++i, ++j) {
        if (i == at) ++j;
        items[j] = state->menu.items[i];
        if (items[j].childCount) items[j].firstChild += 1;
    }
    items[at] = (P_MenuItem){ .label = Tr("Archive"), .firstChild = state->menu.count + 1, .childCount = childCount };
    for (u32 i = 0; i < childCount; ++i) items[state->menu.count + 1 + i] = children[i];
    state->menu.items = items;
    state->menu.count = count;
    state->menu.rootCount += 1;
}

function void Prog__MenuAddLast(Prog_State *state, P_MenuItem item);

// Compress Video after the Archive submenu, when a video is among the items, Convert Audio when an audio file is, and Download Torrent for a .torrent.
function void Prog__MenuAddVideo(Prog_State *state)
{
    if (Prog_Distant(state) || P_IsTrashFolder(state->directory.path)) return;
    b32 video = false, torrent = false;
    for (u32 i = 0; i < state->menuRowCount; ++i) video |= Prog_IsVideo(state->directory.entries[state->menuRows[i]].file.name);
    for (u32 i = 0; i < state->menuRowCount; ++i) torrent |= Prog_IsTorrent(state->directory.entries[state->menuRows[i]].file.name);
    b32 audio = false;
    Prog_LookUpPrograms(state);
    for (u32 i = 0; i < state->menuRowCount && state->hasFfmpeg; ++i) audio |= Prog_IsAudio(state->directory.entries[state->menuRows[i]].file.name);
    if (video) Prog__MenuAddLast(state, (P_MenuItem){ .label = Prog_CommandLabel(Prog_CommandKind_CompressVideo), .action = P_MenuAction_CompressVideo });
    if (audio) Prog__MenuAddLast(state, (P_MenuItem){ .label = Prog_CommandLabel(Prog_CommandKind_ConvertAudio), .action = P_MenuAction_ConvertAudio });
    if (torrent) Prog__MenuAddLast(state, (P_MenuItem){ .label = Prog_CommandLabel(Prog_CommandKind_DownloadTorrent), .action = P_MenuAction_DownloadTorrent });
}

// Adding the folders the menu is for to each of the user's groups, when they are all folders.
function void Prog__MenuAddGroups(Prog_State *state, b32 folders)
{
    for (u32 g = 0; folders && g < state->userGroupCount; ++g) {
        Prog__MenuAddLast(state, (P_MenuItem){ .label = StrFormat(&state->menuArena, TrF("Add to %S"), state->userGroups[g].name), .action = P_MenuAction_AddToGroup, .id = g });
    }
}

// The folder's own menu starts with its view, sort and grouping, each a submenu of choices, and Refresh.
function void Prog__MenuAddViews(Prog_State *state)
{
    if (state->menuRowCount) return;
    Arena *arena = &state->menuArena;
    local_persist const u16 views[] = { Prog_CommandKind_ViewDetails, Prog_CommandKind_ViewList, Prog_CommandKind_ViewColumns, Prog_CommandKind_ViewMediumIcons, Prog_CommandKind_ViewLargeIcons, Prog_CommandKind_ViewXLIcons };
    local_persist const String viewNames[] = { TrInit("Details"), TrInit("List"), TrInit("Columns"), TrInit("M Icons"), TrInit("L Icons"), TrInit("XL Icons") };
    // The groupings by what they group by.
    local_persist const String groupNames[Prog_GroupBy_Count] = {
        [Prog_GroupBy_None] = TrInit("None"), [Prog_GroupBy_Type] = TrInit("Type"), [Prog_GroupBy_Modified] = TrInit("Date Modified"), [Prog_GroupBy_Size] = TrInit("Size"),
        [Prog_GroupBy_Name] = TrInit("Name"), [Prog_GroupBy_Created] = TrInit("Date Created"), [Prog_GroupBy_Accessed] = TrInit("Date Accessed"),
        [Prog_GroupBy_Items] = TrInit("Total Items"), [Prog_GroupBy_Deleted] = TrInit("Date Deleted"), [Prog_GroupBy_Original] = TrInit("Original Location"),
        [Prog_GroupBy_FreeSpace] = TrInit("Free Space"), [Prog_GroupBy_FileSystem] = TrInit("File System"), [Prog_GroupBy_PercentFull] = TrInit("Percent Full"),
        [Prog_GroupBy_VolumeUsage] = TrInit("Volume Usage"), [Prog_GroupBy_FolderUsage] = TrInit("Folder Usage"),
    };
    u16 groups[Prog_GroupBy_Count];
    u32 groupCount = Prog_GroupingCommands(state, groups);
    // The shown columns' sorts, the usage columns sorting as Size does and Git by nothing.
    local_persist const u16 sorts[Prog_ColumnKind_Count] = {
        [Prog_ColumnKind_Name] = Prog_CommandKind_SortByName, [Prog_ColumnKind_Type] = Prog_CommandKind_SortByType, [Prog_ColumnKind_Size] = Prog_CommandKind_SortBySize,
        [Prog_ColumnKind_Items] = Prog_CommandKind_SortByItemCount, [Prog_ColumnKind_Created] = Prog_CommandKind_SortByDateCreated,
        [Prog_ColumnKind_Modified] = Prog_CommandKind_SortByDateModified, [Prog_ColumnKind_Accessed] = Prog_CommandKind_SortByDateAccessed,
        [Prog_ColumnKind_FileSystem] = Prog_CommandKind_SortByFileSystem, [Prog_ColumnKind_FreeSpace] = Prog_CommandKind_SortByFreeSpace,
        [Prog_ColumnKind_PercentFull] = Prog_CommandKind_SortByPercentFull, [Prog_ColumnKind_OriginalLocation] = Prog_CommandKind_SortByOriginalLocation,
        [Prog_ColumnKind_DateDeleted] = Prog_CommandKind_SortByDateDeleted, [Prog_ColumnKind_VolumeUsage] = Prog_CommandKind_SortBySize,
        [Prog_ColumnKind_FolderUsage] = Prog_CommandKind_SortBySize,
    };
    local_persist const String sortNames[Prog_ColumnKind_Count] = {
        [Prog_ColumnKind_Name] = TrInit("Name"), [Prog_ColumnKind_Type] = TrInit("Type"), [Prog_ColumnKind_Size] = TrInit("Size"), [Prog_ColumnKind_Items] = TrInit("Total Items"),
        [Prog_ColumnKind_Created] = TrInit("Date Created"), [Prog_ColumnKind_Modified] = TrInit("Date Modified"), [Prog_ColumnKind_Accessed] = TrInit("Date Accessed"),
        [Prog_ColumnKind_FileSystem] = TrInit("File System"), [Prog_ColumnKind_FreeSpace] = TrInit("Free Space"), [Prog_ColumnKind_PercentFull] = TrInit("Percent Full"),
        [Prog_ColumnKind_OriginalLocation] = TrInit("Original Location"), [Prog_ColumnKind_DateDeleted] = TrInit("Date Deleted"),
        [Prog_ColumnKind_VolumeUsage] = TrInit("Size"), [Prog_ColumnKind_FolderUsage] = TrInit("Size"),
    };
    Prog_ColumnSet set = Prog_PanelColumns(state);
    u16 sortKinds[Prog_ColumnKind_Count];
    String sortLabels[Prog_ColumnKind_Count];
    u32 sortCount = 0;
    for (u32 i = 0; i < set.count; ++i) {
        u16 kind = set.kinds[i] < Prog_ColumnKind_Count ? sorts[set.kinds[i]] : 0;
        b32 seen = false;
        for (u32 j = 0; j < sortCount; ++j) seen |= sortKinds[j] == kind;
        if (kind && !seen) sortKinds[sortCount] = kind, sortLabels[sortCount++] = Prog_Tr(sortNames[set.kinds[i]]);
    }
    // A line parts them from the rest, where there is any.
    u32 roots = state->menu.rootCount ? 5 : 4, children = (u32)CArrayCount(views) + sortCount + groupCount;
    u32 count = roots + state->menu.count + children;
    P_MenuItem *items = ArenaPushArray(arena, count, P_MenuItem);
    for (u32 i = 0; i < state->menu.rootCount; ++i) items[roots + i] = state->menu.items[i];
    // The children of the menu's own submenus go after the new ones'.
    u32 child = roots + state->menu.rootCount;
    for (u32 i = state->menu.rootCount; i < state->menu.count; ++i) items[child + children + (i - state->menu.rootCount)] = state->menu.items[i];
    for (u32 i = roots; i < roots + state->menu.rootCount; ++i) if (items[i].childCount) items[i].firstChild += roots + children;
    for (u32 i = roots + state->menu.rootCount + children; i < count; ++i) if (items[i].childCount) items[i].firstChild += roots + children;
    items[0] = (P_MenuItem){ .label = Tr("View"), .firstChild = child, .childCount = CArrayCount(views) };
    for (u32 i = 0; i < CArrayCount(views); ++i) {
        items[child++] = (P_MenuItem){ .label = Prog_Tr(viewNames[i]), .action = P_MenuAction_Command, .id = views[i], .choice = true, .isDefault = (b8)Prog_CommandChecked(state, (Prog_CommandKind)views[i]) };
    }
    items[1] = (P_MenuItem){ .label = Tr("Sort by"), .firstChild = child, .childCount = sortCount };
    for (u32 i = 0; i < sortCount; ++i) {
        items[child++] = (P_MenuItem){ .label = sortLabels[i], .action = P_MenuAction_Command, .id = sortKinds[i], .choice = true, .isDefault = (b8)Prog_CommandChecked(state, (Prog_CommandKind)sortKinds[i]) };
    }
    items[2] = (P_MenuItem){ .label = Tr("Group by"), .firstChild = child, .childCount = groupCount };
    for (u32 i = 0; i < groupCount; ++i) {
        items[child++] = (P_MenuItem){ .label = Prog_Tr(groupNames[Prog_GroupingOf((Prog_CommandKind)groups[i])]), .action = P_MenuAction_Command, .id = groups[i], .choice = true,
                                       .isDefault = (b8)Prog_CommandChecked(state, (Prog_CommandKind)groups[i]) };
    }
    items[3] = (P_MenuItem){ .label = Prog_CommandLabel(Prog_CommandKind_Refresh), .action = P_MenuAction_Command, .id = Prog_CommandKind_Refresh };
    if (roots == 5) items[4] = (P_MenuItem){ .separator = true };
    state->menu.items = items;
    state->menu.count = count;
    state->menu.rootCount += roots;
}

// `item` at the end of the menu's top level, but before the system's Properties.
function void Prog__MenuAddLast(Prog_State *state, P_MenuItem item)
{
    u32 at = state->menu.rootCount;
    if (at && StrIsEqual(state->menu.items[at - 1].verb, S("properties"))) --at;
    P_MenuItem *items = ArenaPushArray(&state->menuArena, state->menu.count + 1, P_MenuItem);
    for (u32 i = 0, j = 0; i < state->menu.count; ++i, ++j) {
        if (i == at) ++j;
        items[j] = state->menu.items[i];
        if (items[j].childCount) items[j].firstChild += 1;
    }
    items[at] = item;
    state->menu.items = items;
    state->menu.count += 1;
    state->menu.rootCount += 1;
}

// The folder and the name a menu of the item at `path` itself is opened with, rather than one of the list's selection: a drive's root is
// named by its own path, as it has no folder above it, and This PC is the system's computer item; false where it has none.
function b32 Prog__PathMenuArgs(String path, String *folder, String *name)
{
    String parent = Prog_ParentPath(path);
    b32 root = StrIsEqual(parent, path) || !parent.length;
    *name = root ? path : Prog__FolderName(path);
    if (StrIsEqual(path, Prog_ThisPC)) {
        *name = P_ComputerIconPath();
        root = true;
    }
    *folder = root ? (String){0} : parent;
    return name->length != 0;
}

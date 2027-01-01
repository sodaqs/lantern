#pragma once

// The sidebar: bookmarks, drives, places and the folders under them.

typedef struct Prog_Places {
    P_ArrayPlace places;
    P_ArrayPlace drives;
    ArrayStr roots;
    ArrayStr searched;  // P_SearchPlaces
    ArrayStr missing;   // the bookmarks whose folders are gone
    P_ArrayPlace pinned; // P_PinnedFolders, when the job was asked to read them
    b32 pinnedRead;
    P_ArrayPlace clouds; // P_CloudPlaces, likewise
    b32 cloudsRead;
    u64 devicesHash;
} Prog_Places;

// Sidebar sections, in display order.
typedef enum Prog_Group {
    Prog_Group_Recents,
    Prog_Group_Bookmarks,
    Prog_Group_Storage,
    Prog_Group_Places,
    Prog_Group_Count,
} Prog_Group;
// The rows of the sidebar's folder tree go by this group, their index the node they show with its depth above the low 32 bits.
#define Prog_Group_Tree ((Prog_Group)255)

// The user's own sidebar groups, numbered after the built-in ones: a name, folders by path, and whether it is folded.
#define Prog_MaxUserGroups 16
#define Prog_SidebarGroupMax (Prog_Group_Count + Prog_MaxUserGroups)
typedef struct Prog_UserGroup {
    String name;
    ArrayStr folders;
    b32 closed;
} Prog_UserGroup;

// A folder of the sidebar's tree, under a drive or a place: its subfolders, by node and sorted by name, once a listing brings them.
typedef struct Prog_TreeNode {
    String path;
    u32 *children;
    u32 childCount;
    b8 open;
    b8 listed;
    b8 listing;
    b8 again;   // changed while it was being listed, so it is listed once more after
    b8 hidden;
    b8 system;
    b8 easing;  // folded or unfolded and still easing to it, so that its rows' height is its body's
    u32 rows;   // the rows under it while it is unfolded, counted in the frame rowsFrame
    u64 rowsFrame;
} Prog_TreeNode;
typedef struct Prog_TreeNodes { ArrayHeader header; Prog_TreeNode *v; } Prog_TreeNodes;
typedef struct Prog_TreeMap { MapHeader header; struct { String key; u32 value; } *v; } Prog_TreeMap;

// How narrow and wide dragging its edge makes the sidebar, in logical pixels.
#define Prog_SidebarMin 120.0f
#define Prog_SidebarMax 480.0f
// Its width before its edge is dragged.
#define Prog_SidebarDefault 195.0f

// A row of the sidebar the keyboard can be on, as the last build laid them out, in their order: a group's title, or an item as Prog__SidebarItem knows it.
typedef struct Prog_SidebarStop {
    u32 group;  // a Prog_Group, or a group of the user's
    b32 title;
    u64 index;  // the item's, as Prog__SidebarItem takes it
    u32 node;   // the tree's folder it unfolds, or UINT32_MAX
    u32 depth;  // 0 for a title, 1 for an item, and one more for each step down the tree
    String path;
    R_Rect rect;
} Prog_SidebarStop;

// Places.c
function b32 Prog_IsBookmarked(const Prog_State *state, String path);
function void Prog_ToggleBookmark(Prog_State *state, String path);
function void Prog_PinBookmarks(Prog_State *state, const ArrayStr *paths, u64 at);
function void Prog__SortDrives(Arena *arena, ArrayStr seen, P_ArrayPlace *drives);
function b32 Prog_PlaceHidden(const Prog_State *state, String path);
function void Prog__OrderDrives(Prog_State *state, P_ArrayPlace *drives);
function void Prog__OrderPlaces(Prog_State *state);
function void Prog_TogglePlaceHidden(Prog_State *state, u64 index);
function void Prog_MovePlace(Prog_State *state, u64 from, u64 before);
function void Prog_RestorePlaces(Prog_State *state);
function const P_Place *Prog__PinnedBookmark(const Prog_State *state, u64 index);
function b32 Prog__PinnedRow(const Prog_State *state, Prog_Group group, u64 index);
function String Prog__SidebarPath(const Prog_State *state, Prog_Group group, u64 index);
function b32 Prog__SidebarRenamable(Prog_Group group, String path);
function void Prog__BeginSidebarName(Prog_State *state, u8 naming, u32 group, u64 index, String text, String path);
function String Prog__NewGroupName(Prog_State *state);

// Drives.c
function String Prog_ServerName(const Prog_State *state, String path);
function const P_Place *Prog_PathDrive(const Prog_State *state, String path);
function String Prog_PathName(const Prog_State *state, String path);
function void Prog__RememberDevices(Arena *arena, const Prog_JobInput *input, Prog_Places *result);
function void Prog__RequestShares(Prog_State *state);
function void Prog__RelistDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after);
function void Prog__LeaveLostDrives(Prog_State *state, P_ArrayPlace before, P_ArrayPlace after);

// Groups.c
function b32 Prog_GroupOpen(const Prog_State *state, Prog_Group group);
function u32 Prog_SidebarGroupCount(const Prog_State *state);
function u32 Prog_SidebarGroupAt(const Prog_State *state, u32 n);
function void Prog__SortNames(Arena *arena, String *names, u64 *marks, u64 count);
function void Prog_MoveGroup(Prog_State *state, u32 group, u32 before);
function void Prog__SetUserGroups(Prog_State *state, const Prog_UserGroup *groups, u32 count);
function void Prog__LoadUserGroups(Prog_State *state);
function void Prog_UserGroupNew(Prog_State *state, String name);
function void Prog_UserGroupRename(Prog_State *state, u32 group, String name);
function void Prog_UserGroupDelete(Prog_State *state, u32 group);
function void Prog_UserGroupFold(Prog_State *state, u32 group);
function void Prog_UserGroupAdd(Prog_State *state, u32 group, const ArrayStr *paths, u64 at);
function void Prog_UserGroupRemove(Prog_State *state, u32 group, u64 index);
function void Prog_UserGroupMove(Prog_State *state, u32 group, u64 from, u64 before);
function b32 Prog_GroupShown(const Prog_State *state, Prog_Group group);

// FolderTree.c
function b32 Prog_TreeFolder(String path);
function u32 Prog_TreeNodeOf(Prog_State *state, String path, b32 make);
function void Prog__TreeList(Prog_State *state, u32 node);
function void Prog__TreeTake(Prog_State *state, String path, const String *names, const u64 *marks, u64 count);
function void Prog_SidebarTreeToggle(Prog_State *state, u32 node);
function void Prog_TreeChanged(Prog_State *state, String path);
function void Prog__ServerListsChanged(Prog_State *state, String path, b32 here);
function void Prog__TreeListed(Prog_State *state);
function void Prog__TreeUpdate(Prog_State *state);
function b32 Prog__TreeShows(const Prog_State *state, const Prog_TreeNode *folder);
function b32 Prog__TreeHasRows(const Prog_State *state, u32 node);
function u32 Prog__TreeRows(Prog_State *state, u32 node);
function UI_Key Prog__TreeBodyKey(Prog_State *state, u32 node, u32 depth);
function f32 Prog__TreeBodyHeight(Prog_State *state, u32 node, u32 depth, f32 row);

// Keys.c
function u32 Prog__SidebarAt(const Prog_State *state);
function void Prog__SidebarHold(Prog_State *state, u32 at);
function void Prog__SidebarGo(Prog_State *state, u32 at);
function void Prog__SidebarSettlePending(Prog_State *state);
function b32 Prog__SidebarKey(Prog_State *state, const PlatformEvent *event, u64 order);

// SidebarRow.c
function void Prog__GroupTitle(Prog_State *state, Prog_Group group, String title, const Prog_Metrics *m);
function f32 Prog__SidebarRowGap(const Prog_Metrics *m);
function void Prog__SidebarItem(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m);

// Sidebar.c
function void Prog__SidebarColumn(Prog_State *state, f32 width, f32 height, f32 scale, const Prog_Metrics *m);
function void Prog__SidebarEdge(Prog_State *state, f32 left, f32 x, f32 y0, f32 y1, f32 scale, const Prog_Metrics *m);

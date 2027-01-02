#pragma once

// The sidebar: bookmarks, drives, places and the folders under them.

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

// The sidebar: its look, the keyboard in it, its groups, and the places it lists, which the rest of the program reads too.
typedef struct Prog_SidebarState {
    b32 hidden;
    b32 uiHidden;  // Hide UI's focus mode: no sidebar, toolbars or status bars, but a status bar while its panel filters
    // The Quick Access filter: what its box holds, which leaves the sidebar the items whose names it finds, and whether the box has the keyboard.
    Prog_TextEdit filter;
    Prog_TextEdit filterBefore;  // what it was as this round of typing began, which Escape brings back
    b32 filtering;
    R_Rect filterRect;  // the box, as the last build laid it out
    // The keyboard in the sidebar, from Focus Sidebar: on a row of the group atGroup, its title or its item by its folder atPath, in atArena,
    // the row atOrder, which it falls back to once that row is gone. The item goes by its folder rather than its place in its list, which for
    // the recents changes with every visit. A group of UINT32_MAX stands for the first item; reveal scrolls the row into sight. The rows the
    // last build laid out are `stops`, in stopArena.
    b32 keys;
    b32 settings;    // the Settings screen showed in the last frame
    u64 keysTime;  // when the keyboard went into the sidebar, whose row it went to flashes
    b32 reveal;
    b32 atTitle;
    u32 atGroup;
    String atPath;
    Arena atArena;
    u8 pending;  // Enter in the filter's box, 1, opens the first folder found, and Down, 2, takes the keyboard to it, once the build laid out what the text typed by then finds
    u32 atOrder;
    Arena stopArena;
    Prog_SidebarStop *stops;
    u32 stopCount;
    u32 stopRoom;
    f32 cards;         // how high the progress cards at its bottom were in the last build, which its list stops over
    R_Rect rect;
    f32 width;         // logical pixels its edge was dragged to; 0 for the default
    f32 grab;          // how far right of its edge line the pointer took it
    u32 groupsFilterFolded;  // the groups folded, by their numbers' bits, while the Quick Access filter shows the others open, until it is cleared
    b32 groupToggled[Prog_Group_Count];  // differs from the group's default, which is open for bookmarks and storage
    // The folder tree, sidebar.tree: the drives and shares unfold to their folders, by path in treeMap, each listed in a job as it unfolds,
    // treeListings of them under way, and down to the folder shown, treeFollowed, as it changes, which then scrolls into sight once its row is
    // laid out, while treeReveal. Past twice the folders and the bytes it kept the last time it was copied down to what it shows, treeKept and
    // treeKeptBytes, it is copied again.
    Arena treeArena;
    Prog_TreeNodes treeNodes;
    Prog_TreeMap treeMap;
    String treeFollowed;
    b32 treeReveal;
    u32 treeListings;
    u64 treeKept, treeKeptBytes;
    // The sidebar's groups in the order they were moved to, while groupsOrdered, which Session.conf keeps; the user's own come after the
    // built-in ones by number.
    u8 groupOrder[Prog_SidebarGroupMax];
    b32 groupsOrdered;
    // The user's own groups, in userGroupsArena, saved as Groups.conf. userGroupDrop is one more than where folders dragged over the group
    // userGroupDropIn (one more than its number among them) would go; the Shown ones are what this frame's build found, as for the bookmarks.
    Arena userGroupsArena;
    Prog_UserGroup userGroups[Prog_MaxUserGroups];
    u32 userGroupCount;
    u64 userGroupDrop, userGroupDropShown;
    u32 userGroupDropIn, userGroupDropShownIn;
    // A name edited in its row, whose box is the Save Layout box's (browser.layoutName): nameFor is 1 for the group of the user's nameGroup, and
    // 2 for the folder namePath, row nameIndex of group nameGroup; the press before it began, and whether its box was built.
    u8 nameFor;
    u32 nameGroup;
    u64 nameIndex;
    Arena nameArena;
    String namePath;
    u64 nameSince;
    b32 nameShown;
    // A slow second click on the row of the sidebar folder shown renames it, once the double-click time passes without another press: when,
    // the press that asked for it, one more than its group, and its row.
    u64 renameAt, renamePress;
    u32 renameGroup;
    u64 renameIndex;
    // The places hidden and the order they were put in, by path, saved as PlacesHidden.conf and PlacesOrder.conf;
    // placesShowHidden shows the hidden ones too, faded, to show them again. drag is one more than the row a drag moves among the places
    // or a group of the user's, dragGroup one more than that group, and gap one more than the row it would go before, one past
    // the last for after it.
    Arena placesHiddenArena;
    ArrayStr placesHidden;
    Arena placesOrderArena;
    ArrayStr placesOrder;
    b32 placesShowHidden;
    u64 drag;
    u64 gap;
    u32 dragGroup;
    // A group's title dragged among the others: one more than the group, one more than the place in the order it would go before, and
    // each group's title's top in the last build.
    u32 groupDrag, groupGap;
    f32 groupTops[Prog_SidebarGroupMax];
    b32 placesWanted;         // the sidebar was built, so its places are kept current
    b32 devicesRemembered;    // the devices among the drives are the last run's, until the first full listing: they have no icons to ask for yet
    u64 devicesHash;
    // The folders pinned to Explorer's Quick access, which the bookmarks show after their own, read at most every Prog_PinnedMicroseconds.
    Arena pinnedArena;
    P_ArrayPlace pinned;
    u64 pinnedTime;
    // The cloud drives' folders, which follow the home folder among the places, read once a run and as drives come and go, into cloudArena.
    Arena cloudArena;
    P_ArrayPlace clouds;
    b32 cloudsRead;
    b32 drivesChanged;        // the system told of a drive or medium coming or going, which the places are listed again for
    Arena placesArena;        // the latest places listing
    P_ArrayPlace places;
    P_ArrayPlace drives;      // in the order they were first listed in, so that a drive connected later comes last
    Arena drivesSeenArena;
    ArrayStr drivesSeen;      // every drive's path, in the order it was first listed in
    ArrayStr pathRoots;       // folders that breadcrumbs start from, for folders inside them
    ArrayStr searchPlaces;    // the folders Go To searches besides the places shown, from P_SearchPlaces
    ArrayStr missingBookmarks;  // bookmarks whose folders were gone at the last listing, which the sidebar fades
    P_Job *placesJob;
    u64 placesTime;
    // The folders the known servers share, which Storage lists after the drives: the servers of the network drives, the bookmarks, the
    // recents and the shown folder, by sharesKey, their names' hash, asked again when they change and every half minute.
    Arena sharesArena;
    P_ArrayPlace shares;
    P_Job *sharesJob;
    u64 sharesTime;
    u64 sharesKey;
    // The bookmarked folders.
    Arena bookmarkArena;
    ArrayStr bookmarks;
    // Where a drag over the bookmarks would pin its folders: one more than the position, or 0 when it is elsewhere.
    // The build shows it; the drop, which arrives before the next build, uses the one committed after the last.
    u64 bookmarkDropShown;
    u64 bookmarkDrop;
    u64 bookmarkGap;          // where the last build found it would go, plus one, for the rows to open a gap
} Prog_SidebarState;

// Places.c
function b32 Prog_IsBookmarked(const Prog_State *state, String path);
function void Prog_ToggleBookmark(Prog_State *state, String path);
function void Prog_PinBookmarks(Prog_State *state, const ArrayStr *paths, u64 at);
function void Prog_SortDrives(Arena *arena, ArrayStr seen, P_ArrayPlace *drives);
function b32 Prog_PlaceHidden(const Prog_State *state, String path);
function void Prog__OrderDrives(Prog_State *state, P_ArrayPlace *drives);
function void Prog__OrderPlaces(Prog_State *state);
function void Prog_TogglePlaceHidden(Prog_State *state, u64 index);
function void Prog_MovePlace(Prog_State *state, u64 from, u64 before);
function void Prog_RestorePlaces(Prog_State *state);
function const P_Place *Prog__PinnedBookmark(const Prog_State *state, u64 index);
function b32 Prog_PinnedRow(const Prog_State *state, Prog_Group group, u64 index);
function String Prog_SidebarPath(const Prog_State *state, Prog_Group group, u64 index);
function b32 Prog_SidebarRenamable(Prog_Group group, String path);
function void Prog_BeginSidebarName(Prog_State *state, u8 naming, u32 group, u64 index, String text, String path);
function void Prog_EndSidebarName(Prog_State *state, String name);
function void Prog_CheckSidebarName(Prog_State *state, b32 sliding);
function void Prog_LoadBookmarks(Prog_State *state);
function void Prog_SidebarMoved(Prog_State *state, const String *from, const String *to, u64 count);
function String Prog_NewGroupName(Prog_State *state);

// Drives.c
function String Prog_ServerName(const Prog_State *state, String path);
function const P_Place *Prog_PathDrive(const Prog_State *state, String path);
function String Prog_PathName(const Prog_State *state, String path);
function void Prog_LookAtPlaces(Prog_State *state);
function void Prog_LookAtDrives(Prog_State *state);
function void Prog_LookAtPinned(Prog_State *state);
function void Prog__PlacesTick(Prog_State *state, u64 now);

// Groups.c
function b32 Prog_GroupOpen(const Prog_State *state, Prog_Group group);
function u32 Prog_SidebarGroupCount(const Prog_State *state);
function u32 Prog_SidebarGroupAt(const Prog_State *state, u32 n);
function void Prog_ReadGroupsLine(Prog_State *state, String line);
function void Prog__SortNames(Arena *arena, String *names, u64 *marks, u64 count);
function void Prog_MoveGroup(Prog_State *state, u32 group, u32 before);
function void Prog_SetUserGroups(Prog_State *state, const Prog_UserGroup *groups, u32 count);
function void Prog_LoadUserGroups(Prog_State *state);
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
function void Prog__TreeTake(Prog_State *state, String path, const String *names, const u64 *marks, u64 count);
function void Prog__TreeList(Prog_State *state, u32 node);
function void Prog_SidebarTreeToggle(Prog_State *state, u32 node);
function void Prog_TreeChanged(Prog_State *state, String path);
function void Prog_ServerListsChanged(Prog_State *state, String path, b32 here);
function void Prog_TreeListed(Prog_State *state);
function void Prog__TreeUpdate(Prog_State *state);
function b32 Prog__TreeShows(const Prog_State *state, const Prog_TreeNode *folder);
function b32 Prog__TreeHasRows(const Prog_State *state, u32 node);
function u32 Prog__TreeRows(Prog_State *state, u32 node);
function UI_Key Prog__TreeBodyKey(Prog_State *state, u32 node, u32 depth);
function f32 Prog__TreeBodyHeight(Prog_State *state, u32 node, u32 depth, f32 row);

// Keys.c
function u32 Prog__SidebarAt(const Prog_State *state);
function void Prog__SidebarHold(Prog_State *state, u32 at);
function void Prog_SidebarGo(Prog_State *state, u32 at);
function void Prog__SidebarSettlePending(Prog_State *state);
function b32 Prog_SidebarKey(Prog_State *state, const PlatformEvent *event, u64 order);
function b32 Prog_SidebarInput(Prog_State *state, const PlatformEvent *event, u64 order);

// SidebarRow.c
function void Prog__GroupTitle(Prog_State *state, Prog_Group group, String title, const Prog_Metrics *m);
function f32 Prog__SidebarRowGap(const Prog_Metrics *m);
function void Prog__SidebarItem(Prog_State *state, Prog_Group group, u64 index, String name, String path, const P_Place *drive, b32 faded, const Prog_Metrics *m);

// Sidebar.c
function void Prog_SidebarTick(Prog_State *state, u64 now);
function void Prog_SidebarFrameBegin(Prog_State *state);
function void Prog_TakeSidebarDrop(Prog_State *state, const ArrayStr *folders);
function b32 Prog_KeepSidebarDrop(Prog_State *state);
function void Prog_RestoreSidebar(Prog_State *state, b32 hidden, f32 width);
function void Prog_StopSidebarOver(Prog_State *state, f32 height);
function void Prog_SidebarColumn(Prog_State *state, f32 width, f32 height, f32 scale, const Prog_Metrics *m);
function void Prog_SidebarEdge(Prog_State *state, f32 left, f32 x, f32 y0, f32 y1, f32 scale, const Prog_Metrics *m);

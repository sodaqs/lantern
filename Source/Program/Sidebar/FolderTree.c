// The folders unfolded under a drive or a place.

// Whether the sidebar's tree unfolds `path`: a folder on a drive or a share, rather than This PC, the network or the bin, which the drives list too; told by its path alone, as it is asked every frame.
function b32 Prog_TreeFolder(String path)
{
    return path.length && !Prog_IsUnder(path, Prog_ThisPC) && !Prog_IsUnder(path, P_NetworkFolder()) && !P_IsTrashFolder(path);
}

// Whether `path`, inside `root`, is the root itself, whatever slashes end it.
function b32 Prog__TreeIsRoot(String path, String root)
{
    while (path.length > root.length && path.value[path.length - 1] == '/') --path.length;
    return Prog_PathsEqual(path, root);
}

// The drive or share holding `path` whose row the tree hangs from, the one with the longest path; empty without one, as before the drives are listed.
function String Prog__TreeRoot(const Prog_State *state, String path)
{
    const P_Place *drive = Prog_PlaceHolding(&state->sidebar.drives, path), *share = Prog_PlaceHolding(&state->sidebar.shares, path);
    if (share && (!drive || share->path.length > drive->path.length)) drive = share;
    return drive ? drive->path : (String){0};
}

// The tree's key for `path`: itself, or its letters folded where the system's paths ignore case, as Windows' do, so that a folder typed in other case is the one listed.
function String Prog__TreeKey(Arena *arena, String path)
{
    if (!P_PathsIgnoreCase()) return path;
    StrBuilder key = {0};
    for (u64 at = 0; at < path.length;) {
        u8 bytes[4];
        StrBuildBytes(arena, &key, bytes, StrEncodeUtf8(Prog_FoldRune(StrDecodeUtf8(path, &at)), bytes));
    }
    return key.buffer;
}

// The sidebar tree's node for the folder `path`, made when `make` asks; UINT32_MAX without one.
function u32 Prog_TreeNodeOf(Prog_State *state, String path, b32 make)
{
    String key = Prog__TreeKey(&state->frameArena, path);
    u32 found = state->sidebar.treeMap.header.count ? MapsGet(state->sidebar.treeMap, u32, key) : 0;
    if (found || !make) return found ? found - 1 : UINT32_MAX;
    Prog_TreeNode node = { .path = StrCopy(&state->sidebar.treeArena, path) };
    ArrayPush(&state->sidebar.treeArena, state->sidebar.treeNodes, node);
    MapsPut(&state->sidebar.treeArena, state->sidebar.treeMap, key.value == path.value ? node.path : StrCopy(&state->sidebar.treeArena, key), (u32)state->sidebar.treeNodes.header.count);
    return (u32)state->sidebar.treeNodes.header.count - 1;
}

// The subfolders of a folder by name, with their hidden (1) and system (2) marks.
typedef struct Prog__TreeFound {
    String *names;
    u64 *marks;
    u64 count;
} Prog__TreeFound;

function void Prog__TreeRun(P_Job *job)
{
    const String *folder = job->input;
    P_DirectoryResult listed = P_EnumerateDirectory(&job->arena, *folder, &job->cancelToken);
    u64 total = listed.files.header.count;
    if (listed.errorCode || listed.cancelled) return;
    Prog__TreeFound *result = job->result = ArenaPushStruct(&job->arena, Prog__TreeFound);
    result->names = ArenaPushArray(&job->arena, Max(total, (u64)1), String);
    result->marks = ArenaPushArray(&job->arena, Max(total, (u64)1), u64);
    for (u64 i = 0; i < total; ++i) {
        const P_File *file = &listed.files.v[i];
        if (file->kind != P_FileKind_Directory) continue;
        result->names[result->count] = file->name;
        result->marks[result->count++] = (file->hidden ? 1u : 0u) | (file->system ? 2u : 0u);
    }
    Prog__SortNames(&job->arena, result->names, result->marks, result->count);
}

function b32 Prog__TreeDone(Prog_State *state, P_Job *job)
{
    const String *folder = job->input;
    const Prog__TreeFound *found = job->result;
    // A listing that failed leaves the subfolders found before.
    u32 node = Prog_TreeNodeOf(state, *folder, false);
    if (state->sidebar.treeListings) --state->sidebar.treeListings;
    if (node != UINT32_MAX) {
        state->sidebar.treeNodes.v[node].listing = false;
        if (found) Prog__TreeTake(state, *folder, found->names, found->marks, found->count);
        if (state->sidebar.treeNodes.v[node].again) {
            state->sidebar.treeNodes.v[node].again = false;
            Prog__TreeList(state, node);
        }
    }
    return true;
}

global const Prog_JobType Prog_TreeJob = { .name = "SidebarTree", .queue = Prog_Queue_Quick, .run = Prog__TreeRun, .done = Prog__TreeDone };

// Lists the subfolders of the tree's folder `node` in a job; one asked for while its listing runs is listed again after it.
function void Prog__TreeList(Prog_State *state, u32 node)
{
    Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    if (folder->listing) {
        folder->again = true;
        return;
    }
    folder->listing = true;
    ++state->sidebar.treeListings;
    P_Job *job = Prog_JobCreate(state, &Prog_TreeJob, Prog_JobOwner_Window);
    String *path = job->input = ArenaPushStruct(&job->arena, String);
    *path = StrCopy(&job->arena, folder->path);
    P_JobSubmit(job);
}

// The subfolders a listing of `path` found, sorted by name, with their hidden (1) and system (2) marks, for its node in the tree, in the room of the ones before when they fit.
function void Prog__TreeTake(Prog_State *state, String path, const String *names, const u64 *marks, u64 count)
{
    u32 node = Prog_TreeNodeOf(state, path, false);
    if (node == UINT32_MAX) return;
    Prog_TreeNode *before = &state->sidebar.treeNodes.v[node];
    u32 *children = before->children && count <= before->childCount ? before->children : ArenaPushArray(&state->sidebar.treeArena, Max(count, (u64)1), u32);
    for (u64 i = 0; i < count; ++i) {
        String joined = Prog_JoinPath(&state->frameArena, path, names[i]);
        u32 child = Prog_TreeNodeOf(state, joined, true);
        Prog_TreeNode *folder = &state->sidebar.treeNodes.v[child];
        // One made from a path typed in other case takes the case the listing has.
        if (!StrIsEqual(folder->path, joined)) folder->path = StrCopy(&state->sidebar.treeArena, joined);
        folder->hidden = (marks[i] & 1) != 0;
        folder->system = (marks[i] & 2) != 0;
        children[i] = child;
    }
    Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    folder->children = children;
    folder->childCount = (u32)count;
    folder->listed = true;
}

// Unfolds the tree's folder `node`, listing it again for what changed in it, or folds it.
function void Prog_SidebarTreeToggle(Prog_State *state, u32 node)
{
    if (node >= state->sidebar.treeNodes.header.count) return;
    Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    folder->open = !folder->open;
    folder->easing = true;
    if (folder->open) Prog__TreeList(state, node);
}

// A folder whose items changed is listed again for the tree while it is unfolded or was listed there, so that one listed without subfolders gets its arrow when one comes.
function void Prog_TreeChanged(Prog_State *state, String path)
{
    u32 node = state->options.sidebarTree ? Prog_TreeNodeOf(state, path, false) : UINT32_MAX;
    if (node != UINT32_MAX && (state->sidebar.treeNodes.v[node].open || state->sidebar.treeNodes.v[node].listed)) Prog__TreeList(state, node);
}

// A server says nothing of its changes, so the lists that show its folder `path`, in which something was changed from here, are told: those of
// the other panels, and `here` the current one's, which reloads on its own after most operations.
function void Prog_ServerListsChanged(Prog_State *state, String path, b32 here)
{
    if (!P_IsServerPath(path)) return;
    u32 current = state->currentPanel;
    for (u32 panel = 0; panel < state->panelCount; ++panel) {
        if (panel == current && !here) continue;
        Prog_UsePanel(state, panel);
        if (!StrIsEqual(state->tab.directory.path, path) && !(state->tab.directory.expanded && Prog_IsUnder(path, state->tab.directory.path))) continue;
        state->panel.watchDirty = true;
        Prog_WakeAt(state, PlatformNowMicroseconds());
    }
    Prog_UsePanel(state, current);
}

// The folder shown, listed, brings its subfolders as they are now to the tree, so that one without any loses its arrow, and one first shown has its node from then on; an expanded listing's nested items are no subfolders.
function void Prog_TreeListed(Prog_State *state)
{
    String path = state->tab.directory.path;
    if (!state->options.sidebarTree || state->tab.directory.expanded || state->tab.directory.archive || !Prog_TreeFolder(path) || !Prog__TreeRoot(state, path).length) return;
    u32 node = Prog_TreeNodeOf(state, path, true);
    // A listing leaves out the hidden and system folders the panel does not show; where the tree knows of some, it lists the folder whole itself.
    const Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    for (u32 i = 0; i < folder->childCount; ++i) {
        const Prog_TreeNode *child = &state->sidebar.treeNodes.v[folder->children[i]];
        if ((child->hidden && !state->tab.showHidden) || (child->system && !state->options.showSystem)) {
            Prog__TreeList(state, node);
            return;
        }
    }
    Scratch scratch = GetScratch();
    u64 count = 0;
    String *names = ArenaPushArray(scratch.arena, Max(state->tab.directory.count, (u64)1), String);
    u64 *marks = ArenaPushArray(scratch.arena, Max(state->tab.directory.count, (u64)1), u64);
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const P_File *file = &state->tab.directory.entries[i].file;
        if (file->kind != P_FileKind_Directory || StrIndexChar(file->name, '/', SSF_None).exists) continue;
        names[count] = file->name;
        marks[count++] = (file->hidden ? 1u : 0u) | (file->system ? 2u : 0u);
    }
    Prog__SortNames(scratch.arena, names, marks, count);
    Prog__TreeTake(state, state->tab.directory.path, names, marks, count);
    ReleaseScratch(scratch);
}

// The old tree's node `node`, in `from`, copied into the tree that replaces it, with its subfolders while it is unfolded and listed; a folded one's are left behind, to be listed again as it unfolds, though one listed without any stays so.
function u32 Prog__TreeKeep(Prog_State *state, const Prog_TreeNodes *from, u32 node, u32 depth)
{
    const Prog_TreeNode *old = &from->v[node];
    u32 kept = Prog_TreeNodeOf(state, old->path, true);
    state->sidebar.treeNodes.v[kept].open = old->open;
    state->sidebar.treeNodes.v[kept].hidden = old->hidden;
    state->sidebar.treeNodes.v[kept].system = old->system;
    state->sidebar.treeNodes.v[kept].easing = old->easing;
    state->sidebar.treeNodes.v[kept].listed = old->listed && !old->childCount;
    if (!old->open || !old->listed || depth >= 64) return kept;
    u32 *children = ArenaPushArray(&state->sidebar.treeArena, Max(old->childCount, 1u), u32);
    for (u32 i = 0; i < old->childCount; ++i) children[i] = Prog__TreeKeep(state, from, old->children[i], depth + 1);
    state->sidebar.treeNodes.v[kept].children = children;
    state->sidebar.treeNodes.v[kept].childCount = old->childCount;
    state->sidebar.treeNodes.v[kept].listed = true;
    return kept;
}

// Copies the tree down to what it shows, from the drives and shares through the unfolded folders, into an arena of its own, letting the rest go.
function void Prog__TreeCompact(Prog_State *state)
{
    Arena arena = state->sidebar.treeArena;
    Prog_TreeNodes nodes = state->sidebar.treeNodes;
    Prog_TreeMap map = state->sidebar.treeMap;
    String followed = state->sidebar.treeFollowed;
    state->sidebar.treeArena = (Arena){0};
    state->sidebar.treeNodes = (Prog_TreeNodes){0};
    state->sidebar.treeMap = (Prog_TreeMap){0};
    for (u64 i = 0; i < state->sidebar.drives.header.count + state->sidebar.shares.header.count; ++i) {
        String root = i < state->sidebar.drives.header.count ? state->sidebar.drives.v[i].path : state->sidebar.shares.v[i - state->sidebar.drives.header.count].path;
        u32 node = map.header.count ? MapsGet(map, u32, Prog__TreeKey(&state->frameArena, root)) : 0;
        if (node) Prog__TreeKeep(state, &nodes, node - 1, 0);
    }
    state->sidebar.treeFollowed = StrCopy(&state->sidebar.treeArena, followed);
    ArenaRelease(&arena);
    state->sidebar.treeKept = state->sidebar.treeNodes.header.count;
    state->sidebar.treeKeptBytes = ArenaPos(&state->sidebar.treeArena);
}

// Copies the tree down to what it shows once it is twice what it kept the last time and no listing for it runs, then unfolds it down to the folder the active panel shows, under its drive or share, when that changed.
function void Prog__TreeUpdate(Prog_State *state)
{
    if (!state->options.sidebarTree) return;
    if (!state->sidebar.treeListings && (state->sidebar.treeNodes.header.count > 2 * state->sidebar.treeKept + 4096 || ArenaPos(&state->sidebar.treeArena) > 2 * state->sidebar.treeKeptBytes + (UINT64_C(8) << 20))) {
        Prog__TreeCompact(state);
    }
    String path = state->tab.directory.path;
    if (StrIsEqual(path, state->sidebar.treeFollowed) || state->tab.directory.archive || !Prog_TreeFolder(path)) return;
    String root = Prog__TreeRoot(state, path);
    if (!root.length) return;
    state->sidebar.treeFollowed = StrCopy(&state->sidebar.treeArena, path);
    // The drive or share itself shown, folded, stays as it is, and has its own row to show it.
    if (Prog__TreeIsRoot(path, root)) return;
    state->sidebar.treeReveal = true;
    for (String folder = Prog_ParentPath(path); folder.length && Prog_UnderRoot(folder, root);) {
        // A share's root comes back from its parent with a slash after it, which its row's path has not.
        if (Prog__TreeIsRoot(folder, root)) folder = root;
        u32 node = Prog_TreeNodeOf(state, folder, true);
        if (!state->sidebar.treeNodes.v[node].open) {
            state->sidebar.treeNodes.v[node].open = true;
            state->sidebar.treeNodes.v[node].easing = true;
            Prog__TreeList(state, node);
        }
        String parent = Prog_ParentPath(folder);
        if (Prog_PathsEqual(folder, root) || StrIsEqual(parent, folder)) break;
        folder = parent;
    }
}

// Whether the sidebar's tree shows its folder `folder`, as the panel would: a hidden or system one only with those files shown, or holding the folder shown, so that the way down to it shows whole.
function b32 Prog__TreeShows(const Prog_State *state, const Prog_TreeNode *folder)
{
    return ((!folder->hidden || state->tab.showHidden) && (!folder->system || state->options.showSystem)) || Prog_UnderRoot(state->tab.directory.path, folder->path);
}

// Whether the tree's folder `node` has a subfolder to show, once listed.
function b32 Prog__TreeHasRows(const Prog_State *state, u32 node)
{
    const Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    for (u32 i = 0; i < folder->childCount; ++i) if (Prog__TreeShows(state, &state->sidebar.treeNodes.v[folder->children[i]])) return true;
    return false;
}

// How many rows are under the tree's folder `node` while it is unfolded, counted without blocks for those out of sight, once a frame.
function u32 Prog__TreeRows(Prog_State *state, u32 node)
{
    Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    if (folder->rowsFrame == UI->frameIndex + 1) return folder->rows;
    u32 result = 0;
    for (u32 i = 0; i < folder->childCount; ++i) {
        u32 child = folder->children[i];
        if (!Prog__TreeShows(state, &state->sidebar.treeNodes.v[child])) continue;
        result += 1 + (state->sidebar.treeNodes.v[child].open ? Prog__TreeRows(state, child) : 0);
    }
    folder = &state->sidebar.treeNodes.v[node];
    folder->rows = result;
    folder->rowsFrame = UI->frameIndex + 1;
    return result;
}

// The key of the box of the rows under the tree's folder `node` at `depth`, by its path, which a copy of the tree down to what it shows keeps.
function UI_Key Prog__TreeBodyKey(Prog_State *state, u32 node, u32 depth)
{
    return UI_KeyFromStr(0, StrFormat(&state->frameArena, "TreeBody/%u/%S", depth, state->sidebar.treeNodes.v[node].path));
}

// How tall the rows under the tree's folder `node` at `depth` stand: their box's height while it eases, the last layout's, and all of them while it is unfolded otherwise.
function f32 Prog__TreeBodyHeight(Prog_State *state, u32 node, u32 depth, f32 row)
{
    const Prog_TreeNode *folder = &state->sidebar.treeNodes.v[node];
    if (!folder->open && !folder->easing) return 0;
    UI_Block *body = folder->easing ? UI_Find(Prog__TreeBodyKey(state, node, depth)) : NULL;
    if (body) return body->rect.y1 - body->rect.y0;
    return folder->easing ? 0 : (f32)Prog__TreeRows(state, node) * row;
}

// The view each folder is shown in, kept for the folder alone or with those below it.

// What the current panel shows a folder with.
function Prog_ViewSettings Prog_CurrentView(const Prog_State *state)
{
    return (Prog_ViewSettings){ state->tab.zoom, state->tab.sort, state->tab.descending, state->tab.folderSort, state->tab.columnSet, state->tab.groupBy };
}

function void Prog__SetCurrentView(Prog_State *state, Prog_ViewSettings view)
{
    state->tab.zoom = view.zoom;
    state->tab.sort = view.sort;
    state->tab.descending = view.descending;
    state->tab.folderSort = view.folders;
    state->tab.columnSet = view.columns;
    state->tab.groupBy = view.groupBy;
}

// One zoom step in or out: a view at a time up to M Icons, then the icon sizes a step apart.
function u32 Prog_ZoomStepped(u32 zoom, b32 up)
{
    if (up) return zoom < Prog_ZoomIcons ? Min(zoom + Prog_ZoomList, (u32)Prog_ZoomIcons) : Min(zoom + Prog_ZoomStep, (u32)Prog_ZoomMax);
    if (zoom > Prog_ZoomIcons) return Max(zoom - Prog_ZoomStep, (u32)Prog_ZoomIcons);
    return zoom >= Prog_ZoomList ? zoom - Prog_ZoomList : 0;
}

// A zoom read from Session.conf or FolderViews.conf; files from before zoom counted tenths of a percent hold a level from 0 to 16.
function u32 Prog_ZoomFromSaved(u64 value)
{
    if (value < 3) return (u32)value * Prog_ZoomList;
    if (value <= 16) return (u32)Min((u64)Prog_ZoomIcons + (value - 3) * Prog_ZoomStep, (u64)Prog_ZoomXL);
    return (u32)Min(value, (u64)Prog_ZoomMax);
}

// A FolderViews.conf line: its zoom, sort, whether that is descending, the folder sort, the grouping when there is one and the columns, then
// the path, which may hold spaces; lines from before the folder sort and the columns have only the first three. False when `line` is not one.
function b32 Prog__ParseFolderView(String line, Prog_ViewSettings *view, String *path)
{
    u64 a = 0, b = 0, c = 0, d = 0, e = 0;
    if (!Prog_TakeNumber(&line, &a) || !Prog_TakeNumber(&line, &b) || !Prog_TakeNumber(&line, &c)) return false;
    *view = (Prog_ViewSettings){ Prog_ZoomFromSaved(a), (u8)Min(b, (u64)Prog_Sort_Count - 1), c != 0, Prog_FolderSort_First, {0}, Prog_GroupBy_None };
    String rest = line;
    if (Prog_TakeNumber(&rest, &d)) {
        // The columns' text starts with a letter or a dash, so a number before it is the grouping.
        if (Prog_TakeNumber(&rest, &e)) view->groupBy = (u8)Min(e, (u64)Prog_GroupBy_Count - 1);
        Index space = StrIndexChar(rest, ' ', SSF_None);
        if (!space.exists || !Prog_ParseColumns(StrFromTo(rest, 0, (i64)space.value), &view->columns)) return false;
        view->folders = (u8)Min(d, (u64)Prog_FolderSort_Count - 1);
        line = StrFrom(rest, space.value + 1);
    }
    *path = line;
    return true;
}

// FolderViews.conf keys a folder's own view by its path, and the view of a folder and the folders below it by the path and "/*" after it.

// The folder a key of a folder and the folders below it names, as "C:/Games" for "C:/Games/*" and "C:/" for "C:/*"; empty for another key.
function String Prog__FolderViewTree(String key)
{
    if (key.length < 2 || key.value[key.length - 1] != '*' || key.value[key.length - 2] != '/') return (String){0};
    String folder = StrFromTo(key, 0, (i64)key.length - 1);
    if (folder.length > 1 && folder.value[folder.length - 2] != ':') --folder.length;
    return folder;
}

// The key of `path` kept with its subfolders: its path and "/*", which a folder that is no path, as This PC, joins as "This PC/*" rather than "*".
function String Prog__FolderViewTreeKey(Arena *arena, String path)
{
    return StrFormat(arena, path.length && path.value[path.length - 1] == '/' ? "%S*" : "%S/*", path);
}

// How `path`'s view is kept and as what: by its own line (Prog_ViewScope_Folder), its own with its subfolders' (Prog_ViewScope_Tree), the nearest folder above it kept with its subfolders (Prog_ViewScope_Inherited), or not at all.
// `key`, when given, gets the key of the line that keeps it.
function Prog_ViewScope Prog_FolderViewScope(const Prog_State *state, String path, Prog_ViewSettings *view, String *key)
{
    Prog_ViewScope result = Prog_ViewScope_None;
    u64 nearest = 0;
    for (u64 i = 0; path.length && i < state->browser.folderViews.header.count; ++i) {
        String at;
        Prog_ViewSettings found;
        if (!Prog__ParseFolderView(state->browser.folderViews.v[i], &found, &at)) continue;
        if (StrIsEqual(at, path)) {
            *view = found;
            if (key) *key = at;
            return Prog_ViewScope_Folder;
        }
        String tree = Prog__FolderViewTree(at);
        if (tree.length >= Max(nearest, (u64)1) && Prog_PathInside(path, tree)) {
            nearest = tree.length;
            *view = found;
            if (key) *key = at;
            result = tree.length == path.length ? Prog_ViewScope_Tree : Prog_ViewScope_Inherited;
        }
    }
    return result;
}

// The kept view of folder `path`, its own or a folder's above it kept with its subfolders; false when it has none.
function b32 Prog_FolderView(const Prog_State *state, String path, Prog_ViewSettings *view)
{
    return Prog_FolderViewScope(state, path, view, NULL) != Prog_ViewScope_None;
}

// The view new tabs and splits start in: the settings' view, by name with the usual columns.
function Prog_ViewSettings Prog_DefaultView(const Prog_State *state)
{
    local_persist const u32 zooms[Prog_NewTabView_Count] = { 0, Prog_ZoomList, Prog_ZoomColumns, Prog_ZoomIcons, Prog_ZoomLarge, Prog_ZoomXL };
    return (Prog_ViewSettings){ .zoom = zooms[Min((u32)state->options.newTabView, (u32)Prog_NewTabView_Count - 1)], .folders = Prog_FolderSort_First };
}

// Whether two views are the same, their columns by their text, which rounds their shares as the file does.
function b32 Prog__SameView(Prog_ViewSettings a, Prog_ViewSettings b)
{
    Scratch scratch = GetScratch();
    b32 result = a.zoom == b.zoom && a.sort == b.sort && a.descending == b.descending && a.folders == b.folders && a.groupBy == b.groupBy &&
                 StrIsEqual(Prog_ColumnsText(scratch.arena, a.columns), Prog_ColumnsText(scratch.arena, b.columns));
    ReleaseScratch(scratch);
    return result;
}

// Keeps the view under `key` as `view`, or with NULL lets it go, and saves the list; the lines of `also`, when given, go too.
function void Prog__SetFolderViewKey(Prog_State *state, String key, String also, const Prog_ViewSettings *view)
{
    Scratch scratch = GetScratch();
    u64 count = state->browser.folderViews.header.count, kept = 0;
    String *lines = ArenaPushArray(scratch.arena, count + 1, String);
    for (u64 i = 0; i < count; ++i) {
        String at;
        Prog_ViewSettings view;
        if (!Prog__ParseFolderView(state->browser.folderViews.v[i], &view, &at) || (!StrIsEqual(at, key) && !(also.length && StrIsEqual(at, also)))) lines[kept++] = state->browser.folderViews.v[i];
    }
    String path = key;
    if (view) {
        // The grouping only when there is one, so that a line without it still reads in an older Lantern.
        String groupBy = view->groupBy ? StrFormat(scratch.arena, "%u ", (u32)view->groupBy) : (String){0};
        lines[kept++] = StrFormat(scratch.arena, "%u %u %u %u %S%S %S", view->zoom, (u32)view->sort, view->descending ? 1u : 0u, (u32)view->folders, groupBy,
                                  Prog_ColumnsText(scratch.arena, view->columns), path);
    }
    Prog_SetList(&state->browser.folderViewArena, &state->browser.folderViews, lines, kept);
    Prog_SaveList(state, Prog_FolderViewsFile, state->browser.folderViews);
    ReleaseScratch(scratch);
}

// Keeps `path`'s own view as `view`, or with NULL lets it go, whether it was kept alone or with its subfolders.
function void Prog__SetFolderView(Prog_State *state, String path, const Prog_ViewSettings *view)
{
    Scratch scratch = GetScratch();
    Prog__SetFolderViewKey(state, path, Prog__FolderViewTreeKey(scratch.arena, path), view);
    ReleaseScratch(scratch);
}

function void Prog__ApplyFolderView(Prog_State *state, String path)
{
    Prog_ViewSettings view;
    if (Prog_FolderView(state, path, &view)) {
        if (!state->tab.ownView) {
            state->tab.ownView = true;
            state->tab.ownSettings = Prog_CurrentView(state);
        }
        Prog__SetCurrentView(state, view);
    } else if (state->tab.ownView) {
        state->tab.ownView = false;
        Prog__SetCurrentView(state, state->tab.ownSettings);
    }
}

// A locked folder keeps what its view is changed to, once nothing is being dragged, such as a column's edge; a folder below one kept with its subfolders leaves that one's alone, and shows as changed until its view is restored.
function void Prog_KeepLockedView(Prog_State *state)
{
    Prog_ViewSettings saved;
    if (!state->tab.ownView || (UI && UI->activeKey) || !state->tab.directory.path.length) return;
    String key = {0};
    if (!Prog_FolderViewScope(state, state->tab.directory.path, &saved, &key)) return;
    Prog_ViewSettings shown = Prog_CurrentView(state);
    if (Prog__SameView(shown, saved)) return;
    Scratch scratch = GetScratch();
    Prog__SetFolderViewKey(state, StrCopy(scratch.arena, key), (String){0}, &shown);
    ReleaseScratch(scratch);
}

// Keeps the shown folder's view as the panel shows it, for it alone or with its subfolders, or with Prog_ViewScope_None lets it go; what the panel shows stays either way.
function void Prog_SetFolderViewScope(Prog_State *state, Prog_ViewScope scope)
{
    String path = state->tab.directory.path;
    if (!path.length) return;
    Prog_ViewSettings shown = Prog_CurrentView(state);
    Scratch scratch = GetScratch();
    String tree = Prog__FolderViewTreeKey(scratch.arena, path);
    if (scope == Prog_ViewScope_Tree) Prog__SetFolderViewKey(state, tree, path, &shown);
    else Prog__SetFolderViewKey(state, path, tree, scope == Prog_ViewScope_Folder ? &shown : NULL);
    ReleaseScratch(scratch);
    if (scope != Prog_ViewScope_None) Prog__ApplyFolderView(state, path);
}

// Back to the panel's own view after the shown folder's lets go of its, listed again when its order changes.
function void Prog__RestoreOwnView(Prog_State *state)
{
    if (!state->tab.ownView) return;
    Prog_ViewSettings own = state->tab.ownSettings;
    b32 resort = state->tab.sort != own.sort || state->tab.descending != own.descending || state->tab.folderSort != own.folders, regroup = state->tab.groupBy != own.groupBy;
    Prog__ApplyFolderView(state, state->tab.directory.path);
    if (resort) Prog_Reload(state);
    else if (regroup) Prog_ApplyFilter(state, false);
}

// Locks the shown folder's view as the panel shows it, for it alone, or lets its own lock go, alone or with its subfolders; a folder whose
// view comes from one above it gets a lock of its own. What the panel shows stays either way; the panel's own comes back in the next folder
// without a lock.
function void Prog_ToggleFolderView(Prog_State *state)
{
    Prog_ViewSettings view;
    Prog_ViewScope scope = Prog_FolderViewScope(state, state->tab.directory.path, &view, NULL);
    Prog_SetFolderViewScope(state, scope == Prog_ViewScope_Folder || scope == Prog_ViewScope_Tree ? Prog_ViewScope_None : Prog_ViewScope_Folder);
}

function void Prog_ClearFolderViews(Prog_State *state)
{
    Prog_SetList(&state->browser.folderViewArena, &state->browser.folderViews, NULL, 0);
    Prog_SaveList(state, Prog_FolderViewsFile, state->browser.folderViews);
    Prog__RestoreOwnView(state);
}

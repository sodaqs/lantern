// From folder to folder: up, back, the trail to where one was, and where the focus lands.

// Whether the shown folder's items are out of other programs' reach: inside an archive, or on a server.
function b32 Prog_Distant(const Prog_State *state) { return state->tab.directory.archive || P_IsServerPath(state->tab.directory.path); }

// The focused item by its path, or the folder shown with a slash after it when nothing is focused.
function String Prog_FocusedPath(const Prog_State *state, Arena *arena)
{
    b32 focused = state->tab.hasFocus && state->tab.focusedRow < state->tab.directory.count;
    return focused ? Prog_JoinPath(arena, state->tab.directory.path, state->tab.directory.entries[state->tab.focusedRow].file.name) : StrFormat(arena, "%S/", state->tab.directory.path);
}

// Whether the user went on to another item since a transfer started with `focusedAtStart` focused: that item is still listed and the
// keyboard is on another. Nothing focused then, or the item gone, as a listing then puts the keyboard on a row by itself, is not that.
function b32 Prog_WentOn(const Prog_State *state, Arena *arena, String focusedAtStart)
{
    if (!focusedAtStart.length || focusedAtStart.value[focusedAtStart.length - 1] == '/') return false;
    if (StrIsEqual(Prog_FocusedPath(state, arena), focusedAtStart)) return false;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        if (StrIsEqual(Prog_JoinPath(arena, state->tab.directory.path, state->tab.directory.entries[i].file.name), focusedAtStart)) return true;
    }
    return false;
}

// Where listing row `row` is in the view, or UINT64_MAX when the filter hides it.
function u64 Prog_ViewPosition(const Prog_State *state, u64 row)
{
    return state->tab.viewAt && row < state->tab.directory.count ? state->tab.viewAt[row] : UINT64_MAX;
}

// The server a network path is on, as "//nas" for "//nas/media/x"; empty for any other path.
function String Prog_PathServer(String path)
{
    if (path.length < 3 || path.value[0] != '/' || path.value[1] != '/' || path.value[2] == '?' || path.value[2] == '.' || path.value[2] == '/') return (String){0};
    Index slash = StrIndexChar(StrFrom(path, 2), '/', SSF_None);
    return slash.exists ? StrFromTo(path, 0, (i64)slash.value + 2) : path;
}

// Where Up goes from `path`: its parent, the server from a share's root, the Network from a server, where there is one, and This PC from it
// or from a drive's root, and nowhere from This PC.
function String Prog_UpPath(String path)
{
    if (StrIsEqual(path, Prog_ThisPC)) return (String){0};
    String network = P_NetworkFolder();
    if (network.length && StrIsEqual(path, network)) return Prog_ThisPC;
    String server = Prog_PathServer(path), trimmed = path;
    while (trimmed.length > server.length && trimmed.value[trimmed.length - 1] == '/') --trimmed.length;
    if (server.length && trimmed.length > server.length && !StrIndexChar(StrFrom(trimmed, server.length + 1), '/', SSF_None).exists) return server;
    String parent = Prog_ParentPath(path);
    if (!parent.length || StrIsEqual(parent, path)) return !path.length ? (String){0} : server.length && network.length ? network : Prog_ThisPC;
    return parent;
}

// Where Back goes: the folder before in the history, or with none, the one Up goes to.
function String Prog_BackPath(const Prog_State *state)
{
    return state->tab.historyAt > 0 ? state->tab.history.v[state->tab.historyAt - 1] : Prog_UpPath(state->tab.directory.path);
}

// Back to the folder before in the history; with none, the folder above goes in before this one, so that Forward comes back.
function void Prog_GoBack(Prog_State *state)
{
    if (state->tab.historyAt > 0) {
        Prog_RequestDirectory(state, state->tab.history.v[state->tab.historyAt - 1], false, state->tab.historyAt - 1);
        return;
    }
    String up = Prog_UpPath(state->tab.directory.path);
    if (!up.length) return;
    if (!state->tab.history.header.count) ArrayPush(&state->tab.historyArena, state->tab.history, StrCopy(&state->tab.historyArena, state->tab.directory.path));
    ArrayInsert(&state->tab.historyArena, state->tab.history, 0, StrCopy(&state->tab.historyArena, up));
    state->tab.historyAt = 1;
    Prog_RequestDirectory(state, up, false, 0);
}

// The tab's trail, when it goes on from the folder shown, or This PC shows; empty otherwise.
function String Prog_TrailText(const Prog_State *state)
{
    String trail = StrMake(state->tab.trail.text, state->tab.trail.length), path = state->tab.directory.path;
    while (path.length > 1 && path.value[path.length - 1] == '/' && !(path.length == 3 && path.value[1] == ':')) --path.length;
    if (StrIsEqual(path, Prog_ThisPC)) return trail;
    if (path.length && path.value[path.length - 1] == '/') --path.length;
    b32 below = trail.length >= path.length && StrIsEqual(StrFromTo(trail, 0, (i64)path.length), path) && (trail.length == path.length || trail.value[path.length] == '/');
    return below ? trail : (String){0};
}

// A folder deeper than the trail, or off it, becomes the trail; This PC keeps it.
function void Prog__FollowTrail(Prog_State *state, String path)
{
    if (StrIsEqual(path, Prog_ThisPC)) return;
    String trail = StrMake(state->tab.trail.text, state->tab.trail.length);
    while (path.length > 1 && path.value[path.length - 1] == '/' && !(path.length == 3 && path.value[1] == ':')) --path.length;
    String bare = path.length && path.value[path.length - 1] == '/' ? StrFromTo(path, 0, (i64)path.length - 1) : path;
    b32 within = trail.length > bare.length && StrIsEqual(StrFromTo(trail, 0, (i64)bare.length), bare) && trail.value[bare.length] == '/';
    if (within || path.length > sizeof(state->tab.trail.text)) return;
    MemCopy(state->tab.trail.text, path.value, path.length);
    state->tab.trail.length = (u32)path.length;
}

// Selects `name` in the current panel's next listing; another panel's, as an inspector's folder list, leaves it waiting.
function b32 Prog_SelectNext(Prog_State *state, String name)
{
    if (name.length > sizeof(state->browser.selectText)) return false;
    MemCopy(state->browser.selectText, name.value, name.length);
    state->browser.selectLength = (u32)name.length;
    state->browser.selectPanel = Prog_PanelId(state);
    return true;
}

// The name an item `leaf` placed into `folder` is listed by: itself in the shown folder, its path from there in a folder its tree unfolds;
// empty where it is not listed.
function String Prog_ListedName(Arena *arena, const Prog_State *state, String folder, String leaf)
{
    String shown = state->tab.directory.path;
    if (StrIsEqual(folder, shown)) return leaf;
    if (!state->tab.directory.tree || !shown.length || !Prog_IsUnder(folder, shown) || folder.length == shown.length) return (String){0};
    String inner = StrFrom(folder, shown.length + (shown.value[shown.length - 1] == '/' ? 0 : 1));
    return Prog_TreeIsOpen(state, inner) ? Prog_JoinPath(arena, inner, leaf) : (String){0};
}

function void Prog_Reload(Prog_State *state)
{
    String path = state->tab.directory.path;
    b32 addHistory = false, passing = false;
    u64 historyAt = state->tab.historyAt;
    if (state->panel.directoryJob) {
        Prog_ListInput *input = state->panel.directoryJob->input;
        path = input->path;
        addHistory = input->addHistory;
        historyAt = input->historyAt;
        passing = input->passing;
    }
    if (!path.length) return;
    state->browser.requestPassing = passing;
    Prog_RequestDirectory(state, path, addHistory, historyAt);
}

// Goes to `path` by Up or a crumb, passing through the folder on the way somewhere rather than opening it, which the recents do not count.
function void Prog_PassToDirectory(Prog_State *state, String path)
{
    state->browser.requestPassing = true;
    Prog_RequestDirectory(state, path, true, 0);
}

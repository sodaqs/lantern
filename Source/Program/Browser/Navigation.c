// From folder to folder: up, back, the trail to where one was, and where the focus lands.

// The focused item by its path, or the folder shown with a slash after it when nothing is focused.
function String Prog__FocusedPath(const Prog_State *state, Arena *arena)
{
    b32 focused = state->hasFocus && state->focusedRow < state->directory.count;
    return focused ? Prog_JoinPath(arena, state->directory.path, state->directory.entries[state->focusedRow].file.name) : StrFormat(arena, "%S/", state->directory.path);
}

// Whether the user went on to another item since a transfer started with `focusedAtStart` focused: that item is still listed and the
// keyboard is on another. Nothing focused then, or the item gone, as a listing then puts the keyboard on a row by itself, is not that.
function b32 Prog__WentOn(const Prog_State *state, Arena *arena, String focusedAtStart)
{
    if (!focusedAtStart.length || focusedAtStart.value[focusedAtStart.length - 1] == '/') return false;
    if (StrIsEqual(Prog__FocusedPath(state, arena), focusedAtStart)) return false;
    for (u64 i = 0; i < state->directory.count; ++i) {
        if (StrIsEqual(Prog_JoinPath(arena, state->directory.path, state->directory.entries[i].file.name), focusedAtStart)) return true;
    }
    return false;
}

// Where listing row `row` is in the view, or UINT64_MAX when the filter hides it.
function u64 Prog_ViewPosition(const Prog_State *state, u64 row)
{
    return state->viewAt && row < state->directory.count ? state->viewAt[row] : UINT64_MAX;
}

// The last component of a folder path, or the whole path for a root such as "C:/" or "/".
function String Prog__FolderName(String path)
{
    String trimmed = path;
    while (trimmed.length > 1 && trimmed.value[trimmed.length - 1] == '/' && trimmed.value[trimmed.length - 2] != ':') --trimmed.length;
    Index slash = StrIndexChar(trimmed, '/', SSF_SearchBackwards);
    return slash.exists && slash.value + 1 < trimmed.length ? StrFrom(trimmed, slash.value + 1) : trimmed;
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
    return state->historyAt > 0 ? state->history.v[state->historyAt - 1] : Prog_UpPath(state->directory.path);
}

// Back to the folder before in the history; with none, the folder above goes in before this one, so that Forward comes back.
function void Prog_GoBack(Prog_State *state)
{
    if (state->historyAt > 0) {
        Prog_RequestDirectory(state, state->history.v[state->historyAt - 1], false, state->historyAt - 1);
        return;
    }
    String up = Prog_UpPath(state->directory.path);
    if (!up.length) return;
    if (!state->history.header.count) ArrayPush(&state->historyArena, state->history, StrCopy(&state->historyArena, state->directory.path));
    ArrayInsert(&state->historyArena, state->history, 0, StrCopy(&state->historyArena, up));
    state->historyAt = 1;
    Prog_RequestDirectory(state, up, false, 0);
}

// The tab's trail, when it goes on from the folder shown, or This PC shows; empty otherwise.
function String Prog_TrailText(const Prog_State *state)
{
    String trail = StrMake(state->trail.text, state->trail.length), path = state->directory.path;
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
    String trail = StrMake(state->trail.text, state->trail.length);
    while (path.length > 1 && path.value[path.length - 1] == '/' && !(path.length == 3 && path.value[1] == ':')) --path.length;
    String bare = path.length && path.value[path.length - 1] == '/' ? StrFromTo(path, 0, (i64)path.length - 1) : path;
    b32 within = trail.length > bare.length && StrIsEqual(StrFromTo(trail, 0, (i64)bare.length), bare) && trail.value[bare.length] == '/';
    if (within || path.length > sizeof(state->trail.text)) return;
    MemCopy(state->trail.text, path.value, path.length);
    state->trail.length = (u32)path.length;
}

// Selects `name` in the current panel's next listing; another panel's, as an inspector's folder list, leaves it waiting.
function b32 Prog_SelectNext(Prog_State *state, String name)
{
    if (name.length > sizeof(state->selectText)) return false;
    MemCopy(state->selectText, name.value, name.length);
    state->selectLength = (u32)name.length;
    state->selectPanel = Prog__PanelId(state);
    return true;
}

// The name an item `leaf` placed into `folder` is listed by: itself in the shown folder, its path from there in a folder its tree unfolds;
// empty where it is not listed.
function String Prog__ListedName(Arena *arena, const Prog_State *state, String folder, String leaf)
{
    String shown = state->directory.path;
    if (StrIsEqual(folder, shown)) return leaf;
    if (!state->directory.tree || !shown.length || !Prog__IsUnder(folder, shown) || folder.length == shown.length) return (String){0};
    String inner = StrFrom(folder, shown.length + (shown.value[shown.length - 1] == '/' ? 0 : 1));
    return Prog_TreeIsOpen(state, inner) ? Prog_JoinPath(arena, inner, leaf) : (String){0};
}

function void Prog_Reload(Prog_State *state)
{
    String path = state->directory.path;
    b32 addHistory = false, passing = false;
    u64 historyAt = state->historyAt;
    if (state->directoryJob) {
        Prog_JobInput *input = state->directoryJob->input;
        path = input->path;
        addHistory = input->addHistory;
        historyAt = input->historyAt;
        passing = input->passing;
    }
    if (!path.length) return;
    state->requestPassing = passing;
    Prog_RequestDirectory(state, path, addHistory, historyAt);
}

// Goes to `path` by Up or a crumb, passing through the folder on the way somewhere rather than opening it, which the recents do not count.
function void Prog__PassToDirectory(Prog_State *state, String path)
{
    state->requestPassing = true;
    Prog_RequestDirectory(state, path, true, 0);
}

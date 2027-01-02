// The shown path as crumbs, and the dropdown of a crumb's folders.

// What a folder dropdown's item is shown and found by: its name, a drive's the one the system gives it.
function String Prog_FilesItemName(const Prog_Entry *entry)
{
    return entry->label.length ? entry->label : entry->file.name;
}

// The folder dropdown's rows the search finds, by their places in its listing, in its order.
function u32 Prog_FilesMatches(const Prog_State *state, u32 *out)
{
    String typed = Prog_EditText(&state->browser.filesSearch);
    u32 count = 0;
    for (u64 i = 0; i < state->browser.filesCount && i < UINT32_MAX; ++i) {
        if (!typed.length || Prog_FuzzyScore(Prog_FilesItemName(&state->browser.filesItems[i]), (String){0}, typed, NULL, NULL) > 0) out[count++] = (u32)i;
    }
    return count;
}

function void Prog_CloseFilesPopup(Prog_State *state)
{
    state->browser.filesOpen = false;
    if (state->browser.filesJob) P_RequestCancel(&state->browser.filesJob->cancelToken);
    state->browser.filesJob = NULL;
}

// The folder of the crumb ending at `end` of the crumbs' `path`: a drive's crumb is its root.
function String Prog_CrumbFolder(String path, u64 end)
{
    String folder = StrFromTo(path, 0, (i64)end);
    // A server's root ends with a slash, as a drive's does.
    if (P_IsServerPath(path) && end == Prog_ServerRoot(path).length) return StrFromTo(path, 0, (i64)Min(end + 1, path.length));
    return folder.length == 2 && folder.value[1] == ':' ? StrFromTo(path, 0, 3) : folder;
}

function b32 Prog__FilesDone(Prog_State *state, P_Job *job)
{
    const Prog__FilesInput *input = job->input;
    if (state->browser.filesJob == job) state->browser.filesJob = NULL;
    if (!job->result || !state->browser.filesOpen || !StrIsEqual(input->folder, state->browser.filesFolder) || P_IsCancelled(&job->cancelToken)) return false;
    ArenaRelease(&state->browser.filesListArena);
    state->browser.filesListArena = job->arena;
    job->arena = (Arena){0};
    const Prog__FilesListed *listed = job->result;
    state->browser.filesItems = listed->items;
    state->browser.filesCount = listed->count;
    state->browser.filesListed = true;
    state->browser.filesWidest = 0;
    // The folder the path goes on into is lit, until something is typed.
    for (u64 i = 0; state->browser.filesChild.length && !Prog_EditText(&state->browser.filesSearch).length && i < listed->count; ++i) {
        if (StrIsEqual(listed->items[i].file.name, state->browser.filesChild)) {
            state->browser.filesHighlight = (u32)i;
            state->browser.filesLit = state->browser.filesReveal = true;
        }
    }
    return true;
}

global const Prog_JobType Prog_FilesJob = { .name = "FilesList", .queue = Prog_Queue_Quick, .run = Prog__FilesRun, .done = Prog__FilesDone };

// Opens the folder dropdown of `folder`, listing it in a job, with its item `child` marked.
function void Prog_OpenFilesFolder(Prog_State *state, String folder, String child)
{
    Prog_CloseMenu(state);
    state->browser.typesOpen = false;
    Prog_CloseFilesPopup(state);
    ArenaClear(&state->browser.filesArena);
    state->browser.filesFolder = StrCopy(&state->browser.filesArena, folder);
    state->browser.filesChild = StrCopy(&state->browser.filesArena, child);
    state->browser.filesOpen = true;
    state->browser.filesListed = false;
    state->browser.filesItems = NULL;
    state->browser.filesCount = 0;
    state->browser.filesWidest = 0;
    state->browser.filesSearch.length = state->browser.filesSearch.cursor = state->browser.filesSearch.anchor = 0;
    ++state->browser.filesSearch.version;
    state->browser.filesHighlight = 0;
    state->browser.filesLit = state->browser.filesReveal = false;
    P_Job *job = Prog_JobCreate(state, &Prog_FilesJob, Prog_JobOwner_Window);
    Prog__FilesInput *input = job->input = ArenaPushStruct(&job->arena, Prog__FilesInput);
    input->folder = StrCopy(&job->arena, state->browser.filesFolder);
    input->showHidden = state->tab.showHidden;
    input->showSystem = state->options.showSystem;
    state->browser.filesJob = job;
    P_JobSubmit(job);
}

// Opens the dropdown of crumb `at` of the `count` ending at `ends` in `path`, with the next crumb's folder marked.
function void Prog_OpenFilesPopup(Prog_State *state, String path, const u64 *ends, u32 count, u32 at)
{
    Prog_OpenFilesFolder(state, Prog_CrumbFolder(path, ends[at]), at + 1 < count ? StrFromTo(path, ends[at] + 1, (i64)ends[at + 1]) : (String){0});
}

// A crumb goes to its folder, or opens it in a new tab with the middle button or Ctrl.
function Prog_CommandKind Prog__CrumbCommand(UI_Interaction interaction)
{
    b32 inTab = interaction.button == MouseButton_Middle || (interaction.button == MouseButton_Left && (UI->mods & KeyMod_Control));
    return inTab ? Prog_CommandKind_PanelHeaderDirInTab : Prog_CommandKind_NavigatePrefix;
}

// Where a folder's crumbs start in `path`: the deepest path root it is inside, from that root's own folder name on, else the whole path, with `drive`
// set for a drive letter's.
function u64 Prog_CrumbStart(const Prog_State *state, String path, b32 *drive)
{
    u64 rootLength = 0;
    // A server's start with it, whatever root its folder is in, as the server is what tells them from the folders here.
    *drive = false;
    if (P_IsServerPath(path)) return Prog_SchemeLength(path);
    // Without shortened paths, every crumb from the drive shows.
    for (u64 i = 0; !state->options.fullPaths && i < state->sidebar.pathRoots.header.count; ++i) {
        String root = state->sidebar.pathRoots.v[i];
        while (root.length > 1 && root.value[root.length - 1] == '/') --root.length;
        if (root.length > rootLength && path.length > root.length + 1 && path.value[root.length] == '/' && StrIsEqual(StrFromTo(path, 0, (i64)root.length), root)) {
            rootLength = root.length;
        }
    }
    *drive = !rootLength && path.length >= 2 && path.value[1] == ':';
    if (!rootLength) return path.length && path.value[0] == '/' ? 1 : 0;
    Index slash = StrIndexChar(StrFromTo(path, 0, (i64)rootLength), '/', SSF_SearchBackwards);
    return slash.exists ? slash.value + 1 : 0;
}

// The path the crumbs show: the trail of folders visited below the shown one goes on past it.
function String Prog_CrumbsPath(Prog_State *state, u64 *shownEnd)
{
    String shown = state->tab.directory.path;
    b32 thisPC = StrIsEqual(shown, Prog_ThisPC);
    String trail = state->options.noTrail ? (String){0} : Prog_TrailText(state);
    *shownEnd = thisPC ? 0 : shown.length;
    while (*shownEnd > 2 && shown.value[*shownEnd - 1] == '/') --*shownEnd;
    return trail.length ? trail : thisPC ? (String){0} : shown;
}

function u32 Prog_CrumbEnds(Prog_State *state, Arena *arena, String *path, u64 *shownEnd, u64 **ends)
{
    *path = Prog_CrumbsPath(state, shownEnd);
    b32 drive;
    u64 start = Prog_CrumbStart(state, *path, &drive), most = 1;
    // As many as the path has folders, however deep it goes.
    for (u64 i = start; i < path->length; ++i) most += path->value[i] == '/';
    *ends = ArenaPushArrayNoZero(arena, most, u64);
    u32 count = 0;
    for (u64 at = start; at < path->length && count < most;) {
        u64 end = at + StrIndexChar(StrFrom(*path, at), '/', SSF_CountOnFail).value;
        if (end > at) (*ends)[count++] = end;
        at = end + 1;
    }
    return count;
}

// The name the sidebar gives the drive `path` is on, or its letter.
function String Prog__DriveName(const Prog_State *state, String path)
{
    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) {
        const P_Place *place = &state->sidebar.drives.v[i];
        if (place->path.length >= 2 && Prog_FoldAscii((u8)place->path.value[0]) == Prog_FoldAscii((u8)path.value[0]) && place->path.value[1] == ':') return place->name;
    }
    return StrFromTo(path, 0, 2);
}

// The crumb of the folder `path` ends at, `end` long, as the path bar names it: a drive by its name, the Network and the bin by theirs.
function String Prog_CrumbLabel(Prog_State *state, String path, u64 end, b32 drive, b32 first)
{
    String folder = StrFromTo(path, 0, (i64)end);
    if (drive && first) return Prog__DriveName(state, path);
    if (P_IsServerPath(path) && end == Prog_ServerRoot(path).length) return Prog_ServerName(state, path);
    if (StrIsEqual(folder, P_NetworkFolder())) return Tr("Network");
    if (P_IsTrashFolder(folder)) return Prog_PathName(state, folder);
    u64 at = end;
    while (at > 0 && path.value[at - 1] != '/') --at;
    return StrFromTo(path, at, (i64)end);
}

// A folder as its crumbs read, "Local\Temp\Fixture", in the system's separators.
function String Prog__CrumbPath(Prog_State *state, String path)
{
    if (!path.length) return path;
    if (P_IsServerPath(path)) {
        String inside = StrFrom(path, Prog_ServerRoot(path).length);
        while (inside.length && inside.value[inside.length - 1] == '/') --inside.length;
        return StrFormat(&state->frameArena, "%S%S", Prog_ServerName(state, path), inside);
    }
    b32 drive;
    u64 start = Prog_CrumbStart(state, path, &drive);
    String rest = StrFrom(path, drive ? 2 : start);
    while (rest.length && rest.value[rest.length - 1] == '/') --rest.length;
    String text = drive ? StrFormat(&state->frameArena, "%S%S", Prog__DriveName(state, path), rest) : rest;
    return P_NativePath(&state->frameArena, text);
}

// Go To writes a folder outside the path roots from its drive letter, "C:\Program Files".
function String Prog_GoToWhere(Prog_State *state, String path)
{
    b32 drive;
    Prog_CrumbStart(state, path, &drive);
    if (!drive) return Prog__CrumbPath(state, path);
    // A drive's own root is just its letter, "C:".
    while (path.length > 2 && path.value[path.length - 1] == '/') --path.length;
    return P_NativePath(&state->frameArena, path);
}

// "C:/Git/Lantern" -> "This PC" › "Local Disk (C:)" › "Git" › "Lantern", and a folder inside one of the path roots from that root on, as "Pictures" › "Screenshots".
// Every segment but the current one opens its folder. The crumb under the pointer comes back, as the length of its path, 0 for This PC, or
// UINT64_MAX for none.
function u64 Prog__Breadcrumbs(Prog_State *state, f32 room, b32 *fromStart, const Prog_Metrics *m)
{
    u64 hovered = UINT64_MAX;
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 thisPC = StrIsEqual(state->tab.directory.path, Prog_ThisPC);
    u64 shownEnd;
    String path = Prog_CrumbsPath(state, &shownEnd);
    b32 drive;
    u64 start = Prog_CrumbStart(state, path, &drive);
    // The slot of the chevron between two crumbs.
    f32 chevron = floorf(m->line * 1.6f - 4.0f * m->scale);
    // Too long for its room, the path leaves out whole crumbs from its start, with This PC and the Network's, for a "…" that lists them, rather than cutting the first one shown in two.
    u64 *ends, stopAt = path.length;
    u32 count = Prog_CrumbEnds(state, &state->frameArena, &path, &shownEnd, &ends), skip = 0;
    if (room > 0 && count > 1) {
        f32 *widths = ArenaPushArrayNoZero(&state->frameArena, count, f32), total = 0;
        for (u32 i = 0; i < count; ++i) {
            String label = Prog_CrumbLabel(state, path, ends[i], drive, i == 0);
            if (ends[i] == shownEnd && state->tab.expanded) label = StrFormat(&state->frameArena, "%S [...]", label);
            widths[i] = R_TextWidth(m->font, label) + m->gap + (i ? chevron : 0);
            total += widths[i];
        }
        if (drive || thisPC) total += R_TextWidth(m->font, Tr("This PC")) + m->gap + chevron;
        if (P_IsServerPath(path)) total += floorf(m->line * 1.4f + 0.5f);
        if (Prog_PathServer(path).length && P_NetworkFolder().length) total += R_TextWidth(m->font, Tr("Network")) + m->gap + chevron;
        // The "…", whose separator after it the first crumb kept counts.
        f32 more = R_TextWidth(m->font, NoTr("\u2026")) + m->gap + floorf(1.6f * m->scale + 0.5f);
        // The shown folder's crumb stays, This PC's too: a trail past it too long for the rest of the room is cut at its end instead.
        u32 most = thisPC ? 0 : count - 1;
        for (u32 i = 0; i < count; ++i) if (ends[i] == shownEnd) most = i;
        if (total > room) {
            // What goes before the crumbs, This PC and the Network.
            f32 before = total;
            for (u32 i = 0; i < count; ++i) before -= widths[i];
            total = more;
            for (u32 i = 0; i < count; ++i) total += widths[i];
            while (skip < most && total > room) total -= widths[skip++];
            // With none left out, there is no "…", and what goes before is drawn instead.
            if (!skip) total += before - more;
            *fromStart = total > room;
            // Then the trail ends at its last crumb that fits whole.
            f32 used = skip ? more : before;
            for (u32 i = skip; *fromStart && i < count; ++i) {
                if (i > most && used + widths[i] > room) {
                    stopAt = ends[i - 1];
                    break;
                }
                used += widths[i];
            }
        }
    }
    if (skip) {
        // Keyed by its path, as the crumbs are, so that each panel's is its own.
        String key = StrFormat(&state->frameArena, "Crumb/More/%S", path);
        UI_Interaction button = Prog_TextButton(key, NoTr("\u2026"), NULL, UI_TextContent(), m->bar * 0.75f, m->gap * 0.5f, theme->textDim, theme->text, theme->textDim, true, m);
        if (button.clicked) {
            UI_Block *more = UI_Find(UI_KeyFromStr(0, key));
            Prog_QueueCommand(state, Prog_CommandKind_CrumbsMenu, skip, 0, button.clickOrder)->at = more ? (UI_Vec2){ more->rect.x0, more->rect.y1 } : UI->mouse;
        }
        start = ends[skip - 1];
        drive = false;
        thisPC = false;
    }
    // This PC before a drive's crumbs, whose dropdown, from the separator after it, lists the drives; while open, it is lit with the
    // separator turned down in it.
    b32 thisOpen = !skip && drive && state->browser.filesOpen && StrIsEqual(state->browser.filesFolder, Prog_ThisPC);
    if (thisOpen) {
        String name = Tr("This PC");
        UI_SetNextPrefWidth(UI_Pixels(m->gap * 0.5f + R_TextWidth(m->font, name) + chevron));
        UI_SetNextPrefHeight(UI_Pixels(m->bar * 0.75f));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextChildrenPadding((UI_Padding){ m->gap * 0.5f, 0, 0, 0 });
        UI_SetNextCornerRadius(floorf(6.4f * m->scale + 0.5f));
        UI_SetNextColors((UI_Colors){ .background = theme->selection });
        UI_Block *lit = UI_AddBlockFromKey(UI_KeyFromStr(0, S("Crumb/ThisPC")), UI_Flag_DrawBackground);
        UI_Parent(lit) {
            Prog_Label(name, UI_TextContent(), m->bar * 0.75f, 0, theme->text, 0);
            Prog_SmallIcon(Icon_ChevronDown, chevron, m->bar * 0.75f, theme->text, 0.5f, m);
        }
        state->browser.filesAnchor = lit->rect;
    } else if (drive || thisPC) {
        UI_Interaction button = Prog_TextButton(S("Crumb/ThisPC"), Tr("This PC"), NULL, UI_TextContent(), m->bar * 0.75f, m->gap * 0.5f, theme->textDim, theme->text,
                                                thisPC ? theme->text : theme->textDim, !thisPC, m);
        if (button.clicked) Prog_QueueCommand(state, Prog__CrumbCommand(button), 0, 0, button.clickOrder);
        if (UI->hotKey == UI_KeyFromStr(0, S("Crumb/ThisPC"))) hovered = 0;
    }
    // A server's crumbs follow the Network's, where there is one, which goes to it.
    b32 server = !skip && Prog_PathServer(path).length && P_NetworkFolder().length;
    if (server) {
        UI_Interaction button = Prog_TextButton(S("Crumb/Network"), Tr("Network"), NULL, UI_TextContent(), m->bar * 0.75f, m->gap * 0.5f, theme->textDim, theme->text,
                                                theme->textDim, true, m);
        if (button.clicked) Prog_QueueCommand(state, Prog__CrumbCommand(button), Prog_NetworkCrumb, 0, button.clickOrder);
        Prog_SmallIcon(Icon_ChevronRight, chevron, m->bar * 0.75f, theme->textDim, 0.5f, m);
        start = 2;
    }
    if (!skip && P_IsServerPath(path)) Prog_SmallIcon(Icon_Server, floorf(m->line * 1.4f + 0.5f), m->bar * 0.75f, theme->textDim, 1, m);
    if (drive || thisPC) {
        drive = drive || (thisPC && path.length);
    } else if (start == 1 && !skip) {
        Prog_Spacer(UI_Pixels(m->gap), UI_Pixels(Prog_StripHeight(m)));
    }
    for (u64 at = start; at < path.length && at <= stopAt;) {
        Index slash = StrIndexChar(StrFrom(path, at), '/', SSF_CountOnFail);
        u64 end = at + slash.value;
        String segment = StrFromTo(path, at, (i64)end);
        b32 current = end == shownEnd;
        if (segment.length) {
            // The separator after a crumb opens that crumb's folder dropdown; while it is open, it is drawn turned down inside the crumb.
            b32 afterOpen = at > start && state->browser.filesOpen && StrIsEqual(Prog_CrumbFolder(path, at - 1), state->browser.filesFolder);
            if (at > start && !afterOpen) {
                UI_Interaction separator = Prog_TextButton(StrFormat(&state->frameArena, "CrumbSeparator/%S", StrFromTo(path, 0, (i64)at - 1)), Icon_ChevronRight,
                                                           m->iconsSmall, UI_Pixels(chevron), m->bar * 0.75f, 0, theme->textDim, theme->text,
                                                           theme->textDim, true, m);
                if (separator.clicked) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupOpen, 0, 0, separator.clickOrder)->target = at - 1;
            } else if (drive && at == start && !thisOpen) {
                UI_Interaction separator = Prog_TextButton(S("CrumbSeparator/ThisPC"), Icon_ChevronRight, m->iconsSmall, UI_Pixels(chevron), m->bar * 0.75f, 0, theme->textDim, theme->text,
                                                           theme->textDim, true, m);
                if (separator.clicked) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupOpen, 0, 0, separator.clickOrder)->target = Prog_ThisPCCrumb;
            }
            segment = Prog_CrumbLabel(state, path, end, drive, at == 0);
            // A walk through the whole tree is marked after the folder walked.
            if (current && state->tab.expanded) segment = StrFormat(&state->frameArena, "%S [...]", segment);
            String identity = StrFormat(&state->frameArena, "Crumb/%S", StrFromTo(path, 0, (i64)end));
            if (state->browser.filesOpen && StrIsEqual(Prog_CrumbFolder(path, end), state->browser.filesFolder)) {
                b32 more = end < path.length;
                UI_SetNextPrefWidth(UI_Pixels(m->gap * 0.5f + R_TextWidth(m->font, segment) + (more ? chevron : m->gap * 0.5f)));
                UI_SetNextPrefHeight(UI_Pixels(m->bar * 0.75f));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ m->gap * 0.5f, 0, more ? 0 : m->gap * 0.5f, 0 });
                UI_SetNextCornerRadius(floorf(6.4f * m->scale + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->selection });
                UI_Block *lit = UI_AddBlockFromKey(UI_KeyFromStr(0, identity), UI_Flag_DrawBackground);
                UI_Parent(lit) {
                    Prog_Label(segment, UI_TextContent(), m->bar * 0.75f, 0, theme->text, 0);
                    if (more) Prog_SmallIcon(Icon_ChevronDown, chevron, m->bar * 0.75f, theme->text, 0.5f, m);
                }
                state->browser.filesAnchor = lit->rect;
            } else {
                UI_Interaction interaction = Prog_TextButton(identity, segment, NULL, UI_TextContent(), m->bar * 0.75f, m->gap * 0.5f,
                                                             theme->textDim, theme->text, current ? theme->text : theme->textDim, !current, m);
                if (interaction.clicked) Prog_QueueCommand(state, Prog__CrumbCommand(interaction), end, 0, interaction.clickOrder);
                // The shown folder's crumb takes no clicks, so it is found under the pointer by its place.
                UI_Block *crumb = UI->parent->last;
                if (UI->hotKey == UI_KeyFromStr(0, identity) || (UI->mouseKnown && UI->mouse.x >= crumb->rect.x0 && UI->mouse.x < crumb->rect.x1 &&
                                                                  UI->mouse.y >= crumb->rect.y0 && UI->mouse.y < crumb->rect.y1)) hovered = end;
                // Under a drag, a folder up the path takes it, lit, and opens if it is held there.
                if (!current && P_DropPending() && UI_Contains(crumb->rect, UI->mouse)) {
                    state->drop.place = StrCopy(&state->drop.placeArena, Prog_CrumbFolder(path, end));
                    crumb->props.colors.background = theme->selection;
                    crumb->flags |= UI_Flag_DrawBackground;
                }
            }
        }
        at = end + 1;
    }
    return hovered;
}

// The folder dropdown under its crumb: a box that finds in the folder's listing over a row for each item it finds, as wide as the widest name
// needs, the folder the path goes on into marked with an arrow. A click on a row goes to its folder or opens its file. It reaches down to the
// window's bottom at most, and only the rows in sight are built.
function void Prog_FilesPopup(Prog_State *state, const Prog_Metrics *m)
{
    if (!state->browser.filesOpen) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    f32 s = m->scale;
    R_Rect view = UI->root->rect;
    Prog_CloseOutside(state, S("FilesCatcher"), Prog_CommandKind_FilesPopupClose, 0);
    u32 *rows = ArenaPushArray(frame, Max(state->browser.filesCount, (u64)1), u32);
    u32 count = Prog_FilesMatches(state, rows);
    if (state->browser.filesHighlight >= count) state->browser.filesHighlight = count ? count - 1 : 0;
    if (state->browser.filesListed && state->browser.filesWidest <= 0) {
        state->browser.filesWidest = 1;
        for (u64 i = 0; i < state->browser.filesCount; ++i) state->browser.filesWidest = MaxF32(state->browser.filesWidest, R_TextWidth(m->font, Prog_FilesItemName(&state->browser.filesItems[i])));
    }
    f32 pad = floorf(6.4f * s + 0.5f), fieldHeight = floorf(32.0f * s + 0.5f), pitch = floorf(25.6f * s + 0.5f), line = MaxF32(1, floorf(1.6f * s + 0.5f));
    // It opens as the menus do, fading in while its rows spread into place.
    Prog_PopupLook look = Prog_PopupOpening(UI_KeyFromStr(0, S("FilesPopupReveal")));
    pitch = floorf(pitch * look.scale + 0.5f);
    f32 radius = floorf(8.0f * s + 0.5f), above = floorf(2.4f * s + 0.5f), iconSize = (f32)state->icons.size;
    // Under its crumb; before the first layout has placed the crumb, under the top of the window.
    R_Rect anchor = state->browser.filesAnchor;
    f32 x = anchor.x1 > anchor.x0 ? anchor.x0 : view.x0 + m->bar * 4, y = anchor.y1 > anchor.y0 ? anchor.y1 + floorf(2.4f * s + 0.5f) : view.y0 + m->bar * 2;
    f32 width = MinF32(MaxF32(floorf(188.0f * s + 0.5f), state->browser.filesWidest + floorf(69.6f * s + 0.5f)), view.x1 - view.x0 - 2 * pad);
    x = MaxF32(view.x0, MinF32(x, view.x1 - width - pad));
    u32 fits = (u32)MaxF32(1, floorf((view.y1 - pad - y - fieldHeight - line - above - pad) / pitch)), visible = Min(Max(count, 1u), fits);
    f32 listHeight = (f32)visible * pitch, height = fieldHeight + line + above + listHeight + pad;
    Prog_Popup popup = { .x = x - view.x0, .y = y - view.y0, .width = width, .height = height, .radius = radius, .opacity = look.opacity, .edge = m->stroke, .fill = Prog_FloatingFill() };
    UI_Block *box = Prog_PopupBox(UI_KeyFromStr(0, S("FilesPopup")), &popup, UI_Flag_MouseClickable, m);
    UI_Parent(box) {
        UI_Block *field = Prog_Box(UI_Flex(), UI_Pixels(fieldHeight), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(field) {
            Prog_Spacer(UI_Pixels(floorf(8.0f * s + 0.5f)), UI_Pixels(fieldHeight));
            Prog_SearchIcon(floorf(24.0f * s + 0.5f), fieldHeight, theme->textDim, 0, 0, m);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(fieldHeight));
            UI_Block *text = UI_AddBlock(UI_Flag_Clip);
            UI_Parent(text) {
                f32 top = floorf((fieldHeight - m->line) * 0.5f);
                if (!state->browser.filesSearch.length) {
                    u64 n = state->browser.filesCount;
                    String many = n >= 1000000 ? StrFormat(frame, "%.1fM", (f64)n / 1e6) : n >= 1000 ? StrFormat(frame, "%.1fK", (f64)n / 1e3) : StrFormat(frame, "%" PRIu64, n);
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, top });
                    UI_SetNextPrefHeight(UI_Pixels(m->line));
                    UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                    UI_SetNextText(StrFormat(frame, TrF("Filter %S items..."), many));
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
                }
                Prog_EditContents(&state->browser.filesSearch, 0, top, true, m);
            }
            UI_Interaction close = Prog_CloseButton(S("FilesClose"), m);
            if (close.clicked) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupClose, 0, 0, close.clickOrder);
            Prog_Spacer(UI_Pixels(floorf(4.0f * s + 0.5f)), UI_Pixels(fieldHeight));
        }
        Prog_Box(UI_Flex(), UI_Pixels(line), UI_Layout_Horizontal, theme->tabBorder, 0);
        UI_SetNextChildrenPadding((UI_Padding){ pad, above, pad, pad });
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(listHeight + above + pad));
        UI_SetNextChildrenLayout(UI_Layout_Vertical);
        b32 scrolls = count > visible;
        UI_Block *list = UI_AddBlockFromKey(UI_KeyFromStr(0, S("FilesList")), UI_Flag_Clip | (scrolls ? UI_Flag_Scrollable : 0));
        // The highlight the keyboard moved scrolls into sight.
        if (state->browser.filesReveal && list->rect.y1 > list->rect.y0) {
            f32 top = (f32)state->browser.filesHighlight * pitch;
            if (top < list->scrollOffset.y) list->scrollOffset.y = top;
            if (top + pitch > list->scrollOffset.y + listHeight) list->scrollOffset.y = top + pitch - listHeight;
            state->browser.filesReveal = false;
        }
        // The pointer lights the row it moves onto; a still pointer leaves the keyboard's highlight alone.
        b32 moved = UI->mouse.x != state->browser.filesMouse.x || UI->mouse.y != state->browser.filesMouse.y;
        state->browser.filesMouse = UI->mouse;
        String typed = Prog_EditText(&state->browser.filesSearch);
        f32 rowWidth = width - 2 * pad - (scrolls ? Prog_ScrollGutter(m) : 0), shown = list->scrollShown.y;
        u32 first = (u32)MinF32((f32)count, MaxF32(0, floorf(shown / pitch))), last = Min(count, first + visible + 1);
        UI_Parent(list) {
            for (u32 i = first; i < last; ++i) {
                const Prog_Entry *entry = &state->browser.filesItems[rows[i]];
                f32 rowY = (f32)i * pitch - shown;
                // Rows are parted by a line, and lit between the lines.
                if (i) {
                    UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY });
                    UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                    UI_SetNextPrefHeight(UI_Pixels(line));
                    UI_SetNextColors((UI_Colors){ .background = theme->separator });
                    UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                }
                UI_Key rowKey = UI_KeyFromStr(0, StrFormat(frame, "Files/%S", entry->file.name));
                if (UI->hotKey == rowKey && moved && UI_Contains(list->rect, UI->mouse)) {
                    state->browser.filesHighlight = i;
                    state->browser.filesLit = true;
                }
                b32 lit = state->browser.filesLit && i == state->browser.filesHighlight;
                UI_SetNextFloatingOffset((UI_Vec2){ 0, rowY + line });
                UI_SetNextPrefWidth(UI_Pixels(rowWidth));
                UI_SetNextPrefHeight(UI_Pixels(pitch - line));
                UI_SetNextChildrenLayout(UI_Layout_Horizontal);
                UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextChildrenPadding((UI_Padding){ floorf(6.4f * s + 0.5f), 0, floorf(10.4f * s + 0.5f), 0 });
                UI_SetNextCornerRadius(floorf(4.0f * s + 0.5f));
                UI_SetNextColors((UI_Colors){ .background = theme->selection });
                UI_Block *row = UI_AddBlockFromKey(rowKey, UI_Flag_Floating | UI_Flag_LeftMouseClickable | (lit ? UI_Flag_DrawBackground : 0));
                UI_Interaction pick = UI_InteractionFromBlock(row);
                if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupActivate, rows[i], 0, pick.clickOrder);
                UI_Parent(row) {
                    const Prog_Icon *icon = Prog_FileIcon(state, state->browser.filesFolder, entry);
                    UI_SetNextPrefWidth(UI_Pixels(iconSize + floorf(8.0f * s + 0.5f)));
                    UI_SetNextPrefHeight(UI_Pixels(pitch - line));
                    if (icon) UI_SetNextImage(icon->texture, icon->uv, (UI_Vec2){ iconSize, iconSize }, (R_Color){ 1, 1, 1, 1 });
                    UI_AddBlock(icon ? UI_Flag_DrawImage : 0);
                    String shownName = Prog_FilesItemName(entry);
                    u8 *marks = typed.length ? ArenaPushArray(frame, shownName.length + 1, u8) : NULL;
                    if (marks) Prog_FuzzyScore(shownName, (String){0}, typed, marks, NULL);
                    UI_SetNextPrefWidth(UI_Flex());
                    UI_SetNextPrefHeight(UI_Pixels(pitch - line));
                    UI_SetNextChildrenLayout(UI_Layout_Vertical);
                    UI_SetNextChildrenPadding((UI_Padding){ 0, floorf((pitch - line - m->line) * 0.5f), 0, 0 });
                    UI_Block *name = UI_AddBlock(UI_Flag_Clip);
                    UI_Parent(name) Prog_MarkedText(shownName, marks, m->font, m->line, theme->text);
                    if (state->browser.filesChild.length && StrIsEqual(entry->file.name, state->browser.filesChild)) Prog_IconBlock(Icon_ArrowLeft, 0, pitch - line, theme->text, 0.5f, m);
                }
            }
            // The rows float, so the list scrolls by a stand-in as tall as they are.
            Prog_Spacer(UI_Pixels(rowWidth), UI_Pixels((f32)count * pitch));
        }
        if (scrolls) Prog_ScrollBar(list, pitch, S("FilesList"), 1, m);
    }
}

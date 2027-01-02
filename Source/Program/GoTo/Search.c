// What Go To finds for the text typed: a path, and the folders and files that match best.

// Adds `path` and the folders listed in it to the folders Go To searches.
#define Prog_MaxKnownFolders 50000
function void Prog_NoteFolders(Prog_State *state, String path, const Prog_Entry *entries, u64 count)
{
    // ponytail: starts over when full; an index that ages out old folders could keep the busy ones.
    if (state->goTo.knownFolders.header.count + count + 1 > Prog_MaxKnownFolders) {
        ArenaClear(&state->goTo.knownArena);
        state->goTo.knownFolders = (ArrayStr){0};
        state->goTo.knownSet = (Prog_PathSet){0};
    }
    for (u64 i = 0; i <= count; ++i) {
        // Of an expanded listing only the folder's own, since the drive index has the rest and a big tree has hundreds of thousands.
        if (i < count && (entries[i].file.kind != P_FileKind_Directory || StrIndexChar(entries[i].file.name, '/', SSF_None).exists)) continue;
        String folder = i < count ? Prog_JoinPath(&state->frameArena, path, entries[i].file.name) : path;
        if (MapsGetPtrNull(state->goTo.knownSet, folder)) continue;
        folder = StrCopy(&state->goTo.knownArena, folder);
        MapsPut(&state->goTo.knownArena, state->goTo.knownSet, folder, true);
        ArrayPush(&state->goTo.knownArena, state->goTo.knownFolders, folder);
    }
}

// The folder `text` names as a shell location, such as shell:Downloads or ::{GUID}, asked of the system once for each text typed; empty for none.
function String Prog__ShellLocation(Prog_State *state, String text)
{
    if (text.length < 4 || !((text.value[0] == ':' && text.value[1] == ':') || Prog_StartsFolded(text, S("shell:")))) return (String){0};
    if (!StrIsEqual(text, state->goTo.shellText)) {
        ArenaClear(&state->goTo.shellArena);
        state->goTo.shellText = StrCopy(&state->goTo.shellArena, text);
        state->goTo.shellPath = P_ShellLocation(&state->goTo.shellArena, text);
    }
    return state->goTo.shellPath;
}

// The folder a Go To row's `path` opens: a shell location's, asked of the system now, once the row is used; the path itself for any other.
function String Prog_GoToResolved(Prog_State *state, String path)
{
    String shell = Prog__ShellLocation(state, path);
    return shell.length ? shell : path;
}

// `typed` as an absolute path, taken from the shown folder unless it starts at a root; empty when it cannot be one.
function String Prog_GoToPath(Prog_State *state, String typed)
{
    String shell = Prog__ShellLocation(state, typed);
    if (shell.length) return shell;
    if (P_IsServerPath(typed)) {
        // Without the slash typed last, except at the server's root.
        String result = P_AbsolutePath(&state->frameArena, typed);
        u64 root = Prog_ServerRoot(result).length + 1;
        while (result.length > root && result.value[result.length - 1] == '/') --result.length;
        return result;
    }
    typed = P_ExpandVariables(&state->frameArena, typed, true);
    if (!typed.length) return typed;
    u8 separator = (u8)P_NativePath(&state->frameArena, S("/")).value[0];
    b32 absolute = typed.value[0] == '/' || typed.value[0] == separator || (typed.length >= 2 && typed.value[1] == ':');
    String path = P_AbsolutePath(&state->frameArena, absolute ? typed : StrFormat(&state->frameArena, "%S/%S", state->tab.directory.path, typed));
    // Without the separator typed last, except at a root such as "C:/" or "/".
    while (path.length > 1 && path.value[path.length - 1] == '/' && path.value[path.length - 2] != ':') --path.length;
    return path;
}

// What a Go To row scores: its name and its path as the row shows it, from the root it is in or its drive, by the text typed or by `other`, it typed with the other keyboard layout on, whichever scores more.
function i32 Prog_GoToScore(const Prog_State *state, String name, String path, String typed, String other)
{
    b32 drive;
    u64 start = Prog_CrumbStart(state, path, &drive);
    String shown = StrFrom(path, drive ? 0 : start);
    while (shown.length > 2 && shown.value[shown.length - 1] == '/') --shown.length;
    i32 result = Prog_FuzzyScore(name, shown, typed, NULL, NULL);
    return other.length ? Max(result, Prog_FuzzyScore(name, shown, other, NULL, NULL) / 2) : result;
}

function u16 Prog__GoToRank(i32 score)
{
    return (u16)(Prog_GoToShortRanks - 1 - Min(Max(score, 0), (i32)Prog_GoToShortRanks - 1));
}

// Whether `name` holds each of the words of `text`, apart from case.
function b32 Prog__HoldsWords(String name, String text)
{
    for (u64 at = 0; at < text.length;) {
        while (at < text.length && text.value[at] == ' ') ++at;
        u64 end = at;
        while (end < text.length && text.value[end] != ' ') ++end;
        if (end > at && !Prog_ContainsFolded(name, StrFromTo(text, at, (i64)end))) return false;
        at = end;
    }
    return true;
}

// Whether the index's `entry` is inside a hidden folder, a name starting with "." counting as hidden.
function b32 Prog__GoToHidden(const Prog_Index *index, u32 entry)
{
    for (u32 at = entry < index->count ? index->parents[entry] : UINT32_MAX; at < index->count && index->parents[at] != UINT32_MAX; at = index->parents[at]) {
        String name = Prog_IndexName(index, at);
        if ((index->flags[at] & Prog_IndexFlag_Hidden) || (name.length && name.value[0] == '.')) return true;
    }
    return false;
}

// The index's entries whose names hold each word typed whole, so that letters scattered through long names do not crowd the rest out;
// what is inside a hidden folder only while the lists show hidden items.
function void Prog__GoToBlock(Prog_GoToLook *look, u64 block)
{
    const Prog_Index *index = look->index;
    u64 from = look->first + block * Prog_GoToBlock, to = Min(from + Prog_GoToBlock, look->first + look->count);
    Prog_GoToFound *found = look->found + block * Prog_GoToBlock;
    u32 count = 0;
    for (u64 at = from; at < to; ++at) {
        u32 entry = (u32)at;
        String name = Prog_IndexName(index, entry);
        // A root's name is its whole path.
        if (index->parents[entry] == UINT32_MAX) name = Prog_FolderName(name);
        if (!Prog__HoldsWords(name, look->text) && !(look->other.length && Prog__HoldsWords(name, look->other))) continue;
        if (!look->state->tab.showHidden && Prog__GoToHidden(index, entry)) continue;
        char made[1024];
        i32 score = Prog_GoToScore(look->state, name, Prog__IndexPathTo(made, sizeof(made), index, entry), look->text, look->other);
        if (score <= 0 || (u32)Prog_GoToShortRanks + Prog__GoToRank(score) >= look->floor) continue;
        found[count++] = (Prog_GoToFound){ entry, score };
    }
    look->foundCount[block] = count;
}

function void Prog_GoToLane(void *user, u32 lane)
{
    (void)lane;
    Prog_GoToLook *look = user;
    u64 blocks = (look->count + Prog_GoToBlock - 1) / Prog_GoToBlock;
    while (PlatformNowMicroseconds() < look->until) {
        u64 block = atomic_fetch_add(&look->next, 1);
        if (block >= blocks) break;
        Prog__GoToBlock(look, block);
    }
}

// Adds a match to the pool. A full pool keeps its better half in its order, the ranks before the one that would overflow it and of that one
// the earliest, and refuses from then on what does not rank before that one, so that the whole index is searched with little kept.
function void Prog__GoToPool(Prog_State *state, Arena *scratch, Prog_GoToItem item, u16 rank)
{
    if (rank >= state->goTo.floor) return;
    if (state->goTo.pooled == Prog_GoToPool) {
        u32 *bins = ArenaPushArray(scratch, Prog_GoToRanks, u32);
        for (u32 p = 0; p < Prog_GoToPool; ++p) ++bins[state->goTo.ranks[p]];
        u32 floor = 0, kept = 0;
        while (kept + bins[floor] <= Prog_GoToPool / 2) kept += bins[floor++];
        u32 room = Prog_GoToPool / 2 - kept, to = 0;
        for (u32 p = 0; p < Prog_GoToPool; ++p) {
            u16 r = state->goTo.ranks[p];
            if (r > floor || (r == floor && !room)) continue;
            if (r == floor) --room;
            state->goTo.ranks[to] = r;
            state->goTo.pool[to++] = state->goTo.pool[p];
        }
        state->goTo.pooled = to;
        state->goTo.floor = floor;
        if (rank >= floor) return;
    }
    state->goTo.ranks[state->goTo.pooled] = rank;
    state->goTo.pool[state->goTo.pooled++] = item;
}

// The rows Go To offers for the text typed, best first, in the frame arena: without a separator typed, the recent folders and the bookmarks
// holding it, those of folded sections left out; with one, what is inside the folder typed so far, `folder`, that starts with or holds what
// follows it. A folder not listed yet starts its listing and offers nothing until it arrives.
// Go To's section for the sidebar's group at place `n`, as its sections follow the sidebar's order: the built-in groups are its first
// sections, and a group of the user's own, g, is Prog_GoToSection_Count + g.
static_assert((u32)Prog_Group_Recents == (u32)Prog_GoToSection_Recents && (u32)Prog_Group_Places == (u32)Prog_GoToSection_Places && (u32)Prog_Group_Count == (u32)Prog_GoToSection_Folder, "the built-in groups are Go To's first sections");
function u32 Prog_GoToSectionAt(const Prog_State *state, u32 n)
{
    u32 group = Prog_SidebarGroupAt(state, n);
    return group < Prog_Group_Count ? group : Prog_GoToSection_Count + group - Prog_Group_Count;
}

function b32 Prog_GoToFolded(const Prog_State *state, u32 section)
{
    if (section < Prog_GoToSection_Folder) return state->goTo.folded[section];
    return section >= Prog_GoToSection_Count && ((state->goTo.groupsFolded >> (section - Prog_GoToSection_Count)) & 1);
}

// The user's group `group` of the sidebar is gone: the folded ones after it move down a number.
function void Prog_GoToGroupGone(Prog_State *state, u32 group)
{
    u32 below = state->goTo.groupsFolded & ((1u << group) - 1);
    state->goTo.groupsFolded = below | ((state->goTo.groupsFolded >> (group + 1)) << group);
}

// Go To's listing of the folder typed goes once it has been closed for a while, and is made again as that is typed.
function void Prog_DropUnseenGoTo(Prog_State *state)
{
    u64 now = PlatformNowMicroseconds();
    if (!state->goTo.listed || Prog_GoToShows(state)) {
        state->goTo.unseen = 0;
        return;
    }
    if (!state->goTo.unseen) state->goTo.unseen = now;
    if (now - state->goTo.unseen < Prog_UnseenMicroseconds) {
        Prog_WakeAt(state, state->goTo.unseen + Prog_UnseenMicroseconds);
        return;
    }
    ArenaRelease(&state->goTo.arena);
    ArenaRelease(&state->goTo.rowsArena);
    state->goTo.listing = (Prog_GoToListed){0};
    state->goTo.rows = NULL;
    state->goTo.rowsLeaf = (String){0};
    state->goTo.listed = false;
    state->goTo.folderLength = state->goTo.rowCount = 0;
    state->goTo.unseen = 0;
}

// Whether what is typed in Go To is the address of a server to connect to, which `address` takes: one with a scheme, an ssh command, or a name
// before an "@". One on a server connected to already is a folder as any other, whose items Go To lists.
function b32 Prog__GoToServer(Prog_State *state, String text, Prog_ServerAddress *address)
{
    text = Prog_TrimSpaces(text);
    Index at = StrIndexChar(text, '@', SSF_None), slash = StrIndexChar(text, '/', SSF_None);
    b32 schemed = Prog_IsServerAddress(text), named = at.exists && (!slash.exists || at.value < slash.value) && !StrIndexChar(text, '\\', SSF_None).exists;
    if (!schemed && !named && !Prog_StartsFolded(text, S("ssh ")) && !Prog_StartsFolded(text, S("sftp "))) return false;
    if (Prog_ParseServer(&state->frameArena, text, address)) {
        String root = StrFormat(&state->frameArena, "%S/", address->root);
        return !(schemed && slash.exists && P_IsServerPath(root) && text.length > Prog_ServerRoot(text).length && P_ServerStateOf(root) == P_ServerState_On);
    }
    // Where the system mounts servers, as on Linux, whatever else it knows is one too, as "smb://server/share".
    if (!schemed || P_IsServerPath(S("sftp://server/")) || Prog_StartsFolded(text, S("sftp:")) || Prog_StartsFolded(text, S("ssh:"))) return false;
    *address = (Prog_ServerAddress){ .root = text, .host = text };
    return true;
}

typedef struct Prog__GoToInput {
    String folder;
    b32 showHidden;
} Prog__GoToInput;

// What is in a folder typed into Go To: its folders, then its files.
function void Prog__GoToRun(P_Job *job)
{
    const Prog__GoToInput *input = job->input;
    Prog_GoToListed *result = job->result = ArenaPushStruct(&job->arena, Prog_GoToListed);
    // The window keeps what it shows alone.
    Arena drafts = {0};
    P_DirectoryResult listing = P_EnumerateDirectory(&drafts, input->folder, &job->cancelToken);
    result->files = ArenaPushArrayNoZero(&job->arena, Max(listing.files.header.count, (u64)1), Prog_GoToFile);
    for (u32 pass = 0; pass < 2; ++pass) {
        for (u64 i = 0; i < listing.files.header.count; ++i) {
            const P_File *file = &listing.files.v[i];
            if ((file->kind == P_FileKind_Directory) != (pass == 0) || (file->hidden && !input->showHidden)) continue;
            // Whatever the folder, an item's path ends with its name.
            String path = Prog_JoinPath(&job->arena, input->folder, file->name);
            b32 hidden = file->hidden || (file->name.length && file->name.value[0] == '.');
            result->files[result->count++] = (Prog_GoToFile){ path, (u32)(path.length - file->name.length), file->kind != P_FileKind_Directory, (b8)hidden };
        }
    }
    ArenaRelease(&drafts);
}

function b32 Prog__GoToDone(Prog_State *state, P_Job *job)
{
    const Prog__GoToInput *input = job->input;
    if (state->goTo.job == job) state->goTo.job = NULL;
    String wanted = StrMake((const char *)state->goTo.folder, state->goTo.folderLength);
    if (!job->result || !StrIsEqual(input->folder, wanted) || P_IsCancelled(&job->cancelToken)) return false;
    ArenaRelease(&state->goTo.arena);
    state->goTo.arena = job->arena;
    job->arena = (Arena){0};
    state->goTo.listing = *(Prog_GoToListed *)job->result;
    state->goTo.listed = true;
    state->goTo.rows = NULL;
    return true;
}

global const Prog_JobType Prog_GoToJob = { .name = "GoTo", .queue = Prog_Queue_Quick, .run = Prog__GoToRun, .done = Prog__GoToDone };

// How many folders the user's own sidebar groups hold.
function u64 Prog__GoToGroupedCount(const Prog_State *state)
{
    u64 result = 0;
    for (u32 g = 0; g < state->sidebar.userGroupCount; ++g) result += state->sidebar.userGroups[g].folders.header.count;
    return result;
}

// How many items Prog__GoToPoolNearby looks through, beside the settings files.
function u64 Prog__GoToNearbyCount(const Prog_State *state)
{
    return state->sidebar.places.header.count + state->sidebar.searchPlaces.header.count + state->browser.recents.header.count + state->sidebar.bookmarks.header.count + Prog__GoToGroupedCount(state);
}

// The drives first, by the names they are shown by, as "Samsung SSD 990 PRO 4TB", which the recents know only their folders' names for.
function void Prog__GoToPoolDrives(Prog_State *state, String text, String other)
{
    Arena *arena = &state->goTo.foundArena, *frame = &state->frameArena;
    u64 drives = state->sidebar.drives.header.count;
    for (u64 i = 0; i < drives; ++i) {
        const P_Place *drive = &state->sidebar.drives.v[i];
        if (Prog_DriveIsServer(state, i)) continue;
        // Or by its UUID, pasted from a disk tool, which names it wholly: scored as its name and its path, so that files named after it, as
        // "uuid-<UUID>.log", do not outrank it.
        i32 score = Max(Prog_GoToScore(state, drive->name, drive->path, text, other), drive->id.length ? Prog_FuzzyScore(drive->id, drive->id, text, NULL, NULL) : 0);
        if (score <= 0 || MapsGetPtrNull(state->goTo.seen, drive->path)) continue;
        String path = StrCopy(arena, drive->path);
        MapsPut(arena, state->goTo.seen, path, true);
        Prog__GoToPool(state, frame, (Prog_GoToItem){ .path = path, .section = Prog_GoToSection_Found, .name = StrCopy(arena, drive->name) }, Prog__GoToRank(score));
    }
}

// The servers of the list, by the names they have there and their addresses, then those ~/.ssh/config names.
function void Prog__GoToPoolServers(Prog_State *state, String text, String other)
{
    Arena *arena = &state->goTo.foundArena, *frame = &state->frameArena;
    u64 servers = state->servers.count;
    for (u64 i = 0; i < servers + state->servers.sshHosts.count; ++i) {
        const Prog_Server *server = i < servers ? &state->servers.v[i] : NULL;
        const Prog_SshHost *host = server ? NULL : &state->servers.sshHosts.v[i - servers];
        if (server && !server->saved) continue;
        String root = server ? server->root : StrFormat(frame, "sftp://%S", host->name), name = server ? server->name : host->name;
        String path = StrFormat(arena, "%S%S", root, server ? server->folder : (String){0}), shown = server ? Prog_ServerShown(path) : host->host.length ? host->host : name;
        i32 score = Prog_FuzzyScore(name, shown, text, NULL, NULL);
        if (other.length) score = Max(score, Prog_FuzzyScore(name, shown, other, NULL, NULL) / 2);
        if (score <= 0 || MapsGetPtrNull(state->goTo.seen, path)) continue;
        MapsPut(arena, state->goTo.seen, path, true);
        Prog__GoToPool(state, frame, (Prog_GoToItem){ .path = path, .section = Prog_GoToSection_Found, .server = true, .name = StrCopy(arena, name) }, Prog__GoToRank(score));
    }
}

// The places, the folders the system names, the recents, the bookmarks, the folders of the user's own groups and Lantern's own settings files.
function void Prog__GoToPoolNearby(Prog_State *state, String text, String other)
{
    Arena *arena = &state->goTo.foundArena, *frame = &state->frameArena;
    u64 recents = state->browser.recents.header.count, bookmarks = state->sidebar.bookmarks.header.count, places = state->sidebar.places.header.count;
    u64 searched = state->sidebar.searchPlaces.header.count, nearby = Prog__GoToNearbyCount(state);
    // Lantern's own settings files, as the reference offers its own.
    String settingsFiles[] = { S("Settings.conf"), S("Session.conf") };
    u64 settingsCount = state->configDirectory.length ? CArrayCount(settingsFiles) : 0;
    for (u64 i = 0; i < nearby + settingsCount; ++i) {
        b32 file = false;
        String path = {0}, name = {0};
        if (i < places) {
            // This PC goes by its name, as its path is no folder's.
            path = state->sidebar.places.v[i].path;
            if (StrIsEqual(path, Prog_ThisPC)) name = Prog_ThisPC;
        } else if (i < places + searched) {
            path = state->sidebar.searchPlaces.v[i - places];
        } else if (i < places + searched + recents) {
            u64 r = i - places - searched;
            if (Prog_RecentLeftOut(state, r)) continue;
            path = state->browser.recents.v[r];
            file = state->browser.recentRanks[r].file;
        } else if (i < places + searched + recents + bookmarks) {
            path = state->sidebar.bookmarks.v[i - places - searched - recents];
        } else if (i < nearby) {
            u64 at = i - places - searched - recents - bookmarks;
            for (u32 g = 0; g < state->sidebar.userGroupCount && !path.length; ++g) {
                const ArrayStr *folders = &state->sidebar.userGroups[g].folders;
                if (at < folders->header.count) path = folders->v[at];
                else at -= folders->header.count;
            }
        } else {
            path = Prog_JoinPath(frame, state->configDirectory, settingsFiles[i - nearby]);
            file = true;
        }
        // A copy, as the pool outlives lists written anew under the same count, as the recents are on every visit.
        path = StrCopy(arena, path);
        if (!name.length) name = Prog_FolderName(path);
        i32 score = Prog_GoToScore(state, name, path, text, other);
        if (score <= 0 || MapsGetPtrNull(state->goTo.seen, path)) continue;
        MapsPut(arena, state->goTo.seen, path, true);
        Prog__GoToPool(state, frame, (Prog_GoToItem){ .path = path, .section = Prog_GoToSection_Found, .file = (b8)file, .hidden = (b8)(name.length && name.value[0] == '.') }, Prog__GoToRank(score));
    }
}

// Looks on through `index` for `text`, unless it has all been looked through. Once a frame, so that every look in a frame sees the same rows;
// the walk's new entries are reached in turn. Each frame looks for about 4 ms.
function void Prog__GoToScan(Prog_State *state, const Prog_Index *index, String text, String other)
{
    Arena *arena = &state->goTo.foundArena, *frame = &state->frameArena;
    u64 entries = index ? index->count : 0;
    // In a window of its own, that window's frames count.
    u64 frameIndex = state->goTo.apart && UI ? UI->frameIndex : state->ui.frameIndex;
    if (index && state->goTo.scanFrame != frameIndex && state->goTo.scanAt < entries) ProfileScope("GoToSearch") {
        state->goTo.scanFrame = frameIndex;
        Prog_GoToLook look = {
            .state = state, .index = index, .text = text, .other = other, .first = state->goTo.scanAt, .count = Min(entries - state->goTo.scanAt, (u64)1 << 20),
            .until = PlatformNowMicroseconds() + 4000, .floor = state->goTo.floor,
        };
        u64 blocks = (look.count + Prog_GoToBlock - 1) / Prog_GoToBlock;
        look.found = ArenaPushArrayNoZero(frame, look.count, Prog_GoToFound);
        look.foundCount = ArenaPushArrayNoZero(frame, blocks, u32);
        P_RunLanes(Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes)), Prog_GoToLane, &look);
        u64 taken = Min((u64)atomic_load(&look.next), blocks);
        state->goTo.scanAt = Min(look.first + taken * Prog_GoToBlock, entries);
        // In the blocks' order, which is the walk's.
        for (u64 block = 0; block < taken; ++block) {
            for (u32 i = 0; i < look.foundCount[block]; ++i) {
                Prog_GoToFound found = look.found[block * Prog_GoToBlock + i];
                u16 rank = (u16)(Prog_GoToShortRanks + Prog__GoToRank(found.score));
                if (rank >= state->goTo.floor) continue;
                char made[1024];
                String path = Prog__IndexPathTo(made, sizeof(made), index, found.entry);
                // The short list's are not offered again, nor what has gone since the index was made.
                if (MapsGetPtrNull(state->goTo.seen, path) || Prog_IndexGone(index, found.entry)) continue;
                u8 flags = index->flags[found.entry];
                String name = Prog_IndexName(index, found.entry);
                b32 hidden = (flags & Prog_IndexFlag_Hidden) || (name.length && name.value[0] == '.');
                Prog__GoToPool(state, frame, (Prog_GoToItem){ .path = StrCopy(arena, path), .section = Prog_GoToSection_Found, .file = (b8)((flags & Prog_IndexFlag_File) != 0),
                                                              .hidden = (b8)hidden }, rank);
            }
        }
    }
    state->goTo.searching = index && state->goTo.scanAt < entries;
}

// The items pooled, the best first, as the frame's rows.
function Prog_GoToItem *Prog__GoToRanked(Prog_State *state, u32 *count)
{
    Arena *frame = &state->frameArena;
    u64 drives = state->sidebar.drives.header.count;
    // A counting sort, which keeps the order within a rank.
    u32 pooled = state->goTo.pooled;
    u32 *starts = ArenaPushArray(frame, Prog_GoToRanks + 1, u32);
    for (u32 i = 0; i < pooled; ++i) ++starts[state->goTo.ranks[i] + 1];
    for (u32 r = 0; r < Prog_GoToRanks; ++r) starts[r + 1] += starts[r];
    u32 *order = ArenaPushArray(frame, Max(pooled, 1u), u32);
    for (u32 i = 0; i < pooled; ++i) order[starts[state->goTo.ranks[i]]++] = i;
    *count = Min(pooled, (u32)Prog_MaxGoToFound);
    Prog_GoToItem *result = ArenaPushArray(frame, Max(*count, 1u), Prog_GoToItem);
    for (u32 i = 0; i < *count; ++i) {
        result[i] = state->goTo.pool[order[i]];
        // Only drives are pooled with a name; the pool outlives the drive list, so that the drive is found again for its icon and fill.
        for (u64 d = 0; result[i].name.length && d < drives && !result[i].drive; ++d) {
            if (StrIsEqual(state->sidebar.drives.v[d].path, result[i].path)) result[i].drive = &state->sidebar.drives.v[d];
        }
    }
    return result;
}

// What was typed without a separator searches a short list, as one list ranked by score, as the reference's Go To does: the drives, the places,
// the folders the system names (Prog_SearchPlaces), the recents, files among them, the bookmarks, the folders of the user's own groups, and
// Lantern's own settings files. Each matches by its name and its shown path, and shows whatever its score, as long as it is above 0; the
// drive is not searched.
function Prog_GoToItem *Prog__GoToFind(Prog_State *state, String text, String other, u32 *count)
{
    Arena *arena = &state->goTo.foundArena;
    // How many there are of all of these, which says when to look anew.
    u64 known = Prog__GoToNearbyCount(state) + state->sidebar.drives.header.count + state->servers.count + state->servers.sshHosts.count;
    // With Alt+E the walk's index once it is done, and before then the last run's, unless there is none.
    const Prog_Index *index = !state->goTo.drives ? NULL : state->index.done || !state->index.last.count ? &state->index.drives : &state->index.last;
    String last = StrMake((const char *)state->goTo.foundText, state->goTo.foundTextLength);
    if (!state->goTo.pool || !StrIsEqual(last, text) || state->goTo.nearby != known || state->goTo.showHidden != state->tab.showHidden || state->goTo.index != index) {
        ArenaClear(arena);
        state->goTo.pool = ArenaPushArray(arena, Prog_GoToPool, Prog_GoToItem);
        state->goTo.ranks = ArenaPushArray(arena, Prog_GoToPool, u16);
        state->goTo.pooled = 0;
        state->goTo.floor = Prog_GoToRanks;
        state->goTo.nearby = known;
        state->goTo.showHidden = state->tab.showHidden;
        state->goTo.index = index;
        state->goTo.scanAt = 0;
        state->goTo.scanFrame = UINT64_MAX;
        state->goTo.seen = (Prog_PathSet){0};
        state->goTo.foundTextLength = (u32)Min(text.length, (u64)sizeof(state->goTo.foundText));
        MemCopy(state->goTo.foundText, text.value, state->goTo.foundTextLength);
        Prog__GoToPoolDrives(state, text, other);
        Prog__GoToPoolServers(state, text, other);
        Prog__GoToPoolNearby(state, text, other);
    }
    Prog__GoToScan(state, index, text, other);
    return Prog__GoToRanked(state, count);
}

// The drives or the places, as `section` says, into `result`.
function void Prog__GoToListPlaces(Prog_State *state, u32 section, Prog_GoToItem *result, u32 *count)
{
    const P_ArrayPlace *places = section == Prog_GoToSection_Storage ? &state->sidebar.drives : &state->sidebar.places;
    // A place bookmarked shows once, among the bookmarks, while they show.
    b32 bookmarksShown = !Prog_GoToFolded(state, Prog_GoToSection_Bookmarks);
    for (u64 i = 0; i < places->header.count; ++i) {
        const P_Place *place = &places->v[i];
        if (section == Prog_GoToSection_Storage && Prog_DriveIsServer(state, i)) continue;
        b32 bookmarked = false;
        for (u64 b = 0; section == Prog_GoToSection_Places && bookmarksShown && b < state->sidebar.bookmarks.header.count && !bookmarked; ++b) {
            bookmarked = Prog_PathsEqual(state->sidebar.bookmarks.v[b], place->path);
        }
        if (!bookmarked) result[(*count)++] = (Prog_GoToItem){ .path = place->path, .section = (u8)section, .name = place->name, .drive = section == Prog_GoToSection_Storage ? place : NULL };
    }
    for (u32 i = 0; section == Prog_GoToSection_Storage && i < state->servers.count; ++i) {
        const Prog_Server *server = &state->servers.v[i];
        if (server->saved) result[(*count)++] = (Prog_GoToItem){ .path = Prog_ServerPath(state, server), .section = (u8)section, .server = true, .name = server->name };
    }
}

// With nothing typed, the sections as the sidebar has them, each with its items unless it is folded.
function Prog_GoToItem *Prog__GoToSections(Prog_State *state, String text, u32 *count)
{
    Arena *frame = &state->frameArena;
    // The recents the sidebar shows.
    u64 shownRecents[Prog_ShownRecentCount];
    u64 recents = Prog_ShownRecents(state, shownRecents);
    u64 most = recents + state->sidebar.bookmarks.header.count + state->sidebar.drives.header.count + state->sidebar.places.header.count;
    Prog_GoToItem *result = ArenaPushArray(frame, most + Prog__GoToGroupedCount(state) + state->servers.count + 1, Prog_GoToItem);
    for (u32 n = 0; n < Prog_SidebarGroupCount(state); ++n) {
        u32 section = Prog_GoToSectionAt(state, n);
        if (Prog_GoToFolded(state, section)) continue;
        if (section == Prog_GoToSection_Storage || section == Prog_GoToSection_Places) {
            Prog__GoToListPlaces(state, section, result, count);
            continue;
        }
        const ArrayStr *list = section == Prog_GoToSection_Recents ? &state->browser.recents : section == Prog_GoToSection_Bookmarks ? &state->sidebar.bookmarks
                                                                                                                         : &state->sidebar.userGroups[section - Prog_GoToSection_Count].folders;
        u64 limit = section == Prog_GoToSection_Recents ? recents : list->header.count;
        for (u32 tier = 0; tier < 2; ++tier) {
            for (u64 n = 0; n < limit; ++n) {
                u64 at = section == Prog_GoToSection_Recents ? shownRecents[n] : n;
                String path = list->v[at];
                b32 named = Prog_ContainsFolded(Prog_FolderName(path), text);
                if ((tier == 0 && named) || (tier == 1 && !named && Prog_ContainsFolded(path, text))) {
                    String name = Prog_FolderName(path);
                    b8 hidden = section == Prog_GoToSection_Recents ? (b8)Prog_RecentFaded(state, at) : (b8)(name.length && name.value[0] == '.');
                    result[(*count)++] = (Prog_GoToItem){ .path = path, .section = (u8)section, .hidden = hidden };
                }
            }
        }
    }
    return result;
}

// The items of the folder listed whose names hold `leaf`, worked out once for each. Names that start with it come before those that only hold
// it, typed either way.
function void Prog__GoToFolderRows(Prog_State *state, String leaf)
{
    Arena *frame = &state->frameArena;
    String leafOther = Prog_OtherLayout(frame, leaf);
    Arena *arena = &state->goTo.rowsArena;
    ArenaClear(arena);
    u64 files = state->goTo.listing.count, starting = 0, holding = 0;
    state->goTo.rowsLeaf = StrCopy(arena, leaf);
    state->goTo.rows = ArenaPushArrayNoZero(arena, Max(files, (u64)1), Prog_GoToItem);
    u32 *held = ArenaPushArrayNoZero(frame, Max(files, (u64)1), u32);
    for (u64 i = 0; i < files; ++i) {
        const Prog_GoToFile *file = &state->goTo.listing.files[i];
        String name = StrFrom(file->path, file->name);
        if (!Prog_ContainsFolded(name, leaf) && !(leafOther.length && Prog_ContainsFolded(name, leafOther))) continue;
        if (Prog_StartsFolded(name, leaf) || (leafOther.length && Prog_StartsFolded(name, leafOther))) {
            state->goTo.rows[starting++] = (Prog_GoToItem){ .path = file->path, .section = Prog_GoToSection_Folder, .file = file->file, .hidden = file->hidden };
        } else {
            held[holding++] = (u32)i;
        }
    }
    for (u64 i = 0; i < holding; ++i) {
        const Prog_GoToFile *file = &state->goTo.listing.files[held[i]];
        state->goTo.rows[starting + i] = (Prog_GoToItem){ .path = file->path, .section = Prog_GoToSection_Folder, .file = file->file, .hidden = file->hidden };
    }
    state->goTo.rowCount = (u32)(starting + holding);
}

function Prog_GoToItem *Prog_GoToMatches(Prog_State *state, u32 *count, String *folder)
{
    Arena *frame = &state->frameArena;
    String text = Prog_EditText(&state->palette.text), other = Prog_OtherLayout(frame, text);
    u8 separator = (u8)P_NativePath(frame, S("/")).value[0];
    i64 cut = -1;
    for (u64 i = 0; i < text.length; ++i) if (text.value[i] == '/' || text.value[i] == separator) cut = (i64)i;
    *count = 0;
    *folder = (String){0};
    // A shell location, as Explorer's address bar takes one, is the one row, asked of the system only once it is opened, as asking may wait on a network.
    if (text.length >= 4 && ((text.value[0] == ':' && text.value[1] == ':') || Prog_StartsFolded(text, S("shell:")))) {
        Prog_GoToItem *one = ArenaPushStruct(frame, Prog_GoToItem);
        *one = (Prog_GoToItem){ .path = text, .section = Prog_GoToSection_Places, .name = text };
        *count = 1;
        return one;
    }
    Prog_ServerAddress address = {0};
    if (Prog__GoToServer(state, text, &address)) {
        Prog_GoToItem *one = ArenaPushStruct(frame, Prog_GoToItem);
        *one = (Prog_GoToItem){ .path = StrFormat(frame, "%S%S", address.root, address.folder), .section = Prog_GoToSection_Storage, .server = true, .connects = true,
                                .name = StrFormat(frame, TrF("Connect to %S"), address.host), .keyFile = address.keyFile };
        *count = 1;
        return one;
    }
    if (cut < 0 && text.length) return Prog__GoToFind(state, text, other, count);
    if (cut < 0) return Prog__GoToSections(state, text, count);
    String leaf = StrFrom(text, (u64)cut + 1);
    String path = Prog_GoToPath(state, StrFromTo(text, 0, cut + 1));
    if (!path.length) return NULL;
    *folder = path;
    String listed = StrMake((const char *)state->goTo.folder, state->goTo.folderLength);
    if (!StrIsEqual(path, listed) && path.length <= sizeof(state->goTo.folder)) {
        if (state->goTo.job) P_RequestCancel(&state->goTo.job->cancelToken);
        MemCopy(state->goTo.folder, path.value, path.length);
        state->goTo.folderLength = (u32)path.length;
        state->goTo.listed = false;
        state->goTo.rows = NULL;
        P_Job *job = Prog_JobCreate(state, &Prog_GoToJob, Prog_JobOwner_Window);
        Prog__GoToInput *input = job->input = ArenaPushStruct(&job->arena, Prog__GoToInput);
        input->folder = StrCopy(&job->arena, path);
        input->showHidden = state->tab.showHidden;
        state->goTo.job = job;
        P_JobSubmit(job);
    }
    if (!state->goTo.listed) return NULL;
    if (!state->goTo.rows || !StrIsEqual(state->goTo.rowsLeaf, leaf)) ProfileScope("GoToFolder") Prog__GoToFolderRows(state, leaf);
    *count = state->goTo.rowCount;
    return state->goTo.rows;
}

// The row Go To highlights once its text changes: the first, but none while the text ends in a separator, as a folder's path pasted or gone
// into does, so that Enter goes to that folder rather than into the first one in it; Down still reaches its rows.
function u32 Prog__GoToFirstRow(const Prog_State *state)
{
    String text = Prog_EditText(&state->palette.text);
    if (Prog_IsServerAddress(text) && !(P_IsServerPath(text) && P_ServerStateOf(text) == P_ServerState_On)) return 0;
    return text.length && (text.value[text.length - 1] == '/' || text.value[text.length - 1] == '\\') ? UINT32_MAX : 0;
}

// Go To's text with the environment variables it names put in, once one is typed whole, as "%TEMP%", so that its folder lists at once.
function void Prog__GoToExpandVariables(Prog_State *state)
{
    if (state->palette.mode != Prog_PaletteMode_GoTo) return;
    String text = Prog_EditText(&state->palette.text), expanded = P_ExpandVariables(&state->frameArena, text, false);
    if (expanded.value == text.value || expanded.length >= sizeof(state->palette.text.text)) return;
    state->palette.text.anchor = 0;
    state->palette.text.cursor = state->palette.text.length;
    Prog_EditReplace(&state->palette.text, (const u8 *)expanded.value, (u32)expanded.length);
    state->palette.highlight = Prog__GoToFirstRow(state);
    state->goTo.scroll = 0;
}

// Puts `text` in Go To's box, remembered for its back button when `remember` is set.
function void Prog_GoToSetText(Prog_State *state, String text, b32 remember)
{
    if (remember) {
        // Going on from an earlier text forgets the ones after it.
        if (!state->goTo.history.header.count) ArrayPush(&state->goTo.historyArena, state->goTo.history, StrCopy(&state->goTo.historyArena, Prog_EditText(&state->palette.text)));
        state->goTo.history.header.count = state->goTo.historyAt + 1;
        ArrayPush(&state->goTo.historyArena, state->goTo.history, StrCopy(&state->goTo.historyArena, text));
        state->goTo.historyAt = (u32)state->goTo.history.header.count - 1;
    }
    state->palette.text.cursor = 0;
    state->palette.text.anchor = state->palette.text.length;
    Prog_EditReplace(&state->palette.text, (const u8 *)text.value, (u32)Min(text.length, (u64)sizeof(state->palette.text.text) - 1));
    state->palette.highlight = Prog__GoToFirstRow(state);
    state->goTo.scroll = 0;
}

// Go To's box with `path` in it to go on into, in the system's separators.
function void Prog_GoToExpand(Prog_State *state, String path)
{
    Prog_GoToSetText(state, P_NativePath(&state->frameArena, Prog_JoinPath(&state->frameArena, path, S(""))), true);
}

// Opens Go To's row: a folder in the panel, a file in its app.
function void Prog_GoToOpen(Prog_State *state, Prog_GoToItem item)
{
    if (item.connects) {
        Prog_OpenServer(state, item.path, item.keyFile, false);
        return;
    }
    if (!item.file) {
        if (item.path.length && !StrIsEqual(item.path, state->tab.directory.path)) Prog_RequestDirectory(state, item.path, true, 0);
        return;
    }
    Prog_OpenFile(state, item.path);
}

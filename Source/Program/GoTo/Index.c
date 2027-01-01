// The index of the drives' names, which Go To searches: made by a walk, kept in a file and brought up to date.

function String Prog__PackedName(const u8 *packed)
{
    u16 length;
    MemCopy(&length, packed, sizeof(length));
    return StrMake((const char *)packed + sizeof(length), length);
}

function String Prog_IndexName(const Prog_Index *index, u64 entry)
{
    return Prog__PackedName(index->names[entry]);
}

// Adds an entry whose name is packed already, in memory the index keeps.
function void Prog_IndexAddPacked(Prog_Index *index, const u8 *packed, u32 parent, u8 flags)
{
    if (index->count >= Prog_MaxIndexed) return;
    if (!index->names) {
        index->names = ArenaPushArrayNoZero(&index->tables, Prog_MaxIndexed, const u8 *);
        index->parents = ArenaPushArrayNoZero(&index->tables, Prog_MaxIndexed, u32);
        index->flags = ArenaPushArrayNoZero(&index->tables, Prog_MaxIndexed, u8);
    }
    index->names[index->count] = packed;
    index->parents[index->count] = parent;
    index->flags[index->count] = flags;
    if (index->firstChild) {
        u32 entry = (u32)index->count;
        index->firstChild[entry] = index->nextSibling[entry] = UINT32_MAX;
        if (parent < entry) {
            // Last among its folder's, as the walk would have put it.
            u32 *link = &index->firstChild[parent];
            while (*link != UINT32_MAX) link = &index->nextSibling[*link];
            *link = entry;
        }
    }
    ++index->count;
}

function void Prog_IndexAdd(Prog_Index *index, String name, u32 parent, u8 flags)
{
    if (index->count >= Prog_MaxIndexed) return;
    u16 length = (u16)Min(name.length, (u64)UINT16_MAX);
    u8 *packed = _ArenaPush(&index->arena, sizeof(length) + (u64)length, 1, 0);
    MemCopy(packed, &length, sizeof(length));
    MemCopy(packed + sizeof(length), name.value, length);
    Prog_IndexAddPacked(index, packed, parent, flags);
}

// Links each entry to its folder's other items, once the index is whole, so that a folder listed again can bring them up to date.
function void Prog_IndexLink(Prog_Index *index)
{
    if (index->firstChild || !index->names) return;
    index->firstChild = ArenaPushArrayNoZero(&index->tables, Prog_MaxIndexed, u32);
    index->nextSibling = ArenaPushArrayNoZero(&index->tables, Prog_MaxIndexed, u32);
    for (u64 i = 0; i < index->count; ++i) index->firstChild[i] = index->nextSibling[i] = UINT32_MAX;
    // From the last, so that each folder's items keep their order.
    for (u64 i = index->count; i-- > 0;) {
        u32 parent = index->parents[i];
        if (parent >= i) continue;
        index->nextSibling[i] = index->firstChild[parent];
        index->firstChild[parent] = (u32)i;
    }
}

// Whether entry `entry` is gone, or a folder it is inside is.
function b32 Prog_IndexGone(const Prog_Index *index, u32 entry)
{
    for (u32 depth = 0; entry < index->count && depth < 256; entry = index->parents[entry], ++depth) if (index->flags[entry] & Prog_IndexFlag_Gone) return true;
    return false;
}

function b32 Prog__IndexNameIs(String a, String b)
{
    if (a.length != b.length) return false;
    for (u64 i = 0; i < a.length; ++i) if (Prog_FoldAscii((u8)a.value[i]) != Prog_FoldAscii((u8)b.value[i])) return false;
    return true;
}

// The entry of the folder at `path` in a linked index, from the root that starts it down through the folders' items; UINT32_MAX when it
// is not there.
function u32 Prog_IndexFind(const Prog_Index *index, String path)
{
    if (!index->firstChild) return UINT32_MAX;
    u32 at = UINT32_MAX;
    String rest = {0};
    for (u32 root = 0; root < index->count && index->parents[root] == UINT32_MAX; ++root) {
        String name = Prog_IndexName(index, root);
        if (path.length < name.length || !Prog__IndexNameIs(StrFromTo(path, 0, (i64)name.length), name)) continue;
        if (path.length > name.length && name.value[name.length - 1] != '/' && path.value[name.length] != '/') continue;
        at = root;
        rest = StrFrom(path, name.length);
        break;
    }
    while (at != UINT32_MAX && rest.length) {
        while (rest.length && rest.value[0] == '/') rest = StrFrom(rest, 1);
        if (!rest.length) break;
        Index slash = StrIndexChar(rest, '/', SSF_CountOnFail);
        String part = StrFromTo(rest, 0, (i64)slash.value);
        rest = StrFrom(rest, slash.value);
        u32 found = UINT32_MAX;
        for (u32 child = index->firstChild[at]; child != UINT32_MAX && found == UINT32_MAX; child = index->nextSibling[child]) {
            if (!(index->flags[child] & (Prog_IndexFlag_Gone | Prog_IndexFlag_File)) && Prog__IndexNameIs(Prog_IndexName(index, child), part)) found = child;
        }
        at = found;
    }
    return at;
}

// Brings the items of folder `folder` up to date with its listing `files`: those gone are marked so, and new ones added after the others.
function void Prog_IndexApply(Prog_Index *index, u32 folder, const P_File *files, u64 count)
{
    if (!index->firstChild || folder >= index->count) return;
    Scratch scratch = GetScratch();
    // The listing's names by their folded hash, in a table twice its size of one more than their place.
    u64 slots = 1;
    while (slots < count * 2 + 2) slots <<= 1;
    u32 *listed = ArenaPushArray(scratch.arena, slots, u32);
    b8 *kept = ArenaPushArray(scratch.arena, Max(count, (u64)1), b8);
    for (u64 i = 0; i < count; ++i) {
        u64 hash = UINT64_C(1469598103934665603);
        for (u64 k = 0; k < files[i].name.length; ++k) hash = (hash ^ Prog_FoldAscii((u8)files[i].name.value[k])) * UINT64_C(1099511628211);
        u64 at = hash & (slots - 1);
        while (listed[at]) at = (at + 1) & (slots - 1);
        listed[at] = (u32)i + 1;
    }
    for (u32 child = index->firstChild[folder]; child != UINT32_MAX; child = index->nextSibling[child]) {
        if (index->flags[child] & Prog_IndexFlag_Gone) continue;
        String name = Prog_IndexName(index, child);
        u64 hash = UINT64_C(1469598103934665603);
        for (u64 k = 0; k < name.length; ++k) hash = (hash ^ Prog_FoldAscii((u8)name.value[k])) * UINT64_C(1099511628211);
        u32 match = 0;
        for (u64 at = hash & (slots - 1); listed[at] && !match; at = (at + 1) & (slots - 1)) {
            if (Prog__IndexNameIs(files[listed[at] - 1].name, name)) match = listed[at];
        }
        if (match) kept[match - 1] = true;
        else index->flags[child] |= Prog_IndexFlag_Gone;
    }
    for (u64 i = 0; i < count; ++i) {
        const P_File *file = &files[i];
        b32 directory = file->kind == P_FileKind_Directory && !file->symbolicLink;
        if (!kept[i]) Prog_IndexAdd(index, file->name, folder, (u8)((file->hidden ? Prog_IndexFlag_Hidden : 0) | (directory ? 0 : Prog_IndexFlag_File)));
    }
    ReleaseScratch(scratch);
}

function void Prog_IndexRelease(Prog_Index *index)
{
    ArenaRelease(&index->arena);
    ArenaRelease(&index->tables);
    *index = (Prog_Index){0};
}

// The path of an index entry written into `text`, cut at `room`.
function String Prog__IndexPathTo(char *text, u64 room, const Prog_Index *index, u32 entry)
{
    // The names from the entry up to its root, then joined from the root down.
    String chain[256];
    u32 depth = 0;
    for (u32 at = entry; at < index->count && depth < CArrayCount(chain); at = index->parents[at]) chain[depth++] = Prog_IndexName(index, at);
    u64 used = 0;
    for (u32 i = depth; i-- > 0;) {
        if (used && used < room && text[used - 1] != '/') text[used++] = '/';
        u64 length = Min(chain[i].length, room - used);
        MemCopy(text + used, chain[i].value, length);
        used += length;
    }
    return StrMake(text, used);
}

function String Prog_IndexPath(Arena *arena, const Prog_Index *index, u32 entry)
{
    u64 length = 0;
    u32 depth = 0;
    for (u32 at = entry; at < index->count && depth < 256; at = index->parents[at], ++depth) length += Prog_IndexName(index, at).length + 1;
    return Prog__IndexPathTo(ArenaPushArray(arena, Max(length, (u64)1), char), Max(length, (u64)1), index, entry);
}

function void Prog_IndexLane(void *user, u32 lane)
{
    Prog_IndexSlice *slice = user;
    while (PlatformNowMicroseconds() < slice->until && !P_IsCancelled(slice->cancel)) {
        u64 at = atomic_fetch_add(&slice->next, 1);
        if (at >= slice->input->pathCount) break;
        slice->listings[at] = P_EnumerateDirectory(&slice->lanes[lane], slice->input->paths[at], slice->cancel);
    }
}

// Lists the folder at `path` again in a job to bring the finished drive index up to date with it, as a folder shown or changed by a file
// operation is: what has gone from it is left out of searches, and what is new is found.
function void Prog_IndexRefresh(Prog_State *state, String path)
{
    String archive = {0}, inner = {0};
    if (!state->indexKnown || !path.length || P_IsServerPath(path) || Prog_InArchive(path, &archive, &inner) || StrIsEqual(path, Prog_ThisPC) || P_IsTrashFolder(path)) return;
    // Noted for the index read again from its file, the newest last.
    b32 noted = false;
    for (u64 i = 0; i < state->indexTouched.header.count && !noted; ++i) noted = StrIsEqual(state->indexTouched.v[i], path);
    if (!noted) {
        if (state->indexTouched.header.count >= Prog_MaxIndexTouched) {
            Arena newer = {0};
            ArrayStr kept = {0};
            for (u64 i = Prog_MaxIndexTouched / 2; i < state->indexTouched.header.count; ++i) ArrayPush(&newer, kept, StrCopy(&newer, state->indexTouched.v[i]));
            ArenaRelease(&state->indexTouchedArena);
            state->indexTouchedArena = newer;
            state->indexTouched = kept;
        }
        ArrayPush(&state->indexTouchedArena, state->indexTouched, StrCopy(&state->indexTouchedArena, path));
    }
    if (!state->indexDone || !state->index.firstChild) return;
    P_Job *job = P_JobCreate(&state->queues[Prog_Queue_Long], Prog_DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_IndexRefresh;
    input->path = StrCopy(&job->arena, path);
    job->input = input;
    P_JobSubmit(job);
}

// Whether Go To shows, over the window or in its own.
function b32 Prog_GoToShows(const Prog_State *state)
{
    return state->gotoApart || (state->paletteOpen && state->paletteMode == Prog_PaletteMode_GoTo);
}

// Lets go of the drive index once it has not been searched for a while, when it can be read back from its file: a few million items take a couple
// of hundred megabytes. An agent's searches find what is in it without waiting for it, so it stays while they can come.
function void Prog_RestIndex(Prog_State *state, u64 now)
{
    b32 rests = state->indexDone && state->indexSaved && !state->indexJob && !state->indexLoadJob && !state->mcpWanted && !(state->gotoDrives && Prog_GoToShows(state));
    if (!rests) {
        state->indexIdle = 0;
        return;
    }
    if (!state->indexIdle) state->indexIdle = now;
    if (now - state->indexIdle < Prog_IndexIdleMicroseconds) {
        Prog_WakeAt(state, state->indexIdle + Prog_IndexIdleMicroseconds);
        return;
    }
    Prog_IndexRelease(&state->index);
    Prog_IndexRelease(&state->savedIndex);
    // What Go To found last is gathered anew, and its next search of the drives reads the index again.
    ArenaRelease(&state->gotoFoundArena);
    state->gotoPool = NULL;
    state->gotoDrives = state->indexStarted = state->indexDone = state->indexSaved = false;
    state->indexAt = state->indexIdle = 0;
}

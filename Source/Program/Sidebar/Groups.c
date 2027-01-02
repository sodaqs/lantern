// The sidebar's groups: the built-in ones and the user's own.

// How many groups the sidebar has: the built-in ones and the user's own.
function u32 Prog_SidebarGroupCount(const Prog_State *state)
{
    return Prog_Group_Count + Min(state->sidebar.userGroupCount, (u32)Prog_MaxUserGroups);
}

// The sidebar's group at place `n`, in the order they were moved to, else the default one, the user's own after the built-in ones.
function u32 Prog_SidebarGroupAt(const Prog_State *state, u32 n)
{
    return state->sidebar.groupsOrdered && n < Prog_SidebarGroupCount(state) && state->sidebar.groupOrder[n] < Prog_SidebarGroupCount(state) ? state->sidebar.groupOrder[n] : n;
}

// Takes a line of Session.conf about the groups: which were opened or closed by hand, or their order, every group once, the user's own as
// Groups.conf has them.
function void Prog_ReadGroupsLine(Prog_State *state, String line)
{
    if (line.length > 11 && StrIsEqual(StrFromTo(line, 0, 11), S("grouporder "))) {
        line = StrFrom(line, 11);
        u32 count = Prog_SidebarGroupCount(state), seen = 0, read = 0;
        u8 order[Prog_SidebarGroupMax] = {0};
        for (u64 group = 0; read < count && Prog_TakeNumber(&line, &group) && group < count && !(seen & (1u << group)); ++read) {
            seen |= 1u << group;
            order[read] = (u8)group;
        }
        if (read != count) return;
        MemCopy(state->sidebar.groupOrder, order, sizeof(order));
        state->sidebar.groupsOrdered = true;
        return;
    }
    if (line.length < 7 || !StrIsEqual(StrFromTo(line, 0, 7), S("groups "))) return;
    line = StrFrom(line, 7);
    for (u32 g = 0; g < Prog_Group_Count; ++g) {
        u64 toggled = 0;
        if (Prog_TakeNumber(&line, &toggled)) state->sidebar.groupToggled[g] = toggled != 0;
    }
}

// Sorts `names` as the lists sort names, keeping `marks` in step: runs merged into ones twice as long, through room from `arena`.
function void Prog__SortNames(Arena *arena, String *names, u64 *marks, u64 count)
{
    String *nameTo = ArenaPushArrayNoZero(arena, Max(count, (u64)1), String);
    u64 *markTo = ArenaPushArrayNoZero(arena, Max(count, (u64)1), u64);
    for (u64 width = 1; width < count; width *= 2) {
        for (u64 low = 0; low < count; low += 2 * width) {
            u64 middle = Min(low + width, count), high = Min(low + 2 * width, count), a = low, b = middle;
            for (u64 k = low; k < high; ++k) {
                u64 from = a < middle && (b >= high || Prog_CompareNames(names[a], names[b]) <= 0) ? a++ : b++;
                nameTo[k] = names[from];
                markTo[k] = marks[from];
            }
        }
        MemCopy(names, nameTo, count * sizeof(String));
        MemCopy(marks, markTo, count * sizeof(u64));
    }
}

// Moves the sidebar's group `group` a place up or down; back in the default order, it is no longer kept.
function void Prog_MoveGroup(Prog_State *state, u32 group, u32 before)
{
    u32 count = Prog_SidebarGroupCount(state), at = count;
    u8 order[Prog_SidebarGroupMax] = {0};
    for (u32 n = 0; n < count; ++n) {
        order[n] = (u8)Prog_SidebarGroupAt(state, n);
        if (order[n] == group) at = n;
    }
    if (at == count) return;
    before = Min(before, count);
    u32 to = before > at ? before - 1 : before;
    MemMove(order + at, order + at + 1, count - at - 1);
    MemMove(order + to + 1, order + to, count - 1 - to);
    order[to] = (u8)group;
    b32 ordered = false;
    for (u32 n = 0; n < count; ++n) ordered |= order[n] != n;
    MemCopy(state->sidebar.groupOrder, order, sizeof(order));
    state->sidebar.groupsOrdered = ordered;
}

// Keeps the groups' own order one of every group there is, once one more or fewer is there: the numbers no group has any more, and
// any seen before, are left out, and the groups it lacks go last.
function void Prog__MendGroupOrder(Prog_State *state)
{
    if (!state->sidebar.groupsOrdered) return;
    u32 count = Prog_SidebarGroupCount(state), kept = 0, seen = 0;
    u8 order[Prog_SidebarGroupMax] = {0};
    for (u32 n = 0; n < Prog_SidebarGroupMax; ++n) {
        u8 id = state->sidebar.groupOrder[n];
        if (id < count && !(seen & (1u << id))) seen |= 1u << id, order[kept++] = id;
    }
    for (u32 id = 0; id < count; ++id) if (!(seen & (1u << id))) order[kept++] = (u8)id;
    MemCopy(state->sidebar.groupOrder, order, sizeof(order));
}

// Puts `groups` in place of the user's own groups, copied into a fresh arena, and saves them, a line each: whether it is folded, its name
// and its folders, a tab apart.
function void Prog_SetUserGroups(Prog_State *state, const Prog_UserGroup *groups, u32 count)
{
    Arena fresh = {0};
    Prog_UserGroup copies[Prog_MaxUserGroups] = {0};
    count = Min(count, (u32)Prog_MaxUserGroups);
    Scratch scratch = GetScratch();
    ArrayStr lines = {0};
    for (u32 g = 0; g < count; ++g) {
        copies[g] = (Prog_UserGroup){ .name = StrCopy(&fresh, groups[g].name), .closed = groups[g].closed };
        StrBuilder line = {0};
        StrBuildStr(scratch.arena, &line, StrFormat(scratch.arena, "%u\t%S", groups[g].closed ? 1u : 0u, groups[g].name));
        for (u64 i = 0; i < groups[g].folders.header.count; ++i) {
            ArrayPush(&fresh, copies[g].folders, StrCopy(&fresh, groups[g].folders.v[i]));
            StrBuildStr(scratch.arena, &line, StrFormat(scratch.arena, "\t%S", groups[g].folders.v[i]));
        }
        ArrayPush(scratch.arena, lines, line.buffer);
    }
    ArenaRelease(&state->sidebar.userGroupsArena);
    state->sidebar.userGroupsArena = fresh;
    MemCopy(state->sidebar.userGroups, copies, sizeof(copies));
    state->sidebar.userGroupCount = count;
    Prog__MendGroupOrder(state);
    Prog_SaveList(state, Prog_UserGroupsFile, lines);
    ReleaseScratch(scratch);
}

function void Prog_LoadUserGroups(Prog_State *state)
{
    Arena arena = {0};
    ArrayStr lines = {0};
    b32 found = false;
    Prog_LoadList(state, Prog_UserGroupsFile, &arena, &lines, &found);
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    u32 count = 0;
    for (u64 l = 0; l < lines.header.count && count < Prog_MaxUserGroups; ++l) {
        ArrayStr fields = StrSplit(&arena, lines.v[l], '\t');
        if (fields.header.count < 2 || !fields.v[1].length) continue;
        groups[count] = (Prog_UserGroup){ .name = fields.v[1], .closed = StrIsEqual(fields.v[0], S("1")) };
        for (u64 i = 2; i < fields.header.count; ++i) if (fields.v[i].length) ArrayPush(&arena, groups[count].folders, fields.v[i]);
        ++count;
    }
    // Copied as they are, without saving them back.
    Arena fresh = {0};
    for (u32 g = 0; g < count; ++g) {
        state->sidebar.userGroups[g] = (Prog_UserGroup){ .name = StrCopy(&fresh, groups[g].name), .closed = groups[g].closed };
        for (u64 i = 0; i < groups[g].folders.header.count; ++i) ArrayPush(&fresh, state->sidebar.userGroups[g].folders, StrCopy(&fresh, groups[g].folders.v[i]));
    }
    ArenaRelease(&state->sidebar.userGroupsArena);
    state->sidebar.userGroupsArena = fresh;
    state->sidebar.userGroupCount = count;
    Prog__MendGroupOrder(state);
    ArenaRelease(&arena);
}

// A new group of the user's named `name`, last; while the groups have an order of their own, it goes at its end.
function void Prog_UserGroupNew(Prog_State *state, String name)
{
    if (!name.length || state->sidebar.userGroupCount >= Prog_MaxUserGroups) return;
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    MemCopy(groups, state->sidebar.userGroups, sizeof(groups));
    groups[state->sidebar.userGroupCount] = (Prog_UserGroup){ .name = name };
    u32 count = Prog_SidebarGroupCount(state);
    if (state->sidebar.groupsOrdered) state->sidebar.groupOrder[count] = (u8)count;
    Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount + 1);
}

function void Prog_UserGroupRename(Prog_State *state, u32 group, String name)
{
    if (!name.length || group >= state->sidebar.userGroupCount) return;
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    MemCopy(groups, state->sidebar.userGroups, sizeof(groups));
    groups[group].name = name;
    Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount);
}

// Deletes the user's group `group`; the groups after it move down a number, in the order too.
function void Prog_UserGroupDelete(Prog_State *state, u32 group)
{
    if (group >= state->sidebar.userGroupCount) return;
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    u32 count = 0, removed = Prog_Group_Count + group, places = Prog_SidebarGroupCount(state), kept = 0;
    for (u32 g = 0; g < state->sidebar.userGroupCount; ++g) if (g != group) groups[count++] = state->sidebar.userGroups[g];
    Prog_GoToGroupGone(state, group);
    for (u32 n = 0; n < places; ++n) {
        u8 id = state->sidebar.groupOrder[n];
        if (id != removed) state->sidebar.groupOrder[kept++] = (u8)(id > removed ? id - 1 : id);
    }
    Prog_SetUserGroups(state, groups, count);
}

function void Prog_UserGroupFold(Prog_State *state, u32 group)
{
    if (group >= state->sidebar.userGroupCount) return;
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    MemCopy(groups, state->sidebar.userGroups, sizeof(groups));
    groups[group].closed = !groups[group].closed;
    Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount);
}

// Adds the folders `paths` to the user's group `group` before its folder `at`, moving those it has already.
function void Prog_UserGroupAdd(Prog_State *state, u32 group, const ArrayStr *paths, u64 at)
{
    if (group >= state->sidebar.userGroupCount || !paths->header.count) return;
    Scratch scratch = GetScratch();
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    MemCopy(groups, state->sidebar.userGroups, sizeof(groups));
    const ArrayStr *folders = &state->sidebar.userGroups[group].folders;
    ArrayStr result = {0};
    at = Min(at, folders->header.count);
    for (u64 i = 0; i <= folders->header.count; ++i) {
        if (i == at) for (u64 j = 0; j < paths->header.count; ++j) ArrayPush(scratch.arena, result, paths->v[j]);
        if (i == folders->header.count) break;
        b32 moving = false;
        for (u64 j = 0; j < paths->header.count && !moving; ++j) moving = StrIsEqual(folders->v[i], paths->v[j]);
        if (!moving) ArrayPush(scratch.arena, result, folders->v[i]);
    }
    groups[group].folders = result;
    Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount);
    ReleaseScratch(scratch);
}

function void Prog_UserGroupRemove(Prog_State *state, u32 group, u64 index)
{
    if (group >= state->sidebar.userGroupCount || index >= state->sidebar.userGroups[group].folders.header.count) return;
    Scratch scratch = GetScratch();
    Prog_UserGroup groups[Prog_MaxUserGroups] = {0};
    MemCopy(groups, state->sidebar.userGroups, sizeof(groups));
    ArrayStr result = {0};
    for (u64 i = 0; i < state->sidebar.userGroups[group].folders.header.count; ++i) if (i != index) ArrayPush(scratch.arena, result, state->sidebar.userGroups[group].folders.v[i]);
    groups[group].folders = result;
    Prog_SetUserGroups(state, groups, state->sidebar.userGroupCount);
    ReleaseScratch(scratch);
}

// Moves the folder `from` of the user's group `group` to go before its folder `before`, one past the last for the end.
function void Prog_UserGroupMove(Prog_State *state, u32 group, u64 from, u64 before)
{
    if (group >= state->sidebar.userGroupCount) return;
    u64 count = state->sidebar.userGroups[group].folders.header.count;
    if (from >= count || before > count || before == from || before == from + 1) return;
    ArrayStr one = {0};
    Scratch scratch = GetScratch();
    ArrayPush(scratch.arena, one, StrCopy(scratch.arena, state->sidebar.userGroups[group].folders.v[from]));
    Prog_UserGroupAdd(state, group, &one, before);
    ReleaseScratch(scratch);
}

function b32 Prog_GroupOpen(const Prog_State *state, Prog_Group group)
{
    if ((u32)group >= Prog_Group_Count) return (u32)group - Prog_Group_Count < state->sidebar.userGroupCount && !state->sidebar.userGroups[(u32)group - Prog_Group_Count].closed;
    b32 open = group == Prog_Group_Bookmarks || group == Prog_Group_Storage;
    return open != (state->sidebar.groupToggled[group] != 0);
}

// Whether the sidebar shows the group open: as it was left, or while the Quick Access filter finds in it, unless folded since.
function b32 Prog_GroupShown(const Prog_State *state, Prog_Group group)
{
    if (!state->sidebar.filter.length) return Prog_GroupOpen(state, group);
    return (u32)group >= 32 || !(state->sidebar.groupsFilterFolded & (1u << (u32)group));
}

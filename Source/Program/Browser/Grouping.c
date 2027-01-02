// The groups of a listing, by date, type, size or name.

// Rebuilds the view from the filter, the folder and file toggles and the types shown, and drops hidden rows from the selection.
// After an edit the focus moves to the first match, so that Enter opens it; a listing without a focused item puts it on the first one, as a cursor that selects nothing.
// The date groups, newest first, and the size groups, smallest first and then the folders, which have no size of their own.
global const String Prog_DateGroups[] = { TrInit("Today"), TrInit("Yesterday"), TrInit("Earlier this week"), TrInit("Last week"), TrInit("Earlier this month"),
                                          TrInit("Last month"), TrInit("Earlier this year"), TrInit("Last year"), TrInit("A long time ago") };
// The names by their first character, and the folders by how many items they hold, then the files, which hold none.
global const String Prog_NameGroups[] = { NoTrInit("0 - 9"), NoTrInit("A - H"), NoTrInit("I - P"), NoTrInit("Q - Z"), TrInit("Other") };
global const String Prog_CountGroups[] = { TrInit("Empty"), TrInit("Few (1 - 9)"), TrInit("Dozens (10 - 99)"), TrInit("Hundreds (100 - 999)"), TrInit("Thousands (1K - 9K)"),
                                           TrInit("Tens of thousands (10K - 99K)"), TrInit("Hundreds of thousands (100K - 999K)"), TrInit("Millions (1M+)"), TrInit("Files") };
// A share by its tens, and the same of a drive's room left.
global const String Prog_PercentGroups[] = { NoTrInit("0% - 9%"), NoTrInit("10% - 19%"), NoTrInit("20% - 29%"), NoTrInit("30% - 39%"), NoTrInit("40% - 49%"), NoTrInit("50% - 59%"),
                                             NoTrInit("60% - 69%"), NoTrInit("70% - 79%"), NoTrInit("80% - 89%"), NoTrInit("90% - 99%"), NoTrInit("100%") };
global const String Prog_FreeGroups[] = { TrInit("0% - 9% free"), TrInit("10% - 19% free"), TrInit("20% - 29% free"), TrInit("30% - 39% free"), TrInit("40% - 49% free"),
                                          TrInit("50% - 59% free"), TrInit("60% - 69% free"), TrInit("70% - 79% free"), TrInit("80% - 89% free"), TrInit("90% - 99% free"), TrInit("100% free") };
global const String Prog_SizeGroups[] = { TrInit("Empty"), TrInit("Tiny (under 16 kB)"), TrInit("Small (16 kB to 1 MB)"), TrInit("Medium (1 to 128 MB)"),
                                          TrInit("Large (128 MB to 1 GB)"), TrInit("Huge (1 to 4 GB)"), TrInit("Gigantic (over 4 GB)"), TrInit("Folders") };

// Days from 1970-01-01 to a date of the Gregorian calendar, and back to its year and month.
function i64 Prog__DaysFromCivil(i64 year, i64 month, i64 day)
{
    year -= month <= 2;
    i64 era = (year >= 0 ? year : year - 399) / 400, yearOfEra = year - era * 400;
    i64 dayOfYear = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    return era * 146097 + yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear - 719468;
}

function void Prog__CivilFromDays(i64 days, i64 *year, i64 *month)
{
    days += 719468;
    i64 era = (days >= 0 ? days : days - 146096) / 146097, dayOfEra = days - era * 146097;
    i64 yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
    i64 dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100), shifted = (5 * dayOfYear + 2) / 153;
    *month = shifted < 10 ? shifted + 3 : shifted - 9;
    *year = yearOfEra + era * 400 + (*month <= 2);
}

// When local day `day`, counted from 1970-01-01, begins, in Unix seconds.
function i64 Prog__LocalDayStart(i64 day)
{
    i64 guess = day * 86400 - P_LocalOffset(day * 86400);
    return day * 86400 - P_LocalOffset(guess);
}

// Where the date groups after the first begin, in Unix seconds: yesterday, this week from its Monday, last week, this month, last month, this year and last year. An item goes in the first group whose start it is not before, so a group whose start comes after an earlier one's gets nothing.
function void Prog__DateGroupStarts(i64 now, i64 starts[CArrayCount(Prog_DateGroups) - 1])
{
    i64 local = now + P_LocalOffset(now), today = (local >= 0 ? local : local - 86399) / 86400, monday = today - (today + 3) % 7, year = 0, month = 0;
    Prog__CivilFromDays(today, &year, &month);
    i64 days[] = { today, today - 1, monday, monday - 7, Prog__DaysFromCivil(year, month, 1),
                   Prog__DaysFromCivil(month == 1 ? year - 1 : year, month == 1 ? 12 : month - 1, 1), Prog__DaysFromCivil(year, 1, 1), Prog__DaysFromCivil(year - 1, 1, 1) };
    static_assert(CArrayCount(days) == CArrayCount(Prog_DateGroups) - 1);
    for (u32 i = 0; i < CArrayCount(days); ++i) starts[i] = Prog__LocalDayStart(days[i]);
}

// The grouping a Group By command picks, Prog_GroupBy_Count for other commands.
function Prog_GroupBy Prog_GroupingOf(Prog_CommandKind kind)
{
    switch (kind) {
        case Prog_CommandKind_GroupByNone: return Prog_GroupBy_None;
        case Prog_CommandKind_GroupByType: return Prog_GroupBy_Type;
        case Prog_CommandKind_GroupByDateModified: return Prog_GroupBy_Modified;
        case Prog_CommandKind_GroupBySize: return Prog_GroupBy_Size;
        case Prog_CommandKind_GroupByName: return Prog_GroupBy_Name;
        case Prog_CommandKind_GroupByDateCreated: return Prog_GroupBy_Created;
        case Prog_CommandKind_GroupByDateAccessed: return Prog_GroupBy_Accessed;
        case Prog_CommandKind_GroupByItemCount: return Prog_GroupBy_Items;
        case Prog_CommandKind_GroupByDateDeleted: return Prog_GroupBy_Deleted;
        case Prog_CommandKind_GroupByOriginalLocation: return Prog_GroupBy_Original;
        case Prog_CommandKind_GroupByFreeSpace: return Prog_GroupBy_FreeSpace;
        case Prog_CommandKind_GroupByFileSystem: return Prog_GroupBy_FileSystem;
        case Prog_CommandKind_GroupByPercentFull: return Prog_GroupBy_PercentFull;
        case Prog_CommandKind_GroupByVolumeUsage: return Prog_GroupBy_VolumeUsage;
        case Prog_CommandKind_GroupByFolderUsage: return Prog_GroupBy_FolderUsage;
        default: return Prog_GroupBy_Count;
    }
}

// Whether grouping by `by` means anything in the folder `path`: those by what only the bin's items or the drives have do only in the bin or This PC.
function b32 Prog_GroupingApplies(String path, Prog_GroupBy by)
{
    if (by == Prog_GroupBy_Deleted || by == Prog_GroupBy_Original) return P_IsTrashFolder(path);
    if (by == Prog_GroupBy_FreeSpace || by == Prog_GroupBy_FileSystem || by == Prog_GroupBy_PercentFull) return StrIsEqual(path, Prog_ThisPC);
    return by < Prog_GroupBy_Count;
}

// Whether the list shows its items in groups; a tree's rows keep theirs under their folders.
function b32 Prog__Grouped(const Prog_State *state)
{
    // One that groups nothing in the shown folder, as a folder's kept view may bring, leaves it ungrouped.
    Prog_GroupBy by = (Prog_GroupBy)state->tab.groupBy;
    return by != Prog_GroupBy_None && Prog_GroupingApplies(state->tab.directory.path, by) && !(state->tab.directory.tree && state->tab.treeNested);
}

function b32 Prog__GroupFolded(const Prog_State *state, String label)
{
    for (u64 i = 0; i < state->tab.groupsFolded.header.count; ++i) if (StrIsEqual(state->tab.groupsFolded.v[i], label)) return true;
    return false;
}

// The share `part` is of `whole` as its group of tens, 10 being all of it; UINT32_MAX without a whole.
function u32 Prog__PercentGroup(u64 part, u64 whole)
{
    if (!whole) return UINT32_MAX;
    if (part >= whole) return 10;
    return Min((u32)((f64)part * 100.0 / (f64)whole) / 10, 9u);
}

// Whether two paths, or two names in one folder, are the same, ignoring case only where the system does.
function b32 Prog_PathsEqual(String a, String b) { return P_PathsIgnoreCase() ? Prog_EqualFolded(a, b) : StrIsEqual(a, b); }

// Whether `path` is `root` or inside it, apart from case where the system's paths ignore it.
function b32 Prog_UnderRoot(String path, String root)
{
    b32 whole = root.length && (path.length == root.length || root.value[root.length - 1] == '/' || (root.length < path.length && path.value[root.length] == '/'));
    return whole && root.length <= path.length && Prog_PathsEqual(StrFromTo(path, 0, (i64)root.length), root);
}

// The place of `places` with the longest path holding `path`, as a drive mounted in a folder of another; NULL without one.
function const P_Place *Prog_PlaceHolding(const P_ArrayPlace *places, String path)
{
    const P_Place *result = NULL;
    for (u64 i = 0; i < places->header.count; ++i) {
        if (Prog_UnderRoot(path, places->v[i].path) && (!result || places->v[i].path.length > result->path.length)) result = &places->v[i];
    }
    return result;
}

// The bytes of the listed items, the measured folders' and the files', which the folder usage is a share of.
function u64 Prog_ListBytes(const Prog_State *state)
{
    u64 result = 0;
    for (u64 i = 0; i < state->tab.directory.count; ++i) {
        const Prog_Entry *entry = &state->tab.directory.entries[i];
        result += entry->file.kind == P_FileKind_Directory ? (entry->measured ? entry->bytes : 0) : entry->file.size;
    }
    return result;
}

// The size of the drive the shown folder is on, which the volume usage is a share of; 0 when it is on none of the drives.
function u64 Prog_VolumeBytes(const Prog_State *state)
{
    const P_Place *drive = Prog_PlaceHolding(&state->sidebar.drives, state->tab.directory.path);
    return drive ? drive->totalBytes : 0;
}

// Puts the view in groups, each in the view's order.
// Those named by what their items are (types, file systems, the folders binned items came from) go by name, the rest in their own order: dates newest first, names from 0 and amounts from the least, the other way while the list is sorted the other way by the same thing.
// Groups of folders go first or last as the folders do, and what cannot be told goes last, as Unknown.
// A folded group keeps its heading only.
function void Prog__GroupView(Prog_State *state, Arena *scratch)
{
    state->tab.groups = NULL;
    state->tab.groupCount = 0;
    if (!Prog__Grouped(state) || !state->tab.viewCount) return;
    Prog_GroupBy by = (Prog_GroupBy)state->tab.groupBy;
    b32 dates = by == Prog_GroupBy_Modified || by == Prog_GroupBy_Created || by == Prog_GroupBy_Accessed || by == Prog_GroupBy_Deleted;
    b32 named = by == Prog_GroupBy_Type || by == Prog_GroupBy_FileSystem || by == Prog_GroupBy_Original;
    b32 drives = by == Prog_GroupBy_PercentFull || by == Prog_GroupBy_FreeSpace, usage = by == Prog_GroupBy_VolumeUsage || by == Prog_GroupBy_FolderUsage;
    ArrayStr labels = {0};
    const String *fixed = dates ? Prog_DateGroups : by == Prog_GroupBy_Size ? Prog_SizeGroups : by == Prog_GroupBy_Name ? Prog_NameGroups
                        : by == Prog_GroupBy_Items ? Prog_CountGroups : by == Prog_GroupBy_FreeSpace ? Prog_FreeGroups : drives || usage ? Prog_PercentGroups : NULL;
    u32 fixedCount = dates ? CArrayCount(Prog_DateGroups) : by == Prog_GroupBy_Size ? CArrayCount(Prog_SizeGroups) : by == Prog_GroupBy_Name ? CArrayCount(Prog_NameGroups)
                   : by == Prog_GroupBy_Items ? CArrayCount(Prog_CountGroups) : by == Prog_GroupBy_FreeSpace ? CArrayCount(Prog_FreeGroups) : drives || usage ? CArrayCount(Prog_PercentGroups) : 0;
    for (u32 i = 0; i < fixedCount; ++i) ArrayPush(scratch, labels, fixed[i]);
    // Unknown is made as its first item comes.
    u32 unknown = UINT32_MAX;
    i64 starts[CArrayCount(Prog_DateGroups) - 1] = {0};
    if (dates) Prog__DateGroupStarts(P_NowUnix(), starts);
    local_persist const u64 sizeLimits[] = { 1, UINT64_C(16) << 10, UINT64_C(1) << 20, UINT64_C(128) << 20, UINT64_C(1) << 30, UINT64_C(4) << 30 };
    local_persist const u64 countLimits[] = { 1, 10, 100, 1000, 10000, 100000, 1000000 };
    u32 sizeFolders = CArrayCount(Prog_SizeGroups) - 1, countFiles = CArrayCount(Prog_CountGroups) - 1;
    // The usage groups' wholes, as their columns have them: the measured items' bytes and the drive's.
    u64 listBytes = by == Prog_GroupBy_FolderUsage ? Prog_ListBytes(state) : 0, volumeBytes = by == Prog_GroupBy_VolumeUsage ? Prog_VolumeBytes(state) : 0;
    // Each item's group, by its label's index; a named group is made as its first item comes.
    struct { MapHeader header; struct { String key; u32 value; } *v; } names = {0};
    u32 *of = ArenaPushArrayNoZero(scratch, state->tab.viewCount, u32);
    for (u64 p = 0; p < state->tab.viewCount; ++p) {
        const Prog_Entry *entry = &state->tab.directory.entries[state->tab.view[p]];
        b32 folder = entry->file.kind == P_FileKind_Directory;
        u32 id = 0;
        if (named) {
            // A binned item's folder is labeled as it was shown, made once for its group in the view's arena, which outlasts the view.
            String name = by == Prog_GroupBy_Type ? entry->type : by == Prog_GroupBy_FileSystem ? entry->fileSystem : entry->original;
            u32 *known = name.length ? MapsGetPtrNull(names, name) : NULL;
            if (!name.length) {
                id = UINT32_MAX;
            } else if (known) {
                id = *known;
            } else {
                id = (u32)labels.header.count;
                ArrayPush(scratch, labels, by == Prog_GroupBy_Original ? P_NativePath(&state->tab.viewArena, name) : name);
                MapsPut(scratch, names, name, id);
            }
        } else if (dates) {
            i64 time = by == Prog_GroupBy_Modified ? entry->file.modifiedTimeUnix : by == Prog_GroupBy_Created ? entry->file.createdTimeUnix
                     : by == Prog_GroupBy_Accessed ? entry->file.accessedTimeUnix : entry->deletedTimeUnix;
            if (!time) id = UINT32_MAX;
            else while (id < CArrayCount(starts) && time < starts[id]) ++id;
        } else if (by == Prog_GroupBy_Name) {
            String name = entry->label.length ? entry->label : Prog_EntryLeaf(entry->file.name);
            u8 c = name.length ? (u8)name.value[0] : 0;
            if (c >= 'a' && c <= 'z') c = (u8)(c - 'a' + 'A');
            id = c >= '0' && c <= '9' ? 0 : c >= 'A' && c <= 'H' ? 1 : c >= 'I' && c <= 'P' ? 2 : c >= 'Q' && c <= 'Z' ? 3 : 4;
        } else if (by == Prog_GroupBy_Items) {
            if (!folder) id = countFiles;
            else if (!entry->measured || entry->drive) id = UINT32_MAX;
            else while (id < CArrayCount(countLimits) && entry->folders + entry->files >= countLimits[id]) ++id;
        } else if (drives) {
            // A drive's size is its room, and its free bytes what is left of it.
            u64 used = entry->file.size > entry->freeBytes ? entry->file.size - entry->freeBytes : 0;
            id = entry->drive ? Prog__PercentGroup(by == Prog_GroupBy_FreeSpace ? entry->freeBytes : used, entry->file.size) : UINT32_MAX;
        } else if (usage) {
            u64 bytes = folder ? entry->bytes : entry->file.size;
            id = folder && !entry->measured ? UINT32_MAX : Prog__PercentGroup(bytes, by == Prog_GroupBy_VolumeUsage ? volumeBytes : listBytes);
        } else if (folder) {
            id = sizeFolders;
        } else {
            while (id < CArrayCount(sizeLimits) && entry->file.size >= sizeLimits[id]) ++id;
        }
        if (id == UINT32_MAX) {
            if (unknown == UINT32_MAX) {
                unknown = (u32)labels.header.count;
                ArrayPush(scratch, labels, Tr("Unknown"));
            }
            id = unknown;
        }
        of[p] = id;
    }
    // A group of types, sizes or counts whose first item is a folder holds folders, which go first or last; the others mix them.
    b32 apart = by == Prog_GroupBy_Type || by == Prog_GroupBy_Size || by == Prog_GroupBy_Items;
    u32 count = (u32)labels.header.count;
    b8 *seen = ArenaPushArray(scratch, count, b8);
    u32 *place = ArenaPushArray(scratch, count, u32);
    for (u64 p = 0; p < state->tab.viewCount; ++p) {
        if (seen[of[p]]) continue;
        seen[of[p]] = true;
        b32 folders = apart && state->tab.directory.entries[state->tab.view[p]].file.kind == P_FileKind_Directory;
        place[of[p]] = of[p] == unknown ? 3 : !folders || state->tab.folderSort == Prog_FolderSort_Mixed ? 1 : state->tab.folderSort == Prog_FolderSort_First ? 0 : 2;
    }
    // Then by name or by their own order, turned round while the list is sorted the other way by the same thing.
    local_persist const u8 sorts[Prog_GroupBy_Count] = {
        [Prog_GroupBy_None] = Prog_Sort_Count, [Prog_GroupBy_Type] = Prog_Sort_Type, [Prog_GroupBy_Modified] = Prog_Sort_Modified, [Prog_GroupBy_Size] = Prog_Sort_Size,
        [Prog_GroupBy_Name] = Prog_Sort_Name, [Prog_GroupBy_Created] = Prog_Sort_Created, [Prog_GroupBy_Accessed] = Prog_Sort_Accessed, [Prog_GroupBy_Items] = Prog_Sort_Items,
        [Prog_GroupBy_Deleted] = Prog_Sort_Deleted, [Prog_GroupBy_Original] = Prog_Sort_Original, [Prog_GroupBy_FreeSpace] = Prog_Sort_FreeSpace,
        [Prog_GroupBy_FileSystem] = Prog_Sort_FileSystem, [Prog_GroupBy_PercentFull] = Prog_Sort_PercentFull, [Prog_GroupBy_VolumeUsage] = Prog_Sort_Size,
        [Prog_GroupBy_FolderUsage] = Prog_Sort_Size,
    };
    b32 reverse = state->tab.sort == sorts[by] && (dates ? !state->tab.descending : state->tab.descending);
    u32 *order = ArenaPushArrayNoZero(scratch, count, u32), *rank = ArenaPushArrayNoZero(scratch, count, u32);
    // ponytail: insertion sort, fine for the few hundred types a folder has at most.
    for (u32 id = 0; id < count; ++id) {
        u32 at = id;
        for (; at > 0; --at) {
            u32 other = order[at - 1];
            i32 compare = place[id] != place[other] ? (place[id] < place[other] ? -1 : 1) : 0;
            if (!compare) {
                compare = named ? Prog_CompareNames(labels.v[id], labels.v[other]) : id < other ? -1 : 1;
                if (reverse) compare = -compare;
            }
            if (compare >= 0) break;
            order[at] = other;
        }
        order[at] = id;
    }
    for (u32 r = 0; r < count; ++r) rank[order[r]] = r;
    // Each group's items gathered in the view's order, which the folded ones leave out of it.
    u64 *firsts = ArenaPushArray(scratch, count + 1, u64), *cursors = ArenaPushArrayNoZero(scratch, count, u64);
    for (u64 p = 0; p < state->tab.viewCount; ++p) ++firsts[rank[of[p]] + 1];
    for (u32 r = 0; r < count; ++r) firsts[r + 1] += firsts[r];
    MemCopy(cursors, firsts, count * sizeof(u64));
    u64 *sorted = ArenaPushArrayNoZero(scratch, state->tab.viewCount, u64);
    for (u64 p = 0; p < state->tab.viewCount; ++p) sorted[cursors[rank[of[p]]]++] = state->tab.view[p];
    state->tab.groups = ArenaPushArray(&state->tab.viewArena, count, Prog_ListGroup);
    u64 shown = 0;
    for (u32 r = 0; r < count; ++r) {
        u64 total = firsts[r + 1] - firsts[r];
        if (!total) continue;
        String label = labels.v[order[r]];
        b32 folded = Prog__GroupFolded(state, label);
        state->tab.groups[state->tab.groupCount++] = (Prog_ListGroup){ .label = label, .start = shown, .count = folded ? 0 : total, .total = total };
        for (u64 i = firsts[r]; i < firsts[r + 1]; ++i) {
            if (folded) state->tab.directory.entries[sorted[i]].selected = false;
            else state->tab.view[shown++] = sorted[i];
        }
    }
    state->tab.viewCount = shown;
    state->tab.viewFolders = state->tab.selectedCount = 0;
    for (u64 p = 0; p < shown; ++p) {
        const Prog_Entry *entry = &state->tab.directory.entries[state->tab.view[p]];
        state->tab.viewFolders += entry->file.kind == P_FileKind_Directory;
        state->tab.selectedCount += entry->selected != 0;
    }
}

// The group view position `position` is in: the last one whose items start at it or before.
function u32 Prog_GroupAt(const Prog_State *state, u64 position)
{
    u32 low = 0, high = state->tab.groupCount;
    while (high - low > 1) {
        u32 middle = low + (high - low) / 2;
        if (state->tab.groups[middle].start <= position) low = middle;
        else high = middle;
    }
    return low;
}

// Folds group `index` away, leaving its heading, or shows its items again.
function void Prog_GroupToggle(Prog_State *state, u32 index)
{
    if (index >= state->tab.groupCount) return;
    Scratch scratch = GetScratch();
    String label = state->tab.groups[index].label;
    b32 folded = Prog__GroupFolded(state, label);
    String *kept = ArenaPushArray(scratch.arena, state->tab.groupsFolded.header.count + 1, String);
    u64 count = 0;
    for (u64 i = 0; i < state->tab.groupsFolded.header.count; ++i) if (!StrIsEqual(state->tab.groupsFolded.v[i], label)) kept[count++] = state->tab.groupsFolded.v[i];
    if (!folded) kept[count++] = label;
    // Its items ease open in the view, or ease shut in it before the view leaves them out.
    b32 eases = state->ui.animate && (folded || state->tab.groups[index].count);
    if (eases) {
        state->browser.groupEasePanel = Prog_PanelId(state);
        state->browser.groupEaseStart = PlatformNowMicroseconds();
        state->browser.groupEaseIndex = index;
        state->browser.groupEaseFolding = !folded;
        state->browser.groupEaseSettling = false;
    }
    Prog_SetList(&state->tab.groupArena, &state->tab.groupsFolded, kept, count);
    ReleaseScratch(scratch);
    if (!eases || folded) Prog_ApplyFilter(state, false);
}

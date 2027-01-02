// The order of a listing.

#define Prog__Order(a, b) ((a) == (b) ? 0 : (a) < (b) ? -1 : 1)
// A file time's sort key: its seconds, 2^39 past the earliest, in the high bits and its ticks, fewer than 2^24, in the low ones.
#define Prog__TimeKey(seconds, ticks) (((u64)((seconds) + (INT64_C(1) << 39)) << 24) | (u64)(ticks))
// A time to the 100 ns tick, its seconds then its ticks.
#define Prog__OrderTime(aSeconds, aTicks, bSeconds, bTicks) ((aSeconds) != (bSeconds) ? Prog__Order(aSeconds, bSeconds) : Prog__Order(aTicks, bTicks))

// How full a drive is, in millionths, for its order.
function u64 Prog__Fullness(const Prog_Entry *entry)
{
    u64 total = entry->file.size;
    return total ? (u64)((f64)(total - Min(entry->freeBytes, total)) / (f64)total * 1e6) : 0;
}

// Folders first, then by `sort`, then by name: in an expanded listing by the item's own name and then its place.
// Folders sort by their totals once measured, and by zero until then.
function i32 Prog__CompareEntries(const Prog_Entry *a, const Prog_Entry *b, Prog_Sort sort, b32 descending, Prog_FolderSort folders)
{
    if (a->recentFirst != b->recentFirst) return a->recentFirst ? -1 : 1;
    b32 ad = a->file.kind == P_FileKind_Directory;
    b32 bd = b->file.kind == P_FileKind_Directory;
    if (ad != bd && folders != Prog_FolderSort_Mixed) return ad == (folders == Prog_FolderSort_First) ? -1 : 1;
    // Items that show another name than their file's go by it.
    String an = a->label.length ? a->label : Prog_EntryLeaf(a->file.name), bn = b->label.length ? b->label : Prog_EntryLeaf(b->file.name);
    i32 result = 0;
    switch (sort) {
        case Prog_Sort_Name: break;
        case Prog_Sort_Type: result = Prog_CompareNames(a->type, b->type); break;
        case Prog_Sort_Modified:
            result = Prog__OrderTime(a->file.modifiedTimeUnix, a->file.modifiedTicks, b->file.modifiedTimeUnix, b->file.modifiedTicks);
            break;
        case Prog_Sort_Size: result = Prog__Order(ad ? a->bytes : a->file.size, bd ? b->bytes : b->file.size); break;
        case Prog_Sort_Folders: result = Prog__Order(a->folders, b->folders); break;
        case Prog_Sort_Files: result = Prog__Order(a->files, b->files); break;
        case Prog_Sort_Created: result = Prog__OrderTime(a->file.createdTimeUnix, a->file.createdTicks, b->file.createdTimeUnix, b->file.createdTicks); break;
        case Prog_Sort_Accessed: result = Prog__OrderTime(a->file.accessedTimeUnix, a->file.accessedTicks, b->file.accessedTimeUnix, b->file.accessedTicks); break;
        case Prog_Sort_Items: result = Prog__Order(a->folders + a->files, b->folders + b->files); break;
        case Prog_Sort_Deleted: result = Prog__Order(a->deletedTimeUnix, b->deletedTimeUnix); break;
        case Prog_Sort_Original: result = Prog_CompareNames(a->original, b->original); break;
        case Prog_Sort_FreeSpace: result = Prog__Order(a->freeBytes, b->freeBytes); break;
        case Prog_Sort_PercentFull: result = Prog__Order(Prog__Fullness(a), Prog__Fullness(b)); break;
        case Prog_Sort_FileSystem: result = Prog_CompareNames(a->fileSystem, b->fileSystem); break;
        default: InvalidPath;
    }
    if (!result) result = Prog_CompareNames(an, bn);
    if (!result) result = Prog_CompareNames(a->file.name, b->file.name);
    return descending ? -result : result;
}

// What a sort compares most entries by without reaching into them, which a big listing's entries, spread over far more memory than the
// cache holds, would be slow to: the group it goes in (recents first, then folders before or after files), the sorted value, and the
// first characters of the name (or of the type, when sorting by type) up to its first digit, folded as the names' order folds them.
typedef struct Prog__SortKey {
    u64 group;
    u64 value;
    String name;       // the name shown, which the order is next decided by, after the text a sort by text goes by
    String text;
    u64 prefix;        // the characters from the top byte down, zero past `prefixLength`
    u32 index;
    u8 prefixLength;
    b8 prefixWhole;    // the prefix is the whole name, which ends there
} Prog__SortKey;

typedef struct Prog__Sort {
    const Prog_Entry *entries;
    Prog__SortKey *keys, *spare;
    u64 count, slice;
    Prog_Sort sort;
    b32 descending;
    Prog_FolderSort folders;
    const P_CancelToken *cancel;
} Prog__Sort;

function Prog__SortKey Prog__MakeSortKey(const Prog_Entry *entry, u32 index, Prog_Sort sort, Prog_FolderSort folders)
{
    b32 folder = entry->file.kind == P_FileKind_Directory;
    Prog__SortKey result = { .index = index };
    result.group = (entry->recentFirst ? 0 : 2) | (folders == Prog_FolderSort_Mixed ? 0 : folder == (folders == Prog_FolderSort_First) ? 0 : 1);
    // Signed times keep their order as unsigned once the sign bit is flipped.
    u64 flip = UINT64_C(1) << 63;
    switch (sort) {
        case Prog_Sort_Name: case Prog_Sort_Type: break;
        case Prog_Sort_Modified: result.value = Prog__TimeKey(entry->file.modifiedTimeUnix, entry->file.modifiedTicks); break;
        case Prog_Sort_Size: result.value = folder ? entry->bytes : entry->file.size; break;
        case Prog_Sort_Folders: result.value = entry->folders; break;
        case Prog_Sort_Files: result.value = entry->files; break;
        case Prog_Sort_Created: result.value = Prog__TimeKey(entry->file.createdTimeUnix, entry->file.createdTicks); break;
        case Prog_Sort_Accessed: result.value = Prog__TimeKey(entry->file.accessedTimeUnix, entry->file.accessedTicks); break;
        case Prog_Sort_Items: result.value = entry->folders + entry->files; break;
        case Prog_Sort_Deleted: result.value = (u64)entry->deletedTimeUnix ^ flip; break;
        case Prog_Sort_FreeSpace: result.value = entry->freeBytes; break;
        case Prog_Sort_PercentFull: result.value = Prog__Fullness(entry); break;
        case Prog_Sort_Original: case Prog_Sort_FileSystem: break;
        default: InvalidPath;
    }
    result.name = entry->label.length ? entry->label : Prog_EntryLeaf(entry->file.name);
    result.text = sort == Prog_Sort_Type ? entry->type : sort == Prog_Sort_Original ? entry->original : sort == Prog_Sort_FileSystem ? entry->fileSystem : (String){0};
    String name = sort != Prog_Sort_Name && Prog_SortByText(sort) ? result.text : result.name;
    u64 length = 0;
    while (length < 8 && length < name.length && !(name.value[length] >= '0' && name.value[length] <= '9')) {
        result.prefix |= (u64)Prog_FoldAscii((u8)name.value[length]) << (56 - 8 * length);
        ++length;
    }
    result.prefixLength = (u8)length;
    result.prefixWhole = length == name.length;
    return result;
}

// Orders two keys as Prog__CompareEntries orders their entries, which it falls back to when the keys alone cannot tell.
function i32 Prog__CompareKeys(const Prog__Sort *job, const Prog__SortKey *a, const Prog__SortKey *b)
{
    if (a->group != b->group) return a->group < b->group ? -1 : 1;
    i32 result = 0;
    if (a->value != b->value) {
        result = a->value < b->value ? -1 : 1;
    } else {
        // Up to the shorter prefix both go character by character; a difference there decides, as does one name ending while the other goes on.
        u64 shared = Min((u64)a->prefixLength, (u64)b->prefixLength);
        u64 mask = shared ? ~UINT64_C(0) << (64 - 8 * shared) : 0;
        if ((a->prefix ^ b->prefix) & mask) result = a->prefix < b->prefix ? -1 : 1;
        else if (a->prefixWhole && a->prefixLength == shared && !(b->prefixWhole && b->prefixLength == shared)) result = -1;
        else if (b->prefixWhole && b->prefixLength == shared && !(a->prefixWhole && a->prefixLength == shared)) result = 1;
        else {
            if (job->sort != Prog_Sort_Name && Prog_SortByText(job->sort)) result = Prog_CompareNames(a->text, b->text);
            if (!result) result = Prog_CompareNames(a->name, b->name);
            if (!result) return Prog__CompareEntries(&job->entries[a->index], &job->entries[b->index], job->sort, job->descending, job->folders);
        }
    }
    return job->descending ? -result : result;
}

// One stable bottom-up merge sort of `keys` from `start` to `end`, runs of `width` already sorted, using `spare` beside it; the result ends in
// `keys`. Returns false when cancelled.
function b32 Prog__SortRun(const Prog__Sort *job, u64 start, u64 end, u64 width)
{
    Prog__SortKey *from = job->keys, *to = job->spare;
    for (; width < end - start; width *= 2) {
        for (u64 run = start; run < end; run += width * 2) {
            u64 middle = Min(run + width, end), stop = Min(run + width * 2, end);
            u64 left = run, right = middle;
            for (u64 out = run; out < stop; ++out) {
                if (job->cancel && (out & 1023) == 0 && P_IsCancelled(job->cancel)) return false;
                b32 takeLeft = right == stop || (left < middle && Prog__CompareKeys(job, &from[left], &from[right]) <= 0);
                to[out] = from[takeLeft ? left++ : right++];
            }
        }
        Prog__SortKey *swap = from;
        from = to;
        to = swap;
    }
    if (from != job->keys) MemCopy(job->keys + start, from + start, (end - start) * sizeof(Prog__SortKey));
    return true;
}

function void Prog__SortLane(void *user, u32 lane)
{
    Prog__Sort *job = user;
    u64 start = Min((u64)lane * job->slice, job->count), end = Min(start + job->slice, job->count);
    for (u64 i = start; i < end; ++i) job->keys[i] = Prog__MakeSortKey(&job->entries[i], (u32)i, job->sort, job->folders);
    if (start < end) Prog__SortRun(job, start, end, 1);
}

// Stable merge sort into `buffer`, which it returns, or NULL when cancelled.
// It sorts keys rather than the entries, so that each entry moves once; a big listing is sorted in slices on several threads at once,
// which are then merged.
function Prog_Entry *Prog_SortEntries(Prog_Entry *entries, Prog_Entry *buffer, u64 count, Prog_Sort sort, b32 descending, Prog_FolderSort folders,
                                      const P_CancelToken *cancel)
{
    Scratch scratch = GetScratch();
    u32 lanes = count >= 65536 ? Max(1u, Min(P_ProcessorCount(), (u32)Prog_WalkLanes)) : 1;
    Prog__Sort job = {
        entries, ArenaPushArrayNoZero(scratch.arena, Max(count, (u64)1), Prog__SortKey), ArenaPushArrayNoZero(scratch.arena, Max(count, (u64)1), Prog__SortKey),
        count, (count + lanes - 1) / lanes, sort, descending, folders, cancel,
    };
    if (lanes > 1) P_RunLanes(lanes, Prog__SortLane, &job);
    else Prog__SortLane(&job, 0);
    b32 done = !(cancel && P_IsCancelled(cancel)) && (lanes == 1 || Prog__SortRun(&job, 0, count, job.slice));
    if (done) for (u64 i = 0; i < count; ++i) buffer[i] = entries[job.keys[i].index];
    ReleaseScratch(scratch);
    return done ? buffer : NULL;
}

// Groups the list again by the folders' totals, when it is grouped by them, waiting out a menu or a drag, which refer to rows, as the sort does.
function void Prog_RegroupByTotals(Prog_State *state)
{
    Prog_GroupBy by = (Prog_GroupBy)state->tab.groupBy;
    if (by != Prog_GroupBy_Items && by != Prog_GroupBy_FolderUsage && by != Prog_GroupBy_VolumeUsage) return;
    if (state->menu.open || state->files.dragging) {
        state->panel.sortPending = true;
        return;
    }
    state->panel.sortPending = false;
    Prog_ApplyFilter(state, false);
}

// Sorts on folder totals are redone as the totals arrive; whether the list was filtered again, and so grouped again, comes back.
// Focus, anchor and selection stay on the same items.
function b32 Prog_SortByTotals(Prog_State *state)
{
    Prog_Directory *directory = &state->tab.directory;
    Prog_Sort sort = directory->sort;
    if (sort != Prog_Sort_Size && sort != Prog_Sort_Folders && sort != Prog_Sort_Files && sort != Prog_Sort_Items) {
        state->panel.sortPending = false;
        return false;
    }
    // An open menu or a drag refers to rows by index.
    if (state->menu.open || state->files.dragging) {
        state->panel.sortPending = true;
        return false;
    }
    state->panel.sortPending = false;
    // A tree's order goes by its folders, which the check of neighbors does not see, so it is sorted again.
    b32 sorted = !directory->tree;
    for (u64 i = 1; i < directory->count && sorted; ++i) {
        sorted = Prog__CompareEntries(&directory->entries[i - 1], &directory->entries[i], sort, directory->descending, directory->folderSort) <= 0;
    }
    if (sorted) return false;
    String focus = state->tab.hasFocus ? directory->entries[state->tab.focusedRow].file.name : (String){0};
    String anchor = state->tab.hasAnchor ? directory->entries[state->tab.anchorRow].file.name : (String){0};
    Scratch scratch = GetScratch();
    Prog_Entry *buffer = ArenaPushArrayNoZero(scratch.arena, directory->count, Prog_Entry);
    Prog_Entry *result = Prog_SortEntries(directory->entries, buffer, directory->count, sort, directory->descending, directory->folderSort, NULL);
    if (result != directory->entries) MemCopy(directory->entries, result, directory->count * sizeof(Prog_Entry));
    if (directory->tree) directory->count = Prog__TreeOrder(directory->entries, directory->count);
    ReleaseScratch(scratch);
    for (u64 i = 0; i < directory->count; ++i) {
        String name = directory->entries[i].file.name;
        if (state->tab.hasFocus && StrIsEqual(name, focus)) state->tab.focusedRow = i;
        if (state->tab.hasAnchor && StrIsEqual(name, anchor)) state->tab.anchorRow = i;
    }
    state->browser.hasHoverRow = false;
    // Measure results for the old order are matched by name.
    ++state->panel.listing;
    Prog_ApplyFilter(state, false);
    return true;
}

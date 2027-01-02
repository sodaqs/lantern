// Bookmarks, recents and the rest that follow a folder moved or renamed.

function void Prog_FollowMoved(Prog_State *state, const String *from, const String *to, u64 count)
{
    Scratch scratch = GetScratch();
    Prog_SidebarMoved(state, from, to, count);
    ArrayStr recents = state->browser.recents;
    String *followed = ArenaPushArray(scratch.arena, Max(recents.header.count, (u64)1), String);
    b32 changed = false;
    for (u64 i = 0; i < recents.header.count; ++i) {
        followed[i] = Prog_MovedPath(scratch.arena, recents.v[i], from, to, count);
        changed = changed || followed[i].value != recents.v[i].value;
    }
    if (changed) {
        Prog_SetRecents(state, followed, state->browser.recentRanks, recents.header.count);
        if (state->options.storeRecents == Prog_StoreRecents_Persistent) Prog_SaveRecents(state);
    }
    Prog_OpenedMoved(state, from, to, count);
    ReleaseScratch(scratch);
}

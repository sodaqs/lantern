// What the commands of torrents do.

function void Prog_OnTorrentReveal(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= state->torrents.v.header.count) return;
    String line = state->torrents.v.v[command->row];
    String path = StrFromTo(line, 0, (i64)StrIndexChar(line, '\t', SSF_CountOnFail).value);
    Prog_Reveal(state, Prog_ParentPath(path), Prog_FolderName(path), true);
}

function void Prog_OnTorrentDrop(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= state->torrents.v.header.count) return;
    String line = state->torrents.v.v[command->row];
    Index tab = StrIndexChar(line, '\t', SSF_CountOnFail);
    String path = StrCopy(&state->frameArena, StrFromTo(line, 0, (i64)tab.value));
    if (Prog_TorrentSlot(state, path) == UINT32_MAX) Prog_NoteTorrent(state, path, (String){0}, false);
}

function void Prog_OnInspectorTorrentToggle(Prog_State *state, const Prog_Command *command)
{
    // All of them untick once they all are ticked, and tick otherwise.
    const Prog_TorrentInfo *torrent = &state->torrent.info;
    if (!state->torrent.skip) return;
    if (command->row < torrent->fileCount) {
        state->torrent.skip[command->row] = !state->torrent.skip[command->row];
    } else if (command->row == UINT64_MAX) {
        b32 all = true;
        for (u32 i = 0; i < torrent->fileCount; ++i) all &= torrent->files[i].pad || !state->torrent.skip[i];
        for (u32 i = 0; i < torrent->fileCount; ++i) if (!torrent->files[i].pad) state->torrent.skip[i] = (b8)all;
    }
}

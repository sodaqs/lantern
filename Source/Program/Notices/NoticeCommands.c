// What the commands of the notices do.

function void Prog_OnNoticeMute(Prog_State *state, const Prog_Command *command)
{
    // Its kind joins the muted ones, and every notice of that kind goes.
    String key = {0};
    for (u32 i = 0; i < state->noticeCount; ++i) {
        if (state->notices[i].id == command->row) key = StrCopy(&state->frameArena, StrMake((const char *)state->notices[i].key, state->notices[i].keyLength));
    }
    if (!key.length) return;
    u64 count = state->mutedNotices.header.count;
    String *names = ArenaPushArray(&state->frameArena, count + 1, String);
    b32 known = false;
    for (u64 i = 0; i < count; ++i) known |= StrIsEqual(names[i] = state->mutedNotices.v[i], key);
    if (!known) names[count++] = key;
    Prog_SetList(&state->mutedArena, &state->mutedNotices, names, count);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
    for (u32 i = 0; i < state->noticeCount;) {
        if (!StrIsEqual(StrMake((const char *)state->notices[i].key, state->notices[i].keyLength), key)) {
            ++i;
            continue;
        }
        MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
        --state->noticeCount;
    }
}

function void Prog_OnNoticesUnmuteAll(Prog_State *state, const Prog_Command *command)
{
    Prog_SetList(&state->mutedArena, &state->mutedNotices, NULL, 0);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
    state->mutedOpen = false;
}

function void Prog_OnMutedNoticesOpen(Prog_State *state, const Prog_Command *command) { state->mutedOpen = !state->mutedOpen && state->mutedNotices.header.count; }

function void Prog_OnNoticeUnmute(Prog_State *state, const Prog_Command *command)
{
    u64 count = state->mutedNotices.header.count;
    if (command->row >= count) return;
    String *names = ArenaPushArray(&state->frameArena, count, String);
    u64 kept = 0;
    for (u64 i = 0; i < count; ++i) if (i != command->row) names[kept++] = state->mutedNotices.v[i];
    Prog_SetList(&state->mutedArena, &state->mutedNotices, names, kept);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->mutedNotices);
    // The last one shown again closes it.
    if (!kept) state->mutedOpen = false;
}

function void Prog_OnNoticeCopy(Prog_State *state, const Prog_Command *command)
{
    for (u32 i = 0; i < state->noticeCount; ++i) {
        Prog_Notice *notice = &state->notices[i];
        if (notice->id != command->row) continue;
        if (command->kind == Prog_CommandKind_NoticeCopy) {
            String title = StrMake((const char *)notice->title, notice->titleLength), message = StrMake((const char *)notice->message, notice->messageLength);
            PlatformClipboardSetText(message.length ? StrFormat(&state->frameArena, "%S: %S", title, message) : title);
            break;
        }
        MemMove(&state->notices[i], &state->notices[i + 1], (state->noticeCount - i - 1) * sizeof(Prog_Notice));
        --state->noticeCount;
        break;
    }
}

function b32 Prog_HasMutedNotices(const Prog_State *state, Prog_CommandKind kind) { return state->mutedNotices.header.count != 0; }

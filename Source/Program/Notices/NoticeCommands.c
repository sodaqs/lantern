// What the commands of the notices do.

function void Prog_OnNoticeMute(Prog_State *state, const Prog_Command *command)
{
    // Its kind joins the muted ones, and every notice of that kind goes.
    String key = {0};
    for (u32 i = 0; i < state->notices.count; ++i) {
        if (state->notices.v[i].id == command->row) key = StrCopy(&state->frameArena, StrMake((const char *)state->notices.v[i].key, state->notices.v[i].keyLength));
    }
    if (!key.length) return;
    u64 count = state->muted.kinds.header.count;
    String *names = ArenaPushArray(&state->frameArena, count + 1, String);
    b32 known = false;
    for (u64 i = 0; i < count; ++i) known |= StrIsEqual(names[i] = state->muted.kinds.v[i], key);
    if (!known) names[count++] = key;
    Prog_SetList(&state->muted.arena, &state->muted.kinds, names, count);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->muted.kinds);
    for (u32 i = 0; i < state->notices.count;) {
        if (!StrIsEqual(StrMake((const char *)state->notices.v[i].key, state->notices.v[i].keyLength), key)) {
            ++i;
            continue;
        }
        Prog_DropNotice(state, state->notices.v[i].id);
    }
}

function void Prog_OnNoticesUnmuteAll(Prog_State *state, const Prog_Command *command)
{
    Prog_SetList(&state->muted.arena, &state->muted.kinds, NULL, 0);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->muted.kinds);
    state->muted.open = false;
}

function void Prog_OnMutedNoticesOpen(Prog_State *state, const Prog_Command *command) { state->muted.open = !state->muted.open && state->muted.kinds.header.count; }

function void Prog_OnNoticeUnmute(Prog_State *state, const Prog_Command *command)
{
    u64 count = state->muted.kinds.header.count;
    if (command->row >= count) return;
    String *names = ArenaPushArray(&state->frameArena, count, String);
    u64 kept = 0;
    for (u64 i = 0; i < count; ++i) if (i != command->row) names[kept++] = state->muted.kinds.v[i];
    Prog_SetList(&state->muted.arena, &state->muted.kinds, names, kept);
    Prog_SaveList(state, Prog_MutedNoticesFile, state->muted.kinds);
    // The last one shown again closes it.
    if (!kept) state->muted.open = false;
}

function void Prog_OnNoticeCopy(Prog_State *state, const Prog_Command *command)
{
    for (u32 i = 0; i < state->notices.count; ++i) {
        Prog_Notice *notice = &state->notices.v[i];
        if (notice->id != command->row) continue;
        if (command->kind == Prog_CommandKind_NoticeCopy) {
            String title = StrMake((const char *)notice->title, notice->titleLength), message = StrMake((const char *)notice->message, notice->messageLength);
            PlatformClipboardSetText(message.length ? StrFormat(&state->frameArena, "%S: %S", title, message) : title);
            break;
        }
        Prog_DropNotice(state, notice->id);
        break;
    }
}

function void Prog_OnNoticeDismiss(Prog_State *state, const Prog_Command *command)
{
    if (state->notices.count) Prog_DropNotice(state, state->notices.v[state->notices.count - 1].id);
}

function b32 Prog_HasNotices(const Prog_State *state, Prog_CommandKind kind) { return state->notices.count != 0; }
function b32 Prog_HasMutedNotices(const Prog_State *state, Prog_CommandKind kind) { return state->muted.kinds.header.count != 0; }

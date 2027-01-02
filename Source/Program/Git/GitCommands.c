// What the commands of Git do.

function void Prog_OnGitBranchesOpen(Prog_State *state, const Prog_Command *command) { Prog_ToggleBranches(state); }
function void Prog_OnGitPull(Prog_State *state, const Prog_Command *command) { Prog_GitPull(state); }

function void Prog_OnGitBranchSwitch(Prog_State *state, const Prog_Command *command)
{
    if (command->row >= state->git.branches.header.count) return;
    String branch = StrCopy(&state->frameArena, state->git.branches.v[command->row]);
    state->git.branchesOpen = false;
    if (StrIsEqual(branch, state->gitPanel.status.branch)) return;
    // With changes not committed it asks first, as they go along to the other branch.
    if (state->gitPanel.status.changes) Prog_AskLayout(state, Prog_LayoutAsk_SwitchBranch, branch);
    else Prog_SwitchBranch(state, branch);
}

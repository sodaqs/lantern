// The widgets that run commands: buttons, text boxes and what closes a popup, and the tips that say which command it is.

// Notes `block`, a button just added, as the one under the pointer when it is, for Prog_Tooltip.
function void Prog__NoteTooltipOf(Prog_State *state, const UI_Block *block, Prog_CommandKind kind, String label)
{
    if (!block || UI->hotKey != block->key || UI->activeKey) return;
    state->tooltip.key = block->key;
    state->tooltip.rect = block->rect;
    state->tooltip.kind = (u16)kind;
    state->tooltip.label = label;
    state->tooltip.detail = (String){0};
    state->tooltip.describes = false;
}

// The same for the block added last, with `label` for the command's own where there is one.
function void Prog_NoteTooltip(Prog_State *state, Prog_CommandKind kind, String label) { Prog__NoteTooltipOf(state, UI->parent->last, kind, label); }

// Gives the tip of `block`, when it is under the pointer, `words` over its command `kind`, a line each; with kind None only the words.
function void Prog_DescribeTooltipOf(Prog_State *state, const UI_Block *block, Prog_CommandKind kind, String words)
{
    Prog__NoteTooltipOf(state, block, kind, (String){0});
    if (!block || state->tooltip.key != block->key) return;
    state->tooltip.detail = words;
    state->tooltip.describes = true;
}

// The same for the button just added.
function void Prog_DescribeTooltip(Prog_State *state, Prog_CommandKind kind, String words) { Prog_DescribeTooltipOf(state, UI->parent->last, kind, words); }

// Has the tip of the button just added, which is inside a menu or the palette, show over them.
function void Prog_TooltipAbove(Prog_State *state)
{
    const UI_Block *button = UI->parent->last;
    if (button && state->tooltip.key == button->key) state->tooltip.above = true;
}

// The same as Prog_DescribeTooltip for such a button.
function void Prog_PopupTooltip(Prog_State *state, String words)
{
    Prog_DescribeTooltip(state, Prog_CommandKind_None, words);
    Prog_TooltipAbove(state);
}

// Puts `detail` over the command in the tip of the button just added, as the folder a history button goes to.
function void Prog_DetailTooltip(Prog_State *state, String detail)
{
    const UI_Block *button = UI->parent->last;
    if (button && state->tooltip.key == button->key) state->tooltip.detail = detail;
}

// Gives `block`, when it is under the pointer, a tip that shows what the folder `path` holds.
function void Prog_PathTooltip(Prog_State *state, const UI_Block *block, String path)
{
    if (UI->hotKey != block->key || UI->activeKey) return;
    state->tooltip.key = block->key;
    state->tooltip.rect = block->rect;
    state->tooltip.path = path;
}

// Forgets what was under the pointer in the last frame, for this one to find it again.
function void Prog_TooltipFrameBegin(Prog_State *state)
{
    state->tooltip.key = 0;
    state->tooltip.above = false;
    state->tooltip.path = (String){0};
}

// A toolbar's icon button, which runs `kind`.
function void Prog_ToolbarButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 enabled, const Prog_Metrics *m)
{
    UI_Interaction interaction = Prog_IconButton(identity, icon, Prog_CurrentTheme()->icon, enabled, m);
    if (enabled) Prog_NoteTooltip(state, kind, (String){0});
    if (interaction.hot) state->hotToolbarCommand = (u16)kind;
    if (interaction.clicked) Prog_QueueCommand(state, kind, 0, 0, interaction.clickOrder);
}

// Icon button inside a bottom pill; `on` shows a toggle that is set.
function void Prog_PillButton(Prog_State *state, String identity, String icon, Prog_CommandKind kind, b32 on, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Interaction interaction = Prog_IconButton(identity, icon, on ? theme->text : theme->icon, true, m);
    Prog_NoteTooltip(state, kind, (String){0});
    if (interaction.clicked) Prog_QueueCommand(state, kind, 0, 0, interaction.clickOrder);
}

// Clicks and drags in `block`, where the text of `edit` starts `x` in, become `kind` commands that move the caret.
function Prog_Command *Prog_EditMouse(Prog_State *state, UI_Block *block, const Prog_TextEdit *edit, f32 x, Prog_CommandKind kind, const Prog_Metrics *m)
{
    Prog_EditPress press = Prog_EditPressIn(block, edit, x, m);
    if (!press.here) return NULL;
    Prog_Command *command = Prog_QueueCommand(state, kind, press.at, press.count, press.order);
    command->mods = press.mods;
    return command;
}

// Covers the window under a popup, as Prog_Backdrop: a press outside the popup goes no further and runs `kind` on `value`, which is to close it.
// Returns that command, or NULL without a press.
function Prog_Command *Prog_CloseOutside(Prog_State *state, String identity, Prog_CommandKind kind, u64 value)
{
    UI_Interaction outside = Prog_Backdrop(UI_KeyFromStr(0, identity), 0);
    return outside.pressed ? Prog_QueueCommand(state, kind, value, 0, outside.pressOrder) : NULL;
}

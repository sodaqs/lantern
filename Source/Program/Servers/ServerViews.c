// The dialogs that connect to a server, edit it and ask, and the banner over a folder whose server is gone.

// Over a list whose server is not connected: why, when it is tried again, and a button that connects to it now.
function void Prog__ServerBanner(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_Server *server = Prog_ServerOf(state, state->directory.path);
    String name = Prog_ServerName(state, state->directory.path), text = {0}, button = Tr("Connect");
    b32 connecting = server && server->job, lost = server && server->lost;
    u64 now = UI->nowMicroseconds;
    if (connecting) {
        text = StrFormat(frame, lost ? TrF("Connecting to %S again...") : TrF("Connecting to %S..."), name);
    } else if (server && server->waiting) {
        text = StrFormat(frame, server->reply.need == P_ServerNeed_Trust ? TrF("%S is new here. Connect to check its key.")
                              : server->reply.need == P_ServerNeed_NewKey ? TrF("The key of %S has changed.") : TrF("%S asks you to log in."), name);
    } else if (server && server->retryAt) {
        u32 seconds = (u32)((server->retryAt - Min(now, server->retryAt) + 999999) / 1000000);
        text = lost ? StrFormat(frame, TrN(seconds, "Lost the connection to %S. Trying again in %u second", "Lost the connection to %S. Trying again in %u seconds"), name, seconds)
                    : StrFormat(frame, TrN(seconds, "Couldn't connect to %S. Trying again in %u second", "Couldn't connect to %S. Trying again in %u seconds"), name, seconds);
        button = Tr("Connect Now");
    } else {
        text = StrFormat(frame, TrF("Not connected to %S."), name);
    }
    R_Color tint = lost ? Prog__GitInk(Prog_GitMark_Modified) : theme->text;
    f32 tall = floorf(m->bar * 1.05f + 0.5f), margin = floorf(m->inset * 0.75f + 0.5f);
    UI_SetNextChildrenPadding((UI_Padding){ margin, 0, margin, floorf(m->gap * 0.75f + 0.5f) });
    UI_Block *slot = Prog__Box(UI_Flex(), UI_Pixels(tall + floorf(m->gap * 0.75f + 0.5f)), UI_Layout_Vertical, theme->background, 0);
    UI_Parent(slot) {
        UI_SetNextChildrenPadding((UI_Padding){ floorf(m->inset * 0.75f + 0.5f), 0, floorf(m->gap * 0.75f + 0.5f), 0 });
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextCornerRadius(m->radius * 2);
        UI_SetNextBorderThickness(m->stroke);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(tall));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextColors((UI_Colors){ .background = Prog__Fade(tint, 0.08f), .border = Prog__Fade(tint, 0.3f) });
        UI_Block *banner = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(frame, "ServerBanner/%" PRIu64, Prog__PanelId(state))), UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip);
        UI_Parent(banner) {
            const Prog_Icon *spinner = connecting ? Prog_SpinnerIcon(state, now) : NULL;
            f32 lead = (f32)state->iconSize + floorf(7.2f * m->scale + 0.5f);
            if (spinner) {
                UI_KeepAnimating();
                UI_SetNextPrefWidth(UI_Pixels(lead));
                UI_SetNextPrefHeight(UI_Pixels(tall));
                UI_SetNextTextAlignment((UI_Vec2){ 0, 0.5f });
                UI_SetNextImage(spinner->texture, spinner->uv, (UI_Vec2){ (f32)state->iconSize, (f32)state->iconSize }, theme->icon);
                UI_AddBlock(UI_Flag_DrawImage);
            } else {
                Prog__Icon(lost ? Icon_TriangleAlert : Icon_Server, lead, tall, lost ? tint : theme->icon, 0, m);
            }
            // Why it failed goes after what is shown for as long as it fits.
            String why = server && !connecting && !server->waiting && server->retryAt && !lost ? Prog_Tr(server->reply.error.message) : (String){0};
            if (why.length) text = StrFormat(frame, "%S. %S", text, why);
            // Cut to what its button leaves.
            f32 taken = floorf(m->inset * 0.75f + 0.5f) + floorf(m->gap * 0.75f + 0.5f) + lead;
            if (!connecting) taken += m->gap + MaxF32(R_TextWidth(m->font, button) + 2 * floorf(m->inset * 1.5f), m->line * 5);
            if (banner->rect.x1 > banner->rect.x0) text = Prog__Ellipsize(frame, m->font, text, MaxF32(0, banner->rect.x1 - banner->rect.x0 - taken));
            Prog__Label(text, UI_Flex(), tall, 0, theme->text, 0);
            if (!connecting) {
                Prog__Spacer(UI_Pixels(m->gap), UI_Pixels(tall));
                UI_Interaction connect = Prog__DialogButton(UI_KeyFromStr(0, StrFormat(frame, "ServerConnect/%" PRIu64, Prog__PanelId(state))), button, tint, Prog__Fade(tint, 0.1f), m);
                if (connect.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerConnectNow, 0, 0, connect.clickOrder);
            }
        }
    }
}

// The box of the dialog about a server for `index`, one of its fields: outlined, in the accent's color where the keyboard is.
function void Prog__ServerField(Prog_State *state, u32 index, String placeholder, UI_Size width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    b32 secret = index == Prog_ServerField_Password, wrong = state->serverWrong && state->serverWrong == index;
    const Prog_TextEdit *typed = &state->serverFields[index], *shown = secret ? Prog__SecretEdit(state, typed) : typed;
    f32 height = floorf(m->bar * 0.9f), inset = floorf(m->gap + 0.5f), textTop = floorf((height - m->line) * 0.5f + 0.5f);
    b32 here = state->serverField == index;
    UI_SetNextPrefWidth(width);
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextCornerRadius(m->radius * 2);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = wrong ? theme->danger : here ? theme->accent : theme->tabBorder });
    UI_Block *box = UI_AddBlockFromKey(UI_KeyFromStr(0, StrFormat(&state->frameArena, "ServerField/%u", index)),
                                       UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_LeftMouseClickable);
    // The press says where in the text; which box it was in goes with it.
    Prog_Command *press = Prog__EditMouse(state, box, shown, inset, Prog_CommandKind_ServerField, m);
    if (press) press->target = index + 1;
    UI_Parent(box) {
        if (!typed->length) {
            UI_SetNextFloatingOffset((UI_Vec2){ inset, textTop });
            UI_SetNextPrefHeight(UI_Pixels(m->line));
            UI_SetNextColors((UI_Colors){ .text = theme->textDim });
            UI_SetNextText(placeholder);
            UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
        }
        Prog__EditContents(shown, inset, textTop, here, m);
    }
}

// What a file's version is told apart by: its time and its size.
function String Prog__StampText(Arena *arena, P_FileStamp stamp)
{
    String size = Prog_FormatSize(arena, stamp.size);
    return stamp.modified ? StrFormat(arena, "%S, %S", P_FormatFileTime(arena, stamp.modified), size) : size;
}

// The questions about files opened from servers: whose version stays, where both changed, and whether to quit before what was saved is sent.
function void Prog__OpenedQuestion(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    if (Prog_QuitShows(state)) {
        const Prog_OpenedFile *first = NULL;
        u32 count = Prog_OpenedUnsent(state, &first);
        if (!first) return;
        String name = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(first->path), m->line * 14), server = Prog_ServerName(state, first->path);
        String title = count == 1 ? StrFormat(frame, TrF("\"%S\" is not on %S yet"), name, server) : StrFormat(frame, TrN(count, "%u file is not on its server yet", "%u files are not on their servers yet"), count);
        String detail = first->job ? Tr("It is being uploaded. Lantern quits once it is there.") : first->waits ? Tr("It is uploaded once the connection to it is back.") : Tr("What was saved in it last is only on this computer.");
        Prog__Answer answer = Prog__Question(S("QuitAsk"), Icon_TriangleAlert, title, &detail, count == 1, Tr("Quitting now loses what was saved."), (String){0}, (String){0}, Tr("Quit Anyway"), theme->danger, m);
        if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_QuitAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
        return;
    }
    const Prog_OpenedFile *file = Prog_OpenedAsked(state);
    if (!file) return;
    String name = Prog__EllipsizeMiddle(frame, m->font, Prog__FolderName(file->path), m->line * 14);
    String details[] = { StrFormat(frame, TrF("On %S: %S"), Prog_ServerName(state, file->path), Prog__StampText(frame, file->theirs)),
                         StrFormat(frame, TrF("Yours: %S"), Prog__StampText(frame, file->seen)) };
    Prog__Answer answer = Prog__Question(S("OpenedAsk"), Icon_TriangleAlert, StrFormat(frame, TrF("\"%S\" changed on the server"), name), details, CArrayCount(details),
                                         Tr("Someone saved it after you opened it."), (String){0}, Tr("Save Beside"), Tr("Replace"), Prog__GitInk(Prog_GitMark_Modified), m);
    if (answer.answered) Prog_QueueCommand(state, Prog_CommandKind_OpenedAnswer, answer.confirmed ? 1 : answer.other ? 2 : 0, 0, answer.order);
}

// A host of ~/.ssh/config under the dialog that connects: a click connects to it, as it says the rest itself.
function void Prog__SshHostRow(Prog_State *state, u32 index, b32 picked, f32 width, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    const Prog_SshHost *host = &state->sshHosts.v[index];
    UI_Key key = UI_KeyFromStr(0, StrFormat(frame, "SshHost/%S", host->name));
    b32 hot = UI->hotKey == key && !picked;
    f32 pad = m->gap, icon = (f32)state->iconSize + m->gap;
    R_Color washed = theme->selection;
    washed.a *= theme->hoverAmount.r;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(m->row));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_SetNextChildrenPadding((UI_Padding){ pad, 0, pad, 0 });
    UI_SetNextCornerRadius(Prog__ButtonRadius(m));
    UI_SetNextColors((UI_Colors){ .background = picked ? theme->selection : washed });
    UI_Block *row = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_Clip | (picked || hot ? UI_Flag_DrawBackground : 0));
    UI_Interaction interaction = UI_InteractionFromBlock(row);
    if (interaction.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerHost, index, 0, interaction.clickOrder);
    UI_Parent(row) {
        Prog__Icon(Icon_Server, icon, m->row, picked ? theme->text : theme->icon, 0, m);
        String detail = StrFormat(frame, "%S%s%S", host->user, host->user.length ? "@" : "", host->host.length ? host->host : host->name);
        if (host->port && host->port != 22) detail = StrFormat(frame, "%S:%u", detail, host->port);
        // The address gives way to the name where both do not fit.
        f32 most = width - 2 * pad - icon, named = MinF32(R_TextWidth(m->font, host->name), most);
        Prog__Label(Prog__Ellipsize(frame, m->font, host->name, named), UI_Flex(), m->row, 0, theme->text, 0);
        if (!StrIsEqual(detail, host->name)) Prog__Label(Prog__EllipsizeMiddle(frame, m->font, detail, MaxF32(0, most - named - m->inset)), UI_TextContent(), m->row, 0, picked ? Prog__Fade(theme->text, 0.7f) : theme->textDim, 1);
    }
}

// The dialog about a server: which one to connect to, whether to trust one seen for the first time or whose key changed, its password, that it
// takes only a key, and what the list keeps of it.
function void Prog__ServerDialog(Prog_State *state, const Prog_Metrics *m)
{
    u32 ask = state->serverAsk;
    b32 connect = ask == Prog_ServerAsk_Connect, edit = ask == Prog_ServerAsk_Edit;
    const Prog_Server *server = ask && !connect ? Prog_ServerOf(state, state->serverAsked) : NULL;
    if (!server && !connect) return;
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    if (ask == Prog_ServerAsk_Trust || ask == Prog_ServerAsk_NewKey || ask == Prog_ServerAsk_Key) {
        const P_ServerReply *reply = &server->reply;
        String details[4] = {0}, title = {0}, note = {0};
        u32 count = 0;
        if (ask == Prog_ServerAsk_Trust) {
            title = StrFormat(frame, TrF("Trust the server %S?"), server->name);
            details[count++] = Tr("This is the first connection to it. Compare its key with the one its owner gave you:");
            details[count++] = reply->fingerprint;
        } else if (ask == Prog_ServerAsk_NewKey) {
            title = StrFormat(frame, TrF("The key of %S has changed"), server->name);
            details[count++] = Tr("The server may have been set up anew, or another computer may be answering in its place.");
            if (reply->known.length) details[count++] = StrFormat(frame, TrF("Before: %S"), reply->known);
            details[count++] = StrFormat(frame, TrF("Now: %S"), reply->fingerprint);
            note = Tr("Connect only if you know why.");
        } else {
            title = StrFormat(frame, TrF("%S lets in only with a key"), server->name);
            details[count++] = Tr("None of the keys on this computer was accepted. Choose the file of the one the server knows.");
        }
        R_Color tint = ask == Prog_ServerAsk_NewKey ? theme->danger : theme->accent;
        Prog__Answer answer = Prog__Question(S("ServerAsk"), ask == Prog_ServerAsk_NewKey ? Icon_TriangleAlert : ask == Prog_ServerAsk_Key ? Icon_LockKeyhole : Icon_Server, title, details, count, note,
                                             ask == Prog_ServerAsk_NewKey ? Tr("Don't Connect") : (String){0}, (String){0},
                                             ask == Prog_ServerAsk_Trust ? Tr("Trust") : ask == Prog_ServerAsk_NewKey ? Tr("Trust the New Key") : Tr("Choose Key File..."), tint, m);
        if (!answer.answered) return;
        if (answer.confirmed && ask == Prog_ServerAsk_Key) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, answer.order);
        else Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, answer.confirmed ? 1 : 0, 0, answer.order);
        return;
    }
    // The boxes that take text, grown into place as the questions are.
    R_Rect view = UI->root->rect;
    UI_Key panelKey = UI_KeyFromStr(0, edit ? S("ServerEdit") : connect ? S("ServerConnect") : S("ServerPassword")), revealKey = UI_KeyFromStr(panelKey, S("Reveal"));
    f32 opacity = Prog__FadeIn(UI_KeyFromStr(revealKey, S("Fade"))), grow = Prog__PopupGrow(revealKey);
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = { 0, 0, 0, (theme->background.a < 1 ? 0 : 0.35f) * opacity } });
    // A press beside it leaves it open, as what was typed would be lost.
    UI_InteractionFromBlock(UI_AddBlockFromKey(UI_KeyFromStr(panelKey, S("Catcher")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_MouseClickable | UI_Flag_TakesWheel));
    String title = edit ? Tr("Edit Server") : Tr("Connect to Server"), asks = Tr("Type the server's password...");
    if (server && !edit) {
        const P_ServerReply *reply = &server->reply;
        String who = {0};
        b32 plain = Prog_AsksPassword(reply->question, &who) || !reply->question.length;
        title = plain ? StrFormat(frame, TrF("Password for %S"), who.length ? who : Prog_ServerShown(server->root)) : Prog__TrimSpaces(reply->question);
        if (!plain) asks = (String){0};
    }
    // A label before each box, but for a password alone, which the title names; the port shares the address's line.
    const String names[Prog_ServerField_Count] = { Tr("Name"), Tr("Address"), Tr("Port"), Tr("User"), Tr("Password"), Tr("Key File") };
    const String hints[Prog_ServerField_Count] = { server ? Prog_ServerShown(server->root) : (String){0}, NoTr("example.com"), NoTr("22"), Tr("for example, root"),
                                                   connect ? Tr("not needed with a key") : asks, Tr("found by itself") };
    b32 trying = server && !edit && server->job, remembers = !edit && P_ServerRemembers(), keys = !edit && P_ServerTakesKeys();
    u32 fields[Prog_ServerField_Count], count = Prog_ServerFields(state, fields), rows = 0;
    f32 label = 0, field = floorf(m->bar * 0.9f), gap = m->gap;
    for (u32 i = 0; i < count; ++i) {
        if (fields[i] == Prog_ServerField_Port) continue;
        ++rows;
        if (count > 1) label = MaxF32(label, floorf(R_TextWidth(m->font, names[fields[i]]) + m->inset * 1.5f));
    }
    // As wide as its buttons need, in any language.
    String cancels = Tr("Cancel"), confirms = edit ? Tr("Save") : trying ? Tr("Connecting...") : Tr("Connect"), key = Tr("Choose Key File...");
    f32 least = Prog__DialogButtonWidth(cancels, m) + MaxF32(Prog__DialogButtonWidth(Tr("Connect"), m), Prog__DialogButtonWidth(confirms, m)) + gap + 2 * m->inset;
    if (keys) least += R_TextWidth(m->font, key) + gap + m->inset;
    f32 width = floorf(MinF32(MaxF32(m->line * (label > 0 ? 29.0f : 24.0f), least), view.x1 - view.x0 - 2 * m->inset)), inner = width - 2 * m->inset;
    // What is wrong with what was typed, or why the server could not be reached.
    String wrong = state->serverError.length ? Prog_Tr(state->serverError) : (String){0}, said[2];
    if (state->serverWrong == Prog_ServerField_Address) wrong = edit ? Tr("This is not a server's address, or it is in the list already.") : Tr("This is not a server's address.");
    if (state->serverWrong == Prog_ServerField_Port) wrong = Tr("A port is a number from 1 to 65535.");
    if (state->serverWrong == Prog_ServerField_User) wrong = Tr("This is not a user's name.");
    if (state->serverWrong == Prog_ServerField_Password) wrong = Tr("The server did not accept that password.");
    u32 saidCount = wrong.length ? Prog__WrapLines(frame, m->font, wrong, inner, inner, said, CArrayCount(said)) : 0;
    f32 noted = saidCount ? floorf((f32)saidCount * m->line + gap) : 0;
    // The hosts of ~/.ssh/config that what is typed as the address could be, under the buttons, which stay where they are as those change.
    u32 hosts[Prog_ShownSshHosts], offered = connect ? Prog_SshMatches(state, hosts, Prog_ShownSshHosts) : 0, shown = Min(offered, (u32)Prog_ShownSshHosts);
    f32 list = shown ? floorf(m->separator + m->inset + m->row * (f32)(shown + 1)) : 0;
    f32 height = floorf(m->row + floorf(gap * 0.5f) + (f32)rows * (field + gap) - gap + (remembers ? m->row : 0) + noted + gap + m->bar + 2 * m->inset + list);
    f32 shownWidth = floorf(width * grow), shownHeight = floorf(height * grow), radius = m->radius * 2;
    // Its top stays where it is as what is wrong and the hosts come and go.
    f32 room = view.y1 - view.y0, top = MaxF32(0, MinF32((room - (height - list - noted)) * 0.4f, room - height - m->inset));
    UI_Vec2 at = { floorf((view.x1 - view.x0 - shownWidth) * 0.5f), floorf(top + (height - shownHeight) * 0.5f) };
    Prog__DropShadow(at.x, at.y, shownWidth, shownHeight, radius, opacity, m);
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFloatingOffset((UI_Vec2){ at.x - floorf((width - shownWidth) * 0.5f), at.y - floorf((height - shownHeight) * 0.5f) });
    UI_SetNextScale(grow);
    UI_SetNextOpacity(opacity);
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ m->inset, m->inset, m->inset, m->inset });
    UI_SetNextCornerRadius(radius);
    UI_SetNextBorderThickness(m->stroke);
    UI_SetNextBlur(Prog__FloatingBlur(m));
    UI_SetNextColors((UI_Colors){ .background = theme->menu, .border = theme->hover });
    UI_Block *panel = UI_AddBlockFromKey(panelKey, UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder | UI_Flag_Clip | UI_Flag_MouseClickable);
    UI_Parent(panel) {
        Prog__Label(Prog__Ellipsize(frame, m->font, title, inner), UI_Flex(), m->row, 0, theme->text, 0);
        Prog__Spacer(UI_Flex(), UI_Pixels(floorf(gap * 0.5f)));
        for (u32 i = 0, row = 0; i < count; ++i) {
            u32 index = fields[i];
            if (index == Prog_ServerField_Port) continue;
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *line = Prog__Box(UI_Flex(), UI_Pixels(field), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(line) {
                if (label > 0) Prog__Label(names[index], UI_Pixels(label), field, 0, theme->textDim, 0);
                Prog__ServerField(state, index, hints[index], UI_Flex(), m);
                if (index == Prog_ServerField_Address) {
                    Prog__Spacer(UI_Pixels(m->inset), UI_Pixels(field));
                    Prog__Label(names[Prog_ServerField_Port], UI_TextContent(), field, 0, theme->textDim, 0);
                    Prog__Spacer(UI_Pixels(gap), UI_Pixels(field));
                    Prog__ServerField(state, Prog_ServerField_Port, hints[Prog_ServerField_Port], UI_Pixels(floorf(R_TextWidth(m->font, S("65535")) + 2.5f * gap + 2 * m->stroke)), m);
                }
                if (index == Prog_ServerField_Key) {
                    Prog__Spacer(UI_Pixels(floorf(gap * 0.75f)), UI_Pixels(field));
                    UI_Interaction pick = Prog__TextButton(S("ServerPickKey"), Icon_FolderFilled, m->icons, UI_Pixels(field), field, 0, theme->icon, theme->text, theme->iconDisabled, true, m);
                    if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, pick.clickOrder);
                    Prog__PopupTooltip(state, key);
                }
            }
            if (++row < rows) Prog__Spacer(UI_Flex(), UI_Pixels(gap));
        }
        if (remembers) {
            f32 box = floorf(12.8f * m->scale + 0.5f);
            UI_SetNextPrefWidth(UI_Flex());
            UI_SetNextPrefHeight(UI_Pixels(m->row));
            UI_SetNextChildrenLayout(UI_Layout_Horizontal);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_SetNextChildrenPadding((UI_Padding){ label, 0, 0, 0 });
            UI_Block *line = UI_AddBlockFromKey(UI_KeyFromStr(0, S("ServerRemember")), UI_Flag_LeftMouseClickable);
            UI_Interaction toggle = UI_InteractionFromBlock(line);
            if (toggle.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerRemember, 0, 0, toggle.clickOrder);
            UI_Parent(line) {
                b32 on = state->serverRemember;
                UI_SetNextPrefWidth(UI_Pixels(box));
                UI_SetNextPrefHeight(UI_Pixels(box));
                UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
                UI_SetNextCornerRadius(floorf(3.2f * m->scale + 0.5f));
                UI_SetNextBorderThickness(m->stroke);
                UI_SetNextFont(m->iconsSmall);
                UI_SetNextColors((UI_Colors){ .background = theme->accent, .border = on ? theme->accent : theme->textDim, .text = Prog__OnAccent() });
                UI_SetNextText(Icon_Check);
                UI_AddBlock(UI_Flag_DrawBorder | (on ? UI_Flag_DrawBackground | UI_Flag_DrawText : 0));
                Prog__Label(Tr("Remember in Windows"), UI_Flex(), m->row, gap, theme->text, 0);
            }
        }
        if (saidCount) Prog__Spacer(UI_Flex(), UI_Pixels(gap));
        for (u32 i = 0; i < saidCount; ++i) Prog__Label(said[i], UI_Flex(), m->line, 0, theme->danger, 0);
        Prog__Spacer(UI_Flex(), UI_Flex());
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_Block *buttons = Prog__Box(UI_Flex(), UI_Pixels(m->bar), UI_Layout_Horizontal, (R_Color){0}, 0);
        UI_Parent(buttons) {
            if (keys) {
                UI_Interaction pick = Prog__TextButton(S("ServerKeyLink"), key, NULL, UI_TextContent(), field, floorf(gap * 0.5f), theme->textMatch, theme->textMatch, theme->textDim, !trying, m);
                if (pick.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerPickKey, 0, 0, pick.clickOrder);
            }
            Prog__Spacer(UI_Flex(), UI_Pixels(m->bar));
            UI_Interaction cancel = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Cancel")), cancels, theme->text, Prog__Fade(theme->text, 0.08f), m);
            Prog__Spacer(UI_Pixels(gap), UI_Pixels(m->bar));
            b32 ready = edit || (!trying && state->serverFields[connect ? Prog_ServerField_Address : Prog_ServerField_Password].length);
            R_Color tint = ready ? theme->accent : theme->textDim;
            UI_Interaction confirm = Prog__DialogButton(UI_KeyFromStr(panelKey, S("Confirm")), confirms, tint, Prog__Fade(tint, 0.16f), m);
            if (cancel.clicked) Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 0, 0, cancel.clickOrder);
            if (confirm.clicked && ready) Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 1, 0, confirm.clickOrder);
        }
        if (shown) {
            Prog__Spacer(UI_Flex(), UI_Pixels(m->inset));
            Prog__Box(UI_Flex(), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
            UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
            UI_Block *heading = Prog__Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
            UI_Parent(heading) {
                UI_SetNextFont(m->detail);
                Prog__Label(Tr("From ~/.ssh/config"), UI_Flex(), m->row, 0, theme->textDim, 0);
                UI_SetNextFont(m->detail);
                if (offered > shown) Prog__Label(StrFormat(frame, TrF("and %u more"), offered - shown), UI_TextContent(), m->row, 0, theme->textDim, 1);
            }
            for (u32 i = 0; i < shown; ++i) Prog__SshHostRow(state, hosts[i], state->serverPick == i + 1, inner, m);
        }
    }
}

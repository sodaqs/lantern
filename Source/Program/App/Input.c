// Which part of the window a key or a click goes to.

function void Prog_HandleInput(Prog_State *state, PlatformEventList events)
{
    Prog_HoldGlobalKeys(state);
    // The control channel listens while the settings turn it on, in the main window, as the agents' server asks the settings folder's.
    // One another window held is tried again every few seconds, for when that one closes.
    b32 wanted = state->options.mcp && !state->window.separateWindow && state->configDirectory.length;
    if (wanted && !state->window.mcpWanted && PlatformNowMicroseconds() >= state->window.mcpRetryAt) {
        state->window.mcpWanted = PlatformControlListen(state->configDirectory);
        if (!state->window.mcpWanted) state->window.mcpRetryAt = PlatformNowMicroseconds() + Millions(5), Prog_WakeAt(state, state->window.mcpRetryAt);
    } else if (!wanted && state->window.mcpWanted) {
        state->window.mcpWanted = false;
        PlatformControlStop();
    }
    u64 order = 0;
    for (PlatformEvent *event = events.first; event; event = event->next) {
        ++order;
        if (event->kind == PlatformEventKind_DrivesChanged) state->sidebar.drivesChanged = true;
        // The settings take the system's new mode, and with it its scheme.
        if (event->kind == PlatformEventKind_ColorsChanged && state->options.systemScheme) Prog_ReloadSettingsFile(state);
        if (event->kind == PlatformEventKind_OpenPaths) Prog_OpenPaths(state, event->text);
        // A request on the control channel is answered at once, from what the window shows now.
        if (event->kind == PlatformEventKind_ControlRequest) {
            Scratch scratch = GetScratch();
            PlatformControlReply(event->id, Prog_ControlAnswer(state, scratch.arena, event->text));
            ReleaseScratch(scratch);
        }
        if (event->kind == PlatformEventKind_TabHover) {
            state->browser.foreignDrag = event->focused;
            state->browser.foreignPoint = (UI_Vec2){ event->x, event->y };
        }
        // A key that ran a command does not also type its character, such as Shift+F's F or Space's space.
        if (event->kind == PlatformEventKind_Text && state->swallowText) {
            state->swallowText = false;
            continue;
        }
        if (event->kind == PlatformEventKind_KeyDown) state->swallowText = false;
        // A press anywhere but on the inspector's text drops what is selected in it, and gives Select All back to the files.
        // A press on the find box keeps the match it is on, which its buttons step from.
        b32 onFind = state->preview.finding && UI_Contains(state->preview.filterRect, (UI_Vec2){ event->x, event->y });
        if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->preview.textRect, (UI_Vec2){ event->x, event->y }) && !onFind) {
            state->preview.anchor = state->preview.caret;
            state->preview.textFocus = false;
        }
        // A press in another panel's inspector gives that panel the keyboard, as one in its list does.
        u32 inspected = Prog_InspectorAt(state, event->x, event->y);
        if (event->kind == PlatformEventKind_MouseDown && inspected != UINT32_MAX) {
            u64 active = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
            if (active != state->panels[inspected].id) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, order)->panel = state->panels[inspected].id;
        }
        // A chip being rebound takes the next key with its modifiers, which run nothing; Escape stops it, and stops the delete question.
        if ((state->settings.hotkeyKind || state->settings.hotkeyAsking) && event->kind == PlatformEventKind_KeyDown) {
            b32 modifier = event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
            if (event->key == Key_Escape) {
                Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, order);
            } else if (!modifier && !state->settings.hotkeyAsking && !event->isRepeat && Prog_KeyBinds((Prog_CommandKind)state->settings.hotkeyKind, event->mods)) {
                Prog_Command *bind = Prog_QueueCommand(state, Prog_CommandKind_HotkeyBind, state->settings.hotkeyKind, 0, order);
                bind->target = state->settings.hotkeySlot;
                bind->pressCount = event->key;
                bind->mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
                // Only one key binds, however many come in this batch.
                state->settings.hotkeyKind = Prog_CommandKind_None;
            }
            if (!modifier) state->swallowText = true;
            continue;
        }
        // A right click outside the open menu closes it before what it is on opens its own, or anywhere without one of its own.
        if (state->menu.open && event->kind == PlatformEventKind_MouseDown && event->button == MouseButton_Right) {
            b32 inside = false;
            for (u32 i = 0; i < CArrayCount(state->menu.rects); ++i) inside |= UI_Contains(state->menu.rects[i], (UI_Vec2){ event->x, event->y });
            if (!inside) Prog_CloseMenu(state);
        }
        if (state->browser.tabDrag && event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) {
            state->browser.tabDrag = false;
            state->browser.tabDragCancelled = true;
            continue;
        }
        // Lantern Setup takes the keyboard while it shows, and Escape goes back to the panels.
        if (state->setup.open && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_SetupBack, 0, 0, order);
            continue;
        }
        // The muted notices' dropdown closes with Escape, and keeps the rest of the keyboard from Options while open.
        if (state->muted.open && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->muted.open = false;
            continue;
        }
        // The schemes' dropdown takes the keyboard: Up and Down move its highlight, Enter shows that scheme and Escape closes it.
        if (state->settings.schemesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 count = 0;
            Prog_OptionChoices(state, (Prog_Option)(state->settings.schemesOpen - 1), &state->frameArena, &count);
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->settings.schemesOpen = 0;
            else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_SchemesPick, state->settings.schemesHighlight, 0, order);
            // Up and Down go by the order shown; Prog_ChoiceAt is its own inverse.
            else if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Up || event->key == Key_Down) && count) {
                Prog_Option option = (Prog_Option)(state->settings.schemesOpen - 1);
                u32 place = Prog_ChoiceAt(option, state->settings.schemesHighlight);
                state->settings.schemesHighlight = Prog_ChoiceAt(option, (place + (event->key == Key_Up ? count - 1 : 1)) % count);
            }
            continue;
        }
        // A color group's hex box being typed in takes hex digits, six at most; Enter or a press anywhere sets the color, and Escape leaves it.
        if (state->settings.hexOption && !state->settings.open) state->settings.hexOption = 0;
        if (state->settings.hexOption && event->kind == PlatformEventKind_MouseDown) Prog_EndHexEdit(state, true);
        if (state->settings.hexOption && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            Prog_TextEdit *hex = &state->settings.hexEdit;
            if (event->kind == PlatformEventKind_Text) {
                rune c = event->codepoint;
                u32 selected = hex->cursor > hex->anchor ? hex->cursor - hex->anchor : hex->anchor - hex->cursor;
                b32 digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
                if (digit && hex->length - selected < 6) Prog_EditInsert(hex, c >= 'a' ? c - 32 : c);
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndHexEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else {
                Prog_EditKey(state, hex, event);
            }
            continue;
        }
        // A tag of the inspector's audio file being typed in takes the keyboard; Enter or a press anywhere saves it, Escape leaves it, and Tab
        // saves it and goes on to the next tag, Shift+Tab to the one before. It ends as another item shows.
        // An item read again after a save has no path for a moment, which keeps it typing.
        if (state->inspector.tagField && state->preview.path.length && !StrIsEqual(state->preview.path, StrMake((const char *)state->inspector.tagPath, state->inspector.tagPathLength))) state->inspector.tagField = 0;
        if (state->inspector.tagField && event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->inspector.tagFieldRect, (UI_Vec2){ event->x, event->y })) Prog_EndTagEdit(state, true);
        if (state->inspector.tagField && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                if (event->codepoint >= ' ' && event->codepoint != 0x7F) Prog_EditInsert(&state->inspector.tagEdit, event->codepoint);
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndTagEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else if (event->key == Key_Tab) {
                // Within the file's tags or the shared ones; the folder's field has no next.
                // The shared ones leave out the title and the track, which are not shown.
                u32 field = state->inspector.tagField, first = field >= Prog_TagFieldBulk ? Prog_TagFieldBulk : 1, next = field;
                // Nor those too long to edit, all of which leave nothing to go on to.
                u32 tries = 0;
                do next = first + (next - first + ((event->mods & KeyMod_Shift) ? Prog_AudioTagCount - 1 : 1)) % Prog_AudioTagCount;
                while (++tries < Prog_AudioTagCount && (Prog_TagFieldLocked(state, next) ||
                       (first == Prog_TagFieldBulk && (StrIsEqual(Prog_AudioTagKeys[next - first], S("title")) || StrIsEqual(Prog_AudioTagKeys[next - first], S("track"))))));
                if (tries >= Prog_AudioTagCount) next = field;
                Prog_EndTagEdit(state, true);
                if (field != Prog_TagFieldFolder && next != field) Prog_QueueCommand(state, Prog_CommandKind_InspectorTagEdit, next - 1, 0, order);
                state->swallowText = true;
            } else {
                Prog_EditKey(state, &state->inspector.tagEdit, event);
            }
            continue;
        }
        // The menu editor takes the keyboard: Enter and Escape close it.
        if (state->menu.editing && (event->kind == PlatformEventKind_KeyDown || event->kind == PlatformEventKind_Text)) {
            if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Escape || event->key == Key_Enter)) {
                Prog_QueueCommand(state, Prog_CommandKind_MenuEditClose, 0, 0, order);
                state->swallowText = true;
            }
            continue;
        }
        // A slider being typed in takes the keyboard; Enter or a press anywhere sets it to what was typed, worked out, and Escape leaves it.
        // Enter on what does not read keeps it typing, outlined; a press elsewhere then leaves it.
        if (state->settings.sliderOption && !state->settings.open) Prog_EndSliderEdit(state, false);
        if (state->settings.sliderOption && event->kind == PlatformEventKind_MouseDown && !Prog_EndSliderEdit(state, true)) Prog_EndSliderEdit(state, false);
        if (state->settings.sliderOption && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            Prog_TextEdit *typed = &state->settings.sliderEdit;
            if (event->kind == PlatformEventKind_Text) {
                if (typed->length < 64) Prog_EditInsert(typed, event->codepoint);
                state->settings.sliderInvalid = false;
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndSliderEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else {
                u32 version = typed->version;
                Prog_EditKey(state, typed, event);
                if (typed->version != version) state->settings.sliderInvalid = false;
            }
            continue;
        }
        // The branches' dropdown takes the keyboard: typing finds a branch, Up and Down move the highlight, Enter switches to it, and Escape
        // clears what was typed, then closes it.
        if (state->git.branchesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 *found = ArenaPushArray(&state->frameArena, state->git.branches.header.count + 1, u32);
            u32 count = Prog_BranchMatches(state, found);
            if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->git.branchesSearch, event->codepoint);
                state->git.branchesHighlight = 0;
            } else if (event->key == Key_Escape) {
                if (state->git.branchesSearch.length) state->git.branchesSearch = (Prog_TextEdit){0};
                else state->git.branchesOpen = false;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (state->git.branchesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, found[state->git.branchesHighlight], 0, order);
            } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
                state->git.branchesHighlight = (state->git.branchesHighlight + (event->key == Key_Up ? count - 1 : 1)) % count;
            } else if (Prog_EditKey(state, &state->git.branchesSearch, event)) {
                state->git.branchesHighlight = 0;
            }
            continue;
        }
        // The color picker takes the keyboard: a number box being typed in takes digits, or the hex box hex digits, and changes the color as
        // they come; Tab goes to the next box, and Enter or Escape stop typing. Otherwise Enter keeps the color and Escape puts it back.
        if (state->settings.colorPicking && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (state->settings.pickerField) {
                b32 hex = state->settings.pickerField == 7;
                if (event->kind == PlatformEventKind_Text) {
                    rune c = event->codepoint;
                    b32 digit = (c >= '0' && c <= '9') || (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
                    u32 selected = state->settings.pickerEdit.cursor > state->settings.pickerEdit.anchor ? state->settings.pickerEdit.cursor - state->settings.pickerEdit.anchor : state->settings.pickerEdit.anchor - state->settings.pickerEdit.cursor;
                    if (digit && state->settings.pickerEdit.length - selected < (hex ? 6u : 3u)) {
                        Prog_EditInsert(&state->settings.pickerEdit, hex && c >= 'a' ? c - 32 : c);
                        Prog_PickerTyped(state);
                    }
                } else if (event->key == Key_Tab) {
                    Prog_QueueCommand(state, Prog_CommandKind_ColorPickerEdit, (u64)(state->settings.pickerField % 7 + 1), 0, order);
                } else if (event->key == Key_Escape || event->key == Key_Enter) {
                    state->settings.pickerField = 0;
                    state->swallowText = true;
                } else if (Prog_EditKey(state, &state->settings.pickerEdit, event)) {
                    Prog_PickerTyped(state);
                }
                continue;
            }
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerCancel, 0, 0, order);
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_ColorPickerClose, 0, 0, order);
            continue;
        }
        // The questions about files opened from servers take it too, and only their buttons go ahead.
        if ((Prog_QuitShows(state) || Prog_OpenedAsked(state)) && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape && !event->isRepeat) {
                Prog_QueueCommand(state, Prog_QuitShows(state) ? Prog_CommandKind_QuitAnswer : Prog_CommandKind_OpenedAnswer, 0, 0, order);
            }
            continue;
        }
        // What the layouts ask takes the keyboard, Enter going ahead and Escape not; the Save Layout box takes typing, with Enter saving and
        // Escape closing it.
        if (state->browser.layoutAsk && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 1, 0, order);
            else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 0, 0, order);
            continue;
        }
        // The dialog about a server takes the keyboard: typing goes into its box, Tab to the next one, Up and Down choose one of the hosts it
        // offers, Enter goes ahead and Escape does not. A server whose key changed is only trusted with its button.
        if (state->servers.ask && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 fields[Prog_ServerField_Count], hosts[Prog_ShownSshHosts], offered = 0;
            b32 typed = Prog_ServerFields(state, fields) != 0, secret = state->servers.field == Prog_ServerField_Password;
            b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
            if (state->servers.ask == Prog_ServerAsk_Connect) offered = Min(Prog_SshMatches(state, hosts, Prog_ShownSshHosts), (u32)Prog_ShownSshHosts);
            state->servers.pick = Min(state->servers.pick, offered);
            Prog_TextEdit *field = &state->servers.fields[Min(state->servers.field, (u32)Prog_ServerField_Count - 1)];
            u32 version = field->version;
            if (event->kind == PlatformEventKind_Text) {
                // A port has digits only.
                b32 fits = event->codepoint != '\t' && (state->servers.field != Prog_ServerField_Port || (event->codepoint >= '0' && event->codepoint <= '9'));
                if (typed && fits) Prog_EditInsert(field, event->codepoint);
            } else if (event->key == Key_Escape) {
                Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 0, 0, order);
            } else if (event->key == Key_Enter) {
                if (event->isRepeat) continue;
                if (state->servers.pick) Prog_QueueCommand(state, Prog_CommandKind_ServerHost, hosts[state->servers.pick - 1], 0, order);
                else Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, state->servers.ask != Prog_ServerAsk_NewKey, 0, order);
            } else if (event->key == Key_Tab) {
                Prog_ServerFieldStep(state, (event->mods & KeyMod_Shift) ? -1 : 1);
            } else if (offered && (event->key == Key_Down || event->key == Key_Up)) {
                state->servers.pick = (state->servers.pick + (event->key == Key_Down ? 1 : offered)) % (offered + 1);
            } else if (typed && !(secret && copies)) {
                Prog_EditKey(state, field, event);
                // An address pasted whole goes into the boxes it has the parts for.
                const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
                if (hotkey && hotkey->command == Prog_CommandKind_TextPaste && state->servers.field == Prog_ServerField_Address) Prog_ServerSpread(state);
            }
            if (typed && field->version != version) state->servers.wrong = 0, state->servers.pick = 0;
            continue;
        }
        // The archive password box takes typing, Enter trying the password and Escape dismissing the box; what is typed is not copied out.
        if (state->files.passwordArchive.length && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
            if (event->kind == PlatformEventKind_Text) Prog_EditInsert(&state->files.password, event->codepoint);
            else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, order);
            else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, order);
            else if (!copies) Prog_EditKey(state, &state->files.password, event);
            continue;
        }
        if (state->browser.layoutSaving && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) Prog_EditInsert(&state->browser.layoutName, event->codepoint);
            else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, order);
            else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, order);
            else Prog_EditKey(state, &state->browser.layoutName, event);
            continue;
        }
        // The palette takes the keyboard: typing finds commands, Up and Down pick one, Enter runs it and Escape closes.
        if (state->palette.open) {
            Prog_PaletteInput(state, event, order);
            continue;
        }
        // The Settings screen takes the keyboard while it shows, and the wheel over its page. Typing goes into its search box, which Ctrl+F or /
        // also starts; Up and Down go through what it finds, Enter goes to one, and Escape clears the box, then leaves it, then closes the screen.
        // Ctrl+Tab and Ctrl+Shift+Tab go through its tabs, Page Up, Page Down, Home and End scroll it, Backspace sets the option under the
        // pointer back to its default, and the window's own hotkeys work, as the palette's, the sidebar's and the screen's own.
        if (state->settings.open) {
            UI_Vec2 at = { event->x, event->y };
            if (event->kind == PlatformEventKind_MouseDown && state->settings.typing && !UI_Contains(state->settings.searchRect, at)) state->settings.typing = false;
            f32 page = MaxF32(0, state->settings.pageRect.y1 - state->settings.pageRect.y0), notch = floorf(120.0f * (state->icons.scale > 0 ? state->icons.scale : 1.0f));
            if (event->kind == PlatformEventKind_MouseWheel && UI_Contains(state->settings.pageRect, at) && !(event->mods & KeyMod_Control)) {
                // A slider under the pointer takes the wheel.
                UI_Block *hot = UI ? UI_Find(UI->hotKey) : NULL;
                if (hot && FlagExists(hot->flags, UI_Flag_TakesWheel) && !FlagExists(hot->flags, UI_Flag_Floating)) continue;
                f32 turn = state->options.reverseScroll ? -1.0f : 1.0f;
                state->settings.scroll = UI_Clamp(state->settings.scroll - event->wheelY * turn * notch, 0, state->settings.scrollMax);
                continue;
            }
            if (event->kind == PlatformEventKind_Text) {
                // A key that ran something types nothing; / starts typing as Sonora's does, and other text types into the box.
                if (!state->settings.typing) {
                    state->settings.typing = true;
                    state->settings.schemesOpen = 0, state->muted.open = false;
                    if (event->codepoint == '/') continue;
                }
                Prog_EditInsert(&state->settings.search, event->codepoint);
                state->settings.highlight = 0;
                continue;
            }
            if (event->kind == PlatformEventKind_KeyDown) {
                KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
                b32 modifier = event->key == Key_None || event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
                if (modifier) continue;
                if (event->key == Key_F && held == KeyMod_Control) {
                    state->settings.typing = true;
                    state->settings.search.anchor = 0;
                    state->settings.search.cursor = state->settings.search.length;
                    state->swallowText = true;
                    continue;
                }
                if (event->key == Key_Tab && (held == KeyMod_Control || held == (KeyMod_Control | KeyMod_Shift))) {
                    u32 tab = (state->settings.tab + (held & KeyMod_Shift ? Prog_SettingsTab_Count - 1 : 1)) % Prog_SettingsTab_Count;
                    Prog_QueueCommand(state, Prog_CommandKind_SettingsTab, tab, 0, order);
                    state->swallowText = true;
                    continue;
                }
                if (state->settings.typing) {
                    u32 found[6];
                    u32 count = Prog_SettingsFind(state, found, CArrayCount(found));
                    if (event->key == Key_Escape) {
                        if (state->settings.search.length) state->settings.search = (Prog_TextEdit){0};
                        else state->settings.typing = false;
                        state->swallowText = true;
                    } else if (event->key == Key_Enter && !event->isRepeat) {
                        if (state->settings.highlight < count) Prog_QueueCommand(state, Prog_CommandKind_SettingsGo, found[state->settings.highlight], 0, order);
                        state->swallowText = true;
                    } else if ((event->key == Key_Up || Prog_ListCursorKey(state, event) < 0) && count) {
                        state->settings.highlight = (state->settings.highlight + count - 1) % count;
                    } else if ((event->key == Key_Down || Prog_ListCursorKey(state, event) > 0) && count) {
                        state->settings.highlight = (state->settings.highlight + 1) % count;
                    } else {
                        // The window's hotkeys with Ctrl or Alt, as Ctrl+Comma's, work while it types; the rest edit the box.
                        const Prog_Hotkey *window = (held & (KeyMod_Control | KeyMod_Alt)) ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held) : NULL;
                        if (window && Prog_SettingsHotkey(window->command) && !Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, held)) {
                            if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
                            state->swallowText = true;
                        } else if (Prog_EditKey(state, &state->settings.search, event)) {
                            state->settings.highlight = 0;
                        }
                    }
                    continue;
                }
                if (event->key == Key_Escape) {
                    if (state->settings.search.length) state->settings.search = (Prog_TextEdit){0};
                    else Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, order);
                    state->swallowText = true;
                    continue;
                }
                if (event->key == Key_Backspace && !held) {
                    if (state->settings.optionHovered) Prog_QueueCommand(state, Prog_CommandKind_OptionRestore, state->settings.optionHovered - 1u, 0, order);
                    continue;
                }
                if (!held && (event->key == Key_PageUp || event->key == Key_PageDown || event->key == Key_Home || event->key == Key_End || event->key == Key_Up || event->key == Key_Down)) {
                    f32 step = event->key == Key_PageUp ? -page * 0.9f : event->key == Key_PageDown ? page * 0.9f : event->key == Key_Up ? -notch / 3 : event->key == Key_Down ? notch / 3 : 0;
                    f32 to = event->key == Key_Home ? 0 : event->key == Key_End ? state->settings.scrollMax : state->settings.scroll + step;
                    state->settings.scroll = UI_Clamp(to, 0, state->settings.scrollMax);
                    continue;
                }
                const Prog_Hotkey *window = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
                if (window && Prog_SettingsHotkey(window->command)) {
                    if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
                    state->swallowText = true;
                }
                continue;
            }
        }
        // The Types popup takes the keyboard: typing finds types, Up and Down pick one, Enter toggles it and closes, and Escape or its own hotkey close.
        if (state->browser.typesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->browser.typesSearch, event->codepoint);
                state->browser.typesHighlight = 0;
                continue;
            }
            KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
            const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
            u32 *rows = ArenaPushArray(&state->frameArena, Max(state->browser.typeCount, 1u), u32);
            u32 count = Prog_TypeMatches(state, rows), version = state->browser.typesSearch.version;
            if (event->key == Key_Escape || (own && own->command == Prog_CommandKind_TypesPopupOpen && !event->isRepeat)) {
                Prog_QueueCommand(state, Prog_CommandKind_TypesPopupClose, 0, 0, order);
                state->swallowText = true;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (state->browser.typesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_TypesToggle, rows[state->browser.typesHighlight], 0, order)->target = 1;
            } else if (event->key == Key_Up && count) {
                state->browser.typesHighlight = state->browser.typesHighlight ? state->browser.typesHighlight - 1 : count - 1;
            } else if (event->key == Key_Down && count) {
                state->browser.typesHighlight = state->browser.typesHighlight + 1 < count ? state->browser.typesHighlight + 1 : 0;
            } else {
                Prog_EditKey(state, &state->browser.typesSearch, event);
                if (state->browser.typesSearch.version != version) state->browser.typesHighlight = 0;
            }
            continue;
        }
        // The Quick Access filter's box takes the keyboard: typing finds sidebar items, Enter opens the first, and Escape clears it.
        // A press anywhere else hands the keyboard back and goes on.
        if (state->sidebar.filtering) {
            if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->sidebar.filterRect, (UI_Vec2){ event->x, event->y })) {
                state->sidebar.filtering = false;
            } else if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->sidebar.filter, event->codepoint);
                continue;
            } else if (event->kind == PlatformEventKind_KeyDown) {
                if (event->key == Key_Escape) {
                    // An Enter or Down just before it, still waiting on the build, goes too.
                    state->sidebar.pending = 0;
                    Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, order);
                    state->swallowText = true;
                    continue;
                }
                // Enter opens the first folder it found and clears it, the keyboard going back to the list; with nothing found it only keeps it.
                // What it finds is known once the build lays out what is typed by then, which may be more than the last build had.
                if (event->key == Key_Enter) {
                    if (event->isRepeat) continue;
                    if (state->sidebar.filter.length) state->sidebar.pending = 1;
                    else Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterApply, 0, 0, order);
                    continue;
                }
                // Down or Up, or the list's own keys for them such as Ctrl+J and Ctrl+K, go from the box to what it found, with the keyboard in the sidebar.
                b32 plainArrow = (event->key == Key_Down || event->key == Key_Up) && !(event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
                if (plainArrow || Prog_ListCursorKey(state, event)) {
                    state->sidebar.pending = 2;
                    continue;
                }
                // Other hotkeys still reach the browser.
                if (Prog_EditKey(state, &state->sidebar.filter, event) || Prog_TypesInBox(event->key, event->mods)) continue;
            }
        }
        // The keyboard in the sidebar: the arrows go through its rows, Left and Right fold and unfold, Enter opens, Alt with Up or Down moves what it is on among the others, and typing filters it.
        // Escape, Tab, Focus Sidebar again or a press outside it hand the keyboard back to the list.
        // A box or popup that takes the keyboard after the sidebar's turn takes it from the sidebar.
        if (state->sidebar.keys && (state->panel.filtering || state->preview.filtering || state->files.renaming || state->browser.filesOpen || state->files.confirmingDelete)) state->sidebar.keys = false;
        if (state->sidebar.keys && !state->menu.open) {
            if (state->sidebar.hidden || state->sidebar.uiHidden) {
                state->sidebar.keys = false;
            } else if (event->kind == PlatformEventKind_MouseDown && !UI_Contains(state->sidebar.rect, (UI_Vec2){ event->x, event->y })) {
                state->sidebar.keys = false;
            } else if (event->kind == PlatformEventKind_Text) {
                // Typing goes into the filter's box, which then has the keyboard.
                if (!state->sidebar.filtering) state->sidebar.filterBefore = state->sidebar.filter;
                state->sidebar.filtering = true;
                state->sidebar.keys = false;
                Prog_EditInsert(&state->sidebar.filter, event->codepoint);
                continue;
            } else if (event->kind == PlatformEventKind_KeyDown && Prog_SidebarKey(state, event, order)) {
                continue;
            }
        }
        // The folder dropdown takes the keyboard: typing finds in it, Up and Down move the highlight, Enter goes to or opens what it lights, its own
        // hotkeys move it to the crumbs beside, and Escape or the hotkey that opened it close it.
        if (state->browser.filesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->browser.filesSearch, event->codepoint);
                state->browser.filesHighlight = 0;
                state->browser.filesLit = state->browser.filesReveal = true;
                continue;
            }
            KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
            const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Files, Key_None, event->key, held);
            const Prog_Hotkey *browser = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
            u32 *rows = ArenaPushArray(&state->frameArena, Max(state->browser.filesCount, (u64)1), u32);
            u32 count = Prog_FilesMatches(state, rows), version = state->browser.filesSearch.version;
            if (own) {
                Prog_QueueCommand(state, own->command, 0, 0, order);
            } else if (event->key == Key_Escape || (browser && browser->command == Prog_CommandKind_FilesPopupOpen && !event->isRepeat)) {
                Prog_QueueCommand(state, Prog_CommandKind_FilesPopupClose, 0, 0, order);
                state->swallowText = true;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (count) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupActivate, UINT64_MAX, 0, order);
            } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
                u32 at = Min(state->browser.filesHighlight, count - 1);
                state->browser.filesHighlight = event->key == Key_Up ? (at ? at - 1 : count - 1) : (at + 1 < count ? at + 1 : 0);
                state->browser.filesLit = state->browser.filesReveal = true;
            } else {
                Prog_EditKey(state, &state->browser.filesSearch, event);
                if (state->browser.filesSearch.version != version) {
                    state->browser.filesHighlight = 0;
                    state->browser.filesLit = state->browser.filesReveal = true;
                }
            }
            continue;
        }
        // The delete confirmation takes the keyboard: Enter deletes, Escape cancels, and nothing else gets through.
        if (state->files.confirmingDelete) {
            if (event->kind == PlatformEventKind_KeyDown && !event->isRepeat && event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_DeleteConfirm, 0, 0, order);
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_DeleteCancel, 0, 0, order);
            continue;
        }
        // The rename box takes the keyboard; a click anywhere else commits it, but going back or forward, by the toolbar, the keys or the
        // mouse's side buttons, cancels it and goes.
        if (state->files.renaming) {
            b32 historyButton = state->hotToolbarCommand == Prog_CommandKind_Back || state->hotToolbarCommand == Prog_CommandKind_Forward;
            if (event->kind == PlatformEventKind_MouseDown) {
                R_Rect box = state->files.renameRect;
                if (!(event->x >= box.x0 && event->x < box.x1 && event->y >= box.y0 && event->y < box.y1)) {
                    Prog_QueueCommand(state, historyButton ? Prog_CommandKind_RenameCancel : Prog_CommandKind_RenameCommit, 0, 0, order);
                }
            } else if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->files.rename, event->codepoint);
            } else if (event->kind == PlatformEventKind_KeyDown) {
                // Of the hotkeys only the rename box's own reach it.
                KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
                const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Rename, Key_None, event->key, held);
                const Prog_Hotkey *browser = own ? NULL : Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
                if (own) {
                    Prog_QueueCommand(state, own->command, 0, 0, order);
                    state->swallowText = true;
                } else if (browser && (browser->command == Prog_CommandKind_Back || browser->command == Prog_CommandKind_Forward)) {
                    Prog_QueueCommand(state, Prog_CommandKind_RenameCancel, 0, 0, order);
                    Prog_QueueCommand(state, browser->command, 0, 0, order);
                    state->swallowText = true;
                }
                else if (event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_RenameCommit, 0, 0, order);
                else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_RenameCancel, 0, 0, order);
                else Prog_EditKey(state, &state->files.rename, event);
            }
            continue;
        }
        // A click outside the filter box gives the keyboard back to the list and keeps the filter.
        if (event->kind == PlatformEventKind_MouseDown && state->panel.filtering) {
            R_Rect box = state->panel.filterRect;
            if (!(event->x >= box.x0 && event->x < box.x1 && event->y >= box.y0 && event->y < box.y1)) state->panel.filtering = false;
        }
        // Typing in a system menu searches it, from its first match on.
        if (event->kind == PlatformEventKind_Text && state->menu.open) {
            if (!state->menu.commands) {
                Prog_EditInsert(&state->menu.search, event->codepoint);
                state->menu.depth = 0;
                state->menu.highlight = UINT32_MAX;
                Prog_MenuMove(state, 1);
            }
            continue;
        }
        // The inspector's filter box takes the keyboard while it is in it: Enter keeps what it holds, Escape clears it.
        if (state->preview.filtering && !state->menu.open) {
            if (event->kind == PlatformEventKind_Text) {
                Prog_EditInsert(&state->preview.filter, event->codepoint);
                continue;
            }
            if (event->kind == PlatformEventKind_KeyDown) {
                // Keys the box does not use, such as Up and Down, still reach the list; what types a character is typed.
                b32 used = true;
                if (event->key == Key_Enter && state->preview.finding && !state->preview.hex && (event->mods & KeyMod_Shift)) Prog_QueueCommand(state, Prog_CommandKind_InspectorFindPrev, 0, 0, order);
                else if (event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_InspectorApplyFilter, 0, 0, order);
                else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_InspectorRemoveFilter, 0, 0, order);
                else used = Prog_EditKey(state, &state->preview.filter, event) || Prog_TypesInBox(event->key, event->mods) ||
                            (event->key == Key_Space && !(event->mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Super)));
                if (used) continue;
            }
        }
        // Typing anywhere in the browser filters it, or with Select Typed Item selects what starts with it; Trigger Hotkey leaves it to the hotkeys.
        if (event->kind == PlatformEventKind_Text && !state->menu.open) {
            u32 version = state->tab.filter.version;
            // '/' outside the box only puts the keyboard in it, like Ctrl+F.
            b32 opens = !state->panel.filtering && event->codepoint == '/';
            if (!state->panel.filtering && !opens && state->options.characterKeys == Prog_CharacterKeys_TriggerHotkey) continue;
            if (!state->panel.filtering && !opens && state->options.characterKeys == Prog_CharacterKeys_SelectTypedItem) {
                Prog_TypeToSelect(state, event->codepoint, order);
                continue;
            }
            state->panel.filtering = true;
            if (!opens) Prog_EditInsert(&state->tab.filter, event->codepoint);
            if (state->tab.filter.version != version) Prog_ApplyFilter(state, true);
            continue;
        }
        // Ctrl+wheel zooms instead of scrolling, the inspector's contents under the pointer; fine-grained wheels add up to whole steps.
        if (event->kind == PlatformEventKind_MouseWheel && (event->mods & KeyMod_Control) && !state->menu.open) {
            b32 inspector = inspected != UINT32_MAX;
            Prog_CommandKind in = inspector ? Prog_CommandKind_InspectorIncreaseContentsSize : Prog_CommandKind_ZoomIn;
            Prog_CommandKind out = inspector ? Prog_CommandKind_InspectorDecreaseContentsSize : Prog_CommandKind_ZoomOut;
            state->window.zoomWheel += event->wheelY;
            if (!inspector) state->browser.zoomWheelTime = PlatformNowMicroseconds();
            // The inspector under the pointer zooms, its panel taking the keyboard.
            u64 panel = inspector ? state->panels[inspected].id : Prog_PanelId(state);
            for (; state->window.zoomWheel >= 1; state->window.zoomWheel -= 1) Prog_QueueCommand(state, in, 0, 0, order)->panel = panel;
            for (; state->window.zoomWheel <= -1; state->window.zoomWheel += 1) Prog_QueueCommand(state, out, 0, 0, order)->panel = panel;
            continue;
        }
        // Alt+wheel steps the font size and Alt+Shift+wheel the spacing.
        if (event->kind == PlatformEventKind_MouseWheel && (event->mods & (KeyMod_Control | KeyMod_Alt)) == KeyMod_Alt && !state->menu.open) {
            b32 spacing = (event->mods & KeyMod_Shift) != 0;
            state->window.sizeWheel += event->wheelY;
            for (; state->window.sizeWheel >= 1; state->window.sizeWheel -= 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_IncreaseSpacing : Prog_CommandKind_IncreaseFontSize, 0, 0, order);
            for (; state->window.sizeWheel <= -1; state->window.sizeWheel += 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_DecreaseSpacing : Prog_CommandKind_DecreaseFontSize, 0, 0, order);
            continue;
        }
        if (event->kind != PlatformEventKind_KeyDown) continue;
        KeyMods mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
        // Escape cancels a copy or move that waits on a question about a taken name, unless a menu or the filter box has the keyboard.
        if (event->key == Key_Escape && !state->menu.open && !state->panel.filtering) {
            u32 asking = UINT32_MAX;
            for (u32 i = 0; i < Prog_TransferSlots && asking == UINT32_MAX; ++i) if (state->files.transfers[i].job && atomic_load(&state->files.transfers[i].progress.asking)) asking = i;
            if (asking != UINT32_MAX) {
                Prog_QueueCommand(state, Prog_CommandKind_TransferCancel, asking, 0, order);
                continue;
            }
        }
        // Escape removes the filter.
        // Keys the box does not use still reach the list: Up and Down move through it and Enter opens the focused item.
        if (!state->menu.open && event->key == Key_Escape && (state->panel.filtering || state->tab.filter.length)) {
            Prog_QueueCommand(state, Prog_CommandKind_RemoveFilter, 0, 0, order);
            continue;
        }
        if (!state->menu.open && state->panel.filtering) {
            u32 version = state->tab.filter.version;
            if (Prog_EditKeyOver(state, &state->tab.filter, event, true)) {
                if (state->tab.filter.version != version) Prog_ApplyFilter(state, true);
                continue;
            }
        }
        // An open menu takes the keyboard.
        // Inline, Right and Enter open a submenu under its item and Left closes it, or goes up to the item it is under.
        if (state->menu.open && Prog_MenuInline(state) && (event->key == Key_Left || event->key == Key_Right || event->key == Key_Enter)) {
            u32 at = state->menu.highlight;
            b32 parent = at < state->menu.content.count && state->menu.content.items[at].childCount;
            if (event->key == Key_Left) {
                if (parent && Prog_MenuIsExpanded(state, at)) Prog_MenuToggleExpanded(state, at);
                else if (Prog_MenuOwner(state, at) != UINT32_MAX) state->menu.highlight = Prog_MenuOwner(state, at), state->menu.reveal = true;
            } else if (parent && (event->key == Key_Enter || !Prog_MenuIsExpanded(state, at))) {
                Prog_MenuToggleExpanded(state, at);
            } else if (parent) {
                Prog_MenuMove(state, 1);
            } else if (event->key == Key_Enter && at < state->menu.content.count) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, at, 0, order);
            }
            continue;
        }
        if (state->menu.open) {
            switch (event->key) {
                case Key_Escape: {
                    if (state->menu.depth) state->menu.highlight = state->menu.path[--state->menu.depth];
                    else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, order);
                } break;
                case Key_Up: Prog_MenuMove(state, -1); break;
                case Key_Down: Prog_MenuMove(state, 1); break;
                case Key_Left: if (state->menu.depth) state->menu.highlight = state->menu.path[--state->menu.depth]; break;
                case Key_Right: {
                    if (state->menu.highlight < state->menu.content.count && state->menu.content.items[state->menu.highlight].childCount) Prog_MenuEnter(state);
                } break;
                case Key_Enter: {
                    if (state->menu.highlight >= state->menu.content.count) break;
                    if (state->menu.content.items[state->menu.highlight].childCount) Prog_MenuEnter(state);
                    else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, state->menu.highlight, 0, order);
                } break;
                default: {
                    u32 version = state->menu.search.version;
                    if (!state->menu.commands && Prog_EditKey(state, &state->menu.search, event) && state->menu.search.version != version) {
                        state->menu.depth = 0;
                        state->menu.highlight = UINT32_MAX;
                        Prog_MenuMove(state, 1);
                    }
                } break;
            }
            continue;
        }
        // While filtering, what types a character is typed; outside the box, a character key types unless Character Key Action runs its hotkey.
        if (state->panel.filtering && Prog_TypesInBox(event->key, mods)) continue;
        if (state->options.characterKeys != Prog_CharacterKeys_TriggerHotkey && Prog_IsCharacterKey(event->key, mods)) {
            state->hotkeys.lead = Key_None;
            continue;
        }
        // A sequence such as "G G" runs on its second key; a key that only starts one waits for the next.
        const Prog_Hotkey *hotkey = state->hotkeys.lead && !event->isRepeat ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, state->hotkeys.lead, event->key, mods) : NULL;
        state->hotkeys.lead = Key_None;
        if (!hotkey) hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, mods);
        if (!hotkey && !mods && !event->isRepeat && Prog_HotkeyLeads(state, Prog_HotkeyScope_Browser, event->key)) {
            state->hotkeys.lead = event->key;
            state->swallowText = true;
            continue;
        }
        if (hotkey) state->swallowText = true;
        if (hotkey && (!event->isRepeat || !Prog_Commands[hotkey->command].noRepeat)) {
            Prog_Command *command = Prog_QueueCommand(state, hotkey->command, 0, 0, order);
            command->mods = event->mods;
        }
    }
}

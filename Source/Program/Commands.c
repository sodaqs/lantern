// The family an option's font is drawn in without one of the settings' own, as the system matches the default.
function String Prog__FontDefault(const Prog_State *state, Prog_Option option)
{
    const Prog_FontName *used = option == Prog_Option_InspectorFont ? &state->inspectorFontUsed : &state->fontUsed;
    return StrMake(used->text, used->length);
}

// The family an option's font is drawn in: the settings' own, or the default's.
function String Prog__FontChosen(const Prog_State *state, Prog_Option option)
{
    const Prog_FontName *font = option == Prog_Option_InspectorFont ? &state->inspectorFont : &state->font;
    return font->length ? StrMake(font->text, font->length) : Prog__FontDefault(state, option);
}

// The font picker's rows: the families whose names hold the text, then those with its letters in order.
function u32 Prog_FontMatches(const Prog_State *state, u32 *out)
{
    String text = Prog_EditText(&state->palette);
    u32 count = 0;
    for (u32 tier = 0; tier < 2; ++tier) {
        for (u64 i = 0; i < state->fontCount; ++i) {
            String name = state->fontNames[i];
            b32 named = Prog__ContainsFolded(name, text), letters = !named && Prog_FilterMatch(name, text, NULL);
            if ((tier == 0 && named) || (tier == 1 && letters)) out[count++] = (u32)i;
        }
    }
    return count;
}

// The font dropdown for `option`, over the Settings screen, on the family it has; the families are listed in a job the first time.
function void Prog__OpenFontPicker(Prog_State *state, Prog_Option option)
{
    Prog_CloseMenu(state);
    if (!state->paletteOpen || state->paletteMode != Prog_PaletteMode_Fonts) state->fontAnchor = (R_Rect){0};
    state->paletteOpen = true;
    state->paletteMode = Prog_PaletteMode_Fonts;
    state->palette = (Prog_TextEdit){0};
    state->fontOption = (u8)option;
    state->paletteHighlight = 0;
    state->paletteWheeled = false;
    state->paletteWheelRows = 0;
    String current = Prog__FontChosen(state, option);
    for (u64 i = 0; i < state->fontCount; ++i) {
        if (Prog__EqualFolded(state->fontNames[i], current)) state->paletteHighlight = (u32)i;
    }
    if (state->fontNames || state->fontsJob) return;
    P_Job *job = P_JobCreate(&state->jobs, Prog__DirectoryJob);
    Prog_JobInput *input = ArenaPushStruct(&job->arena, Prog_JobInput);
    input->kind = Prog_JobKind_Fonts;
    job->input = input;
    state->fontsJob = job;
    P_JobSubmit(job);
}

// Back to the Settings screen from the font dropdown.
function void Prog__CloseFontPicker(Prog_State *state)
{
    state->paletteOpen = false;
    state->paletteWheelRows = 0;
}

// The color picker for the color of `option`, which only a custom scheme has.
function void Prog__OpenColorPicker(Prog_State *state, Prog_Option option)
{
    if (Prog_ShownScheme(state, NULL) < Prog_BuiltInSchemes || option < Prog_Option_ColorClear || option > Prog_Option_ColorCodeHeading) return;
    state->colorPicking = true;
    state->colorOption = (u8)option;
    state->pickerOriginal = state->schemeGroups[option - Prog_Option_ColorClear];
    state->pickerAt = UI ? UI->mouse : (UI_Vec2){0};
    state->pickerField = 0;
    state->pickerSquareHue = -1;
    R_Color color = Prog_OptionColor(state, option);
    Prog_RgbToHsb(color, &state->pickerHue, &state->pickerSaturation, &state->pickerBrightness);
}

// Reads the install for the Lantern Setup page, whose switches then show it; a first install starts with the PATH on.
function void Prog__ReadSetup(Prog_State *state)
{
    ArenaClear(&state->setupArena);
    state->setup = P_InstallState(&state->setupArena);
    state->setupDesktop = state->setup.installed && state->setup.desktopShortcut;
    state->setupOnPath = !state->setup.installed || state->setup.onPath;
    state->setupDefault = state->setup.installed && state->setup.setDefault;
    state->setupMenu = state->setup.installed && state->setup.contextMenu;
}

// The Lantern Setup page, in place of the panels, with the logo drawn from the executable's own icon at the page's size.
function void Prog__OpenSetup(Prog_State *state)
{
    if (!P_CanInstall()) return;
    Prog_CloseMenu(state);
    state->paletteOpen = false;
    state->setupOpen = true;
    state->setupOpenedAt = PlatformNowMicroseconds();
    if (!state->setupFade.u64[0]) {
        // Smoothstepped over the outer third at each end, filtered so that it stretches without steps.
        u32 fade[256];
        for (u32 x = 0; x < CArrayCount(fade); ++x) {
            f32 edge = MinF32((f32)x + 0.5f, (f32)CArrayCount(fade) - (f32)x - 0.5f) / ((f32)CArrayCount(fade) / 3.0f);
            edge = MinF32(edge, 1);
            fade[x] = ((u32)(edge * edge * (3 - 2 * edge) * 255.0f + 0.5f) << 24) | 0x00FFFFFFu;
        }
        state->setupFade = R_TextureCreateRGBA((i32)CArrayCount(fade), 1, fade);
        R_TextureLinear(state->setupFade);
    }
    Prog__ReadSetup(state);
    Prog__LoadLogo(state);
}

// The logo, from the executable's own icon, for the Setup page and the Settings screen's About; twice the size Setup draws it at and
// filtered, so that it scales smoothly as it moves rather than a pixel at a time.
function void Prog__LoadLogo(Prog_State *state)
{
    i32 size = 2 * (i32)floorf(128.0f * (state->iconScale > 0 ? state->iconScale : 1.0f) + 0.5f);
    if (state->setupLogoSize != size) {
        R_TextureRelease(state->setupLogo);
        state->setupLogo = (R_TextureHandle){0};
        state->setupLogoSize = 0;
        Scratch scratch = GetScratch();
        P_Image image = {0};
        if (P_LoadAppIcon(scratch.arena, size, &image)) {
            state->setupLogo = R_TextureCreateRGBA(image.width, image.height, image.pixels);
            R_TextureSmooth(state->setupLogo);
            state->setupLogoSize = size;
        }
        ReleaseScratch(scratch);
    }
}

// Opens the Settings screen, on the tab it showed last, or closes it; the logo of its About page is made as it opens.
function void Prog__ToggleSettings(Prog_State *state)
{
    Prog_CloseMenu(state);
    state->paletteOpen = false;
    state->settingsOpen = !state->settingsOpen;
    state->settingsTyping = false;
    state->schemesOpen = 0;
    state->mutedOpen = false;
    if (!state->settingsOpen) return;
    state->settingsHighlight = 0;
    Prog__LoadLogo(state);
}

// The schemes' dropdown under `option`, highlighting the scheme it shows, or closed when it is open there.
function void Prog__OpenSchemes(Prog_State *state, Prog_Option option)
{
    if (state->schemesOpen == option + 1) {
        state->schemesOpen = 0;
        return;
    }
    state->schemesOpen = (u8)(option + 1);
    state->schemesHighlight = (u32)Prog_OptionValue(state, option);
}

function void Prog_HandleInput(Prog_State *state, PlatformEventList events)
{
    Prog__HoldGlobalKeys(state);
    // The control channel listens while the settings turn it on, in the main window, as the agents' server asks the settings folder's.
    // One another window held is tried again every few seconds, for when that one closes.
    b32 wanted = state->mcp && !state->separateWindow && state->configDirectory.length;
    if (wanted && !state->mcpWanted && PlatformNowMicroseconds() >= state->mcpRetryAt) {
        state->mcpWanted = PlatformControlListen(state->configDirectory);
        if (!state->mcpWanted) state->mcpRetryAt = PlatformNowMicroseconds() + Millions(5), Prog_WakeAt(state, state->mcpRetryAt);
    } else if (!wanted && state->mcpWanted) {
        state->mcpWanted = false;
        PlatformControlStop();
    }
    u64 order = 0;
    for (PlatformEvent *event = events.first; event; event = event->next) {
        ++order;
        if (event->kind == PlatformEventKind_DrivesChanged) state->drivesChanged = true;
        // The settings take the system's new mode, and with it its scheme.
        if (event->kind == PlatformEventKind_ColorsChanged && state->systemScheme) Prog_ReloadSettingsFile(state);
        if (event->kind == PlatformEventKind_OpenPaths) Prog_OpenPaths(state, event->text);
        // A request on the control channel is answered at once, from what the window shows now.
        if (event->kind == PlatformEventKind_ControlRequest) {
            Scratch scratch = GetScratch();
            PlatformControlReply(event->id, Prog_ControlAnswer(state, scratch.arena, event->text));
            ReleaseScratch(scratch);
        }
        if (event->kind == PlatformEventKind_TabHover) {
            state->foreignDrag = event->focused;
            state->foreignPoint = (UI_Vec2){ event->x, event->y };
        }
        // A key that ran a command does not also type its character, such as Shift+F's F or Space's space.
        if (event->kind == PlatformEventKind_Text && state->swallowText) {
            state->swallowText = false;
            continue;
        }
        if (event->kind == PlatformEventKind_KeyDown) state->swallowText = false;
        // A press anywhere but on the inspector's text drops what is selected in it, and gives Select All back to the files.
        // A press on the find box keeps the match it is on, which its buttons step from.
        b32 onFind = state->inspectorFind && UI__Contains(state->inspectorFilterRect, (UI_Vec2){ event->x, event->y });
        if (event->kind == PlatformEventKind_MouseDown && !UI__Contains(state->inspectorTextRect, (UI_Vec2){ event->x, event->y }) && !onFind) {
            state->previewAnchor = state->previewCaret;
            state->previewTextFocus = false;
        }
        // A press in another panel's inspector gives that panel the keyboard, as one in its list does.
        u32 inspected = Prog__InspectorAt(state, event->x, event->y);
        if (event->kind == PlatformEventKind_MouseDown && inspected != UINT32_MAX) {
            u64 active = state->panels[state->activePanel].inspectorOf ? state->panels[state->activePanel].inspectorOf : state->panels[state->activePanel].id;
            if (active != state->panels[inspected].id) Prog_QueueCommand(state, Prog_CommandKind_PanelHover, 0, 0, order)->panel = state->panels[inspected].id;
        }
        // A chip being rebound takes the next key with its modifiers, which run nothing; Escape stops it, and stops the delete question.
        if ((state->hotkeyKind || state->hotkeyAsking) && event->kind == PlatformEventKind_KeyDown) {
            b32 modifier = event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
            if (event->key == Key_Escape) {
                Prog_QueueCommand(state, Prog_CommandKind_HotkeyCancel, 0, 0, order);
            } else if (!modifier && !state->hotkeyAsking && !event->isRepeat && Prog__KeyBinds((Prog_CommandKind)state->hotkeyKind, event->mods)) {
                Prog_Command *bind = Prog_QueueCommand(state, Prog_CommandKind_HotkeyBind, state->hotkeyKind, 0, order);
                bind->target = state->hotkeySlot;
                bind->pressCount = event->key;
                bind->mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
                // Only one key binds, however many come in this batch.
                state->hotkeyKind = Prog_CommandKind_None;
            }
            if (!modifier) state->swallowText = true;
            continue;
        }
        // A right click outside the open menu closes it before what it is on opens its own, or anywhere without one of its own.
        if (state->menuOpen && event->kind == PlatformEventKind_MouseDown && event->button == MouseButton_Right) {
            b32 inside = false;
            for (u32 i = 0; i < CArrayCount(state->menuRects); ++i) inside |= UI__Contains(state->menuRects[i], (UI_Vec2){ event->x, event->y });
            if (!inside) Prog_CloseMenu(state);
        }
        if (state->tabDrag && event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) {
            state->tabDrag = false;
            state->tabDragCancelled = true;
            continue;
        }
        // Lantern Setup takes the keyboard while it shows, and Escape goes back to the panels.
        if (state->setupOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_SetupBack, 0, 0, order);
            continue;
        }
        // The muted notices' dropdown closes with Escape, and keeps the rest of the keyboard from Options while open.
        if (state->mutedOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->mutedOpen = false;
            continue;
        }
        // The schemes' dropdown takes the keyboard: Up and Down move its highlight, Enter shows that scheme and Escape closes it.
        if (state->schemesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 count = 0;
            Prog_OptionChoices(state, (Prog_Option)(state->schemesOpen - 1), &state->frameArena, &count);
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) state->schemesOpen = 0;
            else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_SchemesPick, state->schemesHighlight, 0, order);
            // Up and Down go by the order shown; Prog_ChoiceAt is its own inverse.
            else if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Up || event->key == Key_Down) && count) {
                Prog_Option option = (Prog_Option)(state->schemesOpen - 1);
                u32 place = Prog_ChoiceAt(option, state->schemesHighlight);
                state->schemesHighlight = Prog_ChoiceAt(option, (place + (event->key == Key_Up ? count - 1 : 1)) % count);
            }
            continue;
        }
        // A color group's hex box being typed in takes hex digits, six at most; Enter or a press anywhere sets the color, and Escape leaves it.
        if (state->hexOption && !state->settingsOpen) state->hexOption = 0;
        if (state->hexOption && event->kind == PlatformEventKind_MouseDown) Prog_EndHexEdit(state, true);
        if (state->hexOption && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            Prog_TextEdit *hex = &state->hexEdit;
            if (event->kind == PlatformEventKind_Text) {
                rune c = event->codepoint;
                u32 selected = hex->cursor > hex->anchor ? hex->cursor - hex->anchor : hex->anchor - hex->cursor;
                b32 digit = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
                if (digit && hex->length - selected < 6) Prog__EditInsert(hex, c >= 'a' ? c - 32 : c);
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndHexEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else {
                Prog__EditKey(state, hex, event);
            }
            continue;
        }
        // A tag of the inspector's audio file being typed in takes the keyboard; Enter or a press anywhere saves it, Escape leaves it, and Tab
        // saves it and goes on to the next tag, Shift+Tab to the one before. It ends as another item shows.
        // An item read again after a save has no path for a moment, which keeps it typing.
        if (state->tagField && state->previewPath.length && !StrIsEqual(state->previewPath, StrMake((const char *)state->tagPath, state->tagPathLength))) state->tagField = 0;
        if (state->tagField && event->kind == PlatformEventKind_MouseDown && !UI__Contains(state->tagFieldRect, (UI_Vec2){ event->x, event->y })) Prog_EndTagEdit(state, true);
        if (state->tagField && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                if (event->codepoint >= ' ' && event->codepoint != 0x7F) Prog__EditInsert(&state->tagEdit, event->codepoint);
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndTagEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else if (event->key == Key_Tab) {
                // Within the file's tags or the shared ones; the folder's field has no next.
                // The shared ones leave out the title and the track, which are not shown.
                u32 field = state->tagField, first = field >= Prog_TagFieldBulk ? Prog_TagFieldBulk : 1, next = field;
                // Nor those too long to edit, all of which leave nothing to go on to.
                u32 tries = 0;
                do next = first + (next - first + ((event->mods & KeyMod_Shift) ? Prog_AudioTagCount - 1 : 1)) % Prog_AudioTagCount;
                while (++tries < Prog_AudioTagCount && (Prog__TagFieldLocked(state, next) ||
                       (first == Prog_TagFieldBulk && (StrIsEqual(Prog_AudioTagKeys[next - first], S("title")) || StrIsEqual(Prog_AudioTagKeys[next - first], S("track"))))));
                if (tries >= Prog_AudioTagCount) next = field;
                Prog_EndTagEdit(state, true);
                if (field != Prog_TagFieldFolder && next != field) Prog_QueueCommand(state, Prog_CommandKind_InspectorTagEdit, next - 1, 0, order);
                state->swallowText = true;
            } else {
                Prog__EditKey(state, &state->tagEdit, event);
            }
            continue;
        }
        // The menu editor takes the keyboard: Enter and Escape close it.
        if (state->menuEditing && (event->kind == PlatformEventKind_KeyDown || event->kind == PlatformEventKind_Text)) {
            if (event->kind == PlatformEventKind_KeyDown && (event->key == Key_Escape || event->key == Key_Enter)) {
                Prog_QueueCommand(state, Prog_CommandKind_MenuEditClose, 0, 0, order);
                state->swallowText = true;
            }
            continue;
        }
        // A slider being typed in takes the keyboard; Enter or a press anywhere sets it to what was typed, worked out, and Escape leaves it.
        // Enter on what does not read keeps it typing, outlined; a press elsewhere then leaves it.
        if (state->sliderOption && !state->settingsOpen) Prog_EndSliderEdit(state, false);
        if (state->sliderOption && event->kind == PlatformEventKind_MouseDown && !Prog_EndSliderEdit(state, true)) Prog_EndSliderEdit(state, false);
        if (state->sliderOption && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            Prog_TextEdit *typed = &state->sliderEdit;
            if (event->kind == PlatformEventKind_Text) {
                if (typed->length < 64) Prog__EditInsert(typed, event->codepoint);
                state->sliderInvalid = false;
            } else if (event->key == Key_Escape || event->key == Key_Enter) {
                Prog_EndSliderEdit(state, event->key == Key_Enter);
                state->swallowText = true;
            } else {
                u32 version = typed->version;
                Prog__EditKey(state, typed, event);
                if (typed->version != version) state->sliderInvalid = false;
            }
            continue;
        }
        // The branches' dropdown takes the keyboard: typing finds a branch, Up and Down move the highlight, Enter switches to it, and Escape
        // clears what was typed, then closes it.
        if (state->branchesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 *found = ArenaPushArray(&state->frameArena, state->branches.header.count + 1, u32);
            u32 count = Prog_BranchMatches(state, found);
            if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->branchesSearch, event->codepoint);
                state->branchesHighlight = 0;
            } else if (event->key == Key_Escape) {
                if (state->branchesSearch.length) state->branchesSearch = (Prog_TextEdit){0};
                else state->branchesOpen = false;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (state->branchesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_GitBranchSwitch, found[state->branchesHighlight], 0, order);
            } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
                state->branchesHighlight = (state->branchesHighlight + (event->key == Key_Up ? count - 1 : 1)) % count;
            } else if (Prog__EditKey(state, &state->branchesSearch, event)) {
                state->branchesHighlight = 0;
            }
            continue;
        }
        // The color picker takes the keyboard: a number box being typed in takes digits, or the hex box hex digits, and changes the color as
        // they come; Tab goes to the next box, and Enter or Escape stop typing. Otherwise Enter keeps the color and Escape puts it back.
        if (state->colorPicking && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (state->pickerField) {
                b32 hex = state->pickerField == 7;
                if (event->kind == PlatformEventKind_Text) {
                    rune c = event->codepoint;
                    b32 digit = (c >= '0' && c <= '9') || (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
                    u32 selected = state->pickerEdit.cursor > state->pickerEdit.anchor ? state->pickerEdit.cursor - state->pickerEdit.anchor : state->pickerEdit.anchor - state->pickerEdit.cursor;
                    if (digit && state->pickerEdit.length - selected < (hex ? 6u : 3u)) {
                        Prog__EditInsert(&state->pickerEdit, hex && c >= 'a' ? c - 32 : c);
                        Prog_PickerTyped(state);
                    }
                } else if (event->key == Key_Tab) {
                    Prog_QueueCommand(state, Prog_CommandKind_ColorPickerEdit, (u64)(state->pickerField % 7 + 1), 0, order);
                } else if (event->key == Key_Escape || event->key == Key_Enter) {
                    state->pickerField = 0;
                    state->swallowText = true;
                } else if (Prog__EditKey(state, &state->pickerEdit, event)) {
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
        if (state->layoutAsk && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 1, 0, order);
            else if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutAnswer, 0, 0, order);
            continue;
        }
        // The dialog about a server takes the keyboard: typing goes into its box, Tab to the next one, Up and Down choose one of the hosts it
        // offers, Enter goes ahead and Escape does not. A server whose key changed is only trusted with its button.
        if (state->serverAsk && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            u32 fields[Prog_ServerField_Count], hosts[Prog_ShownSshHosts], offered = 0;
            b32 typed = Prog_ServerFields(state, fields) != 0, secret = state->serverField == Prog_ServerField_Password;
            b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
            if (state->serverAsk == Prog_ServerAsk_Connect) offered = Min(Prog_SshMatches(state, hosts, Prog_ShownSshHosts), (u32)Prog_ShownSshHosts);
            state->serverPick = Min(state->serverPick, offered);
            Prog_TextEdit *field = &state->serverFields[Min(state->serverField, (u32)Prog_ServerField_Count - 1)];
            u32 version = field->version;
            if (event->kind == PlatformEventKind_Text) {
                // A port has digits only.
                b32 fits = event->codepoint != '\t' && (state->serverField != Prog_ServerField_Port || (event->codepoint >= '0' && event->codepoint <= '9'));
                if (typed && fits) Prog__EditInsert(field, event->codepoint);
            } else if (event->key == Key_Escape) {
                Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, 0, 0, order);
            } else if (event->key == Key_Enter) {
                if (event->isRepeat) continue;
                if (state->serverPick) Prog_QueueCommand(state, Prog_CommandKind_ServerHost, hosts[state->serverPick - 1], 0, order);
                else Prog_QueueCommand(state, Prog_CommandKind_ServerAnswer, state->serverAsk != Prog_ServerAsk_NewKey, 0, order);
            } else if (event->key == Key_Tab) {
                Prog_ServerFieldStep(state, (event->mods & KeyMod_Shift) ? -1 : 1);
            } else if (offered && (event->key == Key_Down || event->key == Key_Up)) {
                state->serverPick = (state->serverPick + (event->key == Key_Down ? 1 : offered)) % (offered + 1);
            } else if (typed && !(secret && copies)) {
                Prog__EditKey(state, field, event);
                // An address pasted whole goes into the boxes it has the parts for.
                const Prog_Hotkey *hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
                if (hotkey && hotkey->command == Prog_CommandKind_TextPaste && state->serverField == Prog_ServerField_Address) Prog__ServerSpread(state);
            }
            if (typed && field->version != version) state->serverWrong = 0, state->serverPick = 0;
            continue;
        }
        // The archive password box takes typing, Enter trying the password and Escape dismissing the box; what is typed is not copied out.
        if (state->passwordArchive.length && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            b32 copies = event->kind == PlatformEventKind_KeyDown && (event->mods & KeyMod_Control) && (event->key == Key_C || event->key == Key_X);
            if (event->kind == PlatformEventKind_Text) Prog__EditInsert(&state->password, event->codepoint);
            else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 0, 0, order);
            else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_ArchivePasswordButton, 1, 0, order);
            else if (!copies) Prog__EditKey(state, &state->password, event);
            continue;
        }
        if (state->layoutSaving && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) Prog__EditInsert(&state->layoutName, event->codepoint);
            else if (event->key == Key_Enter && !event->isRepeat) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 0, 0, order);
            else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_LayoutSaveButton, 2, 0, order);
            else Prog__EditKey(state, &state->layoutName, event);
            continue;
        }
        // The palette takes the keyboard: typing finds commands, Up and Down pick one, Enter runs it and Escape closes.
        if (state->paletteOpen) {
            Prog__PaletteInput(state, event, order);
            continue;
        }
        // The Settings screen takes the keyboard while it shows, and the wheel over its page. Typing goes into its search box, which Ctrl+F or /
        // also starts; Up and Down go through what it finds, Enter goes to one, and Escape clears the box, then leaves it, then closes the screen.
        // Ctrl+Tab and Ctrl+Shift+Tab go through its tabs, Page Up, Page Down, Home and End scroll it, Backspace sets the option under the
        // pointer back to its default, and the window's own hotkeys work, as the palette's, the sidebar's and the screen's own.
        if (state->settingsOpen) {
            UI_Vec2 at = { event->x, event->y };
            if (event->kind == PlatformEventKind_MouseDown && state->settingsTyping && !UI__Contains(state->settingsSearchRect, at)) state->settingsTyping = false;
            f32 page = MaxF32(0, state->settingsPageRect.y1 - state->settingsPageRect.y0), notch = floorf(120.0f * (state->iconScale > 0 ? state->iconScale : 1.0f));
            if (event->kind == PlatformEventKind_MouseWheel && UI__Contains(state->settingsPageRect, at) && !(event->mods & KeyMod_Control)) {
                // A slider under the pointer takes the wheel.
                UI_Block *hot = UI ? UI__Find(UI->hotKey) : NULL;
                if (hot && FlagExists(hot->flags, UI_Flag_TakesWheel) && !FlagExists(hot->flags, UI_Flag_Floating)) continue;
                f32 turn = state->reverseScroll ? -1.0f : 1.0f;
                state->settingsScroll = UI__Clamp(state->settingsScroll - event->wheelY * turn * notch, 0, state->settingsScrollMax);
                continue;
            }
            if (event->kind == PlatformEventKind_Text) {
                // A key that ran something types nothing; / starts typing as Sonora's does, and other text types into the box.
                if (!state->settingsTyping) {
                    state->settingsTyping = true;
                    state->schemesOpen = 0, state->mutedOpen = false;
                    if (event->codepoint == '/') continue;
                }
                Prog__EditInsert(&state->settingsSearch, event->codepoint);
                state->settingsHighlight = 0;
                continue;
            }
            if (event->kind == PlatformEventKind_KeyDown) {
                KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
                b32 modifier = event->key == Key_None || event->key == Key_Shift || event->key == Key_Control || event->key == Key_Alt || event->key == Key_Super;
                if (modifier) continue;
                if (event->key == Key_F && held == KeyMod_Control) {
                    state->settingsTyping = true;
                    state->settingsSearch.anchor = 0;
                    state->settingsSearch.cursor = state->settingsSearch.length;
                    state->swallowText = true;
                    continue;
                }
                if (event->key == Key_Tab && (held == KeyMod_Control || held == (KeyMod_Control | KeyMod_Shift))) {
                    u32 tab = (state->settingsTab + (held & KeyMod_Shift ? Prog_SettingsTab_Count - 1 : 1)) % Prog_SettingsTab_Count;
                    Prog_QueueCommand(state, Prog_CommandKind_SettingsTab, tab, 0, order);
                    state->swallowText = true;
                    continue;
                }
                if (state->settingsTyping) {
                    u32 found[6];
                    u32 count = Prog_SettingsFind(state, found, CArrayCount(found));
                    if (event->key == Key_Escape) {
                        if (state->settingsSearch.length) state->settingsSearch = (Prog_TextEdit){0};
                        else state->settingsTyping = false;
                        state->swallowText = true;
                    } else if (event->key == Key_Enter && !event->isRepeat) {
                        if (state->settingsHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_SettingsGo, found[state->settingsHighlight], 0, order);
                        state->swallowText = true;
                    } else if ((event->key == Key_Up || Prog__ListCursorKey(state, event) < 0) && count) {
                        state->settingsHighlight = (state->settingsHighlight + count - 1) % count;
                    } else if ((event->key == Key_Down || Prog__ListCursorKey(state, event) > 0) && count) {
                        state->settingsHighlight = (state->settingsHighlight + 1) % count;
                    } else {
                        // The window's hotkeys with Ctrl or Alt, as Ctrl+Comma's, work while it types; the rest edit the box.
                        const Prog_Hotkey *window = (held & (KeyMod_Control | KeyMod_Alt)) ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held) : NULL;
                        if (window && Prog__SettingsHotkey(window->command) && !Prog_FindHotkey(state, Prog_HotkeyScope_Text, Key_None, event->key, held)) {
                            if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
                            state->swallowText = true;
                        } else if (Prog__EditKey(state, &state->settingsSearch, event)) {
                            state->settingsHighlight = 0;
                        }
                    }
                    continue;
                }
                if (event->key == Key_Escape) {
                    if (state->settingsSearch.length) state->settingsSearch = (Prog_TextEdit){0};
                    else Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, order);
                    state->swallowText = true;
                    continue;
                }
                if (event->key == Key_Backspace && !held) {
                    if (state->optionHovered) Prog_QueueCommand(state, Prog_CommandKind_OptionRestore, state->optionHovered - 1u, 0, order);
                    continue;
                }
                if (!held && (event->key == Key_PageUp || event->key == Key_PageDown || event->key == Key_Home || event->key == Key_End || event->key == Key_Up || event->key == Key_Down)) {
                    f32 step = event->key == Key_PageUp ? -page * 0.9f : event->key == Key_PageDown ? page * 0.9f : event->key == Key_Up ? -notch / 3 : event->key == Key_Down ? notch / 3 : 0;
                    f32 to = event->key == Key_Home ? 0 : event->key == Key_End ? state->settingsScrollMax : state->settingsScroll + step;
                    state->settingsScroll = UI__Clamp(to, 0, state->settingsScrollMax);
                    continue;
                }
                const Prog_Hotkey *window = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
                if (window && Prog__SettingsHotkey(window->command)) {
                    if (!event->isRepeat || !Prog_Commands[window->command].noRepeat) Prog_QueueCommand(state, window->command, 0, 0, order)->mods = event->mods;
                    state->swallowText = true;
                }
                continue;
            }
        }
        // The Types popup takes the keyboard: typing finds types, Up and Down pick one, Enter toggles it and closes, and Escape or its own hotkey close.
        if (state->typesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->typesSearch, event->codepoint);
                state->typesHighlight = 0;
                continue;
            }
            KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
            const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
            u32 *rows = ArenaPushArray(&state->frameArena, Max(state->typeCount, 1u), u32);
            u32 count = Prog_TypeMatches(state, rows), version = state->typesSearch.version;
            if (event->key == Key_Escape || (own && own->command == Prog_CommandKind_TypesPopupOpen && !event->isRepeat)) {
                Prog_QueueCommand(state, Prog_CommandKind_TypesPopupClose, 0, 0, order);
                state->swallowText = true;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (state->typesHighlight < count) Prog_QueueCommand(state, Prog_CommandKind_TypesToggle, rows[state->typesHighlight], 0, order)->target = 1;
            } else if (event->key == Key_Up && count) {
                state->typesHighlight = state->typesHighlight ? state->typesHighlight - 1 : count - 1;
            } else if (event->key == Key_Down && count) {
                state->typesHighlight = state->typesHighlight + 1 < count ? state->typesHighlight + 1 : 0;
            } else {
                Prog__EditKey(state, &state->typesSearch, event);
                if (state->typesSearch.version != version) state->typesHighlight = 0;
            }
            continue;
        }
        // The Quick Access filter's box takes the keyboard: typing finds sidebar items, Enter opens the first, and Escape clears it.
        // A press anywhere else hands the keyboard back and goes on.
        if (state->sidebarFiltering) {
            if (event->kind == PlatformEventKind_MouseDown && !UI__Contains(state->sidebarFilterRect, (UI_Vec2){ event->x, event->y })) {
                state->sidebarFiltering = false;
            } else if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->sidebarFilter, event->codepoint);
                continue;
            } else if (event->kind == PlatformEventKind_KeyDown) {
                if (event->key == Key_Escape) {
                    // An Enter or Down just before it, still waiting on the build, goes too.
                    state->sidebarPending = 0;
                    Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, order);
                    state->swallowText = true;
                    continue;
                }
                // Enter opens the first folder it found and clears it, the keyboard going back to the list; with nothing found it only keeps it.
                // What it finds is known once the build lays out what is typed by then, which may be more than the last build had.
                if (event->key == Key_Enter) {
                    if (event->isRepeat) continue;
                    if (state->sidebarFilter.length) state->sidebarPending = 1;
                    else Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterApply, 0, 0, order);
                    continue;
                }
                // Down or Up, or the list's own keys for them such as Ctrl+J and Ctrl+K, go from the box to what it found, with the keyboard in the sidebar.
                b32 plainArrow = (event->key == Key_Down || event->key == Key_Up) && !(event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super));
                if (plainArrow || Prog__ListCursorKey(state, event)) {
                    state->sidebarPending = 2;
                    continue;
                }
                // Other hotkeys still reach the browser.
                if (Prog__EditKey(state, &state->sidebarFilter, event) || Prog__TypesInBox(event->key, event->mods)) continue;
            }
        }
        // The keyboard in the sidebar: the arrows go through its rows, Left and Right fold and unfold, Enter opens, Alt with Up or Down moves what it is on among the others, and typing filters it.
        // Escape, Tab, Focus Sidebar again or a press outside it hand the keyboard back to the list.
        // A box or popup that takes the keyboard after the sidebar's turn takes it from the sidebar.
        if (state->sidebarKeys && (state->filtering || state->inspectorFiltering || state->renaming || state->filesOpen || state->confirmingDelete)) state->sidebarKeys = false;
        if (state->sidebarKeys && !state->menuOpen) {
            if (state->sidebarHidden || state->uiHidden) {
                state->sidebarKeys = false;
            } else if (event->kind == PlatformEventKind_MouseDown && !UI__Contains(state->sidebarRect, (UI_Vec2){ event->x, event->y })) {
                state->sidebarKeys = false;
            } else if (event->kind == PlatformEventKind_Text) {
                // Typing goes into the filter's box, which then has the keyboard.
                if (!state->sidebarFiltering) state->sidebarFilterBefore = state->sidebarFilter;
                state->sidebarFiltering = true;
                state->sidebarKeys = false;
                Prog__EditInsert(&state->sidebarFilter, event->codepoint);
                continue;
            } else if (event->kind == PlatformEventKind_KeyDown && Prog__SidebarKey(state, event, order)) {
                continue;
            }
        }
        // The folder dropdown takes the keyboard: typing finds in it, Up and Down move the highlight, Enter goes to or opens what it lights, its own
        // hotkeys move it to the crumbs beside, and Escape or the hotkey that opened it close it.
        if (state->filesOpen && (event->kind == PlatformEventKind_Text || event->kind == PlatformEventKind_KeyDown)) {
            if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->filesSearch, event->codepoint);
                state->filesHighlight = 0;
                state->filesLit = state->filesReveal = true;
                continue;
            }
            KeyMods held = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
            const Prog_Hotkey *own = Prog_FindHotkey(state, Prog_HotkeyScope_Files, Key_None, event->key, held);
            const Prog_Hotkey *browser = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, held);
            u32 *rows = ArenaPushArray(&state->frameArena, Max(state->filesCount, (u64)1), u32);
            u32 count = Prog_FilesMatches(state, rows), version = state->filesSearch.version;
            if (own) {
                Prog_QueueCommand(state, own->command, 0, 0, order);
            } else if (event->key == Key_Escape || (browser && browser->command == Prog_CommandKind_FilesPopupOpen && !event->isRepeat)) {
                Prog_QueueCommand(state, Prog_CommandKind_FilesPopupClose, 0, 0, order);
                state->swallowText = true;
            } else if (event->key == Key_Enter && !event->isRepeat) {
                if (count) Prog_QueueCommand(state, Prog_CommandKind_FilesPopupActivate, UINT64_MAX, 0, order);
            } else if ((event->key == Key_Up || event->key == Key_Down) && count) {
                u32 at = Min(state->filesHighlight, count - 1);
                state->filesHighlight = event->key == Key_Up ? (at ? at - 1 : count - 1) : (at + 1 < count ? at + 1 : 0);
                state->filesLit = state->filesReveal = true;
            } else {
                Prog__EditKey(state, &state->filesSearch, event);
                if (state->filesSearch.version != version) {
                    state->filesHighlight = 0;
                    state->filesLit = state->filesReveal = true;
                }
            }
            continue;
        }
        // The delete confirmation takes the keyboard: Enter deletes, Escape cancels, and nothing else gets through.
        if (state->confirmingDelete) {
            if (event->kind == PlatformEventKind_KeyDown && !event->isRepeat && event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_DeleteConfirm, 0, 0, order);
            if (event->kind == PlatformEventKind_KeyDown && event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_DeleteCancel, 0, 0, order);
            continue;
        }
        // The rename box takes the keyboard; a click anywhere else commits it, but going back or forward, by the toolbar, the keys or the
        // mouse's side buttons, cancels it and goes.
        if (state->renaming) {
            b32 historyButton = state->hotToolbarCommand == Prog_CommandKind_Back || state->hotToolbarCommand == Prog_CommandKind_Forward;
            if (event->kind == PlatformEventKind_MouseDown) {
                R_Rect box = state->renameRect;
                if (!(event->x >= box.x0 && event->x < box.x1 && event->y >= box.y0 && event->y < box.y1)) {
                    Prog_QueueCommand(state, historyButton ? Prog_CommandKind_RenameCancel : Prog_CommandKind_RenameCommit, 0, 0, order);
                }
            } else if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->rename, event->codepoint);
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
                else Prog__EditKey(state, &state->rename, event);
            }
            continue;
        }
        // A click outside the filter box gives the keyboard back to the list and keeps the filter.
        if (event->kind == PlatformEventKind_MouseDown && state->filtering) {
            R_Rect box = state->filterRect;
            if (!(event->x >= box.x0 && event->x < box.x1 && event->y >= box.y0 && event->y < box.y1)) state->filtering = false;
        }
        // Typing in a system menu searches it, from its first match on.
        if (event->kind == PlatformEventKind_Text && state->menuOpen) {
            if (!state->menuCommands) {
                Prog__EditInsert(&state->menuSearch, event->codepoint);
                state->menuDepth = 0;
                state->menuHighlight = UINT32_MAX;
                Prog__MenuMove(state, 1);
            }
            continue;
        }
        // The inspector's filter box takes the keyboard while it is in it: Enter keeps what it holds, Escape clears it.
        if (state->inspectorFiltering && !state->menuOpen) {
            if (event->kind == PlatformEventKind_Text) {
                Prog__EditInsert(&state->inspectorFilter, event->codepoint);
                continue;
            }
            if (event->kind == PlatformEventKind_KeyDown) {
                // Keys the box does not use, such as Up and Down, still reach the list; what types a character is typed.
                b32 used = true;
                if (event->key == Key_Enter && state->inspectorFind && !state->previewHex && (event->mods & KeyMod_Shift)) Prog_QueueCommand(state, Prog_CommandKind_InspectorFindPrev, 0, 0, order);
                else if (event->key == Key_Enter) Prog_QueueCommand(state, Prog_CommandKind_InspectorApplyFilter, 0, 0, order);
                else if (event->key == Key_Escape) Prog_QueueCommand(state, Prog_CommandKind_InspectorRemoveFilter, 0, 0, order);
                else used = Prog__EditKey(state, &state->inspectorFilter, event) || Prog__TypesInBox(event->key, event->mods) ||
                            (event->key == Key_Space && !(event->mods & (KeyMod_Control | KeyMod_Alt | KeyMod_Super)));
                if (used) continue;
            }
        }
        // Typing anywhere in the browser filters it, or with Select Typed Item selects what starts with it; Trigger Hotkey leaves it to the hotkeys.
        if (event->kind == PlatformEventKind_Text && !state->menuOpen) {
            u32 version = state->filter.version;
            // '/' outside the box only puts the keyboard in it, like Ctrl+F.
            b32 opens = !state->filtering && event->codepoint == '/';
            if (!state->filtering && !opens && state->characterKeys == Prog_CharacterKeys_TriggerHotkey) continue;
            if (!state->filtering && !opens && state->characterKeys == Prog_CharacterKeys_SelectTypedItem) {
                Prog__TypeToSelect(state, event->codepoint, order);
                continue;
            }
            state->filtering = true;
            if (!opens) Prog__EditInsert(&state->filter, event->codepoint);
            if (state->filter.version != version) Prog_ApplyFilter(state, true);
            continue;
        }
        // Ctrl+wheel zooms instead of scrolling, the inspector's contents under the pointer; fine-grained wheels add up to whole steps.
        if (event->kind == PlatformEventKind_MouseWheel && (event->mods & KeyMod_Control) && !state->menuOpen) {
            b32 inspector = inspected != UINT32_MAX;
            Prog_CommandKind in = inspector ? Prog_CommandKind_InspectorIncreaseContentsSize : Prog_CommandKind_ZoomIn;
            Prog_CommandKind out = inspector ? Prog_CommandKind_InspectorDecreaseContentsSize : Prog_CommandKind_ZoomOut;
            state->zoomWheel += event->wheelY;
            if (!inspector) state->zoomWheelTime = PlatformNowMicroseconds();
            // The inspector under the pointer zooms, its panel taking the keyboard.
            u64 panel = inspector ? state->panels[inspected].id : Prog__PanelId(state);
            for (; state->zoomWheel >= 1; state->zoomWheel -= 1) Prog_QueueCommand(state, in, 0, 0, order)->panel = panel;
            for (; state->zoomWheel <= -1; state->zoomWheel += 1) Prog_QueueCommand(state, out, 0, 0, order)->panel = panel;
            continue;
        }
        // Alt+wheel steps the font size and Alt+Shift+wheel the spacing.
        if (event->kind == PlatformEventKind_MouseWheel && (event->mods & (KeyMod_Control | KeyMod_Alt)) == KeyMod_Alt && !state->menuOpen) {
            b32 spacing = (event->mods & KeyMod_Shift) != 0;
            state->sizeWheel += event->wheelY;
            for (; state->sizeWheel >= 1; state->sizeWheel -= 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_IncreaseSpacing : Prog_CommandKind_IncreaseFontSize, 0, 0, order);
            for (; state->sizeWheel <= -1; state->sizeWheel += 1) Prog_QueueCommand(state, spacing ? Prog_CommandKind_DecreaseSpacing : Prog_CommandKind_DecreaseFontSize, 0, 0, order);
            continue;
        }
        if (event->kind != PlatformEventKind_KeyDown) continue;
        KeyMods mods = event->mods & (KeyMod_Shift | KeyMod_Control | KeyMod_Alt | KeyMod_Super);
        // Escape cancels a copy or move that waits on a question about a taken name, unless a menu or the filter box has the keyboard.
        if (event->key == Key_Escape && !state->menuOpen && !state->filtering) {
            u32 asking = UINT32_MAX;
            for (u32 i = 0; i < Prog_TransferSlots && asking == UINT32_MAX; ++i) if (state->transfers[i].job && atomic_load(&state->transfers[i].progress.asking)) asking = i;
            if (asking != UINT32_MAX) {
                Prog_QueueCommand(state, Prog_CommandKind_TransferCancel, asking, 0, order);
                continue;
            }
        }
        // Escape removes the filter.
        // Keys the box does not use still reach the list: Up and Down move through it and Enter opens the focused item.
        if (!state->menuOpen && event->key == Key_Escape && (state->filtering || state->filter.length)) {
            Prog_QueueCommand(state, Prog_CommandKind_RemoveFilter, 0, 0, order);
            continue;
        }
        if (!state->menuOpen && state->filtering) {
            u32 version = state->filter.version;
            if (Prog__EditKeyOver(state, &state->filter, event, true)) {
                if (state->filter.version != version) Prog_ApplyFilter(state, true);
                continue;
            }
        }
        // An open menu takes the keyboard.
        // Inline, Right and Enter open a submenu under its item and Left closes it, or goes up to the item it is under.
        if (state->menuOpen && Prog_MenuInline(state) && (event->key == Key_Left || event->key == Key_Right || event->key == Key_Enter)) {
            u32 at = state->menuHighlight;
            b32 parent = at < state->menu.count && state->menu.items[at].childCount;
            if (event->key == Key_Left) {
                if (parent && Prog_MenuIsExpanded(state, at)) Prog_MenuToggleExpanded(state, at);
                else if (Prog_MenuOwner(state, at) != UINT32_MAX) state->menuHighlight = Prog_MenuOwner(state, at), state->menuReveal = true;
            } else if (parent && (event->key == Key_Enter || !Prog_MenuIsExpanded(state, at))) {
                Prog_MenuToggleExpanded(state, at);
            } else if (parent) {
                Prog__MenuMove(state, 1);
            } else if (event->key == Key_Enter && at < state->menu.count) {
                Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, at, 0, order);
            }
            continue;
        }
        if (state->menuOpen) {
            switch (event->key) {
                case Key_Escape: {
                    if (state->menuDepth) state->menuHighlight = state->menuPath[--state->menuDepth];
                    else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuClose, 0, 0, order);
                } break;
                case Key_Up: Prog__MenuMove(state, -1); break;
                case Key_Down: Prog__MenuMove(state, 1); break;
                case Key_Left: if (state->menuDepth) state->menuHighlight = state->menuPath[--state->menuDepth]; break;
                case Key_Right: {
                    if (state->menuHighlight < state->menu.count && state->menu.items[state->menuHighlight].childCount) Prog__MenuEnter(state);
                } break;
                case Key_Enter: {
                    if (state->menuHighlight >= state->menu.count) break;
                    if (state->menu.items[state->menuHighlight].childCount) Prog__MenuEnter(state);
                    else Prog_QueueCommand(state, Prog_CommandKind_ContextMenuInvoke, state->menuHighlight, 0, order);
                } break;
                default: {
                    u32 version = state->menuSearch.version;
                    if (!state->menuCommands && Prog__EditKey(state, &state->menuSearch, event) && state->menuSearch.version != version) {
                        state->menuDepth = 0;
                        state->menuHighlight = UINT32_MAX;
                        Prog__MenuMove(state, 1);
                    }
                } break;
            }
            continue;
        }
        // While filtering, what types a character is typed; outside the box, a character key types unless Character Key Action runs its hotkey.
        if (state->filtering && Prog__TypesInBox(event->key, mods)) continue;
        if (state->characterKeys != Prog_CharacterKeys_TriggerHotkey && Prog_IsCharacterKey(event->key, mods)) {
            state->hotkeyLead = Key_None;
            continue;
        }
        // A sequence such as "G G" runs on its second key; a key that only starts one waits for the next.
        const Prog_Hotkey *hotkey = state->hotkeyLead && !event->isRepeat ? Prog_FindHotkey(state, Prog_HotkeyScope_Browser, state->hotkeyLead, event->key, mods) : NULL;
        state->hotkeyLead = Key_None;
        if (!hotkey) hotkey = Prog_FindHotkey(state, Prog_HotkeyScope_Browser, Key_None, event->key, mods);
        if (!hotkey && !mods && !event->isRepeat && Prog__HotkeyLeads(state, Prog_HotkeyScope_Browser, event->key)) {
            state->hotkeyLead = event->key;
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

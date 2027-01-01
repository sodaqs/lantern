// The background jobs: what each kind does on its worker, and what becomes of its result on the main thread.

function void Prog__RunJob(P_Job *job)
{
    const Prog_JobType *type = job->type;
    ProfileCall(type->name, type->run(job));
}

// A new job of `type` for the panel `owner`, or Prog_JobOwner_Window. Its input is made in its arena, with every string copied, as what the state
// has can be cleared while a worker reads it; then P_JobSubmit hands it over, and its input may only be read.
function P_Job *Prog_JobCreate(Prog_State *state, const Prog_JobType *type, u64 owner)
{
    P_Job *result = P_JobCreate(&state->queues[type->queue], Prog__RunJob);
    result->type = type;
    result->owner = owner;
    return result;
}

// The next job that is done, of the quick ones first.
function P_Job *Prog__NextDone(Prog_State *state)
{
    P_Job *result = NULL;
    for (u32 i = 0; i < Prog_Queue_Count && !result; ++i) result = P_JobTakeCompleted(&state->queues[i]);
    return result;
}

// Gives a finished job back to who asked for it: to its panel, or once that is closed, only for the state to let go of it. True when what is
// shown changed.
function b32 Prog__TakeJob(Prog_State *state, P_Job *job)
{
    const Prog_JobType *type = job->type;
    b32 result = false;
    u32 panel = job->owner == Prog_JobOwner_Window ? state->activePanel : Prog_PanelIndex(state, job->owner);
    if (panel != UINT32_MAX) {
        Prog_UsePanel(state, panel);
        result = type->done && type->done(state, job);
    } else if (type->gone) {
        type->gone(state, job);
    }
    P_JobRelease(job);
    return result;
}

function void Prog_DirectoryJob(P_Job *job)
{
    Prog_JobInput *input = job->input;
    if (input->kind == Prog_JobKind_Mount) {
        P_ServerReply *result = ArenaPushStruct(&job->arena, P_ServerReply);
        *result = P_ServerConnect(&job->arena, input->login, &job->cancelToken);
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_SshHosts) {
        Prog_SshHostsJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerOpen) {
        Prog_ServerOpenJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_ServerSave) {
        Prog_ServerSaveJob(job);
        return;
    }
    if (input->kind == Prog_JobKind_PickKey) {
        String *picked = ArenaPushStruct(&job->arena, String);
        *picked = P_PickFile(&job->arena, input->name, input->path, S("*"));
        job->result = picked;
        return;
    }
    if (input->kind == Prog_JobKind_Fonts) {
        // Sorted by name, each family once, though a system lists some more than once.
        Prog_FontsListed *result = ArenaPushStruct(&job->arena, Prog_FontsListed);
        // Inter, which Lantern carries, whether the system has it or not.
        ArrayStr found = PlatformFontFamilies(&job->arena);
        String *names = ArenaPushArray(&job->arena, found.header.count + 1, String);
        u64 count = 0;
        for (u64 i = 0; i <= found.header.count; ++i) {
            String name = i < found.header.count ? found.v[i] : Prog_DefaultFont;
            u64 at = count;
            while (at && Prog_CompareNames(names[at - 1], name) > 0) --at;
            if ((at && Prog_EqualFolded(names[at - 1], name)) || !name.length || name.value[0] == '@') continue;
            MemMove(&names[at + 1], &names[at], (count - at) * sizeof(String));
            names[at] = name;
            ++count;
        }
        result->names = names;
        result->count = count;
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_UpdateCheck) {
        // With curl, which comes with Windows 10 and later and with Linux desktops; what it found is kept for the next runs.
        Prog_LatestRelease *result = ArenaPushStruct(&job->arena, Prog_LatestRelease);
        String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("20"), S("-H"), S("Accept: application/vnd.github+json"), S("-H"), S("User-Agent: Lantern"), input->name };
        String answer = {0};
        if (P_RunCommand(&job->arena, Prog_ParentPath(input->path), arguments, CArrayCount(arguments), 30000, &answer, false)) *result = Prog_ParseRelease(&job->arena, answer);
        if (result->fetched) {
            result->notify = Prog_VersionNewer(result->version, S(LANTERN_VERSION)) && !StrIsEqual(result->version, input->newName);
            P_WriteFile(&job->arena, input->path, Prog_UpdateText(&job->arena, P_NowUnix(), result, result->notify ? result->version : input->newName));
        }
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_UpdateInstall) {
        // The archive comes down into a folder in this run's own, and the executable in it takes the running one's place.
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        String run = P_RunFolder(&job->arena), created = {0};
        *error = run.length ? P_CreateItem(&job->arena, run, NoTr("Update"), true, &created) : (P_FileError){ 1, TrMark("There is no folder to download into.") };
        String folder = Prog_JoinPath(&job->arena, run, created), archive = Prog_JoinPath(&job->arena, folder, Prog_FolderName(input->name)), output = {0};
        String arguments[] = { S("curl"), S("-fsSL"), S("--max-time"), S("600"), S("-o"), archive, input->name };
        if (!error->code && !P_RunCommand(&job->arena, folder, arguments, CArrayCount(arguments), 660000, &output, true)) *error = (P_FileError){ 1, TrMark("The download failed.") };
#if defined(_WIN32)
        String inner = {0}, name = S("Lantern.exe");
#else
        String inner = StrFormat(&job->arena, "lantern-%S", input->newName), name = S("lantern");
#endif
        if (!error->code) *error = P_ExtractArchive(&job->arena, archive, inner, &name, 1, folder, NULL, &job->cancelToken);
        String executable = Prog_JoinPath(&job->arena, folder, name);
        if (!error->code && !P_PathExists(executable)) *error = (P_FileError){ 1, TrMark("The download holds no Lantern for this system.") };
        if (!error->code) *error = P_ReplaceExecutable(&job->arena, input->path, executable);
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Save) {
        P_FileError *error = ArenaPushStruct(&job->arena, P_FileError);
        *error = P_WriteFile(&job->arena, input->path, input->name);
        job->result = error;
        return;
    }
    if (input->kind == Prog_JobKind_Programs) {
        b8 *found = ArenaPushArray(&job->arena, 2, b8);
        found[0] = P_ProgramFound(S("ffmpeg")) > 0;
        found[1] = P_ProgramFound(S("aria2-next")) > 0;
        job->result = found;
        return;
    }
    if (input->kind == Prog_JobKind_TorrentProgress) {
        Prog_TorrentProgress *result = ArenaPushStruct(&job->arena, Prog_TorrentProgress);
        result->done = ArenaPushArray(&job->arena, input->pathCount + 1, u64);
        result->exists = ArenaPushArray(&job->arena, input->pathCount + 1, b8);
        String resume = {0};
        result->under = input->path.length && P_ReadFile(&job->arena, input->path, &resume) && Prog_TorrentResumeDone(resume, input->sizes, input->pathCount, result->done);
        for (u64 i = 0; !result->under && i < input->pathCount; ++i) result->exists[i] = (b8)P_PathExists(input->paths[i]);
        job->result = result;
        return;
    }
    if (input->kind == Prog_JobKind_LongPaths) {
        P_SetLongPaths(input->confirm);
        return;
    }
}

function b32 Prog_TakeCompletions(Prog_State *state)
{
    b32 changed = false;
    u64 now = PlatformNowMicroseconds();
    Prog_EnsurePanel(state);
    // Saved settings apply at once.
    // The index is written into the same folder while a walk goes on, so only a change to the settings or the schemes applies them again.
    if (P_DirectoryWatchTakeChanged(&state->configWatch)) {
        // A language file made or taken away there changes the Language choices.
        Prog_ListLanguages(state);
        Scratch scratch = GetScratch();
        String text = {0};
        if (Prog_SettingsHash(state, &text, scratch.arena) != state->settingsHash) {
            Prog_ReloadSettingsFile(state);
            changed = true;
        }
        ReleaseScratch(scratch);
    }
    changed |= Prog_PanelsTick(state, now);
    // GitHub is asked for a newer release at most once a day, by the main window.
    if (state->checkUpdates && !state->opening && !state->separateWindow && !state->updateJob && state->cacheDirectory.length && P_NowUnix() - state->updateChecked >= 86400) {
        Prog_CheckForUpdates(state, false);
    }
    // A new version in place starts, as this one quits, once the copies and downloads under way are done.
    if (state->updateReady) {
        b32 busy = false;
        for (u32 i = 0; i < Prog_TransferSlots; ++i) busy |= state->transfers[i].job != NULL;
        busy |= Prog_OpenedUnsent(state, NULL) != 0;
        if (!busy) {
            state->updateReady = false;
            P_FileError error = P_Restart(&state->frameArena, state->updateExecutable);
            if (error.code) Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't start the new Lantern"), error.message);
            else PlatformWindowClose();
        }
    }
    Prog_TreeUpdate(state);
    Prog_PlacesTick(state, now);
    Prog_IndexTick(state, now);
    changed |= Prog_ServersTick(state, now);
    changed |= Prog_OpenedTick(state, now);
    for (P_Job *job; (job = Prog__NextDone(state)) != NULL;) {
        if (job->type) {
            changed |= Prog__TakeJob(state, job);
            continue;
        }
        Prog_JobInput *input = job->input;
        // Results about a panel's folder go to that panel, and are dropped once it is closed.
        b32 windowWide = input->kind == Prog_JobKind_TorrentProgress || input->kind == Prog_JobKind_Icons || input->kind == Prog_JobKind_Save || input->kind == Prog_JobKind_LongPaths ||
                         input->kind == Prog_JobKind_Fonts;
        u32 owner = windowWide || !input->panel ? state->activePanel : Prog_PanelIndex(state, input->panel);
        // What the window keeps of a job, a transfer card, the pull button or the fetch under way, lets go of it first.
        // One whose panel is closed then leaves none of them behind.
        for (u32 i = 0; i < Prog_TransferSlots; ++i) if (state->transfers[i].job == job) state->transfers[i].job = NULL;
        if (state->torrentProgressJob == job) state->torrentProgressJob = NULL;
        if (owner == UINT32_MAX) {
            P_JobRelease(job);
            continue;
        }
        Prog_UsePanel(state, owner);
        if (input->kind == Prog_JobKind_Icons) {
            Prog__TakeIcons(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_Mount) {
            Prog_ServerReplied(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_SshHosts) {
            if (state->sshJob == job) state->sshJob = NULL;
            if (job->result) {
                ArenaRelease(&state->sshArena);
                state->sshArena = job->arena;
                job->arena = (Arena){0};
                state->sshHosts = *(Prog_SshHosts *)job->result;
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_ServerOpen) {
            Prog_ServerFileOpened(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_ServerSave) {
            Prog_ServerFileSaved(state, job);
            changed = true;
        } else if (input->kind == Prog_JobKind_PickKey) {
            if (state->serverKeyJob == job) state->serverKeyJob = NULL;
            const String *picked = job->result;
            if (picked && picked->length) Prog_ServerKeyPicked(state, *picked);
            changed = true;
        } else if (input->kind == Prog_JobKind_Fonts) {
            if (state->fontsJob == job) state->fontsJob = NULL;
            if (job->result && !P_IsCancelled(&job->cancelToken)) {
                ArenaRelease(&state->fontsArena);
                state->fontsArena = job->arena;
                job->arena = (Arena){0};
                const Prog_FontsListed *listed = job->result;
                state->fontNames = listed->names;
                state->fontCount = listed->count;
                // The picker, open meanwhile, goes to the family the option has.
                if (state->paletteOpen && state->paletteMode == Prog_PaletteMode_Fonts && !state->palette.length) Prog_OpenFontPicker(state, (Prog_Option)state->fontOption);
                changed = true;
            }
        } else if (input->kind == Prog_JobKind_UpdateCheck) {
            if (state->updateJob == job) state->updateJob = NULL;
            Prog_LatestRelease *release = job->result;
            b32 manual = state->updateManual;
            state->updateManual = false;
            if (release && release->fetched) {
                // What the job kept, now here: the release while it is newer, and the version offered last.
                b32 newer = Prog_VersionNewer(release->version, S(LANTERN_VERSION));
                String shown = StrCopy(&state->frameArena, release->notify ? release->version : state->updateShown);
                ArenaClear(&state->updateArena);
                state->updateShown = StrCopy(&state->updateArena, shown);
                state->update = !newer ? (Prog_LatestRelease){0} : (Prog_LatestRelease){ StrCopy(&state->updateArena, release->version), StrCopy(&state->updateArena, release->page),
                                                                              StrCopy(&state->updateArena, release->asset), true, false };
                if (newer && (release->notify || manual)) {
                    b32 own = release->asset.length != 0;
                    Prog_NotifyAction(state, Prog_NoticeKind_Info, S("update.available"), StrFormat(&state->frameArena, TrF("Lantern %S is out"), release->version),
                                      own ? Tr("Update downloads it and starts Lantern again in it, with the panels and tabs as they are.") : Tr("Its page has the downloads."),
                                      Prog_CommandKind_UpdateInstall, own ? Tr("Update") : Tr("Open Page"));
                } else if (manual && !newer) {
                    Prog_Notify(state, Prog_NoticeKind_Info, S("update.none"), Tr("Lantern is up to date"), StrFormat(&state->frameArena, TrF("%S is the latest version."), S(LANTERN_VERSION)));
                }
            } else if (manual) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't check for updates"), Tr("GitHub did not answer, or curl is missing."));
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_UpdateInstall) {
            if (state->updateJob == job) state->updateJob = NULL;
            state->updateInstalling = false;
            P_FileError *error = job->result;
            if (error && !error->code) {
                state->updateExecutable = StrCopy(&state->updateArena, input->path);
                state->updateReady = true;
            } else {
                Prog_Notify(state, Prog_NoticeKind_Error, S("update.failed"), Tr("Couldn't update Lantern"), error ? Prog_Tr(error->message) : (String){0});
            }
            changed = true;
        } else if (input->kind == Prog_JobKind_Save) {
            P_FileError *error = job->result;
            if (error && error->code) {
                Prog_Notify(state, Prog_NoticeKind_Error, S("save.failed"), StrFormat(&state->frameArena, TrF("Couldn't save \"%S\""), Prog_FolderName(input->path)), error->message);
                changed = true;
            }
            u32 slot = Prog__SaveSlot(Prog_EntryLeaf(input->path));
            P_Job *next = state->saveNext[slot];
            state->saveNext[slot] = NULL;
            state->saving[slot] = next != NULL;
            if (next) P_JobSubmit(next);
        } else if (input->kind == Prog_JobKind_LongPaths) {
            state->longPaths = P_LongPathsEnabled();
            state->longPathsSetting = false;
        } else if (input->kind == Prog_JobKind_Programs) {
            const b8 *found = job->result;
            if (found) state->hasFfmpeg = found[0], state->hasAria2Next = found[1], changed = true;
        } else if (input->kind == Prog_JobKind_TorrentProgress) {
            // For the torrent the inspector still shows: by its download under way, else whole where its files are there, of those ticked, as
            // an earlier choice may have left pieces of the others; unknown while none of them is.
            const Prog_TorrentProgress *result = job->result;
            u32 count = state->torrent.fileCount;
            if (result && StrIsEqual(input->name, state->previewPath) && count == input->pathCount && state->torrentSkip) {
                b32 any = result->under;
                for (u32 i = 0; !any && i < count; ++i) any = result->exists[i] && !state->torrent.files[i].pad;
                if (any && !state->torrentDone) state->torrentDone = ArenaPushArray(&state->previewArena, count, u64);
                for (u32 i = 0; any && i < count; ++i) {
                    state->torrentDone[i] = result->under ? result->done[i] : result->exists[i] && !state->torrentSkip[i] ? state->torrent.files[i].size : 0;
                }
                changed = true;
            }
        }
        P_JobRelease(job);
    }
    Prog_GitTick(state, now);
    Prog_PollTorrentProgress(state);
    // A video shown in the inspector plays by itself once its still and its details are in, and ffmpeg is known to be there.
    Prog_LookUpPrograms(state);
    Prog_AutoplayVideo(state);
    return changed;
}

// The fill of a box floating over the window, such as the palette: the background, or the menus' fill where a translucent theme leaves it clear,
// so that what is under the box does not show through.
// Asks for a frame at `at` without input, the earliest of those asked for in a frame.
function void Prog_WakeAt(Prog_State *state, u64 at)
{
    state->wakeAt = state->wakeAt ? Min(state->wakeAt, at) : at;
}

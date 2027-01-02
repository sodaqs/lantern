// The sidebar: its groups, its filter, its foot and the edge that sets its width.

// The folders under the tree's folder `node`, a step in at `depth`, while it is unfolded, easing open and shut as a group does, none while the sidebar's filter finds items by name.
// Only the rows in sight get blocks, those above and below a space of their height.
function void Prog__SidebarTree(Prog_State *state, u32 node, u32 depth, const Prog_Metrics *m)
{
    if (node >= state->sidebar.treeNodes.header.count || state->sidebar.filter.length || depth >= 64) return;
    b32 open = state->sidebar.treeNodes.v[node].open;
    UI_Key key = Prog__TreeBodyKey(state, node, depth);
    UI_Block *last = UI_Find(key);
    // Its rows as the last layout had them, folders inside easing open or shut included; the first time, as they will be.
    f32 full = last ? last->contentSize.y : (f32)Prog__TreeRows(state, node) * m->row;
    f32 shown = UI_Animate(UI_KeyFromStr(key, S("Shown")), open ? 1.0f : 0.0f, open ? 1.0f : 0.0f);
    if (shown == (open ? 1.0f : 0.0f)) state->sidebar.treeNodes.v[node].easing = false;
    if (!open && shown <= 0) return;
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(shown >= 1 ? UI_Fill() : UI_Pixels(floorf(full * shown + 0.5f)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *body = UI_AddBlockFromKey(key, UI_Flag_Clip);
    // Where the rows are on the screen, from the last layout; a new body starts at the sidebar's top.
    UI_Block *sidebar = UI_Find(UI_KeyFromStr(0, S("Sidebar")));
    f32 top = sidebar ? sidebar->rect.y0 : 0, bottom = sidebar ? sidebar->rect.y1 : 1e9f, y = last ? last->rect.y0 : top, skipped = 0;
    UI_Parent(body) {
        for (u32 i = 0; i < state->sidebar.treeNodes.v[node].childCount; ++i) {
            u32 child = state->sidebar.treeNodes.v[node].children[i];
            const Prog_TreeNode *folder = &state->sidebar.treeNodes.v[child];
            if (!Prog__TreeShows(state, folder)) continue;
            f32 height = m->row + Prog__TreeBodyHeight(state, child, depth + 1, m->row);
            // The way down to the folder shown is built out of sight too, while it is to scroll into sight.
            // With the keyboard in the sidebar every row is built, for the arrows to go through.
            if ((y + height <= top || y >= bottom) && !(state->sidebar.treeReveal && Prog_UnderRoot(state->tab.directory.path, folder->path)) && !state->sidebar.keys) {
                skipped += height;
                y += height;
                continue;
            }
            if (skipped > 0) Prog_Spacer(UI_Flex(), UI_Pixels(skipped));
            skipped = 0;
            Prog__SidebarItem(state, Prog_Group_Tree, child | ((u64)(depth + 1) << 32), Prog_EntryLeaf(folder->path), folder->path, NULL, folder->hidden, m);
            Prog__SidebarTree(state, child, depth + 1, m);
            y += height;
        }
        if (skipped > 0) Prog_Spacer(UI_Flex(), UI_Pixels(skipped));
    }
}

// The box for a group's items, which eases open and shut over its whole height, that of its items in the last frame; null while it is shut,
// when the items need no blocks.
function UI_Block *Prog__GroupBody(Prog_State *state, Prog_Group group, const Prog_Metrics *m)
{
    // A filter shows what it finds in every group, unless folded while it does.
    b32 open = Prog_GroupShown(state, group);
    UI_Key key = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GroupBody/%u", (u32)group));
    UI_Block *last = UI_Find(key);
    f32 full = last ? last->contentSize.y : 0;
    UI_Key shownKey = UI_KeyFromStr(key, S("Shown"));
    // Opened by a click, rather than open as the sidebar first shows, its items cascade in as it grows.
    b32 opening = open && UI_KeptOr(shownKey, 1) < 1;
    // Grown at a steady pace, eased out, quicker than the usual approach.
    f32 steady = UI_Steady(shownKey, open ? 1.0f : 0.0f, 0.08f), shown = 1 - (1 - steady) * (1 - steady) * (1 - steady);
    if (!open && shown <= 0) return NULL;
    // Its keys are kept only while it runs, so that it ends for good and frees them.
    UI_Key cascadeKey = UI_KeyFromStr(key, S("Cascade")), sinceKey = UI_KeyFromStr(key, S("Since"));
    if (open && (UI_Kept(cascadeKey) > 0 || (opening && UI->animate))) {
        u32 rows = last ? last->childCount : 0;
        f32 seconds = (f32)(UI->nowMicroseconds - Min(UI->nowMicroseconds, UI_SinceStart(sinceKey))) / 1e6f + 1e-6f;
        if (seconds < UI_CascadeSeconds(rows)) {
            UI_Animate(cascadeKey, 1, 1);
            UI_TimeSince(sinceKey);
            UI_SetNextCascade(seconds);
            UI_KeepAnimating();
        }
    }
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(shown >= 1 ? UI_Fill() : UI_Pixels(floorf(full * shown + 0.5f)));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    return UI_AddBlockFromKey(key, UI_Flag_Clip);
}

// Whether the Quick Access filter leaves the sidebar the item named `name`.
function b32 Prog__SidebarFinds(const Prog_State *state, String name)
{
    return !state->sidebar.filter.length || Prog_FilterMatchEither(name, Prog_EditText(&state->sidebar.filter), NULL);
}

// The Quick Access filter's box over the sections: a press starts filtering, and while it holds text a button clears it.
function void Prog__SidebarFilterBox(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 strip = Prog_StripHeight(m);
    UI_SetNextPrefWidth(UI_Flex());
    UI_SetNextPrefHeight(UI_Pixels(strip));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
    UI_Block *filter = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SidebarFilter")), UI_Flag_LeftMouseClickable);
    UI_Interaction press = UI_InteractionFromBlock(filter);
    if (press.pressed && !state->sidebar.filtering) Prog_QueueCommand(state, Prog_CommandKind_StartQuickAccessFilter, 0, 0, press.pressOrder);
    state->sidebar.filterRect = filter->rect;
    UI_Parent(filter) {
        // The glass and the text line up with the groups' icons and titles under them.
        Prog_Spacer(UI_Pixels(floorf(8.0f * m->scale + 0.5f)), UI_Pixels(strip));
        Prog_SearchIcon(floorf(m->line * 1.5f) - floorf(2.4f * m->scale + 0.5f), strip, theme->textDim, 0, 0, m);
        f32 pad = 0;
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(strip));
        UI_Block *text = UI_AddBlock(UI_Flag_Clip);
        UI_Parent(text) {
            f32 top = floorf((strip - m->line) * 0.5f);
            if (!state->sidebar.filter.length) {
                UI_SetNextFloatingOffset((UI_Vec2){ pad, top });
                UI_SetNextPrefHeight(UI_Pixels(m->line));
                UI_SetNextColors((UI_Colors){ .text = theme->textDim });
                UI_SetNextText(Tr("Filter..."));
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
            }
            if (state->sidebar.filter.length || state->sidebar.filtering) Prog_EditContents(&state->sidebar.filter, pad, top, state->sidebar.filtering, m);
        }
        if (state->sidebar.filter.length) {
            UI_Interaction clear = Prog_TextButton(S("SidebarFilterClear"), Icon_X, m->icons, UI_Pixels(floorf(24.0f * m->scale + 0.5f)), strip, 0, theme->textDim, theme->text,
                                                   theme->iconDisabled, true, m);
            if (clear.clicked) Prog_QueueCommand(state, Prog_CommandKind_QuickAccessFilterCancel, 0, 0, clear.clickOrder);
        }
        // A line across the whole sidebar under the box, level with the toolbar's.
        f32 side = Prog_SidebarPad(m);
        UI_SetNextFloatingOffset((UI_Vec2){ -side, strip - m->separator });
        UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
        UI_SetNextPrefHeight(UI_Pixels(m->separator));
        UI_SetNextColors((UI_Colors){ .background = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
}

// Quick Access: recently shown folders, bookmarks, drives and the user's folders, each under a title that opens and closes it. A filter leaves
// each section the items whose names it finds, and the sections without any out.
function void Prog__Sidebar(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    // Its rows a control tall and a few pixels apart, as Sonora's are: each row's slot takes the room between them too.
    Prog_Metrics own = *m;
    own.row = m->row + Prog__SidebarRowGap(m);
    m = &own;
    state->sidebar.placesWanted = true;
    UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
    UI_SetNextPrefHeight(UI_Flex());
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_SetNextChildrenPadding((UI_Padding){ Prog_SidebarPad(m), 0, Prog_SidebarPad(m), m->gap });
    // The chrome's color, which the title bar over it has too.
    UI_SetNextColors((UI_Colors){ .background = theme->caption });
    UI_SetNextEdgeFade(floorf(m->row * 0.75f));
    UI_Block *sidebar =UI_AddBlockFromKey(UI_KeyFromStr(0, S("Sidebar")), UI_Flag_DrawBackground | UI_Flag_Clip | UI_Flag_Scrollable | UI_Flag_RightMouseClickable);
    // The row the keyboard is on settles on one the last build laid out, before this build lays them out again.
    u32 settled = state->sidebar.keys ? Prog__SidebarAt(state) : UINT32_MAX;
    if (settled != UINT32_MAX) Prog__SidebarHold(state, settled);
    ArenaClear(&state->sidebar.stopArena);
    if (!state->sidebar.filter.length) state->sidebar.groupsFilterFolded = 0;
    state->sidebar.stops = NULL;
    state->sidebar.stopCount = state->sidebar.stopRoom = 0;
    state->sidebar.rect = sidebar->rect;
    // The rename a slow click asked for starts once the double-click time passed without another press.
    if (state->sidebar.renameAt && UI->lastPressTime != state->sidebar.renamePress) {
        state->sidebar.renameAt = 0;
    } else if (state->sidebar.renameAt && UI->nowMicroseconds >= state->sidebar.renameAt) {
        Prog_QueueCommand(state, Prog_CommandKind_SidebarRename, state->sidebar.renameGroup - 1, 0, 0)->target = state->sidebar.renameIndex;
        state->sidebar.renameAt = 0;
    } else if (state->sidebar.renameAt) {
        Prog_WakeAt(state, state->sidebar.renameAt);
    }
    // A right click on its empty space, where no group or place takes it, opens the sidebar's own menu.
    UI_Interaction background = UI_InteractionFromBlock(sidebar);
    if (background.pressed && background.button == MouseButton_Right) Prog_QueueCommand(state, Prog_CommandKind_SidebarBackgroundMenu, 0, 0, background.pressOrder)->at = UI->mouse;
    // The folder the tree unfolded to scrolls into sight only while Storage is open and nothing is filtered, rather than whenever that is next so.
    if (state->sidebar.treeReveal && (!Prog_GroupOpen(state, Prog_Group_Storage) || state->sidebar.filter.length)) state->sidebar.treeReveal = false;
    UI_Parent(sidebar) {
        if (state->options.showSidebarFilter || state->sidebar.filtering || state->sidebar.filter.length) Prog__SidebarFilterBox(state, m);
        // The groups, in the order they were put in.
        // A group's title dragged opens a gap, easing, where it would go, as the bookmarks do for a folder dragged among them.
        f32 groupApart = floorf(12.8f * m->scale + 0.5f), groupGaps[Prog_SidebarGroupMax + 1] = {0};
        for (u32 n = 0; n <= Prog_SidebarGroupCount(state) && n <= Prog_SidebarGroupMax; ++n) {
            UI_Key gapKey = UI_KeyFromStr(0, StrFormat(&state->frameArena, "GroupGap/%u", n));
            f32 target = state->sidebar.groupDrag && state->sidebar.groupGap == n + 1 ? groupApart : 0;
            if (target != 0 || UI_Kept(gapKey) != 0) groupGaps[n] = floorf(UI_Animate(gapKey, target, 0) + 0.5f);
        }
        for (u32 n = 0; n <= Prog_SidebarGroupCount(state); ++n) {
            if (groupGaps[n] > 0) Prog_Spacer(UI_Flex(), UI_Pixels(groupGaps[n]));
            if (n == Prog_SidebarGroupCount(state)) break;
            u32 id = Prog_SidebarGroupAt(state, n);
            switch (id) {
                case Prog_Group_Recents: {
                    u64 indices[Prog_ShownRecentCount];
                    u32 shown = 0, listed = Prog_ShownRecents(state, indices);
                    for (u32 n = 0; n < listed; ++n) if (Prog__SidebarFinds(state, Prog_PathName(state, state->browser.recents.v[indices[n]]))) indices[shown++] = indices[n];
                    if (shown || !state->sidebar.filter.length) Prog__GroupTitle(state, Prog_Group_Recents, Tr("Recents"), m);
                    UI_Block *body = shown || !state->sidebar.filter.length ? Prog__GroupBody(state, Prog_Group_Recents, m) : NULL;
                    if (body) UI_Parent(body) {
                        // Each row eases to its place by its folder, so that one opened again travels up over the others while they move down to make
                        // room for it; a folder new to the list starts in its place.
                        f32 slid[Prog_ShownRecentCount], placed[Prog_ShownRecentCount];
                        for (u32 n = 0; n < shown; ++n) {
                            placed[n] = (f32)n * m->row;
                            slid[n] = UI_Animate(UI_KeyFromStr(0, StrFormat(&state->frameArena, "RecentY/%S", state->browser.recents.v[indices[n]])), placed[n], placed[n]);
                        }
                        Prog_Spacer(UI_Flex(), UI_Pixels((f32)shown * m->row));
                        // Open with none yet, it says so rather than showing nothing.
                        if (!shown) {
                            UI_Block *empty = Prog_Box(UI_Flex(), UI_Pixels(m->row), UI_Layout_Horizontal, (R_Color){0}, 0);
                            UI_Parent(empty) {
                                // In line with the folders' names, past where their icons are.
                                f32 indent = Prog_SidebarIndent(m) + (f32)state->icons.size + Prog_SidebarIconGap(m);
                                Prog_Spacer(UI_Pixels(indent), UI_Pixels(m->row));
                                Prog_Label(Tr("No recent folders yet"), UI_Flex(), m->row, 0, Prog_CurrentTheme()->textDim, 0);
                            }
                        }
                        for (u32 pass = 0; pass < 2; ++pass) {
                            for (u32 n = 0; n < shown; ++n) {
                                // Those rising are drawn last, over the rows they pass.
                                if ((slid[n] > placed[n] + 0.5f) != (pass == 1)) continue;
                                u64 i = indices[n];
                                String path = state->browser.recents.v[i];
                                Prog__SidebarItem(state, Prog_Group_Recents, i, Prog_PathName(state, path), path, NULL, Prog_RecentFaded(state, i), m);
                                UI_Block *row = body->last;
                                row->flags |= UI_Flag_Floating;
                                // Rounded rather than floored, or a row easing sits a pixel short through the tail of the ease and then jumps.
                                row->props.floatingOffset = (UI_Vec2){ 0, floorf(slid[n] + 0.5f) };
                            }
                        }
                        // The keyboard goes down them in their order, not the order they were drawn in.
                        Prog_SidebarStop *stops = state->sidebar.stopCount >= shown ? state->sidebar.stops + state->sidebar.stopCount - shown : NULL;
                        for (u32 n = 0; stops && n < shown; ++n) {
                            for (u32 k = n; k < shown; ++k) {
                                if (stops[k].index != indices[n]) continue;
                                Prog_SidebarStop swap = stops[n];
                                stops[n] = stops[k];
                                stops[k] = swap;
                                break;
                            }
                        }
                    }
                } break;
                case Prog_Group_Bookmarks: {
                    u64 count = state->sidebar.bookmarks.header.count, found = 0, pinnedCount = 0;
                    for (u64 i = 0; i < count; ++i) found += Prog__SidebarFinds(state, Prog_PathName(state, state->sidebar.bookmarks.v[i])) ? 1 : 0;
                    // Explorer's pinned folders follow the bookmarks' own, while the option shows them.
                    for (const P_Place *pinned; (pinned = Prog__PinnedBookmark(state, count + pinnedCount)); ++pinnedCount) found += Prog__SidebarFinds(state, pinned->name) ? 1 : 0;
                    if (found || !state->sidebar.filter.length) Prog__GroupTitle(state, Prog_Group_Bookmarks, Tr("Bookmarks"), m);
                    // A drag over the section pins its folders between the bookmarks the pointer is between, marked by a line there; the rects are the last layout's.
                    R_Rect title = sidebar->last ? sidebar->last->rect : (R_Rect){0}, zone = title;
                    u64 before = count;
                    f32 lineY = title.y1;
                    UI_Block *body = found || !state->sidebar.filter.length ? Prog__GroupBody(state, Prog_Group_Bookmarks, m) : NULL;
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < count; ++i) {
                            String path = state->sidebar.bookmarks.v[i];
                            if (!Prog__SidebarFinds(state, Prog_PathName(state, path))) continue;
                            // One whose folder is gone, renamed or deleted elsewhere or on a drive taken away, is faded rather than dropped.
                            b32 missing = false;
                            for (u64 j = 0; j < state->sidebar.missingBookmarks.header.count && !missing; ++j) missing = StrIsEqual(state->sidebar.missingBookmarks.v[j], path);
                            Prog__SidebarItem(state, Prog_Group_Bookmarks, i, Prog_PathName(state, path), path, NULL, missing, m);
                            R_Rect row = body->last->rect;
                            zone.y1 = row.y1;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                        // By the name Explorer shows; a drop over them goes after the bookmarks' own.
                        for (u64 k = 0; k < pinnedCount; ++k) {
                            const P_Place *pinned = Prog__PinnedBookmark(state, count + k);
                            if (!Prog__SidebarFinds(state, pinned->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Bookmarks, count + k, pinned->name, pinned->path, NULL, false, m);
                            zone.y1 = body->last->rect.y1;
                        }
                    }
                    // Not while filtering, which leaves bookmarks out from between the others.
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 && UI->mouse.y < zone.y1 && !state->sidebar.filter.length;
                    state->sidebar.bookmarkGap = P_DropPending() && inZone && !state->drop.place.length ? before + 1 : 0;
                    if (state->sidebar.bookmarkGap) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        // Floating offsets start inside the sidebar's padding.
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog_SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                    state->sidebar.bookmarkDropShown = state->sidebar.bookmarkGap;
                } break;
                case Prog_Group_Storage: {
                    u64 found = 0;
                    for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) found += Prog__SidebarFinds(state, state->sidebar.drives.v[i].name) ? 1 : 0;
                    for (u64 i = 0; Prog_SavedServer(state, i); ++i) found += Prog__SidebarFinds(state, Prog_SavedServer(state, i)->name) ? 1 : 0;
                    for (u64 i = 0; i < state->sidebar.shares.header.count; ++i) found += Prog__SidebarFinds(state, state->sidebar.shares.v[i].name) ? 1 : 0;
                    if (found || !state->sidebar.filter.length) Prog__GroupTitle(state, Prog_Group_Storage, Tr("Storage"), m);
                    UI_Block *body = found || !state->sidebar.filter.length ? Prog__GroupBody(state, Prog_Group_Storage, m) : NULL;
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < state->sidebar.drives.header.count; ++i) {
                            const P_Place *drive = &state->sidebar.drives.v[i];
                            if (!Prog__SidebarFinds(state, drive->name) || Prog_DriveIsServer(state, i)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, i, drive->name, drive->path, drive, false, m);
                            if (state->options.sidebarTree) Prog__SidebarTree(state, Prog_TreeNodeOf(state, drive->path, false), 0, m);
                        }
                        // Then the shares of the servers the network drives, the bookmarks and the recents are on, as drives.
                        for (u64 i = 0; i < state->sidebar.shares.header.count; ++i) {
                            const P_Place *share = &state->sidebar.shares.v[i];
                            if (!Prog__SidebarFinds(state, share->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, state->sidebar.drives.header.count + i, share->name, share->path, share, false, m);
                            if (state->options.sidebarTree) Prog__SidebarTree(state, Prog_TreeNodeOf(state, share->path, false), 0, m);
                        }
                        // And the servers connected to by their addresses.
                        for (u64 i = 0; Prog_SavedServer(state, i); ++i) {
                            const Prog_Server *server = Prog_SavedServer(state, i);
                            if (!Prog__SidebarFinds(state, server->name)) continue;
                            Prog__SidebarItem(state, Prog_Group_Storage, state->sidebar.drives.header.count + state->sidebar.shares.header.count + i, server->name, Prog_ServerPath(state, server), NULL, false, m);
                        }
                    }
                } break;
                case Prog_Group_Places: {
                    // Hidden places show only while asked for, faded, to show them again; a place dragged among the others is marked by a line where it goes.
                    u64 count = state->sidebar.places.header.count, found = 0;
                    for (u64 i = 0; i < count; ++i) {
                        const P_Place *place = &state->sidebar.places.v[i];
                        found += Prog__SidebarFinds(state, place->name) && (state->sidebar.placesShowHidden || !Prog_PlaceHidden(state, place->path)) ? 1 : 0;
                    }
                    if (found || !state->sidebar.filter.length) Prog__GroupTitle(state, Prog_Group_Places, Tr("Places"), m);
                    UI_Block *body = found || !state->sidebar.filter.length ? Prog__GroupBody(state, Prog_Group_Places, m) : NULL;
                    u64 before = count;
                    f32 lineY = 0;
                    R_Rect zone = {0};
                    if (body) UI_Parent(body) {
                        for (u64 i = 0; i < count; ++i) {
                            const P_Place *place = &state->sidebar.places.v[i];
                            b32 hidden = Prog_PlaceHidden(state, place->path);
                            if ((hidden && !state->sidebar.placesShowHidden) || !Prog__SidebarFinds(state, place->name)) continue;
                            b32 named = StrIsEqual(place->path, Prog_ThisPC) || StrIsEqual(place->path, P_NetworkFolder());
                            Prog__SidebarItem(state, Prog_Group_Places, i, named ? Prog_PathName(state, place->path) : place->name, place->path, NULL, hidden, m);
                            R_Rect row = body->last->rect;
                            zone = zone.y1 > zone.y0 ? (R_Rect){ zone.x0, zone.y0, zone.x1, row.y1 } : row;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                    }
                    // Only over the places, and not while filtering, which leaves some out from between the others.
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 - m->row * 0.5f && UI->mouse.y < zone.y1 + m->row * 0.5f;
                    if (state->sidebar.dragGroup == Prog_Group_Places + 1) state->sidebar.gap = state->sidebar.drag && body && inZone && !state->sidebar.filter.length ? before + 1 : 0;
                    if (state->sidebar.dragGroup == Prog_Group_Places + 1 && state->sidebar.gap && lineY > 0) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog_SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                } break;
                default: {
                    // A group of the user's: its folders, which folders dragged onto it from anywhere join and which move by dragging, with a line
                    // where one would go; empty, it says so.
                    u32 own = id - Prog_Group_Count;
                    if (own >= state->sidebar.userGroupCount) break;
                    const Prog_UserGroup *userGroup = &state->sidebar.userGroups[own];
                    u64 count = userGroup->folders.header.count, found = 0;
                    for (u64 i = 0; i < count; ++i) found += Prog__SidebarFinds(state, Prog_PathName(state, userGroup->folders.v[i])) ? 1 : 0;
                    if (!found && state->sidebar.filter.length) break;
                    Prog__GroupTitle(state, (Prog_Group)id, userGroup->name, m);
                    R_Rect zone = sidebar->last ? sidebar->last->rect : (R_Rect){0};
                    UI_Block *body = Prog__GroupBody(state, (Prog_Group)id, m);
                    u64 before = count;
                    f32 lineY = zone.y1;
                    if (body) UI_Parent(body) {
                        if (!count) Prog_Label(Tr("Drag folders here"), UI_Flex(), m->row, Prog_SidebarIndent(m), theme->textDim, 0);
                        for (u64 i = 0; i < count; ++i) {
                            String path = userGroup->folders.v[i];
                            if (!Prog__SidebarFinds(state, Prog_PathName(state, path))) continue;
                            Prog__SidebarItem(state, (Prog_Group)id, i, Prog_PathName(state, path), path, NULL, false, m);
                            R_Rect row = body->last->rect;
                            if (before == count && UI->mouse.y < (row.y0 + row.y1) * 0.5f) {
                                before = i;
                                lineY = row.y0;
                            } else if (before == count) {
                                lineY = row.y1;
                            }
                        }
                        zone.y1 = MaxF32(zone.y1, body->rect.y1);
                    }
                    b32 inZone = UI->mouse.x >= sidebar->rect.x0 && UI->mouse.x < sidebar->rect.x1 && UI->mouse.y >= zone.y0 && UI->mouse.y < zone.y1 && !state->sidebar.filter.length;
                    b32 dragging = state->sidebar.drag && state->sidebar.dragGroup == id + 1, dropping = P_DropPending() && !state->drop.place.length && inZone;
                    if (dragging) state->sidebar.gap = inZone ? before + 1 : 0;
                    if (dropping) {
                        state->sidebar.userGroupDropShown = before + 1;
                        state->sidebar.userGroupDropShownIn = own + 1;
                    }
                    if ((dragging && inZone) || dropping) {
                        f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                        UI_SetNextFloatingOffset((UI_Vec2){ left - Prog_SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                        UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                        UI_SetNextPrefHeight(UI_Pixels(thickness));
                        UI_SetNextColors((UI_Colors){ .background = theme->accent });
                        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
                    }
                } break;
            }
        }
        // Enter or Down in the filter's box, on what this build found.
        Prog__SidebarSettlePending(state);
        // A group's title dragged goes before the group whose upper half the pointer is over, or last, marked by a line there.
        // One whose press the system took away ends without a move.
        if (state->sidebar.groupDrag && !UI->activeKey) state->sidebar.groupDrag = state->sidebar.groupGap = 0;
        if (state->sidebar.groupDrag) {
            u32 count = Prog_SidebarGroupCount(state), before = count;
            f32 end = sidebar->rect.y0 + sidebar->contentSize.y - sidebar->scrollShown.y - groupGaps[Min(count, (u32)Prog_SidebarGroupMax)];
            f32 lineY = end + groupGaps[Min(count, (u32)Prog_SidebarGroupMax)] * 0.5f;
            for (u32 n = 0; n < count && before == count; ++n) {
                f32 top = state->sidebar.groupTops[Prog_SidebarGroupAt(state, n)], next = n + 1 < count ? state->sidebar.groupTops[Prog_SidebarGroupAt(state, n + 1)] : end;
                if (UI->mouse.y < (top + next) * 0.5f) {
                    before = n;
                    lineY = top - groupGaps[n] * 0.5f;
                }
            }
            // Just above or below itself it stays where it is, so neither is offered.
            u32 at = count;
            for (u32 n = 0; n < count; ++n) if (Prog_SidebarGroupAt(state, n) == state->sidebar.groupDrag - 1) at = n;
            state->sidebar.groupGap = before == at || before == at + 1 ? 0 : before + 1;
            if (state->sidebar.groupGap) {
                f32 thickness = MaxF32(2, floorf(2 * m->scale)), left = floorf(12.0f * m->scale + 0.5f), right = floorf(14.4f * m->scale + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ left - Prog_SidebarPad(m), floorf(lineY) - sidebar->rect.y0 });
                UI_SetNextPrefWidth(UI_Pixels(sidebar->rect.x1 - sidebar->rect.x0 - left - right));
                UI_SetNextPrefHeight(UI_Pixels(thickness));
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
        }
    }
}

// The sidebar's foot, under its list and its cards: the Settings row, which opens the Settings screen, lit while it shows and with a dot
// while a newer version waits, and the command palette's button beside it, as Sonora has its settings at the foot of its sidebar.
function void Prog__SidebarFooter(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 s = m->scale, pad = Prog_SidebarPad(m), row = m->row, gap = floorf(4.0f * s + 0.5f);
    UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
    UI_SetNextPrefHeight(UI_Pixels(Prog_SidebarFooterHeight(m)));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_SetNextChildrenPadding((UI_Padding){ pad, floorf(8.0f * s + 0.5f), pad, floorf(10.0f * s + 0.5f) });
    UI_Parent(UI_AddBlock(0)) {
        UI_Key key = UI_KeyFromStr(0, S("SidebarSettings"));
        b32 open = state->settings.open, hot = UI->hotKey == key;
        R_Color wash = Prog_ButtonWash(key, hot, UI->activeKey == key, theme->selection);
        UI_SetNextPrefWidth(UI_Flex());
        UI_SetNextPrefHeight(UI_Pixels(row));
        UI_SetNextChildrenLayout(UI_Layout_Horizontal);
        UI_SetNextChildrenAlignment((UI_Vec2){ 0, 0.5f });
        UI_SetNextChildrenPadding((UI_Padding){ Prog_SidebarIndent(m), 0, 0, 0 });
        UI_SetNextCornerRadius(Prog_ButtonRadius(m));
        UI_SetNextColors((UI_Colors){ .background = open ? theme->selection : wash });
        UI_Block *button = UI_AddBlockFromKey(key, UI_Flag_LeftMouseClickable | UI_Flag_DrawBackground | UI_Flag_Clip);
        UI_Interaction click = UI_InteractionFromBlock(button);
        if (click.clicked) Prog_QueueCommand(state, Prog_CommandKind_OpenOptions, 0, 0, click.clickOrder);
        Prog_NoteTooltip(state, Prog_CommandKind_OpenOptions, (String){0});
        UI_Parent(button) {
            f32 glyph = floorf(16.0f * s + 0.5f);
            R_Color ink = open ? theme->contentSelection : hot ? theme->text : theme->textDim;
            Prog_IconBlock(Icon_Settings, glyph, row, open ? theme->contentSelection : hot ? theme->text : theme->icon, 0.5f, m);
            // A dot in the accent color over the gear's corner while a newer version waits, which the About page offers.
            if (state->updates.latest.version.length) {
                f32 dot = floorf(6.0f * s + 0.5f);
                UI_SetNextFloatingOffset((UI_Vec2){ Prog_SidebarIndent(m) + glyph - floorf(dot * 0.6f), floorf((row - glyph) * 0.5f) - floorf(dot * 0.3f) });
                UI_SetNextPrefWidth(UI_Pixels(dot));
                UI_SetNextPrefHeight(UI_Pixels(dot));
                UI_SetNextCornerRadius(dot * 0.5f);
                UI_SetNextColors((UI_Colors){ .background = theme->accent });
                UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
            }
            Prog_Spacer(UI_Pixels(floorf(10.0f * s + 0.5f)), UI_Pixels(row));
            Prog_Label(Prog_CommandLabel(Prog_CommandKind_OpenOptions), UI_Flex(), row, 0, ink, 0);
        }
        Prog_Spacer(UI_Pixels(gap), UI_Pixels(row));
        UI_Interaction palette = Prog_TextButton(S("SidebarPalette"), Icon_Terminal, m->icons, UI_Pixels(row), row, 0, theme->icon, theme->text, theme->iconDisabled, true, m);
        if (palette.clicked) Prog_QueueCommand(state, Prog_CommandKind_CommandPalette, 0, 0, palette.clickOrder);
        Prog_NoteTooltip(state, Prog_CommandKind_CommandPalette, (String){0});
    }
}

// The sidebar with, above it in the title bar, its button at its right edge over the strip line.
function void Prog_SidebarColumn(Prog_State *state, f32 width, f32 height, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Vertical);
    UI_Block *column = UI_AddBlock(0);
    UI_Parent(column) {
        // The window's top border over the title bar, then the bar as tall as the strips beside it.
        Prog_Box(UI_Pixels(width), UI_Pixels(m->separator), UI_Layout_Horizontal, theme->tabBorder, 0);
        f32 strip = Prog_TitleStripHeight(m);
        UI_Block *bar = Prog_Box(UI_Pixels(width), UI_Pixels(strip), UI_Layout_Horizontal, theme->caption, 0);
        bar->props.childrenAlignment = (UI_Vec2){ 0, 0.5f };
        UI_Parent(bar) {
            // No line under it: the title bar and the sidebar are one piece of chrome, which the panels' sheet lies on. The sidebar's toggle
            // floats over its left end, staying there as the sidebar slides.
            Prog_Caption(state, S("SidebarCaption"), width, strip, 0);
        }
        R_Color chrome = theme->caption;
        UI_Block *body = Prog_Box(UI_Pixels(width), UI_Flex(), UI_Layout_Horizontal, chrome, 0);
        UI_Parent(body) {
            // The list, over the room of the progress cards at its bottom.
            UI_SetNextPrefWidth(UI_Pixels(m->sidebar));
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Block *list = UI_AddBlock(0);
            UI_Parent(list) {
                Prog__Sidebar(state, m);
                if (state->sidebar.cards > 0) Prog_Box(UI_Pixels(m->sidebar), UI_Pixels(state->sidebar.cards), UI_Layout_Horizontal, chrome, 0);
                Prog__SidebarFooter(state, m);
            }
            // The sheet's left edge, from where its rounded corner ends.
            UI_SetNextPrefWidth(UI_Pixels(m->separator));
            UI_SetNextPrefHeight(UI_Flex());
            UI_SetNextChildrenLayout(UI_Layout_Vertical);
            UI_Parent(UI_AddBlock(0)) {
                Prog_Spacer(UI_Pixels(m->separator), UI_Pixels(MaxF32(0, state->window.sheetCorner - m->separator)));
                Prog_Box(UI_Pixels(m->separator), UI_Flex(), UI_Layout_Horizontal, theme->tabBorder, 0);
            }
        }
    }
}

// The sidebar's edge line, from `y0` down, ends at `x`. It drags by a grip 2 px wider than the line on each side, built over the panels so
// that its right side takes the pointer from them, and lights a round-ended band a pixel past each side of the line: dimly under the pointer, fully when pressed.
// The line keeps where it was taken under the pointer.
function void Prog_SidebarEdge(Prog_State *state, f32 left, f32 x, f32 y0, f32 y1, f32 scale, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, S("SidebarEdge"));
    b32 hot = UI->hotKey == key, active = UI->activeKey == key;
    if (hot || active) state->cursor = PlatformCursor_ResizeHorizontal;
    f32 reach = floorf(1.6f * scale + 0.5f), glow = floorf(0.8f * scale + 0.5f), line = x - m->separator;
    if (hot || active) {
        // The dim light is opaque, the selection at 35% over the list's background, so that the line does not show through it.
        R_Color color = theme->selection, under = theme->background;
        if (!active) color = (R_Color){ under.r + (color.r - under.r) * 0.35f, under.g + (color.g - under.g) * 0.35f, under.b + (color.b - under.b) * 0.35f, 1 };
        UI_SetNextFloatingOffset((UI_Vec2){ line - glow - UI->root->rect.x0, y0 - UI->root->rect.y0 });
        UI_SetNextPrefWidth(UI_Pixels(m->separator + 2 * glow));
        UI_SetNextPrefHeight(UI_Pixels(y1 - y0));
        UI_SetNextCornerRadius(m->separator * 0.5f + glow);
        UI_SetNextColors((UI_Colors){ .background = color });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground);
    }
    UI_SetNextFloatingOffset((UI_Vec2){ line - reach - UI->root->rect.x0, y0 - UI->root->rect.y0 });
    UI_SetNextPrefWidth(UI_Pixels(m->separator + 2 * reach));
    UI_SetNextPrefHeight(UI_Pixels(y1 - y0));
    UI_Interaction drag = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_LeftMouseClickable));
    if (drag.pressed) state->sidebar.grab = UI->mouse.x - line;
    if (drag.active && drag.isDragging) {
        Prog_Command *command = Prog_QueueCommand(state, Prog_CommandKind_ResizeSidebar, 0, 0, 0);
        command->target = (u64)(MaxF32(UI->mouse.x - state->sidebar.grab - left, 0) / scale * 1000.0f);
    }
}

// Each frame: the folder tree follows the folder shown, and the drives are kept current.
function void Prog_SidebarTick(Prog_State *state, u64 now)
{
    Prog__TreeUpdate(state);
    Prog__PlacesTick(state, now);
}

// A new frame, which finds anew where over the sidebar a drag would go, and whether the name being edited in it shows.
function void Prog_SidebarFrameBegin(Prog_State *state)
{
    state->sidebar.bookmarkDropShown = state->sidebar.userGroupDropShown = 0;
    state->sidebar.userGroupDropShownIn = 0;
    state->sidebar.nameShown = false;
}

// Puts the folders dropped on the bookmarks, or on a group of the user's, where the last build showed they would go.
function void Prog_TakeSidebarDrop(Prog_State *state, const ArrayStr *folders)
{
    if (state->sidebar.userGroupDropIn) Prog_UserGroupAdd(state, state->sidebar.userGroupDropIn - 1, folders, state->sidebar.userGroupDrop - 1);
    else Prog_PinBookmarks(state, folders, state->sidebar.bookmarkDrop ? state->sidebar.bookmarkDrop - 1 : state->sidebar.bookmarks.header.count);
}

// A drop goes where the build before it showed it would. Whether that is the bookmarks or a group of the user's.
function b32 Prog_KeepSidebarDrop(Prog_State *state)
{
    state->sidebar.bookmarkDrop = state->sidebar.bookmarkDropShown;
    state->sidebar.userGroupDrop = state->sidebar.userGroupDropShown;
    state->sidebar.userGroupDropIn = state->sidebar.userGroupDropShownIn;
    return state->sidebar.bookmarkDrop || state->sidebar.userGroupDropIn;
}

// The sidebar as a session kept it: hidden or not, and `width` wide, or as wide as it starts with 0.
function void Prog_RestoreSidebar(Prog_State *state, b32 hidden, f32 width)
{
    state->sidebar.hidden = hidden;
    state->sidebar.width = width > 0 ? UI_Clamp(width, Prog_SidebarMin, Prog_SidebarMax) : 0;
}

// The progress cards at the sidebar's bottom are `height` tall, which its list stops over.
function void Prog_StopSidebarOver(Prog_State *state, f32 height)
{
    if (height == state->sidebar.cards) return;
    state->sidebar.cards = height;
    UI_KeepAnimating();
}

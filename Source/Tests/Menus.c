// Program/Menus/: the context menu's model.

function void TestContextMenuModel(void)
{
    // sep, A, (unlabeled), sep, sep, B (disabled), C, sep
    P_MenuItem items[] = {
        { .separator = true }, { .label = S("A"), .id = 1 }, { .id = 2 }, { .separator = true }, { .separator = true },
        { .label = S("B"), .id = 3, .disabled = true }, { .label = S("C"), .id = 4 }, { .separator = true },
    };
    Prog_State state = { .menu.open = true, .menu.highlight = UINT32_MAX };
    state.menu.content = (P_ContextMenu){ .items = items, .count = CArrayCount(items), .rootCount = CArrayCount(items) };
    u32 visible[CArrayCount(items)];
    u32 shown = Prog_MenuVisible(&state.menu.content, 0, state.menu.content.rootCount, (String){0}, visible);
    Check(shown == 4 && visible[0] == 1 && visible[1] == 3 && visible[2] == 5 && visible[3] == 6);
    // A search keeps the items holding it and drops the separators.
    Check(Prog_MenuVisible(&state.menu.content, 0, state.menu.content.rootCount, S("c"), visible) == 1 && visible[0] == 6);
    Prog_MenuMove(&state, 1);
    Check(state.menu.highlight == 1);
    Prog_MenuMove(&state, 1);
    Check(state.menu.highlight == 6);
    Prog_MenuMove(&state, 1);
    Check(state.menu.highlight == 1);
    Prog_MenuMove(&state, -1);
    Check(state.menu.highlight == 6);
    // The menu editor's work: B hidden, D and A ordered, which take the places A and D had, D's submenu still found from it.
    {
        P_MenuItem edited[] = {
            { .label = S("A"), .id = 1 }, { .label = S("B"), .id = 2 }, { .separator = true }, { .label = S("C"), .id = 3 }, { .label = S("D"), .id = 4, .firstChild = 5, .childCount = 1 },
            { .label = S("E"), .id = 5 },
        };
        Prog_State shaping = {0};
        String hiddenLabels[] = { S("B") }, orderLabels[] = { S("D"), S("A") };
        Prog_SetList(&shaping.menu.hiddenArena, &shaping.menu.hidden, hiddenLabels, 1);
        Prog_SetList(&shaping.menu.orderArena, &shaping.menu.order, orderLabels, 2);
        P_ContextMenu shaped = Prog__ShapeMenu(&shaping, (P_ContextMenu){ .items = edited, .count = CArrayCount(edited), .rootCount = 5 });
        Check(shaped.rootCount == 4 && shaped.count == 5);
        Check(StrIsEqual(shaped.items[0].label, S("D")) && shaped.items[1].separator && StrIsEqual(shaped.items[2].label, S("C")) && StrIsEqual(shaped.items[3].label, S("A")));
        Check(shaped.items[0].childCount == 1 && StrIsEqual(shaped.items[shaped.items[0].firstChild].label, S("E")));
    }
}

function void TestContextMenuInline(void)
{
    // A (X (Z), Y), sep, B
    P_MenuItem items[] = {
        { .label = S("A"), .id = 1, .firstChild = 3, .childCount = 2 }, { .separator = true }, { .label = S("B"), .id = 2 },
        { .label = S("X"), .id = 3, .firstChild = 5, .childCount = 1 }, { .label = S("Y"), .id = 4 }, { .label = S("Z"), .id = 5 },
    };
    Prog_State state = { .menu.open = true, .options.menuInline = true, .menu.highlight = UINT32_MAX };
    state.menu.content = (P_ContextMenu){ .items = items, .count = CArrayCount(items), .rootCount = 3 };
    u32 rows[16];
    u8 depths[16];
    Check(Prog_MenuInlineVisible(&state, rows, depths) == 3 && rows[0] == 0 && rows[1] == 1 && rows[2] == 2);
    // A's items follow it after a line; the menu's own line closes them.
    Prog_MenuToggleExpanded(&state, 0);
    u32 shown = Prog_MenuInlineVisible(&state, rows, depths);
    Check(shown == 6 && rows[1] == Prog_MenuLine && rows[2] == 3 && rows[3] == 4 && rows[4] == 1 && rows[5] == 2);
    Check(depths[0] == 0 && depths[1] == 1 && depths[2] == 1 && depths[3] == 1 && depths[4] == 0);
    // X's open inside A's, between lines of their own.
    Prog_MenuToggleExpanded(&state, 3);
    shown = Prog_MenuInlineVisible(&state, rows, depths);
    Check(shown == 9 && rows[2] == 3 && rows[3] == Prog_MenuLine && rows[4] == 5 && depths[4] == 2 && rows[5] == Prog_MenuLine && rows[6] == 4);
    // The keyboard moves through them, past the lines.
    state.menu.highlight = 3;
    Prog_MenuMove(&state, 1);
    Check(state.menu.highlight == 5);
    Prog_MenuMove(&state, 1);
    Check(state.menu.highlight == 4);
    Check(Prog_MenuOwner(&state, 5) == 3 && Prog_MenuOwner(&state, 3) == 0 && Prog_MenuOwner(&state, 0) == UINT32_MAX);
    // Closing A closes X with it.
    Prog_MenuToggleExpanded(&state, 0);
    Check(state.menu.expandedCount == 0 && Prog_MenuInlineVisible(&state, rows, depths) == 3);
}

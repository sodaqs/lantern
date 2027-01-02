// Lantern Setup: installing for the user, as a page of its own.

// Reads the install for the Lantern Setup page, whose switches then show it; a first install starts with the PATH on.
function void Prog_ReadSetup(Prog_State *state)
{
    ArenaClear(&state->setup.arena);
    state->setup.install = P_InstallState(&state->setup.arena);
    state->setup.desktop = state->setup.install.installed && state->setup.install.desktopShortcut;
    state->setup.onPath = !state->setup.install.installed || state->setup.install.onPath;
    state->setup.asDefault = state->setup.install.installed && state->setup.install.setDefault;
    state->setup.menu = state->setup.install.installed && state->setup.install.contextMenu;
}

// The Lantern Setup page, in place of the panels, with the logo drawn from the executable's own icon at the page's size.
function void Prog_OpenSetup(Prog_State *state)
{
    if (!P_CanInstall()) return;
    Prog_CloseMenu(state);
    state->palette.open = false;
    state->setup.open = true;
    state->setup.openedAt = PlatformNowMicroseconds();
    if (!state->setup.fade.u64[0]) {
        // Smoothstepped over the outer third at each end, filtered so that it stretches without steps.
        u32 fade[256];
        for (u32 x = 0; x < CArrayCount(fade); ++x) {
            f32 edge = MinF32((f32)x + 0.5f, (f32)CArrayCount(fade) - (f32)x - 0.5f) / ((f32)CArrayCount(fade) / 3.0f);
            edge = MinF32(edge, 1);
            fade[x] = ((u32)(edge * edge * (3 - 2 * edge) * 255.0f + 0.5f) << 24) | 0x00FFFFFFu;
        }
        state->setup.fade = R_TextureCreateRGBA((i32)CArrayCount(fade), 1, fade);
        R_TextureLinear(state->setup.fade);
    }
    Prog_ReadSetup(state);
    Prog__LoadLogo(state);
}

// The logo, from the executable's own icon, for the Setup page and the Settings screen's About; twice the size Setup draws it at and
// filtered, so that it scales smoothly as it moves rather than a pixel at a time.
function void Prog__LoadLogo(Prog_State *state)
{
    i32 size = 2 * (i32)floorf(128.0f * (state->icons.scale > 0 ? state->icons.scale : 1.0f) + 0.5f);
    if (state->setup.logoSize != size) {
        R_TextureRelease(state->setup.logo);
        state->setup.logo = (R_TextureHandle){0};
        state->setup.logoSize = 0;
        Scratch scratch = GetScratch();
        P_Image image = {0};
        if (P_LoadAppIcon(scratch.arena, size, &image)) {
            state->setup.logo = R_TextureCreateRGBA(image.width, image.height, image.pixels);
            R_TextureSmooth(state->setup.logo);
            state->setup.logoSize = size;
        }
        ReleaseScratch(scratch);
    }
}

// The window's buttons at the top right of the Setup page, as the title strip has them.
function void Prog_SetupWindowButtons(Prog_State *state, f32 scale, const Prog_Metrics *m)
{
    if (!PlatformWindowHasButtons()) return;
    R_Rect view = UI->root->rect;
    f32 controlWidth = Prog_WindowButtonWidth(scale), height = Prog_TitleStripHeight(m) - m->separator;
    UI_SetNextFloatingOffset((UI_Vec2){ view.x1 - view.x0 - controlWidth * 3, 0 });
    UI_SetNextPrefWidth(UI_Pixels(controlWidth * 3));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextChildrenLayout(UI_Layout_Horizontal);
    UI_Block *buttons = UI_AddBlock(UI_Flag_Floating);
    UI_Parent(buttons) {
        Prog_WindowButton maximize = PlatformWindowIsMaximized() ? Prog_WindowButton_Restore : Prog_WindowButton_Maximize;
        Prog_CaptionButton(state, S("WindowMinimize"), Prog_WindowButton_Minimize, Prog_CommandKind_WindowMinimize, controlWidth, height, scale, m);
        Prog_CaptionButton(state, S("WindowMaximize"), maximize, Prog_CommandKind_WindowToggleMaximize, controlWidth, height, scale, m);
        Prog_CaptionButton(state, S("WindowClose"), Prog_WindowButton_Close, Prog_CommandKind_WindowClose, controlWidth, height, scale, m);
    }
}

// A line of `text` in `font` floating at `x`, with its middle at `y`, in the Setup page.
function UI_Block *Prog__SetupText(String text, const R_Font *font, R_Color color, f32 x, f32 y)
{
    f32 height = font->lineHeight;
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(x + 0.5f), floorf(y - height * 0.5f + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(ceilf(R_TextWidth(font, text))));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextFont(font);
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(text);
    return UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawText);
}

// One of the Setup page's buttons: its word in the large text, centered at `y`, lighter under the pointer and dimmer while it would do nothing.
function void Prog__SetupButton(Prog_State *state, String identity, String word, String tip, Prog_CommandKind command, b32 enabled, f32 middle, f32 y,
                                const R_Font *font, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    UI_Key key = UI_KeyFromStr(0, identity);
    f32 width = ceilf(R_TextWidth(font, word)) + 2 * m->gap, height = font->lineHeight + m->gap;
    R_Color dim = theme->textDim, under = theme->background;
    R_Color color = !enabled ? (R_Color){ under.r + (dim.r - under.r) * 0.8f, under.g + (dim.g - under.g) * 0.8f, under.b + (dim.b - under.b) * 0.8f, 1 }
                  : UI->hotKey == key ? theme->text : dim;
    UI_SetNextFloatingOffset((UI_Vec2){ floorf(middle - width * 0.5f + 0.5f), floorf(y - height * 0.5f + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(width));
    UI_SetNextPrefHeight(UI_Pixels(height));
    UI_SetNextTextAlignment((UI_Vec2){ 0.5f, 0.5f });
    UI_SetNextFont(font);
    UI_SetNextColors((UI_Colors){ .text = color });
    UI_SetNextText(word);
    UI_Interaction interaction = UI_InteractionFromBlock(UI_AddBlockFromKey(key, UI_Flag_Floating | UI_Flag_DrawText | (enabled ? UI_Flag_LeftMouseClickable : 0)));
    if (enabled && interaction.clicked) Prog_QueueCommand(state, command, 0, 0, interaction.clickOrder);
    if (enabled && tip.length) Prog_PopupTooltip(state, tip);
}

// The Setup page's lines across it, fading out smoothly at their ends: the fade's strip stretched across, in the line's color.
function void Prog__SetupLine(Prog_State *state, f32 middle, f32 y, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    f32 half = floorf(356.0f * m->scale + 0.5f), thick = MaxF32(1, floorf(1.6f * m->scale + 0.5f));
    UI_SetNextFloatingOffset((UI_Vec2){ middle - half, floorf(y + 0.5f) });
    UI_SetNextPrefWidth(UI_Pixels(2 * half));
    UI_SetNextPrefHeight(UI_Pixels(thick));
    UI_SetNextImage(state->setup.fade, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ 2 * half, thick }, theme->tabBorder);
    UI_AddBlock(UI_Flag_Floating | (state->setup.fade.u64[0] ? UI_Flag_DrawImage : 0));
}

// Lantern Setup, in place of the panels: the logo over the version, a line, where the install goes and its switches, then the buttons that
// install it or change it, uninstall it and go back. A press on the page's empty space moves the window.
function void Prog_SetupPage(Prog_State *state, const Prog_Metrics *m)
{
    const Prog_Theme *theme = Prog_CurrentTheme();
    Arena *frame = &state->frameArena;
    R_Rect view = UI->root->rect;
    f32 s = m->scale, middle = floorf((view.x1 - view.x0) * 0.5f);
    const R_Font *large = state->setup.fonts[0] ? state->setup.fonts[0] : m->font, *medium = state->setup.fonts[1] ? state->setup.fonts[1] : m->font;
    const R_Font *fine = state->setup.fonts[2] ? state->setup.fonts[2] : m->font, *title = state->setup.fonts[3] ? state->setup.fonts[3] : large;
    const P_Install *setup = &state->setup.install;
    UI_SetNextPrefWidth(UI_Pixels(view.x1 - view.x0));
    UI_SetNextPrefHeight(UI_Pixels(view.y1 - view.y0));
    UI_SetNextColors((UI_Colors){ .background = theme->background });
    UI_Block *page = UI_AddBlockFromKey(UI_KeyFromStr(0, S("SetupPage")), UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_LeftMouseClickable);
    UI_Interaction drag = UI_InteractionFromBlock(page);
    if (drag.pressed) Prog_QueueCommand(state, Prog_CommandKind_WindowMove, 0, 0, drag.pressOrder);
    UI_Parent(page) {
        f32 logo = floorf(128.0f * s + 0.5f), logoTop = floorf(51.6f * s + 0.5f);
        // The logo comes in as the page opens: it fades in and grows from 60% past its size and back, over 600 ms, and the name fades in after it.
        // The pointer coming onto it bounces it a little.
        f32 since = (f32)(UI->nowMicroseconds - Min(state->setup.openedAt, UI->nowMicroseconds)) / 1e6f, t = UI->animate ? MinF32(since / 0.6f, 1) : 1;
        f32 back = 1 + 2.70158f * (t - 1) * (t - 1) * (t - 1) + 1.70158f * (t - 1) * (t - 1);
        f32 grown = 0.6f + 0.4f * back, shown = MinF32(t * 2.5f, 1), named = UI->animate ? MinF32(MaxF32((since - 0.2f) / 0.4f, 0), 1) : 1;
        UI_Key logoKey = UI_KeyFromStr(0, S("SetupLogo"));
        b32 over = UI->hotKey == logoKey;
        UI_Animation *hover = UI_AnimationOf(UI_KeyFromStr(0, S("SetupLogoHover")), 0);
        if (hover && over && hover->value == 0 && t >= 1) hover->startMicroseconds = UI->nowMicroseconds;
        if (hover) hover->value = over ? 1.0f : 0.0f;
        f32 bounced = hover ? (f32)(UI->nowMicroseconds - Min(hover->startMicroseconds, UI->nowMicroseconds)) / 1e6f : 1;
        if (UI->animate && bounced < 0.4f && t >= 1) grown += 0.08f * sinf(bounced / 0.4f * 3.14159265f) * (1 - bounced / 0.4f);
        if (t < 1 || named < 1 || (UI->animate && bounced < 0.4f)) UI_KeepAnimating();
        if (state->setup.logo.u64[0]) {
            // Unrounded while it moves, so that it grows smoothly about its middle rather than a pixel at a time, which would also shake it.
            f32 size = grown == 1 ? logo : logo * grown;
            UI_SetNextFloatingOffset((UI_Vec2){ middle - size * 0.5f, logoTop + (logo - size) * 0.5f });
            UI_SetNextPrefWidth(UI_Pixels(size));
            UI_SetNextPrefHeight(UI_Pixels(size));
            UI_SetNextImage(state->setup.logo, (R_Rect){ 0, 0, 1, 1 }, (UI_Vec2){ size, size }, (R_Color){ 1, 1, 1, shown });
            // A click opens Lantern's page on GitHub, when the project has one.
            UI_Interaction click = UI_InteractionFromBlock(UI_AddBlockFromKey(logoKey, UI_Flag_Floating | UI_Flag_DrawImage | (Prog_HasRepository ? UI_Flag_LeftMouseClickable : 0) |
                                                                              (grown == 1 ? 0 : UI_Flag_ImageSubpixel)));
            if (Prog_HasRepository) {
                if (click.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupHomepage, 0, 0, click.clickOrder);
                Prog_PopupTooltip(state, Tr("Open Lantern's page on GitHub."));
            }
        }
        String name = NoTr("Lantern");
        R_Color nameInk = theme->icon;
        nameInk.a *= named;
        Prog__SetupText(name, title, nameInk, middle - floorf(R_TextWidth(title, name) * 0.5f), floorf(220.0f * s + 0.5f));
        // What runs and what is installed: the version in a brighter color.
        String before, version, after;
        if (setup->running) {
            before = StrFormat(frame, "%S ", Tr("Installed version")), version = S(LANTERN_VERSION), after = S(".");
        } else if (!setup->installed) {
            before = StrFormat(frame, "%S ", Tr("Standalone version")), version = S(LANTERN_VERSION), after = S(".");
        } else if (setup->same) {
            before = Tr("The same version is already installed at:"), version = after = (String){0};
        } else {
            before = StrFormat(frame, "%S (", Tr("A different version")), version = setup->version.length ? setup->version : Tr("unknown"), after = StrFormat(frame, ") %S", Tr("is installed."));
        }
        f32 lineWidth = R_TextWidth(medium, before) + R_TextWidth(medium, version) + R_TextWidth(medium, after), x = middle - floorf(lineWidth * 0.5f), y = floorf(282.8f * s + 0.5f);
        Prog__SetupText(before, medium, theme->textDim, x, y);
        if (version.length) Prog__SetupText(version, medium, theme->icon, x + R_TextWidth(medium, before), y);
        if (after.length) Prog__SetupText(after, medium, theme->textDim, x + R_TextWidth(medium, before) + R_TextWidth(medium, version), y);
        Prog__SetupLine(state, middle, floorf(318.4f * s + 0.5f), m);
        // Where it goes, which is always the same folder.
        f32 boxWidth = floorf(504.0f * s + 0.5f), boxLeft = middle - floorf(boxWidth * 0.5f), boxTop = floorf(393.6f * s + 0.5f), boxHeight = floorf(44.8f * s + 0.5f);
        Prog__SetupText(setup->installed ? Tr("Installed Path:") : Tr("Install Path:"), large, theme->textDim, boxLeft, floorf(360.8f * s + 0.5f));
        UI_SetNextFloatingOffset((UI_Vec2){ boxLeft, boxTop });
        UI_SetNextPrefWidth(UI_Pixels(boxWidth));
        UI_SetNextPrefHeight(UI_Pixels(boxHeight));
        UI_SetNextCornerRadius(floorf(2.4f * s + 0.5f));
        UI_SetNextBorderThickness(MaxF32(1, floorf(0.8f * s + 0.5f)));
        UI_SetNextColors((UI_Colors){ .background = theme->inner, .border = theme->tabBorder });
        UI_AddBlock(UI_Flag_Floating | UI_Flag_DrawBackground | UI_Flag_DrawBorder);
        String folder = Prog_Ellipsize(frame, fine, P_NativePath(frame, setup->folder), boxWidth - floorf(17.6f * s + 0.5f));
        Prog__SetupText(folder, fine, theme->textDim, boxLeft + floorf(8.8f * s + 0.5f), boxTop + floorf(boxHeight * 0.5f));
        // The switches, each after its name, in two columns of two rows.
        local_persist const String names[4] = { TrInit("Desktop shortcut:"), TrInit("Add to PATH:"), TrInit("Set as default:"), TrInit("Context menu:") };
        local_persist const String tips[4] = { TrInit("Creates a shortcut on the desktop for quick access to Lantern."),
                                                TrInit("Allows Lantern to be launched from the command line using Lantern.exe."),
                                                TrInit("Opens folders with Lantern and assigns it to the Win+E shortcut."),
                                                TrInit("Adds Lantern to Explorer's right-click menus: Show in Lantern on files, Open in Lantern on folders and Open Lantern here inside one.") };
        b32 values[4] = { state->setup.desktop, state->setup.onPath, state->setup.asDefault, state->setup.menu };
        u32 columns[4] = { 0, 1, 1, 0 }, rows[4] = { 0, 1, 0, 1 };
        f32 wide = floorf(45.6f * s + 0.5f), tall = floorf(28.8f * s + 0.5f);
        f32 labels[2] = { middle - floorf(225.6f * s + 0.5f), middle + floorf(18.4f * s + 0.5f) }, switches[2] = { middle - floorf(64.0f * s + 0.5f), middle + floorf(142.4f * s + 0.5f) };
        for (u32 i = 0; i < CArrayCount(values); ++i) {
            f32 row = floorf((484.4f + 43.2f * (f32)rows[i]) * s + 0.5f);
            Prog__SetupText(Prog_Tr(names[i]), medium, theme->textDim, labels[columns[i]], row + floorf(1.6f * s + 0.5f));
            UI_SetNextFloatingOffset((UI_Vec2){ switches[columns[i]], row - floorf(tall * 0.5f) });
            UI_SetNextPrefWidth(UI_Pixels(wide));
            UI_SetNextPrefHeight(UI_Pixels(tall));
            UI_Block *holder = UI_AddBlock(UI_Flag_Floating);
            UI_Parent(holder) {
                UI_Interaction flip = Prog_Switch(UI_KeyFromStr(0, StrFormat(frame, "SetupSwitch/%u", i)), values[i], wide, tall, floorf(2.4f * s + 0.5f), m);
                if (flip.clicked) Prog_QueueCommand(state, Prog_CommandKind_SetupToggle, i, 0, flip.clickOrder);
                Prog_PopupTooltip(state, tips[i]);
            }
        }
        if (!setup->installed) {
            String note = Tr("All options can be enabled or disabled after install.");
            Prog__SetupText(note, fine, theme->textDim, middle - floorf(R_TextWidth(fine, note) * 0.5f), floorf(552.0f * s + 0.5f));
        }
        // Install, replace or change; changing does something only once a switch differs from the install.
        b32 changed = state->setup.desktop != setup->desktopShortcut || state->setup.onPath != setup->onPath || state->setup.asDefault != setup->setDefault ||
                      state->setup.menu != setup->contextMenu;
        String word = !setup->installed ? Tr("Install") : setup->same ? Tr("Modify") : Tr("Install & Replace");
        String tip = !setup->installed ? StrFormat(frame, TrF("This will install version %s on your PC."), LANTERN_VERSION)
                   : setup->same ? Tr("This will apply modifications to the existing installation.")
                                 : StrFormat(frame, TrF("This will overwrite the existing version %S with version %s."), setup->version, LANTERN_VERSION);
        Prog__SetupButton(state, S("SetupInstall"), word, tip, Prog_CommandKind_SetupInstall, !setup->installed || !setup->same || changed, middle, floorf(608.0f * s + 0.5f), large, m);
        Prog__SetupLine(state, middle, floorf(646.4f * s + 0.5f), m);
        if (setup->installed) {
            Prog__SetupButton(state, S("SetupUninstall"), Tr("Uninstall"), Tr("This will remove the current version from your PC, including its shortcuts, right-click entries, default program registration and PATH changes."),
                              Prog_CommandKind_SetupUninstall, true, middle, floorf(688.8f * s + 0.5f), large, m);
        }
        Prog__SetupButton(state, S("SetupBack"), Tr("Back"), (String){0}, Prog_CommandKind_SetupBack, true, middle, floorf((setup->installed ? 744.0f : 688.8f) * s + 0.5f), large, m);
    }
}

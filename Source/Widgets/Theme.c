// The shown theme's colors, and the glass they become over a see-through window.

#define Prog_Hex(v) { (((v) >> 16) & 255) / 255.0f, (((v) >> 8) & 255) / 255.0f, ((v) & 255) / 255.0f, 1 }

// The default scheme, the first built-in one, as Prog__ThemeFromScheme makes it from its colors.
global const Prog_Theme Prog_ThemeCustom = {
    .window                   = Prog_Hex(0x191919),
    .background               = Prog_Hex(0x191919),
    .inner                    = Prog_Hex(0x191919),
    .caption                  = Prog_Hex(0x1F1F1F),
    .menu                     = Prog_Hex(0x1F1F1F),
    .panel                    = Prog_Hex(0x1F1F1F),
    .alternateRow             = Prog_Hex(0x1C1C1C),
    .separator                = Prog_Hex(0x1C1C1C),
    .selection                = Prog_Hex(0x3A3A3D),
    .focus                    = Prog_Hex(0x3A3A3D),
    .tabBorder                = Prog_Hex(0x383838),
    .text                     = Prog_Hex(0xDDDEE0),
    .textDim                  = Prog_Hex(0x868A92),
    .textHeading              = Prog_Hex(0xA1A1A1),
    .textMatch                = Prog_Hex(0x00AAFF),
    .marquee                  = Prog_Hex(0x00ADEE),
    .accent                   = Prog_Hex(0x0079A6),
    .track                    = Prog_Hex(0x383C3D),
    .outline                  = Prog_Hex(0x343535),
    .danger                   = Prog_Hex(0xFF6358),
    .icon                     = Prog_Hex(0x9A9A9A),
    .iconDisabled             = Prog_Hex(0x464646),
    .file                     = Prog_Hex(0xDDDEE0),
    .folder                   = Prog_Hex(0xDDDEE0),
    .contentHover             = Prog_Hex(0xDDDEE0),
    .contentSelection         = Prog_Hex(0xDDDEE0),
    .contentDisabledSelection = Prog_Hex(0xA4A5A6),
    .outlineHover             = Prog_Hex(0x5C5C5D),
    .outlineSelection         = Prog_Hex(0x0079A6),
    .outlineDisabledSelection = Prog_Hex(0x464A4D),
    .matchHover               = Prog_Hex(0x00B9FF),
    .matchSelection           = Prog_Hex(0x00AAFF),
    .matchDisabledSelection   = Prog_Hex(0x44B8E3),
    .codeKeyword              = Prog_Hex(0xC678DD),
    .codeString               = Prog_Hex(0x98C379),
    .codeNumber               = Prog_Hex(0xD19A66),
    .codeHeading              = Prog_Hex(0x61AFEF),
    .hoverAmount              = Prog_Hex(0x595959),
    .hiddenAmount             = Prog_Hex(0x595959),
    .disabledAmount           = Prog_Hex(0x595959),
};

global const Prog_Theme *Prog_Theme_ = &Prog_ThemeCustom;

function const Prog_Theme *Prog_CurrentTheme(void) { return Prog_Theme_; }

// The title bar's icons, brighter than the toolbar's: the text color at three quarters.
function R_Color Prog_CaptionInk(const Prog_Theme *theme)
{
    R_Color result = theme->text;
    result.a *= 0.75f;
    return result;
}

// The custom theme with the settings' colors.
global Prog_Theme Prog_ThemeUser = Prog_ThemeCustom;

global R_Color Prog_GlassWindow = { 0, 0, 0, Prog_DefaultGlassOpacity }, Prog_GlassPopup = { 0, 0, 0, Prog_DefaultPopupOpacity };
global b32 Prog_GlassWindowOwn, Prog_GlassPopupOwn;

// The transparent theme, the scheme with its floating boxes see-through over their blur, and how far the floating boxes blur what is under
// them, as a gaussian's standard deviation in logical pixels.
global Prog_Theme Prog_ThemeGlassUser, Prog_ThemeFrostUser;
global f32 Prog_GlassBlur = Prog_DefaultGlassBlur;

// The scheme over a see-through window: the window is one translucent layer of its color and the surfaces on it faint tints of its text,
// so that they do not stack into an opaque color, on a dark scheme or a light one. The floating boxes blur what is under them, so their
// tint lets it show through softened.
function Prog_Theme Prog__GlassTheme(const Prog_Theme *scheme)
{
    Prog_Theme result = *scheme;
    R_Color ink = scheme->text;
#define Prog__Tint(alpha) ((R_Color){ ink.r, ink.g, ink.b, (alpha) })
    result.window = Prog_GlassWindowOwn ? Prog_GlassWindow : (R_Color){ scheme->window.r, scheme->window.g, scheme->window.b, Prog_GlassWindow.a };
    result.menu = Prog_GlassPopupOwn ? Prog_GlassPopup : (R_Color){ scheme->menu.r, scheme->menu.g, scheme->menu.b, Prog_GlassPopup.a };
    // The strip is clear like the panels, as the shown tab cannot hide a tint under it the way an opaque tab does, and would show lighter
    // than its panel.
    result.background = result.caption = (R_Color){0};
    result.inner = Prog__Tint(0.02f);
    result.panel = Prog__Tint(0.025f);
    result.alternateRow = Prog__Tint(0.012f);
    result.separator = Prog__Tint(0.04f);
    result.tabBorder = Prog__Tint(0.08f);
    result.outline = Prog__Tint(Prog_Ink_Edge);
    result.outlineHover = Prog__Tint(Prog_Ink_EdgeHover);
    result.outlineDisabledSelection = Prog__Tint(0.15f);
    // The selection keeps the scheme's color, a little see-through.
    result.selection.a = result.focus.a = 0.8f;
#undef Prog__Tint
    return result;
}

// Over a see-through window, what the panels lie on: the scheme's background as a tint of the window that keeps its alpha, as Sonora's page
// is as see-through as its chrome. Clear over an opaque window, whose panels are opaque, and over one tinted its own color.
function R_Color Prog_SheetTint(b32 transparent)
{
    R_Color background = Prog_ThemeUser.background;
    return transparent && !Prog_GlassWindowOwn ? (R_Color){ background.r, background.g, background.b, 1 } : (R_Color){0};
}

// Makes Prog_ThemeUser the theme shown, by `ui`, as tints over a `transparent` window or opaque.
function void Prog_ApplyTheme(UI_Context *ui, b32 transparent)
{
    Prog_ThemeGlassUser = Prog__GlassTheme(&Prog_ThemeUser);
    // An opaque scheme's floating boxes are tinted over their blur too, at the popups' opacity, while they blur at all; unblurred they stay
    // opaque, as there is no wash behind their text to keep it readable.
    Prog_ThemeFrostUser = Prog_ThemeUser;
    if (Prog_GlassBlur > 0) Prog_ThemeFrostUser.menu.a *= Prog_GlassPopup.a;
    Prog_Theme_ = transparent ? &Prog_ThemeGlassUser : &Prog_ThemeFrostUser;
    ui->defaultColors = (UI_Colors){ .background = Prog_Theme_->background, .border = Prog_Theme_->separator, .text = Prog_Theme_->text };
}

function f32 Prog__Luminance(R_Color color) { return 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b; }

// What is written on `fill`: white on a dark color and a near black on a light one, as a scheme's text may be neither.
function R_Color Prog_InkOn(R_Color fill) { return Prog__Luminance(fill) > 0.45f ? (R_Color){ 0.08f, 0.08f, 0.1f, 1 } : (R_Color){ 1, 1, 1, 1 }; }
function R_Color Prog_OnAccent(void) { return Prog_InkOn(Prog_CurrentTheme()->accent); }

// Whether the theme is a dark one, by its text, as a see-through window's background is clear whatever the theme.
function b32 Prog_DarkTheme(void) { return Prog__Luminance(Prog_CurrentTheme()->text) > 0.5f; }

// `from` taken `amount` of the way to `to`.
function R_Color Prog_Mix(R_Color from, R_Color to, f32 amount)
{
    return (R_Color){ from.r + (to.r - from.r) * amount, from.g + (to.g - from.g) * amount, from.b + (to.b - from.b) * amount, from.a + (to.a - from.a) * amount };
}

// A faint layer of the text's color, which is what the controls are made of: it works on any scheme, a light one or a dark one, and over a
// see-through window. Prog_Ink_* says how strong it is for what.
function R_Color Prog_Ink(f32 amount)
{
    R_Color result = Prog_CurrentTheme()->text;
    result.a *= amount;
    return result;
}

// The layer under the pointer, as strong as the scheme has its hover.
function R_Color Prog_HoverInk(f32 amount) { return Prog_Ink(Prog_Ink_Hover * amount * Prog_CurrentTheme()->hoverAmount.r / 0.35f); }

// What is under text that is selected.
function R_Color Prog_TextSelection(void)
{
    R_Color result = Prog_CurrentTheme()->accent;
    result.a *= 0.35f;
    return result;
}

// The hairline around what floats: a layer of the text's color on a dark theme, where a shadow hardly shows, and a touch of black on a light one.
function R_Color Prog_PopupLine(void) { return Prog_DarkTheme() ? Prog_Ink(0.13f) : (R_Color){ 0, 0, 0, 0.1f }; }

// The edge of a control, stronger the more the pointer is on it.
function R_Color Prog_ControlEdge(f32 hover) { return Prog_Mix(Prog_CurrentTheme()->outline, Prog_CurrentTheme()->outlineHover, hover); }

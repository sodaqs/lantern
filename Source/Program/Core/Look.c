// How the settings have a frame look.

// The metrics of a frame as the settings have them: the spacing, the borders and the sidebar's width, with the fonts the app made.
function Prog_Metrics Prog_FrameMetrics(const Prog_State *state, const R_Font *font, const R_Font *icons, f32 scale)
{
    Prog_Metrics metrics = Prog_DefaultMetrics(font, icons, scale);
    if (state->sidebar.width > 0) metrics.sidebar = floorf(state->sidebar.width * scale + 0.5f);
    // Spacing moves the rows apart or together from the default 4, two pixels a step at 125%.
    metrics.row = MaxF32(metrics.line + 2, metrics.row + (f32)state->options.spacingShift * floorf(1.6f * scale + 0.5f));
    // The border size is in pixels at any scale: the outlines' as it is, half pixels drawn soft, and the lines between areas, which the
    // layout sizes boxes by, in the nearest whole pixels, so that they stay crisp.
    f32 border = 1 + 0.5f * (f32)state->options.borderSize;
    metrics.stroke = border;
    metrics.separator = floorf(border + 0.5f);
    metrics.detail = state->smallFont ? state->smallFont : font;
    metrics.section = state->sectionFont ? state->sectionFont : font;
    metrics.title = state->titleFont ? state->titleFont : font;
    metrics.iconsSmall = state->smallIcons ? state->smallIcons : icons;
    metrics.iconsMedium = state->mediumIcons ? state->mediumIcons : icons;
    return metrics;
}

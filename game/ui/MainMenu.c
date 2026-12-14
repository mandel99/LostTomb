#include "ui/MainMenu.h"

enum {
    FrontTextGroup = 30, GameTextGroup = 293, StartText = 7,
    FrontAnimation = 6, LabelBlockWidth = 16,
    FrontTextY = 6, GameTextX = 4, GameTextY = 7,
    MenuColor = 0, MenuBorderStyle = 0
};

/* Geometry and label IDs from the pinned executable's initialized tables.
 * These are data values, never addresses into the original image. */
const MenuRect frontMenuRects[MenuButtonCount] = {
    {192, 100, 448, 125}, {192, 140, 448, 165}, {192, 180, 448, 205},
    {192, 220, 448, 245}, {192, 260, 448, 285}
};
const int32_t frontMenuLabels[MenuButtonCount] = {0, 2, 3, 5, 4};
const MenuRect gameMenuRects[MenuButtonCount] = {
    {208, 128, 433, 153}, {208, 176, 433, 201}, {208, 224, 433, 249},
    {208, 272, 433, 297}, {208, 320, 433, 345}
};

void MenuDrawCenteredRect(const MenuRenderer *r,
    int32_t group, int32_t text, const MenuRect *rect,
    int32_t font, int32_t color, int32_t dx, int32_t dy)
{
    r->drawCentered(r->context, group, text,
        rect->left + r->labels->originX + dx,
        rect->top + r->labels->originY + dy,
        (int32_t)rect->right - rect->left, font, color);
}

void MenuDrawBorderRect(const MenuRenderer *r,
    int32_t style, const MenuRect *rect, int32_t selected,
    int32_t dx, int32_t dy)
{
    r->drawBorder(r->context, style,
        rect->left + r->labels->originX + dx,
        rect->top + r->labels->originY + dy,
        (int32_t)rect->right - rect->left,
        (int32_t)rect->bottom - rect->top, selected);
}

void FrontMenuDraw(const MenuRenderer *r,
    const MainMenuState *s,
    const MenuRect rects[MenuButtonCount],
    const int32_t labels[MenuButtonCount])
{
    int32_t i;
    for (i = 0; i < MenuButtonCount; ++i) {
        const MenuRect *rect = &rects[i];
        LargeLabelDrawAnimated(r->labels, FrontAnimation,
            rect->left + r->labels->originX, rect->top + r->labels->originY,
            ((int32_t)rect->right - rect->left) / LabelBlockWidth,
            s->focusedButton == i + 1);
        MenuDrawCenteredRect(r, FrontTextGroup, labels[i], rect,
            s->font, MenuColor, 0, FrontTextY);
    }
}

void MainMenuDrawForeground(const MenuRenderer *r,
    const MainMenuState *s, const MainMenuSound *sound,
    const MenuRect rects[MenuButtonCount])
{
    int32_t i, font;
    sound->update(sound->context, 1);
    /* Preserve the native short-circuit order, including the playing query. */
    if (s->digitalSoundOk && !sound->isPlaying(sound->context, 0) &&
        s->musicEnabled)
        sound->play(sound->context, logoWindowMusicPath, 0, 0);
    font = s->font;
    for (i = 0; i < MenuButtonCount; ++i) {
        int32_t selected, text;
        if ((i == 1 && !s->canStart) || (i == 2 && !s->hasSaves)) continue;
        selected = s->focusedButton == i + 1;
        text = i == 0 && !s->canContinue ? StartText : i;
        MenuDrawCenteredRect(r, GameTextGroup, text, &rects[i],
            font, MenuColor, GameTextX, GameTextY);
        MenuDrawBorderRect(r, MenuBorderStyle, &rects[i], selected, 0, 0);
    }
}

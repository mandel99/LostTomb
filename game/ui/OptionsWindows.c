/* Display, game, difficulty, speed and sound option windows. */
#include "ui/OptionsWindows.h"

enum { ColorFocused = 0xfac1, ColorPlain = 0x02bf, RedrawTicks = 0x32, PercentPrefix = 0x40 };

#define OX (*s->originX)
#define OY (*s->originY)

static int32_t LabelType(const OptionsWindowState *s, int32_t item)
{
    return *s->focus != item ? 2 : 1;
}

static uint16_t ItemColor(const OptionsWindowState *s, int32_t item)
{
    return *s->focus == item ? ColorFocused : ColorPlain;
}

static void Label(const OptionsWindowState *s, const OptionsWindowOperations *o,
    int32_t id, int32_t x, int32_t y, int32_t width, int32_t item)
{
    o->label(o->userData, id, OX + x, OY + y, width, 0, LabelType(s, item), OX, OY);
}

static void Centered(const OptionsWindowState *s, const OptionsWindowOperations *o,
    int32_t group, int32_t entry, int32_t x, int32_t y, int32_t width, int32_t font,
    uint16_t color)
{
    o->centered(o->userData, group, entry, OX + x, OY + y, width, font, color, OX, OY);
}

static void Text(const OptionsWindowState *s, const OptionsWindowOperations *o,
    int32_t group, int32_t entry, int32_t x, int32_t y)
{
    o->text(o->userData, group, entry, OX + x, OY + y, *s->fontNormal, 0, OX, OY);
}

static void Percent(const OptionsWindowState *s, const OptionsWindowOperations *o,
    int32_t value, int32_t x, int32_t y)
{
    o->number(o->userData, value, PercentPrefix, s->percentSuffix, OX + x, OY + y,
        *s->fontNormal, 0, OX, OY);
}

/* 0x00531190 */
void DisplayOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o)
{
    const int32_t font = *s->fontNormal;

    o->panel(o->userData, OX + 0x60, OY + 0x50, 0x12, 0x0c);
    for (int32_t i = 0; i < 5; ++i) {
        Label(s, o, 2, 0x80, 0x88 + i * 0x18, 0x0e, i + 1);
    }
    Centered(s, o, 0x2a, 0, 0x80, 0x5e, 0xe0, *s->fontTitle, 0);
    Centered(s, o, 0x2a, *s->fullscreen == 0 ? 1 : 2, 0x80, 0x8c, 0xe0, font, ItemColor(s, 1));
    for (int32_t i = 2; i <= 5; ++i) {
        Centered(s, o, 0x2a, i + 1, 0x80, 0x8c + (i - 1) * 0x18, 0xe0, font, ItemColor(s, i));
    }
    o->resetClip(o->userData);
    *s->displayRedraw = RedrawTicks;
}

/* 0x00531480: 14 option labels; enabled flags (bits 1..12 of 0x006DE510) use
   the highlight font. */
void GameOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o)
{
    static const int16_t labelY[14] = {
        0x74, 0x8c, 0xa4, 0xbc, 0xd4, 0xec, 0x104, 0x11c, 0x134, 0x14c, 0x164, 0x17c,
        0x1ac, 0x1c4
    };

    o->panel(o->userData, OX + 0x20, OY + 0x26, 0x1a, 0x1c);
    for (int32_t i = 0; i < 14; ++i) {
        Label(s, o, 0x0f, 0x80, labelY[i], 0x0e, i + 1);
    }
    Centered(s, o, 0x136, 0, 0x30, 0x3c, 0x180, *s->fontTitle, 0);
    Centered(s, o, 0x136, 1, 0x30, 0x5f, 0x180, *s->fontNormal, 0);
    for (int32_t i = 0; i < 12; ++i) {
        const int32_t font = (*s->gameOptionFlags & (2u << i)) != 0 ?
            *s->fontHighlight : *s->fontNormal;
        Centered(s, o, 0x136, i + 2, 0x80, 0x78 + i * 0x18, 0xe0, font, 0);
    }
    Centered(s, o, 0x136, 0x0e, 0x80, 0x1b0, 0xe0, *s->fontNormal, 0);
    Centered(s, o, 0x136, 0x0f, 0x80, 0x1c8, 0xe0, *s->fontNormal, 0);
    *s->gameRedraw = RedrawTicks;
}

/* 0x00531BE0 */
void DifficultyOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o)
{
    o->panel(o->userData, OX + 0x30, OY + 0x50, 0x18, 0x0c);
    Centered(s, o, 0x99, 0, 0x30, 0x5e, 0x180, *s->fontTitle, 0);
    Centered(s, o, 0x99, *s->difficulty + 1, 0x50, 0xae, 0xe0, *s->fontNormal, 0);
    o->squareButtons(o->userData, OX + 0x120, OY + 0x70, s->difficultyArrows, 2);
    Centered(s, o, 0x99, 8, 0x30, 0xf6, 0x180, *s->fontNormal, 0);
}

/* 0x00531CC0 */
void SpeedOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o)
{
    const int32_t font = *s->fontNormal;

    o->panel(o->userData, OX + 0x60, OY + 0x50, 0x12, 0x0e);
    Label(s, o, 4, 0x90, 0xe8, 0x0c, 1);
    Label(s, o, 4, 0x90, 0x106, 0x0c, 2);
    Centered(s, o, 0x2d, 0, 0x80, 0x5c, 0xe0, *s->fontTitle, 0);
    Centered(s, o, 0x2d, 4, 0x80, 0xec, 0xe0, font, ItemColor(s, 1));
    Centered(s, o, 0x2d, 1, 0x80, 0x10a, 0xe0, font, ItemColor(s, 2));
    Text(s, o, 0x2d, 2, 0x90, 0x92);
    Percent(s, o, *s->gameSpeed, 0x128, 0x92);
    Text(s, o, 0x2d, 3, 0x90, 0xb6);
    Percent(s, o, *s->scrollSpeed, 0x128, 0xb6);
    o->resetClip(o->userData);
    *s->speedRedraw = RedrawTicks;
}

/* 0x00531EF0 */
void SoundOptionsDraw(const OptionsWindowState *s,
    const OptionsWindowOperations *o)
{
    const int32_t font = *s->fontNormal;

    o->panel(o->userData, OX + 0x30, OY + 0x50, 0x18, 0x12);
    for (int32_t i = 0; i < 4; ++i) {
        Label(s, o, 3, 0x40, 0xa2 + i * 0x1e, 0x0e, i + 1);
    }
    Label(s, o, 3, 0x90, 0x128, 0x0c, 5);
    Label(s, o, 3, 0x90, 0x146, 0x0c, 6);
    Centered(s, o, 0x2e, 0, 0x60, 0x5c, 0x120, *s->fontTitle, 0);
    Centered(s, o, 0x2e, 0x0c, 0x80, 300, 0xe0, font, ItemColor(s, 5));
    Centered(s, o, 0x2e, 9, 0x80, 0x14a, 0xe0, font, ItemColor(s, 6));
    Text(s, o, 0x2e, 10, 0x70, 0x8e);
    Text(s, o, 0x2e, 0x0b, 0x150, 0x8e);
    Centered(s, o, 0x2e, (*s->musicOn != 0) + 1, 0x40, 0xa6, 0xe0, font, 0);
    Percent(s, o, *s->musicVolume, 0x172, 0xa6);
    Centered(s, o, 0x2e, (*s->speechOn != 0) + 3, 0x40, 0xc4, 0xe0, font, 0);
    Percent(s, o, *s->speechVolume, 0x172, 0xc4);
    Centered(s, o, 0x2e, (*s->effectsOn != 0) + 5, 0x40, 0xe2, 0xe0, font, 0);
    Percent(s, o, *s->effectsVolume, 0x172, 0xe2);
    Centered(s, o, 0x2e, (*s->citySoundsOn != 0) + 7, 0x40, 0x100, 0xe0, font, 0);
    Percent(s, o, *s->cityVolume, 0x172, 0x100);
    o->resetClip(o->userData);
    *s->soundRedraw = RedrawTicks;
}

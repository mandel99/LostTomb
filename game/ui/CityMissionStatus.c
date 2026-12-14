#include "ui/CityMissionStatus.h"
#include "assets/SpritePixelConversion.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>

_Static_assert(offsetof(ScenarioPlayerRuntime, difficulty) == 0x47a8 &&
    offsetof(ScenarioPlayerRuntime, happiness) == 0x10 &&
    offsetof(ScenarioPlayerRuntime, countdownActive) == 0x44d0 &&
    offsetof(ScenarioPlayerRuntime, prosperityCap) == 0x46a8,
    "native mission status player fields");

static int32_t Add(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a + (uint32_t)b); }
static int32_t Sub(int32_t a, int32_t b)
{ return (int32_t)((uint32_t)a - (uint32_t)b); }

static const ScenarioPlayerRuntime *Player(
    const CityMissionStatusContext *context)
{
    return &context->players[*context->currentPlayer];
}

static void Label(const CityMissionStatusContext *c, int32_t font,
    int32_t group, int32_t entry, int32_t x, int32_t y, uint16_t color)
{
    UiTextDrawLanguage(c->text, c->smallFont, group, entry,
        x, y, font, color, *c->originX, *c->originY);
}

static void Number(const CityMissionStatusContext *c, int32_t font,
    int32_t value, const char *suffix, int32_t x, int32_t y, uint16_t color)
{
    UiTextDrawNumber(c->text, c->smallFont, value, '@', suffix,
        x, y, font, color, *c->originX, *c->originY);
}

static void Text(const CityMissionStatusContext *c,
    const char *value, int32_t x, int32_t y, uint16_t color)
{
    BitmapTextDrawNative(c->smallFont, c->text->drawing,
        (const uint8_t *)value, x, y, (int32_t)*c->smallFontId, color);
}

static int32_t MonthsLeft(const CityMissionStatusContext *c,
    int32_t finalYear)
{
    const int32_t year = *c->currentYear;
    const int32_t years = Add(year, 1) < finalYear ?
        Sub(Sub(finalYear, year), 1) : 0;
    return (int32_t)(((uint32_t)years * 3u + 3u) * 4u -
        (uint32_t)*c->currentMonth);
}

void CityDrawMissionStatus(const CityMissionStatusContext *c)
{
    BitmapTextDrawState *const drawing = c->text->drawing;
    int32_t font = *c->smallFontId;
    if (*c->royalTombTool != 0 || Player(c)->countdownActive != 0) {
        const int32_t entry = *c->royalTombTool != 0 ? 6 : 5;
        const uint16_t color = *c->pixelMode == SpritePixelModeRgb565 ?
            UINT16_C(0xff3a) : UINT16_C(0x7f9a);
        *drawing->cursorX = 0;
        Label(c, *c->smallFontId, 6, entry, 8, 47, 0);
        Label(c, font, 6, entry, 7, 46, color);
    } else if (*c->kingdomFixed == 0) {
        if (*c->timeLimit != 0) {
            int32_t year = *c->deadlineYear;
            const int32_t difficulty = Player(c)->difficulty;
            if (difficulty == 0) year = Add(year, 7);
            else if (difficulty == 1) year = Add(year, 2);
            const int32_t months = MonthsLeft(c, year);
            GraphicsAndRect(c->graphics, 1, 40, 230, 20, 0x1fe3);
            font = *c->smallFontId;
            for (int32_t x = 7; x < 9; ++x) {
                for (int32_t y = 45; y < 49; y += 2) {
                    *drawing->cursorX = 0;
                    Label(c, font, 6, 2, x, y, 0);
                    Number(c, font, months, " ", Add(*drawing->cursorX, x), y, 0);
                }
            }
            *drawing->cursorX = 0;
            Label(c, font, 6, 2, 7, 46, 0xf800);
            Number(c, font, months, " ", Add(*drawing->cursorX, 7), 46, 0xf800);
        } else if (*c->survivalLimit != 0) {
            const int32_t months = MonthsLeft(c, *c->deadlineYear);
            GraphicsAndRect(c->graphics, 1, 42, 200, 18, 0x1fe3);
            *drawing->cursorX = 0;
            Label(c, *c->smallFontId, 6, 3, 2, 46, 0xf800);
            Number(c, *c->smallFontId, months, " ",
                Add(*drawing->cursorX, 2), 46, 0xf800);
        }
    }
    *drawing->cursorX = 0;
    ActorWalkingNoOperation();
    ActorWalkingNoOperation();
    if (*c->allowAll == 1) {
        Text(c, "Allow All ", Add(*drawing->cursorX, 10), 61, 0xffff);
    }
    if (*c->debugStats != 0) {
        Number(c, *c->smallFontId, Player(c)->happiness,
            " Happiness", 2, 80, 0);
        Number(c, *c->smallFontId, Player(c)->happiness,
            " Happiness", 1, 81, 0xffff);
        Number(c, *c->smallFontId, Player(c)->prosperityCap,
            " Max prosperity", 2, 100, 0);
        Number(c, *c->smallFontId, Player(c)->prosperityCap,
            " Max prosperity", 1, 101, 0xffff);
    }
    const int32_t savedCursor = *drawing->cursorX;
    if (*c->debugEffect != 0) {
        *drawing->cursorX = 0;
        Label(c, *c->smallFontId, 157, *c->debugGod, 0, 121, 0xffff);
        const char *message = NULL;
        switch (*c->debugEffect) {
        case 1: message = "Major Good"; break;
        case 2: message = "Minor Good"; break;
        case 3: message = "Major Bad"; break;
        case 4: message = "Minor Bad"; break;
        default: break;
        }
        if (message != NULL) Text(c, message, Add(*drawing->cursorX, 1), 121, 0xffff);
        Text(c, "Event", *drawing->cursorX, 101, 0xffff);
        Number(c, *c->smallFontId, *c->debugArgument,
            "Level", Add(*drawing->cursorX, 2), 121, 0xffff);
    }
    *drawing->cursorX = savedCursor;
    if (*c->gamePaused != 0) {
        const int32_t left = Sub(CityViewGetViewportWidthPixels(
            c->view), 448) / 2;
        PanelFrameDrawNative(c->panel, left, 40, 28, 3);
        UiTextDrawCenteredLanguage(c->text, c->normalFont,
            13, 2, left, 58, 448, *c->normalFontId, 0,
            *c->originX, *c->originY);
    }
}

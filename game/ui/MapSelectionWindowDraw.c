/* Map and mission selection window. */
#include "ui/MapSelectionWindowDraw.h"
#include "ui/MenuModeIds.h"

#include "scenario/CampaignFile.h"

#include <stddef.h>
#include <string.h>

/* The selected entry of the 0x4C-byte mission records at 0x007009DC. */
static const CampaignMissionRecord *MissionRecord(const MapSelectionDrawContext *c)
{
    return (const CampaignMissionRecord *)(const void *)c->missions + (int32_t)*c->mission;
}

static void Goal(const MapSelectionDrawContext *c, const MapSelectionDrawOperations *o,
    int32_t value, int32_t group, int32_t entry, int32_t y)
{
    const int32_t x0 = *c->originX, color = *c->colorNormal;
    *c->textWidth = 0;
    o->drawNumber(o->userData, value, 0x40, c->numberSuffix, x0 + 0x19a, y, color, 0);
    o->drawCatalog(o->userData, group, entry, *c->textWidth + 0x5a + x0 + 0x140, y, color, 0);
}

static void BriefingLine(const MapSelectionDrawContext *c,
    const MapSelectionDrawOperations *o, int32_t entry, const int32_t *value, int32_t y)
{
    *c->textWidth = 0;
    o->selectText(o->userData, 0x12a, entry);
    o->drawNumberBetween(o->userData, *value, *c->currentText, c->emptyText,
        *c->textWidth + 0x19 + *c->originX + 0x140, y, 0x10e, *c->colorNormal, 0);
}

static void DrawScenarioFacts(const MapSelectionDrawContext *c,
    const MapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->originX, y0 = *c->originY, color = *c->colorNormal;
    const int32_t x = x0 + 0x14f;
    int32_t entry, value, level;

    o->drawCatalogCentered(o->userData, 0x2c, (int32_t)(*c->climate & 0xffu) + 0x4d, x, y0 + 0x7d,
        0x104, color, 0);
    switch (*c->mapSize) {
    case 0x38: entry = 0x79; break;
    case 0x54: entry = 0x7a; break;
    case 0x70: entry = 0x7b; break;
    case 0x8c: entry = 0x7c; break;
    case 0xaa: entry = 0x7d; break;
    default: entry = 0x7e; break;
    }
    o->drawCatalogCentered(o->userData, 0x2c, entry, x, y0 + 0x91, 0x104, color, 0);
    value = o->invasionCount(o->userData);
    entry = value < 1 ? 0x70 : value < 3 ? 0x71 : value < 5 ? 0x72 : value < 0x0b ? 0x73 : 0x74;
    o->drawCatalogCentered(o->userData, 0x2c, entry, x, y0 + 0xa5, 0x104, color, 0);
    value = o->rating(o->userData);
    level = value < 0x65 ? 0 : value < 0xc9 ? 1 : value < 0x191 ? 2 : value < 0x259 ? 3
        : value < 0x385 ? 4 : value < 0x515 ? 5 : value < 0x6a5 ? 6 : value < 0x835 ? 7
        : 8 + (value > 0x9c4);
    o->drawCatalogCentered(o->userData, 0x20, level + 0x16, x, y0 + 0xb9, 0x104, color, 0);
    if (*c->openPlay == 0) {
        o->drawCatalogCentered(o->userData, 0x2c, 0x7f, x, y0 + 0xd9, 0x104, *c->colorHighlight, 0);
        if (*c->goalCulture != 0) {
            Goal(c, o, *c->goalCultureValue, 0x2c, 0x81, y0 + 0xf5);
        }
        if (*c->goalProsperity != 0) {
            Goal(c, o, *c->goalProsperityValue, 0x2c, 0x82, y0 + 0x105);
        }
        if (*c->goalKingdom != 0) {
            Goal(c, o, *c->goalKingdomValue, 0x2c, 0x84, y0 + 0x115);
        }
        if (*c->goalPopulation != 0) {
            Goal(c, o, *c->goalPopulationValue, 0x2c, 0x85, y0 + 0x125);
        }
        if (*c->goalHouses != 0) {
            Goal(c, o, *c->goalHouses, 0x1d, *c->goalHouseLevel + (*c->goalHouses > 1 ? 0x14 : 0),
                y0 + 0x135);
        }
        if (*c->deadlineGoalEnabled != 0) {
            Goal(c, o, *c->deadlineYears, 0x2c, 0x87, y0 + 0x145);
        }
        if (*c->survivalGoalEnabled != 0) {
            Goal(c, o, *c->survivalYears, 0x2c, 0x86, y0 + 0x145);
        }
        for (int32_t i = 0; i < 3; ++i) {
            *c->textWidth = 0;
            if (c->requirements[i] != 0) {
                o->drawCatalogCentered(o->userData, 0xc6, c->requirements[i], x0 + 0x15e,
                    y0 + 0x155 + i * 0x10, 0x104, color, 0);
            }
        }
    } else {
        o->drawWrapped(o->userData, 0x91, 0, x0 + 0x159, y0 + 0xe1, 0x104, color, 0);
    }
    if (*c->editorActive == 0) {
        *c->textWidth = 0;
        o->drawCatalog(o->userData, 0x2c, 0xd8, x0 + 0x19a, y0 + 0x188, color, 0);
        o->drawCatalog(o->userData, 0x99, *c->difficulty + 1, *c->textWidth + 0x5a + x0 + 0x140,
            y0 + 0x188, color, 0);
    }
}

static void DrawBriefing(const MapSelectionDrawContext *c,
    const MapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->originX, y0 = *c->originY;

    o->drawWrapped(o->userData, 0x129, *c->mission, x0 + 0x159, y0 + 0x7d, 0x10e, *c->colorNormal, 0);
    if (*c->goalCulture != 0) {
        BriefingLine(c, o, 0, &MissionRecord(c)->ratingCulture, y0 + 0x11d);
    }
    if (*c->goalProsperity != 0) {
        BriefingLine(c, o, 1, &MissionRecord(c)->ratingProsperity, y0 + 0x12d);
    }
    if (*c->goalKingdom != 0) {
        BriefingLine(c, o, 3, &MissionRecord(c)->ratingKingdom, y0 + 0x13d);
    }
    if (*c->goalPopulation != 0) {
        BriefingLine(c, o, 4, &MissionRecord(c)->population, y0 + 0x14d);
    }
    BriefingLine(c, o, 5, &MissionRecord(c)->treasury, y0 + 0x15d);
    *c->textWidth = 0;
    o->selectText(o->userData, 0x12a, 7);
    o->selectTextSecondary(o->userData, 0x99, MissionRecord(c)->difficulty + 1);
    o->drawTextPair(o->userData, *c->currentText, *c->secondaryText,
        *c->textWidth + 0x0f + x0 + 0x140, y0 + 0x16d, 0x10e, *c->colorNormal, 0);
    *c->textWidth = 0;
    o->selectText(o->userData, 0x12a, 6);
    o->selectTextSecondary(o->userData, 0x12a, 9);
    o->drawNumberBetween(o->userData, MissionRecord(c)->months / 12, *c->currentText, *c->secondaryText,
        *c->textWidth + 0x19 + x0 + 0x140, y0 + 0x17d, 0x10e, *c->colorNormal, 0);
    *c->textWidth = 0;
    o->selectText(o->userData, 0x12a, 8);
    o->drawNumberBetween(o->userData, MissionRecord(c)->score, *c->currentText, c->emptyText,
        *c->textWidth + 0x19 + x0 + 0x140, y0 + 0x18d, 0x10e, *c->colorHighlight, 0);
}

void MapSelectionWindowDraw(const MapSelectionDrawContext *c,
    const MapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->originX, y0 = *c->originY;
    const int campaign = *c->mapList == MapSelectionListCampaignMissions;
    int32_t image, color, x, entry;

    *c->viewX = (0x400 - *c->screenWidth) / 2;
    *c->viewY = (0x300 - *c->screenHeight) / 2;
    *c->viewWidth = *c->screenWidth;
    *c->rightButtonReleased = 0;
    *c->leftButtonReleased = 0;
    *c->viewHeight = *c->screenHeight;
    if (*c->redraw == 1) {
        if (*c->editorActive == 1) {
            o->drawImage(o->userData, *c->editorBackground, 0, 0);
        } else {
            o->drawImage(o->userData, *c->mapList == MapSelectionListCustomMaps ? *c->customBackground
                : *c->campaignBackground, *c->originX - 0xc0, *c->originY - 0x90);
        }
    }
    *c->uiRedraw = 1;
    o->innerPanel(o->userData, *c->originX + 0x11e, *c->originY + (campaign ? 0xfc : 0xdc) + 0x16, 2,
        (campaign ? 0x0d : 0x0f) - 3);
    o->drawList(o->userData);
    o->drawScrollbar(o->userData);
    image = *c->scenarioImage <= 0x12 ? *c->scenarioImage + *c->scenarioImagesLow
        : *c->scenarioImage + *c->scenarioImagesHigh - 0x13;
    o->drawImage(o->userData, image, x0 + 0x4e, y0 + (campaign ? 0x38 : 0x24));
    if (campaign) {
        char title[200];
        const int32_t saved = *c->tokenMode;
        o->selectText(o->userData, 0x125, 6);
        *c->tokenMode = 0;
        o->expandText(o->userData, *c->currentText, title, 200);
        *c->tokenMode = saved;
        o->drawCentered(o->userData, title, *c->originX + 0x14, *c->originY + 0x11, 600, *c->colorTitle, 0);
    }
    o->drawCentered(o->userData, c->mapName, x0 + 0x14f, y0 + 0x41, 0x104, *c->colorNormal, 0);
    o->drawCentered(o->userData, c->description, x0 + 0x14f, y0 + 0x55, 0x104, *c->colorHighlight, 0);
    o->drawYear(o->userData, 1, *c->startYear, x0 + 0x19a, y0 + 0x69, *c->colorNormal, 0);
    if (*c->mapInfo == MapSelectionInfoObjectives) {
        DrawScenarioFacts(c, o);
    } else if (MissionRecord(c)->score == 0) {
        o->drawWrapped(o->userData, 0x131, 0, x0 + 0x159, y0 + 0x7d, 0x104, *c->colorNormal, 0);
    } else {
        DrawBriefing(c, o);
    }
    if (o->entryKind(o->userData, *c->selectedFile) == 2) {
        x = x0 + 0x160;
        entry = 0x15;
        color = *c->colorNormal;
    } else {
        color = *c->colorButton;
        if (*c->editorActive != 0) {
            x = x0 + 0x1ea;
            entry = 0xd6;
        } else if (campaign) {
            o->drawCatalog(o->userData, 0x2c, 0xd9, x0 + 0x17c, y0 + 0x1be, color, 0);
            o->drawCatalog(o->userData, 0x2c, 0xd7, x0 + 0x1cc, y0 + 0x1be, color, 0);
            o->drawCatalogCentered(o->userData, 0x2c, (*c->mapInfo != MapSelectionInfoObjectives) + 0xdc,
                *c->originX + 0x162, *c->originY + 0x19e, 0xfa, *c->colorNormal, 0);
            return;
        } else {
            x = x0 + 0x1f9;
            entry = 0x88;
        }
    }
    o->drawCatalog(o->userData, 0x2c, entry, x, y0 + 0x1be, color, 0);
}

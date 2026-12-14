#include "ui/TerrainPanels.h"

#include "core/StaticObjects.h"

enum {
    GroupBuildingTypes = 41, GroupIrrigationDitch = 141,
    GroupGardens = 79, GroupPlaza = 137, GroupRubble = 140,
    HelpGardens = 79, HelpDitch = 59, HelpPlaza = 79, HelpRubble = 0,
    TextTitle = 0, TextDescription = 1, DitchWatered = 1, DitchDry = 2,
    Block = 16, TitleY = 10, TextX = 32
};

/* The native passes each panel's sound file to 0x0047D350, a no-op in this
   build, and clears the first-draw flag. */
static void FirstDraw(const TerrainPanelContext *c)
{
    if (c->window->firstDraw != 0) {
        (void)NativeReturnZero0047d350();
        c->window->firstDraw = 0;
    }
}

static void FrameAndTitle(const TerrainPanelContext *c, int32_t group)
{
    const BuildingInfoLiveState *w = c->window;
    c->panel(c->userData, w->x, w->y, w->widthBlocks, w->heightBlocks);
    c->centered(c->userData, group, TextTitle, w->x, w->y + TitleY,
        w->widthBlocks * Block, *c->titleFont, 0, w->x, w->y);
}

static void Description(const TerrainPanelContext *c, int32_t group,
    int32_t entry, int32_t y)
{
    const BuildingInfoLiveState *w = c->window;
    c->multiline(c->userData, group, entry, w->x + TextX, y,
        (w->widthBlocks - 4) * Block, *c->normalFont, 0, w->x, w->y);
}

/* Native 0x004FE300. */
void DrawGardensPanel(const TerrainPanelContext *c)
{
    c->window->helpId = HelpGardens;
    FirstDraw(c);
    FrameAndTitle(c, GroupGardens);
    Description(c, GroupGardens, TextDescription,
        c->window->heightBlocks * Block + c->window->y - 158);
}

/* Native 0x004FE630. */
void DrawCanalPanel(const TerrainPanelContext *c)
{
    c->window->helpId = HelpDitch;
    FirstDraw(c);
    FrameAndTitle(c, GroupIrrigationDitch);
    Description(c, GroupIrrigationDitch,
        c->window->details.canal != 0 ? DitchWatered : DitchDry,
        (c->window->heightBlocks - 8) * Block + c->window->y);
}

/* Native 0x004FE730. */
void DrawPlazaPanel(const TerrainPanelContext *c)
{
    c->window->helpId = HelpPlaza;
    FirstDraw(c);
    c->prepareWalkerList(c->userData);
    FrameAndTitle(c, GroupPlaza);
    c->drawWalkerList(c->userData);
    Description(c, GroupPlaza, TextDescription,
        c->window->heightBlocks * Block + c->window->y - 113);
}

/* Native 0x005058F0. */
void DrawRuinsPanel(const TerrainPanelContext *c)
{
    const BuildingInfoLiveState *w = c->window;
    c->window->helpId = HelpRubble;
    FirstDraw(c);
    FrameAndTitle(c, GroupRubble);
    c->language(c->userData, GroupBuildingTypes, w->details.rubbleType,
        w->x + TextX, w->heightBlocks * Block + w->y - 173,
        *c->normalFont, 0, w->x, w->y);
    Description(c, GroupRubble, TextDescription,
        w->heightBlocks * Block + w->y - 143);
}

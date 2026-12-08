#include "pharaoh/ui/terrain_panels.h"

#include "pharaoh/core/static_objects.h"

enum {
    GROUP_BUILDING_TYPES = 41, GROUP_IRRIGATION_DITCH = 141,
    GROUP_GARDENS = 79, GROUP_PLAZA = 137, GROUP_RUBBLE = 140,
    HELP_GARDENS = 79, HELP_DITCH = 59, HELP_PLAZA = 79, HELP_RUBBLE = 0,
    TEXT_TITLE = 0, TEXT_DESCRIPTION = 1, DITCH_WATERED = 1, DITCH_DRY = 2,
    BLOCK = 16, TITLE_Y = 10, TEXT_X = 32
};

/* The native passes each panel's sound file to 0x0047D350, a no-op in this
   build, and clears the first-draw flag. */
static void first_draw(const PharaohTerrainPanelContext *c)
{
    if (c->window->first_draw != 0) {
        (void)pharaoh_native_return_zero_0047d350();
        c->window->first_draw = 0;
    }
}

static void frame_and_title(const PharaohTerrainPanelContext *c, int32_t group)
{
    const PharaohBuildingInfoLiveState *w = c->window;
    c->panel(c->user_data, w->x, w->y, w->width_blocks, w->height_blocks);
    c->centered(c->user_data, group, TEXT_TITLE, w->x, w->y + TITLE_Y,
        w->width_blocks * BLOCK, *c->title_font, 0, w->x, w->y);
}

static void description(const PharaohTerrainPanelContext *c, int32_t group,
    int32_t entry, int32_t y)
{
    const PharaohBuildingInfoLiveState *w = c->window;
    c->multiline(c->user_data, group, entry, w->x + TEXT_X, y,
        (w->width_blocks - 4) * BLOCK, *c->normal_font, 0, w->x, w->y);
}

/* Native 0x004FE300. */
void pharaoh_draw_gardens_panel(const PharaohTerrainPanelContext *c)
{
    c->window->help_id = HELP_GARDENS;
    first_draw(c);
    frame_and_title(c, GROUP_GARDENS);
    description(c, GROUP_GARDENS, TEXT_DESCRIPTION,
        c->window->height_blocks * BLOCK + c->window->y - 158);
}

/* Native 0x004FE630. */
void pharaoh_draw_canal_panel(const PharaohTerrainPanelContext *c)
{
    c->window->help_id = HELP_DITCH;
    first_draw(c);
    frame_and_title(c, GROUP_IRRIGATION_DITCH);
    description(c, GROUP_IRRIGATION_DITCH,
        c->window->details.canal != 0 ? DITCH_WATERED : DITCH_DRY,
        (c->window->height_blocks - 8) * BLOCK + c->window->y);
}

/* Native 0x004FE730. */
void pharaoh_draw_plaza_panel(const PharaohTerrainPanelContext *c)
{
    c->window->help_id = HELP_PLAZA;
    first_draw(c);
    c->prepare_walker_list(c->user_data);
    frame_and_title(c, GROUP_PLAZA);
    c->draw_walker_list(c->user_data);
    description(c, GROUP_PLAZA, TEXT_DESCRIPTION,
        c->window->height_blocks * BLOCK + c->window->y - 113);
}

/* Native 0x005058F0. */
void pharaoh_draw_ruins_panel(const PharaohTerrainPanelContext *c)
{
    const PharaohBuildingInfoLiveState *w = c->window;
    c->window->help_id = HELP_RUBBLE;
    first_draw(c);
    frame_and_title(c, GROUP_RUBBLE);
    c->language(c->user_data, GROUP_BUILDING_TYPES, w->details.rubble_type,
        w->x + TEXT_X, w->height_blocks * BLOCK + w->y - 173,
        *c->normal_font, 0, w->x, w->y);
    description(c, GROUP_RUBBLE, TEXT_DESCRIPTION,
        w->height_blocks * BLOCK + w->y - 143);
}

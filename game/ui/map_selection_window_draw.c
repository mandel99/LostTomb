/* Map and mission selection window. */
#include "pharaoh/ui/map_selection_window_draw.h"
#include "pharaoh/ui/menu_mode_ids.h"

#include "pharaoh/scenario/campaign_file.h"

#include <stddef.h>
#include <string.h>

/* The selected entry of the 0x4C-byte mission records at 0x007009DC. */
static const PharaohCampaignMissionRecord *mission_record(const PharaohMapSelectionDrawContext *c)
{
    return (const PharaohCampaignMissionRecord *)(const void *)c->missions + (int32_t)*c->mission;
}

static void goal(const PharaohMapSelectionDrawContext *c, const PharaohMapSelectionDrawOperations *o,
    int32_t value, int32_t group, int32_t entry, int32_t y)
{
    const int32_t x0 = *c->origin_x, color = *c->color_normal;
    *c->text_width = 0;
    o->draw_number(o->user_data, value, 0x40, c->number_suffix, x0 + 0x19a, y, color, 0);
    o->draw_catalog(o->user_data, group, entry, *c->text_width + 0x5a + x0 + 0x140, y, color, 0);
}

static void briefing_line(const PharaohMapSelectionDrawContext *c,
    const PharaohMapSelectionDrawOperations *o, int32_t entry, const int32_t *value, int32_t y)
{
    *c->text_width = 0;
    o->select_text(o->user_data, 0x12a, entry);
    o->draw_number_between(o->user_data, *value, *c->current_text, c->empty_text,
        *c->text_width + 0x19 + *c->origin_x + 0x140, y, 0x10e, *c->color_normal, 0);
}

static void draw_scenario_facts(const PharaohMapSelectionDrawContext *c,
    const PharaohMapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->origin_x, y0 = *c->origin_y, color = *c->color_normal;
    const int32_t x = x0 + 0x14f;
    int32_t entry, value, level;

    o->draw_catalog_centered(o->user_data, 0x2c, (int32_t)(*c->climate & 0xffu) + 0x4d, x, y0 + 0x7d,
        0x104, color, 0);
    switch (*c->map_size) {
    case 0x38: entry = 0x79; break;
    case 0x54: entry = 0x7a; break;
    case 0x70: entry = 0x7b; break;
    case 0x8c: entry = 0x7c; break;
    case 0xaa: entry = 0x7d; break;
    default: entry = 0x7e; break;
    }
    o->draw_catalog_centered(o->user_data, 0x2c, entry, x, y0 + 0x91, 0x104, color, 0);
    value = o->invasion_count(o->user_data);
    entry = value < 1 ? 0x70 : value < 3 ? 0x71 : value < 5 ? 0x72 : value < 0x0b ? 0x73 : 0x74;
    o->draw_catalog_centered(o->user_data, 0x2c, entry, x, y0 + 0xa5, 0x104, color, 0);
    value = o->rating(o->user_data);
    level = value < 0x65 ? 0 : value < 0xc9 ? 1 : value < 0x191 ? 2 : value < 0x259 ? 3
        : value < 0x385 ? 4 : value < 0x515 ? 5 : value < 0x6a5 ? 6 : value < 0x835 ? 7
        : 8 + (value > 0x9c4);
    o->draw_catalog_centered(o->user_data, 0x20, level + 0x16, x, y0 + 0xb9, 0x104, color, 0);
    if (*c->open_play == 0) {
        o->draw_catalog_centered(o->user_data, 0x2c, 0x7f, x, y0 + 0xd9, 0x104, *c->color_highlight, 0);
        if (*c->goal_culture != 0) {
            goal(c, o, *c->goal_culture_value, 0x2c, 0x81, y0 + 0xf5);
        }
        if (*c->goal_prosperity != 0) {
            goal(c, o, *c->goal_prosperity_value, 0x2c, 0x82, y0 + 0x105);
        }
        if (*c->goal_kingdom != 0) {
            goal(c, o, *c->goal_kingdom_value, 0x2c, 0x84, y0 + 0x115);
        }
        if (*c->goal_population != 0) {
            goal(c, o, *c->goal_population_value, 0x2c, 0x85, y0 + 0x125);
        }
        if (*c->goal_houses != 0) {
            goal(c, o, *c->goal_houses, 0x1d, *c->goal_house_level + (*c->goal_houses > 1 ? 0x14 : 0),
                y0 + 0x135);
        }
        if (*c->goal_c50 != 0) {
            goal(c, o, *c->goal_c54, 0x2c, 0x87, y0 + 0x145);
        }
        if (*c->goal_c48 != 0) {
            goal(c, o, *c->goal_c4c, 0x2c, 0x86, y0 + 0x145);
        }
        for (int32_t i = 0; i < 3; ++i) {
            *c->text_width = 0;
            if (c->requirements[i] != 0) {
                o->draw_catalog_centered(o->user_data, 0xc6, c->requirements[i], x0 + 0x15e,
                    y0 + 0x155 + i * 0x10, 0x104, color, 0);
            }
        }
    } else {
        o->draw_wrapped(o->user_data, 0x91, 0, x0 + 0x159, y0 + 0xe1, 0x104, color, 0);
    }
    if (*c->editor_active == 0) {
        *c->text_width = 0;
        o->draw_catalog(o->user_data, 0x2c, 0xd8, x0 + 0x19a, y0 + 0x188, color, 0);
        o->draw_catalog(o->user_data, 0x99, *c->difficulty + 1, *c->text_width + 0x5a + x0 + 0x140,
            y0 + 0x188, color, 0);
    }
}

static void draw_briefing(const PharaohMapSelectionDrawContext *c,
    const PharaohMapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->origin_x, y0 = *c->origin_y;

    o->draw_wrapped(o->user_data, 0x129, *c->mission, x0 + 0x159, y0 + 0x7d, 0x10e, *c->color_normal, 0);
    if (*c->goal_culture != 0) {
        briefing_line(c, o, 0, &mission_record(c)->rating_culture, y0 + 0x11d);
    }
    if (*c->goal_prosperity != 0) {
        briefing_line(c, o, 1, &mission_record(c)->rating_prosperity, y0 + 0x12d);
    }
    if (*c->goal_kingdom != 0) {
        briefing_line(c, o, 3, &mission_record(c)->rating_kingdom, y0 + 0x13d);
    }
    if (*c->goal_population != 0) {
        briefing_line(c, o, 4, &mission_record(c)->population, y0 + 0x14d);
    }
    briefing_line(c, o, 5, &mission_record(c)->treasury, y0 + 0x15d);
    *c->text_width = 0;
    o->select_text(o->user_data, 0x12a, 7);
    o->select_text_secondary(o->user_data, 0x99, mission_record(c)->difficulty + 1);
    o->draw_text_pair(o->user_data, *c->current_text, *c->secondary_text,
        *c->text_width + 0x0f + x0 + 0x140, y0 + 0x16d, 0x10e, *c->color_normal, 0);
    *c->text_width = 0;
    o->select_text(o->user_data, 0x12a, 6);
    o->select_text_secondary(o->user_data, 0x12a, 9);
    o->draw_number_between(o->user_data, mission_record(c)->months / 12, *c->current_text, *c->secondary_text,
        *c->text_width + 0x19 + x0 + 0x140, y0 + 0x17d, 0x10e, *c->color_normal, 0);
    *c->text_width = 0;
    o->select_text(o->user_data, 0x12a, 8);
    o->draw_number_between(o->user_data, mission_record(c)->score, *c->current_text, c->empty_text,
        *c->text_width + 0x19 + x0 + 0x140, y0 + 0x18d, 0x10e, *c->color_highlight, 0);
}

void pharaoh_map_selection_window_draw(const PharaohMapSelectionDrawContext *c,
    const PharaohMapSelectionDrawOperations *o)
{
    const int32_t x0 = *c->origin_x, y0 = *c->origin_y;
    const int campaign = *c->map_list == MapSelectionListCampaignMissions;
    int32_t image, color, x, entry;

    *c->view_x = (0x400 - *c->screen_width) / 2;
    *c->view_y = (0x300 - *c->screen_height) / 2;
    *c->view_width = *c->screen_width;
    *c->flag_df8 = 0;
    *c->flag_e04 = 0;
    *c->view_height = *c->screen_height;
    if (*c->redraw == 1) {
        if (*c->editor_active == 1) {
            o->draw_image(o->user_data, *c->editor_background, 0, 0);
        } else {
            o->draw_image(o->user_data, *c->map_list == MapSelectionListCustomMaps ? *c->custom_background
                : *c->campaign_background, *c->origin_x - 0xc0, *c->origin_y - 0x90);
        }
    }
    *c->flag_dc9 = 1;
    o->inner_panel(o->user_data, *c->origin_x + 0x11e, *c->origin_y + (campaign ? 0xfc : 0xdc) + 0x16, 2,
        (campaign ? 0x0d : 0x0f) - 3);
    o->draw_list(o->user_data);
    o->draw_scrollbar(o->user_data);
    image = *c->scenario_image <= 0x12 ? *c->scenario_image + *c->scenario_images_low
        : *c->scenario_image + *c->scenario_images_high - 0x13;
    o->draw_image(o->user_data, image, x0 + 0x4e, y0 + (campaign ? 0x38 : 0x24));
    if (campaign) {
        char title[200];
        const int32_t saved = *c->token_mode;
        o->select_text(o->user_data, 0x125, 6);
        *c->token_mode = 0;
        o->expand_text(o->user_data, *c->current_text, title, 200);
        *c->token_mode = saved;
        o->draw_centered(o->user_data, title, *c->origin_x + 0x14, *c->origin_y + 0x11, 600, *c->color_title, 0);
    }
    o->draw_centered(o->user_data, c->map_name, x0 + 0x14f, y0 + 0x41, 0x104, *c->color_normal, 0);
    o->draw_centered(o->user_data, c->description, x0 + 0x14f, y0 + 0x55, 0x104, *c->color_highlight, 0);
    o->draw_year(o->user_data, 1, *c->start_year, x0 + 0x19a, y0 + 0x69, *c->color_normal, 0);
    if (*c->map_info == MapSelectionInfoObjectives) {
        draw_scenario_facts(c, o);
    } else if (mission_record(c)->score == 0) {
        o->draw_wrapped(o->user_data, 0x131, 0, x0 + 0x159, y0 + 0x7d, 0x104, *c->color_normal, 0);
    } else {
        draw_briefing(c, o);
    }
    if (o->entry_kind(o->user_data, *c->selected_file) == 2) {
        x = x0 + 0x160;
        entry = 0x15;
        color = *c->color_normal;
    } else {
        color = *c->color_button;
        if (*c->editor_active != 0) {
            x = x0 + 0x1ea;
            entry = 0xd6;
        } else if (campaign) {
            o->draw_catalog(o->user_data, 0x2c, 0xd9, x0 + 0x17c, y0 + 0x1be, color, 0);
            o->draw_catalog(o->user_data, 0x2c, 0xd7, x0 + 0x1cc, y0 + 0x1be, color, 0);
            o->draw_catalog_centered(o->user_data, 0x2c, (*c->map_info != MapSelectionInfoObjectives) + 0xdc,
                *c->origin_x + 0x162, *c->origin_y + 0x19e, 0xfa, *c->color_normal, 0);
            return;
        } else {
            x = x0 + 0x1f9;
            entry = 0x88;
        }
    }
    o->draw_catalog(o->user_data, 0x2c, entry, x, y0 + 0x1be, color, 0);
}

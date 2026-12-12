#include "pharaoh/ui/monument_names.h"
#include "pharaoh/commerce/resource_ids.h"
#include <string.h>
#include "pharaoh/scenario/player_record.h"
#include "pharaoh/monuments/definitions.h"

enum { NameGroup = 0xB2 };

static const char *select_name(const PharaohMonumentNameContext *c, int32_t entry)
{
    const char *const saved = *c->current_text;
    c->select_text(c->user_data, NameGroup, entry);
    const char *const name = *c->current_text;
    *c->current_text = saved;
    return name;
}

const char *pharaoh_monument_name(const PharaohMonumentNameContext *c, int32_t building)
{
    /* 0x00510F34: types 222..236 to the 0x00510F14 cases; 7 keeps entry 0. */
    static const uint8_t by_type[15] = {0, 7, 7, 1, 7, 7, 2, 3, 7, 7, 7, 7, 4, 5, 6};
    static const int8_t type_entry[8] = {0x59, 0x51, 0x58, 0x53, 0x54, 0x55, 0x56, 0};
    /* 0x00510F44: definition subkinds 1..14; -1 returns NULL. */
    static const int8_t subkind_entry[14] = {0x4F, 0x4E, 0x50, 0x59, 0x58, 0x51, 0x57,
        -1, -1, 0x53, 0x54, 0x55, 0x56, 0x52};
    /* 0x00510F7C: pyramid styles 1..5. */
    static const int8_t style_entry[5] = {0x4C, 0x4D, 0x4B, 0x4A, 0x49};
    const int32_t root = pharaoh_building_follow_link(c->buildings, building);
    const PharaohBuildingTypeRecord *const b = &c->buildings[root];
    int32_t entry = 0;
    if (b->runtime_value_016 == -1) {
        const uint32_t index = (uint32_t)((int32_t)b->building_type - 222);
        if (index <= 14) entry = type_entry[by_type[index]];
        return select_name(c, entry);
    }
    const int32_t *const goals =
        ((const PharaohScenarioPlayerRuntime *)(const void *)c->players + *c->current_player)->monument_building_ids;
    int32_t slot = 0;
    for (;; ++slot) {
        int32_t id;
        if (slot >= 3) return NULL;
        id = goals[slot];
        if (id == root) break;
    }
    const int32_t goal = c->goal_definition_ids[slot];
    if (goal < 0) return NULL;
    const PharaohMonumentDefinition *const d = &c->definitions[goal];
    if (d->kind == MonumentKindPyramid) {
        const uint32_t style = (uint32_t)(*c->pyramid_style - 1);
        if (style > 4) return NULL;
        entry = style_entry[style];
    } else {
        const uint32_t subkind = (uint32_t)(d->subkind - 1);
        if (subkind > 13 || subkind_entry[subkind] < 0) return NULL;
        entry = subkind_entry[subkind];
    }
    return select_name(c, entry);
}

const char *pharaoh_monument_resource_name(const PharaohMonumentNameContext *c,
    int32_t resource)
{
    int32_t entry;
    switch (resource) {
    case ResourceBricks: entry = 0x5E; break; /* bricks */
    case ResourcePlainStone: entry = 0x5A; break;
    case ResourceLimestone: entry = 0x5B; break;
    case ResourceGranite: entry = 0x5C; break; /* granite */
    case ResourceCopper: entry = 0x60; break; /* copper */
    case ResourceSandstone: entry = 0x5D; break;
    case ResourceMarble: entry = 0x5F; break;
    default: return NULL;
    }
    return select_name(c, entry);
}

#include "ui/MonumentNames.h"
#include "commerce/ResourceIds.h"
#include <string.h>
#include "scenario/PlayerRecord.h"
#include "monuments/Definitions.h"

enum { NameGroup = 0xB2 };

static const char *SelectName(const MonumentNameContext *c, int32_t entry)
{
    const char *const saved = *c->currentText;
    c->selectText(c->userData, NameGroup, entry);
    const char *const name = *c->currentText;
    *c->currentText = saved;
    return name;
}

const char *MonumentName(const MonumentNameContext *c, int32_t building)
{
    /* 0x00510F34: types 222..236 to the 0x00510F14 cases; 7 keeps entry 0. */
    static const uint8_t byType[15] = {0, 7, 7, 1, 7, 7, 2, 3, 7, 7, 7, 7, 4, 5, 6};
    static const int8_t typeEntry[8] = {0x59, 0x51, 0x58, 0x53, 0x54, 0x55, 0x56, 0};
    /* 0x00510F44: definition subkinds 1..14; -1 returns NULL. */
    static const int8_t subkindEntry[14] = {0x4F, 0x4E, 0x50, 0x59, 0x58, 0x51, 0x57,
        -1, -1, 0x53, 0x54, 0x55, 0x56, 0x52};
    /* 0x00510F7C: pyramid styles 1..5. */
    static const int8_t styleEntry[5] = {0x4C, 0x4D, 0x4B, 0x4A, 0x49};
    const int32_t root = BuildingFollowLink(c->buildings, building);
    const BuildingTypeRecord *const b = &c->buildings[root];
    int32_t entry = 0;
    if (b->runtimeValue016 == -1) {
        const uint32_t index = (uint32_t)((int32_t)b->buildingType - 222);
        if (index <= 14) entry = typeEntry[byType[index]];
        return SelectName(c, entry);
    }
    const int32_t *const goals =
        ((const ScenarioPlayerRuntime *)(const void *)c->players + *c->currentPlayer)->monumentBuildingIds;
    int32_t slot = 0;
    for (;; ++slot) {
        int32_t id;
        if (slot >= 3) return NULL;
        id = goals[slot];
        if (id == root) break;
    }
    const int32_t goal = c->goalDefinitionIds[slot];
    if (goal < 0) return NULL;
    const MonumentDefinition *const d = &c->definitions[goal];
    if (d->kind == MonumentKindPyramid) {
        const uint32_t style = (uint32_t)(*c->pyramidStyle - 1);
        if (style > 4) return NULL;
        entry = styleEntry[style];
    } else {
        const uint32_t subkind = (uint32_t)(d->subkind - 1);
        if (subkind > 13 || subkindEntry[subkind] < 0) return NULL;
        entry = subkindEntry[subkind];
    }
    return SelectName(c, entry);
}

const char *MonumentResourceName(const MonumentNameContext *c,
    int32_t resource)
{
    int32_t entry;
    switch (resource) {
    case Bricks: entry = 0x5E; break; /* bricks */
    case PlainStone: entry = 0x5A; break;
    case Limestone: entry = 0x5B; break;
    case Granite: entry = 0x5C; break; /* granite */
    case Copper: entry = 0x60; break; /* copper */
    case Sandstone: entry = 0x5D; break;
    case Marble: entry = 0x5F; break;
    default: return NULL;
    }
    return SelectName(c, entry);
}

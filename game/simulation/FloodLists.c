#include "simulation/FloodBuild.h"
#include "runtime/PlatformMeasureSpeed.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(void *) != 4 ||
    (sizeof(FloodList) == 28 && sizeof(FloodTile) == 28 &&
     sizeof(FloodSortedLink) == 16 &&
     offsetof(FloodWorld, lists) == 0x32c64 &&
     offsetof(FloodWorld, progress) == 0x32fb8 &&
     offsetof(FloodWorld, hasFloodplain) == 0x32fbc),
    "native flood object layout changed");

static void *Allocate(FloodListsContext *c, uint32_t bytes)
{
    if (c->heap != NULL) return CrtOperatorNew(c->heap, bytes);
    return c->memory != NULL ?
        c->memory->allocate(c->memory->userData, bytes) : malloc(bytes);
}

static void Release(FloodListsContext *c, void *p)
{
    if (c->heap != NULL) { CrtFree(c->heap, p); return; }
    if (c->memory != NULL) c->memory->release(c->memory->userData, p);
    else free(p);
}

void FloodListClear(FloodListsContext *c, FloodList *list)
{
    if (list->count == 0) return;
    FloodSortedLink *scan = list->headLink;
    list->cursorTile = scan != NULL ? scan->item : NULL;
    if (scan != NULL) scan = scan->next;
    while (list->cursorTile != NULL) {
        FloodTile *const next = scan != NULL ? scan->item : NULL;
        if (scan != NULL) scan = scan->next;
        FloodTile *const tile = list->cursorTile;
        FloodSortedLink *const link = tile->sortedLink;
        FloodSortedLink *const previous = link->previous;
        FloodSortedLink *const following = link->next;
        if (previous != NULL) previous->next = following;
        else list->headLink = following;
        if (following != NULL) following->previous = previous;
        else list->tailLink = previous;
        link->previous = NULL;
        link->next = NULL;
        Release(c, link);
        tile->sortedLink = NULL;
        FloodTile *const current = list->cursorTile;
        if (current != NULL) {
            ActorWalkingNoOperation();
            Release(c, current);
        }
        list->cursorTile = next;
    }
    list->count = 0;
}

FloodTile *FloodListInsert(FloodListsContext *c,
    FloodList *list, int32_t tileId, int32_t x, int32_t y,
    int32_t depth, uint8_t water)
{
    FloodTile *tile = Allocate(c, sizeof(*tile));
    if (tile != NULL)
        tile = FloodTileInitialize(tile, tileId, x, y, depth, list, water);
    const int32_t key = c->random[tileId];
    FloodSortedLink *link = Allocate(c, sizeof(*link));
    if (link != NULL) {
        link->previous = NULL;
        link->next = NULL;
        link->item = tile;
        link->key = key;
    }
    /* Possible original bug: the native NULL-allocation paths still reach
     * these dereferences. The verified domain uses successful allocations. */
    if (list->headLink == NULL || list->headLink->key >= key) {
        link->next = list->headLink;
        if (list->headLink != NULL) list->headLink->previous = link;
        link->previous = NULL;
        list->headLink = link;
        if (list->tailLink == NULL) list->tailLink = link;
    } else if (list->tailLink->key <= key) {
        link->previous = list->tailLink;
        if (list->tailLink != NULL) list->tailLink->next = link;
        link->next = NULL;
        list->tailLink = link;
        if (list->headLink == NULL) list->headLink = link;
    } else {
        FloodSortedLink *at = list->headLink;
        while (at->key < key) at = at->next;
        link->next = at;
        link->previous = at->previous;
        at->previous->next = link;
        at->previous = link;
    }
    tile->sortedLink = link;
    list->count = (int32_t)((uint32_t)list->count + 1u);
    return tile;
}

void FloodsReset(FloodListsContext *c)
{
    FloodWorld *const world = c->world;
    memset(world->tiles, 0, sizeof(world->tiles));
    for (int32_t i = 0; i < 30; ++i) {
        FloodList *const list = &world->lists[i];
        FloodListClear(c, list);
        list->recedePasses = 0;
        list->depth = i + 1;
        list->owner = world;
        list->cursorTile = NULL;
        list->count = 0;
    }
    world->currentList = 30;
    world->seasonMonth = 0;
    world->hasFloodplain = 0;
}

static void Reset(void *userData)
{ FloodsReset(userData); }
static FloodTile *Insert(void *userData, FloodList *list,
    int32_t tile, int32_t x, int32_t y, int32_t depth, uint8_t water)
{ return FloodListInsert(userData, list, tile, x, y, depth, water); }

void FloodBuildBindLists(FloodBuildContext *build,
    FloodBuildOperations *ops, FloodListsContext *c)
{
    build->lists = c->world->lists;
    build->tiles = c->world->tiles;
    build->progress = &c->world->progress;
    build->hasFloodplain = &c->world->hasFloodplain;
    build->operations = ops;
    ops->userData = c;
    ops->reset = Reset;
    ops->insert = Insert;
}

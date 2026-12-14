/* Editor floodplain refresh. */
#include "simulation/FloodEditorRefresh.h"
#include "ui/WindowIds.h"

void FloodEditorRefresh(const FloodEditorRefreshState *s,
    const FloodEditorRefreshOperations *o)
{
    if (*s->currentWindow != WindowCity || *s->editorActive != 1) {
        return;
    }
    o->normalizeFloodplain(o->userData);
    o->revalidateWater(o->userData);
    o->refreshTiles(o->userData);
    o->buildFloods(o->userData, 0, 0, *s->mapWidth - 1, *s->mapHeight - 1);
    o->refreshFertility(o->userData);
}

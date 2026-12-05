/* Editor floodplain refresh. */
#include "pharaoh/simulation/flood_editor_refresh.h"
#include "pharaoh/ui/window_ids.h"

void pharaoh_flood_editor_refresh(const PharaohFloodEditorRefreshState *s,
    const PharaohFloodEditorRefreshOperations *o)
{
    if (*s->current_window != WindowCity || *s->editor_active != 1) {
        return;
    }
    o->normalize_floodplain(o->user_data);
    o->revalidate_water(o->user_data);
    o->refresh_tiles(o->user_data);
    o->build_floods(o->user_data, 0, 0, *s->map_width - 1, *s->map_height - 1);
    o->refresh_fertility(o->user_data);
}

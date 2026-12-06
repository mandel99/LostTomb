#include "pharaoh/editor/region_bitmap_live.h"
#include "pharaoh/core/memory_strings.h"
/* 0x004DE160 */
void pharaoh_editor_region_bitmap_load_live(const PharaohEditorRegionBitmapLive *c,int32_t index)
{
    pharaoh_memory_copy_forward(c->region_records+(ptrdiff_t)index*0x54,c->map_info,0x54);
    void *buffer=pharaoh_crt_malloc(c->heap,1500000);
    *c->bitmap_buffer=buffer;
    if (!buffer) return;
    if (pharaoh_load_game_data(c->files,"Pharaohmaps.bmp",buffer,0)) {
        uint32_t tail=pharaoh_copy14_tail_u32(*c->bitmap_buffer);
        *c->bitmap_header_tail=tail;
        c->decode_bitmap(c->user,*c->bitmap_buffer);
        pharaoh_map_grids_clear_all(c->grid_reset);
        pharaoh_editor_apply_region_mask(c->mask,index);
        pharaoh_map_refresh_all_tiles(c->surface);
    }
    /* Native leaves global buffer slot unchanged after freeing. */
    pharaoh_crt_heap_free(c->heap_free,*c->bitmap_buffer);
}

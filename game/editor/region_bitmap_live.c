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

/* 0x004DE2C0: the inverse of the region mask 0x004DE200. Water, rock,
   road and the 0x40 terrain get their atlas colours; every other tile is
   2, or 3 when its footprint carries bit 0x20. */
void pharaoh_editor_region_bitmap_save_live(const PharaohEditorRegionBitmapSave *c,int32_t index)
{
    const PharaohEditorRegionBitmapSaveOperations *o=c->operations;
    void *buffer=o->allocate(o->user,1500000u);
    *c->bitmap_buffer=buffer;
    if (!buffer) return;
    if (!o->load(o->user,c->file_name,buffer,0)) {
        o->release(o->user,*c->bitmap_buffer);
        return;
    }
    *c->bitmap_header_tail=pharaoh_copy14_tail_u32(*c->bitmap_buffer);
    o->reverse_rows(o->user,*c->bitmap_buffer);
    const PharaohEditorRegionMaskPosition position=c->positions[index];
    int32_t tile=*c->grid_start;
    uint32_t row_offset=(uint32_t)position.y*1000u;
    for (int32_t row=0; row<*c->grid_height; ++row) {
        for (int32_t column=0; column<*c->grid_width; ++column,++tile) {
            uint8_t colour;
            switch (c->terrain[tile]) {
            case 1u: colour=11u; break;
            case 2u: colour=16u; break;
            case 4u: colour=4u; break;
            case 0x40u: colour=8u; break;
            default: colour=(uint8_t)(((c->building_footprints[tile]&0x20u)|0x40u)>>5); break;
            }
            ((uint8_t *)*c->bitmap_buffer)[*c->bitmap_header_tail+row_offset+
                (uint32_t)column+(uint32_t)position.x]=colour;
        }
        row_offset+=1000u;
        tile+=*c->grid_border_size;
    }
    o->reverse_rows(o->user,*c->bitmap_buffer);
    const int32_t size=o->file_size(o->user,c->file_name);
    (void)o->write_file(o->user,c->file_name,*c->bitmap_buffer,size);
    o->release(o->user,*c->bitmap_buffer);
}

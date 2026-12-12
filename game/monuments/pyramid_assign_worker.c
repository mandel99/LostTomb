#include "pharaoh/monuments/pyramid_assign_worker.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/building/building_state_ids.h"
_Static_assert(offsetof(PharaohBuildingTypeRecord,monument_remaining_blocks)==0xc8 &&
    offsetof(PharaohBuildingTypeRecord,pyramid_worker_id_64)==0x64 &&
    sizeof(PharaohPyramidWorkSelectionEntry)*16==0x80,"native pyramid assignment layout");
static int32_t add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
/* 0x004EFE30 */
int32_t pharaoh_pyramid_assign_worker(const PharaohPyramidAssignContext *c,int32_t unused1,int32_t unused2,int32_t walker,int32_t mode)
{
    (void)unused1; (void)unused2;
    PharaohPyramidConstructionContext *p=c->construction;
    PharaohPyramidSummaryContext *s=p->summary;
    PharaohWalkerQueryRecord *w=&c->walkers[walker];
    for(int32_t root=1;root<4000;) {
        PharaohBuildingTypeRecord *b=&s->buildings[root];
        if(b->state!=BuildingStateInUse || b->building_type!=BuildingPyramid) { ++root; continue; }
        if(b->monument_remaining_blocks) {
            pharaoh_pyramid_collect_work_pieces(s->buildings,root,(uint32_t)*s->style,
                s->part_counts,s->mastaba_part_counts,s->frontier_parts,s->frontier_count);
            for(int32_t i=0;i<*s->frontier_count;++i) {
                int32_t part=s->frontier_parts[i];
                PharaohBuildingTypeRecord *piece=&s->buildings[part];
                if(pharaoh_pyramid_available_worker_slot(s->buildings,part,(uint32_t)*s->style,s->descriptor_counts,s->descriptors)!=0) continue;
                if(piece->pyramid_worker_id_64) {
                    if(!pharaoh_pyramid_worker_claim_active(s,part)) piece->pyramid_worker_id_64=0;
                    if(piece->pyramid_worker_id_64) continue;
                }
                uint8_t pending=pharaoh_pyramid_piece_has_pending_work(s->buildings,part,(uint32_t)*s->style,c->style_one_three_column_rows);
                int32_t style=*s->style;
                /* Native indirect jump-table mapping is from supplied Ghidra. */
                if(style<1 || style>5 || (style==2 && ((mode==0 && !pending)||(mode!=0 && pending)))) continue;
                piece->pyramid_worker_id_64=(int16_t)walker;
                int32_t entry;
                if(style==5) {
                    entry=add(root,c->mastaba_entries[b->pyramid_size_variant][0].part_offset);
                    w->destination_x=s->buildings[entry].x;
                    w->destination_y=(int16_t)((uint16_t)s->buildings[entry].y+2u);
                } else {
                    entry=add(root,p->ramps[b->pyramid_size_variant][0].part);
                    w->destination_x=s->buildings[entry].road_access_x;
                    w->destination_y=s->buildings[entry].road_access_y;
                }
                w->destination_grid_offset=s->buildings[entry].grid_offset;
                w->roam_length=0;
                return part;
            }
        }
        if(mode==1 && b->pyramid_work_phase<=1) {
            uint8_t variant=b->pyramid_size_variant;
            if(pharaoh_pyramid_has_complex_temple(*s->style,p->complex_temple_by_variant,variant)) {
                int32_t relative=sub(add(p->variant_entry_offsets[variant],b->grid_offset),*p->grid_start);
                pharaoh_pyramid_map_segment_update(p->surface,relative%228,relative/228,3,0);
                int32_t tile=*p->segment_blocked;
                if(tile) {
                    int occupied=0;
                    for(int32_t id=1;id<2000;++id) {
                        const PharaohWalkerQueryRecord *other=&c->walkers[id];
                        if(id!=walker && other->state && other->type==w->type &&
                           other->destination_grid_offset==tile && other->entertainment_building_id==root) { occupied=1; break; }
                    }
                    if(!occupied) {
                        relative=sub(tile,*p->grid_start);
                        w->destination_x=(int16_t)(relative%228);
                        w->destination_y=(int16_t)(relative/228);
                        w->destination_grid_offset=tile;
                        w->roam_length=0;
                        w->entertainment_building_id=(int16_t)root;
                        return root;
                    }
                }
            }
        }
        /* Skip all parts of this root, using live style and size. */
        root=add(root,(*s->style==5?s->mastaba_part_counts:s->part_counts)[b->pyramid_size_variant]);
    }
    return 0;
}
int32_t pharaoh_pyramid_assign_worker_callback(void *c,int32_t a,int32_t b,int32_t w,int32_t mode)
{ return pharaoh_pyramid_assign_worker(c,a,b,w,mode); }

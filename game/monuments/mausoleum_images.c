#include "pharaoh/monuments/mausoleum_images.h"
#include "pharaoh/walker/walker_action_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
#include <stddef.h>

_Static_assert(offsetof(PharaohBuildingTypeRecord,origin_x)==0x68 &&
    offsetof(PharaohBuildingTypeRecord,mausoleum_orientation)==0x70 &&
    offsetof(PharaohBuildingTypeRecord,monument_worker_id)==0x5c &&
    offsetof(PharaohBuildingTypeRecord,runtime_value_016)==0x16 &&
    offsetof(PharaohBuildingTypeRecord,complex_progress_flags)==0x64 &&
    offsetof(PharaohBuildingTypeRecord,monument_stage)==0x58 &&
    offsetof(PharaohWalkerQueryRecord,action_state)==0x38 &&
    offsetof(PharaohWalkerQueryRecord,leading_walker_id)==0x68 &&
    offsetof(PharaohWalkerQueryRecord,roam_length)==0x44,
    "native mausoleum part and worker fields");

static void release_worker(PharaohBuildingTypeRecord *building,
    PharaohWalkerQueryRecord *walker, uint8_t done_action)
{
    building->monument_worker_id = 0;
    walker->action_state = done_action;
}

static int32_t mausoleum_block_offset(uint32_t descriptor)
{
    switch (descriptor & UINT32_C(0xf00)) {
    case 0x100: return 0;
    case 0x200: return 1;
    case 0x400: return 2;
    case 0x800: return 3;
    default: return -1;
    }
}

static uint32_t mausoleum_next_subtile(uint32_t descriptor, uint32_t mask)
{
    uint32_t first;
    switch (descriptor & UINT32_C(0xf000)) {
    case 0x1000: first = 1; break;
    case 0x2000: first = 4; break;
    case 0x4000: first = 0x10; break;
    case 0x8000: first = 0x40; break;
    default: return 0;
    }
    const uint32_t order[4] = { first, first << 1, first << 8, first << 9 };
    for (int32_t index = 0; index < 4; ++index) {
        if ((mask & order[index]) == 0) return order[index];
    }
    return 0;
}

static PharaohMausoleumPartDescriptor describe(PharaohMausoleumImageContext *c,
    const PharaohBuildingTypeRecord *b)
{
    PharaohMausoleumPartDescriptor part;
    pharaoh_mausoleum_part_describe(c->projection,&part,b->subtype,
        *c->surface->orientation,(int32_t)b->mausoleum_orientation);
    return part;
}

/* Reused MausoleumImages49.c, native004DF360. */
uint32_t pharaoh_mausoleum_query_image(PharaohMausoleumImageContext *c,
    int32_t id,uint32_t *flags)
{
    static const int32_t direction_image[4][4] = {
        {0,1,0,1},{3,2,3,2},{0,1,0,1},{3,2,3,2}
    };
    static const char *const scripts[3][3][4] = {
        {{"maus0_1a","maus0_1b","maus0_1c","maus0_1d"},
         {"maus0_2a","maus0_2b","maus0_2c","maus0_2d"},
         {"maus0_3a","maus0_3b","maus0_3c","maus0_3d"}},
        {{"maus1_1a","maus1_1b","maus1_1c","maus1_1d"},
         {"maus1_2a","maus1_2b","maus1_2c","maus1_2d"},
         {"maus1_3a","maus1_3b","maus1_3c","maus1_3d"}},
        {{"maus2_1a","maus2_1b","maus2_1c","maus2_1d"},
         {"maus2_2a","maus2_2b","maus2_2c","maus2_2d"},
         {"maus2_3a","maus2_3b","maus2_3c","maus2_3d"}}
    };
    *flags=0;
    const PharaohBuildingTypeRecord *const b=&c->surface->buildings[id];
    const int32_t orientation=(int32_t)b->mausoleum_orientation;
    const PharaohMausoleumPartDescriptor part=describe(c,b);
    const int32_t kind=part.kind&0xff;
    if(kind<4){
        int32_t group;
        if((uint16_t)b->runtime_value_016==UINT16_MAX)group=786+kind;
        else{
            int32_t stage=0;
            if(b->monument_stage>=0xff &&
                (c->surface->buildings[id-b->subtype].complex_progress_flags&
                    (UINT32_C(0x10)<<kind))!=0)
                stage=b->monument_stage>=0xffff?2:1;
            (void)pharaoh_sprite_library_load_file(c->libraries,
                scripts[*c->mausoleum_size][stage][kind],5+kind);
            group=564+kind;
        }
        /* Loading can change the live group indices and map orientation. */
        return c->surface->groups[group].first_image-
            (uint32_t)(((orientation+*c->surface->orientation)/2)&1)+1u;
    }
    if(kind>=4 && kind<8){
        if((uint16_t)b->runtime_value_016!=UINT16_MAX)*flags=5;
        if(b->monument_stage==2)
            return c->surface->groups[568].first_image+(uint32_t)(kind-4);
        if(b->monument_stage==1)return c->surface->groups[500].first_image;
    }else if(kind>=8 && kind<14){
        if((uint16_t)b->runtime_value_016!=UINT16_MAX)*flags=1;
        if(b->monument_stage==2){
            const int32_t direction=direction_image[orientation/2]
                [*c->surface->orientation/2];
            const uint32_t image=c->surface->groups[568].first_image;
            switch(kind){
            case 8:return image+4u+(uint32_t)direction;
            case 9:return image+4u+(uint32_t)((direction-2)&3);
            case 10:return image+9u+(uint32_t)(((direction-2)&3)*2);
            case 11:return image+8u+(uint32_t)(((direction-2)&3)*2);
            case 12:return image+8u+(uint32_t)(direction*2);
            default:return image+9u+(uint32_t)(direction*2);
            }
        }
        *flags|=4;
        if(b->monument_stage==1)return c->surface->groups[500].first_image;
    }else return 0;
    if((part.kind&0x10000)==0)return 0;
    return c->surface->groups[*c->animation_set==3?790:759].first_image;
}

static uint32_t query(void *data,int32_t id,uint32_t *flags)
{return pharaoh_mausoleum_query_image(data,id,flags);}
void pharaoh_mausoleum_bind_image_query(PharaohMausoleumImageContext *c)
{c->query_image=query;c->query_user_data=c;}

void pharaoh_mausoleum_update_map(PharaohMausoleumImageContext *c,int32_t id)
{
    PharaohMapSurfaceContext *const s=c->surface;
    const PharaohMausoleumPartDescriptor part=describe(c,&s->buildings[id]);
    uint32_t mode=0;
    const uint32_t image=c->query_image(c->query_user_data!=NULL?
        c->query_user_data:c->user_data,id,&mode);
    const int32_t size=part.size;
    const int32_t x=s->buildings[id].x,y=s->buildings[id].y;
    if((mode&1u)==0){
        pharaoh_map_place_surface_square(s,(uint16_t)id,x,y,size,size,image,8);
        return;
    }
    const uint32_t base=(uint32_t)s->map->origin+(uint32_t)y*228u+(uint32_t)x;
    *s->current_tile=base;
    for(int32_t row=0;row<size;++row)for(int32_t column=0;column<size;++column){
        const uint32_t tile=base+(uint32_t)s->footprints[row][column].grid_offset;
        const uint32_t flags=s->map->terrain[tile]|0x10000000u;
        s->building_ids[tile]=(int16_t)id;s->property_flags[tile]&=0xe0u;
        s->edge_flags[tile]|=0x40u;s->map->terrain[tile]=flags;
        if(image==0)s->image_ids[tile]=0;
        else{
            s->image_ids[tile]=image+(image==s->groups[500].first_image?
                s->random[tile]&7u:0u);
            s->map->terrain[tile]=flags&((image==s->groups[790].first_image ||
                image==s->groups[759].first_image)?0xfefed7feu:0xfefed77eu);
        }
    }
    if(image==0){
        const int32_t right=(int32_t)((uint32_t)x+(uint32_t)size-1u);
        const int32_t bottom=(int32_t)((uint32_t)y+(uint32_t)size-1u);
        pharaoh_map_refresh_trees(s,x,y,right,bottom);
        pharaoh_map_refresh_empty_region(s,x,y,right,bottom,0,1);
        pharaoh_map_refresh_meadow(s,x,y,right,bottom);
    }
}

/* Verified PascalCase transfer of native 0x004E0050. */
void pharaoh_mausoleum_walker_work_tick(PharaohMausoleumImageContext *c,
    int32_t building_id, int32_t walker_id, uint8_t done_action)
{
    PharaohBuildingTypeRecord *building = &c->surface->buildings[building_id];
    PharaohWalkerQueryRecord *const walker = &c->walkers[walker_id];
    const uint32_t descriptor =
        (uint32_t)c->projection->initial_parts[building->subtype].kind;

    if (walker->type == WalkerTypeLaborer) {
        int32_t stage = building->monument_stage;
        if (stage != 0 && stage != 1) {
            building->monument_stage = stage < 0 ? 0 : 2;
            release_worker(building, walker, done_action);
            return;
        }
        walker->wait_ticks = (int16_t)((uint16_t)walker->wait_ticks + 1u);
        if (walker->wait_ticks < 50) return;
        building->monument_stage = ++stage;
        if ((descriptor & 0xffu) == 10 || (descriptor & 0xffu) == 12) {
            c->surface->buildings[building_id + 1].monument_stage = stage;
            pharaoh_mausoleum_update_map(c, building_id + 1);
        }
        pharaoh_mausoleum_update_map(c, building_id);
        const int32_t root_id = building_id - building->subtype;
        uint32_t started = 1, finished = 1;
        for (int32_t part = 0; part < PHARAOH_MAUSOLEUM_PART_COUNT; ++part) {
            if (((uint32_t)c->projection->initial_parts[part].kind & 0xffu) > 3u) {
                const int32_t part_stage =
                    c->surface->buildings[root_id + part].monument_stage;
                if (part_stage == 0) started = 0;
                if (part_stage < 2) finished = 0;
            }
        }
        if (started != 0)
            c->surface->buildings[root_id].complex_progress_flags |= 4u;
        if (finished != 0)
            c->surface->buildings[root_id].complex_progress_flags |= 8u;
        release_worker(building, walker, done_action);
        return;
    }

    const uint32_t carpenter = walker->type == WalkerTypeCarpenter;
    if (carpenter == 0 && walker->type != WalkerTypeStoneMason) {
        walker->action_state = done_action;
        return;
    }
    const int32_t block = mausoleum_block_offset(descriptor);
    if (block < 0) {
        release_worker(building, walker, done_action);
        return;
    }
    const int32_t root_id = building_id - building->subtype;
    const int32_t block_id = root_id + block;
    if (block_id == 0) {
        release_worker(building, walker, done_action);
        return;
    }
    PharaohBuildingTypeRecord *const block_part =
        &c->surface->buildings[block_id];
    const uint32_t mask = (uint32_t)block_part->monument_stage;
    uint32_t bit = mausoleum_next_subtile(descriptor, mask);
    if (carpenter != 0) bit = UINT32_C(0x10) << block;
    if (bit == 0) {
        release_worker(building, walker, done_action);
        return;
    }
    if (walker->wait_ticks < 0) walker->wait_ticks = 0;
    walker->wait_ticks = (int16_t)((uint16_t)walker->wait_ticks + 1u);
    if (walker->wait_ticks < 50) return;

    PharaohBuildingTypeRecord *const root = &c->surface->buildings[root_id];
    if (carpenter != 0) {
        release_worker(building, walker, done_action);
        root->complex_progress_flags |= bit;
        pharaoh_mausoleum_update_map(c, block_id);
        return;
    }
    block_part->monument_stage = (int32_t)(mask | bit);
    pharaoh_mausoleum_update_map(c, block_id);
    uint32_t full = 1, low_done = 1;
    for (int32_t part = 0; part < 4; ++part) {
        const int32_t stage =
            c->surface->buildings[root_id + part].monument_stage;
        if (stage < 0xffff) full = 0;
        if (((uint32_t)stage & UINT32_C(0xff)) != UINT32_C(0xff)) low_done = 0;
    }
    if (full != 0) root->complex_progress_flags |= 2u;
    if (low_done != 0) root->complex_progress_flags |= 1u;
    release_worker(building, walker, done_action);
}

void pharaoh_mausoleum_reposition_part(PharaohMausoleumImageContext *c,int32_t id)
{
    PharaohBuildingTypeRecord *const b=&c->surface->buildings[id];
    const PharaohMausoleumPartDescriptor part=describe(c,b);
    int32_t x=(int32_t)((uint32_t)b->origin_x+(uint32_t)part.dx);
    int32_t y=(int32_t)((uint32_t)b->origin_y+(uint32_t)part.dy);
    b->x=(int16_t)x;b->y=(int16_t)y;
    b->grid_offset=(int32_t)((uint32_t)c->surface->map->origin+
        (uint32_t)y*228u+(uint32_t)x);
    /* Native004E0C50 views the building buffer from +4, at stride264:
     * its x/y WORDs at +2/+4 are the building's +6/+8 fields. */
    const void *const work_tiles=(const uint8_t *)c->surface->buildings+4;
    (void)pharaoh_mausoleum_get_work_tile(work_tiles,id,&x,&y);
    b->road_access_x=(int16_t)x;b->road_access_y=(int16_t)y;
    int32_t worker=b->monument_worker_id;
    if(worker!=0){
        PharaohWalkerQueryRecord *w=&c->walkers[worker];
        const uint8_t type=w->type,state=w->action_state;
        if(((type==WalkerTypeCarpenter || type==WalkerTypeStoneMason) && state==CarpenterActionGoingToSite) || (type==WalkerTypeLaborer && state==LaborerActionReturningToMausoleum)){
            w->destination_x=b->road_access_x;w->destination_y=(int16_t)y;
            w->destination_grid_offset=b->grid_offset;
            goto retarget;
        }
        if((type==WalkerTypeCarpenter && state==CarpenterActionWorking) || (type==WalkerTypeLaborer && state==LaborerActionWorkingMausoleum) ||
                (type==WalkerTypeStoneMason && (state==StonemasonActionWaiting || state==StonemasonActionWorking))){
            c->unlink_tile(c->movement_user_data!=NULL?
                c->movement_user_data:c->user_data,worker);
            w->x=b->x;w->y=b->y;const int32_t tile=b->grid_offset;
            w->grid_offset=tile;if(type==WalkerTypeStoneMason)w->destination_grid_offset=tile;
            c->link_tile(c->movement_user_data!=NULL?
                c->movement_user_data:c->user_data,worker);
            if(type==WalkerTypeStoneMason && w->action_state==StonemasonActionWaiting){
                const int32_t related=c->walkers[*c->current_walker_id].leading_walker_id;
                if(related!=0){
                    w=&c->walkers[related];
                    if(w->type==WalkerTypeLaborer && w->action_state==LaborerActionHaulingToMausoleum){
                        worker=related;w->destination_x=b->road_access_x;
                        w->destination_y=b->road_access_y;
                        w->destination_grid_offset=b->grid_offset;
retarget:
                        pharaoh_walker_detach_slot_link(c->walkers,c->slot_walkers,worker);
                        w->roam_length=0;
                    }
                }
            }
        }
    }
    pharaoh_mausoleum_update_map(c,id);
}

static void reposition(void *data,int32_t id)
{pharaoh_mausoleum_reposition_part(data,id);}
void pharaoh_rotated_bind_mausoleum_image(PharaohRotatedBuildingOperations *ops,
    PharaohMausoleumImageContext *c)
{
    ops->mausoleum=reposition;ops->mausoleum_user_data=c;
}

static void unlink_tile(void *data,int32_t id)
{pharaoh_walker_detach_from_tile(data,id);}
static void link_tile(void *data,int32_t id)
{pharaoh_walker_attach_to_tile(data,id);}
void pharaoh_mausoleum_bind_tile_chains(PharaohMausoleumImageContext *c,
    PharaohWalkerTileChainContext *chains)
{
    c->unlink_tile=unlink_tile;c->link_tile=link_tile;
    c->walkers=chains->walkers;
    c->movement_user_data=chains;
}

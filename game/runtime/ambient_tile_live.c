#include "pharaoh/runtime/ambient_tile_live.h"
#include "pharaoh/map/terrain_flags.h"
#include "pharaoh/building/building_type_ids.h"
#include "pharaoh/walker/walker_type_ids.h"
static int32_t scale(uint32_t random,int32_t n){return (int32_t)(random*(uint32_t)n)/32768;}
static int32_t width(const PharaohAmbientTileLive *c){return *c->fullscreen?*c->fullscreen_width:*c->window_width;}
void pharaoh_ambient_tile_play_live(const PharaohAmbientTileLive *c)
{
    if(!*c->enabled||!*c->ambient_enabled)return;
    /* Branch chooses width cell before calling RNG, reads cell after RNG. */
    const int32_t *width_cell=*c->fullscreen?c->fullscreen_width:c->window_width;
    uint32_t r=pharaoh_crt_random_next(c->random);int32_t x=scale(r,*width_cell);
    r=pharaoh_crt_random_next(c->random);int32_t y=scale(r,*c->height);
    int32_t cell=c->pixel_to_grid(c->user,x,y,0);
    if(cell>=0xfff0000)return;
    int32_t building=c->building_ids[cell];uint32_t terrain=c->terrain[cell];int32_t sample;
    if(building){
        const PharaohBuildingTypeRecord *b=&c->buildings[building];
        const int32_t *row;
        if(b->building_type==BuildingFort){unsigned k=b->subtype==WalkerTypeCharioteer?0:b->subtype==WalkerTypeArcher?1:2;row=*c->temple_samples[k];}
        else row=c->building_samples[b->building_type];
        r=pharaoh_crt_random_next(c->random);sample=row[scale(r,row[4])];
    }else{
        unsigned k;
        if(terrain&TerrainFlagTree)k=5;else if(terrain&TerrainFlagRock)k=2;else if((terrain&TerrainFlagWater)&&!(terrain&0x80000))k=1;
        else if(terrain&TerrainFlagMeadow)k=3;else if(terrain&TerrainFlagFloodplain)k=4;else return;
        const int32_t *row=c->terrain_samples[k];r=pharaoh_crt_random_next(c->random);sample=row[scale(r,row[11])];
    }
    if(sample<0)return;
    c->request->pan=c->pan_x87(c->user,width(c),x);c->request->volume=*c->volume;
    c->request->file_id=sample;c->request->owner=-1;c->request->loop_count=1;
    pharaoh_digital_sound_play_sample(c->device,c->operations,c->request);
}

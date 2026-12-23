#include "runtime/AmbientTileLive.h"
#include "map/TerrainFlags.h"
#include "building/BuildingTypeIds.h"
#include "walker/WalkerTypeIds.h"
static int32_t Scale(uint32_t random,int32_t n){return (int32_t)(random*(uint32_t)n)/32768;}
static int32_t Width(const AmbientTileLive *c){return *c->fullscreen?*c->fullscreenWidth:*c->windowWidth;}
void AmbientTilePlayLive(const AmbientTileLive *c)
{
    if(!*c->enabled||!*c->ambientEnabled)return;
    /* Branch chooses width cell before calling RNG, reads cell after RNG. */
    const int32_t *widthCell=*c->fullscreen?c->fullscreenWidth:c->windowWidth;
    uint32_t r=CrtRandomNext(c->random);int32_t x=Scale(r,*widthCell);
    r=CrtRandomNext(c->random);int32_t y=Scale(r,*c->height);
    int32_t cell=c->pixelToGrid(c->user,x,y,0);
    if(cell>=0xfff0000)return;
    int32_t building=c->buildingIds[cell];uint32_t terrain=c->terrain[cell];int32_t sample;
    if(building){
        const BuildingRecord *b=&c->buildings[building];
        const int32_t *row;
        if(b->buildingType==Fort){unsigned k=b->subtype==Charioteer?0:b->subtype==Archer?1:2;row=*c->templeSamples[k];}
        else row=c->buildingSamples[b->buildingType];
        r=CrtRandomNext(c->random);sample=row[Scale(r,row[4])];
    }else{
        unsigned k;
        if(terrain&TerrainFlagTree)k=5;else if(terrain&TerrainFlagRock)k=2;else if((terrain&TerrainFlagWater)&&!(terrain&TerrainFlagOutsideMap))k=1;
        else if(terrain&TerrainFlagMeadow)k=3;else if(terrain&TerrainFlagFloodplain)k=4;else return;
        const int32_t *row=c->terrainSamples[k];r=CrtRandomNext(c->random);sample=row[Scale(r,row[11])];
    }
    if(sample<0)return;
    c->request->pan=c->panX87(c->user,Width(c),x);c->request->volume=*c->volume;
    c->request->fileId=sample;c->request->owner=-1;c->request->loopCount=1;
    DigitalSoundPlaySample(c->device,c->operations,c->request);
}

#include "monuments/UndoMausoleumParts.h"
#include <string.h>

/* 0x004DF2C0 */
void CityUndoResetMausoleumParts(const MausoleumUndoPartsBindings *c,int32_t building)
{
    int32_t first=building-c->buildings[building].subtype;
    for (int32_t i=0;i<116;i++) {
        BuildingTypeRecord *part=&c->buildings[first+i];
        uint32_t code=c->partDefinitions[i*0x34];
        part->monumentStage=code<4?0xffff:2;
        part->complexProgressFlags=0xffu;
        part->monumentIsRoot=3; /* the undo stores 3 in every part's root cell */
        part->mausoleumCompletionShown=1;
        part->runtimeValue016=-1;
    }
    CityUndoMausoleumImages(c->images,building);
}

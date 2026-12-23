#include "monuments/UndoMausoleumParts.h"
#include "monuments/ProgressReports.h"
#include <string.h>

_Static_assert(sizeof(ComplexPartDefinition)==0x34,
    "native mausoleum part definition stride");

/* 0x004DF2C0 */
void CityUndoResetMausoleumParts(const MausoleumUndoPartsBindings *c,int32_t building)
{
    const ComplexPartDefinition *const definitions=
        (const ComplexPartDefinition *)(const void *)c->partDefinitions;
    int32_t first=building-c->buildings[building].subtype;
    for (int32_t i=0;i<116;i++) {
        BuildingRecord *part=&c->buildings[first+i];
        /* Native masks the kind DWORD to its low byte. */
        uint32_t code=(uint8_t)definitions[i].kind;
        part->monumentStage=code<4?0xffff:2;
        part->complexProgressFlags=0xffu;
        part->monumentIsRoot=3; /* the undo stores 3 in every part's root cell */
        part->mausoleumCompletionShown=1;
        part->serialNumber=-1;
    }
    CityUndoMausoleumImages(c->images,building);
}

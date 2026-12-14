#include "building/PercentageCaption.h"
#include <string.h>
#include "building/TypeQueries.h"

/* 0x004CA600 */
void BuildingSelectPercentageCaption(const BuildingCaptionBindings *c,int32_t buildingId)
{
    const BuildingTypeRecord *b=(const BuildingTypeRecord *)(const void *)c->buildings+buildingId;
    int32_t entry=0x88;
    if (b->houseSize!=0) {
        int32_t value=b->houseMalariaRisk;
        value/=10;
        if (value>=85) entry=0x8c;
        else if (value>=60) entry=0x8b;
        else if (value>=45) entry=0x8a;
        else if (value>=1) entry=0x89;
    }
    TextSelect(c->text,0x42,entry);
}

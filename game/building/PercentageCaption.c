#include "building/PercentageCaption.h"
#include <string.h>
#include "building/TypeQueries.h"

/* Text group 66 lines 136..140: the malaria risk of a house, none to high. */
enum { RiskCaptionTextGroup = 66, MalariaRiskNone = 0x88, MalariaRiskLow,
    MalariaRiskSome, MalariaRiskMedium, MalariaRiskHigh };

/* 0x004CA600 */
void BuildingSelectPercentageCaption(const BuildingCaptionBindings *c,int32_t buildingId)
{
    const BuildingRecord *b=c->buildings+buildingId;
    int32_t entry=MalariaRiskNone;
    if (b->houseSize!=0) {
        int32_t value=b->houseMalariaRisk;
        value/=10;
        if (value>=85) entry=MalariaRiskHigh;
        else if (value>=60) entry=MalariaRiskMedium;
        else if (value>=45) entry=MalariaRiskSome;
        else if (value>=1) entry=MalariaRiskLow;
    }
    TextSelect(c->text,RiskCaptionTextGroup,entry);
}

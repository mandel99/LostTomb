#include "ui/AdvisorOpen.h"
#include "ui/WindowIds.h"
#include "scenario/TutorialAdvisors.h"
#include "ui/WarningIds.h"

PercentageScaleStatus AdvisorsShowChecked(
    const AdvisorOpenContext *c)
{
    const uint32_t gate=*c->tutorialOverride;
    const uint32_t requested=*c->requestedAdvisor;
    if(gate==0 && c->tutorialAdvisors[requested]==0){
        if(*c->currentWindow==WindowMessageDialog){
            MessageDialogCloseLive(c->closeDialog);
            *c->currentWindow=WindowCity;
        }
        CityWarningPost(c->warnings,WarningNotAvailableInAssignment);
        return PercentageScaleValue;
    }
    const uint32_t player=*c->initialize->currentPlayer;
    *c->currentWindow=WindowAdvisors;
    *c->activeAdvisor=requested;
    *c->savedAdvisor=requested;
    AdvisorOpenClearListFilter(c,player);
    const PercentageScaleStatus status=
        AdvisorsInitialize(c->initialize);
    if(status!=PercentageScaleValue) return status;
    *c->redraw=1;
    *c->animationStep=6;
    return PercentageScaleValue;
}

/* Complete0040B520; same live bank/initializer as the checked entry. */
PercentageScaleStatus AdvisorsShowLast(
    const AdvisorOpenContext *c)
{
    if(*c->tutorialOverride==0 &&
        TutorialFindAvailableAdvisor(c->tutorialAdvisors,
            c->savedAdvisor)==0){
        CityWarningPost(c->warnings,WarningNotAvailableInAssignment);
        return PercentageScaleValue;
    }
    const uint32_t player=*c->initialize->currentPlayer;
    const uint32_t selected=*c->savedAdvisor;
    *c->currentWindow=WindowAdvisors;
    *c->activeAdvisor=selected;
    AdvisorOpenClearListFilter(c,player);
    const PercentageScaleStatus status=
        AdvisorsInitialize(c->initialize);
    if(status!=PercentageScaleValue) return status;
    *c->redraw=1;*c->animationStep=6;
    return PercentageScaleValue;
}

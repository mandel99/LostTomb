#include "scenario/TutorialComplete.h"
#include "ui/WindowIds.h"
#include <stddef.h>

_Static_assert(sizeof(void *)!=4 || (sizeof(TutorialRule)==28 &&
    offsetof(TutorialRule,message)==20),"native tutorial message");

void TutorialSetFlag(const TutorialCompletionContext *c,
    int32_t tutorial)
{
    c->flags[tutorial]=1;
    TutorialMenuCountsStore(c->counts);
    BuildMenuUpdate(c->counts->buildMenu);
    SidebarUpdateBuildButtons(c->counts->buildMenu);
    TutorialMenuCountsCompare(c->counts);
    TutorialMissionMenuFlags(*c->missionId,*c->advisorOverride,
        c->rules,c->flags,c->menuFlags);
    if(*c->messages->windowId==WindowCity)
        SidebarDrawBackground(c->sidebar,c->sidebarOperations);
    *c->messages->ui->popup=1;
    CityMessagePost(c->messages,c->rules[tutorial].message,
        0,0,NULL,0);
}

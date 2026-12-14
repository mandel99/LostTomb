/* City-view focus on the next legion. */
#include "military/LegionFocusCycle.h"
#include "ui/WindowIds.h"
#include "military/FormationIds.h"
#include "military/FormationRecord.h"


void LegionFocusNext(LegionFocusCycleContext *c)
{
    int32_t found = 0;

    if (*c->currentWindow != WindowCity) {
        return;
    }
    for (int32_t step = 0; step < 6; ++step) {
        const FormationRecord *l;
        if (++*c->focusedLegion > 6) {
            *c->focusedLegion = 1;
        }
        l = &c->legions[*c->focusedLegion];
        if (l->state == FormationStateInUse && l->herdKind == 0 && l->isLegion != 0 && found == 0) {
            found = *c->focusedLegion;
        }
    }
    *c->focusedLegion = found;
    if (found > 0) {
        CityViewFocusTile(c->view,
            *c->gridStart + c->legions[found].x + c->legions[found].y * 0xe4,
            c->focusX, c->focusY);
        *c->redrawRequested = 1;
    }
}

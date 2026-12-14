#include "military/ShipStatus.h"
static int32_t Percentage(int32_t value, int32_t maximum)
{ return maximum == 0 ? 0 : value * 100 / maximum; }
int32_t ShipDamageText(const ShipStatus *ship,
    const ShipStatusRules *rules)
{
    int32_t percent = Percentage(ship->hitPoints, ship->maximumHitPoints);
    int32_t rule;
    for (rule = 0; rule < 4; ++rule)
        if (percent <= rules->hullThresholds[rule]) return rules->weakText - rule;
    return rules->veryStrongText;
}
int32_t ShipCrewText(const ShipStatus *ship,
    const ShipStatusRules *rules)
{
    if (ship->movementMode == 0) return rules->restedText;
    return ship->movementMode == 1 ? rules->tiredText : rules->exhaustedText;
}

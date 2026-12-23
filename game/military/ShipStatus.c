#include "military/ShipStatus.h"
/* The hull text is UnitPanelHullText (0x0050FC10), with its five bands. */
int32_t ShipCrewText(const ShipStatus *ship,
    const ShipStatusRules *rules)
{
    if (ship->movementMode == 0) return rules->restedText;
    return ship->movementMode == 1 ? rules->tiredText : rules->exhaustedText;
}

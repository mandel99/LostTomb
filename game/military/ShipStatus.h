#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct ShipStatus {
    int32_t movementMode;
} ShipStatus;
typedef struct ShipStatusRules {
    int32_t restedText;
    int32_t tiredText;
    int32_t exhaustedText;
} ShipStatusRules;
int32_t ShipCrewText(const ShipStatus *, const ShipStatusRules *);

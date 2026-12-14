#pragma once

#include "runtime/TextLoading.h"

typedef struct SettingsDefaultNameDestinations {
    char *playerName; /* 0x00E38E74 */
    char *firstFileName; /* 0x00E37100 */
    char *secondFileName; /* 0x00E370BC */
    char *mapName; /* 0x00E37078 */
} SettingsDefaultNameDestinations;

void SettingsLoadDefaultNames(
    TextSelection *selection,
    const SettingsDefaultNameDestinations *destinations);

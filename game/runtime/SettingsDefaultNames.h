#pragma once

#include "runtime/TextLoading.h"

typedef struct SettingsDefaultNameDestinations {
    char *group9Entry5; /* 0x00E38E74 */
    char *group9Entry6FirstCopy; /* 0x00E37100 */
    char *group9Entry6SecondCopy; /* 0x00E370BC */
    char *group9Entry7; /* 0x00E37078 */
} SettingsDefaultNameDestinations;

void SettingsLoadDefaultNames(
    TextSelection *selection,
    const SettingsDefaultNameDestinations *destinations);

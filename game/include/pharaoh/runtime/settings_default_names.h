#ifndef PHARAOH_RUNTIME_SETTINGS_DEFAULT_NAMES_H
#define PHARAOH_RUNTIME_SETTINGS_DEFAULT_NAMES_H

#include "pharaoh/runtime/text_loading.h"

typedef struct PharaohSettingsDefaultNameDestinations {
    char *group_9_entry_5; /* 0x00E38E74 */
    char *group_9_entry_6_first_copy; /* 0x00E37100 */
    char *group_9_entry_6_second_copy; /* 0x00E370BC */
    char *group_9_entry_7; /* 0x00E37078 */
} PharaohSettingsDefaultNameDestinations;

void pharaoh_settings_load_default_names(
    PharaohTextSelection *selection,
    const PharaohSettingsDefaultNameDestinations *destinations);

#endif

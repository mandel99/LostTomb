#pragma once

#include <stdint.h>

typedef struct TutorialRule {
    int32_t missionThreshold;
    int32_t buildingTypeCount;
    const int32_t *buildingTypes;
    int32_t itemCount;
    const int32_t *items;
    union { uint8_t reserved14[8];
        struct { int32_t message; uint8_t reserved18[4]; }; };
} TutorialRule;

_Static_assert(sizeof(void *)!=4 || sizeof(TutorialRule)==28,
    "native tutorial rule stride");

enum {
    TutorialLastMission = 10,
    TutorialMenuFlagCount = 15,
    TutorialRuleCount = 26
};

/* Native entry 0x004179F0. */
void TutorialMissionMenuFlags(int32_t missionId,
    int32_t advisorAccessOverride, const TutorialRule *rules,
    const uint8_t *tutorialFlagsA, uint8_t *tutorialFlagsB);

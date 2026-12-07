#ifndef PHARAOH_SCENARIO_SCENE_UI_H
#define PHARAOH_SCENARIO_SCENE_UI_H

#include "pharaoh/scenario/scene_counts.h"
#include "pharaoh/ui/build_menu.h"
#include "pharaoh/population/health_coverage.h"

typedef struct PharaohCityServiceCoverage {
    int32_t entertainment[5];
    int32_t school, academy, religion;
    int32_t health_75, health_76, health_6e, health_78;
    int32_t gods[5];
} PharaohCityServiceCoverage;

typedef struct PharaohSceneUi {
    PharaohBuildMenuContext *build_menu;
    PharaohScenarioPlayerRuntime *players; /* 0x00EA1870 */
    const int32_t *current_player; /* 0x00EAAC28 */
    const uint32_t *active_buildings; /* 0x0070573C, 237 building kinds */
    const int16_t *god_status; /* 0x007848E2, five gods */
    const int16_t *people_at_age;
    const PharaohHealthCoverageBuilding *health_buildings;
    PharaohCityServiceCoverage *coverage; /* 0x0078D5F0 */
} PharaohSceneUi;

void pharaoh_city_update_service_coverage(PharaohSceneUi *c);
void pharaoh_saved_game_bind_ui_steps(
    PharaohSavedGameInitializeOperations *ops, PharaohSceneUi *c);

#endif

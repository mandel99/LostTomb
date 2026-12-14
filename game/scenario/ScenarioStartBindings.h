#pragma once
#include "scenario/ScenarioStartMission.h"
#include "scenario/SavedSceneStorage.h"
#include "scenario/CampaignRecords.h"
#include "ui/BuildMenu.h"
#include "ui/CityMessageText.h"
#include "runtime/WalkerActionProfile.h"

typedef struct ScenarioStartBindings {
    SavedSceneStorage *scene;
    BuildMenuContext *buildMenu;
    CityMessageScenarioReset *messages;
    MissionRecordApplyState *records;
    const MissionRecordApplyOperations *recordOperations;
    WalkerActionProfileState *profile;
    ProfileQueryCounter queryFrequency;
} ScenarioStartBindings;

/* Bind the real reset/four final/profile children of005405B0. Child data and
 * operation providers must already be live. Map IO and campaign IO retain
 * their own userData; the binding must outlive the start context. */
void ScenarioBindStartSteps(ScenarioStartMissionContext *start,
    ScenarioStartBindings *bindings);

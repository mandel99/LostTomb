#pragma once
#include "city/Labor.h"
#include "city/Taxes.h"
#include "city/AdvisorFinance.h"
#include "city/AdvisorReasons.h"
#include "city/FoodSupply.h"
#include "city/Prosperity.h"
#include "military/FormationCounts.h"
#include "scenario/SceneUi.h"
#include "simulation/CultureRatings.h"

typedef struct AdvisorInitializeContext {
    const CityLaborContext *labor;
    FerryContext *ferry;
    const CityTaxContext *taxes;
    const AdvisorFinanceContext *finance;
    AdvisorReasonState *reasons;
    SceneUi *coverage;
    const CityFoodUpdateContext *food;
    const FormationCountContext *formations;
    const WalkerRecord *walkers;
    const uint32_t *currentPlayer; /* 0x00EAAC28, full DWORD */
    uint8_t *transportShipCount,*warshipCount,*readyWarshipCount; /* 0x00EA5ED4/D8/D9 */
    const CultureRatingContext *culture;
    const ProsperityExplanationContext *prosperity;
    const KingdomExplanationContext *kingdom;
    const BuildingRecord *buildings;
    const int32_t *winHouseThreshold; /*0x00784C38*/
    int32_t *winHouseCount; /*0x00EADB28*/
} AdvisorInitializeContext;

/* Complete0040A160. All children borrow the actual shared pools, scratch and
   same selected city. A real percentage divide fault stops the call sequence.
   The C status is diagnostic; the checked native caller ignores the final EAX.
   Live host bindings and unobserved/indirect consumers remain unqualified. */
PercentageScaleStatus AdvisorsInitialize(
    const AdvisorInitializeContext *);

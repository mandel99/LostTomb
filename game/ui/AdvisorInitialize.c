#include "ui/AdvisorInitialize.h"
#include "runtime/PlatformMeasureSpeed.h"
#include "walker/RecordQueries.h"

PercentageScaleStatus AdvisorsInitialize(
    const AdvisorInitializeContext *c)
{
    PercentageScaleStatus status=
        CityLaborAllocateCategories(c->labor);
    if(status!=PercentageScaleValue) return status;
    CityLaborRebuildBuildingShares(c->labor);
    /* Both native0051F780 calls really are RET instructions. */
    ActorWalkingNoOperation();
    ActorWalkingNoOperation();
    CityLaborAssignBuildings(c->labor,c->ferry);
    CityTaxesEstimate(c->taxes);
    CityFinanceEstimateWages(c->finance);
    CityFinanceEstimateInterest(c->finance);
    CityFinanceEstimateSalary(c->finance);
    CityFinanceCalculateTotals(c->finance);
    CityFinanceCalculateTribute(c->finance);
    CityRatingsAdvisorReasons(c->reasons);
    CityUpdateServiceCoverage(c->coverage);
    CityUpdateFood(c->food);
    FormationCalculateFigures(c->formations);
    WalkerRecountPlayerNavalTypes(c->walkers,*c->currentPlayer,
        c->transportShipCount,c->warshipCount,c->readyWarshipCount);
    CityRatingsUpdateCultureAdvisor(c->culture);
    status=CityRatingsProsperityExplanation(c->prosperity);
    if(status!=PercentageScaleValue) return status;
    CityRatingsKingdomExplanation(c->kingdom);
    VictoryUpdateWinHouseCount(c->buildings,
        c->winHouseThreshold,c->winHouseCount);
    return PercentageScaleValue;
}

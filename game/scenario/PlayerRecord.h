#pragma once

#include <stddef.h>
#include <stdint.h>

#include "city/LaborTypes.h"
#include "map/RoadNetworkTypes.h"
#include "population/AgeCounts.h"

/* The saved chunk of 0x00EA1870 holds this many player records. */
#define SavedPlayerRecords 2

/* Byte counters of the player record, counted by 0x004B7C80 (legions) and
   the naval walkers (warships). */
typedef enum PlayerMilitaryCount {
    PlayerCountLegionsReadyOnShip = 0,
    PlayerCountLegionsReadyOnLand = 1,
    PlayerCountWarships = 3,          /* walker kind 78 */
    PlayerCountWarshipsReady = 4,
    PlayerCountLegionsOnShip = 5,
    PlayerCountLegionsOnLand = 6,
    PlayerCountLegions = 7,
    PlayerCountLegionsReady = 8,
    PlayerCountSoldiers = 10,
    PlayerMilitaryCounts = 11
} PlayerMilitaryCount;

/* One player (city) record of the native array 0x00EA1870, stride 0x49D8.
   Every field the reconstruction reads is named here; the reserved arrays
   are bytes no translated code touches yet. */
typedef struct ScenarioPlayerRuntime {
    uint8_t reserved0000[2];
    uint8_t playerActive;
    uint8_t nativeValue0003;
    union { uint8_t reserved0004[8];
        struct { uint8_t allocationNative04,allocationReservedId,allocationNative06[2]; int32_t taxRate; };
    };
    int32_t treasury;
    union { uint8_t reserved0010[0x0c];
        struct { uint8_t healthNative10[4]; int32_t rating0014; /* 50 for a new player */
            int32_t healthRating; };
        int32_t happiness; /* the -debug " Happiness" line of 0x0051F790 */
    };
    uint32_t nativeValue001c;
    int32_t nativeValue0020; /* 3 for a new player */
    int32_t population;
    uint8_t reserved0028[4];
    int32_t schoolAgePopulation;
    int32_t academyAgePopulation;
    uint8_t reserved0034[0x0038 - 0x0034];
    int32_t roomInHouses; /* positive when immigrants can move in */
    PopulationHistory populationHistory;
    int16_t peopleAtAge[100];
    uint32_t tierPopulation[20];
    uint8_t reserved26dc[0x26f8 - 0x26dc];
    int32_t displacedPopulation; /* lost their homes, not yet back in the census (004E91E0/004E9250) */
    uint8_t reserved26fc[0x2708 - 0x26fc];
    int32_t populationInPoorHousing; /* a share above 95% lowers prosperity */
    int32_t populationInFineHousing; /* a share above 10% raises prosperity */
    uint8_t reserved2710[0x2728 - 0x2710];
    int32_t refusedImmigrantsToday;
    int32_t migrationPercentage;
    uint8_t reserved2730[0x273c - 0x2730];
    int32_t migrationNewcomers;
    int32_t migrationState;
    uint8_t reserved2744[0x2752 - 0x2744];
    int16_t storageCityCursor;
    uint8_t reserved2754[0x2778 - 0x2754];
    union {
        struct {
            uint16_t exitX, exitY;
            int32_t exitGridOffset;
            uint16_t landExitX, landExitY;
            int32_t quakeGridOffset;
        };
        /* Kingdom access consumes these signed WORD pairs as source/exit. */
        struct {
            int16_t kingdomEntryX, kingdomEntryY;
            int32_t kingdomEntryTile;
            int16_t kingdomExitX, kingdomExitY;
            int32_t kingdomExitTile;
        };
    };
    uint8_t reserved2788[0x2790 - 0x2788];
    int32_t walkerGenerationBaseBuildingId; /* its worker percentage paces the 0x54-0x57 and 0xbb-0xbd spawns */
    int16_t floodCityCountdown;
    /* Older saves keep the per-resource WORD counts here; 004D18B0 widens
       them into resourcesWithdrawn and resourcesStored. */
    int16_t legacyResourcesWithdrawn[36];
    int16_t legacyResourcesStored[36];
    int16_t tradeStatus[36];          /* per resource trade state set by the trade advisor */
    int16_t tradeAmountHundreds[36]; /* per resource, in hundreds */
    int16_t resourcePermissions[36]; /* nonzero: the industry is switched off */
    uint8_t reserved28fe[0x2900 - 0x28fe];
    /* Older save layouts kept these here; the upgrade steps 004D1880 and
       004D1A70 move them to granaryFoodTotals and the workshop tables. */
    uint32_t legacyGranaryFoodTotals[7];
    int16_t legacyWorkshopStock[20];
    int16_t legacyWorkshopSpace[20];
    uint32_t foodStoredTotal;
    uint32_t foodTypesAvailable;
    int32_t prosperitySupplyLevel; /* 0 or 1 lowers prosperity */
    uint8_t reserved2978[0x297c - 0x2978];
    int32_t burialGoodsResource;  /* resource of the open burial provisions dialog */
    int32_t burialGoodsDelivered; /* delivered when the dialog opened */
    int32_t burialGoodsAmount;    /* amount chosen to send */
    uint8_t reserved2988[0x298c - 0x2988];
    uint8_t foodKnown[9];
    uint8_t resourceKnown[36];
    uint8_t reserved29b9[0x2a88 - 0x29b9];
    int32_t resourceStockpiled[36];
    uint32_t foodMonths;
    uint32_t staffedGranaries;
    uint8_t reserved2b20[0x2b28 - 0x2b20];
    int32_t laborAvailable;
    LaborCategory laborCategories[10];
    int32_t laborEmployed;
    int32_t laborFreeWorkers;
    int32_t unemploymentRate;
    uint8_t reserved2c00[0x2c04 - 0x2c00];
    int32_t laborUnfilled;
    uint32_t wageRate;
    int32_t wageRateKingdom;
    uint8_t reserved2c10[0x2c14 - 0x2c10];
    uint32_t wagesCurrentYear;
    uint32_t wagesExpenseCurrentYear; /* finance expense copy */
    uint32_t wagesPreviousYear;
    uint32_t taxPopulationCollected[2];
    uint32_t taxPopulationUncollected[2];
    uint32_t taxCoverage[3];
    uint32_t taxesCollected[2]; /* plebs, nobles */
    uint32_t taxesUncollected[2]; /* plebs, nobles */
    uint32_t taxesCurrentYear;
    uint32_t taxesPreviousYear;
    uint32_t taxWeighted[2][2]; /* TaxWeightedBand rows: collected, uncollected */
    uint32_t tradeIncomeCurrentYear;
    uint32_t tradeIncomePreviousYear;
    uint32_t tradeExpenseCurrentYear;
    uint32_t tradeExpensePreviousYear;
    uint32_t interestCurrentYear;
    uint32_t interestPreviousYear;
    uint32_t interestExpenseCurrentYear; /* finance expense copy */
    uint32_t sundriesPreviousYear;
    union { uint32_t sundriesCurrentYear; int32_t stolenAmountTotal; /* thefts add here */ };
    uint32_t constructionPreviousYear;
    uint32_t constructionCurrentYear;
    uint32_t salaryPreviousYear;
    uint32_t salaryExpenseCurrentYear; /* finance expense copy */
    int32_t salary;
    int32_t rankClamped; /* salary rank of the kingdom explanation */
    uint32_t salaryCurrentYear;
    uint32_t incomePreviousYear;
    uint32_t incomeCurrentYear;
    uint32_t expensesPreviousYear;
    uint32_t expensesCurrentYear;
    int32_t netPreviousYear;
    int32_t netCurrentYear;
    int32_t treasuryCopy;
    int32_t balanceCurrentYear;
    uint8_t reserved2cc4[0x3c64 - 0x2cc4];
    int32_t workshopStock[40]; /* raw material held by the workshops, per industry type */
    int32_t workshopSpace[40]; /* raw-material demand per industry type */
    uint8_t reserved3da4[0x42a4 - 0x3da4];
    /* cleared with the house demands (00454D70); nothing counts them */
    int32_t unusedDemandCounters[4][2];
    int32_t caravanImportResource; /* trader yard import cursor, 1..0x23 */
    int32_t caravanBackupImportResource;
    int32_t cultureRating;
    int32_t prosperityRating;
    int32_t monumentRating;
    int32_t kingdomRating;
    int32_t peaceRating;
    int32_t goldDelivered;
    int32_t prosperityTrend;
    uint8_t reserved42e8[0x42fc - 0x42e8];
    int32_t kingdomYearCounterA; /* cleared each year by 0x0046E930 */
    int32_t kingdomYearCounterB;
    int32_t housesMissingWater;
    int32_t housesMissingWell;
    int32_t housesMissingMoreEntertainment;
    int32_t housesMissingMoreEducation;
    int32_t housesMissingEducation;
    int32_t housesRequiringSchool;
    int32_t housesRequiringLibrary;
    int32_t unusedHouseDemand; /* cleared with the demands; never counted */
    int32_t housesMissingDentist;
    int32_t housesMissingCourthouse;
    int32_t housesMissingFood;
    uint8_t reserved4330[0x433a - 0x4330];
    int16_t sphinxStage;
    int32_t housesMissingHealth;
    int32_t housesMissingMoreHealth;
    int32_t housesRequiringDentist; /* health advisor alternate text, demand 2 */
    int32_t housesRequiringCourthouse; /* health advisor alternate text, demand 1 */
    int32_t housesRequiringHealth; /* health advisor alternate text, demand 3 */
    int32_t housesMissingReligion;
    int32_t housesMissingSecondReligion;
    int32_t housesMissingThirdReligion;
    int32_t housesRequiringReligion;
    int32_t venueShows[4][2]; /* booth, bandstand, pavilion, senet house: [0] shows */
    int32_t entertainmentAdviceMode;
    union { int32_t entertainmentAdviceFlag;
        int32_t averageEntertainment; /* house average from the culture pass */ };
    int32_t housesMissingEntertainment;
    int32_t monthsSinceFestival; /* festival dialog wait text */
    int8_t godMoods[5];
    uint8_t reserved4395[0x439a - 0x4395];
    int8_t godDisplayedMoods[5];
    uint8_t reserved439f[0x43a4 - 0x439f];
    int8_t godWrathBolts[5]; /* 004E9890 adds the wrath table while mood < 50 */
    uint8_t reserved43a9[0x43c2 - 0x43a9];
    int8_t godState43c2[5]; /* cleared per god by the gods init */
    uint8_t reserved43c7[0x43cc - 0x43c7];
    int8_t godState43cc[5]; /* cleared per god by the gods init */
    uint8_t reserved43d1[0x43d6 - 0x43d1];
    int8_t godState43d6[5]; /* cleared per god by the gods init */
    uint8_t reserved43db[0x43e0 - 0x43db];
    int32_t godMonthsSinceFestival[5];
    uint8_t reserved43f4[0x4408 - 0x43f4];
    int32_t angriestGod; /* 1-based, 0 = none */
    uint8_t reserved440c[0x4410 - 0x440c];
    int32_t noImmigrationCause;
    uint8_t reserved4414[0x4418 - 0x4414];
    uint32_t walkerContactCounter;
    int32_t healthDemand;
    int32_t religionDemand;
    int32_t educationDemand;
    int32_t entertainmentDemand;
    int32_t rioters; /* peace explanation reason 6 */
    int32_t selectedRating; /* ratings advisor button */
    int32_t cultureExplanation;
    int32_t prosperityExplanation;
    int32_t monumentRatingReset; /* cleared after each rating update */
    int32_t kingdomExplanation;
    int32_t peaceExplanation;
    uint8_t reserved4448[0x444c - 0x4448];
    int32_t initialRank;
    int32_t personalSavings;
    uint32_t carriedIncomePreviousYear;
    uint32_t carriedIncomeCurrentYear;
    int32_t donationAmount; /* donate dialog amount */
    int16_t dockBuildingIds[10];
    uint8_t reserved4474[0x4478 - 0x4474];
    int16_t templeComplexEnabled;
    int16_t animalCount; /* herd animals and birds alive */
    int16_t seaTradeCities; /* open sea trade cities counted this month */
    int16_t landTradeCities; /* open land trade cities counted this month */
    int16_t seaTraderCooldown;
    int16_t landTraderCooldown;
    uint8_t reserved4484[0x4488 - 0x4484];
    uint16_t nativeValue4488;
    uint16_t templeComplexUpgrades;
    union { uint16_t festivalCostCurrentYear; int16_t robberyCount; /* counted by thefts */ };
    uint16_t festivalCostPreviousYear;
    int32_t tradeImportResource; /* import yard search cursor, 1..0x23 */
    int32_t tradeExportResource; /* export yard search cursor, 1..0x23 */
    int32_t bailoutReceived;   /* the one debt bailout was paid */
    int32_t debtWarningShown; /* cleared while the treasury is positive */
    int32_t cityScoreBase; /* subtracted from the city score */
    uint8_t reserved44a4[0x44ac - 0x44a4];
    uint32_t monumentSiteBuildingId; /* building of type 0x5F */
    uint32_t recruiterPlaced;
    uint8_t reserved44b4[0x44c8 - 0x44b4];
    int32_t festivalSquareShows;
    int32_t festivalSquareNoShows; /* zoo venues without a show, by weight */
    int32_t countdownActive; /* decremented by 0x004EA740 */
    int32_t countdownValue;
    int32_t countdownExtensionMonths; /* months granted by the last continue */
    uint32_t wageUnitsCurrentYear;
    uint32_t provisionalTribute;
    uint32_t tributeDue;
    int32_t tributeUnpaid;
    int32_t tributeUnpaidYears;
    int32_t festivalGodChoice;   /* festival dialog selection */
    int32_t festivalSizeChoice;  /* festival dialog selection 1..3 */
    int32_t festivalSize;         /* planned festival, 0 = none */
    int32_t festivalMonthsLeft;
    int32_t festivalGod;
    union {
        struct { int32_t festivalSmallCost, festivalLargeCost, festivalGrandCost; };
        int32_t festivalCosts[3]; /* by festival size */
    };
    int32_t festivalGrandBeer;
    int32_t festivalGrandUnavailable;
    int32_t averageReligion, averageEducation, averageHealth; /* house averages */
    uint8_t reserved4524[4];
    int32_t festivalWaitA;
    int32_t festivalWaitB;
    uint8_t reserved4530[4];
    int32_t sentimentUnemployment; /* unemployment the last sentiment pass saw */
    int32_t previousHappiness;     /* happiness the warnings compare against */
    uint8_t reserved453c[4];
    int32_t sentimentLowMoodCause;
    int32_t lawBreach;
    int32_t kingdomYearCounterC;
    int32_t kingdomYearCounterD;
    int32_t kingdomYearCounterE;
    int32_t kingdomYearCounterF;
    int32_t giftChoice;        /* gift dialog size 0..2 */
    int32_t giftSent;
    int32_t giftCount;         /* gifts sent this year */
    uint8_t reserved4564[0x4568 - 0x4564];
    int32_t giftNameIndex[3]; /* by gift size */
    int32_t giftCost[3];       /* by gift size */
    int32_t salaryPenalty;
    int32_t milestonePenalty;
    int32_t ignoredRequestPenalty;
    int32_t kingdomRatingLast; /* kingdom rating at the previous monthly update */
    int32_t kingdomChange;
    int32_t nativesRestless;   /* read by the tower sentry (004971CF) and the debug panel */
    uint8_t reserved4598[4];
    int32_t walkerGenerationSpawnGate; /* set by the 0x50 building's spawn; the 0x3a walker needs it positive */
    int32_t meetingPointX;
    int32_t meetingPointY;
    int32_t wageUnitsPreviousYear; /* divided by 12 against the kingdom wage */
    int32_t foodMonthlyNeed;
    uint32_t housesFoodUnder100;
    uint32_t housesFoodUnder50;
    uint32_t housesFoodUnder50WithFood;
    uint8_t reserved45bc[0x45cc - 0x45bc];
    int32_t effectTimer45cc;
    int32_t enemiesToLeave;
    uint8_t reserved45d4[0x45d8 - 0x45d4];
    int32_t godLowMoodDelay; /* months; set to 20 while a shown mood is below 30 */
    int32_t foodConsumedLastMonth;
    int32_t foodProducedLastMonth;
    int32_t foodProducedThisMonth;
    uint8_t reserved45e8[0x45ec - 0x45e8];
    uint32_t taxForecast;
    uint8_t reserved45f0[0x4630 - 0x45f0];
    uint32_t nativeValue4630;
    int32_t enemyPresenceTicks;
    int32_t sentimentWageRate; /* wage rate the last sentiment pass saw */
    int32_t populationInHuts;       /* house levels 0-1 (00458F80) */
    int32_t populationInResidences; /* house levels 10 and above */
    int32_t kingdomSoldiersPresent;
    uint8_t reserved4648[0x4658 - 0x4648];
    union { int32_t kingdomYearCounterG; int32_t collapseCount; /* collapses, capped at 12 */ };
    uint8_t reserved465c[0x4664 - 0x465c];
    uint8_t transportShips; /* walker kind 77 */
    uint8_t militaryCounts[PlayerMilitaryCounts]; /* indexed by PlayerMilitaryCount */
    uint8_t reserved4670[0x4674 - 0x4670];
    int32_t accessAnchorBuildingId;
    int32_t soldiers; /* military summary row */
    uint8_t reserved467c[0x468b - 0x467c];
    uint8_t sentimentHousingDue; /* housing mood runs every other pass */
    uint8_t reserved468c[0x4698 - 0x468c];
    int32_t kind13Formations;
    int32_t highestPopulation; /* the largest census total so far */
    uint32_t wagesForecast;
    int32_t luxuryKindsAvailable; /* recounted by the trader spawn update */
    int32_t prosperityCap;
    RoadNetworkRank largestRoadNetworks[RoadNetworkRanks];
    int32_t housesMissingSecondLuxury; /* house check 00453B40 */
    /* Consumed by a departing river boat without cargo (00494BF9); no native
       code sets it outside the saved game. */
    uint32_t riverBoatPendingCargo;
    /* Cleared by every walker update cycle (00489B70); no native code
       reads it outside the save relayout. */
    int32_t unusedWalkerCycleCount;
    uint8_t reserved4708[0x4714 - 0x4708];
    int32_t missionLostMessageShown; /* 004EA2C0 posts the defeat message once */
    int32_t missionWonWindowShown;   /* 004EA2C0 opens the victory window once */
    uint32_t cityStateWord; /* cleared when a campaign city is continued */
    uint32_t tutorialActiveA;
    uint32_t tutorialActiveB;
    int32_t attackingNatives;
    int32_t templeComplexBuildingId;
    int32_t monumentDefinitionIds[3];
    int32_t monumentBuildingIds[3];
    int32_t housesRequiringMoreCourthouse; /* health advisor alternate text, demand 4 */
    int32_t housesMissingAnyCourthouse;
    int32_t plagueHouseCount;
    uint32_t specialExpensesPreviousYear;
    uint32_t specialExpensesCurrentYear; /* requests and festivals */
    int32_t migrationNewcomersPrevious; /* newcomers of the last 16-day period */
    int32_t crimeLevel; /* crime summary row grade */
    union { int32_t criminals;   /* shown with a high crime level */
        int32_t stolenAmountCurrentYear; /* thefts add here */ };
    int32_t adviceAdvisor;
    uint32_t importsCurrentYear;
    uint32_t importsPreviousYear;
    uint32_t importsAccumulator;
    uint32_t exportsCurrentYear;
    uint32_t exportsPreviousYear;
    uint32_t exportsAccumulator;
    union { uint32_t festivalEventsCurrentYear; int32_t savingsLost; /* savings lost to collapses */ };
    uint8_t reserved4788[0x479c - 0x4788];
    uint32_t menuTableValue479c; /* first cell of the difficulty table view */
    int32_t festivalSquareX;
    int32_t festivalSquareY;
    int32_t difficulty;
    uint32_t goldIncomePreviousYear;
    uint32_t goldIncomeCurrentYear;
    int32_t effectTimer47b4;
    uint8_t reserved47b8[0x4814 - 0x47b8];
    int16_t festivalSquarePlaced;
    int8_t godHappyAnkhs[5]; /* 004E9890 adds the happy table while mood > 50 */
    uint8_t reserved481b[0x4820 - 0x481b];
    /* No runtime writer: the only stores are the save relayout 004D1AD0,
       which copies the old +0x481C (0x004D2E86 -> 0x004D2E9A) and the old
       +0x4824 (0x004D2EA1 -> 0x004D2EB4) here. Read by 0052B6D0 (0x0052BBCB,
       0x0052C2E4 and 0x0052BBD5, 0x0052C2EC) and 0053C100 (0x0053CC73). */
    int32_t reservedWaitFlag;   /* zero lets 0052B6D0 show the completed wait */
    uint8_t reserved4824[0x4828 - 0x4824];
    int32_t reservedWaitMonths; /* 0052B6D0 compares it with 12 */
    int32_t debtMonths, debtYears; /* months and whole years in debt */
    int32_t resourceScroll; /* first visible row of the resource list */
    int32_t resourceSettingsSeen; /* set when the resource settings window draws (0055AD30) */
    uint32_t granaryFoodTotals[9];
    uint32_t resourcesWithdrawn[36];
    uint32_t resourcesStored[36];
    uint8_t reserved4980[0x4984 - 0x4980];
    int16_t raTradeBonusMonths;
    int16_t raTradePenaltyMonths;
    int16_t raTradeMinorPenaltyMonths;
    uint8_t reserved498a[0x498c - 0x498a];
    int32_t forceRequestResolution;
    uint32_t templeGodBonus;
    int32_t osirisDoubleFarmYield;
    int32_t osirisFloodDestroysFarms;
    uint32_t salaryEnabled;
    int32_t boatsOut; /* walker types 0x5D and 0x64 alive: combat init adds, delete removes */
    /* The gift button (0044EE8A) sets the accepted gift's item entry; nothing
       reads it. */
    uint8_t giftReceived[0x49cc - 0x49a4];
    uint8_t resourceListFilter; /* resource advisor filter, cleared when an advisor opens */
    uint8_t reserved49cd[0x49d4 - 0x49cd];
    int16_t sphinxStageBeforeDelete;
    uint8_t reserved49d6[0x49d8 - 0x49d6];
} ScenarioPlayerRuntime;

_Static_assert(
    offsetof(ScenarioPlayerRuntime, playerActive) == 0x2 &&
    offsetof(ScenarioPlayerRuntime, nativeValue0003) == 0x3 &&
    offsetof(ScenarioPlayerRuntime, allocationReservedId) == 0x5 &&
    offsetof(ScenarioPlayerRuntime, taxRate) == 0x8 &&
    offsetof(ScenarioPlayerRuntime, treasury) == 0xc &&
    offsetof(ScenarioPlayerRuntime, healthRating) == 0x18 &&
    offsetof(ScenarioPlayerRuntime, nativeValue001c) == 0x1c &&
    offsetof(ScenarioPlayerRuntime, population) == 0x24 &&
    offsetof(ScenarioPlayerRuntime, schoolAgePopulation) == 0x2c &&
    offsetof(ScenarioPlayerRuntime, academyAgePopulation) == 0x30 &&
    offsetof(ScenarioPlayerRuntime, exitX) == 0x2778 &&
    offsetof(ScenarioPlayerRuntime, kingdomExitTile) == 0x2784 &&
    offsetof(ScenarioPlayerRuntime, peopleAtAge) == 0x25c4 &&
    offsetof(ScenarioPlayerRuntime, populationHistory) == 0x3c &&
    offsetof(ScenarioPlayerRuntime, peopleAtAge) == 0x25c4 &&
    offsetof(ScenarioPlayerRuntime, tierPopulation) == 0x268c &&
    offsetof(ScenarioPlayerRuntime, populationHistory) == 0x3c &&
    offsetof(ScenarioPlayerRuntime, peopleAtAge) == 0x25c4 &&
    offsetof(ScenarioPlayerRuntime, tierPopulation) == 0x268c &&
    offsetof(ScenarioPlayerRuntime, displacedPopulation) == 0x26f8 &&
    offsetof(ScenarioPlayerRuntime, populationInPoorHousing) == 0x2708 &&
    offsetof(ScenarioPlayerRuntime, populationInHuts) == 0x463c &&
    offsetof(ScenarioPlayerRuntime, highestPopulation) == 0x469c &&
    offsetof(ScenarioPlayerRuntime, populationInFineHousing) == 0x270c &&
    offsetof(ScenarioPlayerRuntime, storageCityCursor) == 0x2752 &&
    offsetof(ScenarioPlayerRuntime, floodCityCountdown) == 0x2794 &&
    offsetof(ScenarioPlayerRuntime, resourcePermissions) == 0x28b6 &&
    offsetof(ScenarioPlayerRuntime, foodStoredTotal) == 0x296c &&
    offsetof(ScenarioPlayerRuntime, foodTypesAvailable) == 0x2970 &&
    offsetof(ScenarioPlayerRuntime, prosperitySupplyLevel) == 0x2974 &&
    offsetof(ScenarioPlayerRuntime, foodKnown) == 0x298c &&
    offsetof(ScenarioPlayerRuntime, resourceKnown) == 0x2995 &&
    offsetof(ScenarioPlayerRuntime, foodMonths) == 0x2b18 &&
    offsetof(ScenarioPlayerRuntime, staffedGranaries) == 0x2b1c &&
    offsetof(ScenarioPlayerRuntime, laborAvailable) == 0x2b28 &&
    offsetof(ScenarioPlayerRuntime, laborCategories) == 0x2b2c &&
    offsetof(ScenarioPlayerRuntime, laborEmployed) == 0x2bf4 &&
    offsetof(ScenarioPlayerRuntime, laborFreeWorkers) == 0x2bf8 &&
    offsetof(ScenarioPlayerRuntime, unemploymentRate) == 0x2bfc &&
    offsetof(ScenarioPlayerRuntime, laborUnfilled) == 0x2c04 &&
    offsetof(ScenarioPlayerRuntime, wageRate) == 0x2c08 &&
    offsetof(ScenarioPlayerRuntime, wageRateKingdom) == 0x2c0c &&
    offsetof(ScenarioPlayerRuntime, wagesCurrentYear) == 0x2c14 &&
    offsetof(ScenarioPlayerRuntime, wagesExpenseCurrentYear) == 0x2c18 &&
    offsetof(ScenarioPlayerRuntime, wagesPreviousYear) == 0x2c1c &&
    offsetof(ScenarioPlayerRuntime, taxPopulationCollected) == 0x2c20 &&
    offsetof(ScenarioPlayerRuntime, taxPopulationUncollected) == 0x2c28 &&
    offsetof(ScenarioPlayerRuntime, taxCoverage) == 0x2c30 &&
    offsetof(ScenarioPlayerRuntime, taxesCollected) == 0x2c3c &&
    offsetof(ScenarioPlayerRuntime, taxesUncollected) == 0x2c44 &&
    offsetof(ScenarioPlayerRuntime, taxesCurrentYear) == 0x2c4c &&
    offsetof(ScenarioPlayerRuntime, taxesPreviousYear) == 0x2c50 &&
    offsetof(ScenarioPlayerRuntime, taxWeighted) == 0x2c54 &&
    offsetof(ScenarioPlayerRuntime, tradeIncomeCurrentYear) == 0x2c64 &&
    offsetof(ScenarioPlayerRuntime, tradeIncomePreviousYear) == 0x2c68 &&
    offsetof(ScenarioPlayerRuntime, tradeExpenseCurrentYear) == 0x2c6c &&
    offsetof(ScenarioPlayerRuntime, tradeExpensePreviousYear) == 0x2c70 &&
    offsetof(ScenarioPlayerRuntime, interestCurrentYear) == 0x2c74 &&
    offsetof(ScenarioPlayerRuntime, interestPreviousYear) == 0x2c78 &&
    offsetof(ScenarioPlayerRuntime, interestExpenseCurrentYear) == 0x2c7c &&
    offsetof(ScenarioPlayerRuntime, sundriesPreviousYear) == 0x2c80 &&
    offsetof(ScenarioPlayerRuntime, sundriesCurrentYear) == 0x2c84 &&
    offsetof(ScenarioPlayerRuntime, constructionPreviousYear) == 0x2c88 &&
    offsetof(ScenarioPlayerRuntime, constructionCurrentYear) == 0x2c8c &&
    offsetof(ScenarioPlayerRuntime, salaryPreviousYear) == 0x2c90 &&
    offsetof(ScenarioPlayerRuntime, salaryExpenseCurrentYear) == 0x2c94 &&
    offsetof(ScenarioPlayerRuntime, salary) == 0x2c98 &&
    offsetof(ScenarioPlayerRuntime, rankClamped) == 0x2c9c &&
    offsetof(ScenarioPlayerRuntime, salaryCurrentYear) == 0x2ca0 &&
    offsetof(ScenarioPlayerRuntime, incomePreviousYear) == 0x2ca4 &&
    offsetof(ScenarioPlayerRuntime, incomeCurrentYear) == 0x2ca8 &&
    offsetof(ScenarioPlayerRuntime, expensesPreviousYear) == 0x2cac &&
    offsetof(ScenarioPlayerRuntime, expensesCurrentYear) == 0x2cb0 &&
    offsetof(ScenarioPlayerRuntime, netPreviousYear) == 0x2cb4 &&
    offsetof(ScenarioPlayerRuntime, netCurrentYear) == 0x2cb8 &&
    offsetof(ScenarioPlayerRuntime, treasuryCopy) == 0x2cbc &&
    offsetof(ScenarioPlayerRuntime, balanceCurrentYear) == 0x2cc0 &&
    offsetof(ScenarioPlayerRuntime, cultureRating) == 0x42cc &&
    offsetof(ScenarioPlayerRuntime, prosperityRating) == 0x42d0 &&
    offsetof(ScenarioPlayerRuntime, monumentRating) == 0x42d4 &&
    offsetof(ScenarioPlayerRuntime, kingdomRating) == 0x42d8 &&
    offsetof(ScenarioPlayerRuntime, peaceRating) == 0x42dc &&
    offsetof(ScenarioPlayerRuntime, goldDelivered) == 0x42e0 &&
    offsetof(ScenarioPlayerRuntime, prosperityTrend) == 0x42e4 &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterA) == 0x42fc &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterB) == 0x4300 &&
    offsetof(ScenarioPlayerRuntime, housesMissingMoreEntertainment) == 0x430c &&
    offsetof(ScenarioPlayerRuntime, housesMissingMoreEducation) == 0x4310 &&
    offsetof(ScenarioPlayerRuntime, housesMissingEducation) == 0x4314 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringSchool) == 0x4318 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringLibrary) == 0x431c &&
    offsetof(ScenarioPlayerRuntime, housesMissingDentist) == 0x4324 &&
    offsetof(ScenarioPlayerRuntime, housesMissingCourthouse) == 0x4328 &&
    offsetof(ScenarioPlayerRuntime, sphinxStage) == 0x433a &&
    offsetof(ScenarioPlayerRuntime, housesMissingHealth) == 0x433c &&
    offsetof(ScenarioPlayerRuntime, housesRequiringDentist) == 0x4344 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringCourthouse) == 0x4348 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringHealth) == 0x434c &&
    offsetof(ScenarioPlayerRuntime, housesMissingReligion) == 0x4350 &&
    offsetof(ScenarioPlayerRuntime, housesMissingSecondReligion) == 0x4354 &&
    offsetof(ScenarioPlayerRuntime, housesMissingThirdReligion) == 0x4358 &&
    offsetof(ScenarioPlayerRuntime, housesRequiringReligion) == 0x435c &&
    offsetof(ScenarioPlayerRuntime, venueShows) == 0x4360 &&
    offsetof(ScenarioPlayerRuntime, entertainmentAdviceMode) == 0x4380 &&
    offsetof(ScenarioPlayerRuntime, entertainmentAdviceFlag) == 0x4384 &&
    offsetof(ScenarioPlayerRuntime, housesMissingEntertainment) == 0x4388 &&
    offsetof(ScenarioPlayerRuntime, godMoods) == 0x4390 &&
    offsetof(ScenarioPlayerRuntime, godDisplayedMoods) == 0x439a &&
    offsetof(ScenarioPlayerRuntime, godWrathBolts) == 0x43a4 &&
    offsetof(ScenarioPlayerRuntime, godMonthsSinceFestival) == 0x43e0 &&
    offsetof(ScenarioPlayerRuntime, angriestGod) == 0x4408 &&
    offsetof(ScenarioPlayerRuntime, noImmigrationCause) == 0x4410 &&
    offsetof(ScenarioPlayerRuntime, walkerContactCounter) == 0x4418 &&
    offsetof(ScenarioPlayerRuntime, healthDemand) == 0x441c &&
    offsetof(ScenarioPlayerRuntime, religionDemand) == 0x4420 &&
    offsetof(ScenarioPlayerRuntime, educationDemand) == 0x4424 &&
    offsetof(ScenarioPlayerRuntime, entertainmentDemand) == 0x4428 &&
    offsetof(ScenarioPlayerRuntime, rioters) == 0x442c &&
    offsetof(ScenarioPlayerRuntime, cultureExplanation) == 0x4434 &&
    offsetof(ScenarioPlayerRuntime, prosperityExplanation) == 0x4438 &&
    offsetof(ScenarioPlayerRuntime, kingdomExplanation) == 0x4440 &&
    offsetof(ScenarioPlayerRuntime, peaceExplanation) == 0x4444 &&
    offsetof(ScenarioPlayerRuntime, initialRank) == 0x444c &&
    offsetof(ScenarioPlayerRuntime, personalSavings) == 0x4450 &&
    offsetof(ScenarioPlayerRuntime, carriedIncomePreviousYear) == 0x4454 &&
    offsetof(ScenarioPlayerRuntime, carriedIncomeCurrentYear) == 0x4458 &&
    offsetof(ScenarioPlayerRuntime, dockBuildingIds) == 0x4460 &&
    offsetof(ScenarioPlayerRuntime, templeComplexEnabled) == 0x4478 &&
    offsetof(ScenarioPlayerRuntime, nativeValue4488) == 0x4488 &&
    offsetof(ScenarioPlayerRuntime, templeComplexUpgrades) == 0x448a &&
    offsetof(ScenarioPlayerRuntime, festivalCostCurrentYear) == 0x448c &&
    offsetof(ScenarioPlayerRuntime, festivalCostPreviousYear) == 0x448e &&
    offsetof(ScenarioPlayerRuntime, cityScoreBase) == 0x44a0 &&
    offsetof(ScenarioPlayerRuntime, legacyGranaryFoodTotals) == 0x2900 &&
    offsetof(ScenarioPlayerRuntime, legacyWorkshopStock) == 0x291c &&
    offsetof(ScenarioPlayerRuntime, legacyWorkshopSpace) == 0x2944 &&
    offsetof(ScenarioPlayerRuntime, workshopStock) == 0x3c64 &&
    offsetof(ScenarioPlayerRuntime, workshopSpace) == 0x3d04 &&
    offsetof(ScenarioPlayerRuntime, unusedDemandCounters) == 0x42a4 &&
    offsetof(ScenarioPlayerRuntime, housesMissingWater) == 0x4304 &&
    offsetof(ScenarioPlayerRuntime, unusedHouseDemand) == 0x4320 &&
    offsetof(ScenarioPlayerRuntime, housesMissingFood) == 0x432c &&
    offsetof(ScenarioPlayerRuntime, housesMissingMoreHealth) == 0x4340 &&
    offsetof(ScenarioPlayerRuntime, tradeImportResource) == 0x4490 &&
    offsetof(ScenarioPlayerRuntime, tradeExportResource) == 0x4494 &&
    offsetof(ScenarioPlayerRuntime, caravanImportResource) == 0x42c4 &&
    offsetof(ScenarioPlayerRuntime, animalCount) == 0x447a &&
    offsetof(ScenarioPlayerRuntime, seaTradeCities) == 0x447c &&
    offsetof(ScenarioPlayerRuntime, landTradeCities) == 0x447e &&
    offsetof(ScenarioPlayerRuntime, seaTraderCooldown) == 0x4480 &&
    offsetof(ScenarioPlayerRuntime, landTraderCooldown) == 0x4482 &&
    offsetof(ScenarioPlayerRuntime, luxuryKindsAvailable) == 0x46a4 &&
    offsetof(ScenarioPlayerRuntime, housesMissingSecondLuxury) == 0x46fc &&
    offsetof(ScenarioPlayerRuntime, unusedWalkerCycleCount) == 0x4704 &&
    offsetof(ScenarioPlayerRuntime, nativesRestless) == 0x4594 &&
    offsetof(ScenarioPlayerRuntime, riverBoatPendingCargo) == 0x4700 &&
    offsetof(ScenarioPlayerRuntime, missionLostMessageShown) == 0x4714 &&
    offsetof(ScenarioPlayerRuntime, missionWonWindowShown) == 0x4718 &&
    offsetof(ScenarioPlayerRuntime, giftReceived) == 0x49a4 &&
    offsetof(ScenarioPlayerRuntime, countdownExtensionMonths) == 0x44d8 &&
    offsetof(ScenarioPlayerRuntime, burialGoodsResource) == 0x297c &&
    offsetof(ScenarioPlayerRuntime, burialGoodsDelivered) == 0x2980 &&
    offsetof(ScenarioPlayerRuntime, burialGoodsAmount) == 0x2984 &&
    offsetof(ScenarioPlayerRuntime, godState43c2) == 0x43c2 &&
    offsetof(ScenarioPlayerRuntime, godState43cc) == 0x43cc &&
    offsetof(ScenarioPlayerRuntime, godState43d6) == 0x43d6 &&
    offsetof(ScenarioPlayerRuntime, godLowMoodDelay) == 0x45d8 &&
    offsetof(ScenarioPlayerRuntime, caravanBackupImportResource) == 0x42c8 &&
    offsetof(ScenarioPlayerRuntime, rating0014) == 0x14 &&
    offsetof(ScenarioPlayerRuntime, nativeValue0020) == 0x20 &&
    offsetof(ScenarioPlayerRuntime, monumentSiteBuildingId) == 0x44ac &&
    offsetof(ScenarioPlayerRuntime, recruiterPlaced) == 0x44b0 &&
    offsetof(ScenarioPlayerRuntime, festivalSquareShows) == 0x44c8 &&
    offsetof(ScenarioPlayerRuntime, countdownActive) == 0x44d0 &&
    offsetof(ScenarioPlayerRuntime, countdownValue) == 0x44d4 &&
    offsetof(ScenarioPlayerRuntime, wageUnitsCurrentYear) == 0x44dc &&
    offsetof(ScenarioPlayerRuntime, provisionalTribute) == 0x44e0 &&
    offsetof(ScenarioPlayerRuntime, tributeDue) == 0x44e4 &&
    offsetof(ScenarioPlayerRuntime, tributeUnpaid) == 0x44e8 &&
    offsetof(ScenarioPlayerRuntime, tributeUnpaidYears) == 0x44ec &&
    offsetof(ScenarioPlayerRuntime, sentimentLowMoodCause) == 0x4540 &&
    offsetof(ScenarioPlayerRuntime, lawBreach) == 0x4544 &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterC) == 0x4548 &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterD) == 0x454c &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterE) == 0x4550 &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterF) == 0x4554 &&
    offsetof(ScenarioPlayerRuntime, salaryPenalty) == 0x4580 &&
    offsetof(ScenarioPlayerRuntime, milestonePenalty) == 0x4584 &&
    offsetof(ScenarioPlayerRuntime, ignoredRequestPenalty) == 0x4588 &&
    offsetof(ScenarioPlayerRuntime, kingdomChange) == 0x4590 &&
    offsetof(ScenarioPlayerRuntime, meetingPointX) == 0x45a0 &&
    offsetof(ScenarioPlayerRuntime, meetingPointY) == 0x45a4 &&
    offsetof(ScenarioPlayerRuntime, wageUnitsPreviousYear) == 0x45a8 &&
    offsetof(ScenarioPlayerRuntime, foodMonthlyNeed) == 0x45ac &&
    offsetof(ScenarioPlayerRuntime, housesFoodUnder100) == 0x45b0 &&
    offsetof(ScenarioPlayerRuntime, housesFoodUnder50) == 0x45b4 &&
    offsetof(ScenarioPlayerRuntime, housesFoodUnder50WithFood) == 0x45b8 &&
    offsetof(ScenarioPlayerRuntime, effectTimer45cc) == 0x45cc &&
    offsetof(ScenarioPlayerRuntime, enemiesToLeave) == 0x45d0 &&
    offsetof(ScenarioPlayerRuntime, foodProducedThisMonth) == 0x45e4 &&
    offsetof(ScenarioPlayerRuntime, taxForecast) == 0x45ec &&
    offsetof(ScenarioPlayerRuntime, nativeValue4630) == 0x4630 &&
    offsetof(ScenarioPlayerRuntime, enemyPresenceTicks) == 0x4634 &&
    offsetof(ScenarioPlayerRuntime, kingdomSoldiersPresent) == 0x4644 &&
    offsetof(ScenarioPlayerRuntime, kingdomYearCounterG) == 0x4658 &&
    offsetof(ScenarioPlayerRuntime, transportShips) == 0x4664 &&
    offsetof(ScenarioPlayerRuntime, militaryCounts) == 0x4665 &&
    offsetof(ScenarioPlayerRuntime, accessAnchorBuildingId) == 0x4674 &&
    offsetof(ScenarioPlayerRuntime, kind13Formations) == 0x4698 &&
    offsetof(ScenarioPlayerRuntime, wagesForecast) == 0x46a0 &&
    offsetof(ScenarioPlayerRuntime, prosperityCap) == 0x46a8 &&
    offsetof(ScenarioPlayerRuntime, largestRoadNetworks) == 0x46ac &&
    offsetof(ScenarioPlayerRuntime, tutorialActiveA) == 0x4720 &&
    offsetof(ScenarioPlayerRuntime, tutorialActiveB) == 0x4724 &&
    offsetof(ScenarioPlayerRuntime, attackingNatives) == 0x4728 &&
    offsetof(ScenarioPlayerRuntime, templeComplexBuildingId) == 0x472c &&
    offsetof(ScenarioPlayerRuntime, monumentDefinitionIds) == 0x4730 &&
    offsetof(ScenarioPlayerRuntime, monumentBuildingIds) == 0x473c &&
    offsetof(ScenarioPlayerRuntime, housesRequiringMoreCourthouse) == 0x4748 &&
    offsetof(ScenarioPlayerRuntime, housesMissingAnyCourthouse) == 0x474c &&
    offsetof(ScenarioPlayerRuntime, plagueHouseCount) == 0x4750 &&
    offsetof(ScenarioPlayerRuntime, specialExpensesPreviousYear) == 0x4754 &&
    offsetof(ScenarioPlayerRuntime, specialExpensesCurrentYear) == 0x4758 &&
    offsetof(ScenarioPlayerRuntime, adviceAdvisor) == 0x4768 &&
    offsetof(ScenarioPlayerRuntime, importsCurrentYear) == 0x476c &&
    offsetof(ScenarioPlayerRuntime, importsPreviousYear) == 0x4770 &&
    offsetof(ScenarioPlayerRuntime, importsAccumulator) == 0x4774 &&
    offsetof(ScenarioPlayerRuntime, exportsCurrentYear) == 0x4778 &&
    offsetof(ScenarioPlayerRuntime, exportsPreviousYear) == 0x477c &&
    offsetof(ScenarioPlayerRuntime, exportsAccumulator) == 0x4780 &&
    offsetof(ScenarioPlayerRuntime, festivalEventsCurrentYear) == 0x4784 &&
    offsetof(ScenarioPlayerRuntime, festivalSquareX) == 0x47a0 &&
    offsetof(ScenarioPlayerRuntime, festivalSquareY) == 0x47a4 &&
    offsetof(ScenarioPlayerRuntime, difficulty) == 0x47a8 &&
    offsetof(ScenarioPlayerRuntime, goldIncomePreviousYear) == 0x47ac &&
    offsetof(ScenarioPlayerRuntime, goldIncomeCurrentYear) == 0x47b0 &&
    offsetof(ScenarioPlayerRuntime, effectTimer47b4) == 0x47b4 &&
    offsetof(ScenarioPlayerRuntime, godHappyAnkhs) == 0x4816 &&
    offsetof(ScenarioPlayerRuntime, granaryFoodTotals) == 0x483c &&
    offsetof(ScenarioPlayerRuntime, resourcesWithdrawn) == 0x4860 &&
    offsetof(ScenarioPlayerRuntime, resourcesStored) == 0x48f0 &&
    offsetof(ScenarioPlayerRuntime, raTradeBonusMonths) == 0x4984 &&
    offsetof(ScenarioPlayerRuntime, raTradePenaltyMonths) == 0x4986 &&
    offsetof(ScenarioPlayerRuntime, raTradeMinorPenaltyMonths) == 0x4988 &&
    offsetof(ScenarioPlayerRuntime, forceRequestResolution) == 0x498c &&
    offsetof(ScenarioPlayerRuntime, templeGodBonus) == 0x4990 &&
    offsetof(ScenarioPlayerRuntime, osirisDoubleFarmYield) == 0x4994 &&
    offsetof(ScenarioPlayerRuntime, osirisFloodDestroysFarms) == 0x4998 &&
    offsetof(ScenarioPlayerRuntime, salaryEnabled) == 0x499c &&
    offsetof(ScenarioPlayerRuntime, boatsOut) == 0x49a0 &&
    offsetof(ScenarioPlayerRuntime, sphinxStageBeforeDelete) == 0x49d4 &&
    offsetof(ScenarioPlayerRuntime, reservedWaitFlag) == 0x4820 &&
    offsetof(ScenarioPlayerRuntime, reservedWaitMonths) == 0x4828 &&
    sizeof(ScenarioPlayerRuntime) == 0x49d8, "native player record layout");

_Static_assert(
    offsetof(ScenarioPlayerRuntime, roomInHouses) == 0x38 &&
    offsetof(ScenarioPlayerRuntime, refusedImmigrantsToday) == 0x2728 &&
    offsetof(ScenarioPlayerRuntime, migrationPercentage) == 0x272c &&
    offsetof(ScenarioPlayerRuntime, migrationNewcomers) == 0x273c &&
    offsetof(ScenarioPlayerRuntime, migrationState) == 0x2740 &&
    offsetof(ScenarioPlayerRuntime, tradeStatus) == 0x2826 &&
    offsetof(ScenarioPlayerRuntime, tradeAmountHundreds) == 0x286e &&
    offsetof(ScenarioPlayerRuntime, resourceStockpiled) == 0x2a88 &&
    offsetof(ScenarioPlayerRuntime, treasuryCopy) == 0x2cbc &&
    offsetof(ScenarioPlayerRuntime, selectedRating) == 0x4430 &&
    offsetof(ScenarioPlayerRuntime, festivalGodChoice) == 0x44f0 &&
    offsetof(ScenarioPlayerRuntime, festivalGrandUnavailable) == 0x4514 &&
    offsetof(ScenarioPlayerRuntime, festivalWaitA) == 0x4528 &&
    offsetof(ScenarioPlayerRuntime, festivalWaitB) == 0x452c &&
    offsetof(ScenarioPlayerRuntime, sentimentLowMoodCause) == 0x4540 &&
    offsetof(ScenarioPlayerRuntime, foodMonthlyNeed) == 0x45ac &&
    offsetof(ScenarioPlayerRuntime, enemyPresenceTicks) == 0x4634 &&
    offsetof(ScenarioPlayerRuntime, kingdomSoldiersPresent) == 0x4644 &&
    offsetof(ScenarioPlayerRuntime, militaryCounts) == 0x4665 &&
    offsetof(ScenarioPlayerRuntime, soldiers) == 0x4678 &&
    offsetof(ScenarioPlayerRuntime, cityStateWord) == 0x471c &&
    offsetof(ScenarioPlayerRuntime, monumentBuildingIds) == 0x473c &&
    offsetof(ScenarioPlayerRuntime, specialExpensesCurrentYear) == 0x4758 &&
    offsetof(ScenarioPlayerRuntime, crimeLevel) == 0x4760 &&
    offsetof(ScenarioPlayerRuntime, criminals) == 0x4764 &&
    offsetof(ScenarioPlayerRuntime, adviceAdvisor) == 0x4768 &&
    offsetof(ScenarioPlayerRuntime, menuTableValue479c) == 0x479c &&
    offsetof(ScenarioPlayerRuntime, festivalSquareX) == 0x47a0 &&
    offsetof(ScenarioPlayerRuntime, festivalSquarePlaced) == 0x4814 &&
    offsetof(ScenarioPlayerRuntime, resourceScroll) == 0x4834 &&
    offsetof(ScenarioPlayerRuntime, salary) == 0x2c98 &&
    offsetof(ScenarioPlayerRuntime, resourceListFilter) == 0x49cc &&
    offsetof(ScenarioPlayerRuntime, personalSavings) == 0x4450 &&
    offsetof(ScenarioPlayerRuntime, carriedIncomeCurrentYear) == 0x4458 &&
    offsetof(ScenarioPlayerRuntime, donationAmount) == 0x445c &&
    offsetof(ScenarioPlayerRuntime, countdownValue) == 0x44d4 &&
    offsetof(ScenarioPlayerRuntime, giftChoice) == 0x4558 &&
    offsetof(ScenarioPlayerRuntime, giftCount) == 0x4560 &&
    offsetof(ScenarioPlayerRuntime, giftNameIndex) == 0x4568 &&
    offsetof(ScenarioPlayerRuntime, giftCost) == 0x4574 &&
    offsetof(ScenarioPlayerRuntime, salaryEnabled) == 0x499c &&
    offsetof(ScenarioPlayerRuntime, sphinxStage) == 0x433a &&
    offsetof(ScenarioPlayerRuntime, monthsSinceFestival) == 0x438c &&
    offsetof(ScenarioPlayerRuntime, festivalCosts) == 0x4504,
    "native player record fields of the advisors");

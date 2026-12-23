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
typedef struct CityRecord {
    uint8_t reserved[2];
    uint8_t playerActive;
    uint8_t unusedOwnerFlag;
    union { uint8_t reserved2[8];
        struct { uint8_t reservedFirst,allocationReservedId,reservedPair[2]; int32_t taxRate; };
    };
    int32_t treasury;
    union { uint8_t reserved3[0x0c];
        struct { uint8_t reservedHealth[4]; int32_t targetHealth; /* 50 for a new player */
            int32_t healthRating; };
        int32_t happiness; /* the -debug " Happiness" line of 0x0051F790 */
    };
    uint32_t unusedSceneCounter;
    int32_t unusedFoodState; /* 3 for a new player */
    int32_t population;
    int32_t previousPopulation;
    int32_t schoolAgePopulation;
    int32_t academyAgePopulation;
    int32_t totalCapacity;
    int32_t roomInHouses; /* positive when immigrants can move in */
    PopulationHistory populationHistory;
    int16_t peopleAtAge[100];
    uint32_t tierPopulation[20];
    int32_t birthsThisYear;
    int32_t deathsThisYear;
    int32_t homelessRemovedThisYear;
    int32_t immigrationAmountPerBatch;
    int32_t emigrationAmountPerBatch;
    int32_t emigrationQueue;
    int32_t immigrationQueue;
    int32_t displacedPopulation; /* lost their homes, not yet back in the census (004E91E0/004E9250) */
    int32_t populationLastChange;
    int32_t averagePopulation;
    int32_t cumulativePopulation;
    int32_t populationInPoorHousing; /* a share above 95% lowers prosperity */
    int32_t populationInFineHousing; /* a share above 10% raises prosperity */
    int32_t yearsCounted;
    int32_t yearlyUpdateRequested;
    int32_t lastUsedHouseAdd;
    int16_t lastUsedHouseRemove;
    uint8_t reserved4[2];
    int32_t immigratedToday;
    int32_t emigratedToday;
    int32_t refusedImmigrantsToday;
    int32_t migrationPercentage;
    uint8_t reserved5[4];
    int32_t emigrationDuration;
    int32_t immigrationDuration;
    int32_t migrationNewcomers;
    int32_t migrationState;
    uint8_t reserved6[0x2752 - 0x2744];
    int16_t storageCityCursor;
    uint8_t reserved7[0x2778 - 0x2754];
    union {
        struct {
            uint16_t entryX, entryY;
            int32_t entryGridOffset;
            uint16_t landExitX, landExitY;
            int32_t landExitGridOffset;
        };
        /* Kingdom access consumes these signed WORD pairs as source/exit. */
        struct {
            int16_t kingdomEntryX, kingdomEntryY;
            int32_t kingdomEntryTile;
            int16_t kingdomExitX, kingdomExitY;
            int32_t kingdomExitTile;
        };
    };
    int16_t palaceX;
    int16_t palaceY;
    int32_t palaceGridOffset;
    int32_t palaceBuildingId; /* its worker percentage paces the 0x54-0x57 and 0xbb-0xbd spawns */
    int16_t floodCityCountdown;
    /* Older saves keep the per-resource WORD counts here; 004D18B0 widens
       them into resourcesWithdrawn and resourcesStored. */
    int16_t legacyStorageSpace[36];
    int16_t legacyResourcesStored[36];
    int16_t tradeStatus[36];          /* per resource trade state set by the trade advisor */
    int16_t tradeAmountHundreds[36]; /* per resource, in hundreds */
    int16_t resourcePermissions[36]; /* nonzero: the industry is switched off */
    uint8_t reserved8[0x2900 - 0x28fe];
    /* Older save layouts kept these here; the upgrade steps 004D1880 and
       004D1A70 move them to granaryFoodTotals and the workshop tables. */
    uint32_t legacyGranaryFoodTotals[7];
    int16_t legacyWorkshopStock[20];
    int16_t legacyWorkshopSpace[20];
    uint32_t foodStoredTotal;
    uint32_t foodTypesAvailable;
    int32_t prosperitySupplyLevel; /* 0 or 1 lowers prosperity */
    uint8_t reserved9[0x297c - 0x2978];
    int32_t burialGoodsResource;  /* resource of the open burial provisions dialog */
    int32_t burialGoodsDelivered; /* delivered when the dialog opened */
    int32_t burialGoodsAmount;    /* amount chosen to send */
    int32_t sphinxCompletionShown;
    uint8_t foodKnown[9];
    uint8_t resourceKnown[36];
    uint8_t reserved10[0x2a88 - 0x29b9];
    int32_t resourceStockpiled[36];
    uint32_t foodMonths;
    uint32_t staffedGranaries;
    int32_t lowerClassPercentage;
    int32_t workingAgePopulation;
    int32_t laborAvailable;
    LaborCategory laborCategories[10];
    int32_t laborEmployed;
    int32_t laborFreeWorkers;
    int32_t unemploymentRate;
    int32_t unemploymentPercentageForSenate;
    int32_t laborUnfilled;
    uint32_t wageRate;
    int32_t wageRateKingdom;
    uint8_t reserved11[0x2c14 - 0x2c10];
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
    uint8_t reserved12[0x3c64 - 0x2cc4];
    int32_t workshopStock[40]; /* raw material held by the workshops, per industry type */
    int32_t workshopSpace[40]; /* raw-material demand per industry type */
    uint8_t reserved13[0x42a4 - 0x3da4];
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
    uint8_t reserved14[0x42fc - 0x42e8];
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
    uint8_t reserved15[0x433a - 0x4330];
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
    uint8_t reserved16[0x439a - 0x4395];
    int8_t godDisplayedMoods[5];
    uint8_t reserved17[0x43a4 - 0x439f];
    int8_t godWrathBolts[5]; /* 004E9890 adds the wrath table while mood < 50 */
    uint8_t reserved18[0x43c2 - 0x43a9];
    int8_t unusedGodStateA[5]; /* cleared per god by the gods init */
    uint8_t reserved19[0x43cc - 0x43c7];
    int8_t unusedGodStateB[5]; /* cleared per god by the gods init */
    uint8_t reserved20[0x43d6 - 0x43d1];
    int8_t unusedGodStateC[5]; /* cleared per god by the gods init */
    uint8_t reserved21[0x43e0 - 0x43db];
    int32_t godMonthsSinceFestival[5];
    uint8_t reserved22[0x4408 - 0x43f4];
    int32_t angriestGod; /* 1-based, 0 = none */
    uint8_t reserved23[0x4410 - 0x440c];
    int32_t migrationReason;
    int32_t unusedRiskTotal;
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
    uint8_t reserved24[0x444c - 0x4448];
    int32_t initialRank;
    int32_t personalSavings;
    uint32_t carriedIncomePreviousYear;
    uint32_t carriedIncomeCurrentYear;
    int32_t donationAmount; /* donate dialog amount */
    int16_t dockBuildingIds[10];
    uint8_t reserved25[0x4478 - 0x4474];
    int16_t templeComplexPlaced;
    int16_t animalCount; /* herd animals and birds alive */
    int16_t seaTradeCities; /* open sea trade cities counted this month */
    int16_t landTradeCities; /* open land trade cities counted this month */
    int16_t seaTraderCooldown;
    int16_t landTraderCooldown;
    uint8_t reserved26[2];
    int16_t palacePlaced;
    uint16_t staffedFishingWharves;
    int16_t templeComplexUpgrades;
    union { uint16_t festivalCostCurrentYear; int16_t robberyCount; /* counted by thefts */ };
    uint16_t festivalCostPreviousYear;
    int32_t tradeImportResource; /* import yard search cursor, 1..0x23 */
    int32_t tradeExportResource; /* export yard search cursor, 1..0x23 */
    int32_t bailoutReceived;   /* the one debt bailout was paid */
    int32_t debtWarningShown; /* cleared while the treasury is positive */
    int32_t cityScoreBase; /* subtracted from the city score */
    int16_t recruiterX;
    int16_t recruiterY;
    int32_t recruiterGridOffset;
    uint32_t recruiterBuildingId; /* building of type 0x5F */
    uint32_t recruiterPlaced;
    uint8_t reserved27[0x44c8 - 0x44b4];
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
    uint8_t reserved28[4];
    int32_t festivalWaitA;
    int32_t festivalWaitB;
    uint8_t reserved29[4];
    int32_t sentimentUnemployment; /* unemployment the last sentiment pass saw */
    int32_t previousHappiness;     /* happiness the warnings compare against */
    uint8_t reserved30[4];
    int32_t sentimentLowMoodCause;
    int32_t lawBreach;
    int32_t kingdomYearCounterC;
    int32_t kingdomYearCounterD;
    int32_t kingdomYearCounterE;
    int32_t kingdomYearCounterF;
    int32_t giftChoice;        /* gift dialog size 0..2 */
    int32_t giftSent;
    int32_t giftCount;         /* gifts sent this year */
    uint8_t reserved31[0x4568 - 0x4564];
    int32_t giftNameIndex[3]; /* by gift size */
    int32_t giftCost[3];       /* by gift size */
    int32_t salaryPenalty;
    int32_t milestonePenalty;
    int32_t ignoredRequestPenalty;
    int32_t kingdomRatingLast; /* kingdom rating at the previous monthly update */
    int32_t kingdomChange;
    int32_t nativesRestless;   /* read by the tower sentry (004971CF) and the debug panel */
    uint8_t reserved32[4];
    int32_t walkerGenerationSpawnGate; /* set by the 0x50 building's spawn; the 0x3a walker needs it positive */
    int32_t meetingPointX;
    int32_t meetingPointY;
    int32_t wageUnitsPreviousYear; /* divided by 12 against the kingdom wage */
    int32_t foodMonthlyNeed;
    uint32_t housesFoodUnder100;
    uint32_t housesFoodUnder50;
    uint32_t housesFoodUnder50WithFood;
    uint8_t reserved33[0x45cc - 0x45bc];
    int32_t raExportsBonusMonths;
    int32_t enemiesToLeave;
    uint8_t reserved34[0x45d8 - 0x45d4];
    int32_t godLowMoodDelay; /* months; set to 20 while a shown mood is below 30 */
    int32_t foodConsumedLastMonth;
    int32_t foodProducedLastMonth;
    int32_t foodProducedThisMonth;
    uint8_t reserved35[0x45ec - 0x45e8];
    uint32_t taxForecast;
    uint8_t reserved36[4];
    int16_t distributionCenterX;
    int16_t distributionCenterY;
    int32_t distributionCenterGridOffset;
    int32_t distributionCenterBuildingId;
    int32_t distributionCenterPlaced;
    uint8_t reserved37[0x2c];
    uint32_t fishingWharvesWithoutBoat;
    int32_t enemiesInCity;
    int32_t sentimentWageRate; /* wage rate the last sentiment pass saw */
    int32_t populationInHuts;       /* house levels 0-1 (00458F80) */
    int32_t populationInResidences; /* house levels 10 and above */
    int32_t kingdomSoldiersPresent;
    uint8_t reserved38[0x4658 - 0x4648];
    union { int32_t kingdomYearCounterG; int32_t collapseCount; /* collapses, capped at 12 */ };
    uint8_t reserved39[0x4664 - 0x465c];
    uint8_t transportShips; /* walker kind 77 */
    uint8_t militaryCounts[PlayerMilitaryCounts]; /* indexed by PlayerMilitaryCount */
    uint8_t reserved40[0x4674 - 0x4670];
    int32_t accessAnchorBuildingId;
    int32_t soldiers; /* military summary row */
    uint8_t reserved41[3];
    uint8_t soundTimerA;
    uint8_t soundTimerB;
    uint8_t reserved42[0xa];
    uint8_t sentimentHousingDue; /* housing mood runs every other pass */
    uint8_t reserved43[8];
    int32_t rescuedCount;
    int32_t charioteerFormations;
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
    uint8_t reserved44[0x4714 - 0x4708];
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
    uint8_t reserved45[0x479c - 0x4788];
    uint32_t difficultyTableFirst; /* first cell of the difficulty table view */
    int32_t festivalSquareX;
    int32_t festivalSquareY;
    int32_t difficulty;
    uint32_t goldIncomePreviousYear;
    uint32_t goldIncomeCurrentYear;
    int32_t raNoTradeMonths;
    uint8_t reserved46[0x4814 - 0x47b8];
    int16_t festivalSquarePlaced;
    int8_t godHappyAnkhs[5]; /* 004E9890 adds the happy table while mood > 50 */
    uint8_t reserved47[0x4820 - 0x481b];
    /* No runtime writer: the only stores are the save relayout 004D1AD0,
       which copies the old +0x481C (0x004D2E86 -> 0x004D2E9A) and the old
       +0x4824 (0x004D2EA1 -> 0x004D2EB4) here. Read by 0052B6D0 (0x0052BBCB,
       0x0052C2E4 and 0x0052BBD5, 0x0052C2EC) and 0053C100 (0x0053CC73). */
    int32_t reservedWaitFlag;   /* zero lets 0052B6D0 show the completed wait */
    uint8_t reserved48[0x4828 - 0x4824];
    int32_t reservedWaitMonths; /* 0052B6D0 compares it with 12 */
    int32_t debtMonths, debtYears; /* months and whole years in debt */
    int32_t resourceScroll; /* first visible row of the resource list */
    int32_t resourceSettingsSeen; /* set when the resource settings window draws (0055AD30) */
    uint32_t granaryFoodTotals[9];
    uint32_t storageSpace[36];
    uint32_t resourcesStored[36];
    int32_t plagueWalkers;
    int16_t raTradeBonusMonths;
    int16_t raTradePenaltyMonths;
    int16_t raTradeMinorPenaltyMonths;
    uint8_t reserved49[0x498c - 0x498a];
    int32_t forceRequestResolution;
    uint32_t templeGodBonus;
    int32_t osirisDoubleFarmYield;
    int32_t osirisFloodDestroysFarms;
    uint32_t mansionPlaced;
    int32_t boatsOut; /* walker types 0x5D and 0x64 alive: combat init adds, delete removes */
    /* The gift button (0044EE8A) sets the accepted gift's item entry; nothing
       reads it. */
    uint8_t giftReceived[0x49cc - 0x49a4];
    uint8_t resourceListFilter; /* resource advisor filter, cleared when an advisor opens */
    uint8_t reserved50[3];
    int32_t militaryAcademyPlaced;
    int32_t sphinxStageBeforeDelete;
} CityRecord;

/* The player records whose first `field` a context pointer addresses;
   native reaches the per-player globals at the record stride. */
#define CityRecordsOfField(pointer, field) \
    ((CityRecord *)(void *)((uint8_t *)(pointer) - offsetof(CityRecord, field)))
#define ConstCityRecordsOfField(pointer, field) \
    ((const CityRecord *)(const void *)((const uint8_t *)(pointer) - \
        offsetof(CityRecord, field)))

_Static_assert(
    offsetof(CityRecord, playerActive) == 0x2 &&
    offsetof(CityRecord, unusedOwnerFlag) == 0x3 &&
    offsetof(CityRecord, allocationReservedId) == 0x5 &&
    offsetof(CityRecord, taxRate) == 0x8 &&
    offsetof(CityRecord, treasury) == 0xc &&
    offsetof(CityRecord, healthRating) == 0x18 &&
    offsetof(CityRecord, unusedSceneCounter) == 0x1c &&
    offsetof(CityRecord, population) == 0x24 &&
    offsetof(CityRecord, schoolAgePopulation) == 0x2c &&
    offsetof(CityRecord, academyAgePopulation) == 0x30 &&
    offsetof(CityRecord, entryX) == 0x2778 &&
    offsetof(CityRecord, kingdomExitTile) == 0x2784 &&
    offsetof(CityRecord, peopleAtAge) == 0x25c4 &&
    offsetof(CityRecord, populationHistory) == 0x3c &&
    offsetof(CityRecord, peopleAtAge) == 0x25c4 &&
    offsetof(CityRecord, tierPopulation) == 0x268c &&
    offsetof(CityRecord, populationHistory) == 0x3c &&
    offsetof(CityRecord, peopleAtAge) == 0x25c4 &&
    offsetof(CityRecord, tierPopulation) == 0x268c &&
    offsetof(CityRecord, displacedPopulation) == 0x26f8 &&
    offsetof(CityRecord, populationInPoorHousing) == 0x2708 &&
    offsetof(CityRecord, populationInHuts) == 0x463c &&
    offsetof(CityRecord, highestPopulation) == 0x469c &&
    offsetof(CityRecord, populationInFineHousing) == 0x270c &&
    offsetof(CityRecord, storageCityCursor) == 0x2752 &&
    offsetof(CityRecord, floodCityCountdown) == 0x2794 &&
    offsetof(CityRecord, resourcePermissions) == 0x28b6 &&
    offsetof(CityRecord, foodStoredTotal) == 0x296c &&
    offsetof(CityRecord, foodTypesAvailable) == 0x2970 &&
    offsetof(CityRecord, prosperitySupplyLevel) == 0x2974 &&
    offsetof(CityRecord, foodKnown) == 0x298c &&
    offsetof(CityRecord, resourceKnown) == 0x2995 &&
    offsetof(CityRecord, foodMonths) == 0x2b18 &&
    offsetof(CityRecord, staffedGranaries) == 0x2b1c &&
    offsetof(CityRecord, laborAvailable) == 0x2b28 &&
    offsetof(CityRecord, laborCategories) == 0x2b2c &&
    offsetof(CityRecord, laborEmployed) == 0x2bf4 &&
    offsetof(CityRecord, laborFreeWorkers) == 0x2bf8 &&
    offsetof(CityRecord, unemploymentRate) == 0x2bfc &&
    offsetof(CityRecord, laborUnfilled) == 0x2c04 &&
    offsetof(CityRecord, wageRate) == 0x2c08 &&
    offsetof(CityRecord, wageRateKingdom) == 0x2c0c &&
    offsetof(CityRecord, wagesCurrentYear) == 0x2c14 &&
    offsetof(CityRecord, wagesExpenseCurrentYear) == 0x2c18 &&
    offsetof(CityRecord, wagesPreviousYear) == 0x2c1c &&
    offsetof(CityRecord, taxPopulationCollected) == 0x2c20 &&
    offsetof(CityRecord, taxPopulationUncollected) == 0x2c28 &&
    offsetof(CityRecord, taxCoverage) == 0x2c30 &&
    offsetof(CityRecord, taxesCollected) == 0x2c3c &&
    offsetof(CityRecord, taxesUncollected) == 0x2c44 &&
    offsetof(CityRecord, taxesCurrentYear) == 0x2c4c &&
    offsetof(CityRecord, taxesPreviousYear) == 0x2c50 &&
    offsetof(CityRecord, taxWeighted) == 0x2c54 &&
    offsetof(CityRecord, tradeIncomeCurrentYear) == 0x2c64 &&
    offsetof(CityRecord, tradeIncomePreviousYear) == 0x2c68 &&
    offsetof(CityRecord, tradeExpenseCurrentYear) == 0x2c6c &&
    offsetof(CityRecord, tradeExpensePreviousYear) == 0x2c70 &&
    offsetof(CityRecord, interestCurrentYear) == 0x2c74 &&
    offsetof(CityRecord, interestPreviousYear) == 0x2c78 &&
    offsetof(CityRecord, interestExpenseCurrentYear) == 0x2c7c &&
    offsetof(CityRecord, sundriesPreviousYear) == 0x2c80 &&
    offsetof(CityRecord, sundriesCurrentYear) == 0x2c84 &&
    offsetof(CityRecord, constructionPreviousYear) == 0x2c88 &&
    offsetof(CityRecord, constructionCurrentYear) == 0x2c8c &&
    offsetof(CityRecord, salaryPreviousYear) == 0x2c90 &&
    offsetof(CityRecord, salaryExpenseCurrentYear) == 0x2c94 &&
    offsetof(CityRecord, salary) == 0x2c98 &&
    offsetof(CityRecord, rankClamped) == 0x2c9c &&
    offsetof(CityRecord, salaryCurrentYear) == 0x2ca0 &&
    offsetof(CityRecord, incomePreviousYear) == 0x2ca4 &&
    offsetof(CityRecord, incomeCurrentYear) == 0x2ca8 &&
    offsetof(CityRecord, expensesPreviousYear) == 0x2cac &&
    offsetof(CityRecord, expensesCurrentYear) == 0x2cb0 &&
    offsetof(CityRecord, netPreviousYear) == 0x2cb4 &&
    offsetof(CityRecord, netCurrentYear) == 0x2cb8 &&
    offsetof(CityRecord, treasuryCopy) == 0x2cbc &&
    offsetof(CityRecord, balanceCurrentYear) == 0x2cc0 &&
    offsetof(CityRecord, cultureRating) == 0x42cc &&
    offsetof(CityRecord, prosperityRating) == 0x42d0 &&
    offsetof(CityRecord, monumentRating) == 0x42d4 &&
    offsetof(CityRecord, kingdomRating) == 0x42d8 &&
    offsetof(CityRecord, peaceRating) == 0x42dc &&
    offsetof(CityRecord, goldDelivered) == 0x42e0 &&
    offsetof(CityRecord, prosperityTrend) == 0x42e4 &&
    offsetof(CityRecord, kingdomYearCounterA) == 0x42fc &&
    offsetof(CityRecord, kingdomYearCounterB) == 0x4300 &&
    offsetof(CityRecord, housesMissingMoreEntertainment) == 0x430c &&
    offsetof(CityRecord, housesMissingMoreEducation) == 0x4310 &&
    offsetof(CityRecord, housesMissingEducation) == 0x4314 &&
    offsetof(CityRecord, housesRequiringSchool) == 0x4318 &&
    offsetof(CityRecord, housesRequiringLibrary) == 0x431c &&
    offsetof(CityRecord, housesMissingDentist) == 0x4324 &&
    offsetof(CityRecord, housesMissingCourthouse) == 0x4328 &&
    offsetof(CityRecord, sphinxStage) == 0x433a &&
    offsetof(CityRecord, housesMissingHealth) == 0x433c &&
    offsetof(CityRecord, housesRequiringDentist) == 0x4344 &&
    offsetof(CityRecord, housesRequiringCourthouse) == 0x4348 &&
    offsetof(CityRecord, housesRequiringHealth) == 0x434c &&
    offsetof(CityRecord, housesMissingReligion) == 0x4350 &&
    offsetof(CityRecord, housesMissingSecondReligion) == 0x4354 &&
    offsetof(CityRecord, housesMissingThirdReligion) == 0x4358 &&
    offsetof(CityRecord, housesRequiringReligion) == 0x435c &&
    offsetof(CityRecord, venueShows) == 0x4360 &&
    offsetof(CityRecord, entertainmentAdviceMode) == 0x4380 &&
    offsetof(CityRecord, entertainmentAdviceFlag) == 0x4384 &&
    offsetof(CityRecord, housesMissingEntertainment) == 0x4388 &&
    offsetof(CityRecord, godMoods) == 0x4390 &&
    offsetof(CityRecord, godDisplayedMoods) == 0x439a &&
    offsetof(CityRecord, godWrathBolts) == 0x43a4 &&
    offsetof(CityRecord, godMonthsSinceFestival) == 0x43e0 &&
    offsetof(CityRecord, angriestGod) == 0x4408 &&
    offsetof(CityRecord, migrationReason) == 0x4410 &&
    offsetof(CityRecord, walkerContactCounter) == 0x4418 &&
    offsetof(CityRecord, healthDemand) == 0x441c &&
    offsetof(CityRecord, religionDemand) == 0x4420 &&
    offsetof(CityRecord, educationDemand) == 0x4424 &&
    offsetof(CityRecord, entertainmentDemand) == 0x4428 &&
    offsetof(CityRecord, rioters) == 0x442c &&
    offsetof(CityRecord, cultureExplanation) == 0x4434 &&
    offsetof(CityRecord, prosperityExplanation) == 0x4438 &&
    offsetof(CityRecord, kingdomExplanation) == 0x4440 &&
    offsetof(CityRecord, peaceExplanation) == 0x4444 &&
    offsetof(CityRecord, initialRank) == 0x444c &&
    offsetof(CityRecord, personalSavings) == 0x4450 &&
    offsetof(CityRecord, carriedIncomePreviousYear) == 0x4454 &&
    offsetof(CityRecord, carriedIncomeCurrentYear) == 0x4458 &&
    offsetof(CityRecord, dockBuildingIds) == 0x4460 &&
    offsetof(CityRecord, templeComplexPlaced) == 0x4478 &&
    offsetof(CityRecord, staffedFishingWharves) == 0x4488 &&
    offsetof(CityRecord, templeComplexUpgrades) == 0x448a &&
    offsetof(CityRecord, festivalCostCurrentYear) == 0x448c &&
    offsetof(CityRecord, festivalCostPreviousYear) == 0x448e &&
    offsetof(CityRecord, cityScoreBase) == 0x44a0 &&
    offsetof(CityRecord, legacyGranaryFoodTotals) == 0x2900 &&
    offsetof(CityRecord, legacyWorkshopStock) == 0x291c &&
    offsetof(CityRecord, legacyWorkshopSpace) == 0x2944 &&
    offsetof(CityRecord, workshopStock) == 0x3c64 &&
    offsetof(CityRecord, workshopSpace) == 0x3d04 &&
    offsetof(CityRecord, unusedDemandCounters) == 0x42a4 &&
    offsetof(CityRecord, housesMissingWater) == 0x4304 &&
    offsetof(CityRecord, unusedHouseDemand) == 0x4320 &&
    offsetof(CityRecord, housesMissingFood) == 0x432c &&
    offsetof(CityRecord, housesMissingMoreHealth) == 0x4340 &&
    offsetof(CityRecord, tradeImportResource) == 0x4490 &&
    offsetof(CityRecord, tradeExportResource) == 0x4494 &&
    offsetof(CityRecord, caravanImportResource) == 0x42c4 &&
    offsetof(CityRecord, animalCount) == 0x447a &&
    offsetof(CityRecord, seaTradeCities) == 0x447c &&
    offsetof(CityRecord, landTradeCities) == 0x447e &&
    offsetof(CityRecord, seaTraderCooldown) == 0x4480 &&
    offsetof(CityRecord, landTraderCooldown) == 0x4482 &&
    offsetof(CityRecord, luxuryKindsAvailable) == 0x46a4 &&
    offsetof(CityRecord, housesMissingSecondLuxury) == 0x46fc &&
    offsetof(CityRecord, unusedWalkerCycleCount) == 0x4704 &&
    offsetof(CityRecord, nativesRestless) == 0x4594 &&
    offsetof(CityRecord, riverBoatPendingCargo) == 0x4700 &&
    offsetof(CityRecord, missionLostMessageShown) == 0x4714 &&
    offsetof(CityRecord, missionWonWindowShown) == 0x4718 &&
    offsetof(CityRecord, giftReceived) == 0x49a4 &&
    offsetof(CityRecord, countdownExtensionMonths) == 0x44d8 &&
    offsetof(CityRecord, burialGoodsResource) == 0x297c &&
    offsetof(CityRecord, burialGoodsDelivered) == 0x2980 &&
    offsetof(CityRecord, burialGoodsAmount) == 0x2984 &&
    offsetof(CityRecord, unusedGodStateA) == 0x43c2 &&
    offsetof(CityRecord, unusedGodStateB) == 0x43cc &&
    offsetof(CityRecord, unusedGodStateC) == 0x43d6 &&
    offsetof(CityRecord, godLowMoodDelay) == 0x45d8 &&
    offsetof(CityRecord, caravanBackupImportResource) == 0x42c8 &&
    offsetof(CityRecord, targetHealth) == 0x14 &&
    offsetof(CityRecord, unusedFoodState) == 0x20 &&
    offsetof(CityRecord, recruiterBuildingId) == 0x44ac &&
    offsetof(CityRecord, recruiterPlaced) == 0x44b0 &&
    offsetof(CityRecord, festivalSquareShows) == 0x44c8 &&
    offsetof(CityRecord, countdownActive) == 0x44d0 &&
    offsetof(CityRecord, countdownValue) == 0x44d4 &&
    offsetof(CityRecord, wageUnitsCurrentYear) == 0x44dc &&
    offsetof(CityRecord, provisionalTribute) == 0x44e0 &&
    offsetof(CityRecord, tributeDue) == 0x44e4 &&
    offsetof(CityRecord, tributeUnpaid) == 0x44e8 &&
    offsetof(CityRecord, tributeUnpaidYears) == 0x44ec &&
    offsetof(CityRecord, sentimentLowMoodCause) == 0x4540 &&
    offsetof(CityRecord, lawBreach) == 0x4544 &&
    offsetof(CityRecord, kingdomYearCounterC) == 0x4548 &&
    offsetof(CityRecord, kingdomYearCounterD) == 0x454c &&
    offsetof(CityRecord, kingdomYearCounterE) == 0x4550 &&
    offsetof(CityRecord, kingdomYearCounterF) == 0x4554 &&
    offsetof(CityRecord, salaryPenalty) == 0x4580 &&
    offsetof(CityRecord, milestonePenalty) == 0x4584 &&
    offsetof(CityRecord, ignoredRequestPenalty) == 0x4588 &&
    offsetof(CityRecord, kingdomChange) == 0x4590 &&
    offsetof(CityRecord, meetingPointX) == 0x45a0 &&
    offsetof(CityRecord, meetingPointY) == 0x45a4 &&
    offsetof(CityRecord, wageUnitsPreviousYear) == 0x45a8 &&
    offsetof(CityRecord, foodMonthlyNeed) == 0x45ac &&
    offsetof(CityRecord, housesFoodUnder100) == 0x45b0 &&
    offsetof(CityRecord, housesFoodUnder50) == 0x45b4 &&
    offsetof(CityRecord, housesFoodUnder50WithFood) == 0x45b8 &&
    offsetof(CityRecord, raExportsBonusMonths) == 0x45cc &&
    offsetof(CityRecord, enemiesToLeave) == 0x45d0 &&
    offsetof(CityRecord, foodProducedThisMonth) == 0x45e4 &&
    offsetof(CityRecord, taxForecast) == 0x45ec &&
    offsetof(CityRecord, fishingWharvesWithoutBoat) == 0x4630 &&
    offsetof(CityRecord, enemiesInCity) == 0x4634 &&
    offsetof(CityRecord, kingdomSoldiersPresent) == 0x4644 &&
    offsetof(CityRecord, kingdomYearCounterG) == 0x4658 &&
    offsetof(CityRecord, transportShips) == 0x4664 &&
    offsetof(CityRecord, militaryCounts) == 0x4665 &&
    offsetof(CityRecord, accessAnchorBuildingId) == 0x4674 &&
    offsetof(CityRecord, charioteerFormations) == 0x4698 &&
    offsetof(CityRecord, wagesForecast) == 0x46a0 &&
    offsetof(CityRecord, prosperityCap) == 0x46a8 &&
    offsetof(CityRecord, largestRoadNetworks) == 0x46ac &&
    offsetof(CityRecord, tutorialActiveA) == 0x4720 &&
    offsetof(CityRecord, tutorialActiveB) == 0x4724 &&
    offsetof(CityRecord, attackingNatives) == 0x4728 &&
    offsetof(CityRecord, templeComplexBuildingId) == 0x472c &&
    offsetof(CityRecord, monumentDefinitionIds) == 0x4730 &&
    offsetof(CityRecord, monumentBuildingIds) == 0x473c &&
    offsetof(CityRecord, housesRequiringMoreCourthouse) == 0x4748 &&
    offsetof(CityRecord, housesMissingAnyCourthouse) == 0x474c &&
    offsetof(CityRecord, plagueHouseCount) == 0x4750 &&
    offsetof(CityRecord, specialExpensesPreviousYear) == 0x4754 &&
    offsetof(CityRecord, specialExpensesCurrentYear) == 0x4758 &&
    offsetof(CityRecord, adviceAdvisor) == 0x4768 &&
    offsetof(CityRecord, importsCurrentYear) == 0x476c &&
    offsetof(CityRecord, importsPreviousYear) == 0x4770 &&
    offsetof(CityRecord, importsAccumulator) == 0x4774 &&
    offsetof(CityRecord, exportsCurrentYear) == 0x4778 &&
    offsetof(CityRecord, exportsPreviousYear) == 0x477c &&
    offsetof(CityRecord, exportsAccumulator) == 0x4780 &&
    offsetof(CityRecord, festivalEventsCurrentYear) == 0x4784 &&
    offsetof(CityRecord, festivalSquareX) == 0x47a0 &&
    offsetof(CityRecord, festivalSquareY) == 0x47a4 &&
    offsetof(CityRecord, difficulty) == 0x47a8 &&
    offsetof(CityRecord, goldIncomePreviousYear) == 0x47ac &&
    offsetof(CityRecord, goldIncomeCurrentYear) == 0x47b0 &&
    offsetof(CityRecord, raNoTradeMonths) == 0x47b4 &&
    offsetof(CityRecord, godHappyAnkhs) == 0x4816 &&
    offsetof(CityRecord, granaryFoodTotals) == 0x483c &&
    offsetof(CityRecord, storageSpace) == 0x4860 &&
    offsetof(CityRecord, resourcesStored) == 0x48f0 &&
    offsetof(CityRecord, raTradeBonusMonths) == 0x4984 &&
    offsetof(CityRecord, raTradePenaltyMonths) == 0x4986 &&
    offsetof(CityRecord, raTradeMinorPenaltyMonths) == 0x4988 &&
    offsetof(CityRecord, forceRequestResolution) == 0x498c &&
    offsetof(CityRecord, templeGodBonus) == 0x4990 &&
    offsetof(CityRecord, osirisDoubleFarmYield) == 0x4994 &&
    offsetof(CityRecord, osirisFloodDestroysFarms) == 0x4998 &&
    offsetof(CityRecord, mansionPlaced) == 0x499c &&
    offsetof(CityRecord, boatsOut) == 0x49a0 &&
    offsetof(CityRecord, sphinxStageBeforeDelete) == 0x49d4 &&
    offsetof(CityRecord, reservedWaitFlag) == 0x4820 &&
    offsetof(CityRecord, reservedWaitMonths) == 0x4828 &&
    sizeof(CityRecord) == 0x49d8, "native player record layout");

_Static_assert(
    offsetof(CityRecord, roomInHouses) == 0x38 &&
    offsetof(CityRecord, refusedImmigrantsToday) == 0x2728 &&
    offsetof(CityRecord, migrationPercentage) == 0x272c &&
    offsetof(CityRecord, migrationNewcomers) == 0x273c &&
    offsetof(CityRecord, migrationState) == 0x2740 &&
    offsetof(CityRecord, tradeStatus) == 0x2826 &&
    offsetof(CityRecord, tradeAmountHundreds) == 0x286e &&
    offsetof(CityRecord, resourceStockpiled) == 0x2a88 &&
    offsetof(CityRecord, treasuryCopy) == 0x2cbc &&
    offsetof(CityRecord, selectedRating) == 0x4430 &&
    offsetof(CityRecord, festivalGodChoice) == 0x44f0 &&
    offsetof(CityRecord, festivalGrandUnavailable) == 0x4514 &&
    offsetof(CityRecord, festivalWaitA) == 0x4528 &&
    offsetof(CityRecord, festivalWaitB) == 0x452c &&
    offsetof(CityRecord, sentimentLowMoodCause) == 0x4540 &&
    offsetof(CityRecord, foodMonthlyNeed) == 0x45ac &&
    offsetof(CityRecord, enemiesInCity) == 0x4634 &&
    offsetof(CityRecord, kingdomSoldiersPresent) == 0x4644 &&
    offsetof(CityRecord, militaryCounts) == 0x4665 &&
    offsetof(CityRecord, soldiers) == 0x4678 &&
    offsetof(CityRecord, cityStateWord) == 0x471c &&
    offsetof(CityRecord, monumentBuildingIds) == 0x473c &&
    offsetof(CityRecord, specialExpensesCurrentYear) == 0x4758 &&
    offsetof(CityRecord, crimeLevel) == 0x4760 &&
    offsetof(CityRecord, criminals) == 0x4764 &&
    offsetof(CityRecord, adviceAdvisor) == 0x4768 &&
    offsetof(CityRecord, difficultyTableFirst) == 0x479c &&
    offsetof(CityRecord, festivalSquareX) == 0x47a0 &&
    offsetof(CityRecord, festivalSquarePlaced) == 0x4814 &&
    offsetof(CityRecord, resourceScroll) == 0x4834 &&
    offsetof(CityRecord, salary) == 0x2c98 &&
    offsetof(CityRecord, resourceListFilter) == 0x49cc &&
    offsetof(CityRecord, personalSavings) == 0x4450 &&
    offsetof(CityRecord, carriedIncomeCurrentYear) == 0x4458 &&
    offsetof(CityRecord, donationAmount) == 0x445c &&
    offsetof(CityRecord, countdownValue) == 0x44d4 &&
    offsetof(CityRecord, giftChoice) == 0x4558 &&
    offsetof(CityRecord, giftCount) == 0x4560 &&
    offsetof(CityRecord, giftNameIndex) == 0x4568 &&
    offsetof(CityRecord, giftCost) == 0x4574 &&
    offsetof(CityRecord, mansionPlaced) == 0x499c &&
    offsetof(CityRecord, sphinxStage) == 0x433a &&
    offsetof(CityRecord, monthsSinceFestival) == 0x438c &&
    offsetof(CityRecord, festivalCosts) == 0x4504,
    "native player record fields of the advisors");

#pragma once
#include "simulation/FinanceCalendar.h"

typedef struct AdvisorFinanceContext {
    /* City members are cells of the selected 0x49D8 player bank; the
       addresses are those of player 0. */
    const uint32_t *month;                 /* 0x0078D7C0 */
    const uint32_t *employed;              /* 0x00EA4464 */
    const uint32_t *wageRate;             /* 0x00EA4478 */
    const uint32_t *wagesActual;          /* 0x00EA4484 */
    volatile uint32_t *wagesCopy;         /* 0x00EA4488 */
    volatile uint32_t *wagesForecast;     /* 0x00EA5F10 */
    const uint32_t *interestActual;       /* 0x00EA44E4 */
    const uint32_t *salarySource;         /* 0x00EA4510 */
    volatile uint32_t *interestCopy;      /* 0x00EA44EC */
    volatile uint32_t *salaryCopy;        /* 0x00EA4504 */
    const uint16_t *templeCount;          /* 0x00EA5CE8 */
    const int32_t *templeBuilding;        /* 0x00EA5F9C */
    const BuildingTypeRecord *buildings; /* 0x007999D8 */
    const uint32_t *income[4]; /* 0x00EA6020 0x00EA5CC8 0x00EA44BC 0x00EA44D4 */
    const uint32_t *expense[7]; /* 0x00EA5FC8 0x00EA44F4 0x00EA4504 0x00EA44EC 0x00EA44FC 0x00EA4488 0x00EA44DC */
    const uint32_t *incomePrevious;       /* 0x00EA4514 */
    const uint32_t *expensePrevious;      /* 0x00EA451C */
    const uint32_t *projectionBase;       /* 0x00EA452C */
    volatile uint32_t *incomeTotal;       /* 0x00EA4518 */
    volatile uint32_t *expenseTotal;      /* 0x00EA4520 */
    volatile uint32_t *netPrevious;       /* 0x00EA4524 */
    volatile uint32_t *netCurrent;        /* 0x00EA4528 */
    volatile uint32_t *balance;            /* 0x00EA4530 */
    const int32_t *treasury;               /* 0x00EA187C */
    const int32_t *population;             /* 0x00EA1894 */
    volatile uint32_t *tribute;            /* 0x00EA5D50 */
} AdvisorFinanceContext;

/* Native0045A8C0/0045A930/0045A970/0045A990/0045A7B0. Every city
   pointer is the actual same selected49D8 bank. Existing real C kernels
   compute temporary views, followed by ordered publication to live fields. */
void CityFinanceEstimateWages(const AdvisorFinanceContext *);
void CityFinanceEstimateInterest(const AdvisorFinanceContext *);
void CityFinanceEstimateSalary(const AdvisorFinanceContext *);
void CityFinanceCalculateTotals(const AdvisorFinanceContext *);
void CityFinanceCalculateTribute(const AdvisorFinanceContext *);

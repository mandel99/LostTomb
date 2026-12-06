#ifndef PHARAOH_CITY_ADVISOR_FINANCE_H
#define PHARAOH_CITY_ADVISOR_FINANCE_H
#include "pharaoh/simulation/finance_calendar.h"

/* The player cells are those of the current player (0x00EAAC28, record
   stride 0x49D8); the addresses below are player 0's. */
typedef struct PharaohAdvisorFinanceContext {
    const uint32_t *month;                       /* 0x0078D7C0 */
    const uint32_t *employed;                    /* 0x00EA4464 */
    const uint32_t *wage_rate;                   /* 0x00EA4478 */
    const uint32_t *wages_actual;                /* 0x00EA4484 */
    volatile uint32_t *wages_copy;               /* 0x00EA4488 */
    volatile uint32_t *wages_forecast;           /* 0x00EA5F10 */
    const uint32_t *interest_actual;             /* 0x00EA44E4 */
    const uint32_t *salary_source;               /* 0x00EA4510 */
    volatile uint32_t *interest_copy;            /* 0x00EA44EC */
    volatile uint32_t *salary_copy;              /* 0x00EA4504 */
    const uint16_t *temple_count;                /* 0x00EA5CE8 */
    const int32_t *temple_building;              /* 0x00EA5F9C */
    const PharaohBuildingTypeRecord *buildings;  /* 0x007999D8 */
    /* Income: 0x00EA6020 0x00EA5CC8 0x00EA44BC 0x00EA44D4 */
    const uint32_t *income[4];
    /* Expense: 0x00EA5FC8 0x00EA44F4 0x00EA4504 0x00EA44EC 0x00EA44FC
       0x00EA4488 0x00EA44DC */
    const uint32_t *expense[7];
    const uint32_t *income_previous;             /* 0x00EA4514 */
    const uint32_t *expense_previous;            /* 0x00EA451C */
    const uint32_t *projection_base;             /* 0x00EA452C */
    volatile uint32_t *income_total;             /* 0x00EA4518 */
    volatile uint32_t *expense_total;            /* 0x00EA4520 */
    volatile uint32_t *net_previous;             /* 0x00EA4524 */
    volatile uint32_t *net_current;              /* 0x00EA4528 */
    volatile uint32_t *balance;                  /* 0x00EA4530 */
    const int32_t *treasury;                     /* 0x00EA187C */
    const int32_t *population;                   /* 0x00EA1894 */
    volatile uint32_t *tribute;                  /* 0x00EA5D50 */
} PharaohAdvisorFinanceContext;

/* Native0045A8C0/0045A930/0045A970/0045A990/0045A7B0. Every city
   pointer is the actual same selected49D8 bank. Existing real C kernels
   compute temporary views, followed by ordered publication to live fields. */
void pharaoh_city_finance_estimate_wages(const PharaohAdvisorFinanceContext *);
void pharaoh_city_finance_estimate_interest(const PharaohAdvisorFinanceContext *);
void pharaoh_city_finance_estimate_salary(const PharaohAdvisorFinanceContext *);
void pharaoh_city_finance_calculate_totals(const PharaohAdvisorFinanceContext *);
void pharaoh_city_finance_calculate_tribute(const PharaohAdvisorFinanceContext *);
#endif

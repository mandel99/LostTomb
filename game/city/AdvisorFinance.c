#include "city/AdvisorFinance.h"

static int32_t SignedBits(uint32_t bits)
{
    return bits<=INT32_MAX?(int32_t)bits:
        (int32_t)((int64_t)bits-INT64_C(0x100000000));
}

void CityFinanceEstimateWages(const AdvisorFinanceContext *c)
{
    const uint32_t month=*c->month;
    FinanceLedger view;
    view.wageRate=*c->wageRate;
    view.workerCount=*c->employed;
    view.wagesCurrentYear=*c->wagesActual;
    uint32_t forecast;
    FinanceEstimateWages(&view,month,&forecast);
    *c->wagesCopy=view.wagesPreviousYear;
    *c->wagesForecast=forecast;
}

void CityFinanceEstimateInterest(const AdvisorFinanceContext *c)
{
    const uint16_t count=*c->templeCount;
    const int32_t building=count!=0?*c->templeBuilding:0;
    FinanceLedger view;
    view.interestCurrentYear=*c->interestActual;
    /* The actual group query is pure, so this selected bank is stable. */
    FinanceEstimateInterest(&view,c->buildings,count,building);
    *c->interestCopy=view.interestPreviousYear;
}

void CityFinanceEstimateSalary(const AdvisorFinanceContext *c)
{
    FinanceLedger view;
    view.salaryTotal=*c->salarySource;
    FinanceEstimateSalary(&view);
    *c->salaryCopy=view.salaryCurrentYear;
}

void CityFinanceCalculateTotals(const AdvisorFinanceContext *c)
{
    FinanceTotals view;
    for(int32_t i=0;i<4;++i) view.incomeComponents[i]=*c->income[i];
    for(int32_t i=0;i<7;++i) view.expenseComponents[i]=*c->expense[i];
    view.incomePreviousYear=*c->incomePrevious;
    view.expensePreviousYear=*c->expensePrevious;
    view.projectionBase=*c->projectionBase;
    FinanceCalculateTotals(&view);
    *c->incomeTotal=view.incomeCurrentYear;
    *c->expenseTotal=view.expenseCurrentYear;
    *c->netPrevious=view.netPreviousYear;
    *c->netCurrent=view.netCurrentYear;
    *c->balance=view.projectedBalance;
}

void CityFinanceCalculateTribute(const AdvisorFinanceContext *c)
{
    const int32_t treasury=*c->treasury;
    if(treasury<=0){
        /* These unused arguments are not read by this native branch. */
        FinanceCalculateTribute(treasury,0,0,c->tribute);
        return;
    }
    const int32_t net=SignedBits(*c->netCurrent);
    const int32_t population=*c->population;
    FinanceCalculateTribute(treasury,population,net,c->tribute);
}

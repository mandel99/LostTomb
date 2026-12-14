#include "simulation/FarmInitialization.h"

void FarmMaxProgressInitialize(int32_t *maximum)
{
    *maximum=2000;
}

void FarmMaxProgressConstruct(int32_t *maximum)
{
    FarmMaxProgressInitialize(maximum);
}

#pragma once
#include "ui/WindowDrawOperations.h"
#include "monuments/Stages.h"
typedef struct ScenarioMonumentButton { int16_t rect[4]; uint8_t other[20]; } ScenarioMonumentButton;
typedef struct ScenarioMonumentLive {
    const WindowDrawOperations *draw;
    const volatile int32_t *originX; /* 0x00E38DA8 */
    const volatile int32_t *originY; /* 0x00E38DA4 */
    const volatile int32_t *focus; /* 0x007056C8 */
    const volatile int32_t *normalFont; /* 0x00F56F8C */
    const volatile int32_t *titleFont; /* 0x00F56FB4 */
    const volatile int32_t *resourceImage; /* 0x00F571FC */
    const volatile uint32_t *phase; /* 0x00784CBC */
    const volatile int32_t *scenarioMode; /* 0x00D3B198 */
    int16_t *slots; /* 0x00784DE0, 3 */
    const MonumentMenuOption *options; /* 0x005D19C8, stride 16 */
    int32_t *resourceGoals; /* 0x00784DE8, 36 */
    volatile uint8_t *ratingEnabled; /* 0x00784C3E */
    volatile int32_t *ratingGoal; /* 0x00784C2C */
    const ScenarioMonumentButton *buttons; /* 0x005C6F08, 18 entries */
    const ScenarioMonumentButton *phaseButton; /* 0x005C7100 */
    const char *ratingSuffix; /* 0x007027D4 */
    const char *resourceSuffix; /* 0x0057C048 */
    void *user;
    uint8_t (*validOption)(void *,int32_t); /* 0x0040C8B0 */
    uint8_t (*resourceAllowed)(void *,int32_t); /* 0x00442870 */
    double (*rating)(void *,int32_t); /* 0x004F78A0, ST(0); truncated like 56133C */
    void (*numberCentered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
} ScenarioMonumentLive;
void ScenarioMonumentDrawLive(const ScenarioMonumentLive *c); /* 005374A0 */

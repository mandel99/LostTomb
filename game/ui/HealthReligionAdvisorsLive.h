#pragma once
#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"
#include "ui/GenericButtonInput.h"
typedef struct HealthReligionAdvisorLive {
    const WindowDrawOperations *draw;
    WindowGlobals g;
    const volatile int32_t *imageBase; /* 0x00F5681C */
    const volatile int32_t *serviceCounts; /* 0x0070573C */
    const volatile int32_t *coverage; /* 0x0078D5F0 */
    const volatile uint32_t *currentPlayer; /* 0x00EAAC28 */
    const CityRecord *players; /* 0x00EA1870 */
    volatile int32_t *textHeight; /* 0x00E20774 */
    const char *suffix; /* 0x0057C048 */
    void *user;
    void (*numberCentered)(void *,int32_t,char,const char *,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCE90 */
    void (*multiline)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t,int32_t,int32_t); /* 0x004D6160 */
    const int16_t *godEnabled; /* 0x007848E2, 5 */
    const int16_t *templeEnabled; /* 0x00784DB0, 5 (7848E2+0x4ce) */
    const GenericButton *godButtons; /* 0x005C59E8 */
    const int32_t *buildingCounts; /* 0x00705AF0 */
    volatile int32_t *religionMode; /* 0x00EADD44 */
    const volatile int32_t *wrathBoltImage,*happyAnkhImage; /* 0x00F56794, 0x00F56464 */
    void (*selectAngriest)(void *); /* 0x004E9F50 */
    void (*religionFooter)(void *); /* 0x00528F10 */
} HealthReligionAdvisorLive;
void AdvisorHealthDrawLive(const HealthReligionAdvisorLive *c); /* 00527BF0 */
void AdvisorReligionDrawLive(const HealthReligionAdvisorLive *c); /* 005298E0 */

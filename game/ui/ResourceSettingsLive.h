#pragma once
#include "ui/WindowDrawOperations.h"
#include "scenario/PlayerRecord.h"
typedef struct ResourceSettingsLive {
    WindowGlobals g;
    const WindowDrawOperations *draw;
    CityRecord *players; /* 0x00EA1870 */
    const int32_t *currentPlayer; /* 0x00EAAC28 */
    const int32_t *resource; /* 0x0060598C */
    const int32_t *resourceImageBase; /* 0x00F571FC */
    const int32_t *industryTotal; /* 0x0078D6DC */
    const int32_t *industryActive; /* 0x0078D64C */
    const int32_t *tradeFocus; /* 0x007056C4 */
    const int32_t *stockpileFocus; /* 0x007056C0 */
    const char *numberSuffix; /* 0x0057C048 */
    void *user;
    uint32_t (*canImport)(void *,int32_t); /* 0x00443950 */
    uint32_t (*potentialImport)(void *,int32_t); /* 0x004439C0 */
    uint32_t (*canExport)(void *,int32_t); /* 0x00443B20 */
    uint32_t (*potentialExport)(void *,int32_t); /* 0x00443A20 */
    uint32_t (*canProduce)(void *,int32_t); /* 0x00443B90 */
    void (*amount)(void *,int32_t,int32_t,int32_t,int32_t,int32_t,int32_t,uint16_t); /* 0x004CCC30 */
} ResourceSettingsLive;
void ResourceSettingsDrawLive(const ResourceSettingsLive *); /* 0055AD30 */

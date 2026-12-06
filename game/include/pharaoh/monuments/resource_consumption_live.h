#ifndef PHARAOH_MONUMENTS_RESOURCE_CONSUMPTION_LIVE_H
#define PHARAOH_MONUMENTS_RESOURCE_CONSUMPTION_LIVE_H
#include "pharaoh/commerce/trader_records.h"
#include "pharaoh/monuments/image_updates.h"
typedef struct PharaohMonumentResourceConsumeContext {
    int32_t *amounts; /* 0x00784E78, 36 slots */
    const int32_t *required; /* 0x00784DE8 */
    const PharaohTradePrice *prices; /* 0x005D2C48 */
    const PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const volatile int32_t *highest_building_id; /* 0x0078D790 */
    PharaohMonumentImageContext *tomb_e5; /* receiver 0x006F9320 */
    PharaohMonumentImageContext *tomb_ea; /* receiver 0x006F5648 */
    PharaohMonumentImageContext *tomb_eb; /* receiver 0x006DE9E0 */
    PharaohMonumentImageContext *tomb_ec; /* receiver 0x006E9188 */
} PharaohMonumentResourceConsumeContext;
void pharaoh_monument_consume_most_valuable_resource(const PharaohMonumentResourceConsumeContext *c); /* 0x00492FC0 */
/* 0x004E5AE0: meaning of this type-dependent numeric query is not established. */
int64_t pharaoh_building_type_scaled_value(const PharaohBuildingTypeRecord *buildings, int32_t building_id);
#endif

#ifndef PHARAOH_FINANCE_ADVISOR_LIVE_H
#define PHARAOH_FINANCE_ADVISOR_LIVE_H
#include "pharaoh/ui/window_draw_operations.h"
/* Player record stride and fields are from the native 0052A250 routine.
 * Unknown accounting field names deliberately remain offset-labelled. */
typedef struct PharaohFinancePlayerRecord {
    uint8_t bytes[0x49d8];
} PharaohFinancePlayerRecord;
typedef struct PharaohFinanceAdvisorLive {
    PharaohWindowGlobals g;
    const PharaohWindowDrawOperations *draw;
    const PharaohFinancePlayerRecord *players;
    const int32_t *current_player, *tax_rate, *advisor_image_base;
    const char *suffix_5e03fc, *suffix_5f89d8, *suffix_57c048;
    void *user_data;
    int32_t (*building_group_index)(void *, int32_t); /* 004C5120 */
    void (*amount)(void *, int32_t group, int32_t entry, int32_t value,
                   int32_t x, int32_t y, int32_t font, uint16_t color); /* 004CCC30 */
    void (*separator)(void *, int32_t x, int32_t y, int32_t width); /* 00536BA0 */
} PharaohFinanceAdvisorLive;
void pharaoh_finance_advisor_draw_live(PharaohFinanceAdvisorLive *c);
#endif

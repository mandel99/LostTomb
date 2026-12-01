#ifndef PHARAOH_AMBIENT_SELECT_LIVE_H
#define PHARAOH_AMBIENT_SELECT_LIVE_H
#include "pharaoh/runtime/digital_sound_stream.h"
typedef struct PharaohAmbientSelectContext {
    const int32_t *enabled,*scores,*total,*population,*monument_value;
    const uint8_t *active;
    int32_t *current;
    PharaohDigitalSoundDeviceState *sound;
    const PharaohDigitalSoundStreamCloseOperations *ops;
    void *user;
    void (*fade_up)(void *,uint32_t);
    /* Preserve native x87 status if needed; both branch destinations play the same file. */
    void (*industrial_compare)(void *,int32_t,int32_t);
} PharaohAmbientSelectContext;
void pharaoh_ambient_select_live(PharaohAmbientSelectContext *c);
#endif

#ifndef PHARAOH_RENDERING_MONUMENT_SPOT_ANIMATION_H
#define PHARAOH_RENDERING_MONUMENT_SPOT_ANIMATION_H

#include <stdint.h>

#include "pharaoh/assets/sprite_libraries.h"
#include "pharaoh/building/type_queries.h"
#include "pharaoh/core/crt_random.h"
#include "pharaoh/walker/record_queries.h"

enum { PHARAOH_MONUMENT_ANIMATION_VIEWS = 4,
    PHARAOH_MONUMENT_ANIMATION_SCRIPT_COUNT = 253 };

typedef struct PharaohMonumentAnimPosition {
    int32_t x;
    int32_t y;
} PharaohMonumentAnimPosition;

typedef struct PharaohMonumentAnimImages {
    int32_t image_group;
    int32_t image_offset;
    int32_t frames;
    int32_t frame_step;
} PharaohMonumentAnimImages;

typedef struct PharaohMonumentAnimSequence {
    int32_t position_from;
    int32_t position_to;
    int32_t images;
    int32_t last_frame;
    int32_t image_add[PHARAOH_MONUMENT_ANIMATION_VIEWS];
    int32_t image_add_reverse[PHARAOH_MONUMENT_ANIMATION_VIEWS];
} PharaohMonumentAnimSequence;

typedef struct PharaohMonumentAnimTransition {
    int32_t sequence;
    uint8_t reverse;
    uint8_t reserved[3];
} PharaohMonumentAnimTransition;

typedef struct PharaohMonumentAnimScript {
    const PharaohMonumentAnimPosition *positions;
    int32_t position_count;
    const PharaohMonumentAnimImages *images;
    int32_t image_count;
    const PharaohMonumentAnimSequence *sequences;
    int32_t sequence_count;
    const void *transitions;
    int32_t transition_count;
    int32_t x_offset;
    int32_t y_offset;
} PharaohMonumentAnimScript;

typedef struct PharaohMonumentSpotAnimation {
    int32_t script;
    int32_t sequence;
    int32_t frame;
    int32_t work_remaining;
    int16_t mode;
    int16_t walker_id;
    uint8_t walker_action;
    uint8_t reverse;
    uint8_t reserved[2];
} PharaohMonumentSpotAnimation;

typedef struct PharaohMonumentWorkSpotBinding {
    uint8_t reserved_00[8];
    PharaohMonumentSpotAnimation *spot;
    int32_t initial_work_remaining;
} PharaohMonumentWorkSpotBinding;

typedef struct PharaohMonumentWorkSpotGroup {
    const PharaohMonumentWorkSpotBinding *bindings;
    const PharaohMonumentWorkSpotBinding *initial_work_override;
} PharaohMonumentWorkSpotGroup;

/* 0x0041F910/0x0041FAD0 bound the script index by the built-in count 253,
   read each group's first image (+4, stride 8) and each image record's
   sprite offsets (+0x22/+0x24, stride 0x40) from the main sprite object. */
typedef struct PharaohMonumentSpotDrawContext {
    const PharaohMonumentAnimScript *scripts; /* 0x005BE9B8 */
    const PharaohSpriteGroupRecord *groups;   /* 0x00F55BB0 */
    const PharaohSpriteImageRecord *images;   /* 0x010D69F8 */
    int32_t image_record_count;               /* 0x0126517C */
    int32_t map_orientation;                  /* 0x00BCA2E0 */
} PharaohMonumentSpotDrawContext;

typedef struct PharaohMonumentAnimationRegistry {
    const PharaohMonumentWorkSpotBinding *sphinx;        /* 0x005C2748 */
    const PharaohMonumentWorkSpotBinding *sun_temple;    /* 0x00596080 */
    const PharaohMonumentWorkSpotBinding *library;       /* 0x0059EDE8 */
    const PharaohMonumentWorkSpotBinding *abu_simbel;    /* 0x005A8140 */
    const PharaohMonumentWorkSpotBinding *caesareum;     /* 0x005AD210 */
    const PharaohMonumentWorkSpotBinding *lighthouse;    /* 0x005B0058 */
    PharaohMonumentWorkSpotGroup *royal_tomb;
    const PharaohMonumentWorkSpotBinding *small_obelisk; /* 0x00586B08 */
    const PharaohMonumentWorkSpotBinding *large_obelisk; /* 0x0058FE48 */
    /* 0x004E5A80 reads the obelisk's type WORD from the building pool on
       every spot iteration; the first unfinished obelisk is 0x004E59C0. */
    const PharaohBuildingTypeRecord *buildings;          /* 0x007999D8 */
    int32_t (*find_incomplete_obelisk)(void *);          /* 0x004E59C0 */
    void *find_user;
} PharaohMonumentAnimationRegistry;

void pharaoh_monument_spot_get_draw_info(
    const PharaohMonumentSpotDrawContext *context,
    const PharaohMonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image);
void pharaoh_monument_spot_get_draw_info_for_direction(
    const PharaohMonumentSpotDrawContext *context,
    const PharaohMonumentSpotAnimation *spot,
    int32_t *x, int32_t *y, int32_t *image, int32_t direction);
void pharaoh_monument_spot_start(
    PharaohMonumentSpotAnimation *spot, int16_t mode,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_sphinx_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_sun_temple_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_library_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_abu_simbel_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_caesareum_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_lighthouse_reset_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_royal_tomb_reset_work_spots(
    const PharaohMonumentWorkSpotGroup groups[25],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);
void pharaoh_obelisk_reset_work_spots(int16_t building_type,
    const PharaohMonumentWorkSpotBinding small_bindings[10],
    const PharaohMonumentWorkSpotBinding large_bindings[18],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    PharaohCrtRandom *random);

void pharaoh_monument_spot_animate(PharaohMonumentSpotAnimation *spot,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_sphinx_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_sun_temple_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_library_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_abu_simbel_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_caesareum_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_lighthouse_animate_work_spots(const PharaohMonumentWorkSpotBinding *bindings,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_royal_tomb_animate_work_spots(
    PharaohMonumentWorkSpotGroup groups[25],
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_obelisk_animate_work_spots(
    const PharaohMonumentAnimationRegistry *registry,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);
void pharaoh_monument_animate_all(
    const PharaohMonumentAnimationRegistry *registry,
    const PharaohMonumentAnimScript *scripts, int32_t script_count,
    const PharaohWalkerQueryRecord *walkers, PharaohCrtRandom *random);

#endif

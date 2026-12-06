#ifndef PHARAOH_WALKER_ANIMAL_CHOICES_H
#define PHARAOH_WALKER_ANIMAL_CHOICES_H
#include "pharaoh/map/animal_routing.h"
#include "pharaoh/runtime/random_generator.h"
#include "pharaoh/walker/record_queries.h"
typedef struct PharaohAnimalCandidateContext {
    const PharaohAnimalRoutingContext *routing;
    const int32_t (*offsets)[2]; /* 0x005CDB78, 16 pairs */
    const int16_t *occupied; /* 0x00B350DC */
    const uint8_t *climate; /* 0x00784CB0 */
    const int16_t *predator_kind; /* 0x00784B94, signed native index */
    const uint8_t *prey_table; /* 0x005E4C3C */
    const uint8_t *predator_table; /* 0x005E4CCC */
} PharaohAnimalCandidateContext;
int32_t pharaoh_animal_find_candidate(const PharaohAnimalCandidateContext *,int32_t,int32_t,int32_t,int32_t,int32_t,int8_t); /* 0x004EAB10 */
typedef struct PharaohAnimalActionContext {
    const PharaohWalkerQueryRecord *walkers; /* native cityWalkers */
    const PharaohRandomGeneratorContext *random;
    const int32_t *actions; /* 0x005E4E70, four words */
    void (*set_action)(int32_t,int32_t); /* 0x004EC4A0 */
} PharaohAnimalActionContext;
void pharaoh_animal_choose_action(const PharaohAnimalActionContext *,int32_t); /* 0x004EC7C0 */
#endif

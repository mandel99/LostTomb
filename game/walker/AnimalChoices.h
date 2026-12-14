#pragma once
#include "map/AnimalRouting.h"
#include "runtime/RandomGenerator.h"
#include "walker/RecordQueries.h"
typedef struct AnimalCandidateContext {
    const AnimalRoutingContext *routing;
    const int32_t (*offsets)[2]; /* 0x005CDB78, 16 pairs */
    const int16_t *occupied; /* 0x00B350DC */
    const uint8_t *climate; /* 0x00784CB0 */
    const int16_t *predatorKind; /* 0x00784B94, signed native index */
    const uint8_t *preyTable; /* 0x005E4C3C */
    const uint8_t *predatorTable; /* 0x005E4CCC */
} AnimalCandidateContext;
int32_t AnimalFindCandidate(const AnimalCandidateContext *,int32_t,int32_t,int32_t,int32_t,int32_t,int8_t); /* 0x004EAB10 */
typedef struct AnimalActionContext {
    const WalkerQueryRecord *walkers; /* native cityWalkers */
    const RandomGeneratorContext *random;
    const int32_t *actions; /* 0x005E4E70, four words */
    void (*setAction)(int32_t,int32_t); /* 0x004EC4A0 */
} AnimalActionContext;
void AnimalChooseAction(const AnimalActionContext *,int32_t); /* 0x004EC7C0 */

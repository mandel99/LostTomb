#pragma once

#include <stdint.h>

typedef struct CrtRandom {
    uint32_t seed;
} CrtRandom;

/* Complete C translations of Pharaoh.exe 0x0056233E and 0x00562348. */
void CrtRandomSeed(CrtRandom *random, uint32_t seed);
uint32_t CrtRandomNext(CrtRandom *random);

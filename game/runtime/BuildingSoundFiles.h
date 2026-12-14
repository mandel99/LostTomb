#pragma once

#include "runtime/SoundFileIdLoad.h"

enum { BuildingSoundBankCount=237 };
typedef struct BuildingSoundBank {
    uint32_t effects[3],roam,effectCount;
} BuildingSoundBank;

typedef struct BuildingSoundFileContext {
    BuildingSoundBank *banks; /* 0x00F54670, 20-byte rows */
    const SoundFileIdLoadContext *loader;
} BuildingSoundFileContext;

/* Whole Native539CF0/539D60. Returns are discarded by the observed loader
 * chain. The real539C60 provider owns file IDs and exact filename fallback. */
void BuildingSoundBindFile(const BuildingSoundFileContext *,
    int32_t bank,const char *filename,int32_t mode);
void BuildingSoundFilesInitialize(const BuildingSoundFileContext *);

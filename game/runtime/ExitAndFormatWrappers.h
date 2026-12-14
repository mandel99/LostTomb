#pragma once
#include <stdint.h>
#include <stddef.h>
#include "runtime/CrtRuntimeLeaves.h"
#include "runtime/CrtStartupLeaves.h"

typedef struct ExitRegistrationBindings {
    CrtExitRegistry *registry;
    uintptr_t floodDestructor; /* 0x004BD2A0 */
    uintptr_t objectDestructorA; /* 0x004CDFA0 */
    uintptr_t objectDestructorB; /* 0x004CDFE0 */
    uintptr_t routingDestructor; /* 0x005165A0 */
    uintptr_t spriteDestructor; /* 0x0053DA80 */
} ExitRegistrationBindings;
typedef struct CrtFatalBindings {
    const int32_t *mode; /* 0x01266408 */
    const int32_t *bannerEnabled; /* 0x0060496C */
    CrtInitializer *bannerCallback; /* 0x012666A0 */
    void (*message)(int32_t); /* 0x00567E05 */
    void (*exitImport)(uint32_t); /* 0x0056470F (_exit, called through _aexit_rtn) */
    void (*exitProcess)(uint32_t); /* IAT 0x0056F0A0 */
    void (*signalRaise)(int32_t); /* 0x00569C9A */
    void (*exitCore)(uint32_t,int32_t,int32_t); /* 0x0056470F */
} CrtFatalBindings;
typedef struct CrtInitializerBindings {
    CrtInitializer *optionalInit; /* 0x00604940 */
    CrtInitializer *cBegin; /* 0x00576080 */
    CrtInitializer *cEnd; /* 0x00576094 */
    CrtInitializer *cppBegin; /* 0x00576000 */
    CrtInitializer *cppEnd; /* 0x0057607C */
} CrtInitializerBindings;
typedef struct CrtFormatReuseBindings {
    uint8_t *reuse; /* 0x01266424 */
    char *(*fixed)(const double *,char *,int32_t); /* 0x00564367 */
    char *(*scientific)(const double *,char *,int32_t,int32_t); /* 0x00564263 */
} CrtFormatReuseBindings;
typedef struct CrtFloatConversionBindings {
    const int32_t *doubleFormat; /* 0x00605300 */
    const int32_t *floatFormat; /* 0x00605318 */
    uint32_t (*convert)(const uint16_t *,uint32_t *,const int32_t *); /* 0x00568B1F */
} CrtFloatConversionBindings;
typedef struct CrtCharacterBindings {
    const int32_t *localeWidth; /* 0x00604E64 */
    const uint16_t *const *characterTable; /* 0x00604C58 */
    uint32_t (*classify)(int32_t,int32_t); /* 0x00565F66 */
} CrtCharacterBindings;
typedef struct CrtCodepageInitBindings {
    int32_t *initialized; /* 0x01266A84 */
    int32_t (*setCodepage)(int32_t); /* 0x00569831 */
} CrtCodepageInitBindings;

/* 0x004BD290 */
int32_t StaticRegisterFloodDestructor(const ExitRegistrationBindings *c);
/* 0x004CDF90 */
int32_t StaticRegisterObjectADestructor(const ExitRegistrationBindings *c);
/* 0x004CDFD0 */
int32_t StaticRegisterObjectBDestructor(const ExitRegistrationBindings *c);
/* 0x00516590 */
int32_t StaticRegisterRoutingDestructor(const ExitRegistrationBindings *c);
/* 0x0053DA70 */
int32_t StaticRegisterSpriteDestructor(const ExitRegistrationBindings *c);
/* 0x00567DCC */
void CrtEmitRuntimeBanner(const CrtFatalBindings *c);
/* 0x005630E0 */
void CrtFatalMessage(const CrtFatalBindings *c,int32_t message);
/* 0x00563105 */
void CrtFatalProcess(const CrtFatalBindings *c,int32_t message);
/* 0x00568EA2 */
void CrtFatalErrorTwo(const CrtFatalBindings *c);
/* 0x005686F4 */
void CrtAbortRuntime(const CrtFatalBindings *c);
/* 0x005646ED */
void CrtExitNormal(const CrtFatalBindings *c,uint32_t code);
/* 0x005646FE */
void CrtExitImmediate(const CrtFatalBindings *c,uint32_t code);
/* 0x005646C0 */
void CrtRunInitializers(const CrtInitializerBindings *c);
/* 0x00564507 */
char *CrtFormatReuseFixed(const CrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision);
/* 0x005644E0 */
char *CrtFormatReuseScientific(const CrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision,int32_t capitals);
/* 0x00568C8B */
uint32_t CrtConvertExtendedToDouble(const CrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out);
/* 0x00568CA1 */
uint32_t CrtConvertExtendedToFloat(const CrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out);
/* 0x00569BF5 */
void CrtInitializeCodepageOnce(const CrtCodepageInitBindings *c);
/* 0x00561D89 */
uint32_t CrtCharacterMaskFour(const CrtCharacterBindings *c,int32_t ch);
/* The shared low-level open: path, flags, sharing mode, permission. */
typedef uint32_t (*CrtOpenShared)(const char *path,uint32_t flags,uint32_t sharing,uint32_t mode);
/* 0x00568EAB */
uint32_t CrtOpenDefaultSharing(CrtOpenShared openShared,const char *path,uint32_t flags,uint32_t mode);

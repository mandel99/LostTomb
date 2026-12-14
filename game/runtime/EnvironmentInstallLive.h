#pragma once
#include "runtime/EnvironmentAndDescriptors.h"
typedef struct EnvironmentInstallContext {
    char ***narrow;
    char **const *initialNarrow;
    uint16_t ***wide;
    const CrtEnvironmentBindings *conversion;
    void *user;
    char **(*clone)(void *,char **);
    int32_t (*find)(void *,const char *,uint32_t);
    void *(*alloc)(void *,size_t);
    void *(*resize)(void *,void *,size_t);
    void (*release)(void *,void *);
    int32_t (*setOsEnvironment)(void *,const char *,const char *);
} EnvironmentInstallContext;
int32_t CrtInstallEnvironmentLive(EnvironmentInstallContext *c,char *entry,int32_t mode);

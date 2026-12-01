#ifndef PHARAOH_ENVIRONMENT_INSTALL_LIVE_H
#define PHARAOH_ENVIRONMENT_INSTALL_LIVE_H
#include "pharaoh/runtime/environment_and_descriptors.h"
typedef struct PharaohEnvironmentInstallContext {
    char ***narrow;
    char **const *initial_narrow;
    uint16_t ***wide;
    const PharaohCrtEnvironmentBindings *conversion;
    void *user;
    char **(*clone)(void *,char **);
    int32_t (*find)(void *,const char *,uint32_t);
    void *(*alloc)(void *,size_t);
    void *(*resize)(void *,void *,size_t);
    void (*release)(void *,void *);
    int32_t (*set_os_environment)(void *,const char *,const char *);
} PharaohEnvironmentInstallContext;
int32_t pharaoh_crt_install_environment_live(PharaohEnvironmentInstallContext *c,char *entry,int32_t mode);
#endif

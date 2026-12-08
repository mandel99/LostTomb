#ifndef PHARAOH_LOWIO_OPEN_LIVE_H
#define PHARAOH_LOWIO_OPEN_LIVE_H
#include "pharaoh/runtime/crt_lowio.h"
#include "pharaoh/runtime/crt_error_translation.h"
typedef struct PharaohLowioOpenLive {
    PharaohCrtLowioState *lowio;
    PharaohCrtErrorState *errors;
    const uint32_t *default_mode; /* 1266708 */
    const uint32_t *creation_mask; /* 1266438 */
    void *user;
    uint32_t (*allocate_descriptor)(void *); /* 0x00566840 */
    uint32_t (*create_file)(void *,const char *,uint32_t,uint32_t,int32_t,uint32_t,uint32_t); /* CreateFileA, security descriptor NULL, nLength=12, template NULL */
    uint32_t (*file_type)(void *,uint32_t); /* GetFileType */
    void (*close_handle)(void *,uint32_t); /* CloseHandle */
    uint32_t (*last_error)(void *); /* GetLastError */
    int32_t (*read_bytes)(void *,uint32_t,void *,uint32_t); /* 0x005660ED */
    int32_t (*truncate_at)(void *,uint32_t,uint32_t); /* 0x0056A711 */
} PharaohLowioOpenLive;
uint32_t pharaoh_crt_open_shared_live(const PharaohLowioOpenLive *,const char *,uint32_t,uint32_t,uint32_t); /* 00568EC2 */
#endif

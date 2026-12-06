#include "pharaoh/runtime/crt_getcwd_live.h"
#include "pharaoh/core/memory_strings.h"
char *pharaoh_crt_get_drive_directory(const PharaohCrtGetcwdContext *c,uint32_t drive,char *destination,int32_t capacity)
{
    char path[260];
    uint32_t length;
    if (drive == 0) {
        length = c->current_directory(c->user_data,260,path);
    } else {
        if (pharaoh_crt_drive_is_valid(drive,c->drive_type,c->user_data) == 0) {
            *c->dos_error = 15;
            *c->errno_value = 13;
            return 0;
        }
        char spec[4] = {(char)(uint8_t)(drive+0x40u),':','.',0};
        char *file_part;
        length = c->full_path(c->user_data,spec,260,path,&file_part);
    }
    if (!length || ++length > 260) return 0;
    if (!destination) {
        const uint32_t allocation = (int32_t)length > capacity ? length : (uint32_t)capacity;
        destination = pharaoh_crt_malloc(c->heap,allocation);
        if (!destination) {
            *c->errno_value = 12;
            return 0;
        }
    } else if ((int32_t)length > capacity) {
        *c->errno_value = 34;
        return 0;
    }
    return pharaoh_string_copy(destination,path);
}

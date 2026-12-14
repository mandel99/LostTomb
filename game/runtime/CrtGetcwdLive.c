#include "runtime/CrtGetcwdLive.h"
#include "core/MemoryStrings.h"
char *CrtGetDriveDirectory(const CrtGetcwdContext *c,uint32_t drive,char *destination,int32_t capacity)
{
    char path[260];
    uint32_t length;
    if (drive == 0) {
        length = c->currentDirectory(c->userData,260,path);
    } else {
        if (CrtDriveIsValid(drive,c->driveType,c->userData) == 0) {
            *c->dosError = 15;
            *c->errnoValue = 13;
            return 0;
        }
        char spec[4] = {(char)(uint8_t)(drive+0x40u),':','.',0};
        char *filePart;
        length = c->fullPath(c->userData,spec,260,path,&filePart);
    }
    if (!length || ++length > 260) return 0;
    if (!destination) {
        const uint32_t allocation = (int32_t)length > capacity ? length : (uint32_t)capacity;
        destination = CrtMalloc(c->heap,allocation);
        if (!destination) {
            *c->errnoValue = 12;
            return 0;
        }
    } else if ((int32_t)length > capacity) {
        *c->errnoValue = 34;
        return 0;
    }
    return StringCopy(destination,path);
}

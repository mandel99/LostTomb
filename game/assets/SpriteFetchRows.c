#include "assets/SpriteFetchRows.h"
#include "assets/SpritePixelConversion.h"
#include "runtime/FileExtensionOperations.h"
#include <string.h>

static int32_t OpenPrimaryOrMedia(const FileReadPartContext *f,
    const char *path)
{
    const FileSizeOperations *const ops=f->files->operations;
    int32_t handle=ops->openFile(f->files->userData,path,0x8000);
    if(handle!=-1)return handle;
    char *const media=f->mediaPrefixedPath;
    media[0]=f->mediaRoot->mediaDriveLetter;
    media[3]='\0';
    memcpy(media+3,path,strlen(path)+1);
    handle=ops->openFile(f->files->userData,media,0x8000);
    int32_t retry=1;
    while(handle==-1 && retry==1) {
        retry=FileLoadRetryPrompt(f->retryTextSelection);
        handle=ops->openFile(f->files->userData,media,0x8000);
    }
    return handle;
}

static void ReadRows(const FileReadPartContext *f,int32_t handle,
    uint8_t **destination,int32_t rowBytes,int32_t rows,int32_t offset,
    int32_t strideDelta,int32_t *total)
{
    if(f->operations->seekFile(f->userData,handle,offset,0)!=-1) {
        while(rows>0) {
            const int32_t got=f->operations->readFile(f->userData,handle,
                *destination,(uint32_t)rowBytes);
            *total=(int32_t)((uint32_t)*total+(uint32_t)got);
            (void)f->operations->seekFile(f->userData,handle,strideDelta,1);
            *destination+=rowBytes;
            --rows;
        }
    }
    (void)f->files->operations->closeFile(f->files->userData,handle);
}

/* Complete typed reuse of Unit02530's file algorithm. Native53F7E9..53F81E
 * captures EBP=2*WORDwidth-rowBytes
 * before any file callback, and passes it to both relative seek loops. */
int32_t SpriteFetchRows(const SpriteFetchRowsContext *c,
    const char *name,uint8_t *destination,int32_t rowBytes,
    int32_t rows,int32_t fileOffset)
{
    const FileReadPartContext *const f=c->files;
    const int32_t strideDelta=(int32_t)((uint32_t)(int32_t)c->sourceWidth*2u-
        (uint32_t)rowBytes);
    char path[260]={0};
    memcpy(path,"data\\",6);
    memcpy(path+5,name,strlen(name)+1);
    FileChangeExtension(f->mediaRoot->pathState,path,"555");
    int32_t total=0;
    int32_t handle=OpenPrimaryOrMedia(f,path);
    if(handle!=-1)ReadRows(f,handle,&destination,rowBytes,rows,fileOffset,
        strideDelta,&total);
    if(total<1) {
        (void)FileChangeToMediaRoot(f->mediaRoot,path);
        handle=f->files->operations->openFile(f->files->userData,path,0x8000);
        /* Possible original bug: after an unsuccessful row read, the second
         * attempt retains the advanced destination instead of restoring it. */
        if(handle!=-1)ReadRows(f,handle,&destination,rowBytes,rows,fileOffset,
            strideDelta,&total);
        FileDirectoryReset(f->directoryReset);
        if(total==0)return 0;
    }
    SpriteConvertRaw555To565(*c->pixelMode,*c->cachePixels,total);
    return total;
}

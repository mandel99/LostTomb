#include "runtime/StreamAndTextLeaves.h"
#include <string.h>



/* 0x0053DFD0 */
void CrtStrstreamDestroyAt14(const CrtIostreamHost *host,void *object)
{
    void *base=&((CrtStrstream *)object)->ios;
    CrtStrstreamVbaseDestroy(host,base);
    host->iosDestroy(host->context,(CrtIos *)base);
}

/* 0x0056533C */
void CrtOutputRepeat(uint32_t value,int32_t count,CrtFileLeaf *stream,int32_t *written,const struct LowioWriteLive *flush)
{
    while (count>0) {
        --count;
        CrtOutputCharacter(value,stream,written,flush);
        if (*written==-1) break;
    }
}

/* 0x0056536D */
void CrtOutputSpan(const int8_t *text,int32_t count,CrtFileLeaf *stream,int32_t *written,const struct LowioWriteLive *flush)
{
    while (count>0) {
        --count;
        uint32_t value=(uint32_t)(int32_t)*text++;
        CrtOutputCharacter(value,stream,written,flush);
        if (*written==-1) break;
    }
}

/* 0x0056917B */
uint8_t *CrtAllocateFileBuffer(const CrtBufferAllocation *c,CrtFileLeaf *file)
{
    ++*c->allocationCount;
    file->base=CrtMalloc(c->heap,0x1000);
    if (file->base) {
        file->flags|=8u;
        file->bufferSize=0x1000;
    } else {
        file->flags|=4u;
        file->base=(uint8_t *)&file->characterBuffer;
        file->bufferSize=2;
    }
    uint8_t *base=file->base;
    file->count=0;
    file->current=base;
    return base;
}

/* 0x005691E5 */
int32_t CrtWideCharToMultibyte(const CrtWideCharBindings *c,char *destination,uint16_t value)
{
    if (!destination) return 0;
    if (!*c->locale) {
        if (value<=0xffu) { *destination=(char)(uint8_t)value; return 1; }
    } else {
        int32_t usedDefault=0;
        int32_t result=c->convert(*c->codepage,0x220,&value,1,destination,*c->maxBytes,0,&usedDefault);
        if (result && !usedDefault) return result;
    }
    *c->error=0x2a;
    return -1;
}


#include "editor/RegionBitmapLive.h"
#include "core/MemoryStrings.h"
/* 0x004DE160 */
void EditorRegionBitmapLoadLive(const EditorRegionBitmapLive *c,int32_t index)
{
    MemoryCopyForward(c->regionRecords+(ptrdiff_t)index*0x54,c->mapInfo,0x54);
    void *buffer=CrtMalloc(c->heap,1500000);
    *c->bitmapBuffer=buffer;
    if (!buffer) return;
    if (LoadGameData(c->files,"Pharaohmaps.bmp",buffer,0)) {
        uint32_t tail=Copy14TailU32(*c->bitmapBuffer);
        *c->bitmapHeaderTail=tail;
        c->decodeBitmap(c->user,*c->bitmapBuffer);
        MapGridsClearAll(c->gridReset);
        EditorApplyRegionMask(c->mask,index);
        MapRefreshAllTiles(c->surface);
    }
    /* Native leaves global buffer slot unchanged after freeing. */
    CrtHeapFree(c->heapFree,*c->bitmapBuffer);
}

/* 0x004DE2C0: the inverse of the region mask 0x004DE200. Water, rock,
   road and the 0x40 terrain get their atlas colours; every other tile is
   2, or 3 when its footprint carries bit 0x20. */
void EditorRegionBitmapSaveLive(const EditorRegionBitmapSave *c,int32_t index)
{
    const EditorRegionBitmapSaveOperations *o=c->operations;
    void *buffer=o->allocate(o->user,1500000u);
    *c->bitmapBuffer=buffer;
    if (!buffer) return;
    if (!o->load(o->user,c->fileName,buffer,0)) {
        o->release(o->user,*c->bitmapBuffer);
        return;
    }
    *c->bitmapHeaderTail=Copy14TailU32(*c->bitmapBuffer);
    o->reverseRows(o->user,*c->bitmapBuffer);
    const EditorRegionMaskPosition position=c->positions[index];
    int32_t tile=*c->gridStart;
    uint32_t rowOffset=(uint32_t)position.y*1000u;
    for (int32_t row=0; row<*c->gridHeight; ++row) {
        for (int32_t column=0; column<*c->gridWidth; ++column,++tile) {
            uint8_t colour;
            switch (c->terrain[tile]) {
            case 1u: colour=11u; break;
            case 2u: colour=16u; break;
            case 4u: colour=4u; break;
            case 0x40u: colour=8u; break;
            default: colour=(uint8_t)(((c->buildingFootprints[tile]&0x20u)|0x40u)>>5); break;
            }
            ((uint8_t *)*c->bitmapBuffer)[*c->bitmapHeaderTail+rowOffset+
                (uint32_t)column+(uint32_t)position.x]=colour;
        }
        rowOffset+=1000u;
        tile+=*c->gridBorderSize;
    }
    o->reverseRows(o->user,*c->bitmapBuffer);
    const int32_t size=o->fileSize(o->user,c->fileName);
    (void)o->writeFile(o->user,c->fileName,*c->bitmapBuffer,size);
    o->release(o->user,*c->bitmapBuffer);
}

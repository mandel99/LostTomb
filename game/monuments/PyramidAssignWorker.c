#include "monuments/PyramidAssignWorker.h"
#include "building/BuildingTypeIds.h"
#include "building/BuildingStateIds.h"
_Static_assert(offsetof(BuildingTypeRecord,monumentRemainingBlocks)==0xc8 &&
    offsetof(BuildingTypeRecord,pyramidWorkerId64)==0x64 &&
    sizeof(PyramidWorkSelectionEntry)*16==0x80,"native pyramid assignment layout");
static int32_t Add(int32_t a,int32_t b) { return (int32_t)((uint32_t)a+(uint32_t)b); }
static int32_t Sub(int32_t a,int32_t b) { return (int32_t)((uint32_t)a-(uint32_t)b); }
/* 0x004EFE30 */
int32_t PyramidAssignWorker(const PyramidAssignContext *c,int32_t unused1,int32_t unused2,int32_t walker,int32_t mode)
{
    (void)unused1; (void)unused2;
    PyramidConstructionContext *p=c->construction;
    PyramidSummaryContext *s=p->summary;
    WalkerQueryRecord *w=&c->walkers[walker];
    for(int32_t root=1;root<4000;) {
        BuildingTypeRecord *b=&s->buildings[root];
        if(b->state!=BuildingStateInUse || b->buildingType!=Pyramid) { ++root; continue; }
        if(b->monumentRemainingBlocks) {
            PyramidCollectWorkPieces(s->buildings,root,(uint32_t)*s->style,
                s->partCounts,s->mastabaPartCounts,s->frontierParts,s->frontierCount);
            for(int32_t i=0;i<*s->frontierCount;++i) {
                int32_t part=s->frontierParts[i];
                BuildingTypeRecord *piece=&s->buildings[part];
                if(PyramidAvailableWorkerSlot(s->buildings,part,(uint32_t)*s->style,s->descriptorCounts,s->descriptors)!=0) continue;
                if(piece->pyramidWorkerId64) {
                    if(!PyramidWorkerClaimActive(s,part)) piece->pyramidWorkerId64=0;
                    if(piece->pyramidWorkerId64) continue;
                }
                uint8_t pending=PyramidPieceHasPendingWork(s->buildings,part,(uint32_t)*s->style,c->styleOneThreeColumnRows);
                int32_t style=*s->style;
                /* Native indirect jump-table mapping is from supplied Ghidra. */
                if(style<1 || style>5 || (style==2 && ((mode==0 && !pending)||(mode!=0 && pending)))) continue;
                piece->pyramidWorkerId64=(int16_t)walker;
                int32_t entry;
                if(style==5) {
                    entry=Add(root,c->mastabaEntries[b->pyramidSizeVariant][0].partOffset);
                    w->destinationX=s->buildings[entry].x;
                    w->destinationY=(int16_t)((uint16_t)s->buildings[entry].y+2u);
                } else {
                    entry=Add(root,p->ramps[b->pyramidSizeVariant][0].part);
                    w->destinationX=s->buildings[entry].roadAccessX;
                    w->destinationY=s->buildings[entry].roadAccessY;
                }
                w->destinationGridOffset=s->buildings[entry].gridOffset;
                w->roamLength=0;
                return part;
            }
        }
        if(mode==1 && b->pyramidWorkPhase<=1) {
            uint8_t variant=b->pyramidSizeVariant;
            if(PyramidHasComplexTemple(*s->style,p->complexTempleByVariant,variant)) {
                int32_t relative=Sub(Add(p->variantEntryOffsets[variant],b->gridOffset),*p->gridStart);
                PyramidMapSegmentUpdate(p->surface,relative%228,relative/228,3,0);
                int32_t tile=*p->segmentBlocked;
                if(tile) {
                    int occupied=0;
                    for(int32_t id=1;id<2000;++id) {
                        const WalkerQueryRecord *other=&c->walkers[id];
                        if(id!=walker && other->state && other->type==w->type &&
                           other->destinationGridOffset==tile && other->entertainmentBuildingId==root) { occupied=1; break; }
                    }
                    if(!occupied) {
                        relative=Sub(tile,*p->gridStart);
                        w->destinationX=(int16_t)(relative%228);
                        w->destinationY=(int16_t)(relative/228);
                        w->destinationGridOffset=tile;
                        w->roamLength=0;
                        w->entertainmentBuildingId=(int16_t)root;
                        return root;
                    }
                }
            }
        }
        /* Skip all parts of this root, using live style and size. */
        root=Add(root,(*s->style==5?s->mastabaPartCounts:s->partCounts)[b->pyramidSizeVariant]);
    }
    return 0;
}
int32_t PyramidAssignWorkerCallback(void *c,int32_t a,int32_t b,int32_t w,int32_t mode)
{ return PyramidAssignWorker(c,a,b,w,mode); }

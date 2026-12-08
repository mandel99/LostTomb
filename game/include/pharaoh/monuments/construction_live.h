#ifndef PHARAOH_MONUMENT_CONSTRUCTION_LIVE_H
#define PHARAOH_MONUMENT_CONSTRUCTION_LIVE_H
#include "pharaoh/building/allocation.h"
#include "pharaoh/building/construction_support.h"
#include "pharaoh/monuments/image_updates.h"
typedef struct PharaohMonumentConstructionLive {
    PharaohBuildingTypeRecord *buildings; /* 0x007999D8 */
    const int32_t *map_origin; /* 0x00BCA2D8 */
    const uint32_t *player; /* 0x00EAAC28 */
    const PharaohMonumentImagePart *sun_parts; /* 0x00601DD8, 100 parts */
    PharaohBuildingAllocationContext *allocation;
    PharaohConstructionSupportContext *support;
    PharaohMonumentImageContext *image;
    PharaohMapBuildingUndo *undo;
    PharaohMapSurfaceContext *surface;
} PharaohMonumentConstructionLive;
typedef struct PharaohLighthouseConstructionReceiver {
    /* Normalized views of receiver +4C/+50/+54 and +80/+84/+88/+8C. */
    const int32_t *primary_dx,*primary_dy,*primary_size;
    const int32_t *secondary_dx,*secondary_dy,*secondary_size,*secondary_subtype;
    int32_t *state; /* +08 */
    void *user_data;
    void (*update_map)(void *,int32_t); /* virtual slot +18 */
} PharaohLighthouseConstructionReceiver;
void pharaoh_sun_temple_construct_live(PharaohMonumentConstructionLive *,int32_t,int32_t,int32_t); /*005417B0*/
void pharaoh_lighthouse_construct_live(PharaohMonumentConstructionLive *,PharaohLighthouseConstructionReceiver *,int32_t,int32_t,int32_t,uint8_t); /*004E6840*/
#endif

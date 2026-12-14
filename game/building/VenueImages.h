#pragma once
#include <stdint.h>
/* Native 0x004405C0 reads the view orientation 0x00BCA2E0 and the base
   image 0x00F566FC itself. */
void VenueOrientationImages(int32_t viewOrientation,
    const uint32_t *baseImage,int32_t which,int32_t *mainImage,int32_t *nextImage);
struct MapSurfaceContext;
struct RotatedBuildingOperations;
/* Native callers provide direction0/1 and even orientations0..6. */
void MapPublishVenueAdjacentImages(struct MapSurfaceContext *surface,
    int32_t building,int32_t x,int32_t y); /* 00440540 */
void RotatedBindVenueAdjacentImages(struct RotatedBuildingOperations *ops,
    struct MapSurfaceContext *surface);

#pragma once

#include <stdint.h>

typedef struct VenueGhostOperations {
    void *userData;
    uint32_t (*siteValid)(void *, int32_t kind);                                  /* 0x0043F410 */
    void (*fillRoadGrid)(void *, int32_t x, int32_t y, int32_t kind);            /* 0x004413B0 */
    int32_t (*selectSlot)(void *, int32_t x, int32_t y, int32_t *outX, int32_t *outY,
        int32_t kind, int32_t part);                                               /* 0x00441130, -1 none */
    void (*tileToPixel)(void *, int32_t x, int32_t y, int32_t *px, int32_t *py);  /* 0x004F0BA0 */
    void (*venueImages)(void *, int32_t direction, int32_t *first, int32_t *second); /* 0x004405C0 */
    void (*drawImage)(void *, int32_t image, int32_t x, int32_t y);               /* 0x0053E590 */
    void (*drawTop)(void *, int32_t image, int32_t x, int32_t y);                 /* 0x0053F250 */
    void (*drawMasked)(void *, int32_t image, int32_t x, int32_t y, uint32_t mask); /* 0x0053F4F0 */
} VenueGhostOperations;

typedef struct VenueGhostContext {
    const int32_t *tileX, *tileY;          /* 0x00BCA304/0x00BCA308 */
    const int32_t *orientation;              /* 0x00BCA2E0 */
    uint16_t *drawMask;                     /* 0x0070E120 */
    uint32_t *placementOk;                  /* 0x00605994 */
    const int32_t *arrowImage;              /* 0x00F56BE4 */
    const int32_t *stageImage;              /* 0x00F567AC, 0x1F slot */
    const int32_t *pavilionImage;           /* 0x00F5659C, 0x21 slot */
    const int32_t *plazaImage;              /* 0x00F56774, other kinds */
    const int32_t *boothImages, *bandstandImages, *pavilionImages, *festivalSquareImages; /* 0x00F5679C/0x00F565EC/0x00F565AC/0x00F565A4 */
    /* Per-orientation (0, 2, 4, 6) cell offsets: 0x005D2078 (2x2), 0x005D20B8 (3x3),
       0x005D2148 (4x4), 0x005D2248 (5x5) and the following tables. */
    const int32_t *boothLayouts[4]; /* 0x005D2078/88/98/A8 */
    const int32_t *bandstandLayouts[4]; /* 0x005D20B8/DC/2100/2124 */
    const int32_t *pavilionLayouts[4]; /* 0x005D2148/88/C8/2208 */
    const int32_t *festivalSquareLayouts[4]; /* 0x005D2248/AC/2310/2374 */
} VenueGhostContext;

/* Complete typed C translation of Pharaoh.exe 0x0043F5B0: ghost of an
   entertainment venue (0x1F 2x2, 0x1E 3x3, 0x21 4x4, 0xD1 5x5, others 1x1)
   at the cursor: an invalid site or a missing stage/booth/pavilion slot
   shows red markers on every tile; otherwise the stage, booth (two images
   by direction) and 2x2 pavilion slots are drawn over the ground layout. */
void VenueGhostDraw(const VenueGhostContext *c,
    const VenueGhostOperations *o, int32_t kind);

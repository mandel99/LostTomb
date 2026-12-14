#pragma once

#include <stdint.h>

typedef struct EmpireFileOperations {
    void *userData;
    void (*readPart)(void *, const char *file, void *buffer, int32_t size, int32_t offset);  /* 0x004CE480 */
    void (*writePart)(void *, const char *file, const void *buffer, int32_t size, int32_t offset); /* 0x004CE920 */
    void (*upgradeObjectFlags)(void *);                                   /* 0x004D19E0 */
    void (*freeMemory)(void *, void *block);                               /* 0x00561A2B */
    void *(*allocate)(void *, uint32_t size);                               /* 0x00561A1D */
    int32_t (*generateSamples)(void *, uint8_t *route, int32_t from, int32_t to, int32_t written); /* 0x00445D10 */
    void (*bindCities)(void *, uint8_t *route);                            /* 0x00407F90 */
    void (*refreshObjectImages)(void *);                                  /* 0x00442660 */
    void (*refreshCityDimensions)(void *);                                /* 0x004426C0 */
    void *(*open)(void *, const char *file, const char *mode);              /* 0x00561A0A */
    int32_t (*fileNumber)(void *, void *stream);                           /* 0x0056B22E */
    int32_t (*fileLength)(void *, int32_t handle);                         /* 0x0056B1B6 */
    int32_t (*close)(void *, void *stream);                                 /* 0x00561994 */
    void (*append)(void *, const char *file, const void *buffer, int32_t size); /* 0x004CE980 */
} EmpireFileOperations;

typedef struct EmpireFileContext {
    const char *const *fileName;      /* 0x005D2A28 */
    const char *const *firstFileName; /* 0x005D2A24 */
    uint8_t *slotHeaders;             /* 0x007843D8, 40 x 0x20 */
    const int32_t *currentSlot;       /* 0x00784F10 */
    uint8_t *objects;                  /* 0x0077F748, 200 x 0x62 (0x4C stored) */
    uint8_t *routes;                   /* 0x00776FB0, 50 x 0x144 (0x4C90 stored) */
    const char *readMode;             /* 0x005D2EC0 */
} EmpireFileContext;

/* Complete typed C translations of Pharaoh.exe entries. Route records keep
   the sample buffer at +4, count +0x134, capacity +0x138, BYTE +0x140 kind,
   BYTE +0x141 waypoint count with int16 (x, y, -) waypoints from +8. */
void EmpireFileLoadSlot(const EmpireFileContext *c,
    const EmpireFileOperations *o, int32_t slot);                   /* 0x00444270 */
void EmpireFileSaveCurrent(const EmpireFileContext *c,
    const EmpireFileOperations *o);                                  /* 0x004444E0 */

/* Complete typed C translation of Pharaoh.exe 0x00443EA0: opens the empire
   file (`second` selects 0x005D2A28 over 0x005D2A24), pads a short file to
   40 object slots plus 2000 empty routes, then loads the headers, the
   objects (from 0x005D2A28) and the current slot's routes and rebuilds them.
   The native pad route has uninitialised waypoint bytes; they are zero here. */
void EmpireFileOpen(const EmpireFileContext *c,
    const EmpireFileOperations *o, int32_t second);

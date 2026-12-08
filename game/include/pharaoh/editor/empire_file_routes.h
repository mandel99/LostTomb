#ifndef PHARAOH_EDITOR_EMPIRE_FILE_ROUTES_H
#define PHARAOH_EDITOR_EMPIRE_FILE_ROUTES_H

#include <stdint.h>

typedef struct PharaohEmpireFileOperations {
    void *user_data;
    void (*read_part)(void *, const char *file, void *buffer, int32_t size, int32_t offset);  /* 0x004CE480 */
    void (*write_part)(void *, const char *file, const void *buffer, int32_t size, int32_t offset); /* 0x004CE920 */
    void (*upgrade_object_flags)(void *);                                   /* 0x004D19E0 */
    void (*free_memory)(void *, void *block);                               /* 0x00561A2B */
    void *(*allocate)(void *, uint32_t size);                               /* 0x00561A1D */
    int32_t (*generate_samples)(void *, uint8_t *route, int32_t from, int32_t to, int32_t written); /* 0x00445D10 */
    void (*bind_cities)(void *, uint8_t *route);                            /* 0x00407F90 */
    void (*refresh_object_images)(void *);                                  /* 0x00442660 */
    void (*refresh_city_dimensions)(void *);                                /* 0x004426C0 */
    void *(*open)(void *, const char *file, const char *mode);              /* 0x00561A0A */
    int32_t (*file_number)(void *, void *stream);                           /* 0x0056B22E */
    int32_t (*file_length)(void *, int32_t handle);                         /* 0x0056B1B6 */
    int32_t (*close)(void *, void *stream);                                 /* 0x00561994 */
    void (*append)(void *, const char *file, const void *buffer, int32_t size); /* 0x004CE980 */
} PharaohEmpireFileOperations;

typedef struct PharaohEmpireFileContext {
    const char *const *file_name;      /* 0x005D2A28 */
    const char *const *first_file_name; /* 0x005D2A24 */
    uint8_t *slot_headers;             /* 0x007843D8, 40 x 0x20 */
    const int32_t *current_slot;       /* 0x00784F10 */
    uint8_t *objects;                  /* 0x0077F748, 200 x 0x62 (0x4C stored) */
    uint8_t *routes;                   /* 0x00776FB0, 50 x 0x144 (0x4C90 stored) */
    const char *read_mode;             /* 0x005D2EC0 */
} PharaohEmpireFileContext;

/* Complete typed C translations of Pharaoh.exe entries. Route records keep
   the sample buffer at +4, count +0x134, capacity +0x138, BYTE +0x140 kind,
   BYTE +0x141 waypoint count with int16 (x, y, -) waypoints from +8. */
void pharaoh_empire_file_load_slot(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o, int32_t slot);                   /* 0x00444270 */
void pharaoh_empire_file_save_current(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o);                                  /* 0x004444E0 */

/* Complete typed C translation of Pharaoh.exe 0x00443EA0: opens the empire
   file (`second` selects 0x005D2A28 over 0x005D2A24), pads a short file to
   40 object slots plus 2000 empty routes, then loads the headers, the
   objects (from 0x005D2A28) and the current slot's routes and rebuilds them.
   The native pad route has uninitialised waypoint bytes; they are zero here. */
void pharaoh_empire_file_open(const PharaohEmpireFileContext *c,
    const PharaohEmpireFileOperations *o, int32_t second);

#endif

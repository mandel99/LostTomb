#pragma once

#include "monuments/ImageUpdates.h"
#include "assets/SpriteLibraries.h"

/* Live scene views. Stage scripts are the native receiver's pointer table:
 * Caesareum +220, Lighthouse +B4. The pointed-to names remain caller-owned. */
typedef struct MonumentQueryContext {
    MapSurfaceContext *surface;
    const MonumentImagePart *parts;
    const SpriteLibraryLoadContext *libraries;
    const char *const *stageScripts;
} MonumentQueryContext;

uint32_t AbuSimbelQueryImage(MonumentQueryContext *c,
    int32_t building,uint32_t *flags); /* 00401800 */
uint32_t LibraryQueryImage(MonumentQueryContext *c,
    int32_t building,uint32_t *flags); /* 0040DE80 */
uint32_t CaesareumQueryImage(MonumentQueryContext *c,
    int32_t building,uint32_t *flags); /* 00417310 */
uint32_t LighthouseQueryImage(MonumentQueryContext *c,
    int32_t building,uint32_t *flags); /* 004E6A70 */
uint32_t SunTempleQueryImage(MonumentQueryContext *c,
    int32_t building,uint32_t *flags); /* 005414B0 */

enum MonumentQueryMethod {
    QueryAbuSimbel, QueryLibrary, QueryCaesareum,
    QueryLighthouse, QuerySunTemple
};
/* Bind this query only; retain the image parent's other callback state. */
void MonumentBindImageQuery(MonumentImageContext *images,
    enum MonumentQueryMethod method,MonumentQueryContext *query);

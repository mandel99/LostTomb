#ifndef PHARAOH_SCENARIO_SCENARIO_STATE_READ_H
#define PHARAOH_SCENARIO_SCENARIO_STATE_READ_H

#include "pharaoh/editor/route_geometry.h"
#include "pharaoh/runtime/chunk_io.h"

#include <stdint.h>

typedef void (*PharaohScenarioRouteFree)(void *user_data, void *samples);
typedef void (*PharaohScenarioRouteRebuild)(void *user_data,
    PharaohEditorRoute *route);

void pharaoh_scenario_route_samples_free(PharaohEditorRoute *routes,
    uint32_t count, void *user_data, PharaohScenarioRouteFree release);
void pharaoh_scenario_routes_rebuild(PharaohEditorRoute *routes,
    uint32_t count, void *user_data, PharaohScenarioRouteRebuild rebuild);

typedef struct PharaohScenarioStateReadContext {
    PharaohChunkIoContext *chunk_io;
    PharaohChunkDescriptor *descriptors; /* 0x005E17D8 */
    const void *header; /* 0x005E17C4 */
    const void *descriptor_count; /* 0x005E17CC */
    int32_t (*validate_header)(void *user_data, const void *header, /* 0x00562370 */
        const void *descriptor_count);
    PharaohEditorRoute *routes; /* 0x00776FB0 */
    uint32_t route_count;
    int32_t *route_state_word; /* 0x007770E4 */
    uint8_t *route_state_flag; /* 0x007770F1 */
    void (*free_route_samples)(void *user_data, void *samples); /* 0x00561A2B */
    void (*rebuild_route)(void *user_data, PharaohEditorRoute *route); /* 0x004D4720 */
    uint16_t *version_75_words; /* 0x00784CE0 */
    uint32_t version_75_word_count;
    uint32_t version_75_one_count;
    uint16_t *version_97_word; /* 0x00784B94 */
    void (*upgrade_76)(void *user_data); /* 0x004D17E0 */
    void (*upgrade_7d)(void *user_data); /* 0x004BD330 */
    void (*upgrade_7f)(void *user_data); /* 0x004D32D0 */
    void (*upgrade_90)(void *user_data); /* 0x004D3D80 */
    void (*upgrade_98)(void *user_data); /* 0x004D40C0 */
    void (*upgrade_99)(void *user_data); /* 0x004D19E0 */
    void (*upgrade_9b_first)(void *user_data); /* 0x004D4080 */
    void (*upgrade_9b_second)(void *user_data); /* 0x004D40A0 */
    void *version_9b_bytes; /* 0x00784D3A */
    uint32_t version_9b_byte_count;
    void (*upgrade_9c)(void *user_data); /* 0x004D1A70 */
    int32_t *late_value_d7b0; /* 0x0078D7B0 */
    int32_t *late_value_d7a8; /* 0x0078D7A8 */
    int32_t *late_value_d7a4; /* 0x0078D7A4 */
    uint8_t *late_flags; /* 0x00784CBC */
    int32_t *late_value_d7ac; /* 0x0078D7AC */
    int32_t *late_value_d798; /* 0x0078D798 */
    int32_t *late_value_d7a0; /* 0x0078D7A0 */
    void *user_data;
} PharaohScenarioStateReadContext;

void pharaoh_scenario_state_read(PharaohScenarioStateReadContext *context,
    int32_t file);

#endif

#ifndef PHARAOH_SCENARIO_CAMPAIGN_FILE_H
#define PHARAOH_SCENARIO_CAMPAIGN_FILE_H

#include "pharaoh/core/byte_tokenizer.h"
#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include "pharaoh/scenario/campaign_start.h"

typedef struct PharaohCampaignMissionRecord {
    int32_t score;
    int32_t mission;
    char player_name[32];
    int32_t rating_culture;
    int32_t rating_prosperity;
    int32_t rating_kingdom;
    int32_t population;
    int32_t treasury;
    int32_t months;
    int32_t difficulty;
    int32_t monuments;
    int32_t used;
} PharaohCampaignMissionRecord;

typedef struct PharaohCampaign {
    PharaohCampaignIndex index;
    char mission_names[100][50];
    int32_t mission_name_count;
    char saved_game_path[65];
    uint8_t reserved[3];
    PharaohCampaignMissionRecord mission_records[100];
} PharaohCampaign;

/* The CRT state the campaign parser shares: strtok's position, the ",="
   delimiter pointer and the isdigit character table. */
typedef struct PharaohCampaignTokenContext {
    PharaohByteTokenizer *tokenizer; /* 0x012663C8 */
    const char *const *delimiters; /* 0x0057BE28 */
    const PharaohCrtCharacterBindings *characters;
} PharaohCampaignTokenContext;

typedef struct PharaohCampaignFileOperations {
    void *user_data;
    /* 0x00561A0A */
    void *(*open)(void *user_data, const char *filename, const char *mode,
                  uint32_t share_flags);
    /* 0x00561E4D */
    char *(*read_line)(void *user_data, char *buffer, int32_t buffer_capacity,
                       void *stream);
    /* 0x00561994 */
    int32_t (*close)(void *user_data, void *stream);
    /* 0x004CE6E0 */
    void (*report_message)(void *user_data, const char *message,
                           int32_t first_argument,
                           int32_t second_argument);
    const PharaohCampaignTokenContext *tokens;
    /* The shared text 0x007027D4 (empty in play). The native passes it as
       the error when a period header fails to add the pending link, and as
       the source line of a missing choice. */
    const char *empty_text;
} PharaohCampaignFileOperations;

_Static_assert(sizeof(PharaohCampaignMissionRecord) == 0x4c,
               "campaign mission record layout");
_Static_assert(offsetof(PharaohCampaign, mission_name_count) == 0x2c8c &&
               offsetof(PharaohCampaign, saved_game_path) == 0x2c90 &&
               offsetof(PharaohCampaign, mission_records) == 0x2cd4 &&
               sizeof(PharaohCampaign) == 0x4a84,
               "campaign object native offsets and size");

/* Complete typed translations of native 0x0041AC00 and 0x0041AC50. */
void pharaoh_campaign_link_initialize(PharaohCampaignLink *link);
PharaohCampaign *pharaoh_campaign_initialize(PharaohCampaign *campaign);
/* Static initializer 0x00417990: initializes the campaign 0x006FDD08. */
PharaohCampaign *pharaoh_campaign_static_init(PharaohCampaign *campaign);
/* Complete typed translation of native 0x0041AC90. */
uint8_t pharaoh_campaign_add_link(PharaohCampaignIndex *index,
                                  const PharaohCampaignLink *link);
/* Complete typed translation of native 0x0041AD20. */
void pharaoh_campaign_strip_control_bytes(char *text);
/* Complete typed translations of native 0x0041AD50 and 0x0041ADC0. */
int32_t pharaoh_campaign_parse_integer(const PharaohCampaignTokenContext *c,
                                       int32_t *value);
int32_t pharaoh_campaign_parse_short(const PharaohCampaignTokenContext *c,
                                     int16_t *value);
/* Complete typed translation of native 0x0041ADF0. */
void pharaoh_campaign_log_error(const PharaohCampaignFileOperations *operations,
                                const char *filename, int32_t line_number,
                                const char *source_line, const char *error);
/* Complete typed translation of native 0x0041AE40. */
int32_t pharaoh_campaign_load(PharaohCampaign *campaign,
                              const char *filename,
                              const PharaohCampaignFileOperations *operations);

#endif

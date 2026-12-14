#pragma once

#include "core/ByteTokenizer.h"
#include "runtime/ExitAndFormatWrappers.h"
#include "scenario/CampaignStart.h"

typedef struct CampaignMissionRecord {
    int32_t score;
    int32_t mission;
    char playerName[32];
    int32_t ratingCulture;
    int32_t ratingProsperity;
    int32_t ratingKingdom;
    int32_t population;
    int32_t treasury;
    int32_t months;
    int32_t difficulty;
    int32_t monuments;
    int32_t used;
} CampaignMissionRecord;

typedef struct Campaign {
    CampaignIndex index;
    char missionNames[100][50];
    int32_t missionNameCount;
    char savedGamePath[65];
    uint8_t reserved[3];
    CampaignMissionRecord missionRecords[100];
} Campaign;

/* The CRT state the campaign parser shares: strtok's position, the ",="
   delimiter pointer and the isdigit character table. */
typedef struct CampaignTokenContext {
    ByteTokenizer *tokenizer; /* 0x012663C8 */
    const char *const *delimiters; /* 0x0057BE28 */
    const CrtCharacterBindings *characters;
} CampaignTokenContext;

typedef struct CampaignFileOperations {
    void *userData;
    /* 0x00561A0A */
    void *(*open)(void *userData, const char *filename, const char *mode,
                  uint32_t shareFlags);
    /* 0x00561E4D */
    char *(*readLine)(void *userData, char *buffer, int32_t bufferCapacity,
                       void *stream);
    /* 0x00561994 */
    int32_t (*close)(void *userData, void *stream);
    /* 0x004CE6E0 */
    void (*reportMessage)(void *userData, const char *message,
                           int32_t firstArgument,
                           int32_t secondArgument);
    const CampaignTokenContext *tokens;
    /* The shared text 0x007027D4 (empty in play). The native passes it as
       the error when a period header fails to add the pending link, and as
       the source line of a missing choice. */
    const char *emptyText;
} CampaignFileOperations;

_Static_assert(sizeof(CampaignMissionRecord) == 0x4c,
               "campaign mission record layout");
_Static_assert(offsetof(Campaign, missionNameCount) == 0x2c8c &&
               offsetof(Campaign, savedGamePath) == 0x2c90 &&
               offsetof(Campaign, missionRecords) == 0x2cd4 &&
               sizeof(Campaign) == 0x4a84,
               "campaign object native offsets and size");

/* Complete typed translations of native 0x0041AC00 and 0x0041AC50. */
void CampaignLinkInitialize(CampaignLink *link);
Campaign *CampaignInitialize(Campaign *campaign);
/* Static initializer 0x00417990: initializes the campaign 0x006FDD08. */
Campaign *CampaignStaticInit(Campaign *campaign);
/* Complete typed translation of native 0x0041AC90. */
uint8_t CampaignAddLink(CampaignIndex *index,
                                  const CampaignLink *link);
/* Complete typed translation of native 0x0041AD20. */
void CampaignStripControlBytes(char *text);
/* Complete typed translations of native 0x0041AD50 and 0x0041ADC0. */
int32_t CampaignParseInteger(const CampaignTokenContext *c,
                                       int32_t *value);
int32_t CampaignParseShort(const CampaignTokenContext *c,
                                     int16_t *value);
/* Complete typed translation of native 0x0041ADF0. */
void CampaignLogError(const CampaignFileOperations *operations,
                                const char *filename, int32_t lineNumber,
                                const char *sourceLine, const char *error);
/* Complete typed translation of native 0x0041AE40. */
int32_t CampaignLoad(Campaign *campaign,
                              const char *filename,
                              const CampaignFileOperations *operations);

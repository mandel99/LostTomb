#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "commerce/EmpireQueries.h"

enum MessagePhraseSlot {
    MessagePhraseCity = 3,
    MessagePhraseAmount = 4,
    MessagePhraseItem = 5,
    MessagePhraseMonthsToComply = 6,
    MessagePhraseMonthsLeft = 7,
    MessagePhraseText = 8,
    MessagePhraseReasonCity = 9,
    MessagePhraseDeliveredAmount = 10,
    MessagePhraseReasonAmount = 12,
    MessagePhraseReasonItem = 13,
    MessagePhraseVariants = 14,
    MessagePhraseCount = 15
};

enum TextGroup {
    TextGroupAmounts = 8,
    TextGroupCityNamesClassical = 21,
    TextGroupResourceNames = 23,
    TextGroupPlayerRanks = 32,
    TextGroupEnemyNames = 37,
    TextGroupPharaohNames = 151,
    TextGroupPlayerIncarnations = 152,
    TextGroupGodNames = 157,
    TextGroupCityNames = 195
};

enum MessageResource {
    MessageResourceWeapons = 10,
    MessageResourceStone = 24,
    MessageResourceLimestone = 25,
    MessageResourceGranite = 26,
    MessageResourceChariots = 28,
    MessageResourceSandstone = 30,
    MessageResourceMarble = 35,
    MessageResourceDeben = 36
};

typedef struct TextBuffer {
    char *data;
    size_t capacity;
} TextBuffer;

typedef struct MessageRecord {
    int16_t phrases[MessagePhraseCount];
} MessageRecord;

typedef const char *(*TextLookupFunction)(
    void *userData, int32_t group, int32_t entry);
typedef void (*EventTextFormatFunction)(
    void *userData, int32_t textId, char *buffer, size_t capacity,
    bool useAlternate);
typedef const void *(*NextInvasionFunction)(
    void *userData, const void *previousEvent);
typedef bool (*EventRunningFunction)(
    void *userData, const void *event);

/* Native cells of the shown message. The shown record is the 48-byte
 * payload selected by the shown message index (the spec binds message).
 * lookupText is the text selection, which leaves its result in the
 * current text cell read back by every native token. cities is the empire
 * city table, whose name byte the city token reads inline. playerRank is
 * the current player's rank cell (player 0 here). The TextBuffer
 * members are the native token buffers: title 0x785424 (128 bytes),
 * amount 0x78541C, request amount 0x785414, time allotted 0x78540C,
 * travel time 0x785404, time until attack 0x7853FC (8 bytes each) and
 * reason phrase 0x785334 (200 bytes). */
typedef struct MessageTokenContext {
    const MessageRecord *message;
    TextLookupFunction lookupText;             /* 0x004CC110 */
    EventTextFormatFunction formatEventText;  /* 0x00448330 */
    NextInvasionFunction nextInvasion;         /* 0x0044BB90 */
    EventRunningFunction eventIsRunning;      /* 0x0044D700 */
    const EmpireCityRecord *cities;             /* 0x0077DE00 */
    void *userData;
    const char *playerName;                           /* 0x00E38E74 */
    const char *playerTitleFormat;                   /* 0x005D9A10 */
    int32_t playerRank;                               /* 0x00EA5CBC */
    int32_t playerTitleId;                           /* 0x00784F0C */
    int32_t nameId;                           /* 0x00784F08 */
    int16_t enemyType;                                /* 0x007848FC */
    bool classicalCityNames;                         /* 0x00E39088 */
    bool useAlternate;                                /* 0x007854A4 */
    TextBuffer titleBuffer;
    TextBuffer amountBuffer;
    TextBuffer requestAmountBuffer;
    TextBuffer timeAllottedBuffer;
    TextBuffer travelTimeBuffer;
    TextBuffer timeUntilAttackBuffer;
    TextBuffer reasonPhraseBuffer;
} MessageTokenContext;

/* Original addresses 0x00446610 and 0x004479B0. */
int32_t MessageInvasionRunning(
    const MessageTokenContext *context);
const char *MessageTokenRequestAmount(
    MessageTokenContext *context);

/* Original addresses 0x00447800 through 0x00447A30. */
const char *MessageTokenPlayerRank(
    const MessageTokenContext *context);
const char *MessageTokenPlayerName(
    MessageTokenContext *context);
const char *MessageTokenCityName(
    const MessageTokenContext *context);
const char *MessageTokenAmount(MessageTokenContext *context);
const char *MessageTokenResourceName(
    const MessageTokenContext *context);

/* Original addresses 0x00447A80 through 0x00447BB0. */
const char *MessageTokenTimeAllotted(
    MessageTokenContext *context);
const char *MessageTokenTravelTime(
    MessageTokenContext *context);
const char *MessageTokenTimeUntilAttack(
    MessageTokenContext *context);
const char *MessageTokenReasonPhrase(
    MessageTokenContext *context);
const char *MessageTokenPharaohName(
    const MessageTokenContext *context);
const char *MessageTokenForeignArmy(
    const MessageTokenContext *context);
const char *MessageTokenGod(
    const MessageTokenContext *context);

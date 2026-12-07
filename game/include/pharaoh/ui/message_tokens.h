#ifndef PHARAOH_UI_MESSAGE_TOKENS_H
#define PHARAOH_UI_MESSAGE_TOKENS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum PharaohMessagePhraseSlot {
    PHARAOH_MESSAGE_PHRASE_CITY = 3,
    PHARAOH_MESSAGE_PHRASE_AMOUNT = 4,
    PHARAOH_MESSAGE_PHRASE_ITEM = 5,
    PHARAOH_MESSAGE_PHRASE_MONTHS_TO_COMPLY = 6,
    PHARAOH_MESSAGE_PHRASE_MONTHS_LEFT = 7,
    PHARAOH_MESSAGE_PHRASE_TEXT = 8,
    PHARAOH_MESSAGE_PHRASE_REASON_CITY = 9,
    PHARAOH_MESSAGE_PHRASE_DELIVERED_AMOUNT = 10,
    PHARAOH_MESSAGE_PHRASE_REASON_AMOUNT = 12,
    PHARAOH_MESSAGE_PHRASE_REASON_ITEM = 13,
    PHARAOH_MESSAGE_PHRASE_VARIANTS = 14,
    PHARAOH_MESSAGE_PHRASE_COUNT = 15
};

enum PharaohTextGroup {
    PHARAOH_TEXT_GROUP_AMOUNTS = 8,
    PHARAOH_TEXT_GROUP_CITY_NAMES_CLASSICAL = 21,
    PHARAOH_TEXT_GROUP_RESOURCE_NAMES = 23,
    PHARAOH_TEXT_GROUP_PLAYER_RANKS = 32,
    PHARAOH_TEXT_GROUP_ENEMY_NAMES = 37,
    PHARAOH_TEXT_GROUP_PHARAOH_NAMES = 151,
    PHARAOH_TEXT_GROUP_PLAYER_INCARNATIONS = 152,
    PHARAOH_TEXT_GROUP_GOD_NAMES = 157,
    PHARAOH_TEXT_GROUP_CITY_NAMES = 195
};

enum PharaohMessageResource {
    PHARAOH_MESSAGE_RESOURCE_WEAPONS = 10,
    PHARAOH_MESSAGE_RESOURCE_STONE = 24,
    PHARAOH_MESSAGE_RESOURCE_LIMESTONE = 25,
    PHARAOH_MESSAGE_RESOURCE_GRANITE = 26,
    PHARAOH_MESSAGE_RESOURCE_CHARIOTS = 28,
    PHARAOH_MESSAGE_RESOURCE_SANDSTONE = 30,
    PHARAOH_MESSAGE_RESOURCE_MARBLE = 35,
    PHARAOH_MESSAGE_RESOURCE_DEBEN = 36
};

typedef struct PharaohTextBuffer {
    char *data;
    size_t capacity;
} PharaohTextBuffer;

typedef struct PharaohMessageRecord {
    int16_t phrases[PHARAOH_MESSAGE_PHRASE_COUNT];
} PharaohMessageRecord;

typedef const char *(*PharaohTextLookupFunction)(
    void *user_data, int32_t group, int32_t entry);
typedef void (*PharaohEventTextFormatFunction)(
    void *user_data, int32_t text_id, char *buffer, size_t capacity,
    bool use_alternate);
typedef const void *(*PharaohNextInvasionFunction)(
    void *user_data, const void *previous_event);
typedef bool (*PharaohEventRunningFunction)(
    void *user_data, const void *event);
typedef int32_t (*PharaohCityNameIdFunction)(
    void *user_data, int32_t city_index);

/* Native cells of the shown message. The shown record is the 48-byte
 * payload selected by the shown message index (the spec binds message).
 * lookup_text is the text selection, which leaves its result in the
 * current text cell read back by every native token. city_name_id models
 * the empire city name byte read inline (no native call). player_rank is
 * the current player's rank cell (player 0 here). The PharaohTextBuffer
 * members are the native token buffers: title 0x785424 (128 bytes),
 * amount 0x78541C, request amount 0x785414, time allotted 0x78540C,
 * travel time 0x785404, time until attack 0x7853FC (8 bytes each) and
 * reason phrase 0x785334 (200 bytes). */
typedef struct PharaohMessageTokenContext {
    const PharaohMessageRecord *message;
    PharaohTextLookupFunction lookup_text;             /* 0x004CC110 */
    PharaohEventTextFormatFunction format_event_text;  /* 0x00448330 */
    PharaohNextInvasionFunction next_invasion;         /* 0x0044BB90 */
    PharaohEventRunningFunction event_is_running;      /* 0x0044D700 */
    PharaohCityNameIdFunction city_name_id;
    void *user_data;
    const char *player_name;                           /* 0x00E38E74 */
    const char *player_title_format;                   /* 0x005D9A10 */
    int32_t player_rank;                               /* 0x00EA5CBC */
    int32_t player_title_id;                           /* 0x00784F0C */
    int32_t pharaoh_name_id;                           /* 0x00784F08 */
    int16_t enemy_type;                                /* 0x007848FC */
    bool classical_city_names;                         /* 0x00E39088 */
    bool use_alternate;                                /* 0x007854A4 */
    PharaohTextBuffer title_buffer;
    PharaohTextBuffer amount_buffer;
    PharaohTextBuffer request_amount_buffer;
    PharaohTextBuffer time_allotted_buffer;
    PharaohTextBuffer travel_time_buffer;
    PharaohTextBuffer time_until_attack_buffer;
    PharaohTextBuffer reason_phrase_buffer;
} PharaohMessageTokenContext;

/* Original addresses 0x00446610 and 0x004479B0. */
int32_t pharaoh_message_invasion_running(
    const PharaohMessageTokenContext *context);
const char *pharaoh_message_token_request_amount(
    PharaohMessageTokenContext *context);

/* Original addresses 0x00447800 through 0x00447A30. */
const char *pharaoh_message_token_player_rank(
    const PharaohMessageTokenContext *context);
const char *pharaoh_message_token_player_name(
    PharaohMessageTokenContext *context);
const char *pharaoh_message_token_city_name(
    const PharaohMessageTokenContext *context);
const char *pharaoh_message_token_amount(PharaohMessageTokenContext *context);
const char *pharaoh_message_token_resource_name(
    const PharaohMessageTokenContext *context);

/* Original addresses 0x00447A80 through 0x00447BB0. */
const char *pharaoh_message_token_time_allotted(
    PharaohMessageTokenContext *context);
const char *pharaoh_message_token_travel_time(
    PharaohMessageTokenContext *context);
const char *pharaoh_message_token_time_until_attack(
    PharaohMessageTokenContext *context);
const char *pharaoh_message_token_reason_phrase(
    PharaohMessageTokenContext *context);
const char *pharaoh_message_token_pharaoh_name(
    const PharaohMessageTokenContext *context);
const char *pharaoh_message_token_foreign_army(
    const PharaohMessageTokenContext *context);
const char *pharaoh_message_token_god(
    const PharaohMessageTokenContext *context);

#endif

#pragma once

#include <stddef.h>
#include <stdint.h>

enum {
    TransportCursorTileRowStride = 0xE4,
    TransportCursorWalkerRecordBytes = 0x184,
    TransportCursorEligibleWalkerKindFirst = 11,
    TransportCursorEligibleWalkerKindLast = 14,
    TransportCursorWalkerCorpseAction = 4,
    TransportCursorNativeFightAction = 11,
    TransportCursorWalkerNative = 41,
    TransportCursorWalkerEnemyArcher = 43,
    TransportCursorWalkerKingdomSoldier = 57,
    TransportCursorWalkerCrocodile = 82,
    TransportCursorWalkerHyena = 83,
    TransportCursorWalkerHippo = 84,
    TransportCursorWalkerEnemyTransportShip = 92,
    TransportCursorWalkerEnemyWarship = 93,
    TransportCursorWalkerBedouin = 99,
    TransportCursorWalkerEnemyEgyptianWarship = 100,
    TransportCursorWalkerEnemyEgyptianTransportShip = 101,
    TransportCursorWalkerAsp = 102,
    TransportCursorWalkerLion = 103,
    TransportCursorWalkerScorpion = 104,
    TransportCursorWalkerMummy = 109,
    TransportCursorTileFlagMask = 0x04
};

typedef struct TransportCursorWalkerRecord {
    uint8_t reserved0000[8];
    int16_t nextWalkerOnTile;
    uint8_t kind;
    uint8_t reserved_000B[45];
    uint8_t actionState;
    uint8_t reserved0039[39];
    int16_t tag;
    uint8_t reserved0062[206];
    uint8_t canSpecial;
    uint8_t reserved0131[83];
} TransportCursorWalkerRecord;

_Static_assert(sizeof(TransportCursorWalkerRecord) ==
        TransportCursorWalkerRecordBytes,
    "transport cursor walker rows preserve native stride");
_Static_assert(offsetof(TransportCursorWalkerRecord,
        nextWalkerOnTile) == 0x08 &&
    offsetof(TransportCursorWalkerRecord, kind) ==
        0x0A &&
    offsetof(TransportCursorWalkerRecord, actionState) ==
        0x38 &&
    offsetof(TransportCursorWalkerRecord, tag) ==
        0x60 &&
    offsetof(TransportCursorWalkerRecord, canSpecial) ==
        0x130,
    "transport cursor walker members match observed native offsets");

typedef struct TransportCursorGrid {
    const int16_t *firstWalkerIdByTile; /* 0x00B350DC */
    const TransportCursorWalkerRecord *walkersById; /* 0x00BCD5F8 */
    const uint32_t *flagsByTile; /* 0x00AF598C */
    uint32_t currentColumn; /* 0x00BCA2C8 */
    uint32_t currentRow; /* 0x00BCA2CC */
    uint32_t tileOrigin; /* 0x00BCA2D8 */
} TransportCursorGrid;

typedef struct TransportCursorContext {
    uint32_t cursorEnabled; /* 0x00D05708 */
    const TransportCursorGrid *grid;
} TransportCursorContext;

/* Native 0x004B5520. Returns the first tag for walker kinds 11 through 14
   linked to the supplied tile; zero remains the no-match result. */
int32_t FormationLegionAtGridOffset(
    const TransportCursorGrid *grid, uint32_t tileOffset);

/* Native 0x004B5640. Returns the first fighter or dangerous walker ID on
   a tile, excluding corpse state. */
int32_t FighterAtGridOffset(
    const TransportCursorGrid *grid, uint32_t tileOffset);

/* Native startup-frame helpers 0x004D6AA0 and 0x004D6B00. */
int32_t TransportCursorCanEmbark(
    const TransportCursorContext *context, int32_t walkerId);
int32_t TransportCursorCanLand(
    const TransportCursorContext *context, int32_t walkerId);

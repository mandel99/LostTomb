#pragma once

#include <stdint.h>

/* Values a message carries for its text: phrase ids, or the terms of a request. */
enum MessagePhraseSlot {
    MessagePhraseBody = 0,
    MessagePhraseTitle = 1,
    MessagePhraseSubtitle = 2,
    MessagePhraseCity = 3,
    MessagePhraseAmount = 4,
    MessagePhraseItem = 5,
    MessagePhraseMonthsToComply = 6,
    MessagePhraseMonthsLeft = 7,
    MessagePhraseText = 8,
    MessagePhraseReasonCity = 9,
    MessagePhraseDeliveredAmount = 10,
    MessagePhraseDialogFlags = 11,
    MessagePhraseReasonAmount = 12,
    MessagePhraseReasonItem = 13,
    MessagePhraseVariants = 14,
    MessagePhraseCount = 15
};

/* One city message of the native array 0x00E95228 (1000 records). */
typedef struct CityMessageRecord {
    uint32_t parameter1;
    uint32_t parameter2;
    int16_t year;
    int16_t type;
    int16_t sequence;
    uint8_t isRead;
    uint8_t month;
    int16_t phrases[MessagePhraseCount];
    uint8_t reserved[2];
} CityMessageRecord;

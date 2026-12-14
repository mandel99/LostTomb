#pragma once

#include <stdint.h>

/* These live x87 entries require MSVC Win32. quiet_nan, set_exponent and frexp
 * retain/produce the actual ST0 value; their C signatures do not round or
 * pop it into binary64. quiet_nan's scalar result is the complete Native EAX. */
uint32_t CrtX87QuietNanLive(uint32_t classification);
void CrtX87SetExponentLive(uint64_t value,
    int32_t exponent);
int32_t CrtX87ClearStatus(void);
void CrtX87GenerateExceptions(uint32_t exceptions);

void CrtX87FrexpLive(uint64_t value, int32_t *exponent);
uint32_t CrtX87HandleMaskedError(uint32_t exceptions,
    uint64_t *result, uint32_t control);

/* Native shared DWORD: FSTCW saves the low WORD; normalization writes
 * the upper WORD. No incoming upper garbage becomes a C API input. */
typedef struct CrtX87ControlSlot {
    uint16_t original;
    uint16_t upper;
} CrtX87ControlSlot;

/* The scalar normalization result represents Native EDX. C parents retain
 * their actual classification across this call, as Native preserves EAX. */
uint32_t CrtX87NormalizeControlLive(CrtX87ControlSlot *slot);
int32_t CrtX87StatusWait(void);
int32_t CrtX87ControlWord(uint32_t value, uint32_t mask);

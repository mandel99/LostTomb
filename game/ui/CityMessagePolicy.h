#pragma once
#include "runtime/CityWarning.h"
#include "scenario/RequestDispatch.h"

typedef struct CityMessagePolicyContext {
    const uint32_t *messageOptions; /* 0x00E38EF0 */
    const int32_t *currentRequest; /* 0x006057E4 */
    CityWarningContext *warnings;
    const RequestDispatchContext *requests;
} CityMessagePolicyContext;

/* Complete004E0F90. Return full0/1; retain real warning and request effects.
   Message131 dereferences the original signedWORD parameter without a guard. */
uint32_t CityMessageShouldPopup(
    const CityMessagePolicyContext *,int32_t message,
    const int16_t *parameters);

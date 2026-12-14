#pragma once

#include "runtime/CrtLowio.h"

int32_t CrtFileLength(CrtLowioState *state,
    uint32_t descriptor);

#pragma once

#include <stdint.h>

enum { MonumentProvisionKindCount = 36 };

int32_t MonumentCountProvisionKinds(
    const int32_t *amounts, int32_t excludedResource);

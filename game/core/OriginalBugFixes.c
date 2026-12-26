#include "core/OriginalBugFixes.h"

#include <stdlib.h>
#include <string.h>

int OriginalBugFixes = 1;

void OriginalBugFixesInitialize(void)
{
    const char *value = getenv("LOSTTOMB_ORIGINAL_BUGS");
    OriginalBugFixes = value != NULL && strcmp(value, "1") == 0 ? 0 : 1;
}

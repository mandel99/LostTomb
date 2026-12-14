#pragma once
#include <stdint.h>

/* Complete004179A0, logical AL result. Actual6FDC88 flags and mutable saved
   selection required. Native wrap15->1 and initial-index domain retained;
   no invented iteration cap or repair of invalid initial selections. */
uint8_t TutorialFindAvailableAdvisor(
    const uint8_t *flags,uint32_t *selection);

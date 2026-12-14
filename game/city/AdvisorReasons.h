#pragma once

#include <stdint.h>

/* Borrow selected49D8 bank. Inputs: EA5DB0; EA5B98/EA5FBC/EA5B94/EA5BAC;
   more/regular education EA5B80/EA5B84, entertainment EA5B7C/EA5BF8;
   religion EA5BC0/BC4/BC8. Outputs EA5C80/8C/94/98/90 respectively. */
typedef struct AdvisorReasonState {
    const int32_t *sentimentLowMoodCause; /* 0x00EA5DB0, player 0 */
    volatile int32_t *noImmigrationCause; /* 0x00EA5C80, player 0 */
    volatile int32_t *healthDemand; /* 0x00EA5C8C, player 0 */
    volatile int32_t *educationDemand; /* 0x00EA5C94, player 0 */
    volatile int32_t *entertainmentDemand; /* 0x00EA5C98, player 0 */
    volatile int32_t *religionDemand; /* 0x00EA5C90, player 0 */
    const int32_t *housesMissingCourthouse; /* 0x00EA5B98, player 0 */
    const int32_t *housesMissingAnyCourthouse; /* 0x00EA5FBC, player 0 */
    const int32_t *housesMissingDentist; /* 0x00EA5B94, player 0 */
    const int32_t *housesMissingHealth; /* 0x00EA5BAC, player 0 */
    const int32_t *housesMissingMoreEducation; /* 0x00EA5B80, player 0 */
    const int32_t *housesMissingEducation; /* 0x00EA5B84, player 0 */
    const int32_t *housesMissingMoreEntertainment; /* 0x00EA5B7C, player 0 */
    const int32_t *housesMissingEntertainment; /* 0x00EA5BF8, player 0 */
    const int32_t *housesMissingReligion; /* 0x00EA5BC0, player 0 */
    const int32_t *housesMissingSecondReligion; /* 0x00EA5BC4, player 0 */
    const int32_t *housesMissingThirdReligion; /* 0x00EA5BC8, player 0 */
} AdvisorReasonState;

void CityRatingsAdvisorReasons(AdvisorReasonState *state);

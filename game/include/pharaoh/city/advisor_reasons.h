#ifndef PHARAOH_CITY_ADVISOR_REASONS_H
#define PHARAOH_CITY_ADVISOR_REASONS_H

#include <stdint.h>

/* Borrow selected49D8 bank. Inputs: EA5DB0; EA5B98/EA5FBC/EA5B94/EA5BAC;
   more/regular education EA5B80/EA5B84, entertainment EA5B7C/EA5BF8;
   religion EA5BC0/BC4/BC8. Outputs EA5C80/8C/94/98/90 respectively. */
typedef struct PharaohAdvisorReasonState {
    const int32_t *sentiment_low_mood_cause; /* 0x00EA5DB0, player 0 */
    volatile int32_t *no_immigration_cause; /* 0x00EA5C80, player 0 */
    volatile int32_t *health_demand; /* 0x00EA5C8C, player 0 */
    volatile int32_t *education_demand; /* 0x00EA5C94, player 0 */
    volatile int32_t *entertainment_demand; /* 0x00EA5C98, player 0 */
    volatile int32_t *religion_demand; /* 0x00EA5C90, player 0 */
    const int32_t *houses_missing_courthouse; /* 0x00EA5B98, player 0 */
    const int32_t *houses_missing_any_courthouse; /* 0x00EA5FBC, player 0 */
    const int32_t *houses_missing_dentist; /* 0x00EA5B94, player 0 */
    const int32_t *houses_missing_health; /* 0x00EA5BAC, player 0 */
    const int32_t *houses_missing_more_education; /* 0x00EA5B80, player 0 */
    const int32_t *houses_missing_education; /* 0x00EA5B84, player 0 */
    const int32_t *houses_missing_more_entertainment; /* 0x00EA5B7C, player 0 */
    const int32_t *houses_missing_entertainment; /* 0x00EA5BF8, player 0 */
    const int32_t *houses_missing_religion; /* 0x00EA5BC0, player 0 */
    const int32_t *houses_missing_second_religion; /* 0x00EA5BC4, player 0 */
    const int32_t *houses_missing_third_religion; /* 0x00EA5BC8, player 0 */
} PharaohAdvisorReasonState;

void pharaoh_city_ratings_advisor_reasons(PharaohAdvisorReasonState *state);

#endif

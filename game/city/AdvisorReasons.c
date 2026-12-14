#include "city/AdvisorReasons.h"
#include "city/MoodCauseIds.h"

void CityRatingsAdvisorReasons(AdvisorReasonState *s)
{
    int32_t largest;
    switch ((*s->sentimentLowMoodCause)) {
        case LowMoodCauseFood: (*s->noImmigrationCause) = 2; break;
        case LowMoodCauseJobs: (*s->noImmigrationCause) = 1; break;
        case LowMoodCauseTaxes: (*s->noImmigrationCause) = 3; break;
        case LowMoodCauseWages: (*s->noImmigrationCause) = 0; break;
        case LowMoodCauseSlums: (*s->noImmigrationCause) = 4; break;
        default: (*s->noImmigrationCause) = 5; break;
    }
    (*s->healthDemand) = 0;
    largest = 0;
    if ((*s->housesMissingCourthouse) > 0 ||
        (*s->housesMissingAnyCourthouse) > 0) {
        if ((*s->housesMissingCourthouse) < (*s->housesMissingAnyCourthouse)) {
            (*s->healthDemand) = 4;
            largest = (*s->housesMissingAnyCourthouse);
        } else {
            (*s->healthDemand) = 1;
            largest = (*s->housesMissingCourthouse);
        }
    }
    if (largest < (*s->housesMissingDentist)) {
        (*s->healthDemand) = 2;
        largest = (*s->housesMissingDentist);
    }
    if (largest < (*s->housesMissingHealth)) (*s->healthDemand) = 3;

    (*s->educationDemand) = 0;
    if ((*s->housesMissingEducation) < (*s->housesMissingMoreEducation))
        (*s->educationDemand) = 1;
    else if ((*s->housesMissingMoreEducation) < (*s->housesMissingEducation))
        (*s->educationDemand) = 2;
    else if ((*s->housesMissingMoreEducation) != 0 ||
             (*s->housesMissingEducation) != 0)
        (*s->educationDemand) = 3;

    (*s->entertainmentDemand) = 0;
    if ((*s->housesMissingMoreEntertainment) < (*s->housesMissingEntertainment))
        (*s->entertainmentDemand) = 1;
    else if ((*s->housesMissingMoreEntertainment) != 0)
        (*s->entertainmentDemand) = 2;

    (*s->religionDemand) = 0;
    largest = 0;
    if ((*s->housesMissingReligion) > 0) {
        (*s->religionDemand) = 1;
        largest = (*s->housesMissingReligion);
    }
    if (largest < (*s->housesMissingSecondReligion)) {
        (*s->religionDemand) = 2;
        largest = (*s->housesMissingSecondReligion);
    }
    if (largest < (*s->housesMissingThirdReligion)) (*s->religionDemand) = 3;
}

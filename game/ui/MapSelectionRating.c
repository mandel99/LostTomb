#include "ui/MapSelectionRating.h"

static int32_t AddNativeI32(int32_t left, int32_t right)
{
    return (int32_t)((uint32_t)left + (uint32_t)right);
}

int32_t MapSelectionRating(
    const MapSelectionRatingInput *input)
{
    int32_t rating = AddNativeI32(input->ratingTerms[3],
        (int32_t)((uint32_t)AddNativeI32(input->ratingTerms[1],
            AddNativeI32((int32_t)((uint32_t)input->ratingTerms[2] * 10u),
                input->ratingTerms[0])) * 2u));
    int32_t markedEventCount = 0;
    int32_t godWeight = 0;

    if (input->populationRatingEnabled != 0 && input->population > 500) {
        if (input->population < 2001) rating = AddNativeI32(rating, 20);
        else if (input->population < 4001) rating = AddNativeI32(rating, 50);
        else if (input->population < 8001) rating = AddNativeI32(rating, 80);
        else rating = AddNativeI32(rating, 100);
    }

    if (input->invasionCount > 0) {
        if (input->invasionCount < 3) rating = AddNativeI32(rating, 40);
        else if (input->invasionCount < 5) rating = AddNativeI32(rating, 60);
        else if (input->invasionCount < 11) rating = AddNativeI32(rating, 80);
        else rating = AddNativeI32(rating, 100);
    }

    /* The native reverse scan counts event records 1..count-1, not record 0. */
    if (input->eventCount > 0) {
        for (int32_t index = input->eventCount - 1; index > 0; --index) {
            if (input->events[index].type == EventRequest) ++markedEventCount;
        }
    }
    if (markedEventCount > 5) {
        if (markedEventCount < 11) rating = AddNativeI32(rating, 40);
        else if (markedEventCount < 21) rating = AddNativeI32(rating, 60);
        else if (markedEventCount < 31) rating = AddNativeI32(rating, 80);
        else rating = AddNativeI32(rating, 100);
    } else {
        rating = AddNativeI32(rating, 20);
    }

    for (int32_t index = 0; index < 5; ++index) {
        if (input->godSettings[index] == 1) ++godWeight;
        else if (input->godSettings[index] == 2) godWeight += 2;
    }
    if (godWeight > 0) {
        if (godWeight < 3) return AddNativeI32(rating, 20);
        if (godWeight < 6) return AddNativeI32(rating, 50);
        if (godWeight < 9) return AddNativeI32(rating, 80);
        rating = AddNativeI32(rating, 100);
    }
    return rating;
}

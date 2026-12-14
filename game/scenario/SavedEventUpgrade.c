#include "scenario/SavedEventUpgrade.h"

static int16_t ExpandedResource(int16_t value)
{
    return value > 30 ? (int16_t)((uint16_t)value + 5u) : value;
}

void SavedEventsUpgradeResources(const int16_t *count,
    ScenarioEvent *events, int32_t prices[5][2],
    const int32_t defaultPrices[5][2])
{
    const int32_t size = *count;
    for (int32_t i = 0; i < size; ++i) {
        ScenarioEvent *const event = &events[i];
        if (!EventTypeUsesResource(event)) continue;
        ScenarioValue *const value = &event->item;
        value->value = ExpandedResource(value->value);
        int16_t fixed = ExpandedResource(value->fixed);
        int16_t minimum = ExpandedResource(value->min);
        int16_t maximum = ExpandedResource(value->max);
        int16_t last = maximum;
        if (fixed < 0) {
            if (minimum < 0) {
                if (maximum >= 0) { last = -1; fixed = maximum; }
                goto checkMinimum;
            }
            fixed = minimum;
            minimum = -1;
        } else {
checkMinimum:
            maximum = last;
            if (minimum >= 0) goto store;
        }
        last = maximum;
        if (maximum >= 0) { last = -1; minimum = maximum; }
store:
        value->fixed = fixed;
        value->min = minimum;
        value->max = last;
    }
    for (int32_t i = 0; i < 5; ++i) {
        const int32_t sell = defaultPrices[i][1];
        prices[i][0] = defaultPrices[i][0];
        prices[i][1] = sell;
    }
}

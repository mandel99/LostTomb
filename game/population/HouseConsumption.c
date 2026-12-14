#include "population/HouseConsumption.h"
#include <stddef.h>

_Static_assert(sizeof(HouseEconomyRecord) == 264,
    "native building stride");
_Static_assert(offsetof(HouseEconomyRecord, size) == 3,
    "house size BYTE");
_Static_assert(offsetof(HouseEconomyRecord, level) == 0x12,
    "house model signed WORD");
_Static_assert(offsetof(HouseEconomyRecord, beer) == 0x64,
    "beer signed WORD");
_Static_assert(offsetof(HouseEconomyRecord, pottery) == 0x66,
    "pottery signed WORD");
_Static_assert(offsetof(HouseEconomyRecord, linen) == 0x68,
    "linen signed WORD");
_Static_assert(offsetof(HouseEconomyRecord, jewelry) == 0x6a,
    "jewelry signed WORD");
_Static_assert(offsetof(HouseModel, pottery) == 0x2c &&
    offsetof(HouseModel, linen) == 0x30 &&
    offsetof(HouseModel, jewelry) == 0x34 &&
    offsetof(HouseModel, beer) == 0x38,
    "native house goods model DWORDs");

static int32_t SignedWord32(uint32_t bits)
{
    return bits <= INT32_MAX ? (int32_t)bits :
        (int32_t)(bits & INT32_MAX) - INT32_MAX - 1;
}

static int32_t HouseQuantity(int32_t quantity, uint8_t size)
{
    uint32_t bits = (uint32_t)quantity;
    if (size > 1) {
        bits <<= 2;
    }
    return SignedWord32(bits);
}

static int32_t DailyHouseGoodUse(int32_t quantity, const int32_t extra[3],
    int32_t beer, int32_t jewelry)
{
    const int32_t remainder = quantity % 4;
    if (remainder == 0) {
        return quantity / 4;
    }
    if (remainder > 0) {
        return extra[remainder - 1];
    }
    /* Native negative indices alias the already scaled beer and jewelry
     * locals, then saved EBX. 451C50 zeroes EBX and its only 4528B0 call
     * preserves that value through both 454B40 call sites. */
    if (remainder == -1) {
        return beer;
    }
    if (remainder == -2) {
        return jewelry;
    }
    return 0;
}

static void ConsumeInventory(volatile int16_t *inventory, int32_t amount)
{
    if (amount > 0) {
        const int32_t stock = *inventory;
        *inventory = stock < amount ? 0 : (int16_t)(stock - amount);
    }
}

void HouseConsumeGoods(const HouseConsumptionContext *c,
    int32_t building)
{
    static const int32_t extraUse[4][3] = {
        {1, 1, 0}, {0, 0, 1}, {0, 1, 1}, {0, 0, 1}
    };
    volatile HouseEconomyRecord *house = &c->buildings[building];
    const int16_t level = house->level;
    const uint8_t size = house->size;
    const volatile HouseModel *model = &c->models[level];
    const int32_t pottery = HouseQuantity(model->pottery, size);
    const int32_t linen = HouseQuantity(model->linen, size);
    const int32_t jewelry = HouseQuantity(model->jewelry, size);
    const int32_t beer = HouseQuantity(model->beer, size);
    const int32_t phase = *c->day % 4;
    const int32_t *extra = extraUse[phase];
    const int32_t beerUse = DailyHouseGoodUse(beer, extra, beer, jewelry);
    const int32_t potteryUse = DailyHouseGoodUse(pottery, extra, beer, jewelry);
    const int32_t linenUse = DailyHouseGoodUse(linen, extra, beer, jewelry);
    const int32_t jewelryUse = DailyHouseGoodUse(jewelry, extra, beer, jewelry);

    ConsumeInventory(&house->beer, beerUse);
    ConsumeInventory(&house->pottery, potteryUse);
    ConsumeInventory(&house->linen, linenUse);
    ConsumeInventory(&house->jewelry, jewelryUse);
}

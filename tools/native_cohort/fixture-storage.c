#include <stdint.h>
#include "pharaoh/commerce/storage_source.h"
#define PTR(t,a) ((t *)(uintptr_t)(uint32_t)(a))
/* Storage source cohort: 0x0045BB50 with its actual distance child 0x0045DC50. */
typedef struct FixtureCase {int32_t building,resource,require;} FixtureCase;

__declspec(dllexport) int32_t __cdecl fixture_run(const FixtureCase *f)
{
 PharaohWaterTargetContext d={0};
 PharaohStorageSourceContext c;
 d.difference_x=PTR(volatile uint32_t,0xd3b4fc);
 d.difference_y=PTR(volatile uint32_t,0xd3b4f8);
 c.buildings=PTR(const PharaohBuildingTypeRecord,0x7999d8);
 c.slots=PTR(const PharaohStorageSourceSlot,0x7900bc);
 c.slot_count=PTR(const int32_t,0x78d788);
 c.players=PTR(const uint8_t,0xea1870);
 c.current_player=PTR(const uint32_t,0xeaac28);
 c.distance=&d;
 c.result_x=PTR(int32_t,0xd3b4e4);
 c.result_y=PTR(int32_t,0xd3b4e0);
 return pharaoh_storage_find_source(&c,f->building,f->resource,(int8_t)f->require);
}

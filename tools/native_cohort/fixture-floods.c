#include <stdint.h>
#include "pharaoh/simulation/flood_canals.h"
#define PTR(t,a) ((t *)(uintptr_t)(uint32_t)(a))
/* Flood canal cohort: 0x00468590, 0x004BECC0, 0x004BEB90.
 * The clean context is bound to the native globals; the runner seeds both
 * sides identically. Water-lift neighbours (type 0x5A, 0x00487EC0) are kept
 * out of the replay domain, so the image-update contexts stay NULL. */
typedef struct FixtureCase {uint32_t op;int32_t tile;uint32_t tile_record;uint32_t world;} FixtureCase;

__declspec(dllexport) uint32_t __cdecl fixture_run(const FixtureCase *f)
{
 PharaohFloodCanalContext c={0};
 c.world=PTR(PharaohFloodWorld,f->world);
 c.buildings=PTR(PharaohBuildingTypeRecord,0x7999d8);
 c.terrain=PTR(uint32_t,0xaf598c);
 c.tile_images=PTR(uint32_t,0xb7482c);
 c.building_ids=PTR(const int16_t,0xb4e6fc);
 c.footprint_flags=PTR(const uint8_t,0xb285cc);
 c.visited=PTR(uint8_t,0xae8e7c);
 c.canal_image_base=PTR(const int32_t,0xf56b84);
 c.queue=PTR(int32_t,0x78c414);
 c.queue_head=PTR(int32_t,0x78c410);
 c.queue_tail=PTR(int32_t,0x78c40c);
 c.mark_cursor=PTR(int32_t,0xbc9768);
 c.neighbor_offsets=PTR(const int32_t,0x5cd678);
 if(f->op==0)pharaoh_canal_flood_fill(&c,f->tile);
 else if(f->op==1)pharaoh_fill_canal_at(&c,PTR(const PharaohFloodTile,f->tile_record));
 else pharaoh_floods_fill_canals(&c);
 return 0;
}

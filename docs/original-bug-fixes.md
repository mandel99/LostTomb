# Fixes of original game bugs

The reconstruction follows the original executable. The fixes below are
deliberate deviations from it. Each one is written as
`if (OriginalBugFixes) { fixed } else { original }` and marked in the source
with the comment "Fix of an original game bug", so the faithful path is kept.

## Switch

`game/core/OriginalBugFixes.h` declares `extern int OriginalBugFixes;`. It is 1
by default. `WinMain` calls `OriginalBugFixesInitialize()`, which sets it to 0
when the environment variable `LOSTTOMB_ORIGINAL_BUGS` is `1`. The lockstep
comparison with the original game sets this variable for LostTomb.

## Fixes

1. **Spawn tile.** A walker is created at the shared result cells of the latest
   road search. The patrol search of a market trader or an entertainer, or the
   source search of a market buyer, overwrites them, so the next walker of the
   same pass started far from its building (market buyers, the second market
   trader, the musician and the dancer of a pavilion). The building's road
   access is searched again before these spawns
   (`OwnRoadAccess` in `game/building/WalkerGenerationLive.c`). Native huts,
   gathering grounds, gatherers and hunters keep their own start tiles.
2. **Home road.** Tax collectors, architects, law walkers (courthouse, senate,
   police), firemen and entertainers are created at the road access but leave
   and return by the first road within two tiles, so their hidden walk ended at
   another road. They now use the current road access both ways, with the
   two-tile search as the fallback (`HomeRoadWithin` in
   `game/platform/WindowsSimulation.c`; `CrossCountryRoamer`,
   `WalkerFiremanActionLive` and `WalkerEntertainerActionLive` use the tile it
   finds).
3. **Ghost architect and tax collector.** A cross-country roamer returning home
   stays hidden after its crossing. It is shown again when it does not climb a
   bridge (`heightAdjustedTicks` is 0).
4. **Frozen obelisk.** Obelisks of one size share one set of work spots, filled
   only when an obelisk is placed. With two obelisks the first used up the work
   of the second, whose construction stopped for good. `LaborerFindObeliskJob`
   refills the spots when the current part has spots but none with work left.
5. **Storage and granary special orders.** Demolition frees the special orders
   slot, and `BuildingReleaseLinks` freed it a second time, when a store built
   since may own it, so a third store came to share the orders of the second.
   The second release now frees the slot only when it belongs to the deleted
   building or to nobody. Ferry queues are unchanged.
6. **Floodplain flag of a cleared flooded tile.** `MapClearBuildingRect`
   (0x0047C2B0) keeps only the water bit of a water tile (0x0047C3E0), so
   ruins cleared under the flood took the floodplain flag away from their
   tiles. The water and floodplain bits are now both kept.
7. **Legion aboard a ship with a mop-up order.** The legion update
   (0x004B8B20) also gave the mop-up order to soldiers aboard a transport
   ship, who then became active on the map. The landing
   (`TransportLegionLand`, 0x004A44F0) linked each soldier on the landing tile
   without taking him off his old one, so the walker lists of two tiles could
   form a ring and the game froze at the landing. The order now leaves out
   soldiers aboard, and the landing takes each soldier off his old tile first.
8. **Black holes after reloading a collapsed building.** A collapsed building
   stays a Rubble record for about 46 ticks after its tiles were cleared. A
   save loaded in that window put the building back on the map (0x00485F70),
   and so did a map rotation for shrines, statues, gates, water buildings,
   venues, temple complexes and monuments (0x0046D840), and a demolition for
   venue plazas. The later delete left the tiles with a building id but no
   building. The next load drew them black, and a flood demolished whichever
   building had reused the id. These three passes now leave Rubble records
   off the map. Tiles already damaged in an existing save stay as they are.

## Verification

- The C fixes are compiled; they were not run against a game session.
- The same fixes exist in the web port, with tests there.
- Fix 3 was not reproduced in a game.

## Not ported yet

- Buildings destroyed on the floodplain still leave burning ruins there, as in
  the original. A game crash on the floodplain after naval invasions is not
  reproduced yet.

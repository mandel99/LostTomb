#ifndef PHARAOH_FORMATION_MORALE_LIVE_H
#define PHARAOH_FORMATION_MORALE_LIVE_H
#include "pharaoh/military/legion_orders.h"
/* 0x004B7960: slots 1..49, slot 0 unused; backing must contain 50 slots. */
void pharaoh_formation_update_morale_live(PharaohNativeLegionRecord *formations);
#endif

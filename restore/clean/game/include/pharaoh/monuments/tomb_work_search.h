#ifndef PHARAOH_MONUMENTS_TOMB_WORK_SEARCH_H
#define PHARAOH_MONUMENTS_TOMB_WORK_SEARCH_H
#include <stdint.h>
#include <stddef.h>
#include "pharaoh/monuments/monument_laborer_checks.h"


/* 0x00545BE0 */
int32_t pharaoh_tomb_find_work_e5(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id);
/* 0x005590C0 */
int32_t pharaoh_tomb_find_work_ea(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id);
/* 0x00556430 */
int32_t pharaoh_tomb_find_work_eb(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id);
/* 0x0054FB40 */
int32_t pharaoh_tomb_find_work_ec(PharaohMonumentLaborerContext *c, PharaohMonumentJobObject *tomb, int32_t walker_id);
#endif

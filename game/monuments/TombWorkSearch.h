#pragma once
#include <stdint.h>
#include <stddef.h>
#include "monuments/MonumentLaborerChecks.h"


/* 0x00545BE0 */
int32_t TombFindWorkSmall(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId);
/* 0x005590C0 */
int32_t TombFindWorkMedium(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId);
/* 0x00556430 */
int32_t TombFindWorkLarge(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId);
/* 0x0054FB40 */
int32_t TombFindWorkGrand(MonumentLaborerContext *c, MonumentJobObject *tomb, int32_t walkerId);

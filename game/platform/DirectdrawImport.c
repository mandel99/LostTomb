#include "platform/DirectdrawImport.h"
/* 0x0055C0E0: one indirect JMP via DDRAW.dll!DirectDrawCreate IAT. */
int32_t DirectdrawCreateImport(const DirectDrawImport *c,struct _GUID *guid,struct IDirectDraw **out,struct IUnknown *outer)
{ return (*c->create)(guid,out,outer); }

#include "pharaoh/platform/directdraw_import.h"
/* 0x0055C0E0: one indirect JMP via DDRAW.dll!DirectDrawCreate IAT. */
int32_t pharaoh_directdraw_create_import(const PharaohDirectDrawImport *c,struct _GUID *guid,struct IDirectDraw **out,struct IUnknown *outer)
{ return (*c->create)(guid,out,outer); }

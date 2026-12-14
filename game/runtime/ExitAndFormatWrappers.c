#include "runtime/ExitAndFormatWrappers.h"
#include <string.h>

/* 0x004BD290 */
int32_t StaticRegisterFloodDestructor(const ExitRegistrationBindings *c)
{
    return CrtRegisterExitCallback(c->registry, c->floodDestructor);
}

/* 0x004CDF90 */
int32_t StaticRegisterObjectADestructor(const ExitRegistrationBindings *c)
{
    return CrtRegisterExitCallback(c->registry, c->objectDestructorA);
}

/* 0x004CDFD0 */
int32_t StaticRegisterObjectBDestructor(const ExitRegistrationBindings *c)
{
    return CrtRegisterExitCallback(c->registry, c->objectDestructorB);
}

/* 0x00516590 */
int32_t StaticRegisterRoutingDestructor(const ExitRegistrationBindings *c)
{
    return CrtRegisterExitCallback(c->registry, c->routingDestructor);
}

/* 0x0053DA70 */
int32_t StaticRegisterSpriteDestructor(const ExitRegistrationBindings *c)
{
    return CrtRegisterExitCallback(c->registry, c->spriteDestructor);
}

/* 0x00567DCC */
void CrtEmitRuntimeBanner(const CrtFatalBindings *c)
{
    int32_t mode = *c->mode;
    if (mode == 1 || (mode == 0 && *c->bannerEnabled == 1)) {
        c->message(0xfc);
        CrtInitializer callback = *c->bannerCallback;
        if (callback != 0) callback();
        c->message(0xff);
    }
}

/* 0x005630E0 */
void CrtFatalMessage(const CrtFatalBindings *c,int32_t message)
{
    if (*c->mode == 1) CrtEmitRuntimeBanner(c);
    c->message(message);
    c->exitImport(0xff);
}

/* 0x00563105 */
void CrtFatalProcess(const CrtFatalBindings *c,int32_t message)
{
    if (*c->mode == 1) CrtEmitRuntimeBanner(c);
    c->message(message);
    c->exitProcess(0xff);
}

/* 0x00568EA2 */
void CrtFatalErrorTwo(const CrtFatalBindings *c)
{
    CrtFatalMessage(c, 2);
}

/* 0x005686F4 */
void CrtAbortRuntime(const CrtFatalBindings *c)
{
    c->message(10);
    c->signalRaise(0x16);
    CrtExitImmediate(c,3);
}

/* 0x005646ED */
void CrtExitNormal(const CrtFatalBindings *c,uint32_t code)
{
    c->exitCore(code,0,0);
}

/* 0x005646FE */
void CrtExitImmediate(const CrtFatalBindings *c,uint32_t code)
{
    c->exitCore(code,1,0);
}

/* 0x005646C0 */
void CrtRunInitializers(const CrtInitializerBindings *c)
{
    CrtInitializer init = *c->optionalInit;
    if (init != 0) init();
    CrtInitterm(c->cBegin,c->cEnd);
    CrtInitterm(c->cppBegin,c->cppEnd);
}

/* 0x00564507 */
char *CrtFormatReuseFixed(const CrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision)
{
    *c->reuse = 1;
    char *result = c->fixed(value,buffer,precision);
    *c->reuse = 0;
    return result;
}

/* 0x005644E0 */
char *CrtFormatReuseScientific(const CrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision,int32_t capitals)
{
    *c->reuse = 1;
    char *result = c->scientific(value,buffer,precision,capitals);
    *c->reuse = 0;
    return result;
}

/* 0x00568C8B */
uint32_t CrtConvertExtendedToDouble(const CrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out)
{
    return c->convert(value,out,c->doubleFormat);
}

/* 0x00568CA1 */
uint32_t CrtConvertExtendedToFloat(const CrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out)
{
    return c->convert(value,out,c->floatFormat);
}

/* 0x00569BF5 */
void CrtInitializeCodepageOnce(const CrtCodepageInitBindings *c)
{
    if (*c->initialized == 0) {
        (void)c->setCodepage(-3);
        *c->initialized = 1;
    }
}

/* 0x00561D89 */
uint32_t CrtCharacterMaskFour(const CrtCharacterBindings *c,int32_t ch)
{
    if (*c->localeWidth > 1) return c->classify(ch,4);
    return (uint32_t)((*c->characterTable)[ch] & 4u);
}

/* 0x00568EAB */
uint32_t CrtOpenDefaultSharing(CrtOpenShared openShared,const char *path,uint32_t flags,uint32_t mode)
{
    return openShared(path,flags,0x40,mode);
}

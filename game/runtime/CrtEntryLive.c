#include "runtime/CrtEntryLive.h"
static int32_t Filter(void *p,uint32_t code,void *pointers) {
    const CrtEntryLiveState *c=p;
    return c->exceptionFilter(c->user,code,pointers);
}
static void ExceptionExit(void *p,uint32_t code) {
    const CrtEntryLiveState *c=p;
    c->exitException(c->user,code);
}
static void StartupBody(void *p) {
    const CrtEntryLiveState *c=p;
    StartupInfoLive info;
    c->initMultibyte(c->user);
    *c->commandLine=c->getCommandLine(c->user);
    *c->environment=c->getEnvironment(c->user);
    c->initArgv(c->user);
    c->initEnvp(c->user);
    c->initCrt(c->user);
    info.flags=0;
    c->getStartupInfo(c->user,&info);
    char *tail=c->winmainTail(c->user);
    int32_t show=(info.flags&1u)?info.showWindow:10;
    void *module=c->moduleHandle(c->user,0);
    int32_t status=c->winmain(c->user,module,0,tail,show);
    c->exitNormal(c->user,status);
    /* This is also the native filter's instruction address; normally exit
       never returns. Do not invent the compiler frame's exception pointers. */
    uint32_t code;
    void *pointers=c->frameExceptionPointers(c->user,&code);
    (void)c->exceptionFilter(c->user,code,pointers);
}
void CrtEntryLive(const CrtEntryLiveState *c) {
    uint32_t version=c->getVersion(c->user);
    uint32_t minor=(version>>8)&255u,major=version&255u;
    *c->minorVersion=minor;
    *c->majorVersion=major;
    *c->combinedVersion=major*256u+minor;
    *c->platform=version>>16;
    if(!c->heapInit(c->user,0)) c->startupError(c->user,28);
    c->runStartupScope(c->user,StartupBody,Filter,ExceptionExit,(void *)c);
}

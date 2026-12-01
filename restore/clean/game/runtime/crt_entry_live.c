#include "pharaoh/runtime/crt_entry_live.h"
static int32_t filter(void *p,uint32_t code,void *pointers) {
    const PharaohCrtEntryLive *c=p;
    return c->exception_filter(c->user,code,pointers);
}
static void exception_exit(void *p,uint32_t code) {
    const PharaohCrtEntryLive *c=p;
    c->exit_exception(c->user,code);
}
static void startup_body(void *p) {
    const PharaohCrtEntryLive *c=p;
    PharaohStartupInfoLive info;
    c->init_multibyte(c->user);
    *c->command_line=c->get_command_line(c->user);
    *c->environment=c->get_environment(c->user);
    c->init_argv(c->user);
    c->init_envp(c->user);
    c->init_crt(c->user);
    info.flags=0;
    c->get_startup_info(c->user,&info);
    char *tail=c->winmain_tail(c->user);
    int32_t show=(info.flags&1u)?info.show_window:10;
    void *module=c->module_handle(c->user,0);
    int32_t status=c->winmain(c->user,module,0,tail,show);
    c->exit_normal(c->user,status);
    /* This is also the native filter's instruction address; normally exit
       never returns. Do not invent the compiler frame's exception pointers. */
    uint32_t code;
    void *pointers=c->frame_exception_pointers(c->user,&code);
    (void)c->exception_filter(c->user,code,pointers);
}
void pharaoh_crt_entry_live(const PharaohCrtEntryLive *c) {
    uint32_t version=c->get_version(c->user);
    uint32_t minor=(version>>8)&255u,major=version&255u;
    *c->minor_version=minor;
    *c->major_version=major;
    *c->combined_version=major*256u+minor;
    *c->platform=version>>16;
    if(!c->heap_init(c->user,0)) c->startup_error(c->user,28);
    c->run_startup_scope(c->user,startup_body,filter,exception_exit,(void *)c);
}

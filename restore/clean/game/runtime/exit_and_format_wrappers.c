#include "pharaoh/runtime/exit_and_format_wrappers.h"
#include <string.h>

/* 0x004BD290 */
int32_t pharaoh_static_register_flood_destructor(const PharaohExitRegistrationBindings *c)
{
    return pharaoh_crt_register_exit_callback(c->registry, c->flood_destructor);
}

/* 0x004CDF90 */
int32_t pharaoh_static_register_object_a_destructor(const PharaohExitRegistrationBindings *c)
{
    return pharaoh_crt_register_exit_callback(c->registry, c->object_destructor_a);
}

/* 0x004CDFD0 */
int32_t pharaoh_static_register_object_b_destructor(const PharaohExitRegistrationBindings *c)
{
    return pharaoh_crt_register_exit_callback(c->registry, c->object_destructor_b);
}

/* 0x00516590 */
int32_t pharaoh_static_register_routing_destructor(const PharaohExitRegistrationBindings *c)
{
    return pharaoh_crt_register_exit_callback(c->registry, c->routing_destructor);
}

/* 0x0053DA70 */
int32_t pharaoh_static_register_sprite_destructor(const PharaohExitRegistrationBindings *c)
{
    return pharaoh_crt_register_exit_callback(c->registry, c->sprite_destructor);
}

/* 0x00567DCC */
void pharaoh_crt_emit_runtime_banner(const PharaohCrtFatalBindings *c)
{
    int32_t mode = *c->mode;
    if (mode == 1 || (mode == 0 && *c->banner_enabled == 1)) {
        c->message(0xfc);
        PharaohCrtInitializer callback = *c->banner_callback;
        if (callback != 0) callback();
        c->message(0xff);
    }
}

/* 0x005630E0 */
void pharaoh_crt_fatal_message(const PharaohCrtFatalBindings *c,int32_t message)
{
    if (*c->mode == 1) pharaoh_crt_emit_runtime_banner(c);
    c->message(message);
    c->exit_import(0xff);
}

/* 0x00563105 */
void pharaoh_crt_fatal_process(const PharaohCrtFatalBindings *c,int32_t message)
{
    if (*c->mode == 1) pharaoh_crt_emit_runtime_banner(c);
    c->message(message);
    c->exit_process(0xff);
}

/* 0x00568EA2 */
void pharaoh_crt_fatal_error_two(const PharaohCrtFatalBindings *c)
{
    pharaoh_crt_fatal_message(c, 2);
}

/* 0x005686F4 */
void pharaoh_crt_abort_runtime(const PharaohCrtFatalBindings *c)
{
    c->message(10);
    c->signal_raise(0x16);
    pharaoh_crt_exit_immediate(c,3);
}

/* 0x005646ED */
void pharaoh_crt_exit_normal(const PharaohCrtFatalBindings *c,uint32_t code)
{
    c->exit_core(code,0,0);
}

/* 0x005646FE */
void pharaoh_crt_exit_immediate(const PharaohCrtFatalBindings *c,uint32_t code)
{
    c->exit_core(code,1,0);
}

/* 0x005646C0 */
void pharaoh_crt_run_initializers(const PharaohCrtInitializerBindings *c)
{
    PharaohCrtInitializer init = *c->optional_init;
    if (init != 0) init();
    pharaoh_crt_initterm(c->c_begin,c->c_end);
    pharaoh_crt_initterm(c->cpp_begin,c->cpp_end);
}

/* 0x00564507 */
char *pharaoh_crt_format_reuse_fixed(const PharaohCrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision)
{
    *c->reuse = 1;
    char *result = c->fixed(value,buffer,precision);
    *c->reuse = 0;
    return result;
}

/* 0x005644E0 */
char *pharaoh_crt_format_reuse_scientific(const PharaohCrtFormatReuseBindings *c,const double *value,char *buffer,int32_t precision,int32_t capitals)
{
    *c->reuse = 1;
    char *result = c->scientific(value,buffer,precision,capitals);
    *c->reuse = 0;
    return result;
}

/* 0x00568C8B */
uint32_t pharaoh_crt_convert_extended_to_double(const PharaohCrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out)
{
    return c->convert(value,out,c->double_format);
}

/* 0x00568CA1 */
uint32_t pharaoh_crt_convert_extended_to_float(const PharaohCrtFloatConversionBindings *c,const uint16_t *value,uint32_t *out)
{
    return c->convert(value,out,c->float_format);
}

/* 0x00569BF5 */
void pharaoh_crt_initialize_codepage_once(const PharaohCrtCodepageInitBindings *c)
{
    if (*c->initialized == 0) {
        (void)c->set_codepage(-3);
        *c->initialized = 1;
    }
}

/* 0x00561D89 */
uint32_t pharaoh_crt_character_mask_four(const PharaohCrtCharacterBindings *c,int32_t ch)
{
    if (*c->locale_width > 1) return c->classify(ch,4);
    return (uint32_t)((*c->character_table)[ch] & 4u);
}

/* 0x00568EAB */
uint32_t pharaoh_crt_open_default_sharing(uint32_t (*open_shared)(const char *,uint32_t,uint32_t,uint32_t),const char *path,uint32_t flags,uint32_t mode)
{
    return open_shared(path,flags,0x40,mode);
}

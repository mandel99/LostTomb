#include "pharaoh/runtime/crt_process_live.h"

/* 0x0056470F */
void pharaoh_crt_cleanup_and_exit(const PharaohCrtExitContext *c,
    uint32_t exit_code, int32_t quick, int32_t return_to_caller)
{
    if (*c->exit_started == 1) {
        void *process = c->get_current_process(c->user_data);
        (void)c->terminate_process(c->user_data,process,exit_code);
    }
    *c->cleanup_started = 1;
    *c->return_flag = (uint8_t)return_to_caller;
    if (quick == 0) {
        PharaohCrtInitializer *begin = *c->onexit_begin;
        if (begin != NULL) {
            /* Address comparisons, not C pointer ordering between distinct arrays.
               Native re-reads the lower bound after every callback. */
            uintptr_t cursor = (uintptr_t)*c->onexit_end - sizeof(PharaohCrtInitializer);
            while (cursor >= (uintptr_t)begin) {
                PharaohCrtInitializer f = *(PharaohCrtInitializer *)cursor;
                if (f != NULL) f();
                cursor -= sizeof(PharaohCrtInitializer);
                begin = *c->onexit_begin;
            }
        }
        pharaoh_crt_initterm(c->pre_terminators,c->pre_terminators+2);
    }
    pharaoh_crt_initterm(c->terminators,c->terminators+2);
    if (return_to_caller == 0) {
        *c->exit_started = 1;
        c->exit_process(c->user_data,exit_code);
    }
}

/* 0x00567A4D */
void pharaoh_crt_initialize_arguments(const PharaohCrtArgumentsContext *c)
{
    int32_t count, characters;
    const uint8_t *source, *command;
    char **arguments;
    if (*c->multibyte_initialized == 0) c->initialize_multibyte(c->user_data);
    (void)c->get_module_filename(c->user_data,NULL,c->module_name,0x104);
    command = *c->command_line;
    *c->program_name = c->module_name;
    source = *command == 0 ? c->module_name : command;
    pharaoh_crt_parse_command_line(c->multibyte,source,NULL,NULL,&count,&characters);
    /* Native PE32 layout: exactly four bytes per pointer. */
    arguments = pharaoh_crt_malloc(c->heap,(uint32_t)characters+(uint32_t)count*4u);
    if (arguments == NULL) c->fatal_error(c->user_data,8);
    pharaoh_crt_parse_command_line(c->multibyte,source,arguments,
        (uint8_t *)arguments+(uint32_t)count*4u,&count,&characters);
    *c->argument_vector = arguments;
    *c->argument_count = (int32_t)((uint32_t)count-1u);
}

#include "pharaoh/runtime/application_settings_shutdown.h"

void pharaoh_application_settings_shutdown(
    const PharaohApplicationSettingsShutdownContext *context)
{
    (void)pharaoh_file_write_all(context->file_writer,
        context->settings_filename,
        context->settings_file, (uint32_t)sizeof *context->settings_file);
    (void)pharaoh_file_write_all(context->file_writer,
        context->map_info_filename,
        context->map_info_file_buffer, PHARAOH_MAP_INFO_SETTINGS_BYTES);
    pharaoh_status_log_format(context->removed_manmades_status, NULL,
        (int32_t)((uint32_t)context->removed_manmades_count + UINT32_C(1)),
        context->status_log_state,
        context->status_log_operations);

    if (context->owned_allocation_1 != NULL) {
        context->memory_operations->heap_free(context->owned_allocation_1);
    }
    if (context->owned_allocation_2 != NULL) {
        context->memory_operations->heap_free(context->owned_allocation_2);
    }
    if (*context->owned_allocation_3 != NULL) {
        context->memory_operations->free(*context->owned_allocation_3);
        *context->owned_allocation_3 = NULL;
    }
    if (*context->owned_allocation_4 != NULL) {
        context->memory_operations->free(*context->owned_allocation_4);
        *context->owned_allocation_4 = NULL;
    }
}

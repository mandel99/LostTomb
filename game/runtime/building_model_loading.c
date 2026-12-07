#include "pharaoh/runtime/building_model_loading.h"

#include "pharaoh/runtime/settings_ini.h"

/* Complete C translation of Pharaoh.exe 0x00540C90. The rows are counted
   from the buildings key; the records are parsed field by field in their
   native order. */
int32_t pharaoh_building_model_load(const PharaohBuildingModelLoadContext *c)
{
    const PharaohModelTextLoad *const t = c->text;
    const uint8_t *text;
    int32_t size;
    if (!pharaoh_model_text_open(t, c->filenames[*c->difficulty],
            c->no_screen_text, c->no_file_text)) return 0;
    size = t->operations->file_size(t->operations->user_data,
        c->filenames[*c->difficulty]);
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->buildings_key, size);
    if (!pharaoh_model_text_confirm_rows(t,
            pharaoh_model_text_count_rows(text, size),
            PHARAOH_BUILDING_MODEL_EXPECTED_ROWS, c->row_count_format,
            c->prompt_caption)) return 0;
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->buildings_key, size);
    (void)pharaoh_model_text_parse_rows(t, text, size,
        (int32_t *)(void *)c->building_models,
        PHARAOH_BUILDING_MODEL_RECORD_COUNT,
        PHARAOH_BUILDING_MODEL_FIELD_COUNT);
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->houses_key, size);
    (void)pharaoh_model_text_parse_rows(t, text, size,
        (int32_t *)(void *)c->house_models, PHARAOH_HOUSE_MODEL_RECORD_COUNT,
        PHARAOH_HOUSE_MODEL_FIELD_COUNT);
    t->operations->log(t->operations->user_data, c->loaded_text);
    return 1;
}

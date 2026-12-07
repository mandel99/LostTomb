#include "pharaoh/runtime/figure_model_loading.h"

#include "pharaoh/runtime/settings_ini.h"

/* Complete C translation of Pharaoh.exe 0x00540ED0. The native walks the
   enemy rows as nation groups of five; they are the 60 consecutive records
   before the figure table. */
int32_t pharaoh_figure_model_load(const PharaohFigureModelLoadContext *c)
{
    const PharaohModelTextLoad *const t = c->text;
    const uint8_t *text;
    int32_t size;
    if (!pharaoh_model_text_open(t, c->filenames[*c->difficulty],
            c->no_screen_text, c->no_file_text)) return 0;
    size = t->operations->file_size(t->operations->user_data,
        c->filenames[*c->difficulty]);
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->figures_key, size);
    if (!pharaoh_model_text_confirm_rows(t,
            pharaoh_model_text_count_rows(text, size),
            PHARAOH_FIGURE_MODEL_EXPECTED_ROWS, c->row_count_format,
            c->prompt_caption)) return 0;
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->figures_key, size);
    (void)pharaoh_model_text_parse_rows(t, text, size,
        (int32_t *)(void *)c->figure_models, PHARAOH_FIGURE_MODEL_RECORD_COUNT,
        PHARAOH_FIGURE_MODEL_FIELD_COUNT);
    text = *t->spare_screen;
    text += pharaoh_ini_find_key((const char *)text, c->enemies_key, size);
    (void)pharaoh_model_text_parse_rows(t, text, size,
        (int32_t *)(void *)c->enemy_models,
        PHARAOH_ENEMY_MODEL_NATION_COUNT * PHARAOH_ENEMY_MODEL_TYPE_COUNT,
        PHARAOH_FIGURE_MODEL_FIELD_COUNT);
    t->operations->log(t->operations->user_data, c->loaded_text);
    return 1;
}

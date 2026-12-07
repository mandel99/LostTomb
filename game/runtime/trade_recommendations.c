#include "pharaoh/runtime/trade_recommendations.h"

/* Complete C translation of Pharaoh.exe 0x00541310. */
int32_t pharaoh_trade_recommendations_load(
    const PharaohTradeModelLoadContext *c)
{
    const PharaohModelTextLoad *const t = c->text;
    int32_t size;
    if (!pharaoh_model_text_open(t, c->filename, c->no_screen_text,
            c->no_file_text)) return 0;
    size = t->operations->file_size(t->operations->user_data, c->filename);
    if (!pharaoh_model_text_confirm_rows(t,
            pharaoh_model_text_count_rows(*t->spare_screen, size),
            PHARAOH_TRADE_RECOMMENDATION_ROWS, c->row_count_format,
            c->prompt_caption)) return 0;
    (void)pharaoh_model_text_parse_rows(t, *t->spare_screen, size,
        &c->recommendations[0][0], PHARAOH_TRADE_RECOMMENDATION_ROWS,
        PHARAOH_TRADE_RECOMMENDATION_COLUMNS);
    t->operations->log(t->operations->user_data, c->loaded_text);
    return 1;
}

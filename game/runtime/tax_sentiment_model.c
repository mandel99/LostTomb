#include "pharaoh/runtime/tax_sentiment_model.h"

/* Complete C translation of Pharaoh.exe 0x00541160. On a row mismatch the
   native prompt (the 68-byte line count text plus the continue question)
   overruns its 92-byte stack buffer into the return address, so the
   original faults after a Yes answer; the C truncates the prompt instead. */
int32_t pharaoh_tax_sentiment_model_load(
    const PharaohTaxSentimentModelLoadContext *c)
{
    const PharaohModelTextLoad *const t = c->text;
    int32_t size;
    if (!pharaoh_model_text_open(t, c->filenames[*c->difficulty],
            c->no_screen_text, c->no_file_text)) return 0;
    size = t->operations->file_size(t->operations->user_data,
        c->filenames[*c->difficulty]);
    if (!pharaoh_model_text_confirm_rows(t,
            pharaoh_model_text_count_rows(*t->spare_screen, size),
            PHARAOH_TAX_MODEL_TAX_PERCENTAGES, c->row_count_format,
            c->prompt_caption)) return 0;
    (void)pharaoh_model_text_parse_rows(t, *t->spare_screen, size,
        &c->model->by_tax_percentage[0][0], PHARAOH_TAX_MODEL_TAX_PERCENTAGES,
        PHARAOH_TAX_MODEL_INDEX_COUNT);
    t->operations->log(t->operations->user_data, c->loaded_text);
    return 1;
}

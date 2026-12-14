#include "runtime/TaxSentimentModel.h"

/* Complete C translation of Pharaoh.exe 0x00541160. On a row mismatch the
   native prompt (the 68-byte line count text plus the continue question)
   overruns its 92-byte stack buffer into the return address, so the
   original faults after a Yes answer; the C truncates the prompt instead. */
int32_t TaxSentimentModelLoad(
    const TaxSentimentModelLoadContext *c)
{
    const ModelTextLoad *const t = c->text;
    int32_t size;
    if (!ModelTextOpen(t, c->filenames[*c->difficulty],
            c->noScreenText, c->noFileText)) return 0;
    size = t->operations->fileSize(t->operations->userData,
        c->filenames[*c->difficulty]);
    if (!ModelTextConfirmRows(t,
            ModelTextCountRows(*t->spareScreen, size),
            TaxModelTaxPercentages, c->rowCountFormat,
            c->promptCaption)) return 0;
    (void)ModelTextParseRows(t, *t->spareScreen, size,
        &c->model->byTaxPercentage[0][0], TaxModelTaxPercentages,
        TaxModelIndexCount);
    t->operations->log(t->operations->userData, c->loadedText);
    return 1;
}

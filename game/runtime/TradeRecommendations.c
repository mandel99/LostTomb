#include "runtime/TradeRecommendations.h"

/* Complete C translation of Pharaoh.exe 0x00541310. */
int32_t TradeRecommendationsLoad(
    const TradeModelLoadContext *c)
{
    const ModelTextLoad *const t = c->text;
    int32_t size;
    if (!ModelTextOpen(t, c->filename, c->noScreenText,
            c->noFileText)) return 0;
    size = t->operations->fileSize(t->operations->userData, c->filename);
    if (!ModelTextConfirmRows(t,
            ModelTextCountRows(*t->spareScreen, size),
            TradeRecommendationRows, c->rowCountFormat,
            c->promptCaption)) return 0;
    (void)ModelTextParseRows(t, *t->spareScreen, size,
        &c->recommendations[0][0], TradeRecommendationRows,
        TradeRecommendationColumns);
    t->operations->log(t->operations->userData, c->loadedText);
    return 1;
}

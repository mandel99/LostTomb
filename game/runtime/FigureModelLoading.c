#include "runtime/FigureModelLoading.h"

#include "runtime/SettingsIni.h"

/* Complete C translation of Pharaoh.exe 0x00540ED0. The native walks the
   enemy rows as nation groups of five; they are the 60 consecutive records
   before the figure table. */
int32_t FigureModelLoad(const FigureModelLoadContext *c)
{
    const ModelTextLoad *const t = c->text;
    const uint8_t *text;
    int32_t size;
    if (!ModelTextOpen(t, c->filenames[*c->difficulty],
            c->noScreenText, c->noFileText)) return 0;
    size = t->operations->fileSize(t->operations->userData,
        c->filenames[*c->difficulty]);
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->figuresKey, size);
    if (!ModelTextConfirmRows(t,
            ModelTextCountRows(text, size),
            FigureModelExpectedRows, c->rowCountFormat,
            c->promptCaption)) return 0;
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->figuresKey, size);
    (void)ModelTextParseRows(t, text, size,
        (int32_t *)(void *)c->figureModels, FigureModelRecordCount,
        FigureModelFieldCount);
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->enemiesKey, size);
    (void)ModelTextParseRows(t, text, size,
        (int32_t *)(void *)c->enemyModels,
        EnemyModelNationCount * EnemyModelTypeCount,
        FigureModelFieldCount);
    t->operations->log(t->operations->userData, c->loadedText);
    return 1;
}

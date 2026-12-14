#include "runtime/BuildingModelLoading.h"

#include "runtime/SettingsIni.h"

/* Complete C translation of Pharaoh.exe 0x00540C90. The rows are counted
   from the buildings key; the records are parsed field by field in their
   native order. */
int32_t BuildingModelLoad(const BuildingModelLoadContext *c)
{
    const ModelTextLoad *const t = c->text;
    const uint8_t *text;
    int32_t size;
    if (!ModelTextOpen(t, c->filenames[*c->difficulty],
            c->noScreenText, c->noFileText)) return 0;
    size = t->operations->fileSize(t->operations->userData,
        c->filenames[*c->difficulty]);
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->buildingsKey, size);
    if (!ModelTextConfirmRows(t,
            ModelTextCountRows(text, size),
            BuildingModelExpectedRows, c->rowCountFormat,
            c->promptCaption)) return 0;
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->buildingsKey, size);
    (void)ModelTextParseRows(t, text, size,
        (int32_t *)(void *)c->buildingModels,
        BuildingModelRecordCount,
        BuildingModelFieldCount);
    text = *t->spareScreen;
    text += IniFindKey((const char *)text, c->housesKey, size);
    (void)ModelTextParseRows(t, text, size,
        (int32_t *)(void *)c->houseModels, HouseModelRecordCount,
        HouseModelFieldCount);
    t->operations->log(t->operations->userData, c->loadedText);
    return 1;
}

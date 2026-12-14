#include "ui/ConstructionFinish.h"
#include "core/StaticObjects.h"
#include "editor/EditorToolIds.h"

PercentageScaleStatus ConstructionFinish(
    const ConstructionFinishContext *c)
{
    const ConstructionInputContext *input=c->input;
    const ConstructionCommitContext *commit=c->commit;
    if(*commit->basic->editorActive==1)
        MapRoutingInitializeWater(commit->routing);

    int32_t tool=*input->tool;
    if(tool==EditorToolRaiseLand || tool==EditorToolLowerLand || tool==EditorToolAccessRamp) {
        EditorElevationSmoothAll(c->editor);
        *input->dragStarted=0;
        return PercentageScaleValue;
    }
    if(*input->dragStarted==0)return PercentageScaleValue;

    const uint32_t selected=*c->selectionTile;
    *input->dragStarted=0;
    if(selected==0) {
        if(*input->byte605798==0)return PercentageScaleValue;
        *c->selectionTile=*c->fallbackTile;
    }
    if(tool>BuildingNone) {
        /* Native pushes4, but the proven33C0C3 leaf consumes no arguments. */
        (void)NativeReturnZero0047d350();
        tool=*input->tool;
    }
    /* Native 00405E90 passes 6059E0 (endX), 6059D8 (endY), 6059DC (startX),
       6059D4 (startY) to 004728A0. Drag 00405D90 passes the same order to
       0046FEF0, and C's drag preview uses endX/endY first. */
    const int32_t y2=*input->endY,x2=*input->endX;
    const int32_t y1=*input->startY,x1=*input->startX;
    const int32_t orientation=*c->orientation;
    const uint32_t player=*commit->allocation->currentPlayer;
    return ConstructionCommit(commit,player,orientation,x2,y2,x1,y1,tool);
}

#include "core/NativeFunctionIds.h"
#include "ui/CityInputProgramData.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(ImageButtonRecord)==36 &&
    offsetof(ImageButtonRecord,leftAction)==16 &&
    offsetof(ImageButtonRecord,enabled)==24 &&
    offsetof(ImageButtonRecord,primaryParameter)==28,
    "Native image-button program row");

#define ROW(x,y,w,h,t,g,i,cb,help,p1,p2) \
    {x,y,w,h,t,g,i,{0,0},{cb,0,help,0},{0},1,0,0,0,{0},{0}}

static const ImageButtonRecord initialCompass[1]={
    ROW(0,0,36,21,4,379,0,176,158,128,247)
};
static const ImageButtonRecord initialExpandedExtra[2]={
    ROW(128,0,33,20,4,379,7,16,157,128,247),
    ROW(8,-5,117,25,4,362,0,64,157,32,115)
};
static const ImageButtonRecord initialCollapsedExpand[1]={
    ROW(9,0,33,20,4,379,10,16,157,128,247)
};
static const ImageButtonRecord initialExpandedBuild[16]={
    ROW(9,251,34,48,2,405,0,112,61,32,115),
    ROW(9,300,34,48,2,405,4,112,61,32,115),
    ROW(9,351,34,48,2,405,8,112,61,32,115),
    ROW(46,251,34,48,2,405,12,112,61,32,115),
    ROW(46,300,34,48,2,405,16,112,61,32,115),
    ROW(46,351,34,48,2,405,20,112,61,32,115),
    ROW(86,251,34,48,2,405,24,112,61,32,115),
    ROW(86,300,34,48,2,405,28,112,61,32,115),
    ROW(86,351,34,48,2,405,32,112,61,32,115),
    ROW(125,251,34,48,2,405,36,112,61,32,115),
    ROW(125,300,34,48,2,405,40,112,61,32,115),
    ROW(125,351,34,48,2,405,44,112,61,32,115),
    ROW(9,404,35,45,4,405,48,16,96,128,247),
    ROW(46,404,38,45,4,405,52,32,96,32,115),
    ROW(86,404,28,45,2,405,56,48,96,128,247),
    ROW(116,404,43,45,4,405,60,144,131,128,247)
};
static const ImageButtonRecord initialCollapsedBuild[12]={
    ROW(9,21,27,35,2,377,0,112,61,32,115),
    ROW(9,57,27,34,2,377,4,112,61,32,115),
    ROW(9,92,27,36,2,377,8,112,61,32,115),
    ROW(9,129,27,33,2,377,12,112,61,32,115),
    ROW(9,163,27,34,2,377,16,112,61,32,115),
    ROW(9,198,27,34,2,377,20,112,61,32,115),
    ROW(9,233,27,32,2,377,24,112,61,32,115),
    ROW(9,266,27,35,2,377,28,112,61,32,115),
    ROW(9,302,27,34,2,377,32,112,61,32,115),
    ROW(9,338,27,35,2,377,36,112,61,32,115),
    ROW(9,374,27,31,2,377,40,112,61,32,115),
    ROW(9,406,27,39,2,377,44,112,61,32,115)
};
static const ImageButtonRecord initialExpandedTop[2]={
    ROW(16,143,60,36,4,387,0,32,181,32,115),
    ROW(90,143,62,36,4,387,4,144,181,32,115)
};
static const ImageButtonRecord initialEditorFull[15]={
    ROW(7,123,71,23,4,406,45,0,0,0,0),
    ROW(84,123,71,23,4,406,45,0,0,0,0),
    ROW(13,267,39,26,2,406,0,0,0,0,0),
    ROW(63,267,39,26,2,406,3,0,0,0,0),
    ROW(113,267,39,26,2,406,6,0,0,0,0),
    ROW(13,303,39,26,2,406,18,0,0,0,0),
    ROW(63,303,39,26,2,406,30,0,0,0,0),
    ROW(113,303,39,26,2,406,15,0,0,0,0),
    ROW(13,339,39,26,2,406,33,0,0,0,0),
    ROW(63,339,39,26,2,406,39,0,0,0,0),
    ROW(113,339,39,26,2,406,42,0,0,0,0),
    ROW(13,375,39,26,2,406,27,0,0,0,0),
    ROW(63,375,39,26,4,406,24,0,0,0,0),
    ROW(113,375,39,26,2,712,0,0,0,0,0),
    {0}
};
#undef ROW

/* The compact ROW initializer above preserves the already-qualified bytes,
 * including the little-endian callback DWORDs split across both action fields.
 * Parameters differ from callback bytes and are installed explicitly. */
static void InstallParameters(CityInputProgramData *d)
{
    static const uint32_t categories[12]={1,3,2,4,10,12,8,6,7,5,9,11};
    static const uint32_t editor[13]={1,0,1,2,6,10,5,17,13,14,24,8,32};
    for(int32_t i=0;i<12;++i){
        memcpy(d->expandedBuild[i].primaryParameter,&categories[i],4);
        memcpy(d->expandedBuild[i].secondaryParameter,&(uint32_t){110},4);
        memcpy(d->collapsedBuild[i].primaryParameter,&categories[i],4);
        memcpy(d->collapsedBuild[i].secondaryParameter,&(uint32_t){110},4);
    }
    memcpy(d->expandedBuild[13].secondaryParameter,&(uint32_t){34},4);
    memcpy(d->expandedTop[0].secondaryParameter,&(uint32_t){14},4);
    memcpy(d->expandedTop[1].secondaryParameter,&(uint32_t){32},4);
    for(int32_t i=1;i<14;++i)
        memcpy(d->editorFull[i].primaryParameter,&editor[i-1],4);
}

static void InstallExactTokens(CityInputProgramData *d)
{
#define TOKEN(row,left,right) do{uint32_t l=(left),r=(right);memcpy((row).leftAction,&l,4);memcpy((row).rightAction,&r,4);}while(0)
    TOKEN(d->compass[0],ActionRotateMap,ActionNone);
    TOKEN(d->expandedExtra[0],ActionCollapseSidebar,ActionNone);
    TOKEN(d->expandedExtra[1],ActionOverlayMenu,ActionMessageHelp);
    TOKEN(d->collapsedExpand[0],ActionCollapseSidebar,ActionNone);
    for(int32_t i=0;i<12;++i){TOKEN(d->expandedBuild[i],ActionBuildMenu,ActionMessageHelp);TOKEN(d->collapsedBuild[i],ActionBuildMenu,ActionMessageHelp);}
    TOKEN(d->expandedBuild[12],ActionUndo,ActionNone);
    TOKEN(d->expandedBuild[13],ActionMessages,ActionMessageHelp);
    TOKEN(d->expandedBuild[14],ActionGoToProblem,ActionNone);
    TOKEN(d->expandedBuild[15],ActionStartTimer,ActionNone);
    TOKEN(d->expandedTop[0],ActionShowLastAdvisor,ActionMessageHelp);
    TOKEN(d->expandedTop[1],ActionEditorReturn,ActionMessageHelp);
    TOKEN(d->editorFull[0],ActionEditorReturn,ActionNone);
    TOKEN(d->editorFull[1],ActionEditorPreview,ActionNone);
    for(int32_t i=2;i<14;++i)TOKEN(d->editorFull[i],ActionEditorTool,ActionNone);
#undef TOKEN
}

CityInputProgramStatus CityInputProgramDataInitializeOnce(
    CityInputProgramData *d,CityInputActionResolver resolve,void *user)
{
    if(d->initialized)return CityInputProgramReady;
    GenericButtonAction left=resolve?resolve(user,ActionGoToProblem):NULL;
    GenericButtonAction right=resolve?resolve(user,ActionNone):NULL;
    if(!left||!right)return CityInputProgramMissingAction;
    memcpy(d->compass,initialCompass,sizeof(d->compass));
    memcpy(d->expandedExtra,initialExpandedExtra,sizeof(d->expandedExtra));
    memcpy(d->collapsedExpand,initialCollapsedExpand,sizeof(d->collapsedExpand));
    memcpy(d->expandedBuild,initialExpandedBuild,sizeof(d->expandedBuild));
    memcpy(d->collapsedBuild,initialCollapsedBuild,sizeof(d->collapsedBuild));
    memcpy(d->expandedTop,initialExpandedTop,sizeof(d->expandedTop));
    memcpy(d->editorFull,initialEditorFull,sizeof(d->editorFull));
    InstallExactTokens(d);InstallParameters(d);
    d->problem[0]=(GenericButton){.bounds={86,404,114,449},.leftAction=left,.rightAction=right,.activated=0,
        .trigger=GenericButtonTriggerLeftPress,.primaryParameter=1,.secondaryParameter=0};
    d->compassTrailing=64; /* native 5C79DA */
    d->expandedExtraTrailing=0;d->collapsedExpandTrailing=405;
    d->expandedBuildTrailing=0;d->collapsedBuildTrailing=0;
    d->expandedTopTrailing=0;
    d->editorFullTrailing=60;d->editorPreviewTrailing=2;
    d->initialized=1;
    return CityInputProgramReady;
}

void CityInputProgramDataBindTables(CityInputProgramData *d,
    CityIngameButtonTables *t)
{
    t->expandedExtra=(CityInputImageTable){d->expandedExtra,&d->expandedExtraTrailing};
    t->collapsedExpand=(CityInputImageTable){d->collapsedExpand,&d->collapsedExpandTrailing};
    t->expandedBuild=(CityInputImageTable){d->expandedBuild,&d->expandedBuildTrailing};
    t->collapsedBuild=(CityInputImageTable){d->collapsedBuild,&d->collapsedBuildTrailing};
    t->expandedTop=(CityInputImageTable){d->expandedTop,&d->expandedTopTrailing};
    t->problem=d->problem;
    t->editorFull=(CityInputImageTable){d->editorFull,&d->editorFullTrailing};
    t->editorPreview=(CityInputImageTable){d->editorFull,&d->editorPreviewTrailing};
}

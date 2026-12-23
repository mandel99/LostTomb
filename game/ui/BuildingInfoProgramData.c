#include "core/NativeFunctionIds.h"
#include "ui/BuildingInfoProgramData.h"
#include <stddef.h>
#include <string.h>

_Static_assert(sizeof(InfoNativeGenericButton)==28 &&
    offsetof(InfoNativeGenericButton,leftToken)==8 &&
    offsetof(InfoNativeGenericButton,rightToken)==12 &&
    offsetof(InfoNativeGenericButton,activated)==17 &&
    offsetof(InfoNativeGenericButton,trigger)==19 &&
    offsetof(InfoNativeGenericButton,primaryParameter)==20 &&
    offsetof(InfoNativeGenericButton,secondaryParameter)==24,
    "native GenericButton28 evidence layout");
_Static_assert(sizeof(MenuRect)==8 && sizeof(ImageButtonRecord)==36 &&
    offsetof(ImageButtonRecord,leftAction)==16 &&
    offsetof(ImageButtonRecord,enabled)==24 &&
    offsetof(ImageButtonRecord,primaryParameter)==28 &&
    sizeof(SquareButtonRecord)==24 &&
    offsetof(SquareButtonRecord,callbackToken)==8 &&
    offsetof(SquareButtonRecord,primaryParameter)==16 &&
    offsetof(SquareButtonRecord,secondaryParameter)==20,
    "native image36/square24 fields");
_Static_assert(InfoRowCount==15,"native info generic row catalogue");

enum InfoProgramDataAddress {
    InfoHouseButtonsAddress = 0x005C5A78u,
    InfoGranaryButtonsAddress = 0x005C5A98u,
    InfoBazaarButtonsAddress = 0x005C5AB8u,
    InfoStorageButtonsAddress = 0x005C5AD8u,
    InfoBackButtonAddress = 0x005C5BA8u,
    InfoStorageBackButtonAddress = 0x005C5BC8u,
    InfoPolicyButtonsAddress = 0x005C68C8u,
    InfoWalkerButtonsAddress = 0x005C5BE8u,
    InfoPhraseButtonAddress = 0x005C5CB0u,
    InfoLegionButtonsAddress = 0x005C66D8u,
    InfoLegionReturnButtonAddress = 0x005C6768u,
    InfoTransportButtonsAddress = 0x005C6788u,
    InfoWarshipButtonsAddress = 0x005C6818u,
    InfoFestivalButtonAddress = 0x005C5448u,
    InfoSalaryButtonAddress = 0x005C5188u,
    InfoHelpCloseButtonsAddress = 0x005C7B10u,
    InfoLimitButtonsAddress = 0x005C81F8u,
    InfoTutorialFirstButtonAddress = 0x005C7E48u,
    InfoTutorialSecondButtonAddress = 0x005C7EC0u,
    InfoTutorialButtonStride = 0x28u,
    InfoOrdersScrollLeftAddress = 0x005C5B48u,
    InfoOrdersScrollRightAddress = 0x005C5B60u
};

/* Pinned PE bytes supplied by losttomb-info-ui-tables/native-data.json.
 * These are initial program records; runtime values with producers are borrowed. */
const InfoNativeGenericButton infoProgramNativeGeneric[68]={
    /* HOUSE 0x005C5A78 */
    {{0,0,240,20},ActionToggleSelection,ActionNone,0,0,0,1,0,0},
    /* GRANARY 0x005C5A98 */
    {{0,0,272,20},ActionShowOrders,ActionNone,0,0,0,1,0,0},
    /* BAZAAR 0x005C5AB8 */
    {{0,0,272,20},ActionShowOrders,ActionNone,0,0,0,1,0,0},
    /* STORAGE 0x005C5AD8 */
    {{0,0,272,20},ActionShowOrders,ActionNone,0,0,0,1,0,0},
    /* BACK 0x005C5BA8 */
    {{0,0,304,20},ActionMarkSelection,ActionNone,0,0,0,1,0,0},
    /* STORAGE_BACK 0x005C5BC8 */
    {{0,20,304,40},ActionApplySelection,ActionNone,0,0,0,1,2,0},
    /* POLICIES 0x005C68C8 */
    {{0,0,165,20},ActionToggleResource,ActionNone,0,0,0,1,1,0},
    {{0,20,165,40},ActionToggleResource,ActionNone,0,0,0,1,2,0},
    {{0,40,165,60},ActionToggleResource,ActionNone,0,0,0,1,3,0},
    {{0,60,165,80},ActionToggleResource,ActionNone,0,0,0,1,4,0},
    {{0,80,165,100},ActionToggleResource,ActionNone,0,0,0,1,5,0},
    {{0,100,165,120},ActionToggleResource,ActionNone,0,0,0,1,6,0},
    {{0,120,165,140},ActionToggleResource,ActionNone,0,0,0,1,7,0},
    {{0,140,165,160},ActionToggleResource,ActionNone,0,0,0,1,8,0},
    {{0,160,165,180},ActionToggleResource,ActionNone,0,0,0,1,9,0},
    {{0,180,165,200},ActionToggleResource,ActionNone,0,0,0,1,10,0},
    {{0,200,165,220},ActionToggleResource,ActionNone,0,0,0,1,11,0},
    {{0,220,165,240},ActionToggleResource,ActionNone,0,0,0,1,12,0},
    {{0,240,165,260},ActionToggleResource,ActionNone,0,0,0,1,13,0},
    {{0,260,165,280},ActionToggleResource,ActionNone,0,0,0,1,14,0},
    {{0,280,165,300},ActionToggleResource,ActionNone,0,0,0,1,15,0},
    {{0,300,165,320},ActionToggleResource,ActionNone,0,0,0,1,16,0},
    {{0,320,165,340},ActionToggleResource,ActionNone,0,0,0,1,17,0},
    {{0,340,165,360},ActionToggleResource,ActionNone,0,0,0,1,18,0},
    {{0,360,165,380},ActionToggleResource,ActionNone,0,0,0,1,19,0},
    {{0,380,165,400},ActionToggleResource,ActionNone,0,0,0,1,20,0},
    {{0,400,165,420},ActionToggleResource,ActionNone,0,0,0,1,21,0},
    {{0,420,165,440},ActionToggleResource,ActionNone,0,0,0,1,22,0},
    {{0,440,165,460},ActionToggleResource,ActionNone,0,0,0,1,23,0},
    {{0,460,165,480},ActionToggleResource,ActionNone,0,0,0,1,24,0},
    {{0,480,165,500},ActionToggleResource,ActionNone,0,0,0,1,25,0},
    {{0,500,165,520},ActionToggleResource,ActionNone,0,0,0,1,26,0},
    {{0,520,165,540},ActionToggleResource,ActionNone,0,0,0,1,27,0},
    {{0,540,165,560},ActionToggleResource,ActionNone,0,0,0,1,28,0},
    {{0,560,165,580},ActionToggleResource,ActionNone,0,0,0,1,29,0},
    {{0,580,165,600},ActionToggleResource,ActionNone,0,0,0,1,30,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    {{0,0,0,0},0x00000000u,0x00000000u,0,0,0,0,0,0},
    /* WALKERS 0x005C5BE8 */
    {{26,46,76,96},ActionSelectWalker,ActionNone,0,0,0,1,0,0},
    {{86,46,136,96},ActionSelectWalker,ActionNone,0,0,0,1,1,0},
    {{146,46,196,96},ActionSelectWalker,ActionNone,0,0,0,1,2,0},
    {{206,46,256,96},ActionSelectWalker,ActionNone,0,0,0,1,3,0},
    {{266,46,316,96},ActionSelectWalker,ActionNone,0,0,0,1,4,0},
    {{326,46,376,96},ActionSelectWalker,ActionNone,0,0,0,1,5,0},
    {{386,46,436,96},ActionSelectWalker,ActionNone,0,0,0,1,6,0},
    /* PHRASE 0x005C5CB0 */
    {{0,0,150,25},ActionNextPhrase,ActionNone,0,0,0,1,0,0},
    /* LEGION 0x005C66D8 */
    {{19,139,103,223},ActionLegionOrder,ActionNone,0,0,0,1,0,0},
    {{104,139,188,223},ActionLegionOrder,ActionNone,0,0,0,1,1,0},
    {{189,139,273,223},ActionLegionOrder,ActionNone,0,0,0,1,2,0},
    {{274,139,358,223},ActionLegionOrder,ActionNone,0,0,0,1,3,0},
    {{359,139,443,223},ActionLegionReturn,ActionNone,0,0,0,1,4,0},
    /* LEGION_RETURN 0x005C6768 */
    {{0,0,320,30},ActionLegionToggle,ActionNone,0,0,0,1,0,0},
    /* TRANSPORT 0x005C6788 */
    {{19,139,103,223},ActionTransportOrder,ActionNone,0,0,0,1,0,0},
    {{104,139,188,223},ActionTransportOrder,ActionNone,0,0,0,1,1,0},
    {{189,139,273,223},ActionTransportOrder,ActionNone,0,0,0,1,2,0},
    {{274,139,358,223},ActionTransportOrder,ActionNone,0,0,0,1,3,0},
    {{359,139,443,223},ActionTransportReturn,ActionNone,0,0,0,1,4,0},
    /* WARSHIP 0x005C6818 */
    {{19,139,103,223},ActionWarshipOrder,ActionNone,0,0,0,1,0,0},
    {{104,139,188,223},ActionWarshipOrder,ActionNone,0,0,0,1,1,0},
    {{189,139,273,223},ActionWarshipOrder,ActionNone,0,0,0,1,2,0},
    {{274,139,358,223},ActionWarshipOrder,ActionNone,0,0,0,1,3,0},
    {{359,139,443,223},ActionWarshipReturn,ActionNone,0,0,0,1,4,0},
    /* SALARY 0x005C5448: the mansion's salary button */
    {{40,61,365,86},ActionOpenSalary,ActionNone,0,0,0,1,1,0},
    /* FESTIVAL 0x005C5188: the festival square's button */
    {{82,154,382,174},ActionHoldFestival,ActionNone,0,0,0,1,1,0},
};

const MenuRect infoProgramRectangles[68]={
    {0,0,240,20},
    {0,0,272,20},
    {0,0,272,20},
    {0,0,272,20},
    {0,0,304,20},
    {0,20,304,40},
    {0,0,165,20},
    {0,20,165,40},
    {0,40,165,60},
    {0,60,165,80},
    {0,80,165,100},
    {0,100,165,120},
    {0,120,165,140},
    {0,140,165,160},
    {0,160,165,180},
    {0,180,165,200},
    {0,200,165,220},
    {0,220,165,240},
    {0,240,165,260},
    {0,260,165,280},
    {0,280,165,300},
    {0,300,165,320},
    {0,320,165,340},
    {0,340,165,360},
    {0,360,165,380},
    {0,380,165,400},
    {0,400,165,420},
    {0,420,165,440},
    {0,440,165,460},
    {0,460,165,480},
    {0,480,165,500},
    {0,500,165,520},
    {0,520,165,540},
    {0,540,165,560},
    {0,560,165,580},
    {0,580,165,600},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {0,0,0,0},
    {26,46,76,96},
    {86,46,136,96},
    {146,46,196,96},
    {206,46,256,96},
    {266,46,316,96},
    {326,46,376,96},
    {386,46,436,96},
    {0,0,150,25},
    {19,139,103,223},
    {104,139,188,223},
    {189,139,273,223},
    {274,139,358,223},
    {359,139,443,223},
    {0,0,320,30},
    {19,139,103,223},
    {104,139,188,223},
    {189,139,273,223},
    {274,139,358,223},
    {359,139,443,223},
    {19,139,103,223},
    {104,139,188,223},
    {189,139,273,223},
    {274,139,358,223},
    {359,139,443,223},
    {40,61,365,86},
    {82,154,382,174},
};

const InfoProgramGenericRow infoProgramGenericRows[15]={
    {InfoHouseButtonsAddress,1,0,&infoProgramNativeGeneric[0],&infoProgramRectangles[0]},
    {InfoGranaryButtonsAddress,1,1,&infoProgramNativeGeneric[1],&infoProgramRectangles[1]},
    {InfoBazaarButtonsAddress,1,2,&infoProgramNativeGeneric[2],&infoProgramRectangles[2]},
    {InfoStorageButtonsAddress,1,3,&infoProgramNativeGeneric[3],&infoProgramRectangles[3]},
    {InfoBackButtonAddress,1,4,&infoProgramNativeGeneric[4],&infoProgramRectangles[4]},
    {InfoStorageBackButtonAddress,1,5,&infoProgramNativeGeneric[5],&infoProgramRectangles[5]},
    {InfoPolicyButtonsAddress,36,6,&infoProgramNativeGeneric[6],&infoProgramRectangles[6]},
    {InfoWalkerButtonsAddress,7,42,&infoProgramNativeGeneric[42],&infoProgramRectangles[42]},
    {InfoPhraseButtonAddress,1,49,&infoProgramNativeGeneric[49],&infoProgramRectangles[49]},
    {InfoLegionButtonsAddress,5,50,&infoProgramNativeGeneric[50],&infoProgramRectangles[50]},
    {InfoLegionReturnButtonAddress,1,55,&infoProgramNativeGeneric[55],&infoProgramRectangles[55]},
    {InfoTransportButtonsAddress,5,56,&infoProgramNativeGeneric[56],&infoProgramRectangles[56]},
    {InfoWarshipButtonsAddress,5,61,&infoProgramNativeGeneric[61],&infoProgramRectangles[61]},
    {InfoFestivalButtonAddress,1,66,&infoProgramNativeGeneric[66],&infoProgramRectangles[66]},
    {InfoSalaryButtonAddress,1,67,&infoProgramNativeGeneric[67],&infoProgramRectangles[67]},
};

static const ImageButtonRecord initialHelpClose[2]={
    {14,0,27,27,4,403,0,{0,0},{80,28,81,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{0,0,0,0}},
    {424,3,24,24,4,403,4,{0,0},{192,113,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{0,0,0,0}},
};

static const ImageButtonRecord initialLimitButtons[60]={
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{0,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{0,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{1,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{1,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{2,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{2,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{3,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{3,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{4,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{4,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{5,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{5,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{6,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{6,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{7,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{7,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{8,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{8,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{9,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{9,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{10,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{10,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{11,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{11,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{12,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{12,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{13,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{13,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{14,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{14,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{15,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{15,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{16,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{16,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{17,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{17,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{18,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{18,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{19,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{19,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{20,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{20,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{21,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{21,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{22,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{22,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{23,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{23,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{24,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{24,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{25,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{25,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{26,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{26,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{27,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{27,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{28,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{28,0,0,0}},
    {0,0,17,17,4,285,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{29,0,0,0}},
    {17,0,17,17,4,481,0,{0,0},{96,100,64,0},{128,247,81,0},1,0,0,0,{0,0,0,0},{29,0,0,0}},
};

static const ImageButtonRecord initialTutorials[15]={
    {0,0,18,27,4,403,0,{0,0},{96,35,78,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,0,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{1,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,3,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{2,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,3,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{3,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,6,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{4,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,9,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{5,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,12,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{6,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,15,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{7,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,18,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{8,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,21,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{9,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,24,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{10,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,27,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{11,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,30,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{12,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,33,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{13,0,0,0},{0,0,0,0}},
    {0,0,27,27,4,375,36,{0,0},{224,160,64,0},{128,247,81,0},1,0,0,0,{14,0,0,0},{0,0,0,0}},
};

const InfoProgramImageSeed infoProgramImageSeeds[17]={
    {InfoHelpCloseButtonsAddress,2,4,initialHelpClose},
    {InfoLimitButtonsAddress,60,0,initialLimitButtons},
    {InfoTutorialFirstButtonAddress,1,27,&initialTutorials[0]},
    {InfoTutorialSecondButtonAddress,1,27,&initialTutorials[1]},
    {InfoTutorialSecondButtonAddress+InfoTutorialButtonStride,1,27,&initialTutorials[2]},
    {InfoTutorialSecondButtonAddress+2*InfoTutorialButtonStride,1,27,&initialTutorials[3]},
    {InfoTutorialSecondButtonAddress+3*InfoTutorialButtonStride,1,27,&initialTutorials[4]},
    {InfoTutorialSecondButtonAddress+4*InfoTutorialButtonStride,1,27,&initialTutorials[5]},
    {InfoTutorialSecondButtonAddress+5*InfoTutorialButtonStride,1,27,&initialTutorials[6]},
    {InfoTutorialSecondButtonAddress+6*InfoTutorialButtonStride,1,27,&initialTutorials[7]},
    {InfoTutorialSecondButtonAddress+7*InfoTutorialButtonStride,1,27,&initialTutorials[8]},
    {InfoTutorialSecondButtonAddress+8*InfoTutorialButtonStride,1,27,&initialTutorials[9]},
    {InfoTutorialSecondButtonAddress+9*InfoTutorialButtonStride,1,27,&initialTutorials[10]},
    {InfoTutorialSecondButtonAddress+10*InfoTutorialButtonStride,1,27,&initialTutorials[11]},
    {InfoTutorialSecondButtonAddress+11*InfoTutorialButtonStride,1,27,&initialTutorials[12]},
    {InfoTutorialSecondButtonAddress+12*InfoTutorialButtonStride,1,27,&initialTutorials[13]},
    {InfoTutorialSecondButtonAddress+13*InfoTutorialButtonStride,1,24,&initialTutorials[14]},
};

const InfoProgramSquareSeed infoProgramSquareSeeds[2]={
    {InfoOrdersScrollLeftAddress,{0,0,18,24,ActionScrollOrders,0,0,0,4,0x00000001u,0x00000001u}},
    {InfoOrdersScrollRightAddress,{24,0,16,24,ActionScrollOrders,0,0,0,4,0x00000000u,0x00000001u}},
};

const uint32_t infoProgramTutorialAddresses[15]={
    InfoTutorialFirstButtonAddress,InfoTutorialSecondButtonAddress,
    InfoTutorialSecondButtonAddress+InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+2*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+3*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+4*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+5*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+6*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+7*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+8*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+9*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+10*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+11*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+12*InfoTutorialButtonStride,
    InfoTutorialSecondButtonAddress+13*InfoTutorialButtonStride
};

const uint32_t infoProgramActionTokens[23]={
    ActionToggleSelection,ActionShowOrders,ActionToggleResource,ActionStorageLimit,ActionMarkSelection,ActionApplySelection,ActionSelectWalker,ActionLegionOrder,ActionTransportOrder,ActionWarshipOrder,ActionWarshipReturn,ActionTransportReturn,ActionLegionReturn,ActionLegionToggle,ActionLegionExit,ActionShowAdvisor,ActionHoldFestival,ActionOpenSalary,ActionScrollOrders,ActionBuildingHelp,ActionShowSelectedMessage,ActionNone,ActionNextPhrase
};

static const uint32_t PROGRAM_INITIALIZED=0x494e464fu;

static InfoProgramResult ProgramResult(enum InfoProgramSupport support,
    uint32_t token,const char *field)
{ const InfoProgramResult r={support,token,field};return r; }

static int32_t ActionIndex(uint32_t token)
{
    for(int32_t i=0;i<InfoProgramActionCount;++i)
        if(infoProgramActionTokens[i]==token)return i;
    return -1;
}

GenericButtonAction BuildingInfoProgramDataAction(
    const BuildingInfoProgramData *d,uint32_t token)
{
    if(!d||d->initialized!=PROGRAM_INITIALIZED)return NULL;
    const int32_t index=ActionIndex(token);
    return index<0?NULL:d->actions[index];
}

InfoProgramResult BuildingInfoProgramDataSupport(
    const BuildingInfoProgramData *d)
{
    if(!d)return ProgramResult(InfoProgramMissingContext,0,"program data");
    if(d->initialized==0)return ProgramResult(InfoProgramNotInitialized,0,"initialize_once");
    if(d->initialized!=PROGRAM_INITIALIZED)
        return ProgramResult(InfoProgramStateMismatch,0,"program data initialization marker");
    for(int32_t i=0;i<InfoProgramActionCount;++i)
        if(!d->actions[i])return ProgramResult(InfoProgramMissingAction,
            infoProgramActionTokens[i],"resolved genuine C action");
    for(int32_t i=0;i<InfoProgramGenericCount;++i) {
        const InfoNativeGenericButton *n=&infoProgramNativeGeneric[i];
        const GenericButton *b=&d->generic[i];
        if(b->leftAction!=BuildingInfoProgramDataAction(d,n->leftToken))
            return ProgramResult(InfoProgramStateMismatch,n->leftToken,"generic left action");
        if(b->rightAction!=BuildingInfoProgramDataAction(d,n->rightToken))
            return ProgramResult(InfoProgramStateMismatch,n->rightToken,"generic right action");
        /* The six native policy padding records have no callable trigger.
         * Reject later activation of a missing callback before entering input. */
        if((b->trigger==GenericButtonTriggerPress ||
            b->trigger==GenericButtonTriggerHold ||
            b->trigger==GenericButtonTriggerRelease) &&
            (!b->leftAction||!b->rightAction))
            return ProgramResult(InfoProgramMissingAction,0,"generic callable trigger without action");
        if(b->trigger==GenericButtonTriggerLeftPress&&!b->leftAction)
            return ProgramResult(InfoProgramMissingAction,0,"generic left trigger without action");
        if(memcmp(&b->bounds,&infoProgramRectangles[i],sizeof(b->bounds))!=0)
            return ProgramResult(InfoProgramStateMismatch,0,"generic bounds / dense focus rectangle");
    }
    return ProgramResult(InfoProgramReady,0,NULL);
}

InfoProgramResult BuildingInfoProgramDataInitializeOnce(
    BuildingInfoProgramData *d,InfoProgramActionResolver resolve,void *userData)
{
    if(!d)return ProgramResult(InfoProgramMissingContext,0,"program data");
    if(d->initialized!=0)return BuildingInfoProgramDataSupport(d);
    if(!resolve)return ProgramResult(InfoProgramMissingResolver,0,"genuine C action resolver");
    GenericButtonAction actions[InfoProgramActionCount];
    for(int32_t i=0;i<InfoProgramActionCount;++i) {
        actions[i]=resolve(userData,infoProgramActionTokens[i]);
        if(!actions[i])return ProgramResult(InfoProgramMissingAction,
            infoProgramActionTokens[i],"genuine C action resolver result");
    }
    /* Nothing in the mutable owner is initialized until all actions exist. */
    memcpy(d->actions,actions,sizeof(d->actions));
    for(int32_t i=0;i<InfoProgramGenericCount;++i) {
        const InfoNativeGenericButton *n=&infoProgramNativeGeneric[i];
        GenericButton *b=&d->generic[i];
        const int32_t left=ActionIndex(n->leftToken),right=ActionIndex(n->rightToken);
        b->bounds=n->bounds;
        b->leftAction=left<0?NULL:actions[left];
        b->rightAction=right<0?NULL:actions[right];
        b->activated=n->activated;b->trigger=(GenericButtonTrigger)n->trigger;
        b->primaryParameter=n->primaryParameter;b->secondaryParameter=n->secondaryParameter;
    }
    memcpy(d->helpClose,initialHelpClose,sizeof(d->helpClose));
    memcpy(d->limits,initialLimitButtons,sizeof(d->limits));
    memcpy(d->tutorials,initialTutorials,sizeof(d->tutorials));
    for(int32_t i=0;i<InfoProgramTutorialCount;++i) {
        d->tutorialRows[i].buttons=&d->tutorials[i];
        d->tutorialRows[i].trailingTrigger=infoProgramImageSeeds[i+2].trailingTrigger;
    }
    d->scrollDown=infoProgramSquareSeeds[0].record;
    d->scrollUp=infoProgramSquareSeeds[1].record;
    memset(&d->borrowed,0,sizeof(d->borrowed));d->ui=NULL;
    d->initialized=PROGRAM_INITIALIZED;
    return BuildingInfoProgramDataSupport(d);
}

#define BORROW(x) do { if(!(x))return ProgramResult(InfoProgramMissingBorrowedData,0,#x); } while(0)

static InfoProgramResult BorrowedSupport(const InfoProgramBorrowed *p)
{
    if(!p)return ProgramResult(InfoProgramMissingContext,0,"borrowed live program/host state");
    BORROW(p->displayMode);BORROW(p->focusPrimary);BORROW(p->focusSecondary);
    BORROW(p->focusBuilding);BORROW(p->buttonParameter);BORROW(p->buttonSecondaryParameter);
    BORROW(p->textWidth);BORROW(p->resourceImages);BORROW(p->panelButtonImages);
    BORROW(p->fontBlack);BORROW(p->fontGreen);BORROW(p->fontWhite);
    BORROW(p->fontRed);BORROW(p->fontTitle);BORROW(p->tutorialFlags);
    BORROW(p->phraseCounts);BORROW(p->soundChannels);BORROW(p->soundVolume);
    BORROW(p->soundEnabled);BORROW(p->squareInput);BORROW(p->squareInput->clock);
    BORROW(p->squareInput->dispatch);BORROW(p->squareInput->repeatSchedule);
    BORROW(p->imageInput);BORROW(p->imageInput->dispatch);BORROW(p->imageFocus);
    BORROW(p->genericInput);BORROW(p->genericFocus);BORROW(p->buttonLayout);
    BORROW(p->buttonLayoutOperations);
    BORROW(p->buttonLayoutOperations->setClipRectangle);
    BORROW(p->buttonLayoutOperations->drawHighlightRectangle);
    return ProgramResult(InfoProgramReady,0,NULL);
}

InfoProgramResult BuildingInfoProgramDataBind(
    BuildingInfoProgramData *d,BuildingInfoLiveContext *ui,
    const InfoProgramBorrowed *p)
{
    InfoProgramResult r=BuildingInfoProgramDataSupport(d);
    if(r.support!=InfoProgramReady)return r;
    if(!ui)return ProgramResult(InfoProgramMissingContext,0,"actual building info UI");
    r=BorrowedSupport(p);if(r.support!=InfoProgramReady)return r;
    for(int32_t i=0;i<InfoRowCount;++i) {
        ui->rows[i].buttons=&d->generic[infoProgramGenericRows[i].firstRecord];
        ui->rows[i].rectangles=infoProgramGenericRows[i].rectangles;
    }
    ui->helpClose.buttons=d->helpClose;
    ui->helpClose.trailingTrigger=infoProgramImageSeeds[0].trailingTrigger;
    ui->limitButtons=d->limits;
    ui->limitTrailingTrigger=infoProgramImageSeeds[1].trailingTrigger;
    ui->tutorialButtons=d->tutorialRows;
    ui->scrollDown=&d->scrollDown;ui->scrollUp=&d->scrollUp;
    ui->displayMode=p->displayMode;ui->focusPrimary=p->focusPrimary;
    ui->focusSecondary=p->focusSecondary;ui->focusBuilding=p->focusBuilding;
    ui->buttonParameter=p->buttonParameter;ui->textWidth=p->textWidth;
    ui->resourceImages=p->resourceImages;ui->panelButtonImages=p->panelButtonImages;
    ui->fontBlack=p->fontBlack;ui->fontGreen=p->fontGreen;
    ui->fontWhite=p->fontWhite;ui->fontRed=p->fontRed;ui->fontTitle=p->fontTitle;
    ui->tutorialFlags=p->tutorialFlags;ui->phraseCounts=p->phraseCounts;
    ui->soundChannels=p->soundChannels;ui->soundVolume=p->soundVolume;
    ui->soundEnabled=p->soundEnabled;ui->squareInput=p->squareInput;
    ui->imageInput=p->imageInput;ui->imageFocus=p->imageFocus;
    ui->genericInput=p->genericInput;ui->genericFocus=p->genericFocus;
    ui->buttonLayout=p->buttonLayout;ui->buttonLayoutOperations=p->buttonLayoutOperations;
    d->borrowed=*p;d->ui=ui;
    return ProgramResult(InfoProgramReady,0,NULL);
}

#undef BORROW

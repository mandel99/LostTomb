#include "core/NativeFunctionIds.h"
#include "ui/CityInputActionBindings.h"
#include "runtime/PlatformMeasureSpeed.h"

typedef enum InputSource { InputGeneric,InputImage } InputSource;

static CityInputActionSupport Support(
    const CityInputActionBindings *b,uint32_t token)
{
    if(!b||!b->providers.buttonParameter||!b->providers.buttonSecondaryParameter)
        return CityInputActionMissingContext;
#define NEED(x) return (x)?CityInputActionReady:CityInputActionMissingContext
    switch(token){
    case ActionBuildMenu:NEED(b->providers.build);
    case ActionUndo:NEED(b->providers.undo);
    case ActionMessages:case ActionGoToProblem:NEED(b->providers.pendingMessages);
    case ActionMessageHelp:NEED(b->providers.messageHelp&&b->providers.pendingMessages);
    case ActionCollapseSidebar:case ActionOverlayMenu:NEED(b->providers.sidebar);
    case ActionRotateMap:NEED(b->providers.rotation);
    case ActionEditorTool:case ActionEditorPreview:NEED(b->providers.editorTools);
    case ActionShowLastAdvisor:NEED(b->providers.advisor);
    case ActionEditorReturn:NEED(b->providers.editorRoute);
    case ActionStartTimer:NEED(b->providers.timer&&b->providers.timer->startTimer);
    case ActionNone:return CityInputActionReady;
    default:return CityInputActionUnknownToken;
    }
#undef NEED
}

static void Run(CityInputActionBindings *b,uint32_t token)
{
    CityInputActionProviders *p=&b->providers;
    switch(token){
    case ActionBuildMenu:CitySidebarBuildClick(p->build);break;
    case ActionUndo:CitySidebarUndo(p->undo);break;
    case ActionMessages:CitySidebarMessages(p->pendingMessages);break;
    case ActionGoToProblem:CitySidebarProblem(p->pendingMessages);break;
    case ActionMessageHelp:CityButtonMessageHelp(p->messageHelp,
        p->buttonSecondaryParameter,p->pendingMessages->redraw);break;
    case ActionCollapseSidebar:CitySidebarCollapse(p->sidebar);break;
    case ActionOverlayMenu:CityOverlayMenuOpen(p->sidebar);break;
    case ActionRotateMap:CityRotateCommand(p->rotation);break;
    case ActionEditorTool:EditorCityToolSelect(p->editorTools);break;
    case ActionEditorPreview:EditorCityPreviewSelect(p->editorTools);break;
    case ActionShowLastAdvisor:(void)AdvisorsShowLast(p->advisor);break;
    case ActionEditorReturn:EditorCityReturn(p->editorRoute);break;
    case ActionStartTimer:SmallButtonStartTimer(p->timer);break;
    case ActionNone:ActorWalkingNoOperation();break;
    }
}

static void Invoke(void *user,uint32_t token,InputSource source)
{
    CityInputActionBindings *b=user;
    if(!b)return;
    CityInputActionProviders *p=&b->providers;
    if(source==InputImage){
        *p->buttonParameter=p->imageInput->primaryParameter;
        *p->buttonSecondaryParameter=p->imageInput->secondaryParameter;
    }else{
        *p->buttonParameter=(uint32_t)p->genericInput->selectedPrimaryParameter;
        *p->buttonSecondaryParameter=(uint32_t)p->genericInput->selectedSecondaryParameter;
    }
    b->lastToken=token;b->lastSupport=Support(b,token);
    if(b->lastSupport==CityInputActionReady)Run(b,token);
    p->imageInput->primaryParameter=*p->buttonParameter;
    p->imageInput->secondaryParameter=*p->buttonSecondaryParameter;
    p->genericInput->selectedPrimaryParameter=(int32_t)*p->buttonParameter;
    p->genericInput->selectedSecondaryParameter=(int32_t)*p->buttonSecondaryParameter;
}

#define ACTION(name,token) static void name(void *b){Invoke(b,token,InputGeneric);}
ACTION(BuildAction,ActionBuildMenu) ACTION(UndoAction,ActionUndo)
ACTION(MessagesAction,ActionMessages) ACTION(ProblemAction,ActionGoToProblem)
ACTION(MessageHelpAction,ActionMessageHelp) ACTION(CollapseAction,ActionCollapseSidebar)
ACTION(OverlayMenuAction,ActionOverlayMenu) ACTION(RotateAction,ActionRotateMap)
ACTION(EditorToolAction,ActionEditorTool) ACTION(EditorPreviewAction,ActionEditorPreview)
ACTION(AdvisorAction,ActionShowLastAdvisor) ACTION(EditorRouteAction,ActionEditorReturn)
ACTION(StartTimerAction,ActionStartTimer) ACTION(NoOperationAction,ActionNone)
#undef ACTION

GenericButtonAction CityInputActionBindingsResolveCompiled(
    void *user,uint32_t token)
{
    (void)user;
    switch(token){
#define RESOLVE(t,n) case t:return n
    RESOLVE(ActionBuildMenu,BuildAction);RESOLVE(ActionUndo,UndoAction);
    RESOLVE(ActionMessages,MessagesAction);RESOLVE(ActionGoToProblem,ProblemAction);
    RESOLVE(ActionMessageHelp,MessageHelpAction);RESOLVE(ActionCollapseSidebar,CollapseAction);
    RESOLVE(ActionOverlayMenu,OverlayMenuAction);RESOLVE(ActionRotateMap,RotateAction);
    RESOLVE(ActionEditorTool,EditorToolAction);RESOLVE(ActionEditorPreview,EditorPreviewAction);
    RESOLVE(ActionShowLastAdvisor,AdvisorAction);RESOLVE(ActionEditorReturn,EditorRouteAction);
    RESOLVE(ActionStartTimer,StartTimerAction);RESOLVE(ActionNone,NoOperationAction);
#undef RESOLVE
    default:return NULL;
    }
}

void CityInputActionBindingsImageDispatch(void *user,uint32_t token)
{Invoke(user,token,InputImage);}

CityInputActionSupport CityInputActionBindingsBind(
    CityInputActionBindings *b,const CityInputActionProviders *p)
{
    if(!b||!p||!p->imageInput||!p->genericInput||!p->buttonParameter||
       !p->buttonSecondaryParameter)return CityInputActionMissingContext;
    b->providers=*p;b->lastSupport=CityInputActionReady;b->lastToken=0;
    p->imageInput->userData=b;
    p->imageInput->dispatch=CityInputActionBindingsImageDispatch;
    p->genericInput->actionContext=b;
    return CityInputActionReady;
}

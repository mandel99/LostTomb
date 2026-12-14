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
    case 0x00403d70u:NEED(b->providers.build);
    case 0x00406010u:NEED(b->providers.undo);
    case 0x00406020u:case 0x00406030u:NEED(b->providers.pendingMessages);
    case 0x00407320u:NEED(b->providers.messageHelp&&b->providers.pendingMessages);
    case 0x00409d10u:case 0x00409d40u:NEED(b->providers.sidebar);
    case 0x00409eb0u:NEED(b->providers.rotation);
    case 0x00409ac0u:case 0x00409cf0u:NEED(b->providers.editorTools);
    case 0x0040b520u:NEED(b->providers.advisor);
    case 0x0040b590u:NEED(b->providers.editorRoute);
    case 0x00418390u:NEED(b->providers.timer&&b->providers.timer->startTimer);
    case 0x0051f780u:return CityInputActionReady;
    default:return CityInputActionUnknownToken;
    }
#undef NEED
}

static void Run(CityInputActionBindings *b,uint32_t token)
{
    CityInputActionProviders *p=&b->providers;
    switch(token){
    case 0x00403d70u:CitySidebarBuildClick(p->build);break;
    case 0x00406010u:CitySidebarUndo(p->undo);break;
    case 0x00406020u:CitySidebarMessages(p->pendingMessages);break;
    case 0x00406030u:CitySidebarProblem(p->pendingMessages);break;
    case 0x00407320u:CityButtonMessageHelp(p->messageHelp,
        p->buttonSecondaryParameter,p->pendingMessages->redraw);break;
    case 0x00409d10u:CitySidebarCollapse(p->sidebar);break;
    case 0x00409d40u:CityOverlayMenuOpen(p->sidebar);break;
    case 0x00409eb0u:CityRotateCommand(p->rotation);break;
    case 0x00409ac0u:EditorCityToolSelect(p->editorTools);break;
    case 0x00409cf0u:EditorCityPreviewSelect(p->editorTools);break;
    case 0x0040b520u:(void)AdvisorsShowLast(p->advisor);break;
    case 0x0040b590u:EditorCityReturn(p->editorRoute);break;
    case 0x00418390u:SmallButtonStartTimer(p->timer);break;
    case 0x0051f780u:ActorWalkingNoOperation();break;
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
ACTION(a403d70,0x00403d70u) ACTION(a406010,0x00406010u)
ACTION(a406020,0x00406020u) ACTION(a406030,0x00406030u)
ACTION(a407320,0x00407320u) ACTION(a409d10,0x00409d10u)
ACTION(a409d40,0x00409d40u) ACTION(a409eb0,0x00409eb0u)
ACTION(a409ac0,0x00409ac0u) ACTION(a409cf0,0x00409cf0u)
ACTION(a40b520,0x0040b520u) ACTION(a40b590,0x0040b590u)
ACTION(a418390,0x00418390u) ACTION(a51f780,0x0051f780u)
#undef ACTION

GenericButtonAction CityInputActionBindingsResolveCompiled(
    void *user,uint32_t token)
{
    (void)user;
    switch(token){
#define RESOLVE(t,n) case t:return n
    RESOLVE(0x00403d70u,a403d70);RESOLVE(0x00406010u,a406010);
    RESOLVE(0x00406020u,a406020);RESOLVE(0x00406030u,a406030);
    RESOLVE(0x00407320u,a407320);RESOLVE(0x00409d10u,a409d10);
    RESOLVE(0x00409d40u,a409d40);RESOLVE(0x00409eb0u,a409eb0);
    RESOLVE(0x00409ac0u,a409ac0);RESOLVE(0x00409cf0u,a409cf0);
    RESOLVE(0x0040b520u,a40b520);RESOLVE(0x0040b590u,a40b590);
    RESOLVE(0x00418390u,a418390);RESOLVE(0x0051f780u,a51f780);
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

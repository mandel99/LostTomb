#include "ui/HealthReligionAdvisorsLive.h"
#include "core/PercentageAdjust.h"
#include "building/BuildingTypeIds.h"

/* Rows of the service coverage array 0x0078D5F0. */
enum { CoverageDentist = 8, CoveragePhysician = 10, CoverageMortuary = 11 };
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static const CityRecord *Player(const HealthReligionAdvisorLive*c){return &c->players[*c->currentPlayer];}
static int32_t Px(const HealthReligionAdvisorLive*c,int32_t v){return Add(*c->g.panelX,v);}
static int32_t Py(const HealthReligionAdvisorLive*c,int32_t v){return Add(*c->g.panelY,v);}
static int32_t Font(const HealthReligionAdvisorLive*c,int32_t i){return c->g.fonts[i];}
static void Label(const HealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f){const WindowDrawOperations*d=c->draw;d->text(d->userData,g,e,Px(c,x),Py(c,y),Font(c,f),0,*c->g.originX,*c->g.originY);}
static void Center(const HealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t w,int32_t f){const WindowDrawOperations*d=c->draw;d->centered(d->userData,g,e,Px(c,x),Py(c,y),w,Font(c,f),0,*c->g.originX,*c->g.originY);}
static void Num(const HealthReligionAdvisorLive*c,int32_t n,int32_t x,int32_t y,int32_t w,int32_t f){c->numberCentered(c->user,n,'@',c->suffix,Px(c,x),Py(c,y),w,Font(c,f),0);}
static void Multiline(const HealthReligionAdvisorLive*c,int32_t g,int32_t e,int32_t x,int32_t y,int32_t f){c->multiline(c->user,g,e,Px(c,x),Py(c,y),512,Font(c,f),0,*c->g.originX,*c->g.originY);}
static int Begin(const HealthReligionAdvisorLive*c,int32_t h,int32_t icon,int32_t g,int repeat){
    const WindowDrawOperations*d=c->draw;int32_t x=*c->g.originX,y=*c->g.originY,step=(int32_t)(5u-(uint32_t)*c->g.openTicks);
    *c->g.panelX=x;*c->g.panelY=y;*c->g.panelWidth=40;*c->g.panelHeight=h;
    if(step>=5){if(repeat){*c->g.panelHeight=h;*c->g.panelWidth=40;*c->g.panelY=*c->g.originY;*c->g.panelX=*c->g.originX;}return 0;}
    if(step>0){d->rect(d->userData,Add(x,step*16),Add(y,step*8),(40-2*step)*16,(h-2*step)*16,0);return 0;}
    d->panel(d->userData,x,y,40,h);d->sprite(d->userData,Add(*c->imageBase,icon),Px(c,10),Py(c,10));Label(c,g,0,60,12,10);return 1;
}
void AdvisorHealthDrawLive(const HealthReligionAdvisorLive*c){
    const WindowDrawOperations*d=c->draw;
    if(!Begin(c,22,6,56,0))return;
    const CityRecord*p=Player(c);int32_t entry=p->population<200?16:Add(p->healthRating/10,17);
    Multiline(c,56,entry,60,46,0);
    Label(c,56,3,180,94,0);Label(c,56,4,290,94,0);Label(c,56,5,478,94,0);
    d->innerPanel(d->userData,Px(c,32),Py(c,108),36,4,*c->g.originX,*c->g.originY);
    static const int32_t rows[3][3]={{Physician,39,CoveragePhysician},
        {Dentist,40,CoverageDentist},{Mortuary,42,CoverageMortuary}};
    for(int32_t i=0;i<3;++i){
        int32_t y=112+i*20,idx=rows[i][2];
        Label(c,56,rows[i][1],40,y,4);Num(c,c->serviceCounts[rows[i][0]],150,y,100,4);
        int32_t cv=c->coverage[idx];*c->g.textWidth=0;
        int32_t pop=cv?Player(c)->population:0;
        /* Native prepares all draw arguments before calling percentage helper. */
        int32_t x=Px(c,280),yy=Py(c,y),f=Font(c,4),ox=*c->g.originX,oy=*c->g.originY;
        int32_t amount=(cv&&pop)?AdjustByPercentage(pop,cv):0;
        d->number(d->userData,amount,'@',c->suffix,x,yy,f,0,ox,oy);
        Label(c,56,6,Add(280,*c->g.textWidth),y,4);
        cv=c->coverage[idx];entry=cv==0?2:cv>=100?53:Add(cv/10,43);
        Center(c,56,entry,420,y,200,4);
    }
    *c->g.textWidth=0;*c->textHeight=0;
    Num(c,c->serviceCounts[Apothecary],60,194,5,0); /* 7057F4 */
    Multiline(c,56,59,Add(57,*c->g.textWidth),194,0);
    *c->g.textWidth=0;int32_t n=Player(c)->plagueHouseCount;
    entry=n==0?54:n<3?55:n<6?56:n>8?58:57;
    int32_t h=*c->textHeight;
    Multiline(c,56,entry,60,Add(194,h),0);
    *c->textHeight=h;
    Multiline(c,56,60,Add(57,*c->g.textWidth),Add(194,h),0);
    *c->g.textWidth=0;
    Num(c,(int32_t)Player(c)->foodTypesAvailable,60,250,5,0);
    Multiline(c,56,61,Add(57,*c->g.textWidth),250,0);
    p=Player(c);switch(p->healthDemand){
    case 1:entry=7+(p->housesRequiringCourthouse!=0);break;
    case 2:entry=9+(p->housesRequiringDentist!=0);break;
    case 3:entry=11+(p->housesRequiringHealth!=0);break;
    case 4:entry=13+(p->housesRequiringMoreCourthouse!=0);break;
    default:entry=15;break;}
    Multiline(c,56,entry,60,275,0);
}
#include "religion/BuildingTypes.h"
static void GodCount(const HealthReligionAdvisorLive*c,int32_t i,GodBuildingKind kind,int32_t x,int32_t y){
    int32_t xx=Px(c,x),yy=Py(c,y),f=Font(c,4);
    int32_t type=ReligionBuildingTypeForGod(i,kind);
    c->numberCentered(c->user,c->buildingCounts[type],'@',c->suffix,xx,yy,50,f,0);
}
void AdvisorReligionDrawLive(const HealthReligionAdvisorLive*c){
    const WindowDrawOperations*d=c->draw;
    if(!Begin(c,27,9,59,0))return;
    Center(c,59,5,180,32,65,0);Label(c,28,150,325,46,0);Label(c,59,1,255,46,0);
    Center(c,59,2,180,46,65,0);Label(c,59,3,490,46,0);
    *c->g.textWidth=0;
    Center(c,59,6,390,18,65,0);Center(c,59,8,390,32,65,0);Center(c,59,7,390,46,65,0);
    d->innerPanel(d->userData,Px(c,32),Py(c,60),36,13,*c->g.originX,*c->g.originY);
    *c->religionMode=0;
    for(int32_t i=0;i<5;++i){
        int32_t row=i*40,y=66+row;
        d->textRect(d->userData,157,i,(const int16_t *)(const void *)&c->godButtons[i].bounds,Font(c,4),0,0,0,*c->g.originX,*c->g.originY);
        if(!*c->religionMode){
            Label(c,187,c->godEnabled[i],100,67+row,4);Label(c,158,i,40,87+row,2);
            if(c->godEnabled[i]){
                GodCount(c,i,GodBuildingTemple,260,y);
                GodCount(c,i,GodBuildingShrine,330,y);
                Num(c,Player(c)->godMonthsSinceFestival[i],390,y,50,4);
                *c->g.textWidth=0;
                Label(c,59,Player(c)->godDisplayedMoods[i]/10+20,450,y,4);
                for(int32_t j=0;j<Player(c)->godWrathBolts[i]/10;++j)
                    d->sprite(d->userData,*c->wrathBoltImage,Px(c,Add(450+j*10,*c->g.textWidth)),Py(c,row+62));
                for(int32_t j=0;j<Player(c)->godHappyAnkhs[i]/10;++j)
                    d->sprite(d->userData,*c->happyAnkhImage,Px(c,Add(450+j*10,*c->g.textWidth)),Py(c,row+62));
            }else{
                Center(c,59,37,260,y,50,4);Center(c,59,37,330,y,50,4);Center(c,59,37,390,y,50,4);Center(c,59,37,460,y,50,4);
            }
            if(c->templeEnabled[i]==1)GodCount(c,i,GodBuildingTempleComplex,200,y);
            else Center(c,59,37,200,y,50,4);
        }else{
            Num(c,Player(c)->godWrathBolts[i],210,y,50,4);
            Num(c,Player(c)->godHappyAnkhs[i],245,y,50,4);
            Num(c,Player(c)->godMoods[i],310,y,50,4);
            Num(c,Player(c)->godDisplayedMoods[i],360,y,50,4);
        }
    }
    c->selectAngriest(c->user);
    const CityRecord*p=Player(c);int32_t god=p->angriestGod,entry;
    if(god>0&&p->godWrathBolts[god-1]>4)entry=Add(god,14);
    else{int32_t state=p->religionDemand,flag=p->housesRequiringReligion;
        if(state==1)entry=9+(flag!=0);else if(state==2)entry=11;else if(state==3)entry=12;else entry=flag?Add(god,14):13;
    }
    Multiline(c,59,entry,60,272,0);c->religionFooter(c->user);
}

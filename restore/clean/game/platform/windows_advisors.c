/* Host owner of the advisor window (window 7). */
#include "pharaoh/platform/windows_advisors.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include "pharaoh/platform/windows_city_ui.h"
#include "pharaoh/platform/windows_city_messages.h"
#include "pharaoh/platform/windows_game_input.h"
#include "pharaoh/scenario/saved_scene_native.h"
#include "pharaoh/ui/advisor_open.h"
#include "pharaoh/ui/advisor_windows.h"
#include "pharaoh/ui/image_button_input.h"

enum { ADVISOR_TABS = 14 };

/* Pinned 0x005F8320: fourteen 36-byte tab records (action 0x0040B4E0, the
   parameter at +0x1C is the advisor; the last tab, parameter 0, returns to
   the city). The trigger after the records is 0. */
static const uint32_t native_tabs[ADVISOR_TABS*9]={
    589836,2097185,28049412,0,4240608,5371776,1,1,0,
    589876,2097191,28049412,4,4240608,5371776,1,2,0,
    589920,2097186,28049412,8,4240608,5371776,1,4,0,
    589959,2097190,28049412,12,4240608,5371776,1,5,0,
    590002,2097198,28049412,16,4240608,5371776,1,6,0,
    590053,2097200,28049412,20,4240608,5371776,1,7,0,
    590106,2097187,28049412,24,4240608,5371776,1,8,0,
    590145,2097190,28049412,28,4240608,5371776,1,9,0,
    590187,2097191,28049412,32,4240608,5371776,1,10,0,
    590230,2097187,28049412,36,4240608,5371776,1,11,0,
    590269,2097192,28049412,40,4240608,5371776,1,12,0,
    590314,2097198,28049412,44,4240608,5371776,1,13,0,
    590366,2097192,28049412,48,4240608,5371776,1,14,0,
    590412,2097194,28049412,52,4240608,5371776,1,0,0};
/* Pinned 0x005C7B80: the help button (action 0x00407290); trailing trigger 4. */
static const uint32_t native_help[9]={0xfff9000bu,1769499,26411012,0,4223632,5371776,1,0,0};
enum { TAB_ACTION = 0x0040b4e0, HELP_ACTION = 0x00407290 };

/* Number suffixes: 0x0057C048 " ", 0x005F89D4 "%)", 0x005F89D0 " )", 0x005E03EC " Db". */
static const char suffix_space[]=" ",suffix_percent[]="%)",suffix_paren[]=" )",suffix_debens[]=" Db";

struct PharaohWindowsAdvisors {
    PharaohWindowsStartupHost *host;
    PharaohMissionScene *scene;
    PharaohWindowsSimulation *simulation;
    uint8_t *current_window;
    /* Runtime cells: 605A44 current advisor, F53F48 open step, F53F0C/08/04/00
       panel, D3B56C/74/68/70 view, 605988 labor category, 605984 priority limit,
       7056C8 focus. */
    uint32_t current_advisor;
    int32_t open_ticks,panel_x,panel_y,panel_width,panel_height;
    int32_t view_x,view_width,view_y,view_height;
    int32_t labor_category,priority_limit,focus;
    PharaohImageButtonRecord tabs[ADVISOR_TABS],help[1];
    PharaohAdvisorInitializeContext initialize;
    int32_t initialize_bound;
    PharaohAdvisorOpenContext open;
    PharaohWindowGlobals globals;
    PharaohWindowDrawOperations draw;
    PharaohAdvisorFrameContext frame;
    PharaohLaborAdvisorContext labor;
    PharaohImageButtonInputState input;
    uint32_t reported;
    uint32_t shown; /* window 7 was drawn last frame */
    uint32_t diagnostic_override; /* LOSTTOMB_DIAGNOSTIC_ADVISORS=1 unlocks every tab */
};

static int32_t labor_wage_bonus(void *data)
{
    const PharaohWindowsAdvisors *a=data;
    return pharaoh_windows_simulation_wage_bonus(a->simulation);
}
static void draw_labor(void *data)
{
    PharaohWindowsAdvisors *a=data;
    pharaoh_labor_advisor_draw(&a->labor);
}

PharaohWindowsAdvisors *pharaoh_windows_advisors_create(PharaohWindowsStartupHost *h,
    PharaohMissionScene *scene,PharaohWindowsSimulation *simulation,uint8_t *current_window)
{
    if(h==NULL||scene==NULL||simulation==NULL||current_window==NULL) return NULL;
    PharaohWindowsCityMessages *const messages=pharaoh_windows_simulation_city_messages(simulation);
    if(messages==NULL) return NULL;
    PharaohWindowsAdvisors *const a=calloc(1,sizeof *a);
    if(a==NULL) return NULL;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(scene);
    a->host=h;a->scene=scene;a->simulation=simulation;a->current_window=current_window;
    memcpy(a->tabs,native_tabs,sizeof a->tabs);
    memcpy(a->help,native_help,sizeof a->help);
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(simulation,&a->initialize);
    {
        char flag[4];
        const DWORD n=GetEnvironmentVariableA("LOSTTOMB_DIAGNOSTIC_ADVISORS",flag,sizeof flag);
        a->diagnostic_override=(uint32_t)(n>0&&n<sizeof flag&&flag[0]=='1');
    }
    a->open=(PharaohAdvisorOpenContext){
        .tutorial_override=a->diagnostic_override?&a->diagnostic_override:
            (const uint32_t *)(const void *)&h->settings.is_custom_scenario,
        .requested_advisor=(const uint32_t *)(const void *)&h->button_parameter,
        .tutorial_advisors=pharaoh_saved_scene_native_symbol(saved,PHARAOH_SCENE_NATIVE_MENU_FLAGS,15),
        .current_window=current_window,.redraw=&h->graphics.redraw_requested,
        .active_advisor=&a->current_advisor,
        .saved_advisor=(uint32_t *)(void *)&h->settings.last_advisor, /* E38EA4 */
        .animation_step=(uint32_t *)(void *)&a->open_ticks,
        .gift_notification_banks=(uint8_t *)(void *)saved->view.players+0x49cc, /* EA623C */
        .initialize=&a->initialize,.close_dialog=NULL,.warnings=&messages->warnings};
    return a;
}

void pharaoh_windows_advisors_destroy(PharaohWindowsAdvisors *a)
{
    free(a);
}

void pharaoh_windows_advisors_open(void *data)
{
    PharaohWindowsAdvisors *const a=data;
    if(a==NULL) return;
    /* The simulation binds its owners on its first ticks; bind on each open. */
    a->initialize_bound=pharaoh_windows_simulation_bind_advisors(a->simulation,&a->initialize);
    if(!a->initialize_bound||a->open.tutorial_advisors==NULL) {
        pharaoh_windows_diagnostic_log("LostTomb: advisor window skipped (advisor initialize owners unbound)\n");
        return;
    }
    /* The message-dialog close branch (window 5) has no owner in this host. */
    if(*a->current_window==5) return;
    (void)pharaoh_advisors_show_checked(&a->open);
    if(*a->current_window!=7) {
        char line[160];
        (void)snprintf(line,sizeof line,"LostTomb: advisor %d not available (menu flags",
            (int)a->host->button_parameter);
        for(int32_t i=1;i<15;++i) {
            const size_t used=strlen(line);
            (void)snprintf(line+used,sizeof line-used," %u",(unsigned)a->open.tutorial_advisors[i]);
        }
        (void)snprintf(line+strlen(line),sizeof line-strlen(line),")\n");
        pharaoh_windows_diagnostic_log(line);
    }
}

/* Native 0x0040B4E0. */
static void tab_action(PharaohWindowsAdvisors *a,uint32_t advisor)
{
    PharaohWindowsStartupHost *const h=a->host;
    if(advisor==0) {
        *a->current_window=1;h->graphics.redraw_requested=1;
        return;
    }
    if(*a->open.tutorial_override!=0||a->open.tutorial_advisors[advisor]!=0) {
        a->current_advisor=advisor;
        h->settings.last_advisor=(int32_t)advisor;
        h->graphics.redraw_requested=1;
    }
}
static void dispatch(void *data,uint32_t action)
{
    PharaohWindowsAdvisors *const a=data;
    if(action==TAB_ACTION) {
        a->host->button_parameter=(int32_t)a->input.primary_parameter;
        tab_action(a,a->input.primary_parameter);
    } else if(action==HELP_ACTION&&(a->reported&1u)==0) {
        a->reported|=1u;
        pharaoh_windows_diagnostic_log("LostTomb: advisor help (0x00407290) has no owner\n");
    }
}

static void bind_draw(PharaohWindowsAdvisors *a)
{
    PharaohWindowsStartupHost *const h=a->host;
    const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
    const int32_t *const groups=(const int32_t *)(const void *)&h->sprite_tags[0].image_index;
    a->globals=(PharaohWindowGlobals){.origin_x=&h->graphics.ui_origin_x,
        .origin_y=&h->graphics.ui_origin_y,.screen_width=&h->graphics.screen_width,
        .screen_height=&h->graphics.screen_height,.focus=&a->focus,
        .panel_x=&a->panel_x,.panel_y=&a->panel_y,.panel_width=&a->panel_width,
        .panel_height=&a->panel_height,.open_ticks=&a->open_ticks,
        .text_width=&h->text_input.drawing.cursor_x,
        .fonts=(const int32_t *)(const void *)&h->sprite_tags[635].image_index, /* F56F8C */
        .redraw_request=&h->graphics.redraw_requested};
    /* Sprite groups: base F55BB4, stride 8 bytes (two DWORDs). */
#define GROUP(address) (groups+((address)-0x00f55bb4u)/4u)
    a->frame=(PharaohAdvisorFrameContext){.g=&a->globals,.o=&a->draw,
        .view_x=&a->view_x,.view_width=&a->view_width,.view_y=&a->view_y,
        .view_height=&a->view_height,.background_image=GROUP(0x00f55c0cu),
        .button_bar_image=GROUP(0x00f5691cu),.button_highlight_image=GROUP(0x00f56914u),
        .buttons=a->tabs,.advisor_available=a->open.tutorial_advisors,
        .current_advisor=(const int32_t *)(const void *)&a->current_advisor,.user_data=a};
    a->frame.draw_advisor[1]=draw_labor;
    a->labor=(PharaohLaborAdvisorContext){.g=&a->globals,.o=&a->draw,
        .players=(const uint8_t *)(const void *)saved->view.players,
        .current_player=(const uint32_t *)(const void *)saved->view.current_player,
        .portrait_image=GROUP(0x00f5681cu),.priority_image=GROUP(0x00f5670cu),
        .selected_category=&a->labor_category,.keyboard_focus=a->current_window,
        .priority_limit=&a->priority_limit,.suffix_57c048=suffix_space,
        .suffix_5f89d4=suffix_percent,.suffix_5f89d0=suffix_paren,.suffix_5e03ec=suffix_debens,
        .wage_bonus=labor_wage_bonus,.user_data=a};
#undef GROUP
}

int32_t pharaoh_windows_advisors_frame(PharaohWindowsAdvisors *a,int32_t mouse_x,int32_t mouse_y)
{
    if(a==NULL) return 0;
    if(*a->current_window!=7) {a->shown=0;return 0;}
    PharaohWindowsStartupHost *const h=a->host;
    if(!pharaoh_windows_city_ui_bind_window_draw(h,&a->draw)) return 0;
    bind_draw(a);
    /* Background 0x00520EA0 on a redraw request (cleared after it, as 4D71C0
       does), then the foreground 0x00521060, the help button and the page rows. */
    /* The opening frame's request is consumed by the city frame that ran the
       action, so the first window 7 frame also draws the background. */
    if(h->graphics.redraw_requested!=0||a->shown==0) {
        a->shown=1;
        pharaoh_advisor_window_draw(&a->frame);
        h->graphics.redraw_requested=0;
    }
    pharaoh_window_advisors_draw_foreground(&a->open_ticks,&h->graphics.redraw_requested);
    a->draw.image_buttons(a->draw.user_data,a->panel_x,(a->panel_height-2)*16+a->panel_y,a->help,1);
    if(a->current_advisor==1) pharaoh_labor_advisor_draw_categories(&a->labor);
    /* Input, window 7 branch of 0x004D8310: tabs, help, right click. */
    const PharaohMouseUpdateState *const mouse=&h->game_input->mouse;
    a->input.cursor_x=mouse_x;a->input.cursor_y=mouse_y;
    a->input.left_pressed=mouse->left_button_pressed;
    a->input.right_pressed=mouse->right_button_pressed;
    a->input.left_down=mouse->left_button_down;
    a->input.user_data=a;a->input.dispatch=dispatch;
    if(pharaoh_image_buttons_handle_mouse(h->graphics.ui_origin_x,a->panel_y+0x1b0,
        a->tabs,ADVISOR_TABS,0,&a->input)!=0) return 1;
    if(*a->current_window!=7) return 1;
    if(pharaoh_image_buttons_handle_mouse(a->panel_x,(a->panel_height-2)*16+a->panel_y,
        a->help,1,4,&a->input)!=0) return 1;
    if(mouse->right_button_released!=0) { /* E38DF8 */
        const PharaohSavedSceneStorage *const saved=pharaoh_mission_scene_storage(a->scene);
        *a->current_window=1;h->graphics.redraw_requested=1;
        ((uint8_t *)(void *)saved->view.players)[(uint32_t)*saved->view.current_player*0x49d8u+0x49ccu]=0;
    }
    return 1;
}

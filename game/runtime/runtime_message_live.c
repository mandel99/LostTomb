#include "pharaoh/runtime/runtime_message_live.h"
static uint32_t length(const char *p){uint32_t n=0;while(p[n])++n;return n;}
static char *append(char *d,const char *s){while((*d=*s)!=0){++d;++s;}return d;}
/* 00567E05; native strings confirmed in .rdata. */
void pharaoh_crt_runtime_message_live(PharaohRuntimeMessageContext *c,int32_t code){
    unsigned i=0;while(i<18&&c->table[i].code!=code)++i;
    if(c->table[i].code!=code)return;
    if(*c->mode==1||(*c->mode==0&&*c->application_type==1)){
        uint32_t n=length(c->table[i].text),written;
        uint32_t handle=c->standard_handle(c->user,-12);
        (void)c->write_file(c->user,handle,c->table[i].text,n,&written);return;
    }
    if(code==0xfc)return;
    char path[260],message[160];
    if(!c->module_filename(c->user,path,260))append(path,"<program name unknown>");
    uint32_t n=length(path);char *short_path=path;
    if(n+1>60){short_path=path+n-59;short_path[0]='.';short_path[1]='.';short_path[2]='.';}
    char *end=append(message,"Runtime Error!\n\nProgram: ");end=append(end,short_path);end=append(end,"\n\n");append(end,c->table[i].text);
    (void)pharaoh_crt_message_box(c->box,message,"Microsoft Visual C++ Runtime Library",0x12010);
}

#include "runtime/RuntimeMessageLive.h"
static uint32_t Length(const char *p){uint32_t n=0;while(p[n])++n;return n;}
static char *Append(char *d,const char *s){while((*d=*s)!=0){++d;++s;}return d;}
/* 00567E05; native strings confirmed in .rdata. */
void CrtRuntimeMessageLive(RuntimeMessageContext *c,int32_t code){
    unsigned i=0;while(i<18&&c->table[i].code!=code)++i;
    if(c->table[i].code!=code)return;
    if(*c->mode==1||(*c->mode==0&&*c->applicationType==1)){
        uint32_t n=Length(c->table[i].text),written;
        uint32_t handle=c->standardHandle(c->user,-12);
        (void)c->writeFile(c->user,handle,c->table[i].text,n,&written);return;
    }
    if(code==0xfc)return;
    char path[260],message[160];
    if(!c->moduleFilename(c->user,path,260))Append(path,"<program name unknown>");
    uint32_t n=Length(path);char *shortPath=path;
    if(n+1>60){shortPath=path+n-59;shortPath[0]='.';shortPath[1]='.';shortPath[2]='.';}
    char *end=Append(message,"Runtime Error!\n\nProgram: ");end=Append(end,shortPath);end=Append(end,"\n\n");Append(end,c->table[i].text);
    (void)CrtMessageBox(c->box,message,"Microsoft Visual C++ Runtime Library",0x12010);
}

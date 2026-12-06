#include "pharaoh/runtime/environment_install_live.h"
/* 0056AEBE, including branches after the first RET at 0056AF29. */
int32_t pharaoh_crt_install_environment_live(PharaohEnvironmentInstallContext *c,char *entry,int32_t mode){
    if(!entry)return -1;
    char *eq=entry;while(*eq&&*eq!='=')++eq;
    if(!*eq||eq==entry)return -1;
    int remove=eq[1]==0;
    if(*c->narrow==*c->initial_narrow)*c->narrow=c->clone(c->user,*c->narrow);
    if(!*c->narrow){
        if(mode&&*c->wide){if(pharaoh_crt_convert_wide_environment(c->conversion))return -1;}
        else{
            if(remove)return 0;
            *c->narrow=c->alloc(c->user,sizeof(char *));if(!*c->narrow)return -1;
            (*c->narrow)[0]=0;
            if(!*c->wide){*c->wide=c->alloc(c->user,sizeof(uint16_t *));if(!*c->wide)return -1;(*c->wide)[0]=0;}
        }
    }
    char **array=*c->narrow;
    int32_t index=c->find(c->user,entry,(uint32_t)(eq-entry));
    if(index>=0&&array[0]){
        if(remove){
            c->release(c->user,array[index]);
            while(array[index]){array[index]=array[index+1];++index;}
            char **p=c->resize(c->user,array,(size_t)index*sizeof(char *));if(p)*c->narrow=p;
        }else array[index]=entry;
    }else{
        if(remove)return 0;
        if(index<0)index=(int32_t)(0u-(uint32_t)index);
        char **p=c->resize(c->user,array,((size_t)index+2)*sizeof(char *));if(!p)return -1;
        p[index]=entry;p[index+1]=0;*c->narrow=p;
    }
    if(mode){
        size_t length=0;while(entry[length])++length;
        char *tmp=c->alloc(c->user,length+2);
        if(tmp){for(size_t i=0;i<=length;i++)tmp[i]=entry[i];tmp[eq-entry]=0;
            (void)c->set_os_environment(c->user,tmp,remove?0:tmp+(eq-entry)+1);c->release(c->user,tmp);}
    }
    return 0;
}

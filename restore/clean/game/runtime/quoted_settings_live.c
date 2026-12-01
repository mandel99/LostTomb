#include "pharaoh/runtime/quoted_settings_live.h"
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(PharaohQuotedSettings)==20,"native object size");
_Static_assert(sizeof(PharaohQuotedSettingKey)==8,"key stride");
#endif
static int line_end(unsigned char x){return x==13||x==10;}
PharaohQuotedSettings *pharaoh_quoted_settings_construct_live(const PharaohQuotedSettingsContext *c,PharaohQuotedSettings *s,const char *path,const PharaohQuotedSettingKey *keys){
    s->count=0;s->values=0;s->keys=keys;s->buffer=0;s->reserved=0;
    if(!keys)return s;
    while(keys[s->count].key)++s->count;
    if(!s->count)return s;
    s->values=pharaoh_crt_operator_new(c->heap,(uint32_t)s->count*sizeof(*s->values));
    if(!s->values){s->count=0;return s;}
    for(int32_t j=0;j<s->count;++j)s->values[j]=0;
    if(!path)return s;
    PharaohCrtFileStream *f=c->open(c->user,path,"rb");if(!f)return s;
    int32_t len=pharaoh_crt_file_length(c->lowio,pharaoh_crt_stream_descriptor(f));
    unsigned char *data=pharaoh_crt_operator_new(c->heap,(uint32_t)len+1u);
    if(!data){c->close(c->user,f);return s;}
    c->read(c->user,data,(uint32_t)len,1,f);data[len]=0;c->close(c->user,f);
    uint32_t total=0;
    for(int pass=0;pass<2;++pass){
        if(pass){s->buffer=pharaoh_crt_operator_new(c->heap,total);if(!s->buffer)break;}
        int32_t key=-1,i=0;total=0;
        while(i<=len){
            unsigned char ch=data[i];
            if(ch==';'){
                while(i<=len&&!line_end(data[i]))++i;
                if(i<=len&&data[i+1]!=data[i]&&i<len)++i;
            }else if(ch<=32){++i;}
            else if(key<0){
                if(!pass){int32_t j=i;while(j<=len&&data[j]>32)++j;if(j<=len)data[j]=0;}
                int32_t j=0;while(j<s->count&&c->compare_case(c->user,s->keys[j].key,(const char *)(data+i)))++j;
                if(j>=s->count)goto done;
                key=j;const char *p=s->keys[j].key;while(*p){++p;++i;}
            }else{
                if(ch!='"')goto done;
                ++i;if(pass)s->values[key]=s->buffer+total;
                while(data[i]!='"'){
                    if(data[i]=='\\'){
                        /* The native continuation scan starts at the key ordinal, NOT the input cursor. */
                        int32_t j=key+1;
                        while(j<=len){if(line_end(data[j]))break;if(data[j]>32)break;++j;}
                        if(j<=len&&line_end(data[j])){
                            if(data[j+1]!=data[j]&&j<len)++j;
                            i+=j;continue;
                        }
                    }
                    if(pass)s->buffer[total]=(char)data[i];
                    ++total;++i;
                }
                if(pass)s->buffer[total]=0;
                ++total;++i;key=-1;
            }
        }
    }
done:
    pharaoh_crt_free(c->heap,data);return s;
}

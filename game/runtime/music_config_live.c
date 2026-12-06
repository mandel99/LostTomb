#include "pharaoh/runtime/music_config_live.h"
#include "pharaoh/runtime/format_unbounded.h"
static int equal(const char *a,const char *b){while(*a==*b){if(!*a)return 1;++a;++b;}return 0;}
/* 00539250. The four numeric defaults carry over between lines. */
void pharaoh_music_read_config_live(const PharaohMusicConfigLive *c){
    PharaohLegacyStream *file=pharaoh_crt_stream_open(c->open,c->config_path,c->text_mode);
    if(!file)return;
    char delimiters[5]; /* native copies four bytes plus the terminator */
    for(int i=0;i<5;++i)delimiters[i]=c->delimiters[i];
    int32_t args[4]={0,0,1,100};
    char line[200],path[100];
    while(c->read_line(line,200,file)){
        if(line[0]==';'||!line[0])continue;
        char *name=pharaoh_byte_tokenize(c->tokenizer,line,delimiters);
        if(!name)continue;
        if(equal(name,c->ambient_marker)){
            PharaohMusicCategory *category=&c->destination->categories[args[0]];
            /* Native does not check the category or track_count bounds here. */
            category->ambient_after[category->track_count]=1;
            continue;
        }
        char *token=pharaoh_byte_tokenize(c->tokenizer,0,delimiters);
        /* Native file format requires the second token to exist. */
        int32_t ambient=equal(token,c->ambient_flag);
        for(int i=0;i<4;i++){
            const uint8_t *end;
            token=pharaoh_byte_tokenize(c->tokenizer,0,delimiters);
            if(token)args[i]=(int32_t)pharaoh_crt_parse_signed_integer_live(c->parse,(const uint8_t *)token,&end,10);
        }
        pharaoh_format_unbounded(path,c->local_format,name);
        PharaohLegacyStream *test=pharaoh_crt_stream_open(c->open,path,c->binary_mode);
        if(!test)pharaoh_format_unbounded(path,c->media_format,(int)*c->drive,name);
        else c->close(test);
        pharaoh_music_manager_add_track(c->global_manager,path,args[0],args[1],args[2],args[3],ambient);
    }
    c->close(file);
}

#include "runtime/MusicConfigLive.h"
#include "runtime/FormatUnbounded.h"
static int Equal(const char *a,const char *b){while(*a==*b){if(!*a)return 1;++a;++b;}return 0;}
/* 00539250. The four numeric defaults carry over between lines. */
void MusicReadConfigLive(const MusicConfigLive *c){
    LegacyStream *file=CrtStreamOpen(c->open,c->configPath,c->textMode);
    if(!file)return;
    char delimiters[5]; /* native copies four bytes plus the terminator */
    for(int i=0;i<5;++i)delimiters[i]=c->delimiters[i];
    int32_t args[4]={0,0,1,100};
    char line[200],path[100];
    while(c->readLine(line,200,file)){
        if(line[0]==';'||!line[0])continue;
        char *name=ByteTokenize(c->tokenizer,line,delimiters);
        if(!name)continue;
        if(Equal(name,c->ambientMarker)){
            MusicCategory *category=&c->destination->categories[args[0]];
            /* Native does not check the category or trackCount bounds here. */
            category->ambientAfter[category->trackCount]=1;
            continue;
        }
        char *token=ByteTokenize(c->tokenizer,0,delimiters);
        /* Native file format requires the second token to exist. */
        int32_t ambient=Equal(token,c->ambientFlag);
        for(int i=0;i<4;i++){
            const uint8_t *end;
            token=ByteTokenize(c->tokenizer,0,delimiters);
            if(token)args[i]=(int32_t)CrtParseSignedIntegerLive(c->parse,(const uint8_t *)token,&end,10);
        }
        FormatUnbounded(path,c->localFormat,name);
        LegacyStream *test=CrtStreamOpen(c->open,path,c->binaryMode);
        if(!test)FormatUnbounded(path,c->mediaFormat,(int)*c->drive,name);
        else c->close(test);
        MusicManagerAddTrack(c->globalManager,path,args[0],args[1],args[2],args[3],ambient);
    }
    c->close(file);
}

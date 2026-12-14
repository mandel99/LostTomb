#include "core/PkImplode.h"
#include "core/PkExplode.h"
#include "core/PkExplodeData.h"
#include "core/MemoryStrings.h"

enum { PkImplodeReadBytes = 0x1000 /* one input read request */ };

/* Whole0055C990. Native producers emit at most16 bits per request. */
void PkImplodeOutputBits(PkImplodeState *state,
    uint32_t bitCount,uint32_t value)
{
    if(bitCount>8u) {
        bitCount-=8u;
        PkImplodeOutputBits(state,8,value);
        value>>=8;
    }
    const uint8_t shift=(uint8_t)state->outputBits;
    const uint32_t total=state->outputBits+bitCount;
    uint8_t *out=&state->output[state->outputBytes];
    *out|=(uint8_t)(value<<(shift&31u));
    state->outputBits=total;
    if(total<9u) {
        state->outputBits&=7u;
        if(state->outputBits==0)++state->outputBytes;
    } else {
        const uint32_t position=state->outputBytes;
        state->outputBytes=position+1u;
        state->output[position+1u]=(uint8_t)(value>>((8u-shift)&31u));
        state->outputBits&=7u;
    }
    if(state->outputBytes>0x7ffu)CompressionFlushFullOutput(state);
}

static void EmitLiteral(PkImplodeState *state,uint8_t value)
{
    PkImplodeOutputBits(state,state->characterBits[value],
        state->characterCodes[value]);
}
static void FinishStream(PkImplodeState *state)
{
    PkImplodeOutputBits(state,state->characterBits[773],
        state->characterCodes[773]);
    if(state->outputBits!=0)++state->outputBytes;
    state->write(state->output,&state->outputBytes,state->userData);
}

/* Whole0055C2D0. Preserve read batching, lookahead and lazy-match policy. */
void PkImplodeEncode(PkImplodeState *state)
{
    uint8_t *work=(uint8_t *)(void *)state+offsetof(PkImplodeState,work);
    uint32_t phase=0;
    uint8_t eof=0;
    state->output[0]=(uint8_t)state->compressionType;
    uint8_t *current=work+state->dictionaryBytes+516u;
    state->output[1]=(uint8_t)state->dictionaryBits;
    state->outputBytes=2;
    CompressionFillBytes((uint32_t *)(void *)(state->output+2),0,0x800);
    state->outputBits=0;
    for(;;) {
        uint32_t remaining=PkImplodeReadBytes,total=0;
        do {
            uint32_t requested=remaining;
            const uint32_t got=state->read(work+state->dictionaryBytes+
                516u+total,&requested,state->userData);
            if(got==0) {
                if(total==0 && phase==0){FinishStream(state);return;}
                eof=1;break;
            }
            total+=got;remaining-=got;
        } while(remaining!=0);
        const uint32_t dictionary=state->dictionaryBytes;
        uint8_t *end=work+dictionary+total;
        if(eof)end+=516;
        if(phase==0) {
            CompressionBuildPairIndex(state,current,end+1);
            ++phase;
            if(state->dictionaryBytes!=0x1000u)++phase;
        } else if(phase==1) {
            CompressionBuildPairIndex(state,current+516-dictionary,end+1);
            ++phase;
        } else {
            CompressionBuildPairIndex(state,current-dictionary,end+1);
        }
        while(current<end) {
            uint32_t length=(uint32_t)CompressionFindLongestMatch(state,current);
chooseToken:
            if(length==0 || (length==2 && state->distance>0xffu))goto literal;
            if(eof && end<current+length) {
                length=(uint32_t)(end-current);
                if(length<2 || (length==2 && state->distance>=0x100u))goto literal;
                goto match;
            }
            if(length>7 || end<=current+1)goto match;
            {
                const uint32_t distance=state->distance;
                const uint32_t next=(uint32_t)CompressionFindLongestMatch(state,current+1);
                if(next<=length || (next<=length+1u && distance<0x81u)) {
                    state->distance=distance;goto match;
                }
                EmitLiteral(state,*current++);
                length=next;goto chooseToken;
            }
match:
            PkImplodeOutputBits(state,state->characterBits[length+254u],
                state->characterCodes[length+254u]);
            if(length==2) {
                const uint32_t group=state->distance>>2;
                PkImplodeOutputBits(state,state->distanceBits[group],state->distanceCodes[group]);
                current+=2;
                PkImplodeOutputBits(state,2,state->distance&3u);
            } else {
                const uint32_t group=state->distance>>((uint8_t)state->dictionaryBits&31u);
                PkImplodeOutputBits(state,state->distanceBits[group],state->distanceCodes[group]);
                current+=length;
                PkImplodeOutputBits(state,state->dictionaryBits,state->dictionaryMask&state->distance);
            }
            continue;
literal:
            EmitLiteral(state,*current++);
        }
        if(eof){FinishStream(state);return;}
        current-=PkImplodeReadBytes;
        MemoryCopyDwordsThenBytes(work,work+PkImplodeReadBytes,
            state->dictionaryBytes+516u);
    }
}

/* Whole0055C130; seven pinned encoder tables equal existing decoder data. */
uint32_t PkImplode(PkReadFunction read,
    PkWriteFunction write,PkImplodeState *state,
    void *userData,const uint32_t *mode,const uint32_t *dictionary)
{
    const PkExplodeTables *tables=&pkExplodeTables;
    state->read=read;state->write=write;
    state->dictionaryBytes=*dictionary;
    state->compressionType=*mode;
    state->userData=userData;
    state->dictionaryBits=4;state->dictionaryMask=15;
    switch(*dictionary) {
    case 0x1000:++state->dictionaryBits;state->dictionaryMask|=0x20u;
        /* fall through */
    case 0x800:++state->dictionaryBits;state->dictionaryMask|=0x10u;
        /* fall through */
    case 0x400:break;
    default:return 1;
    }
    uint32_t index=0;
    if(*mode==0) {
        for(;index<256u;++index) {
            state->characterBits[index]=9;
            state->characterCodes[index]=(uint16_t)(index*2u);
        }
    } else if(*mode==1) {
        for(;index<256u;++index) {
            state->characterBits[index]=(uint8_t)(tables->lengthBitCount[index]+1u);
            state->characterCodes[index]=(uint16_t)(tables->lengthCode[index]*2u);
        }
    } else return 2;
    for(uint32_t group=0;group<16u;++group) {
        const uint32_t count=1u<<(tables->literalExtraBitCount[group]&31u);
        for(uint32_t item=0;item<count;++item) {
            const uint32_t shift=(tables->literalBitCount[group]+1u)&31u;
            uint16_t code=(uint16_t)((uint32_t)(uint16_t)item<<shift);
            state->characterBits[index]=(uint8_t)(tables->literalExtraBitCount[group]+
                tables->literalBitCount[group]+1u);
            code=(uint16_t)(code|((uint16_t)tables->literalCodeStart[group]*2u)|1u);
            state->characterCodes[index++]=code;
        }
    }
    MemoryCopyDwordsThenBytes(state->distanceCodes,tables->distanceCodeStart,64);
    MemoryCopyDwordsThenBytes(state->distanceBits,tables->distanceExtraBitCount,64);
    PkImplodeEncode(state);
    return 0;
}

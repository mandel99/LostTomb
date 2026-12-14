#include "runtime/CrtFormatLive.h"
#include "runtime/CrtRuntimeLeaves.h"
#include "core/MemoryStrings.h"
/* 005706F0, combined character classifier / state-transition table. */
static const uint8_t formatTable[89]={
    0x06,0x00,0x00,0x06,0x00,0x01,0x00,0x00,
    0x10,0x00,0x03,0x06,0x00,0x06,0x02,0x10,
    0x04,0x45,0x45,0x45,0x05,0x05,0x05,0x05,
    0x05,0x35,0x30,0x00,0x50,0x00,0x00,0x00,
    0x00,0x20,0x28,0x38,0x50,0x58,0x07,0x08,
    0x00,0x37,0x30,0x30,0x57,0x50,0x07,0x00,
    0x00,0x20,0x20,0x08,0x00,0x00,0x00,0x00,
    0x08,0x60,0x68,0x60,0x60,0x60,0x60,0x00,
    0x00,0x70,0x70,0x78,0x78,0x78,0x78,0x08,
    0x07,0x08,0x00,0x00,0x07,0x00,0x08,0x08,
    0x08,0x00,0x00,0x08,0x00,0x08,0x00,0x07,
    0x08,
};
enum {SignPlus=1,SignSpace=2,Left=4,Zero=8,Long=0x10,Short=0x20,
      SignedValue=0x40,Alternate=0x80,Negative=0x100,OctalZero=0x200,
      Wide=0x800,Long64=0x8000};
static int32_t Add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t DecimalDigit(int32_t a,uint8_t ch){return (int32_t)((uint32_t)a*10u+ch-0x30u);}
static uint16_t Read16(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t Read32(const uint8_t *p){return (uint32_t)Read16(p)|((uint32_t)Read16(p+2)<<16);}
static void WriteCount(uint8_t *p,int32_t count,int bytes){for(int i=0;i<bytes;i++)p[i]=(uint8_t)((uint32_t)count>>(8*i));}
static void Put(const CrtFormatLiveState *c,uint8_t ch,int32_t *count){
    CrtOutputCharacter((uint32_t)(int32_t)(int8_t)ch,c->stream,count,c->flush);
}
static void Repeat(const CrtFormatLiveState *c,uint8_t ch,int32_t n,int32_t *count){
    for(int32_t i=0;i<n;i++){Put(c,ch,count);if(*count==-1)break;}
}
static void WriteBytes(const CrtFormatLiveState *c,const uint8_t *p,int32_t n,int32_t *count){
    for(int32_t i=0;i<n;i++){Put(c,p[i],count);if(*count==-1)break;}
}
/* 00564BC6 */
int32_t CrtFormatLive(const CrtFormatLiveState *c,const uint8_t *format,CrtVarargCursor args){
    int state=0,wide=0,uppercase=0,skip=0;
    int32_t count=0,width=0,precision=-1,length=0,prefixLength=0;
    uint32_t flags=0;uint8_t buffer[512],prefix[2]={0,0};
    const uint8_t *payload=buffer;
    const uint8_t *p=format;
    while(*p!=0 && count>=0){
        uint8_t ch=*p++;
        unsigned cls=(ch>=0x20&&ch<=0x78)?formatTable[ch-0x20]&15u:0;
        state=(int8_t)formatTable[cls*8u+(unsigned)state]>>4;
        switch(state){
        case 0:
        literal:
            state=0;wide=0;
            if((*c->characterTypes)[ch]&0x8000u){Put(c,ch,&count);ch=*p++;}
            Put(c,ch,&count);break;
        case 1:precision=-1;uppercase=skip=wide=0;prefixLength=width=0;flags=0;break;
        case 2:
            switch(ch){case ' ':flags|=SignSpace;break;case '#':flags|=Alternate;break;
            case '+':flags|=SignPlus;break;case '-':flags|=Left;break;case '0':flags|=Zero;break;default:break;}break;
        case 3:
            if(ch=='*'){width=(int32_t)CrtVarargFetchU32(&args);if(width<0){flags|=Left;width=Sub(0,width);}}
            else width=DecimalDigit(width,ch);
            break;
        case 4:precision=0;break;
        case 5:
            if(ch=='*'){precision=(int32_t)CrtVarargFetchU32(&args);if(precision<0)precision=-1;}
            else precision=DecimalDigit(precision,ch);
            break;
        case 6:
            if(ch=='I'){if(p[0]!='6'||p[1]!='4')goto literal;p+=2;flags|=Long64;}
            else if(ch=='h')flags|=Short;else if(ch=='l')flags|=Long;else if(ch=='w')flags|=Wide;
            break;
        case 7:{
            switch(ch){
            case 'C':if(!(flags&0x830u))flags|=Wide;/* fall through */
            case 'c':
                if(flags&0x810u){length=c->wideToMultibyte(c->user,buffer,(uint16_t)CrtVarargFetchPromotedU16(&args));if(length<0)skip=1;}
                else{buffer[0]=(uint8_t)CrtVarargFetchU32(&args);length=1;}
                payload=buffer;break;
            case 'S':if(!(flags&0x830u))flags|=Wide;/* fall through */
            case 's':{
                uint32_t token=CrtVarargFetchU32(&args);int32_t maximum=precision==-1?INT32_MAX:precision;
                wide=(flags&0x810u)!=0;
                payload=token?c->resolvePointer(c->user,token):(wide?(const uint8_t *)*c->nullWide:*c->nullNarrow);
                length=0;
                while(maximum!=0&&(wide?Read16(payload+2u*(unsigned)length)!=0:payload[length]!=0)){maximum=Sub(maximum,1);length=Add(length,1);}
                break;}
            case 'Z':{
                uint32_t token=CrtVarargFetchU32(&args);
                const uint8_t *record=token?c->resolvePointer(c->user,token):0;
                uint32_t contents=record?Read32(record+4):0;
                if(!contents){payload=*c->nullNarrow;length=(int32_t)StringLength((const char *)payload);}
                else{payload=c->resolvePointer(c->user,contents);length=(int16_t)Read16(record);wide=(flags&Wide)!=0;if(wide)length=(int32_t)((uint32_t)length>>1);}
                break;}
            case 'E':case 'G':uppercase=1;ch=(uint8_t)(ch+32);/* fall through */
            case 'e':case 'f':case 'g':{
                flags|=SignedValue;payload=buffer;
                if(precision<0)precision=6;else if(!precision&&ch=='g')precision=1;
                uint64_t bits=CrtVarargFetchU64(&args);
                CrtDoubleBits b={(uint32_t)bits,(uint32_t)(bits>>32)};
                c->formatFloat(c->user,&b,buffer,(int32_t)ch,precision,uppercase);
                if((flags&Alternate)&&precision==0)c->forceDecimalPoint(c->user,buffer);
                if(ch=='g'&&!(flags&Alternate))c->cropFloatZeros(c->user,buffer);
                if(buffer[0]=='-'){flags|=Negative;payload++;}
                length=(int32_t)StringLength((const char *)payload);break;}
            case 'n':{
                uint8_t *destination=c->resolvePointer(c->user,CrtVarargFetchU32(&args));
                WriteCount(destination,count,(flags&Short)?2:4);skip=1;break;}
            case 'd':case 'i':case 'u':case 'o':case 'p':case 'x':case 'X':{
                uint64_t radix=10,value;
                int32_t letterOffset=7;
                if(ch=='d'||ch=='i')flags|=SignedValue;
                if(ch=='o'){radix=8;if(flags&Alternate)flags|=OctalZero;}
                if(ch=='p'||ch=='X'||ch=='x'){
                    radix=16;if(ch=='p')precision=8;if(ch=='x')letterOffset=39;
                    if(flags&Alternate){prefix[0]='0';prefix[1]=(uint8_t)(letterOffset+'Q');prefixLength=2;}
                }
                if(flags&Long64)value=CrtVarargFetchU64(&args);
                else{
                    uint32_t v=CrtVarargFetchU32(&args);
                    if(flags&Short)v=(flags&SignedValue)?(uint32_t)(int32_t)(int16_t)v:(uint16_t)v;
                    value=(flags&SignedValue)?(uint64_t)(int64_t)(int32_t)v:v;
                }
                if((flags&SignedValue)&&(value>>63)){value=0-value;flags|=Negative;}
                if(!(flags&Long64))value=(uint32_t)value;
                if(precision<0)precision=1;else flags&=~(uint32_t)Zero;
                if(!value)prefixLength=0;
                uint8_t *end=buffer+sizeof buffer,*out=end;
                while(precision>0||value!=0){
                    unsigned digit=(unsigned)CrtUnsignedRemainder64(value,radix)+'0';
                    value=CrtUnsignedDivide64(value,radix);
                    if(digit>'9')digit+=(unsigned)letterOffset;
                    *--out=(uint8_t)digit;precision=Sub(precision,1);
                }
                precision=Sub(precision,1);
                if((flags&OctalZero)&&(out==end||*out!='0'))*--out='0';
                payload=out;length=(int32_t)(end-out);break;}
            default:break; /* native unhandled conversion may reuse stale payload */
            }
            if(skip)break;
            if(flags&SignedValue){
                if(flags&Negative){prefix[0]='-';prefixLength=1;}
                else if(flags&SignPlus){prefix[0]='+';prefixLength=1;}
                else if(flags&SignSpace){prefix[0]=' ';prefixLength=1;}
            }
            int32_t padding=Sub(Sub(width,prefixLength),length);
            if(!(flags&(Left|Zero)))Repeat(c,' ',padding,&count);
            WriteBytes(c,prefix,prefixLength,&count);
            if((flags&Zero)&&!(flags&Left))Repeat(c,'0',padding,&count);
            if(wide&&length>0){
                for(int32_t i=0;i<length;i++){
                    uint8_t bytes[4];int32_t n=c->wideToMultibyte(c->user,bytes,Read16(payload+2u*(unsigned)i));
                    if(n<=0)break;
                    WriteBytes(c,bytes,n,&count);
                }
            }else WriteBytes(c,payload,length,&count);
            if(flags&Left)Repeat(c,' ',padding,&count);
            break;}
        default:break;
        }
    }
    return count;
}

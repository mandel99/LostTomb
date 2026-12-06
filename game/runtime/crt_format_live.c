#include "pharaoh/runtime/crt_format_live.h"
#include "pharaoh/runtime/crt_runtime_leaves.h"
#include "pharaoh/core/memory_strings.h"
/* 005706F0, combined character classifier / state-transition table. */
static const uint8_t format_table[89]={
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
enum {SIGN_PLUS=1,SIGN_SPACE=2,LEFT=4,ZERO=8,LONG=0x10,SHORT=0x20,
      SIGNED_VALUE=0x40,ALTERNATE=0x80,NEGATIVE=0x100,OCTAL_ZERO=0x200,
      WIDE=0x800,LONG64=0x8000};
static int32_t add(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t sub(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}
static int32_t decimal_digit(int32_t a,uint8_t ch){return (int32_t)((uint32_t)a*10u+ch-0x30u);}
static uint16_t read16(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));}
static uint32_t read32(const uint8_t *p){return (uint32_t)read16(p)|((uint32_t)read16(p+2)<<16);}
static void write_count(uint8_t *p,int32_t count,int bytes){for(int i=0;i<bytes;i++)p[i]=(uint8_t)((uint32_t)count>>(8*i));}
static void put(const PharaohCrtFormatLive *c,uint8_t ch,int32_t *count){
    pharaoh_crt_output_character((uint32_t)(int32_t)(int8_t)ch,c->output_cursor,c->output_remaining,count,c->output_overflow,c->user);
}
static void repeat(const PharaohCrtFormatLive *c,uint8_t ch,int32_t n,int32_t *count){
    for(int32_t i=0;i<n;i++){put(c,ch,count);if(*count==-1)break;}
}
static void write_bytes(const PharaohCrtFormatLive *c,const uint8_t *p,int32_t n,int32_t *count){
    for(int32_t i=0;i<n;i++){put(c,p[i],count);if(*count==-1)break;}
}
/* 00564BC6 */
int32_t pharaoh_crt_format_live(const PharaohCrtFormatLive *c,const uint8_t *format,PharaohCrtVarargCursor args){
    int state=0,wide=0,uppercase=0,skip=0;
    int32_t count=0,width=0,precision=-1,length=0,prefix_length=0;
    uint32_t flags=0;uint8_t buffer[512],prefix[2]={0,0};
    const uint8_t *payload=buffer;
    const uint8_t *p=format;
    while(*p!=0 && count>=0){
        uint8_t ch=*p++;
        unsigned cls=(ch>=0x20&&ch<=0x78)?format_table[ch-0x20]&15u:0;
        state=(int8_t)format_table[cls*8u+(unsigned)state]>>4;
        switch(state){
        case 0:
        literal:
            state=0;wide=0;
            if((*c->character_types)[ch]&0x8000u){put(c,ch,&count);ch=*p++;}
            put(c,ch,&count);break;
        case 1:precision=-1;uppercase=skip=wide=0;prefix_length=width=0;flags=0;break;
        case 2:
            switch(ch){case ' ':flags|=SIGN_SPACE;break;case '#':flags|=ALTERNATE;break;
            case '+':flags|=SIGN_PLUS;break;case '-':flags|=LEFT;break;case '0':flags|=ZERO;break;default:break;}break;
        case 3:
            if(ch=='*'){width=(int32_t)pharaoh_crt_vararg_fetch_u32(&args);if(width<0){flags|=LEFT;width=sub(0,width);}}
            else width=decimal_digit(width,ch);
            break;
        case 4:precision=0;break;
        case 5:
            if(ch=='*'){precision=(int32_t)pharaoh_crt_vararg_fetch_u32(&args);if(precision<0)precision=-1;}
            else precision=decimal_digit(precision,ch);
            break;
        case 6:
            if(ch=='I'){if(p[0]!='6'||p[1]!='4')goto literal;p+=2;flags|=LONG64;}
            else if(ch=='h')flags|=SHORT;else if(ch=='l')flags|=LONG;else if(ch=='w')flags|=WIDE;
            break;
        case 7:{
            switch(ch){
            case 'C':if(!(flags&0x830u))flags|=WIDE;/* fall through */
            case 'c':
                if(flags&0x810u){length=c->wide_to_multibyte(c->user,buffer,(uint16_t)pharaoh_crt_vararg_fetch_promoted_u16(&args));if(length<0)skip=1;}
                else{buffer[0]=(uint8_t)pharaoh_crt_vararg_fetch_u32(&args);length=1;}
                payload=buffer;break;
            case 'S':if(!(flags&0x830u))flags|=WIDE;/* fall through */
            case 's':{
                uint32_t token=pharaoh_crt_vararg_fetch_u32(&args);int32_t maximum=precision==-1?INT32_MAX:precision;
                wide=(flags&0x810u)!=0;
                payload=token?c->resolve_pointer(c->user,token):(wide?(const uint8_t *)*c->null_wide:*c->null_narrow);
                length=0;
                while(maximum!=0&&(wide?read16(payload+2u*(unsigned)length)!=0:payload[length]!=0)){maximum=sub(maximum,1);length=add(length,1);}
                break;}
            case 'Z':{
                uint32_t token=pharaoh_crt_vararg_fetch_u32(&args);
                const uint8_t *record=token?c->resolve_pointer(c->user,token):0;
                uint32_t contents=record?read32(record+4):0;
                if(!contents){payload=*c->null_narrow;length=(int32_t)pharaoh_string_length((const char *)payload);}
                else{payload=c->resolve_pointer(c->user,contents);length=(int16_t)read16(record);wide=(flags&WIDE)!=0;if(wide)length=(int32_t)((uint32_t)length>>1);}
                break;}
            case 'E':case 'G':uppercase=1;ch=(uint8_t)(ch+32);/* fall through */
            case 'e':case 'f':case 'g':{
                flags|=SIGNED_VALUE;payload=buffer;
                if(precision<0)precision=6;else if(!precision&&ch=='g')precision=1;
                uint64_t bits=pharaoh_crt_vararg_fetch_u64(&args);
                PharaohCrtDoubleBits b={(uint32_t)bits,(uint32_t)(bits>>32)};
                c->format_float(c->user,&b,buffer,(int32_t)ch,precision,uppercase);
                if((flags&ALTERNATE)&&precision==0)c->force_decimal_point(c->user,buffer);
                if(ch=='g'&&!(flags&ALTERNATE))c->crop_float_zeros(c->user,buffer);
                if(buffer[0]=='-'){flags|=NEGATIVE;payload++;}
                length=(int32_t)pharaoh_string_length((const char *)payload);break;}
            case 'n':{
                uint8_t *destination=c->resolve_pointer(c->user,pharaoh_crt_vararg_fetch_u32(&args));
                write_count(destination,count,(flags&SHORT)?2:4);skip=1;break;}
            case 'd':case 'i':case 'u':case 'o':case 'p':case 'x':case 'X':{
                uint64_t radix=10,value;
                int32_t letter_offset=7;
                if(ch=='d'||ch=='i')flags|=SIGNED_VALUE;
                if(ch=='o'){radix=8;if(flags&ALTERNATE)flags|=OCTAL_ZERO;}
                if(ch=='p'||ch=='X'||ch=='x'){
                    radix=16;if(ch=='p')precision=8;if(ch=='x')letter_offset=39;
                    if(flags&ALTERNATE){prefix[0]='0';prefix[1]=(uint8_t)(letter_offset+'Q');prefix_length=2;}
                }
                if(flags&LONG64)value=pharaoh_crt_vararg_fetch_u64(&args);
                else{
                    uint32_t v=pharaoh_crt_vararg_fetch_u32(&args);
                    if(flags&SHORT)v=(flags&SIGNED_VALUE)?(uint32_t)(int32_t)(int16_t)v:(uint16_t)v;
                    value=(flags&SIGNED_VALUE)?(uint64_t)(int64_t)(int32_t)v:v;
                }
                if((flags&SIGNED_VALUE)&&(value>>63)){value=0-value;flags|=NEGATIVE;}
                if(!(flags&LONG64))value=(uint32_t)value;
                if(precision<0)precision=1;else flags&=~(uint32_t)ZERO;
                if(!value)prefix_length=0;
                uint8_t *end=buffer+sizeof buffer,*out=end;
                while(precision>0||value!=0){
                    unsigned digit=(unsigned)pharaoh_crt_unsigned_remainder_64(value,radix)+'0';
                    value=pharaoh_crt_unsigned_divide_64(value,radix);
                    if(digit>'9')digit+=(unsigned)letter_offset;
                    *--out=(uint8_t)digit;precision=sub(precision,1);
                }
                precision=sub(precision,1);
                if((flags&OCTAL_ZERO)&&(out==end||*out!='0'))*--out='0';
                payload=out;length=(int32_t)(end-out);break;}
            default:break; /* native unhandled conversion may reuse stale payload */
            }
            if(skip)break;
            if(flags&SIGNED_VALUE){
                if(flags&NEGATIVE){prefix[0]='-';prefix_length=1;}
                else if(flags&SIGN_PLUS){prefix[0]='+';prefix_length=1;}
                else if(flags&SIGN_SPACE){prefix[0]=' ';prefix_length=1;}
            }
            int32_t padding=sub(sub(width,prefix_length),length);
            if(!(flags&(LEFT|ZERO)))repeat(c,' ',padding,&count);
            write_bytes(c,prefix,prefix_length,&count);
            if((flags&ZERO)&&!(flags&LEFT))repeat(c,'0',padding,&count);
            if(wide&&length>0){
                for(int32_t i=0;i<length;i++){
                    uint8_t bytes[4];int32_t n=c->wide_to_multibyte(c->user,bytes,read16(payload+2u*(unsigned)i));
                    if(n<=0)break;
                    write_bytes(c,bytes,n,&count);
                }
            }else write_bytes(c,payload,length,&count);
            if(flags&LEFT)repeat(c,' ',padding,&count);
            break;}
        default:break;
        }
    }
    return count;
}

#include "ui/RichText.h"

#include "core/PercentageAdjust.h"
#include "core/PercentageScale.h"

#include <string.h>

/* Complete pinned EXE byte table at 0x005E047C, indexed by character. */
static const uint8_t glyphIds[256] = {
    0xb1,0x01,0x59,0x01,0x70,0xb9,0x4c,0x00,0x80,0xf7,0x51,0x00,0x00,0x00,0x00,0x01,
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x73,0x61,0x76,0x65,0x5c,0x00,0x00,0x00,
    0x00,0x3f,0x40,0x00,0x00,0x41,0x00,0x4a,0x43,0x44,0x42,0x46,0x4e,0x45,0x4f,0x4d,
    0x3e,0x35,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x48,0x49,0x00,0x47,0x00,0x4b,
    0x00,0x1b,0x1c,0x1d,0x1e,0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,
    0x2a,0x2b,0x2c,0x2d,0x2e,0x2f,0x30,0x31,0x32,0x33,0x34,0x00,0x63,0x00,0x00,0x50,
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
    0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x00,0x00,0x00,0x00,0x00,
    0x65,0x61,0x56,0x54,0x51,0x53,0x01,0x67,0x81,0x55,0x57,0x59,0x6e,0x5d,0x69,0x1b,
    0x6a,0x67,0x6d,0x60,0x5d,0x5f,0x64,0x63,0x19,0x7b,0x6b,0x00,0x6f,0x00,0x00,0x00,
    0x52,0x7f,0x5e,0x62,0x66,0x6c,0x01,0x0f,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x82,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,
    0x72,0x70,0x71,0x71,0x69,0x83,0x6d,0x65,0x74,0x6a,0x73,0x73,0x77,0x75,0x76,0x76,
    0x00,0x6c,0x7a,0x78,0x79,0x79,0x7b,0x00,0x84,0x7e,0x7c,0x7d,0x6b,0x33,0x00,0x68,
    0x53,0x52,0x54,0x51,0x51,0x85,0x67,0x65,0x57,0x56,0x58,0x55,0x5b,0x5a,0x5c,0x59,
    0x00,0x66,0x5f,0x5e,0x60,0x60,0x5d,0x00,0x86,0x63,0x62,0x64,0x61,0x19,0x00,0x19
};

static int32_t Add32(int32_t a,int32_t b){return (int32_t)((uint32_t)a+(uint32_t)b);}
static int32_t Sub32(int32_t a,int32_t b){return (int32_t)((uint32_t)a-(uint32_t)b);}

static const SpriteImageRecordContext *ImageRecord(
    const RichTextState *state, uint32_t image)
{
    /* Native 0x004CC05C/0x004C86BE: a signed JL against 0x0126517C. */
    if ((int32_t)image >= (int32_t)state->imageCount) image = 0;
    return &state->images[image];
}

/* Native004CC070: eight real powers; longer inputs read the following IO
 * path bytes as DWORD weights. Possible original bug; preserve the live alias.
 * tail must contain four readable bytes per exponent above7. */
int32_t ParseDecimalWithTail(const uint8_t *text,const uint8_t *tail)
{
    static const uint32_t powers[8]={1,10,100,1000,10000,100000,1000000,10000000};
    const uint32_t negative=*text=='-';
    if (negative) ++text;
    uint32_t digits=0,value=0;
    while (text[digits]>='0' && text[digits]<='9') ++digits;
    for (uint32_t i=0;i<digits;++i) {
        const uint32_t exponent=digits-i-1u;
        uint32_t weight;
        if (exponent<8) weight=powers[exponent];
        else {
            const uint8_t *const w=tail+(exponent-8u)*4u;
            weight=(uint32_t)w[0]|((uint32_t)w[1]<<8)|
                ((uint32_t)w[2]<<16)|((uint32_t)w[3]<<24);
        }
        value+=(uint32_t)(text[i]-'0')*weight;
    }
    return (int32_t)(negative?0u-value:value);
}

/* Convenience for the native eight-digit domain; no tail is read there. */
int32_t ParseDecimal(const uint8_t *text)
{return ParseDecimalWithTail(text,NULL);}

/* Complete C translation of Pharaoh.exe 0x004C8040. */
void RichTextResetLinks(RichTextState *state)
{
    memset(state->links, 0, sizeof(state->links));
    state->linkCount = 0;
    state->totalLinkCount = 0;
}

void RichTextAddLink(RichTextState *state, int32_t id,
    int32_t left, int32_t right, int32_t y)
{
    if (state->totalLinkCount >= RichTextLinkLimit) return;
    RichTextLink *const link = &state->links[state->linkCount];
    link->left = Add32(left, -2);
    link->right = Add32(right, 2);
    link->top = Add32(y, -1);
    link->bottom = Add32(y, 13);
    link->id = id;
    state->linkCount = Add32(state->linkCount, 1);
    state->totalLinkCount = Add32(state->totalLinkCount, 1);
}

/* Complete C translation of Pharaoh.exe 0x004CC020. */
int32_t RichTextCharacterWidth(RichTextState *state,
    uint8_t character, uint32_t font)
{
    if (character == 0) return 0;
    if (character == ' ') return 4;
    state->currentGlyph = glyphIds[character];
    const uint8_t glyph = (uint8_t)state->currentGlyph;
    if (glyph == 0) return 0;
    return ImageRecord(state, font + glyph - 1u)->width + 1;
}

/* Native glyph-index table005E049C, distinct from the character table. */
static const uint8_t glyphImages[256]={
    0x00,0x3f,0x40,0x00,0x00,0x41,0x00,0x4a,0x43,0x44,0x42,0x46,0x4e,0x45,0x4f,0x4d,
    0x3e,0x35,0x36,0x37,0x38,0x39,0x3a,0x3b,0x3c,0x3d,0x48,0x49,0x00,0x47,0x00,0x4b,
    0x00,0x1b,0x1c,0x1d,0x1e,0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,
    0x2a,0x2b,0x2c,0x2d,0x2e,0x2f,0x30,0x31,0x32,0x33,0x34,0x00,0x63,0x00,0x00,0x50,
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x0a,0x0b,0x0c,0x0d,0x0e,0x0f,
    0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x00,0x00,0x00,0x00,0x00,
    0x65,0x61,0x56,0x54,0x51,0x53,0x01,0x67,0x81,0x55,0x57,0x59,0x6e,0x5d,0x69,0x1b,
    0x6a,0x67,0x6d,0x60,0x5d,0x5f,0x64,0x63,0x19,0x7b,0x6b,0x00,0x6f,0x00,0x00,0x00,
    0x52,0x7f,0x5e,0x62,0x66,0x6c,0x01,0x0f,0x80,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
    0x82,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x80,
    0x72,0x70,0x71,0x71,0x69,0x83,0x6d,0x65,0x74,0x6a,0x73,0x73,0x77,0x75,0x76,0x76,
    0x00,0x6c,0x7a,0x78,0x79,0x79,0x7b,0x00,0x84,0x7e,0x7c,0x7d,0x6b,0x33,0x00,0x68,
    0x53,0x52,0x54,0x51,0x51,0x85,0x67,0x65,0x57,0x56,0x58,0x55,0x5b,0x5a,0x5c,0x59,
    0x00,0x66,0x5f,0x5e,0x60,0x60,0x5d,0x00,0x86,0x63,0x62,0x64,0x61,0x19,0x00,0x19,
    0x35,0x35,0x35,0x00,0x35,0x35,0x36,0x00,0x35,0x36,0x35,0x00,0x36,0x35,0x35,0x00,
    0x01,0x00,0x00,0x00,0x0a,0x00,0x00,0x00,0x64,0x00,0x00,0x00,0xe8,0x03,0x00,0x00,
};

/* Native004C8480, retained complete Unit01633 C. */
int32_t RichTextWordWidth(RichTextState *state,const uint8_t *text)
{
    const uint8_t *p=(const uint8_t *)text;int32_t width=0,iterations=1;uint8_t nonspace=0,c;
    state->consumedBytes=0;
    do {
        c=*p++;if(!c)return width;
        if(c=='@') {
            c=*p++;
            if(!nonspace) {
                if(c=='P'||c=='L'){state->consumedBytes=Add32(state->consumedBytes,2);return 0;}
                if(c=='G') {
                    state->consumedBytes=Add32(state->consumedBytes,2);c=*p++;
                    while(c>='0'&&c<='9'){state->consumedBytes=Add32(state->consumedBytes,1);c=*p++;}
                    return 0;
                }
                do {state->consumedBytes=Add32(state->consumedBytes,1);if(c<'0'||c>'9')break;c=*p++;}while(1);
            }
        }
        if(c==' '){if(nonspace)return width;width=Add32(width,4);}
        else if(c>' '){width=Add32(width,RichTextCharacterWidth(state,c,state->normalFont));nonspace=1;}
        state->consumedBytes=Add32(state->consumedBytes,1);iterations=Add32(iterations,1);
    }while(iterations<2000);
    return width;
}

/* Native004C8680; the current glyph is reloaded after the sprite endpoint. */
int32_t RichTextDrawGlyph(RichTextState *state,
    const RichTextOperations *operations,uint32_t font,uint8_t glyph,
    int32_t x,int32_t y,int32_t calculate,int32_t flags)
{
    state->currentGlyph=glyphImages[glyph];
    if (!state->currentGlyph) return 0;
    const uint32_t index=font+state->currentGlyph-1u;
    int32_t offset=Sub32(ImageRecord(state,index)->height,flags?16:11);
    if (offset<0 || glyph<96 || glyph==199 || glyph==231) offset=0;
    if (!calculate) operations->drawGlyph(operations->userData,index,x,
        Sub32(y,offset),state->color);
    return ImageRecord(state,font+state->currentGlyph-1u)->width;
}

/* Native004C8590, retained complete Unit01634 C. */
void RichTextDrawLine(RichTextState *state,
    const RichTextOperations *operations,const uint8_t *text,
    int32_t x,int32_t y,int32_t calculate,int32_t flags)
{
    const uint8_t *p=(const uint8_t *)text;uint8_t c=*p++;int32_t highlighted=0,font,advance;
    while(c) {
        if(c=='@') {
            int32_t link=ParseDecimalWithTail(p,state->decimalTail),width;
            /* Possible native bug: an isolated numeric marker consumes its NUL.
             * Preserve the scanner; native callers require following text/delimiter. */
            c=*p++;while(c>='0'&&c<='9')c=*p++;
            width=RichTextWordWidth(state,p-1);highlighted=Add32(state->consumedBytes,1);
            RichTextAddLink(state,link,x,Add32(x,width),y);
        }
        if(c>=' ') {
            uint8_t glyph=(uint8_t)(c-32);
            font=state->normalFont;if(highlighted>0){--highlighted;font=state->linkFont;}
            /* Possible native bug: space measures4 pixels but advances6 here. Preserved. */
            if(!glyphImages[glyph])advance=6;
            else {
                advance=RichTextDrawGlyph(state,operations,(uint32_t)font,glyph,x,y,calculate,flags);
                if((uint32_t)font==state->largeFont)advance=Add32(advance,2);
            }
            x=Add32(x,advance);
        }
        c=*p++;
    }
}

/* Native004C8070, retained complete Unit01632 C. */
void RichTextDraw(RichTextState *state,
    const RichTextOperations *operations,const uint8_t *text,
    int32_t x,int32_t y,int32_t width,int32_t calculate,int32_t flags)
{
    const uint8_t *p=(const uint8_t *)text;int32_t remaining=0,image=0,delay=0,line=0,iterations=0;
    uint8_t *const lineBuffer=state->borrowedLineBuffer?state->borrowedLineBuffer:state->lineBuffer;
    uint8_t more=1,indent=0;
    if(calculate==1)state->lineCount=0;
    for(;;) {
        int32_t used,xIndent,length=0;uint8_t trim=1,skip=0;
        if((!more&&!remaining)||(iterations=Add32(iterations,1))>=1000)return;
        memset(lineBuffer,0,200);used=xIndent=indent?50:0;indent=0;
        while((more||remaining)&&used<width) {
            int32_t consumed,n;
            if(remaining){remaining=Sub32(remaining,1);break;}
            used=Add32(used,RichTextWordWidth(state,p));
            if(used>=width){if(!used)more=0;continue;}
            consumed=state->consumedBytes;
            for(n=0;n<consumed;n=Add32(n,1)) {
                uint8_t c=*p++;
                if(c=='@') {
                    if(*p=='P'){indent=1;++p;used=width;break;}
                    if(*p=='L'){++p;used=width;break;}
                    if(*p=='G') {
                        if(length&&calculate==1)state->lineCount=Add32(state->lineCount,1);
                        ++p;image=Sub32(Add32(state->inlineImageFirst,ParseDecimalWithTail(p,state->decimalTail)),1);
                        /* Possible native bug: an isolated numeric marker consumes its NUL.
             * Preserve the scanner; native callers require following text/delimiter. */
            c=*p++;while(c>='0'&&c<='9')c=*p++;
                        remaining=Add32(ImageRecord(state,(uint32_t)image)->height/16,2);used=width;if(line>0)delay=1;break;
                    }
                }
                if(!trim||c!=' '){trim=0;lineBuffer[(uint32_t)length]=c;length=Add32(length,1);}
            }
            if(!*p)more=0;
        }
        state->drawMode=1;state->currentLineWidth=0;state->drawActive=1;
        if(!calculate)skip=line<state->scrollPosition||line>=Add32(state->viewportLines,state->scrollPosition);
        if(calculate||!skip) {
            RichTextDrawLine(state,operations,lineBuffer,Add32(x,xIndent),y,calculate,flags);
            if(state->normalFont==state->largeFont) {
                uint16_t Color=state->color;state->color=state->colorVariant==2?0xff3a:0x7f9a;
                RichTextDrawLine(state,operations,lineBuffer,Sub32(Add32(x,xIndent),1),Sub32(y,1),calculate,flags);
                state->color=Color;
            }
        }
        if(!calculate&&image) {
            if(delay)delay=Sub32(delay,1);
            else {
                int32_t sy,sx,center=Sub32(Sub32((int32_t)(state->textWidthBlocks*16u),ImageRecord(state,(uint32_t)image)->width),4);
                remaining=Add32(ImageRecord(state,(uint32_t)image)->height/16,2);
                if(line<Add32(state->viewportLines,state->scrollPosition)) {
                    sy=Add32(y,8);if(line<state->scrollPosition)sy=Add32(sy,(int32_t)((uint32_t)Sub32(line,state->scrollPosition)*16u));
                    sx=Sub32(Add32(x,center/2),4);operations->drawSprite(operations->userData,(uint32_t)image,sx,sy);
                }
                image=0;
            }
        }
        if(state->currentLineWidth>state->maximumLineWidth)state->maximumLineWidth=state->currentLineWidth;
        line=Add32(line,1);if(calculate==1)state->lineCount=Add32(state->lineCount,1);
        if(!skip){y=Add32(y,16);state->currentYAdvance=Add32(state->currentYAdvance,16);}
    }
}

int32_t RichTextHandleScrollbar(
    RichTextScrollbarState *scrollbar,
    RichTextState *richText)
{
    if (scrollbar->scrollMaximum < 1 ||
        scrollbar->mouseLeftDown == 0) return 0;

    const int32_t right = scrollbar->panelX +
        scrollbar->panelWidthBlocks * 16;
    const int32_t range = scrollbar->panelHeightBlocks * 16 - 52;
    if (scrollbar->mouseX < right + 1 ||
        scrollbar->mouseX > right + 41 ||
        scrollbar->mouseY < scrollbar->panelY + 26 ||
        scrollbar->mouseY > scrollbar->panelY + 26 + range) return 0;

    int32_t position = scrollbar->mouseY - scrollbar->panelY - 11;
    if (position > range) position = range;
    const PercentageScaleResult percentage =
        ScaleValueToPercent(position, range);
    scrollbar->scrollPosition = AdjustByPercentage(
        scrollbar->scrollMaximum, percentage.value);
    scrollbar->dragging = 1;
    scrollbar->dragPosition = position - 25;
    RichTextResetLinks(richText);
    if (scrollbar->dragPosition < 0) scrollbar->dragPosition = 0;
    scrollbar->redrawRequested = 2;
    return 1;
}

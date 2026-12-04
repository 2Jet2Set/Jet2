/* Object 0x00110710-0x00110EDF: seven-digit spinning total counter.
   Vtable 0x1D26A8: scalar destructor 0x110B20, Exec0Default 0x110890,
   DrawListDefault 0x110B40. Constructor and destructor share handler 0x189D28.
   Next constructor 0x110EE0 writes the distinct vtable 0x1D2788. */
#include "CTotalCounter.hpp"
#include "CounterWindow.hpp"
#include "../Mission/CTalkEvent.hpp"
#include "CTextRenderer.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
void FillTextGlyph(char * str, struct TextGlyph * out);
extern D3DRECT g_totalViewports[4];
extern float g_totalDigitX[7];
extern float g_totalDigitY[11];

// Address: 0x00110710
// Status: matching
// Quality: stand-in (the done flag typed void * and cleared through a DWORD cast)
CTotalCounter::CTotalCounter(CActBase *parent,eACTID id,eACTFLAG flags,UINT kind,UINT value,UINT column,void *doneFlag) : CActBase(parent,id,flags) {
	this->doneFlag_MAYBE = doneFlag;
	this->quad = NULL;
	*(DWORD *)doneFlag = 0;
	this->kind_MAYBE = kind;
	this->column_MAYBE = column;
	switch (column) {
	case 1: this->xOffset = 140.0f; break;
	default: this->xOffset = 0.0f; break;
	}
	this->value = value;
	this->state = 0;
	this->counter = 0;
	if (g_drawFactory->createChild(0xE,0,&this->quad) < 0) {
		this->SetDelete(this);
		this->SetDeleteChild(this->m_lpChild);
		this->quad = NULL;
	} else {
		this->texIndex = g_textureSlots.getTexIndex((UINT)FileGet(eFILETYPE_MARKFONTORDEFAULT,3,0,0));
		for (int i=0;i<4;i++) {
			this->vertices[i].colour = 0xFFFFFFFF;
			this->vertices[i].specular_MAYBE = 0xFFFFFF;
		}
	}
}

// Address: 0x00110830
// Status: matching
CTotalCounter::~CTotalCounter() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x00110890
// Status: matching
// Quality: stand-in (the blanking loop walks a pointer through next and compares it with cursor[-7], reaching into shown)
void CTotalCounter::Exec0Default() {
	CClearScreen *parent = (CClearScreen *)this->m_lpParent;
	switch (this->state) {
	case 0:
		this->state = 1;
	case 1:
		if (parent->revealFlags & 0x800000) {
			this->digit = 6;
			this->cycles = 0;
			this->current = 0;
			this->digitCount = 0;
			WriteDigits(this->value,7,this->digits,0);
			for (int n=6;n>=0;n--) {
				if (this->digits[n] == -1) break;
				this->digitCount++;
			}
			WriteDigits(0,7,this->shown,this->current);
			WriteDigits(0,7,this->next,(this->current+1)%10);
			this->counter = 0;
			this->state = 2;
		}
		break;
	case 2:
		this->counter++;
		this->slide = (g_fontSheets[1].cellHeight * 0.532f) * ((float)this->counter * 0.2f);
		if (this->counter > 4) {
			this->slide = 0.0f;
			this->counter = 0;
			this->current++;
			if (this->current > 9) {
				this->current = 0;
				this->cycles++;
			}
			WriteDigits(0,7,this->shown,this->current);
			int *next = this->next;
			WriteDigits(0,7,next,(this->current+1)%10);
			if (this->cycles > 0 && this->shown[this->digit] == this->digits[this->digit]) {
				this->digit--;
				if (this->digit < 0) {
					parent->revealFlags |= 0x10000;
					this->digit = 0;
					this->state = 3;
				}
				this->cycles = 0;
			}
			for (int n=6;n>=this->digit;n--) {
				this->shown[n] = this->digits[n];
				this->next[n] = this->digits[n];
			}
			int *cursor = next;
			for (int n=7;n!=0;n--,cursor++) {
				if (*cursor == cursor[-7]) *cursor = -1;
			}
		}
		break;
	case 3:
		break;
	case 4: {
		WriteDigits(this->value,7,this->shown,0);
		int *next = this->next;
		for (int n=7;n!=0;n--,next++) *next = -1;
		parent->revealFlags |= 0x10000;
		this->state = 3;
		break;
	}
	}
	if (parent->revealFlags & 0x40000000) this->state = 4;
}

// Address: 0x00110B20
// Status: matching
// Symbol: ??_GCTotalCounter@@UAEPAXI@Z


// Address: 0x002217F0
// The 0x58 bytes start an object: a table that size is aligned to 8. Nothing reads it.
DWORD g_totalCounterSpare_MAYBE[22] = {
	0, 0x280, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0,
	0x12c, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0, 0x12c, 0xb0, 0x12c
};

// Address: 0x00221848
float g_totalDigitX[7] = {103.0f,127.0f,151.0f,175.0f,199.0f,223.0f,247.0f};

// Address: 0x00221864
float g_totalDigitY[11] = {202.0f,202.0f,202.0f,202.0f,202.0f,202.0f,202.0f,202.0f,202.0f,202.0f,202.0f};

// Address: 0x00221890
D3DRECT g_totalViewports[4] = {{0,202,640,226},{127,286,300,310},{127,286,300,310},{127,286,300,310}};


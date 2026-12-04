/* Object 0x0010FD30-0x0011070F: spinning two-digit result counters.
   Constructor 0x10FD30 and destructor 0x10FEC0 share handler 0x189D08.
   Vtable 0x1D2580 points at deleting destructor 0x1101C0, Exec0Default
   0x1101E0 and DrawListDefault 0x110330. The next constructor (0x110710)
   stores vtable 0x1D26A8 and starts the following object. */
#include "CounterWindow.hpp"
#include "CResultCounters.hpp"
#include "../Mission/CRaceMarkers.hpp"
#include "../Stage/CSysTagManager.hpp"
#include "CTextRenderer.hpp"
#include "../Core/CTextureSlots.hpp"
#include "../Files/Files.hpp"
extern char ** charNames[5];
UINT PlayerFlagCount(UINT playerIndex);
void FillTextGlyph(char * str, struct TextGlyph * out);
extern D3DRECT g_resultViewports[];
extern float g_resultDigitX[2];
extern float g_resultRowY[4];

// Address: 0x0010FD30
// Status: matching
CResultCounters::CResultCounters(CActBase * parent, eACTID id, eACTFLAG flags, UINT kind, UINT layout) : CActBase(parent,id,flags) {
	this->kind = kind;
	this->layout_MAYBE = layout;
	for (int i=0;i<4;i++) {
		this->rows[i].character = -1;
		this->rows[i].state = 0;
		this->rows[i].value = 0;
	}
	this->state = 0;
	this->counter = 0;
	this->count = 0;
	for (int i=0;i<4;i++) {
		RacePlayerState * state = (RacePlayerState *)g_lpActMan->GetAction((eACTID)(i+eACTID_SOMEPLAYERSTATE_MIN));
		if (state != NULL) {
			RacePlayer * player = (RacePlayer *)g_lpActMan->GetAction(state->playerId);
			if (player != NULL) {
				this->rows[this->count].character = player->charID;
				switch (this->kind) {
				case 1: this->rows[this->count].value = g_lpTagManager.countTagsByPlayer(i,FALSE); break;
				case 0: this->rows[this->count].value = PlayerFlagCount(i); break;
				}
				this->count++;
			}
		}
	}
	this->quad = NULL;
	if (g_drawFactory->createChild(0x10,0,&this->quad) < 0) {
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

// Address: 0x0010FEC0
// Status: matching
CResultCounters::~CResultCounters() {
	if (this->quad != NULL) {
		this->quad->Release();
		this->quad = NULL;
	}
}

// Address: 0x0010FF20
// Status: matching
// Original defect: the last loop copies the two shown and the two next digits onto themselves. The copies
// leave no code, but the pointer the compiler steps for them stays, in a stack slot that is never read.
void CResultCounters::ResetRows() {
	for (int i=0;i<this->count;i++) {
		this->rows[i].digit = 1;
		this->rows[i].cycles = 0;
		this->rows[i].current = 0;
		this->rows[i].digitCount = 0;
		WriteDigits(this->rows[i].value,2,this->rows[i].digits,0);
		for (int n=1;n>=0;n--) {
			if (this->rows[i].digits[n] == -1) break;
			this->rows[i].digitCount++;
		}
		WriteDigits(0,2,this->rows[i].shown,0);
		WriteDigits(1,2,this->rows[i].next,1);
		for (int n=0;n<2;n++) {
			this->rows[i].shown[n] = this->rows[i].shown[n];
			this->rows[i].next[n] = this->rows[i].next[n];
		}
		this->rows[i].counter = 0;
	}
}

// Address: 0x0010FFD0
// Status: matching
// Quality: stand-in (slide cleared through a DWORD cast, and the blanking loop walks a pointer compared with cursor[-2])
// The digit step clears slide and counter before incrementing current, and the blanking loop walks
// a copy of next (next itself stays in the dead argument's slot), as in CTotalCounter::Exec0Default.
// Original defect: digits[digit] is read before checking whether digit is negative;
// preserve this order and the resulting read of the preceding field.
void CResultCounters::StepRow(int row) {
	if (this->rows[row].character != -1 && this->rows[row].state != 3) {
		this->rows[row].counter++;
		this->rows[row].slide = ((float)this->rows[row].counter * 0.2f) * g_fontSheets[0].cellHeight;
		if (this->rows[row].counter >= 5) {
			*(DWORD *)&this->rows[row].slide = 0;
			this->rows[row].counter = 0;
			this->rows[row].current++;
			if (this->rows[row].current > 9) {
				this->rows[row].current = 0;
				this->rows[row].cycles++;
			}
			WriteDigits(this->rows[row].current,2,this->rows[row].shown,this->rows[row].current);
			int digit = (this->rows[row].current + 1) % 10;
			int * next = this->rows[row].next;
			WriteDigits(digit,2,next,digit);
			if (this->rows[row].cycles > 0 && this->rows[row].current == this->rows[row].digits[this->rows[row].digit]) {
				if (this->rows[row].digit < 0) {
					this->rows[row].digit = 0;
					this->rows[row].state = 3;
				}
				this->rows[row].cycles = 0;
				this->rows[row].digit--;
			}
			for (int n=1;n>=this->rows[row].digit+1;n--) {
				this->rows[row].shown[n] = this->rows[row].digits[n];
				this->rows[row].next[n] = this->rows[row].digits[n];
			}
			int * cursor = next;
			for (int n=2;n!=0;n--,cursor++) {
				if (*cursor == cursor[-2]) *cursor = -1;
			}
		}
	}
}

// Address: 0x00110150
// Status: matching
void CResultCounters::FinishRows() {
	if (this->state < 3) {
		for (int i=0;i<this->count;i++) {
			WriteDigits(this->rows[i].value,2,this->rows[i].shown,0);
			for (int n=0;n<2;n++) this->rows[i].next[n] = -1;
			this->rows[i].state = 3;
		}
		this->state = 3;
	}
}

// Address: 0x001101B0
// Status: matching
int CResultCounters::IsFinished() {
	return this->state == 3;
}

// Address: 0x001101C0
// Status: matching
// Symbol: ??_GCResultCounters@@UAEPAXI@Z


// Address: 0x0022174C
float g_resultDigitX[2] = {400.0f,426.0f};

// Address: 0x00221754
float g_resultRowY[4] = {200.0f,240.0f,280.0f,320.0f};


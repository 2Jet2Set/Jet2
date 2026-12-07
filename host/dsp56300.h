// The DSP56300 core of the MCPX's global processor (GP), interpreted: its X, Y and P memories, the registers, the
// DMA engine that moves blocks between them and the scratch memory, and the peripheral registers its programs poll.
// It runs the effects image the game downloads (dsstdfx.bin) once a frame of 32 samples, as the hardware does.
#pragma once
#include <stdint.h>
#include <vector>

class Dsp56300 {
public:
	static constexpr uint32_t XSIZE = 0x1800, YSIZE = 0x800, PSIZE = 0x1000;
	uint32_t x[XSIZE], y[YSIZE], p[PSIZE];
	std::vector<uint8_t> scratch;  // the scratch memory the DMA reads and writes, by its DSP address
	uint32_t interrupts = 0;       // x:$FFFFC5: bit 7, the DMA reached the end of its list
	uint64_t executed = 0;

	Dsp56300();
	void Reset();
	void CodeChanged();  // after p[] was written
	// Calls the subroutine at entry and runs until it returns. False when it ran past budget instructions or met
	// an instruction the interpreter does not know (logged once).
	bool Call(uint32_t entry, uint64_t budget);
	// X memory as the processor addresses it: $C00 to $FFF are the mix bins of $1400 to $17FF
	uint32_t ReadX(uint32_t addr) { return ReadMem(0, addr); }
	void WriteX(uint32_t addr, uint32_t v) { WriteMem(0, addr, v); }

private:
	struct Op {
		uint8_t kind = 0, len = 1, alu = 0, mv = 0;
		uint8_t f[8] = {};
		uint32_t ext = 0;
	};
	Op ops[PSIZE];
	uint8_t decoded[PSIZE];

	// registers
	// the registers that are plain words, by their six-bit code in the instructions
	union {
		uint32_t g[64] = {};
		struct {
			uint32_t pad0[4], x0, x1, y0, y1, pad1[8], r[8], n[8], m[8], pad2[2], ep, pad3[5], vba, sc, pad4[6];
			uint32_t sz, sr, omr, sp, pad5[2], la, lc;
		};
	};
	int64_t acc[2] = {};
	uint32_t ssh[16] = {}, ssl[16] = {};
	uint32_t pc = 0;
	bool failed = false;
	// DMA
	uint32_t dmaNext = 0, dmaStart = 0, dmaControl = 0, dmaConfig = 0;

	const Op & Decode(uint32_t at);
	bool DecodeWord(uint32_t at, Op & op);
	void Exec(const Op & op, uint32_t at);
	void Unknown(uint32_t at, const char * why);

	uint32_t ReadReg(int code);
	void WriteReg(int code, uint32_t v);
	uint32_t ReadMem(int space, uint32_t addr);
	void WriteMem(int space, uint32_t addr, uint32_t v);
	uint32_t ReadPeripheral(uint32_t addr);
	void WritePeripheral(uint32_t addr, uint32_t v);
	uint32_t AddrAdd(int i, uint32_t base, int32_t d);
	uint32_t Ea(int mode, int reg, uint32_t ext);
	void Push(uint32_t hi, uint32_t lo);
	void Pop(uint32_t & hi, uint32_t & lo);
	bool Cond(int cc) const;
	uint32_t Limit(int64_t a);
	int64_t Round(int64_t v) const;
	void Flags(int64_t v, bool v_, bool c, bool setC);
	void Alu(int op, bool & ok);
	void Dma();
	// the common cases of the above, inline
	uint32_t Reg(int code) { return ((unsigned)(code - 8) >= 8 && code < 0x3B) ? g[code] : ReadReg(code); }
	void SetReg(int code, uint32_t v) {
		if ((unsigned)(code - 8) >= 8 && code < 0x3B) g[code] = v & 0xFFFFFF;
		else WriteReg(code, v);
	}
	uint32_t Mem(int space, uint32_t addr) {
		if (space == 0 && addr < 0xC00) return x[addr];
		if (space == 1 && addr < YSIZE) return y[addr];
		return ReadMem(space, addr);
	}
	void SetMem(int space, uint32_t addr, uint32_t v) {
		if (space == 0 && addr < 0xC00) x[addr] = v & 0xFFFFFF;
		else if (space == 1 && addr < YSIZE) y[addr] = v & 0xFFFFFF;
		else WriteMem(space, addr, v);
	}
};

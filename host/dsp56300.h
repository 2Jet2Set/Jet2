// Interpreter for the DSP56300 core of the MCPX's global processor (GP). Runs the game's effects image (dsstdfx.bin)
// once per 32-sample frame.
#pragma once
#include <stdint.h>
#include <vector>

class Dsp56300 {
public:
	static constexpr uint32_t XSIZE = 0x1800, YSIZE = 0x800, PSIZE = 0x1000;
	uint32_t x[XSIZE], y[YSIZE], p[PSIZE];
	std::vector<uint8_t> scratch;  // what the DMA reads and writes, by DSP address
	uint32_t interrupts = 0;       // x:$FFFFC5; bit 7: the DMA list is done
	uint64_t executed = 0;

	Dsp56300();
	void Reset();
	void CodeChanged();  // call after writing p[]
	// Runs the subroutine at entry until it returns. False if it exceeds budget instructions or hits an unknown one.
	bool Call(uint32_t entry, uint64_t budget);
	// $C00 to $FFF are the mix bins at $1400 to $17FF
	uint32_t ReadX(uint32_t addr) { return ReadMem(0, addr); }
	void WriteX(uint32_t addr, uint32_t v) { WriteMem(0, addr, v); }

private:
	struct Op {
		uint8_t kind = 0, len = 1, alu = 0, mv = 0;
		uint8_t f[8] = {};
		uint32_t ext = 0;
		void (*run)(Dsp56300 *, const Op *) = nullptr;
	};
	struct Forms;
	Op ops[PSIZE];
	uint8_t decoded[PSIZE];

	// the plain registers, by their six-bit instruction code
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
	bool unsettled = false;  // E, U, N and Z in sr are out of date
	int64_t result = 0;      // what they come from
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
	static uint32_t Wrap(uint32_t mod, uint32_t base, int32_t d);
	uint32_t AddrAdd(int i, uint32_t base, int32_t d) { return m[i] >= 0x8000 ? (base + d) & 0xFFFFFF : Wrap(m[i], base, d); }
	uint32_t Ea(int mode, int reg, uint32_t ext);
	void Push(uint32_t hi, uint32_t lo);
	void PushPc() { Settle(); Push(pc, sr); }
	void SetWord(int d, uint32_t a1);
	void Pop(uint32_t & hi, uint32_t & lo);
	bool Cond(int cc);
	uint32_t Limit(int64_t a);
	int64_t Round(int64_t v) const;
	void Flags(int64_t v, bool v_, bool c, bool setC);
	template <int b> bool Alu();
	void Parallel(const Op & op);
	void Settle();
	void Dma();
	static bool Plain(int code) { return (unsigned)(code - 8) >= 8 && code < 0x39; }
	uint32_t Reg(int code) { return Plain(code) ? g[code] : ReadReg(code); }
	void SetReg(int code, uint32_t v) {
		if (Plain(code)) g[code] = v & 0xFFFFFF;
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

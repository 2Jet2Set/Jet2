// p32pass IN.ll OUT.bc: the game's 32-bit pointers as offsets, for every system.
//
// A pointer member of the game's structures is 32 bits wide (tools/x64rewrite.py: `T * __ptr32`), which clang
// compiles as a pointer of another address space (270, or 271 for __uptr) that it widens to a native pointer by
// sign extension: the 32 bits are the address, so everything the game points at has to lie below 2 GB. No system but
// Windows promises that space, and an ARM Mac maps nothing below 4 GB at all.
//
// Here the 32 bits are an offset instead. There are two ranges of 2 GB less 64 KB, each from a base the host sets
// before the game runs (host/p32.cpp):
//
//   0x00010000 to 0x7FFFFFFF   the arena, p32_arena + value: the game's heap, its threads' stacks, its files
//   0x80000000 to 0xFFFEFFFF   the image, p32_image + (value - 0x80000000): the program's own data and code
//   below 0x00010000, and from 0xFFFF0000 up: the number itself, sign extended: null, a small count or -1 kept
//   in a pointer
//
// The other way, a native pointer below 4 GB is a number and encodes as itself. The game makes such pointers: a
// file's structure holds an offset in a pointer member until it is relocated, `p = (T *)((BYTE *)p + base)` with
// base the file's place as an int, which is its offset in the arena. A small offset decodes as the number, the sum
// is a native pointer below 4 GB, where nothing is, and it encodes as the sum: the right offset.
//
// This program rewrites a unit's LLVM assembly, between clang's two steps (build.py), so that the code generator
// never sees a 32-bit pointer used as an address:
//
//   - a conversion between a 32-bit pointer and a native one decodes or encodes it;
//   - a load, a store, a call or a memory copy through a 32-bit pointer goes through the decoded pointer;
//   - a native pointer cast to an integer of 32 bits or fewer is encoded, and such an integer cast to a native
//     pointer is decoded, also by way of a 64-bit integer in the same expression: the game keeps pointers in DWORDs
//     and adds file offsets to them, which an offset from a base takes as an address does;
//   - a 32-bit pointer passed to a function of variable arguments (a %s of wsprintf) is passed decoded;
//   - a 32-bit pointer to a global in static data, which the linker cannot fill in as an offset from a base only
//     known when the program runs, is left zero, and a record of the place and the global goes to the section
//     p32fix: the host fills the places in before any of the game's code runs.
//
// Arithmetic on a 32-bit pointer (a member's address, an index) stays arithmetic on the offset: within one object it
// gives the same as on the address.
#include "llvm/ADT/SmallVector.h"
#include "llvm/Bitcode/BitcodeWriter.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/DataLayout.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/IntrinsicInst.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Operator.h"
#include "llvm/IR/Verifier.h"
#include "llvm/IRReader/IRReader.h"
#include "llvm/Support/FileSystem.h"
#include "llvm/Support/MemoryBuffer.h"
#include "llvm/Support/SourceMgr.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/TargetParser/Triple.h"
#include "llvm/Transforms/Utils/ModuleUtils.h"
#include <map>
#include <vector>

using namespace llvm;

namespace {

bool IsP32(Type * type) {
	auto * pointer = dyn_cast<PointerType>(type);
	return pointer && (pointer->getAddressSpace() == 270 || pointer->getAddressSpace() == 271);
}
bool IsNative(Type * type) {
	auto * pointer = dyn_cast<PointerType>(type);
	return pointer && pointer->getAddressSpace() == 0;
}

struct Pass {
	Module & M;
	LLVMContext & C;
	const DataLayout & DL;
	IntegerType * I32, * I64;
	PointerType * Ptr;
	Function * decode = nullptr, * encode = nullptr;
	std::vector<std::pair<Constant *, Constant *>> fixups;   // the place (a constant address) and what it points at
	bool failed = false;
	bool game = false;   // a unit of the game, and not of the host, which Windows hands pointers of its own
	// The C functions whose calls are made to fit their definitions: the result's kind and each parameter's, "p" a
	// native pointer, "i32", or "x" anything else (build.py writes the list from every unit's)
	std::map<std::string, std::vector<std::string>> defs;

	explicit Pass(Module & module)
		: M(module), C(module.getContext()), DL(module.getDataLayout()), I32(Type::getInt32Ty(C)), I64(Type::getInt64Ty(C)),
		  Ptr(PointerType::get(C, 0)) {}

	void Fail(const Twine & what, const Value * at) {
		errs() << "p32pass: " << what << ": ";
		at->print(errs());
		errs() << "\n";
		failed = true;
	}

	GlobalVariable * Base(StringRef name) {
		if (auto * global = M.getNamedGlobal(name)) return global;
		return new GlobalVariable(M, Ptr, false, GlobalValue::ExternalLinkage, nullptr, name);
	}

	// ptr p32.decode(i32 value)
	Function * Decode() {
		if (decode) return decode;
		Function * f = Function::Create(FunctionType::get(Ptr, { I32 }, false), GlobalValue::InternalLinkage, "p32.decode", M);
		f->addFnAttr(Attribute::AlwaysInline);
		f->addFnAttr(Attribute::NoUnwind);
		Value * value = f->getArg(0);
		BasicBlock * entry = BasicBlock::Create(C, "", f), * arena = BasicBlock::Create(C, "arena", f);
		BasicBlock * other = BasicBlock::Create(C, "other", f), * image = BasicBlock::Create(C, "image", f);
		BasicBlock * number = BasicBlock::Create(C, "number", f);
		IRBuilder<> b(entry);
		b.CreateCondBr(b.CreateICmpULT(b.CreateSub(value, b.getInt32(0x10000)), b.getInt32(0x7FFF0000)), arena, other);
		b.SetInsertPoint(arena);
		b.CreateRet(b.CreateGEP(b.getInt8Ty(), b.CreateLoad(Ptr, Base("p32_arena")), b.CreateZExt(value, I64)));
		b.SetInsertPoint(other);
		Value * offset = b.CreateXor(value, b.getInt32(0x80000000));
		b.CreateCondBr(b.CreateICmpULT(offset, b.getInt32(0x7FFF0000)), image, number);
		b.SetInsertPoint(image);
		b.CreateRet(b.CreateGEP(b.getInt8Ty(), b.CreateLoad(Ptr, Base("p32_image")), b.CreateZExt(offset, I64)));
		b.SetInsertPoint(number);
		b.CreateRet(b.CreateIntToPtr(b.CreateSExt(value, I64), Ptr));
		return decode = f;
	}

	// i32 p32.encode(ptr pointer). A pointer that is in neither range and no small number goes to the host's
	// p32_bad, which reports it: something the game was handed that is not in the arena.
	Function * Encode() {
		if (encode) return encode;
		Function * f = Function::Create(FunctionType::get(I32, { Ptr }, false), GlobalValue::InternalLinkage, "p32.encode", M);
		f->addFnAttr(Attribute::AlwaysInline);
		f->addFnAttr(Attribute::NoUnwind);
		FunctionCallee bad = M.getOrInsertFunction("p32_bad", FunctionType::get(I32, { Ptr }, false));
		BasicBlock * entry = BasicBlock::Create(C, "", f), * arena = BasicBlock::Create(C, "arena", f);
		BasicBlock * other = BasicBlock::Create(C, "other", f), * image = BasicBlock::Create(C, "image", f);
		BasicBlock * third = BasicBlock::Create(C, "third", f), * number = BasicBlock::Create(C, "number", f);
		BasicBlock * lost = BasicBlock::Create(C, "lost", f);
		IRBuilder<> b(entry);
		Value * address = b.CreatePtrToInt(f->getArg(0), I64);
		Value * inArena = b.CreateSub(address, b.CreatePtrToInt(b.CreateLoad(Ptr, Base("p32_arena")), I64));
		b.CreateCondBr(b.CreateICmpULT(inArena, b.getInt64(0x80000000ull)), arena, other);
		b.SetInsertPoint(arena);
		b.CreateRet(b.CreateTrunc(inArena, I32));
		b.SetInsertPoint(other);
		Value * inImage = b.CreateSub(address, b.CreatePtrToInt(b.CreateLoad(Ptr, Base("p32_image")), I64));
		GlobalVariable * bytes = M.getNamedGlobal("p32_image_bytes");
		if (!bytes) bytes = new GlobalVariable(M, I64, false, GlobalValue::ExternalLinkage, nullptr, "p32_image_bytes");
		b.CreateCondBr(b.CreateICmpULT(inImage, b.CreateLoad(I64, bytes)), image, third);
		b.SetInsertPoint(image);
		b.CreateRet(b.CreateOr(b.CreateTrunc(inImage, I32), b.getInt32(0x80000000)));
		b.SetInsertPoint(third);
		b.CreateCondBr(b.CreateICmpULT(b.CreateAdd(address, b.getInt64(0x10000)), b.getInt64(0x100010000ull)), number, lost);
		b.SetInsertPoint(number);
		b.CreateRet(b.CreateTrunc(address, I32));
		b.SetInsertPoint(lost);
		b.CreateRet(b.CreateCall(bad, { f->getArg(0) }));
		return encode = f;
	}

	// ptr p32.param(ptr pointer): a native pointer from 64 KB to 4 GB is no address: it is 32 bits of the game's
	// that a caller passed as a number, and is decoded.
	Function * param = nullptr;
	Function * Param() {
		if (param) return param;
		Function * f = Function::Create(FunctionType::get(Ptr, { Ptr }, false), GlobalValue::InternalLinkage, "p32.param", M);
		f->addFnAttr(Attribute::AlwaysInline);
		f->addFnAttr(Attribute::NoUnwind);
		BasicBlock * entry = BasicBlock::Create(C, "", f), * offset = BasicBlock::Create(C, "offset", f);
		BasicBlock * address = BasicBlock::Create(C, "address", f);
		IRBuilder<> b(entry);
		Value * value = b.CreatePtrToInt(f->getArg(0), I64);
		b.CreateCondBr(b.CreateICmpULT(b.CreateSub(value, b.getInt64(0x10000)), b.getInt64(0xFFFE0000ull)), offset, address);
		b.SetInsertPoint(offset);
		b.CreateRet(b.CreateCall(Decode(), { b.CreateTrunc(value, I32) }));
		b.SetInsertPoint(address);
		b.CreateRet(f->getArg(0));
		return param = f;
	}

	// The game's functions take their pointer parameters through p32.param. A callback of the sound library is
	// registered and called with its object as a 32-bit number (`((void (*)(Sint32))sjd->trapFunc)(sjd->trapObj)`)
	// and defined with a pointer; the same goes for a C function called without a declaration.
	void Parameters(Function & f) {
		// after the function's stack slots, which are static ones only while nothing that becomes a branch stands
		// before them in the entry block: one that is not is allocated each time the function runs, and its variable
		// is never kept in a register
		IRBuilder<> b(&*f.getEntryBlock().getFirstNonPHIOrDbgOrAlloca());
		for (Argument & argument : f.args()) {
			if (!IsNative(argument.getType()) || argument.use_empty()) continue;
			if (argument.hasStructRetAttr() || argument.hasByValAttr() || argument.hasInAllocaAttr() || argument.hasPreallocatedAttr()) continue;
			CallInst * taken = b.CreateCall(Param(), { &argument });
			argument.replaceAllUsesWith(taken);
			taken->setArgOperand(0, &argument);
		}
	}

	Value * Raw(IRBuilder<> & b, Value * p32) { return b.CreatePtrToInt(p32, I32); }
	Value * ToNative(IRBuilder<> & b, Value * p32) { return b.CreateCall(Decode(), { Raw(b, p32) }); }
	Value * ToP32(IRBuilder<> & b, Value * native, Type * type) { return b.CreateIntToPtr(b.CreateCall(Encode(), { native }), type); }

	// --- static data ---

	// The global a constant address points into, or null: a global, or a constant expression on one.
	static bool PointsAtGlobal(Constant * constant) {
		if (isa<GlobalValue>(constant)) return true;
		if (auto * expression = dyn_cast<ConstantExpr>(constant)) {
			for (Use & operand : expression->operands()) {
				if (PointsAtGlobal(cast<Constant>(operand))) return true;
			}
		}
		return false;
	}

	// A 32-bit constant that holds a global's address: the native address it holds, or null when it holds none.
	Constant * AddressIn(Constant * constant) {
		auto * expression = dyn_cast<ConstantExpr>(constant);
		if (!expression || !PointsAtGlobal(expression)) return nullptr;
		Constant * inner = cast<Constant>(expression->getOperand(0));
		switch (expression->getOpcode()) {
		case Instruction::AddrSpaceCast:
			if (IsP32(expression->getType()) && IsNative(inner->getType())) return inner;
			break;
		case Instruction::PtrToInt:
			if (IsNative(inner->getType())) return inner;
			if (IsP32(inner->getType())) return AddressIn(inner);
			break;
		case Instruction::IntToPtr:
		case Instruction::Trunc:
		case Instruction::BitCast:
			return AddressIn(inner);
		case Instruction::Sub:
			// the distance between two globals, which is the same wherever the program is loaded: the type
			// information's offsets from the image's start
			if (PointsAtGlobal(inner) && PointsAtGlobal(cast<Constant>(expression->getOperand(1)))) return nullptr;
			break;
		}
		Fail("a constant with a global's address that is not understood", constant);
		return nullptr;
	}

	// The initializer with its 32-bit addresses of globals zeroed and recorded; `place` is the constant address of
	// the part looked at.
	Constant * Strip(Constant * constant, Constant * place) {
		Type * type = constant->getType();
		if (isa<ConstantAggregateZero>(constant) || isa<ConstantData>(constant) && !isa<ConstantDataSequential>(constant)) return constant;
		if (auto * array = dyn_cast<ConstantArray>(constant)) {
			Type * element = array->getType()->getElementType();
			SmallVector<Constant *, 16> parts;
			bool changed = false;
			for (unsigned i = 0; i < array->getNumOperands(); i++) {
				Constant * at = ConstantExpr::getGetElementPtr(Type::getInt8Ty(C), place, ConstantInt::get(I64, DL.getTypeAllocSize(element) * i));
				parts.push_back(Strip(array->getOperand(i), at));
				changed |= parts.back() != array->getOperand(i);
			}
			return changed ? ConstantArray::get(array->getType(), parts) : constant;
		}
		if (auto * structure = dyn_cast<ConstantStruct>(constant)) {
			const StructLayout * layout = DL.getStructLayout(structure->getType());
			SmallVector<Constant *, 16> parts;
			bool changed = false;
			for (unsigned i = 0; i < structure->getNumOperands(); i++) {
				Constant * at = ConstantExpr::getGetElementPtr(Type::getInt8Ty(C), place, ConstantInt::get(I64, layout->getElementOffset(i)));
				parts.push_back(Strip(structure->getOperand(i), at));
				changed |= parts.back() != structure->getOperand(i);
			}
			return changed ? ConstantStruct::get(structure->getType(), parts) : constant;
		}
		if (isa<ConstantExpr>(constant) && (IsP32(type) || type->isIntegerTy() && type->getIntegerBitWidth() <= 32)) {
			if (!PointsAtGlobal(constant)) return constant;
			if (type->isIntegerTy() && type->getIntegerBitWidth() != 32) {
				Fail("a global's address in fewer than 32 bits of static data", constant);
				return constant;
			}
			if (Constant * address = AddressIn(constant)) {
				fixups.push_back({ place, address });
				return Constant::getNullValue(type);
			}
		}
		return constant;
	}

	void Globals() {
		for (GlobalVariable & global : M.globals()) {
			if (!global.hasInitializer() || global.getName().starts_with("llvm.")) continue;
			size_t before = fixups.size();
			Constant * stripped = Strip(global.getInitializer(), &global);
			if (fixups.size() == before) continue;
			global.setInitializer(stripped);
			global.setConstant(false);   // filled in when the program starts
			// a table is one object to the host's records: it is not merged with an equal one or folded away
			global.setUnnamedAddr(GlobalValue::UnnamedAddr::None);
		}
		if (fixups.empty()) return;
		StructType * record = StructType::get(Ptr, Ptr);
		SmallVector<Constant *, 16> records;
		for (auto & [place, address] : fixups) records.push_back(ConstantStruct::get(record, { place, address }));
		ArrayType * type = ArrayType::get(record, records.size());
		auto * table = new GlobalVariable(M, type, true, GlobalValue::PrivateLinkage, ConstantArray::get(type, records), "p32.fixups");
		Triple triple(M.getTargetTriple());
		// One section of every unit's records, between two marks the host finds it by (host/p32.cpp): COFF sorts the
		// sections of one name by what follows the $, ELF and Mach-O linkers give a section's bounds by its name.
		table->setSection(triple.isOSBinFormatCOFF() ? ".p32fx$M" : triple.isOSBinFormatMachO() ? "__DATA,__p32fix" : "p32fix");
		table->setAlignment(Align(8));
		appendToUsed(M, { table });
	}

	// --- code ---

	// The constant expressions an instruction uses, as instructions of their own in front of it, so that the
	// rewrites below see every conversion as one.
	void Expand(Function & f) {
		SmallVector<Instruction *, 64> work;
		for (BasicBlock & block : f) {
			for (Instruction & i : block) work.push_back(&i);
		}
		while (!work.empty()) {
			Instruction * i = work.pop_back_val();
			for (unsigned n = 0; n < i->getNumOperands(); n++) {
				auto * expression = dyn_cast<ConstantExpr>(i->getOperand(n));
				if (!expression || !Mentions(expression)) continue;
				Instruction * made = expression->getAsInstruction();
				if (auto * phi = dyn_cast<PHINode>(i)) {
					made->insertBefore(phi->getIncomingBlock(n)->getTerminator()->getIterator());
				} else {
					made->insertBefore(i->getIterator());
				}
				i->setOperand(n, made);
				work.push_back(made);
			}
		}
	}

	// Whether a constant expression has a conversion this pass rewrites somewhere in it.
	static bool Mentions(ConstantExpr * expression) {
		switch (expression->getOpcode()) {
		case Instruction::AddrSpaceCast:
		case Instruction::PtrToInt:
		case Instruction::IntToPtr:
			return true;
		}
		if (IsP32(expression->getType())) return true;
		for (Use & operand : expression->operands()) {
			if (IsP32(operand->getType())) return true;
			if (auto * inner = dyn_cast<ConstantExpr>(operand)) {
				if (Mentions(inner)) return true;
			}
		}
		return false;
	}

	void Code(Function & f) {
		Expand(f);
		SmallVector<Instruction *, 64> all;
		for (BasicBlock & block : f) {
			for (Instruction & i : block) all.push_back(&i);
		}
		SmallVector<Instruction *, 16> dead;
		for (Instruction * i : all) {
			IRBuilder<> b(i);
			if (auto * cast = dyn_cast<AddrSpaceCastInst>(i)) {
				Value * from = cast->getOperand(0);
				Value * to = nullptr;
				if (IsP32(from->getType()) && IsNative(cast->getType())) to = ToNative(b, from);
				else if (IsNative(from->getType()) && IsP32(cast->getType())) to = ToP32(b, from, cast->getType());
				else if (IsP32(from->getType()) && IsP32(cast->getType())) to = b.CreateIntToPtr(Raw(b, from), cast->getType());
				else continue;
				cast->replaceAllUsesWith(to);
				dead.push_back(cast);
			} else if (auto * cast = dyn_cast<PtrToIntInst>(i)) {
				Value * from = cast->getOperand(0);
				unsigned bits = cast->getType()->getIntegerBitWidth();
				Value * to = nullptr;
				if (IsNative(from->getType()) && bits <= 32) {
					to = b.CreateZExtOrTrunc(b.CreateCall(Encode(), { from }), cast->getType());
				} else if (IsP32(from->getType()) && bits > 32) {
					to = b.CreateZExtOrTrunc(b.CreatePtrToInt(ToNative(b, from), I64), cast->getType());   // (size_t)member: the address
				} else {
					continue;
				}
				cast->replaceAllUsesWith(to);
				dead.push_back(cast);
			} else if (auto * cast = dyn_cast<IntToPtrInst>(i)) {
				Value * from = cast->getOperand(0);
				unsigned bits = from->getType()->getIntegerBitWidth();
				Value * to = nullptr;
				if (IsNative(cast->getType())) {
					Value * narrow = bits <= 32 ? from : nullptr;
					if (!narrow) {
						// (T *)(size_t)dword: the 32 bits widened in the same expression
						if (auto * widened = dyn_cast<CastInst>(from)) {
							if ((isa<ZExtInst>(widened) || isa<SExtInst>(widened)) && widened->getOperand(0)->getType()->getIntegerBitWidth() == 32) {
								narrow = widened->getOperand(0);
							}
						}
					}
					if (!narrow) {
						// A 64-bit integer made a pointer. It may be 32 bits the game kept, widened somewhere
						// this program does not see (a variable, an argument): the host looks at the number
						// when the program runs, and reports one that is an offset and no address (p32_wide)
						if (bits != 64 || isa<Constant>(from)) continue;
						if (game) {
							// in the game a number from 64 KB to 4 GB is 32 bits of a pointer wherever it is made a pointer:
							// `(BYTE *)(count * sizeof(T) + (UINT)p)` adds in 64 bits
							to = b.CreateCall(Param(), { b.CreateIntToPtr(from, Ptr) });
						} else {
							FunctionCallee wide = M.getOrInsertFunction("p32_wide", FunctionType::get(Ptr, { I64 }, false));
							to = b.CreateCall(wide, { from });
						}
						cast->replaceAllUsesWith(to);
						dead.push_back(cast);
						continue;
					}
					to = b.CreateCall(Decode(), { b.CreateZExtOrTrunc(narrow, I32) });
				} else if (IsP32(cast->getType()) && bits > 32) {
					to = ToP32(b, b.CreateIntToPtr(from, Ptr), cast->getType());   // an address in 64 bits, into a 32-bit pointer
				} else {
					continue;
				}
				cast->replaceAllUsesWith(to);
				dead.push_back(cast);
			} else if (auto * trunc = dyn_cast<TruncInst>(i)) {
				// (DWORD)(size_t)pointer: the address narrowed in the same expression
				auto * address = dyn_cast<PtrToIntInst>(trunc->getOperand(0));
				if (!address || !IsNative(address->getOperand(0)->getType()) || trunc->getType()->getIntegerBitWidth() > 32) continue;
				Value * to = b.CreateZExtOrTrunc(b.CreateCall(Encode(), { address->getOperand(0) }), trunc->getType());
				trunc->replaceAllUsesWith(to);
				dead.push_back(trunc);
			} else if (auto * load = dyn_cast<LoadInst>(i)) {
				if (IsP32(load->getPointerOperandType())) load->setOperand(load->getPointerOperandIndex(), ToNative(b, load->getPointerOperand()));
			} else if (auto * store = dyn_cast<StoreInst>(i)) {
				if (IsP32(store->getPointerOperandType())) store->setOperand(store->getPointerOperandIndex(), ToNative(b, store->getPointerOperand()));
			} else if (auto * exchange = dyn_cast<AtomicCmpXchgInst>(i)) {
				if (IsP32(exchange->getPointerOperand()->getType())) exchange->setOperand(exchange->getPointerOperandIndex(), ToNative(b, exchange->getPointerOperand()));
			} else if (auto * atomic = dyn_cast<AtomicRMWInst>(i)) {
				if (IsP32(atomic->getPointerOperand()->getType())) atomic->setOperand(atomic->getPointerOperandIndex(), ToNative(b, atomic->getPointerOperand()));
			} else if (auto * element = dyn_cast<GetElementPtrInst>(i)) {
				// arithmetic on the offset: no promise that it stays inside an object the optimizer knows of
				if (IsP32(element->getPointerOperandType())) element->setNoWrapFlags(GEPNoWrapFlags::none());
				// The game's index of 32 bits is widened with its sign, whatever its type: the Xbox adds it to the
				// pointer in 32 bits, where 0xFFFFFFFF is the element before (CActMan::GetAction of no action, -1, whose
				// enumeration is unsigned to the compilers that are not Microsoft's).
				if (game) {
					for (unsigned n = 1; n < element->getNumOperands(); n++) {
						auto * widened = dyn_cast<ZExtInst>(element->getOperand(n));
						if (!widened || widened->getOperand(0)->getType() != I32) continue;
						element->setOperand(n, b.CreateSExt(widened->getOperand(0), widened->getType()));
						element->setNoWrapFlags(GEPNoWrapFlags::none());
					}
				}
			} else if (auto * memory = dyn_cast<MemTransferInst>(i)) {
				if (!IsP32(memory->getRawDest()->getType()) && !IsP32(memory->getRawSource()->getType())) continue;
				Value * to = IsP32(memory->getRawDest()->getType()) ? ToNative(b, memory->getRawDest()) : memory->getRawDest();
				Value * from = IsP32(memory->getRawSource()->getType()) ? ToNative(b, memory->getRawSource()) : memory->getRawSource();
				if (isa<MemMoveInst>(memory)) {
					b.CreateMemMove(to, memory->getDestAlign(), from, memory->getSourceAlign(), memory->getLength(), memory->isVolatile());
				} else {
					b.CreateMemCpy(to, memory->getDestAlign(), from, memory->getSourceAlign(), memory->getLength(), memory->isVolatile());
				}
				dead.push_back(memory);
			} else if (auto * set = dyn_cast<MemSetInst>(i)) {
				if (!IsP32(set->getRawDest()->getType())) continue;
				b.CreateMemSet(ToNative(b, set->getRawDest()), set->getValue(), set->getLength(), set->getDestAlign(), set->isVolatile());
				dead.push_back(set);
			} else if (auto * call = dyn_cast<CallBase>(i)) {
				if (IsP32(call->getCalledOperand()->getType())) call->setCalledOperand(ToNative(b, call->getCalledOperand()));
				if (isa<IntrinsicInst>(call)) {
					for (Use & argument : call->args()) {
						if (IsP32(argument->getType())) Fail("an intrinsic with a 32-bit pointer", call);
					}
					continue;
				}
				// the variable arguments: a 32-bit pointer there is read by the callee as a native one
				unsigned fixed = call->getFunctionType()->getNumParams();
				if (call->getFunctionType()->isVarArg()) {
					for (unsigned n = fixed; n < call->arg_size(); n++) {
						if (IsP32(call->getArgOperand(n)->getType())) call->setArgOperand(n, ToNative(b, call->getArgOperand(n)));
					}
				}
				// A C function another unit defines with other types than this call passes (defs): a pointer
				// where this unit declares a 32-bit number, or the reverse. The call passes what the definition
				// takes, converted.
				auto * direct = dyn_cast<CallInst>(call);
				auto * callee = direct ? dyn_cast<Function>(direct->getCalledOperand()) : nullptr;
				auto found = callee ? defs.find(callee->getName().str()) : defs.end();
				if (found == defs.end()) continue;
				const std::vector<std::string> & kinds = found->second;
				FunctionType * type = direct->getFunctionType();
				SmallVector<Value *, 8> arguments;
				SmallVector<Type *, 8> types;
				bool changed = false;
				for (unsigned n = 0; n < direct->arg_size(); n++) {
					Value * argument = direct->getArgOperand(n);
					Type * has = argument->getType();
					StringRef want = n + 1 < kinds.size() ? StringRef(kinds[n + 1]) : StringRef();
					Value * passed = argument;
					if (want == "p" && has == I32) passed = b.CreateCall(Decode(), { argument });
					else if (want == "p" && IsP32(has)) passed = ToNative(b, argument);
					else if (want == "i32" && IsNative(has)) passed = b.CreateCall(Encode(), { argument });
					else if (want == "i32" && IsP32(has)) passed = Raw(b, argument);
					changed |= passed != argument;
					arguments.push_back(passed);
					if (n < type->getNumParams()) types.push_back(passed->getType());
				}
				Type * result = type->getReturnType();
				if (kinds[0] == "p" && result == I32) result = Ptr;
				else if (kinds[0] == "i32" && IsNative(result)) result = I32;
				changed |= result != type->getReturnType();
				if (!changed) continue;
				CallInst * conformed = b.CreateCall(FunctionType::get(result, types, type->isVarArg()), callee, arguments);
				conformed->setCallingConv(direct->getCallingConv());
				Value * given = conformed;
				if (result != type->getReturnType()) {
					given = result == Ptr ? (Value *)b.CreateCall(Encode(), { conformed }) : (Value *)b.CreateCall(Decode(), { conformed });
				}
				direct->replaceAllUsesWith(given);
				dead.push_back(direct);
			}
		}
		for (Instruction * i : dead) i->eraseFromParent();
	}

	// On the systems other than Windows the game's static constructors are the host's to call: they run on a stack
	// in the arena like the rest of the game's code, after the host has set the bases (host/posix/memory.cpp). The
	// unit's list of them goes to the section p32init, in place of the list the system's start code calls.
	void Constructors() {
		Triple triple(M.getTargetTriple());
		GlobalVariable * list = M.getNamedGlobal("llvm.global_ctors");
		if (!game || triple.isOSBinFormatCOFF() || !list) return;
		SmallVector<Constant *, 8> functions;
		if (auto * array = dyn_cast<ConstantArray>(list->getInitializer())) {
			for (Use & entry : array->operands()) functions.push_back(cast<Constant>(cast<ConstantStruct>(entry)->getOperand(1)));
		}
		list->eraseFromParent();
		if (functions.empty()) return;
		ArrayType * type = ArrayType::get(Ptr, functions.size());
		auto * table = new GlobalVariable(M, type, true, GlobalValue::PrivateLinkage, ConstantArray::get(type, functions), "p32.constructors");
		table->setSection(triple.isOSBinFormatMachO() ? "__DATA,__p32init" : "p32init");
		table->setAlignment(Align(8));
		appendToUsed(M, { table });
	}

	bool Run() {
		Globals();
		Constructors();
		SmallVector<Function *, 64> functions;
		for (Function & f : M) {
			if (!f.isDeclaration()) functions.push_back(&f);
		}
		for (Function * f : functions) {
			Code(*f);
			if (game) Parameters(*f);
		}
		return !failed;
	}
};

}  // namespace

int main(int argc, char ** argv) {
	bool listing = argc == 4 && StringRef(argv[1]) == "sig";
	if (argc != 3 && argc != 4) {
		errs() << "usage: p32pass IN.ll OUT.bc [DEFS], or p32pass sig IN.ll OUT.sig\n";
		return 2;
	}
	if (listing) argv++;
	LLVMContext context;
	SMDiagnostic error;
	std::unique_ptr<Module> module = parseIRFile(argv[1], error, context);
	if (!module) {
		error.print("p32pass", errs());
		return 1;
	}
	// The types of the functions with C names, defined here or called from here, for build.py to compare between
	// the units: a C name says nothing of the parameters, and a pointer one unit passes as a 32-bit number is one
	// the callee reads eight bytes of.
	if (listing) {
		std::error_code failure;
		raw_fd_ostream list(argv[2], failure, sys::fs::OF_None);
		std::map<std::string, bool> seen;
		auto line = [&](const char * kind, StringRef name, FunctionType * type) {
			std::string text;
			raw_string_ostream stream(text);
			stream << kind << name << " ";
			type->print(stream);
			if (!seen[text]) list << text << "\n";
			seen[text] = true;
		};
		for (Function & f : *module) {
			if (f.getName().starts_with("?") || f.getName().starts_with("_Z") || f.isIntrinsic()) continue;
			if (!f.isDeclaration()) line("def ", f.getName(), f.getFunctionType());
			// a call's own type: what it passes, whatever the declaration in sight says (none, for `f()` in C)
			for (User * user : f.users()) {
				auto * call = dyn_cast<CallBase>(user);
				if (call && call->getCalledOperand() == &f) line("use ", f.getName(), call->getFunctionType());
			}
		}
		return 0;
	}
	Pass pass(*module);
	if (argc == 4) {
		pass.game = true;
		auto file = MemoryBuffer::getFile(argv[3]);
		if (!file) {
			errs() << "p32pass: " << argv[3] << " is not read\n";
			return 1;
		}
		SmallVector<StringRef, 64> lines;
		(*file)->getBuffer().split(lines, '\n', -1, false);
		for (StringRef text : lines) {
			SmallVector<StringRef, 12> words;
			text.trim().split(words, ' ', -1, false);
			if (words.size() < 2) continue;
			std::vector<std::string> & kinds = pass.defs[words[0].str()];
			for (size_t i = 1; i < words.size(); i++) kinds.push_back(words[i].str());
		}
	}
	if (!pass.Run()) return 1;
	if (verifyModule(*module, &errs())) {
		errs() << "p32pass: " << argv[1] << " is not valid after the rewrite\n";
		return 1;
	}
	std::error_code failure;
	raw_fd_ostream out(argv[2], failure, sys::fs::OF_None);
	if (failure) {
		errs() << "p32pass: " << argv[2] << ": " << failure.message() << "\n";
		return 1;
	}
	WriteBitcodeToFile(*module, out);
	return 0;
}

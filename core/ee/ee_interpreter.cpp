#include "core/ee/ee_interpreter.h"
#include <sstream>
#include <climits>
#include <cstdint>

namespace retrops2::ee {

EEInterpreter::EEInterpreter(retrops2::memory::Memory& mem) : mem_(mem) {}

void EEInterpreter::reset(uint32_t pc) {
    regs_ = EERegisters{};
    regs_.pc = pc;
    // Minimal COP0 defaults (very rough, not full PS2 accuracy)
    regs_.cop0[15] = 0x00002E20; // PRId (placeholder)
    regs_.cop0[12] = 0x70400004; // Status (placeholder: ERL-like bits cleared-ish; just non-zero)
}

void EEInterpreter::setReg(uint32_t idx, uint32_t value) {
    if (idx == 0) return; // $zero
    regs_.gpr[idx & 31] = value;
}
uint32_t EEInterpreter::getReg(uint32_t idx) const {
    return regs_.gpr[idx & 31];
}

static inline int32_t sign16(uint32_t v) { return static_cast<int32_t>(static_cast<int16_t>(v & 0xFFFF)); }

StepResult EEInterpreter::step() {
    StepResult r;
    const uint32_t pc = regs_.pc;
    const uint32_t instr = mem_.read32(pc);
    uint32_t branchTarget = 0;
    bool didBranch = false;

    auto execOne = [&](uint32_t instr2, uint32_t pc2, bool allowBranch) -> bool {
        const uint32_t op2 = (instr2 >> 26) & 0x3F;
        const uint32_t rs2 = (instr2 >> 21) & 0x1F;
        const uint32_t rt2 = (instr2 >> 16) & 0x1F;
        const uint32_t rd2 = (instr2 >> 11) & 0x1F;
        const uint32_t sh2 = (instr2 >> 6) & 0x1F;
        const uint32_t fn2 = instr2 & 0x3F;
        const uint32_t imm2 = instr2 & 0xFFFF;
        const uint32_t uimm2 = imm2;
        const int32_t simm2 = sign16(imm2);
        auto takeBranch = [&](uint32_t target) -> bool {
            if (!allowBranch) { r.ok=false; r.error="Branch/jump in delay slot not supported (simplified)."; return false; }
            didBranch = true; branchTarget = target; r.branched = true; return true;
        };
        auto noTakeBranch = [&]() -> bool {
            if (!allowBranch) { r.ok=false; r.error="Branch/jump in delay slot not supported (simplified)."; return false; }
            // MIPS delay slot executes even when conditional branch is not taken.
            didBranch = true; branchTarget = pc2 + 8; r.branched = false; return true;
        };
        if (instr2 == 0) return true; // NOP
        if (op2 == 0x00) {
            switch (fn2) {
                case 0x00: setReg(rd2, getReg(rt2) << sh2); return true; // SLL
                case 0x02: setReg(rd2, getReg(rt2) >> sh2); return true; // SRL
                case 0x03: setReg(rd2, static_cast<uint32_t>(static_cast<int32_t>(getReg(rt2)) >> sh2)); return true; // SRA
                case 0x04: setReg(rd2, getReg(rt2) << (getReg(rs2) & 31)); return true; // SLLV
                case 0x06: setReg(rd2, getReg(rt2) >> (getReg(rs2) & 31)); return true; // SRLV
                case 0x07: setReg(rd2, static_cast<uint32_t>(static_cast<int32_t>(getReg(rt2)) >> (getReg(rs2) & 31))); return true; // SRAV
                case 0x08: return takeBranch(getReg(rs2)); // JR
                case 0x09: setReg(rd2 == 0 ? 31 : rd2, pc2 + 8); return takeBranch(getReg(rs2)); // JALR
                case 0x0C: // SYSCALL
                    regs_.cop0[14] = pc2; // EPC (simplified)
                    regs_.cop0[13] = (regs_.cop0[13] & ~0x7Cu) | (8u << 2); // Cause.ExcCode=SYSCALL
                    r.ok=false; r.error="SYSCALL encountered (not implemented, EPC/Cause recorded)."; return false;
                case 0x0D: // BREAK
                    regs_.cop0[14] = pc2;
                    regs_.cop0[13] = (regs_.cop0[13] & ~0x7Cu) | (9u << 2); // Cause.ExcCode=BREAK
                    r.ok=false; r.error="BREAK encountered (not implemented, EPC/Cause recorded)."; return false;
                case 0x10: setReg(rd2, regs_.hi); return true; // MFHI
                case 0x11: regs_.hi = getReg(rs2); return true; // MTHI
                case 0x12: setReg(rd2, regs_.lo); return true; // MFLO
                case 0x13: regs_.lo = getReg(rs2); return true; // MTLO
                case 0x18: { int64_t p=(int64_t)(int32_t)getReg(rs2)*(int64_t)(int32_t)getReg(rt2); regs_.lo=(uint32_t)p; regs_.hi=(uint32_t)((uint64_t)p>>32); return true; } // MULT
                case 0x19: { uint64_t p=(uint64_t)getReg(rs2)*(uint64_t)getReg(rt2); regs_.lo=(uint32_t)p; regs_.hi=(uint32_t)(p>>32); return true; } // MULTU
                case 0x1A: { int32_t a=(int32_t)getReg(rs2), b=(int32_t)getReg(rt2); if(b==0){regs_.lo=(a<0)?1u:0xFFFFFFFFu; regs_.hi=(uint32_t)a;} else if(a==INT32_MIN && b==-1){regs_.lo=(uint32_t)a; regs_.hi=0;} else {regs_.lo=(uint32_t)(a/b); regs_.hi=(uint32_t)(a%b);} return true; } // DIV
                case 0x1B: { uint32_t d=getReg(rt2); if(d==0){regs_.lo=0xFFFFFFFFu; regs_.hi=getReg(rs2);} else {regs_.lo=getReg(rs2)/d; regs_.hi=getReg(rs2)%d;} return true; } // DIVU
                case 0x20: // ADD (no overflow trap in this simplified model)
                case 0x21: setReg(rd2, getReg(rs2)+getReg(rt2)); return true; // ADDU
                case 0x22: // SUB
                case 0x23: setReg(rd2, getReg(rs2)-getReg(rt2)); return true; // SUBU
                case 0x24: setReg(rd2, getReg(rs2)&getReg(rt2)); return true;
                case 0x25: setReg(rd2, getReg(rs2)|getReg(rt2)); return true;
                case 0x26: setReg(rd2, getReg(rs2)^getReg(rt2)); return true;
                case 0x27: setReg(rd2, ~(getReg(rs2)|getReg(rt2))); return true;
                case 0x2A: setReg(rd2, ((int32_t)getReg(rs2) < (int32_t)getReg(rt2))?1u:0u); return true;
                case 0x2B: setReg(rd2, (getReg(rs2) < getReg(rt2))?1u:0u); return true;
                default: { std::ostringstream oss; oss<<"Unimplemented SPECIAL funct=0x"<<std::hex<<fn2<<" at pc=0x"<<pc2; r.ok=false; r.error=oss.str(); return false; }
            }
        } else if (op2 == 0x10) { // COP0 minimal
            if (rs2 == 0x00) { // MFC0
                uint32_t rdSel = rd2; // rd field is COP0 reg; sel in funct low bits ignored for now
                setReg(rt2, regs_.cop0[rdSel & 31]);
                return true;
            }
            if (rs2 == 0x04) { // MTC0
                uint32_t rdSel = rd2;
                regs_.cop0[rdSel & 31] = getReg(rt2);
                return true;
            }
            if (rs2 == 0x10) { // CO functions (ERET/DI/EI etc.)
                const uint32_t fn = fn2;
                if (fn == 0x18) { // ERET (simplified)
                    // Return from exception: use EPC if set, else just continue.
                    uint32_t epc = regs_.cop0[14];
                    if (epc == 0) epc = pc2 + 4;
                    if (!allowBranch) { r.ok=false; r.error="ERET in delay slot not supported."; return false; }
                    didBranch = true; branchTarget = epc; r.branched = true;
                    return true;
                }
                if (instr2 == 0x42000038) { // DI (R5900)
                    regs_.cop0[12] &= ~0x10000u; // clear EIE bit (approx)
                    return true;
                }
                if (instr2 == 0x42000039) { // EI (R5900)
                    regs_.cop0[12] |= 0x10000u;
                    return true;
                }
                // TLB/other COP0 ops: stub as no-op for now
                return true;
            }
            // BC0 and others: stub no-op
            return true;
        } else if (op2 == 0x01) { // REGIMM
            const uint32_t target = pc2 + 4 + ((uint32_t)simm2 << 2);
            if (rt2 == 0x00) { if ((int32_t)getReg(rs2) < 0) return takeBranch(target); return noTakeBranch(); } // BLTZ
            if (rt2 == 0x01) { if ((int32_t)getReg(rs2) >= 0) return takeBranch(target); return noTakeBranch(); } // BGEZ
            if (rt2 == 0x10) { setReg(31, pc2 + 8); if ((int32_t)getReg(rs2) < 0) return takeBranch(target); return noTakeBranch(); } // BLTZAL
            if (rt2 == 0x11) { setReg(31, pc2 + 8); if ((int32_t)getReg(rs2) >= 0) return takeBranch(target); return noTakeBranch(); } // BGEZAL
            std::ostringstream oss; oss<<"Unimplemented REGIMM rt=0x"<<std::hex<<rt2<<" at pc=0x"<<pc2; r.ok=false; r.error=oss.str(); return false;
        } else {
            const uint32_t target = pc2 + 4 + ((uint32_t)simm2 << 2);
            switch (op2) {
                case 0x02: return takeBranch((pc2 & 0xF0000000u) | ((instr2 & 0x03FFFFFFu) << 2)); // J
                case 0x03: setReg(31, pc2 + 8); return takeBranch((pc2 & 0xF0000000u) | ((instr2 & 0x03FFFFFFu) << 2)); // JAL
                case 0x04: if (getReg(rs2)==getReg(rt2)) return takeBranch(target); return noTakeBranch(); // BEQ
                case 0x05: if (getReg(rs2)!=getReg(rt2)) return takeBranch(target); return noTakeBranch(); // BNE
                case 0x06: if ((int32_t)getReg(rs2)<=0) return takeBranch(target); return noTakeBranch(); // BLEZ
                case 0x07: if ((int32_t)getReg(rs2)>0) return takeBranch(target); return noTakeBranch(); // BGTZ
                case 0x08: case 0x09: setReg(rt2, (uint32_t)((int32_t)getReg(rs2)+simm2)); return true; // ADDI/ADDIU
                case 0x0A: setReg(rt2, ((int32_t)getReg(rs2) < simm2)?1u:0u); return true; // SLTI
                case 0x0B: setReg(rt2, (getReg(rs2) < (uint32_t)simm2)?1u:0u); return true; // SLTIU
                case 0x0C: setReg(rt2, getReg(rs2) & uimm2); return true; // ANDI
                case 0x0D: setReg(rt2, getReg(rs2) | uimm2); return true; // ORI
                case 0x0E: setReg(rt2, getReg(rs2) ^ uimm2); return true; // XORI
                case 0x0F: setReg(rt2, uimm2 << 16); return true; // LUI
                case 0x20: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); setReg(rt2,(uint32_t)(int32_t)(int8_t)mem_.read8(a)); return true; }
                case 0x21: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); setReg(rt2,(uint32_t)(int32_t)(int16_t)mem_.read16(a)); return true; }
                case 0x23: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); setReg(rt2, mem_.read32(a)); return true; }
                case 0x24: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); setReg(rt2, mem_.read8(a)); return true; }
                case 0x25: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); setReg(rt2, mem_.read16(a)); return true; }
                case 0x28: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); mem_.write8(a,(uint8_t)(getReg(rt2)&0xFF)); return true; }
                case 0x29: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); mem_.write16(a,(uint16_t)(getReg(rt2)&0xFFFF)); return true; }
                case 0x2B: { uint32_t a=(uint32_t)((int32_t)getReg(rs2)+simm2); mem_.write32(a,getReg(rt2)); return true; }
                default: { std::ostringstream oss; oss<<"Unimplemented opcode=0x"<<std::hex<<op2<<" instr=0x"<<instr2<<" at pc=0x"<<pc2; r.ok=false; r.error=oss.str(); return false; }
            }
        }
    };

    if (!execOne(instr, pc, true)) return r;

    if (didBranch) {
        // Execute delay slot (MIPS). Branches inside delay slot are not supported in this simplified model.
        const uint32_t delayPc = pc + 4;
        const uint32_t delayInstr = mem_.read32(delayPc);
        const uint32_t savedTarget = branchTarget;
        const bool taken = r.branched;
        didBranch = false; r.branched = false;
        if (!execOne(delayInstr, delayPc, false)) return r;
        if (didBranch) { r.ok=false; r.error="Branch in delay slot not supported (simplified)."; return r; }
        regs_.pc = savedTarget;
        r.branched = taken;
        regs_.cycles += 2; // branch + delay slot
        return r;
    }

    regs_.pc = pc + 4;
    regs_.cycles++;
    return r;
}

} // namespace retrops2::ee
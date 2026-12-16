#include "core/ee/ee_interpreter.h"
#include <sstream>

namespace retrops2::ee {

EEInterpreter::EEInterpreter(retrops2::memory::Memory& mem) : mem_(mem) {}

void EEInterpreter::reset(uint32_t pc) {
    regs_ = EERegisters{};
    regs_.pc = pc;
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
    const uint32_t instr = mem_.read32(regs_.pc);
    const uint32_t op = (instr >> 26) & 0x3F;
    const uint32_t rs = (instr >> 21) & 0x1F;
    const uint32_t rt = (instr >> 16) & 0x1F;
    const uint32_t rd = (instr >> 11) & 0x1F;
    const uint32_t shamt = (instr >> 6) & 0x1F;
    const uint32_t funct = instr & 0x3F;
    const uint32_t imm = instr & 0xFFFF;
    const uint32_t uimm = imm;
    const int32_t simm = sign16(imm);

    uint32_t nextPc = regs_.pc + 4;

    auto branchTo = [&](uint32_t target) { nextPc = target; r.branched = true; };

    if (instr == 0) {
        // NOP
    } else if (op == 0x00) {
        // SPECIAL
        switch (funct) {
            case 0x00: // SLL
                setReg(rd, getReg(rt) << shamt);
                break;
            case 0x02: // SRL
                setReg(rd, getReg(rt) >> shamt);
                break;
            case 0x03: // SRA
                setReg(rd, static_cast<uint32_t>(static_cast<int32_t>(getReg(rt)) >> shamt));
                break;
            case 0x08: // JR
                branchTo(getReg(rs));
                break;
            case 0x09: // JALR
                setReg(rd == 0 ? 31 : rd, regs_.pc + 8);
                branchTo(getReg(rs));
                break;
            case 0x10: // MFHI
                setReg(rd, regs_.hi);
                break;
            case 0x11: // MTHI
                regs_.hi = getReg(rs);
                break;
            case 0x12: // MFLO
                setReg(rd, regs_.lo);
                break;
            case 0x13: // MTLO
                regs_.lo = getReg(rs);
                break;
            case 0x19: { // MULTU
                uint64_t p = static_cast<uint64_t>(getReg(rs)) * static_cast<uint64_t>(getReg(rt));
                regs_.lo = static_cast<uint32_t>(p & 0xFFFFFFFFu);
                regs_.hi = static_cast<uint32_t>((p >> 32) & 0xFFFFFFFFu);
                break;
            }
            case 0x1B: { // DIVU
                uint32_t denom = getReg(rt);
                if (denom == 0) { regs_.lo = 0xFFFFFFFFu; regs_.hi = getReg(rs); }
                else { regs_.lo = getReg(rs) / denom; regs_.hi = getReg(rs) % denom; }
                break;
            }
            case 0x21: // ADDU
                setReg(rd, getReg(rs) + getReg(rt));
                break;
            case 0x23: // SUBU
                setReg(rd, getReg(rs) - getReg(rt));
                break;
            case 0x24: // AND
                setReg(rd, getReg(rs) & getReg(rt));
                break;
            case 0x25: // OR
                setReg(rd, getReg(rs) | getReg(rt));
                break;
            case 0x26: // XOR
                setReg(rd, getReg(rs) ^ getReg(rt));
                break;
            case 0x27: // NOR
                setReg(rd, ~(getReg(rs) | getReg(rt)));
                break;
            case 0x0C: // SYSCALL (stub: report, do not crash host)
                r.ok = false; r.error = "SYSCALL encountered (not implemented)."; return r;
            case 0x0D: // BREAK
                r.ok = false; r.error = "BREAK encountered (not implemented)."; return r;
            case 0x2A: // SLT
                setReg(rd, (static_cast<int32_t>(getReg(rs)) < static_cast<int32_t>(getReg(rt))) ? 1u : 0u);
                break;
            case 0x2B: // SLTU
                setReg(rd, (getReg(rs) < getReg(rt)) ? 1u : 0u);
                break;
            default: {
                std::ostringstream oss;
                oss << "Unimplemented SPECIAL funct=0x" << std::hex << funct << " at pc=0x" << regs_.pc;
                r.ok = false; r.error = oss.str();
                return r;
            }
        }
    } else if (op == 0x10) {
        // COP0 (minimal stub)
        // rs==0 MFC0, rs==4 MTC0. Full COP0 registers/exceptions not implemented.
        if (rs == 0x00) { // MFC0
            setReg(rt, 0); // stub value
        } else if (rs == 0x04) { // MTC0
            // ignore for now
        } else {
            std::ostringstream oss;
            oss << "Unimplemented COP0 rs=0x" << std::hex << rs << " at pc=0x" << regs_.pc;
            r.ok = false; r.error = oss.str();
            return r;
        }
    } else if (op == 0x01) {
        // REGIMM
        const uint32_t bfunct = rt;
        switch (bfunct) {
            case 0x00: // BLTZ
                if (static_cast<int32_t>(getReg(rs)) < 0) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            case 0x01: // BGEZ
                if (static_cast<int32_t>(getReg(rs)) >= 0) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            default: {
                std::ostringstream oss;
                oss << "Unimplemented REGIMM rt=0x" << std::hex << bfunct << " at pc=0x" << regs_.pc;
                r.ok = false; r.error = oss.str();
                return r;
            }
        }
    } else {
        switch (op) {
            case 0x02: { // J
                uint32_t target = (regs_.pc & 0xF0000000u) | ((instr & 0x03FFFFFFu) << 2);
                branchTo(target);
                break;
            }
            case 0x03: { // JAL
                setReg(31, regs_.pc + 8);
                uint32_t target = (regs_.pc & 0xF0000000u) | ((instr & 0x03FFFFFFu) << 2);
                branchTo(target);
                break;
            }
            case 0x04: // BEQ
                if (getReg(rs) == getReg(rt)) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            case 0x05: // BNE
                if (getReg(rs) != getReg(rt)) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            case 0x06: // BLEZ
                if (static_cast<int32_t>(getReg(rs)) <= 0) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            case 0x07: // BGTZ
                if (static_cast<int32_t>(getReg(rs)) > 0) branchTo(regs_.pc + 4 + (static_cast<uint32_t>(simm) << 2));
                break;
            case 0x08: // ADDI (same as ADDIU for this simplified no-trap foundation)
            case 0x09: // ADDIU
                setReg(rt, static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm));
                break;
            case 0x0A: // SLTI
                setReg(rt, (static_cast<int32_t>(getReg(rs)) < simm) ? 1u : 0u);
                break;
            case 0x0B: // SLTIU
                setReg(rt, (getReg(rs) < static_cast<uint32_t>(simm)) ? 1u : 0u);
                break;
            case 0x0C: // ANDI
                setReg(rt, getReg(rs) & uimm);
                break;
            case 0x0D: // ORI
                setReg(rt, getReg(rs) | uimm);
                break;
            case 0x0E: // XORI
                setReg(rt, getReg(rs) ^ uimm);
                break;
            case 0x0F: // LUI
                setReg(rt, uimm << 16);
                break;
            case 0x20: { // LB
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                int8_t v = static_cast<int8_t>(mem_.read8(addr));
                setReg(rt, static_cast<uint32_t>(static_cast<int32_t>(v)));
                break;
            }
            case 0x21: { // LH
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                int16_t v = static_cast<int16_t>(mem_.read16(addr));
                setReg(rt, static_cast<uint32_t>(static_cast<int32_t>(v)));
                break;
            }
            case 0x23: { // LW
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                setReg(rt, mem_.read32(addr));
                break;
            }
            case 0x24: { // LBU
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                setReg(rt, mem_.read8(addr));
                break;
            }
            case 0x25: { // LHU
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                setReg(rt, mem_.read16(addr));
                break;
            }
            case 0x28: { // SB
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                mem_.write8(addr, static_cast<uint8_t>(getReg(rt) & 0xFF));
                break;
            }
            case 0x29: { // SH
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                mem_.write16(addr, static_cast<uint16_t>(getReg(rt) & 0xFFFF));
                break;
            }
            case 0x2B: { // SW
                uint32_t addr = static_cast<uint32_t>(static_cast<int32_t>(getReg(rs)) + simm);
                mem_.write32(addr, getReg(rt));
                break;
            }
            default: {
                std::ostringstream oss;
                oss << "Unimplemented opcode=0x" << std::hex << op << " instr=0x" << instr << " at pc=0x" << regs_.pc;
                r.ok = false; r.error = oss.str();
                return r;
            }
        }
    }

    regs_.pc = nextPc;
    regs_.cycles++;
    return r;
}

} // namespace retrops2::ee
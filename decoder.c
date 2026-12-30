#include "decoder.h"

DecodedInst decode_instruction(uint32_t raw, int pc) {
    DecodedInst inst;
    inst.raw = raw;
    inst.pc = pc;
    inst.opcode = (Opcode)((raw >> 24) & 0xF);
    inst.dst = (int)((raw >> 20) & 0xF);
    inst.src0 = (int)((raw >> 16) & 0xF);
    inst.src1 = (int)((raw >> 12) & 0xF);
    inst.imm = (int)(raw & 0xFFF);
    return inst;
}
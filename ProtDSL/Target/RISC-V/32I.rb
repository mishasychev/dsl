require_relative "encoding"
require_relative "regfile"
require_relative "../../Generic/base"
require_relative "../../Generic/builder"

# RV32I Base Integer Instruction Set
module RV32I
    extend SimInfra
    
    # ==================== Integer Register-Register Operations ====================
    
    Instruction(:ADD, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:add, rd, rs1, rs2)
        asm { "add #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 + rs2 }
    }

    Instruction(:SUB, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:sub, rd, rs1, rs2)
        asm { "sub #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 - rs2 }
    }
    
    Instruction(:SLL, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:sll, rd, rs1, rs2)
        asm { "sll #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 << (rs2 & 0x1F) }
    }
    
    Instruction(:SLT, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:slt, rd, rs1, rs2)
        asm { "slt #{rd}, #{rs1}, #{rs2}" }
        code { 
            cond = rs1.lt(rs2)
            if_else(cond, 
                proc { rd[]= 1 },
                proc { rd[]= 0 }
            )
        }
    }
    
    Instruction(:SLTU, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:sltu, rd, rs1, rs2)
        asm { "sltu #{rd}, #{rs1}, #{rs2}" }
        code { 
            cond = rs1.ltu(rs2)
            if_else(cond,
                proc { rd[]= 1 },
                proc { rd[]= 0 }
            )
        }
    }
    
    Instruction(:XOR, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:xor, rd, rs1, rs2)
        asm { "xor #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 ^ rs2 }
    }
    
    Instruction(:SRL, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:srl, rd, rs1, rs2)
        asm { "srl #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 >> (rs2 & 0x1F) }
    }
    
    Instruction(:SRA, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:sra, rd, rs1, rs2)
        asm { "sra #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= sra(rs1, rs2 & 0x1F) }
    }
    
    Instruction(:OR, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:or, rd, rs1, rs2)
        asm { "or #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 | rs2 }
    }
    
    Instruction(:AND, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_r_alu(:and, rd, rs1, rs2)
        asm { "and #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rs1 & rs2 }
    }
    
    # ==================== Integer Register-Immediate Operations ====================
    
    Instruction(:ADDI, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:addi, rd, rs1, imm)
        asm { "addi #{rd}, #{rs1}, #{imm}" }
        code { rd[]= rs1 + imm.sext(12) }
    }
    
    Instruction(:SLTI, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:slti, rd, rs1, imm)
        asm { "slti #{rd}, #{rs1}, #{imm}" }
        code {
            cond = rs1.lt(imm.sext(12))
            if_else(cond,
                proc { rd[]= 1 },
                proc { rd[]= 0 }
            )
        }
    }
    
    Instruction(:SLTIU, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:sltiu, rd, rs1, imm)
        asm { "sltiu #{rd}, #{rs1}, #{imm}" }
        code {
            cond = rs1.ltu(imm.sext(12))
            if_else(cond,
                proc { rd[]= 1 },
                proc { rd[]= 0 }
            )
        }
    }
    
    Instruction(:XORI, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:xori, rd, rs1, imm)
        asm { "xori #{rd}, #{rs1}, #{imm}" }
        code { rd[]= rs1 ^ imm.sext(12) }
    }
    
    Instruction(:ORI, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:ori, rd, rs1, imm)
        asm { "ori #{rd}, #{rs1}, #{imm}" }
        code { rd[]= rs1 | imm.sext(12) }
    }
    
    Instruction(:ANDI, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i_alu(:andi, rd, rs1, imm)
        asm { "andi #{rd}, #{rs1}, #{imm}" }
        code { rd[]= rs1 & imm.sext(12) }
    }
    
    # Shift Immediate
    Instruction(:SLLI, XReg(:rd), XReg(:rs1), Shamt(:shamt)) {
        encoding *format_i_shift_alu(:slli, rd, rs1, shamt)
        asm { "slli #{rd}, #{rs1}, #{shamt}" }
        code { rd[]= rs1 << shamt }
    }
    
    Instruction(:SRLI, XReg(:rd), XReg(:rs1), Shamt(:shamt)) {
        encoding *format_i_shift_alu(:srli, rd, rs1, shamt)
        asm { "srli #{rd}, #{rs1}, #{shamt}" }
        code { rd[]= rs1 >> shamt }
    }
    
    Instruction(:SRAI, XReg(:rd), XReg(:rs1), Shamt(:shamt)) {
        encoding *format_i_shift_alu(:srai, rd, rs1, shamt)
        asm { "srai #{rd}, #{rs1}, #{shamt}" }
        code { rd[]= sra(rs1, shamt) }
    }
    
    # ==================== Load Instructions ====================
    
    Instruction(:LB, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_load(:lb, rd, rs1, imm)
        asm { "lb #{rd}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            rd[]= load(addr, 8).sext(8)
        }
    }
    
    Instruction(:LH, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_load(:lh, rd, rs1, imm)
        asm { "lh #{rd}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            rd[]= load(addr, 16).sext(16)
        }
    }
    
    Instruction(:LW, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_load(:lw, rd, rs1, imm)
        asm { "lw #{rd}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            rd[]= load(addr, 32)
        }
    }
    
    Instruction(:LBU, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_load(:lbu, rd, rs1, imm)
        asm { "lbu #{rd}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            rd[]= load(addr, 8).zext(8)
        }
    }
    
    Instruction(:LHU, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_load(:lhu, rd, rs1, imm)
        asm { "lhu #{rd}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            rd[]= load(addr, 16).zext(16)
        }
    }
    
    # ==================== Store Instructions ====================
    
    Instruction(:SB, XReg(:rs1), XReg(:rs2), Imm(:imm)) {
        encoding *format_store(:sb, rs1, rs2, imm)
        asm { "sb #{rs2}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            store(addr, rs2, 8)
        }
    }
    
    Instruction(:SH, XReg(:rs1), XReg(:rs2), Imm(:imm)) {
        encoding *format_store(:sh, rs1, rs2, imm)
        asm { "sh #{rs2}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            store(addr, rs2, 16)
        }
    }
    
    Instruction(:SW, XReg(:rs1), XReg(:rs2), Imm(:imm)) {
        encoding *format_store(:sw, rs1, rs2, imm)
        asm { "sw #{rs2}, #{imm}(#{rs1})" }
        code {
            addr = rs1 + imm.sext(12)
            store(addr, rs2, 32)
        }
    }
    
    # ==================== Branch Instructions ====================
    
    Instruction(:BEQ, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:beq, rs1, rs2, imm)
        asm { "beq #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.eq(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    Instruction(:BNE, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:bne, rs1, rs2, imm)
        asm { "bne #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.ne(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    Instruction(:BLT, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:blt, rs1, rs2, imm)
        asm { "blt #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.lt(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    Instruction(:BGE, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:bge, rs1, rs2, imm)
        asm { "bge #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.ge(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    Instruction(:BLTU, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:bltu, rs1, rs2, imm)
        asm { "bltu #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.ltu(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    Instruction(:BGEU, XReg(:rs1), XReg(:rs2), Imm(:imm, bits: 13)) {
        encoding *format_branch(:bgeu, rs1, rs2, imm)
        asm { "bgeu #{rs1}, #{rs2}, #{imm}" }
        code {
            cond = rs1.geu(rs2)
            target = get_pc + imm.sext(13)
            branch_if(cond, target)
        }
    }
    
    # ==================== Jump Instructions ====================
    
    Instruction(:JAL, XReg(:rd), Imm(:imm, bits: 21)) {
        encoding *format_j(SimInfra::OPCODES[:jal], rd, imm)
        asm { "jal #{rd}, #{imm}" }
        code {
            rd[]= get_pc + 4
            target = get_pc + imm.sext(21)
            set_pc(target)
        }
    }
    
    Instruction(:JALR, XReg(:rd), XReg(:rs1), Imm(:imm)) {
        encoding *format_i(SimInfra::OPCODES[:jalr], 0, rd, rs1, imm)
        asm { "jalr #{rd}, #{rs1}, #{imm}" }
        code {
            rd[]= get_pc + 4
            target = (rs1 + imm.sext(12)) & ~1
            set_pc(target)
        }
    }
    
    # ==================== Upper Immediate Instructions ====================
    
    Instruction(:LUI, XReg(:rd), Imm(:imm, bits: 20)) {
        encoding *format_u(SimInfra::OPCODES[:lui], rd, imm)
        asm { "lui #{rd}, #{imm}" }
        code { rd[]= imm << 12 }
    }
    
    Instruction(:AUIPC, XReg(:rd), Imm(:imm, bits: 20)) {
        encoding *format_u(SimInfra::OPCODES[:auipc], rd, imm)
        asm { "auipc #{rd}, #{imm}" }
        code { rd[]= get_pc + (imm << 12) }
    }
end

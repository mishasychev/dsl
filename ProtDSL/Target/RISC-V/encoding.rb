require_relative "../../Generic/base"

# RISC-V instruction encoding formats
# Reference: RISC-V Unprivileged ISA Specification

module SimInfra
    # Opcodes for RV32I/M
    OPCODES = {
        load:       0b0000011,
        store:      0b0100011,
        branch:     0b1100011,
        jalr:       0b1100111,
        jal:        0b1101111,
        op_imm:     0b0010011,
        op:         0b0110011,
        lui:        0b0110111,
        auipc:      0b0010111,
        system:     0b1110011,
        misc_mem:   0b0001111,
    }.freeze

    # R-type format: [funct7 | rs2 | rs1 | funct3 | rd | opcode]
    def format_r(opcode, funct3, funct7, rd, rs1, rs2)
        return :R, [
            field(:opcode, 6, 0, opcode),
            field(rd.name, 11, 7, :reg),
            field(:funct3, 14, 12, funct3),
            field(rs1.name, 19, 15, :reg),
            field(rs2.name, 24, 20, :reg),
            field(:funct7, 31, 25, funct7),
        ]
    end

    # I-type format: [imm[11:0] | rs1 | funct3 | rd | opcode]
    def format_i(opcode, funct3, rd, rs1, imm)
        return :I, [
            field(:opcode, 6, 0, opcode),
            field(rd.name, 11, 7, :reg),
            field(:funct3, 14, 12, funct3),
            field(rs1.name, 19, 15, :reg),
            field(imm.name, 31, 20, :imm12),
        ]
    end
    
    # I-type shift format: [funct7 | shamt | rs1 | funct3 | rd | opcode]
    def format_i_shift(opcode, funct3, funct7, rd, rs1, shamt)
        return :I_SHIFT, [
            field(:opcode, 6, 0, opcode),
            field(rd.name, 11, 7, :reg),
            field(:funct3, 14, 12, funct3),
            field(rs1.name, 19, 15, :reg),
            field(shamt.name, 24, 20, :shamt),
            field(:funct7, 31, 25, funct7),
        ]
    end

    # S-type format: [imm[11:5] | rs2 | rs1 | funct3 | imm[4:0] | opcode]
    def format_s(opcode, funct3, rs1, rs2, imm)
        return :S, [
            field(:opcode, 6, 0, opcode),
            immpart(imm.name, 11, 7, 4, 0),
            field(:funct3, 14, 12, funct3),
            field(rs1.name, 19, 15, :reg),
            field(rs2.name, 24, 20, :reg),
            immpart(imm.name, 31, 25, 11, 5),
        ]
    end

    # B-type format: [imm[12|10:5] | rs2 | rs1 | funct3 | imm[4:1|11] | opcode]
    def format_b(opcode, funct3, rs1, rs2, imm)
        return :B, [
            field(:opcode, 6, 0, opcode),
            immpart(imm.name, 7, 7, 11, 11),
            immpart(imm.name, 11, 8, 4, 1),
            field(:funct3, 14, 12, funct3),
            field(rs1.name, 19, 15, :reg),
            field(rs2.name, 24, 20, :reg),
            immpart(imm.name, 30, 25, 10, 5),
            immpart(imm.name, 31, 31, 12, 12),
        ]
    end

    # U-type format: [imm[31:12] | rd | opcode]
    def format_u(opcode, rd, imm)
        return :U, [
            field(:opcode, 6, 0, opcode),
            field(rd.name, 11, 7, :reg),
            field(imm.name, 31, 12, :imm20),
        ]
    end

    # J-type format: [imm[20|10:1|11|19:12] | rd | opcode]
    def format_j(opcode, rd, imm)
        return :J, [
            field(:opcode, 6, 0, opcode),
            field(rd.name, 11, 7, :reg),
            immpart(imm.name, 19, 12, 19, 12),
            immpart(imm.name, 20, 20, 11, 11),
            immpart(imm.name, 30, 21, 10, 1),
            immpart(imm.name, 31, 31, 20, 20),
        ]
    end

    # ==================== RV32I ALU R-type ====================
    def format_r_alu(name, rd, rs1, rs2)
        funct3, funct7 = {
            add:  [0b000, 0b0000000],
            sub:  [0b000, 0b0100000],
            sll:  [0b001, 0b0000000],
            slt:  [0b010, 0b0000000],
            sltu: [0b011, 0b0000000],
            xor:  [0b100, 0b0000000],
            srl:  [0b101, 0b0000000],
            sra:  [0b101, 0b0100000],
            or:   [0b110, 0b0000000],
            and:  [0b111, 0b0000000],
        }[name]
        format_r(OPCODES[:op], funct3, funct7, rd, rs1, rs2)
    end

    # ==================== RV32I ALU I-type ====================
    def format_i_alu(name, rd, rs1, imm)
        funct3 = {
            addi:  0b000,
            slti:  0b010,
            sltiu: 0b011,
            xori:  0b100,
            ori:   0b110,
            andi:  0b111,
        }[name]
        format_i(OPCODES[:op_imm], funct3, rd, rs1, imm)
    end
    
    # Shift immediate instructions
    def format_i_shift_alu(name, rd, rs1, shamt)
        funct3, funct7 = {
            slli: [0b001, 0b0000000],
            srli: [0b101, 0b0000000],
            srai: [0b101, 0b0100000],
        }[name]
        format_i_shift(OPCODES[:op_imm], funct3, funct7, rd, rs1, shamt)
    end

    # ==================== RV32I Load/Store ====================
    def format_load(name, rd, rs1, imm)
        funct3 = {
            lb:  0b000,
            lh:  0b001,
            lw:  0b010,
            lbu: 0b100,
            lhu: 0b101,
        }[name]
        format_i(OPCODES[:load], funct3, rd, rs1, imm)
    end
    
    def format_store(name, rs1, rs2, imm)
        funct3 = {
            sb: 0b000,
            sh: 0b001,
            sw: 0b010,
        }[name]
        format_s(OPCODES[:store], funct3, rs1, rs2, imm)
    end

    # ==================== RV32I Branch ====================
    def format_branch(name, rs1, rs2, imm)
        funct3 = {
            beq:  0b000,
            bne:  0b001,
            blt:  0b100,
            bge:  0b101,
            bltu: 0b110,
            bgeu: 0b111,
        }[name]
        format_b(OPCODES[:branch], funct3, rs1, rs2, imm)
    end

    # ==================== RV32M Extension ====================
    def format_m(name, rd, rs1, rs2)
        funct3 = {
            mul:    0b000,
            mulh:   0b001,
            mulhsu: 0b010,
            mulhu:  0b011,
            div:    0b100,
            divu:   0b101,
            rem:    0b110,
            remu:   0b111,
        }[name]
        format_r(OPCODES[:op], funct3, 0b0000001, rd, rs1, rs2)
    end
end

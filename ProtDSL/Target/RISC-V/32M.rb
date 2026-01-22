require_relative "encoding"
require_relative "regfile"
require_relative "../../Generic/base"
require_relative "../../Generic/builder"

# RV32M Standard Extension for Integer Multiplication and Division
module RV32M
    extend SimInfra
    
    # ==================== Multiplication Instructions ====================
    
    # MUL: Multiply, returns lower 32 bits
    Instruction(:MUL, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:mul, rd, rs1, rs2)
        asm { "mul #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= mul(rs1, rs2) }
    }
    
    # MULH: Multiply High (signed × signed), returns upper 32 bits
    Instruction(:MULH, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:mulh, rd, rs1, rs2)
        asm { "mulh #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= mulh(rs1, rs2) }
    }
    
    # MULHSU: Multiply High (signed × unsigned), returns upper 32 bits
    Instruction(:MULHSU, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:mulhsu, rd, rs1, rs2)
        asm { "mulhsu #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= mulhsu(rs1, rs2) }
    }
    
    # MULHU: Multiply High (unsigned × unsigned), returns upper 32 bits
    Instruction(:MULHU, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:mulhu, rd, rs1, rs2)
        asm { "mulhu #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= mulhu(rs1, rs2) }
    }
    
    # ==================== Division Instructions ====================
    
    # DIV: Signed integer division
    Instruction(:DIV, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:div, rd, rs1, rs2)
        asm { "div #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= div(rs1, rs2) }
    }
    
    # DIVU: Unsigned integer division
    Instruction(:DIVU, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:divu, rd, rs1, rs2)
        asm { "divu #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= divu(rs1, rs2) }
    }
    
    # REM: Signed remainder
    Instruction(:REM, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:rem, rd, rs1, rs2)
        asm { "rem #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= rem(rs1, rs2) }
    }
    
    # REMU: Unsigned remainder
    Instruction(:REMU, XReg(:rd), XReg(:rs1), XReg(:rs2)) {
        encoding *format_m(:remu, rd, rs1, rs2)
        asm { "remu #{rd}, #{rs1}, #{rs2}" }
        code { rd[]= remu(rs1, rs2) }
    }
end

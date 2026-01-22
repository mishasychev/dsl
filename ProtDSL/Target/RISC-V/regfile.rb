# RISC-V Register File and Immediate definitions

module SimInfra
    # X register (general purpose register)
    class XReg
        attr_reader :name
        def initialize(name)
            @name = name
        end
        def to_s; @name.to_s; end
    end
    
    # Immediate value operand
    class Imm
        attr_reader :name, :bits, :signed
        def initialize(name, bits: 12, signed: true)
            @name = name
            @bits = bits
            @signed = signed
        end
        def to_s; @name.to_s; end
    end
    
    # Shift amount (5-bit immediate for RV32)
    class Shamt
        attr_reader :name
        def initialize(name)
            @name = name
        end
        def to_s; @name.to_s; end
    end

    # Factory methods for DSL
    def XReg(name); XReg.new(name); end
    def Imm(name, bits: 12, signed: true); Imm.new(name, bits: bits, signed: signed); end
    def Shamt(name); Shamt.new(name); end
    
    # Register file configuration for RV32
    def define_xregs(xlen: 32)
        @@registers << RegFileInfo.new(
            :x,           # name
            32,           # count
            xlen,         # width
            0,            # zero register (x0)
            {             # ABI aliases
                zero: 0, ra: 1, sp: 2, gp: 3, tp: 4,
                t0: 5, t1: 6, t2: 7,
                s0: 8, fp: 8, s1: 9,
                a0: 10, a1: 11, a2: 12, a3: 13, a4: 14, a5: 15, a6: 16, a7: 17,
                s2: 18, s3: 19, s4: 20, s5: 21, s6: 22, s7: 23, s8: 24, s9: 25, s10: 26, s11: 27,
                t3: 28, t4: 29, t5: 30, t6: 31
            }
        )
    end
    
    # PC register
    def define_pc(width: 32)
        @@registers << RegFileInfo.new(:pc, 1, width, nil, nil)
    end
end

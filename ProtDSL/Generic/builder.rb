require_relative "scope"

module SimInfra
    def assert(condition, msg = nil); raise msg if !condition; end

    @@instructions = []

    InstructionInfo = Struct.new(
        :name,
        :fields,
        :format,
        :code,
        :args,
        :asm,
        :attrs
    )
    
    class InstructionInfoBuilder
        include SimInfra
        
        def initialize(name, *args)
            @info = InstructionInfo.new(name)
            @info.args = args
            @info.asm = nil
            @info.attrs = {}

            args.each do |arg|
                define_singleton_method(arg.name) { arg }
            end
        end
        
        def encoding(format, fields)
            @info.fields = fields
            @info.format = format
        end

        def asm(&block)
            @info.asm = instance_eval(&block)
        end
        
        def attr(key, value)
            @info.attrs[key] = value
        end

        attr_reader :info
    end

    def Instruction(name, *args, &block)
        bldr = InstructionInfoBuilder.new(name, *args)
        bldr.instance_eval(&block)
        @@instructions << bldr.info
        nil
    end
end

module SimInfra
    class InstructionInfoBuilder
        include SimInfra
        
        def code(&block)
            @info.code = scope = Scope.new(nil)

            @info.args.each do |arg|
                case arg
                when XReg
                    scope.add_var(arg.name, :i32)
                    if [:rs1, :rs2].include?(arg.name)
                        scope.stmt(:getreg, [arg.name, arg])
                    end
                when Imm
                    scope.add_var(arg.name, :imm)
                    scope.stmt(:decode_imm, [arg.name, arg], { bits: arg.bits, signed: arg.signed })
                when Shamt
                    scope.add_var(arg.name, :shamt)
                    scope.stmt(:decode_shamt, [arg.name, arg])
                end
            end

            scope.instance_eval(&block)

            dst_arg = @info.args.find { |a| a.is_a?(XReg) && a.name == :rd }
            if dst_arg
                scope.stmt(:setreg, [dst_arg, dst_arg.name])
            end
        end
    end
end

module SimInfra
    def self.target(name, &block)
        @@config = TargetConfig.new(name, 32, :little, [])
        @@registers = []
        @@memory_regions = []
        
        config_builder = TargetConfigBuilder.new
        config_builder.instance_eval(&block) if block_given?
        @@config = config_builder.build(name)
    end
    
    class TargetConfigBuilder
        def initialize
            @xlen = 32
            @endian = :little
            @extensions = []
        end
        
        def xlen(bits); @xlen = bits; end
        def endian(e); @endian = e; end
        def extension(name); @extensions << name; end
        
        def build(name)
            TargetConfig.new(name, @xlen, @endian, @extensions)
        end
    end
end

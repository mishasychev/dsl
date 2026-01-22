module SimInfra
    # @@instructions - array of instruction descriptions
    # @@memory_regions - memory layout
    # @@registers - register file definitions
    # @@config - target configuration

    def self.serialize(msg = nil)
        data = {
            instructions: @@instructions,
            registers: @@registers,
            memory: @@memory_regions,
            config: @@config
        }
        
        unless Object.const_defined?(:IRB)
            require 'yaml'
            yaml_data = {
                'config' => @@config&.to_h,
                'registers' => @@registers.map(&:to_h),
                'memory' => @@memory_regions.map(&:to_h),
                'instructions' => @@instructions.map(&:to_h)
            }
            File.open("IR.yaml", "w") { |f| f.write(YAML.dump(yaml_data)) }
        end
        
        data
    end

    def siminfra_reset_module_state
        @@instructions = []
        @@registers = []
        @@memory_regions = []
        @@config = nil
    end

    module GlobalCounter
        @@counter = -1
        def next_counter; @@counter += 1; end
        def reset_counter; @@counter = -1; end
    end

    Field = Struct.new(:name, :from, :to, :value)
    ImmFieldPart = Struct.new(:name, :from, :to, :hi, :lo)

    TargetConfig = Struct.new(:name, :xlen, :endian, :extensions)

    RegFileInfo = Struct.new(:name, :count, :width, :zero_reg, :aliases)

    MemRegion = Struct.new(:name, :base, :size, :permissions)

    def field(name, from, to, value = nil)
        Field.new(name, from, to, value).freeze
    end
    
    def immpart(name, from, to, hi, lo)
        ImmFieldPart.new(name, from, to, hi, lo).freeze
    end

    def assert(condition, msg = nil); raise msg if !condition; end

    @@instructions = []
    @@registers = []
    @@memory_regions = []
    @@config = nil

    def self.siminfra_reset_module_state
        @@instructions = []
        @@registers = []
        @@memory_regions = []
        @@config = nil
    end
end

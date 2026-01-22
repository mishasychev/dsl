#!/usr/bin/ruby

require_relative "Generic/base"
require_relative "Generic/builder"
require_relative "Generator/standalone_generator"

module IsaLoader
  def self.load_isa(name)
    case name.to_s.downcase
    when 'rv32i'
      load_rv32i
    when 'rv32im'
      load_rv32im
    else
      raise "Unknown ISA: #{name}. Available: rv32i, rv32im"
    end
  end

  def self.load_rv32i
    SimInfra.siminfra_reset_module_state
    
    SimInfra.target(:rv32i) do
      xlen 32
      endian :little
      extension :I
    end
    
    require_relative "Target/RISC-V/32I"
    
    SimInfra.serialize
  end

  def self.load_rv32im
    SimInfra.siminfra_reset_module_state
    
    SimInfra.target(:rv32im) do
      xlen 32
      endian :little
      extension :I
      extension :M
    end
    
    require_relative "Target/RISC-V/32I"
    require_relative "Target/RISC-V/32M"
    
    SimInfra.serialize
  end
end

def print_help
    puts <<~HELP
    ProtDSL - Emulator Generator from DSL Definitions
    ==================================================
    
    Usage:
        ruby main.rb <isa> [options]
    
    Available ISAs (defined in Target/ directory):
        rv32i    - RISC-V RV32I Base Integer (#{count_instructions('rv32i')} instructions)
        rv32im   - RISC-V RV32IM with M extension (#{count_instructions('rv32im')} instructions)
    HELP
end

def count_instructions(isa)
    begin
        data = IsaLoader.load_isa(isa)
        data[:instructions]&.length || 0
    rescue
        '?'
    end
end

if __FILE__ == $0
    isa_name = nil
    output_path = nil
    
    args = ARGV.dup
    while arg = args.shift
        case arg
        when '-h', '--help'
            print_help
            exit 0
        when '-o', '--output'
            output_path = args.shift
            unless output_path
                puts "Error: -o/--output requires a filename"
                exit 1
            end
        when /^[a-z0-9_]+$/i
            isa_name = arg.downcase
        else
            puts "Unknown option: #{arg}"
            puts "Use --help for usage information"
            exit 1
        end
    end
    
    if isa_name.nil?
        print_help
        exit 0
    end

    output_path ||= "#{isa_name}_emulator.hpp"
    
    puts "ProtDSL - Emulator Generator"
    puts "=" * 50
    puts ""
    puts "Loading ISA: #{isa_name}"
    
    begin
        data = IsaLoader.load_isa(isa_name)
        
        puts "  Config: XLEN=#{data[:config]&.xlen || 32}"
        puts "  Instructions loaded: #{data[:instructions]&.length || 0}"

        SimInfra::StandaloneGenerator.generate(
            data[:config],
            data[:registers],
            data[:instructions],
            output_path
        )
        
    rescue => e
        puts "Error: #{e.message}"
        puts e.backtrace.first(10).join("\n")
        exit 1
    end
end

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <algorithm>
#include <cctype>

#include "../rv32im_emulator.hpp"

using namespace sim::generated;

class RV32IAssembler {
public:
    std::vector<uint8_t> assemble(const std::string& source) {
        std::vector<uint8_t> binary;
        labels_.clear();
        
        // First pass: collect labels
        std::istringstream first_pass(source);
        std::string line;
        uint32_t addr = 0;
        while (std::getline(first_pass, line)) {
            line = trim(strip_comment(line));
            if (line.empty()) continue;
            
            if (line.back() == ':') {
                std::string label = line.substr(0, line.size() - 1);
                labels_[label] = addr;
            } else {
                addr += 4;
            }
        }
        
        // Second pass: assemble instructions
        std::istringstream second_pass(source);
        addr = 0;
        while (std::getline(second_pass, line)) {
            line = trim(strip_comment(line));
            if (line.empty() || line.back() == ':') continue;
            
            uint32_t instr = assemble_line(line, addr);
            binary.push_back(instr & 0xFF);
            binary.push_back((instr >> 8) & 0xFF);
            binary.push_back((instr >> 16) & 0xFF);
            binary.push_back((instr >> 24) & 0xFF);
            addr += 4;
        }
        
        return binary;
    }

private:
    std::unordered_map<std::string, uint32_t> labels_;
    
    // Register name to number mapping
    static int reg_num(const std::string& name) {
        static const std::unordered_map<std::string, int> regs = {
            {"x0", 0}, {"zero", 0},
            {"x1", 1}, {"ra", 1},
            {"x2", 2}, {"sp", 2},
            {"x3", 3}, {"gp", 3},
            {"x4", 4}, {"tp", 4},
            {"x5", 5}, {"t0", 5},
            {"x6", 6}, {"t1", 6},
            {"x7", 7}, {"t2", 7},
            {"x8", 8}, {"s0", 8}, {"fp", 8},
            {"x9", 9}, {"s1", 9},
            {"x10", 10}, {"a0", 10},
            {"x11", 11}, {"a1", 11},
            {"x12", 12}, {"a2", 12},
            {"x13", 13}, {"a3", 13},
            {"x14", 14}, {"a4", 14},
            {"x15", 15}, {"a5", 15},
            {"x16", 16}, {"a6", 16},
            {"x17", 17}, {"a7", 17},
            {"x18", 18}, {"s2", 18},
            {"x19", 19}, {"s3", 19},
            {"x20", 20}, {"s4", 20},
            {"x21", 21}, {"s5", 21},
            {"x22", 22}, {"s6", 22},
            {"x23", 23}, {"s7", 23},
            {"x24", 24}, {"s8", 24},
            {"x25", 25}, {"s9", 25},
            {"x26", 26}, {"s10", 26},
            {"x27", 27}, {"s11", 27},
            {"x28", 28}, {"t3", 28},
            {"x29", 29}, {"t4", 29},
            {"x30", 30}, {"t5", 30},
            {"x31", 31}, {"t6", 31},
        };
        auto it = regs.find(name);
        if (it == regs.end()) throw std::runtime_error("Unknown register: " + name);
        return it->second;
    }
    
    static std::string trim(const std::string& s) {
        size_t start = s.find_first_not_of(" \t\r\n");
        if (start == std::string::npos) return "";
        size_t end = s.find_last_not_of(" \t\r\n");
        return s.substr(start, end - start + 1);
    }
    
    static std::string strip_comment(const std::string& s) {
        size_t pos = s.find('#');
        if (pos != std::string::npos) return s.substr(0, pos);
        return s;
    }
    
    static std::string to_lower(std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), ::tolower);
        return s;
    }
    
    std::vector<std::string> tokenize(const std::string& line) {
        std::vector<std::string> tokens;
        std::string token;
        bool in_paren = false;
        bool in_char = false;
        
        for (size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            if (c == '\'' && !in_char) {
                // Start of character literal
                in_char = true;
                token += c;
            } else if (c == '\'' && in_char) {
                // End of character literal
                in_char = false;
                token += c;
            } else if (in_char) {
                // Inside character literal
                token += c;
            } else if (c == '(') {
                in_paren = true;
                if (!token.empty()) tokens.push_back(trim(token));
                token.clear();
            } else if (c == ')') {
                in_paren = false;
                if (!token.empty()) tokens.push_back(trim(token));
                token.clear();
            } else if ((c == ',' || c == ' ' || c == '\t') && !in_paren) {
                if (!token.empty()) tokens.push_back(trim(token));
                token.clear();
            } else {
                token += c;
            }
        }
        if (!token.empty()) tokens.push_back(trim(token));
        return tokens;
    }
    
    int32_t parse_imm(const std::string& s, uint32_t pc = 0) {
        if (labels_.count(s)) {
            return static_cast<int32_t>(labels_[s]) - static_cast<int32_t>(pc);
        }
        try {
            // Character literal: 'x'
            if (s.size() == 3 && s[0] == '\'' && s[2] == '\'') {
                return static_cast<int32_t>(s[1]);
            }
            // Escaped character: '\n', '\t', etc.
            if (s.size() == 4 && s[0] == '\'' && s[1] == '\\' && s[3] == '\'') {
                switch (s[2]) {
                    case 'n': return 10;
                    case 't': return 9;
                    case 'r': return 13;
                    case '0': return 0;
                    case '\\': return '\\';
                    case '\'': return '\'';
                    default: return static_cast<int32_t>(s[2]);
                }
            }
            if (s.substr(0, 2) == "0x" || s.substr(0, 2) == "0X") {
                return std::stoi(s, nullptr, 16);
            }
            if (s.substr(0, 2) == "0b" || s.substr(0, 2) == "0B") {
                return std::stoi(s.substr(2), nullptr, 2);
            }
            return std::stoi(s);
        } catch (...) {
            throw std::runtime_error("Cannot parse immediate or unknown label: '" + s + "'");
        }
    }
    
    // Encoding helpers
    static uint32_t encode_r(uint32_t opcode, int rd, int funct3, int rs1, int rs2, int funct7) {
        return (funct7 << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | opcode;
    }
    
    static uint32_t encode_i(uint32_t opcode, int rd, int funct3, int rs1, int32_t imm) {
        return ((imm & 0xFFF) << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) | opcode;
    }
    
    static uint32_t encode_s(uint32_t opcode, int funct3, int rs1, int rs2, int32_t imm) {
        return (((imm >> 5) & 0x7F) << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) | ((imm & 0x1F) << 7) | opcode;
    }
    
    static uint32_t encode_b(uint32_t opcode, int funct3, int rs1, int rs2, int32_t imm) {
        return (((imm >> 12) & 1) << 31) | (((imm >> 5) & 0x3F) << 25) | (rs2 << 20) | (rs1 << 15) |
               (funct3 << 12) | (((imm >> 1) & 0xF) << 8) | (((imm >> 11) & 1) << 7) | opcode;
    }
    
    static uint32_t encode_u(uint32_t opcode, int rd, int32_t imm) {
        return (imm << 12) | (rd << 7) | opcode;
    }
    
    static uint32_t encode_j(uint32_t opcode, int rd, int32_t imm) {
        return (((imm >> 20) & 1) << 31) | (((imm >> 1) & 0x3FF) << 21) |
               (((imm >> 11) & 1) << 20) | (((imm >> 12) & 0xFF) << 12) | (rd << 7) | opcode;
    }
    
    uint32_t assemble_line(const std::string& line, uint32_t pc) {
        auto tokens = tokenize(line);
        if (tokens.empty()) return 0;
        
        std::string op = to_lower(tokens[0]);
        
        // R-type instructions
        if (op == "add")  return encode_r(0x33, reg_num(tokens[1]), 0, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "sub")  return encode_r(0x33, reg_num(tokens[1]), 0, reg_num(tokens[2]), reg_num(tokens[3]), 0x20);
        if (op == "sll")  return encode_r(0x33, reg_num(tokens[1]), 1, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "slt")  return encode_r(0x33, reg_num(tokens[1]), 2, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "sltu") return encode_r(0x33, reg_num(tokens[1]), 3, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "xor")  return encode_r(0x33, reg_num(tokens[1]), 4, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "srl")  return encode_r(0x33, reg_num(tokens[1]), 5, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "sra")  return encode_r(0x33, reg_num(tokens[1]), 5, reg_num(tokens[2]), reg_num(tokens[3]), 0x20);
        if (op == "or")   return encode_r(0x33, reg_num(tokens[1]), 6, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        if (op == "and")  return encode_r(0x33, reg_num(tokens[1]), 7, reg_num(tokens[2]), reg_num(tokens[3]), 0x00);
        
        // M-extension instructions (RV32M)
        if (op == "mul")    return encode_r(0x33, reg_num(tokens[1]), 0, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "mulh")   return encode_r(0x33, reg_num(tokens[1]), 1, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "mulhsu") return encode_r(0x33, reg_num(tokens[1]), 2, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "mulhu")  return encode_r(0x33, reg_num(tokens[1]), 3, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "div")    return encode_r(0x33, reg_num(tokens[1]), 4, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "divu")   return encode_r(0x33, reg_num(tokens[1]), 5, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "rem")    return encode_r(0x33, reg_num(tokens[1]), 6, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        if (op == "remu")   return encode_r(0x33, reg_num(tokens[1]), 7, reg_num(tokens[2]), reg_num(tokens[3]), 0x01);
        
        // I-type instructions
        if (op == "addi")  return encode_i(0x13, reg_num(tokens[1]), 0, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "slti")  return encode_i(0x13, reg_num(tokens[1]), 2, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "sltiu") return encode_i(0x13, reg_num(tokens[1]), 3, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "xori")  return encode_i(0x13, reg_num(tokens[1]), 4, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "ori")   return encode_i(0x13, reg_num(tokens[1]), 6, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "andi")  return encode_i(0x13, reg_num(tokens[1]), 7, reg_num(tokens[2]), parse_imm(tokens[3]));
        if (op == "slli")  return encode_i(0x13, reg_num(tokens[1]), 1, reg_num(tokens[2]), parse_imm(tokens[3]) & 0x1F);
        if (op == "srli")  return encode_i(0x13, reg_num(tokens[1]), 5, reg_num(tokens[2]), parse_imm(tokens[3]) & 0x1F);
        if (op == "srai")  return encode_i(0x13, reg_num(tokens[1]), 5, reg_num(tokens[2]), (parse_imm(tokens[3]) & 0x1F) | 0x400);
        
        // Load instructions: lw rd, imm(rs1)
        if (op == "lb")  return encode_i(0x03, reg_num(tokens[1]), 0, reg_num(tokens[3]), parse_imm(tokens[2]));
        if (op == "lh")  return encode_i(0x03, reg_num(tokens[1]), 1, reg_num(tokens[3]), parse_imm(tokens[2]));
        if (op == "lw")  return encode_i(0x03, reg_num(tokens[1]), 2, reg_num(tokens[3]), parse_imm(tokens[2]));
        if (op == "lbu") return encode_i(0x03, reg_num(tokens[1]), 4, reg_num(tokens[3]), parse_imm(tokens[2]));
        if (op == "lhu") return encode_i(0x03, reg_num(tokens[1]), 5, reg_num(tokens[3]), parse_imm(tokens[2]));
        
        // Store instructions: sw rs2, imm(rs1)
        if (op == "sb") return encode_s(0x23, 0, reg_num(tokens[3]), reg_num(tokens[1]), parse_imm(tokens[2]));
        if (op == "sh") return encode_s(0x23, 1, reg_num(tokens[3]), reg_num(tokens[1]), parse_imm(tokens[2]));
        if (op == "sw") return encode_s(0x23, 2, reg_num(tokens[3]), reg_num(tokens[1]), parse_imm(tokens[2]));
        
        // Branch instructions
        if (op == "beq")  return encode_b(0x63, 0, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        if (op == "bne")  return encode_b(0x63, 1, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        if (op == "blt")  return encode_b(0x63, 4, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        if (op == "bge")  return encode_b(0x63, 5, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        if (op == "bltu") return encode_b(0x63, 6, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        if (op == "bgeu") return encode_b(0x63, 7, reg_num(tokens[1]), reg_num(tokens[2]), parse_imm(tokens[3], pc));
        
        // Jump instructions
        if (op == "jal") {
            if (tokens.size() == 2) {
                // jal label -> jal ra, label
                return encode_j(0x6F, 1, parse_imm(tokens[1], pc));
            }
            return encode_j(0x6F, reg_num(tokens[1]), parse_imm(tokens[2], pc));
        }
        if (op == "jalr") return encode_i(0x67, reg_num(tokens[1]), 0, reg_num(tokens[2]), parse_imm(tokens[3]));
        
        // U-type instructions
        if (op == "lui")   return encode_u(0x37, reg_num(tokens[1]), parse_imm(tokens[2]));
        if (op == "auipc") return encode_u(0x17, reg_num(tokens[1]), parse_imm(tokens[2]));
        
        // System instructions
        if (op == "ecall")  return 0x00000073;
        if (op == "ebreak") return 0x00100073;
        
        // Pseudo-instructions
        if (op == "nop")  return encode_i(0x13, 0, 0, 0, 0);  // addi x0, x0, 0
        if (op == "li") {
            int32_t imm = parse_imm(tokens[2]);
            if (imm >= -2048 && imm < 2048) {
                return encode_i(0x13, reg_num(tokens[1]), 0, 0, imm);  // addi rd, x0, imm
            }
            // For larger immediates, we'd need LUI+ADDI (not fully implemented)
            throw std::runtime_error("li with large immediate not fully supported");
        }
        if (op == "mv")   return encode_i(0x13, reg_num(tokens[1]), 0, reg_num(tokens[2]), 0);  // addi rd, rs, 0
        if (op == "not")  return encode_i(0x13, reg_num(tokens[1]), 4, reg_num(tokens[2]), -1); // xori rd, rs, -1
        if (op == "neg")  return encode_r(0x33, reg_num(tokens[1]), 0, 0, reg_num(tokens[2]), 0x20); // sub rd, x0, rs
        if (op == "j")    return encode_j(0x6F, 0, parse_imm(tokens[1], pc));  // jal x0, offset
        if (op == "jr")   return encode_i(0x67, 0, 0, reg_num(tokens[1]), 0);  // jalr x0, rs, 0
        if (op == "ret")  return encode_i(0x67, 0, 0, 1, 0);  // jalr x0, ra, 0
        if (op == "call") return encode_j(0x6F, 1, parse_imm(tokens[1], pc));  // jal ra, offset
        
        // Branch pseudo-instructions
        if (op == "beqz") return encode_b(0x63, 0, reg_num(tokens[1]), 0, parse_imm(tokens[2], pc));
        if (op == "bnez") return encode_b(0x63, 1, reg_num(tokens[1]), 0, parse_imm(tokens[2], pc));
        if (op == "blez") return encode_b(0x63, 5, 0, reg_num(tokens[1]), parse_imm(tokens[2], pc));
        if (op == "bgez") return encode_b(0x63, 5, reg_num(tokens[1]), 0, parse_imm(tokens[2], pc));
        if (op == "bltz") return encode_b(0x63, 4, reg_num(tokens[1]), 0, parse_imm(tokens[2], pc));
        if (op == "bgtz") return encode_b(0x63, 4, 0, reg_num(tokens[1]), parse_imm(tokens[2], pc));
        
        // ble rs, rt, label -> bge rt, rs, label (swap operands)
        if (op == "ble")  return encode_b(0x63, 5, reg_num(tokens[2]), reg_num(tokens[1]), parse_imm(tokens[3], pc));
        if (op == "bgt")  return encode_b(0x63, 4, reg_num(tokens[2]), reg_num(tokens[1]), parse_imm(tokens[3], pc));
        if (op == "bleu") return encode_b(0x63, 7, reg_num(tokens[2]), reg_num(tokens[1]), parse_imm(tokens[3], pc));
        if (op == "bgtu") return encode_b(0x63, 6, reg_num(tokens[2]), reg_num(tokens[1]), parse_imm(tokens[3], pc));
        
        throw std::runtime_error("Unknown instruction: " + op);
    }
};

// =============================================================================
// Custom Syscall Handler
// =============================================================================

bool custom_syscall_handler(Emulator& emu, uxlen_t syscall_num) {
    // a0-a7 are x10-x17
    uxlen_t a0 = emu.cpu.get_reg(10);
    uxlen_t a1 = emu.cpu.get_reg(11);
    uxlen_t a2 = emu.cpu.get_reg(12);
    
    switch (syscall_num) {
        case 1: { // print_int
            std::cout << static_cast<xlen_t>(a0);
            return true;
        }
        case 4: { // print_string
            addr_t addr = a0;
            while (true) {
                char c = static_cast<char>(emu.mem.read8(addr++));
                if (c == 0) break;
                std::cout << c;
            }
            return true;
        }
        case 5: { // read_int - read integer from stdin, return in a0
            int32_t val;
            if (std::cin >> val) {
                emu.cpu.set_reg(10, static_cast<uxlen_t>(val));
            } else {
                emu.cpu.set_reg(10, 0);
            }
            return true;
        }
        case 10: // exit
        case 93: // exit (Linux)
            std::cout << "\n[Exit with code " << static_cast<xlen_t>(a0) << "]\n";
            return false;
        case 11: { // print_char
            std::cout << static_cast<char>(a0);
            return true;
        }
        case 64: { // write (Linux-like: fd=a0, buf=a1, len=a2)
            if (a0 == 1 || a0 == 2) { // stdout/stderr
                for (uxlen_t i = 0; i < a2; ++i) {
                    char c = static_cast<char>(emu.mem.read8(a1 + i));
                    std::cout << c;
                }
                emu.cpu.set_reg(10, a2); // return bytes written
            }
            return true;
        }
        case 63: { // read (Linux-like: fd=a0, buf=a1, len=a2)
            if (a0 == 0) { // stdin
                for (uxlen_t i = 0; i < a2; ++i) {
                    int c = std::cin.get();
                    if (c == EOF) {
                        emu.cpu.set_reg(10, i);
                        return true;
                    }
                    emu.mem.write8(a1 + i, static_cast<uint8_t>(c));
                }
                emu.cpu.set_reg(10, a2);
            }
            return true;
        }
        default:
            std::cerr << "[Warning: Unknown syscall " << syscall_num << "]\n";
            return true;
    }
}

// =============================================================================
// Main
// =============================================================================

void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [options] <file>\n";
}

void print_registers(const Emulator& emu) {
    std::cout << "PC: 0x" << std::hex << emu.cpu.pc << std::dec << "\n";
    const char* names[] = {
        "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
        "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5",
        "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
        "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
    };
    for (int i = 0; i < 32; i += 4) {
        for (int j = 0; j < 4; ++j) {
            std::cout << names[i+j] << "=" << std::dec << static_cast<xlen_t>(emu.cpu.x[i+j]) << "\t";
        }
        std::cout << "\n";
    }
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    bool assemble_mode = false;
    bool binary_mode = false;
    bool debug_mode = false;
    std::string input_file;
    std::string output_file;
    size_t max_instructions = 1000000;

    // Parse arguments
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-a" || arg == "--asm") {
            assemble_mode = true;
        } else if (arg == "-b" || arg == "--bin") {
            binary_mode = true;
        } else if (arg == "-d" || arg == "--debug") {
            debug_mode = true;
        } else if (arg == "-o" && i + 1 < argc) {
            output_file = argv[++i];
        } else if (arg == "-n" && i + 1 < argc) {
            max_instructions = std::stoul(argv[++i]);
        } else if (arg == "-h" || arg == "--help") {
            print_usage(argv[0]);
            return 0;
        } else if (arg[0] != '-') {
            input_file = arg;
        } else {
            std::cerr << "Unknown option: " << arg << "\n";
            return 1;
        }
    }

    if (input_file.empty()) {
        std::cerr << "Error: No input file specified\n";
        return 1;
    }

    // Auto-detect mode from extension
    if (!assemble_mode && !binary_mode) {
        if (input_file.size() > 2) {
            std::string ext = input_file.substr(input_file.find_last_of('.'));
            if (ext == ".s" || ext == ".asm" || ext == ".S") {
                assemble_mode = true;
            }
        }
    }

    std::vector<uint8_t> program;

    if (assemble_mode) {
        // Read source file
        std::ifstream file(input_file);
        if (!file) {
            std::cerr << "Error: Cannot open file " << input_file << "\n";
            return 1;
        }
        std::stringstream buffer;
        buffer << file.rdbuf();
        std::string source = buffer.str();

        // Assemble
        RV32IAssembler assembler;
        try {
            program = assembler.assemble(source);
            std::cout << "Assembled " << program.size() << " bytes (" << program.size() / 4 << " instructions)\n";
        } catch (const std::exception& e) {
            std::cerr << "Assembly error: " << e.what() << "\n";
            return 1;
        }

        // Output binary if requested
        if (!output_file.empty()) {
            std::ofstream out(output_file, std::ios::binary);
            out.write(reinterpret_cast<const char*>(program.data()), program.size());
            std::cout << "Written to " << output_file << "\n";
            if (!debug_mode && output_file != "") {
                return 0; // Don't run if just assembling
            }
        }
    } else {
        // Read binary file
        std::ifstream file(input_file, std::ios::binary);
        if (!file) {
            std::cerr << "Error: Cannot open file " << input_file << "\n";
            return 1;
        }
        program = std::vector<uint8_t>(
            (std::istreambuf_iterator<char>(file)),
            std::istreambuf_iterator<char>()
        );
        std::cout << "Loaded " << program.size() << " bytes\n";
    }

    // Run emulator
    Emulator emu;
    emu.set_syscall_handler(custom_syscall_handler);
    emu.load_program(program, 0);
    
    // Initialize stack pointer to end of memory minus some space
    emu.cpu.set_reg(2, static_cast<uxlen_t>(emu.mem.size() - 256));

    std::cout << "Running emulator...\n";
    
    if (debug_mode) {
        for (size_t i = 0; i < max_instructions && emu.cpu.running; ++i) {
            std::cout << "\n--- Step " << i << " ---\n";
            print_registers(emu);
            emu.step();
        }
    } else {
        emu.run(max_instructions);
    }

    std::cout << "\nEmulator stopped at PC = 0x" << std::hex << emu.cpu.pc << std::dec << "\n";
    
    if (debug_mode) {
        std::cout << "\nFinal state:\n";
        print_registers(emu);
    }
    
    return 0;
}

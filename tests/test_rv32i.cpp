#include "rv32i_emulator.hpp"
#include <gtest/gtest.h>

using namespace sim::generated;

class RV32ITest : public ::testing::Test {
protected:
  Emulator emu;
  std::vector<uint8_t> prog;

  void SetUp() override {
    prog.clear();
    emu.reset();
  }

  void add_instr(uint32_t instr) {
    prog.push_back(instr & 0xFF);
    prog.push_back((instr >> 8) & 0xFF);
    prog.push_back((instr >> 16) & 0xFF);
    prog.push_back((instr >> 24) & 0xFF);
  }

  void run_program(size_t steps = 100) {
    emu.load_program(prog, 0);
    emu.run(steps);
  }

  uint32_t encode_r(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1,
                    uint32_t rs2, uint32_t funct7) {
    return (funct7 << 25) | (rs2 << 20) | (rs1 << 15) | (funct3 << 12) |
           (rd << 7) | opcode;
  }

  uint32_t encode_i(uint32_t opcode, uint32_t rd, uint32_t funct3, uint32_t rs1,
                    int32_t imm) {
    return ((imm & 0xFFF) << 20) | (rs1 << 15) | (funct3 << 12) | (rd << 7) |
           opcode;
  }

  uint32_t encode_s(uint32_t opcode, uint32_t funct3, uint32_t rs1,
                    uint32_t rs2, int32_t imm) {
    return (((imm >> 5) & 0x7F) << 25) | (rs2 << 20) | (rs1 << 15) |
           (funct3 << 12) | ((imm & 0x1F) << 7) | opcode;
  }

  uint32_t encode_b(uint32_t opcode, uint32_t funct3, uint32_t rs1,
                    uint32_t rs2, int32_t imm) {
    return (((imm >> 12) & 1) << 31) | (((imm >> 5) & 0x3F) << 25) |
           (rs2 << 20) | (rs1 << 15) | (funct3 << 12) |
           (((imm >> 1) & 0xF) << 8) | (((imm >> 11) & 1) << 7) | opcode;
  }

  uint32_t encode_u(uint32_t opcode, uint32_t rd, uint32_t imm) {
    return (imm << 12) | (rd << 7) | opcode;
  }

  uint32_t encode_j(uint32_t opcode, uint32_t rd, int32_t imm) {
    return (((imm >> 20) & 1) << 31) | (((imm >> 1) & 0x3FF) << 21) |
           (((imm >> 11) & 1) << 20) | (((imm >> 12) & 0xFF) << 12) |
           (rd << 7) | opcode;
  }
};

TEST_F(RV32ITest, ADD) {
  add_instr(encode_i(0x13, 1, 0, 0, 10));
  add_instr(encode_i(0x13, 2, 0, 0, 20));
  add_instr(encode_r(0x33, 3, 0, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 30u);
}

TEST_F(RV32ITest, SUB) {
  add_instr(encode_i(0x13, 1, 0, 0, 30));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_r(0x33, 3, 0, 1, 2, 0x20));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 20u);
}

TEST_F(RV32ITest, SLL) {
  add_instr(encode_i(0x13, 1, 0, 0, 1));
  add_instr(encode_i(0x13, 2, 0, 0, 4));
  add_instr(encode_r(0x33, 3, 1, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 16u);
}

TEST_F(RV32ITest, SLT) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_r(0x33, 3, 2, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 1u);
}

TEST_F(RV32ITest, SLTU) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_r(0x33, 3, 3, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 1u);
}

TEST_F(RV32ITest, XOR) {
  add_instr(encode_i(0x13, 1, 0, 0, 0xFF));
  add_instr(encode_i(0x13, 2, 0, 0, 0xF0));
  add_instr(encode_r(0x33, 3, 4, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 15u);
}

TEST_F(RV32ITest, SRL) {
  add_instr(encode_i(0x13, 1, 0, 0, 256));
  add_instr(encode_i(0x13, 2, 0, 0, 4));
  add_instr(encode_r(0x33, 3, 5, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 16u);
}

TEST_F(RV32ITest, SRA) {
  add_instr(encode_i(0x13, 1, 0, 0, 256));
  add_instr(encode_i(0x13, 2, 0, 0, 4));
  add_instr(encode_r(0x33, 3, 5, 1, 2, 0x20));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 16u);
}

TEST_F(RV32ITest, OR) {
  add_instr(encode_i(0x13, 1, 0, 0, 0x0F));
  add_instr(encode_i(0x13, 2, 0, 0, 0xF0));
  add_instr(encode_r(0x33, 3, 6, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 255u);
}

TEST_F(RV32ITest, AND) {
  add_instr(encode_i(0x13, 1, 0, 0, 0xFF));
  add_instr(encode_i(0x13, 2, 0, 0, 0xF0));
  add_instr(encode_r(0x33, 3, 7, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 240u);
}

TEST_F(RV32ITest, ADDI) {
  add_instr(encode_i(0x13, 1, 0, 0, 42));
  run_program(1);
  EXPECT_EQ(emu.cpu.x[1], 42u);
}

TEST_F(RV32ITest, SLTI) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 2, 1, 10));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 1u);
}

TEST_F(RV32ITest, SLTIU) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 3, 1, 10));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 1u);
}

TEST_F(RV32ITest, XORI) {
  add_instr(encode_i(0x13, 1, 0, 0, 0xFF));
  add_instr(encode_i(0x13, 2, 4, 1, 0x0F));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 240u);
}

TEST_F(RV32ITest, ORI) {
  add_instr(encode_i(0x13, 1, 0, 0, 0xF0));
  add_instr(encode_i(0x13, 2, 6, 1, 0x0F));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 255u);
}

TEST_F(RV32ITest, ANDI) {
  add_instr(encode_i(0x13, 1, 0, 0, 0xFF));
  add_instr(encode_i(0x13, 2, 7, 1, 0x0F));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 15u);
}

TEST_F(RV32ITest, SLLI) {
  add_instr(encode_i(0x13, 1, 0, 0, 1));
  add_instr(encode_i(0x13, 2, 1, 1, 4));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 16u);
}

TEST_F(RV32ITest, SRLI) {
  add_instr(encode_i(0x13, 1, 0, 0, 256));
  add_instr(encode_i(0x13, 2, 5, 1, 4));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 16u);
}

TEST_F(RV32ITest, LW) {
  emu.mem.write32(100, 0xDEADBEEF);
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x03, 2, 2, 1, 0));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 0xDEADBEEFu);
}

TEST_F(RV32ITest, LH_SignExt) {
  emu.mem.write16(100, 0x8000);
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x03, 2, 1, 1, 0));
  run_program(2);
  EXPECT_EQ(static_cast<int32_t>(emu.cpu.x[2]), -32768);
}

TEST_F(RV32ITest, LHU_ZeroExt) {
  emu.mem.write16(100, 0x8000);
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x03, 2, 5, 1, 0));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 0x8000u);
}

TEST_F(RV32ITest, LB_SignExt) {
  emu.mem.write8(100, 0x80);
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x03, 2, 0, 1, 0));
  run_program(2);
  EXPECT_EQ(static_cast<int32_t>(emu.cpu.x[2]), -128);
}

TEST_F(RV32ITest, LBU_ZeroExt) {
  emu.mem.write8(100, 0x80);
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x03, 2, 4, 1, 0));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[2], 0x80u);
}

TEST_F(RV32ITest, SW) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0x7FF));
  add_instr(encode_s(0x23, 2, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.mem.read32(100), 2047u);
}

TEST_F(RV32ITest, SH) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0x234));
  add_instr(encode_s(0x23, 1, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.mem.read16(100), 0x234u);
}

TEST_F(RV32ITest, SB) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0xAB));
  add_instr(encode_s(0x23, 0, 1, 2, 0));
  run_program(3);
  EXPECT_EQ(emu.mem.read8(100), 0xABu);
}

TEST_F(RV32ITest, BEQ_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 5));
  add_instr(encode_b(0x63, 0, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, BNE_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_b(0x63, 1, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, BLT_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_b(0x63, 4, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, BGE_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 10));
  add_instr(encode_i(0x13, 2, 0, 0, 5));
  add_instr(encode_b(0x63, 5, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, BLTU_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 5));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(encode_b(0x63, 6, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, BGEU_Taken) {
  add_instr(encode_i(0x13, 1, 0, 0, 10));
  add_instr(encode_i(0x13, 2, 0, 0, 5));
  add_instr(encode_b(0x63, 7, 1, 2, 8));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(4);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, JAL) {
  add_instr(encode_j(0x6F, 1, 8));
  add_instr(encode_i(0x13, 2, 0, 0, 1));
  add_instr(encode_i(0x13, 3, 0, 0, 2));
  run_program(2);
  EXPECT_EQ(emu.cpu.x[1], 4u);
  EXPECT_EQ(emu.cpu.x[2], 0u);
  EXPECT_EQ(emu.cpu.x[3], 2u);
}

TEST_F(RV32ITest, JALR) {
  add_instr(encode_i(0x13, 1, 0, 0, 12));
  add_instr(encode_i(0x67, 2, 0, 1, 0));
  add_instr(encode_i(0x13, 3, 0, 0, 1));
  add_instr(encode_i(0x13, 4, 0, 0, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[2], 8u);
  EXPECT_EQ(emu.cpu.x[3], 0u);
  EXPECT_EQ(emu.cpu.x[4], 2u);
}

TEST_F(RV32ITest, X0_AlwaysZero) {
  add_instr(encode_i(0x13, 0, 0, 0, 100));
  run_program(1);
  EXPECT_EQ(emu.cpu.x[0], 0u);
}

TEST_F(RV32ITest, SimpleDecrement) {

  add_instr(encode_i(0x13, 1, 0, 0, 10));
  add_instr(encode_i(0x13, 2, 0, 0, 1));
  add_instr(encode_r(0x33, 3, 0, 1, 2, 0x20));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 9u);
}

TEST_F(RV32ITest, ECALL_CustomHandler) {

  add_instr(encode_i(0x13, 17, 0, 0, 42));

  add_instr(encode_i(0x13, 10, 0, 0, 100));

  add_instr(0x00000073);

  int handler_call_count = 0;
  emu.set_syscall_handler(
      [&handler_call_count](Emulator &e, uxlen_t syscall_num) -> bool {
        handler_call_count++;

        e.cpu.set_reg(5, syscall_num);

        uxlen_t a0 = e.cpu.get_reg(10);
        e.cpu.set_reg(10, a0 * 2);
        return true;
      });

  run_program(3);

  EXPECT_EQ(handler_call_count, 1);
  EXPECT_EQ(emu.cpu.x[5], 42u);
  EXPECT_EQ(emu.cpu.x[10], 200u);
}

TEST_F(RV32ITest, ECALL_ExitSyscall) {

  add_instr(encode_i(0x13, 1, 0, 0, 5));

  add_instr(encode_i(0x13, 17, 0, 0, 93));

  add_instr(0x00000073);

  add_instr(encode_i(0x13, 1, 0, 1, 10));

  emu.set_syscall_handler([](Emulator &e, uxlen_t syscall_num) -> bool {
    if (syscall_num == 93) {
      return false;
    }
    return true;
  });

  run_program(10);

  EXPECT_EQ(emu.cpu.x[1], 5u);
  EXPECT_FALSE(emu.cpu.running);
}

TEST_F(RV32ITest, ECALL_MultipleCalls) {

  int call_count = 0;
  std::vector<uxlen_t> syscall_nums;

  add_instr(encode_i(0x13, 17, 0, 0, 1));

  add_instr(0x00000073);

  add_instr(encode_i(0x13, 17, 0, 0, 2));

  add_instr(0x00000073);

  add_instr(encode_i(0x13, 17, 0, 0, 3));

  add_instr(0x00000073);

  emu.set_syscall_handler(
      [&call_count, &syscall_nums](Emulator &e, uxlen_t syscall_num) -> bool {
        call_count++;
        syscall_nums.push_back(syscall_num);
        return true;
      });

  run_program(6);

  EXPECT_EQ(call_count, 3);
  ASSERT_EQ(syscall_nums.size(), 3u);
  EXPECT_EQ(syscall_nums[0], 1u);
  EXPECT_EQ(syscall_nums[1], 2u);
  EXPECT_EQ(syscall_nums[2], 3u);
}

TEST_F(RV32ITest, EBREAK_Halts) {

  add_instr(encode_i(0x13, 1, 0, 0, 10));

  add_instr(0x00100073);

  add_instr(encode_i(0x13, 1, 0, 1, 20));

  run_program(10);

  EXPECT_EQ(emu.cpu.x[1], 10u);
  EXPECT_FALSE(emu.cpu.running);
}

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

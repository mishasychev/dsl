#include "rv32im_emulator.hpp"
#include <gtest/gtest.h>

using namespace sim::generated;

class RV32MTest : public ::testing::Test {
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

  uint32_t encode_u(uint32_t opcode, uint32_t rd, uint32_t imm) {
    return (imm << 12) | (rd << 7) | opcode;
  }

  uint32_t MUL(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 0, rs1, rs2, 1);
  }
  uint32_t MULH(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 1, rs1, rs2, 1);
  }
  uint32_t MULHSU(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 2, rs1, rs2, 1);
  }
  uint32_t MULHU(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 3, rs1, rs2, 1);
  }
  uint32_t DIV(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 4, rs1, rs2, 1);
  }
  uint32_t DIVU(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 5, rs1, rs2, 1);
  }
  uint32_t REM(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 6, rs1, rs2, 1);
  }
  uint32_t REMU(uint32_t rd, uint32_t rs1, uint32_t rs2) {
    return encode_r(0x33, rd, 7, rs1, rs2, 1);
  }
};

TEST_F(RV32MTest, MUL_Basic) {

  add_instr(encode_i(0x13, 1, 0, 0, 6));
  add_instr(encode_i(0x13, 2, 0, 0, 7));
  add_instr(MUL(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 42u);
}

TEST_F(RV32MTest, MUL_Zero) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0));
  add_instr(MUL(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

TEST_F(RV32MTest, MUL_One) {
  add_instr(encode_i(0x13, 1, 0, 0, 123));
  add_instr(encode_i(0x13, 2, 0, 0, 1));
  add_instr(MUL(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 123u);
}

TEST_F(RV32MTest, MUL_LargePositive) {

  add_instr(encode_i(0x13, 1, 0, 0, 1000));
  add_instr(encode_i(0x13, 2, 0, 0, 1000));
  add_instr(MUL(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 1000000u);
}

TEST_F(RV32MTest, DIV_Basic) {

  add_instr(encode_i(0x13, 1, 0, 0, 42));
  add_instr(encode_i(0x13, 2, 0, 0, 6));
  add_instr(DIV(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 7u);
}

TEST_F(RV32MTest, DIV_ExactDivision) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(DIV(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 10u);
}

TEST_F(RV32MTest, DIV_Remainder) {

  add_instr(encode_i(0x13, 1, 0, 0, 43));
  add_instr(encode_i(0x13, 2, 0, 0, 6));
  add_instr(DIV(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 7u);
}

TEST_F(RV32MTest, DIV_DividendZero) {

  add_instr(encode_i(0x13, 1, 0, 0, 0));
  add_instr(encode_i(0x13, 2, 0, 0, 5));
  add_instr(DIV(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

TEST_F(RV32MTest, DIV_ByZero) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0));
  add_instr(DIV(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0xFFFFFFFFu);
}

TEST_F(RV32MTest, DIVU_Basic) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 10));
  add_instr(DIVU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 10u);
}

TEST_F(RV32MTest, DIVU_ByZero) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0));
  add_instr(DIVU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0xFFFFFFFFu);
}

TEST_F(RV32MTest, REM_Basic) {

  add_instr(encode_i(0x13, 1, 0, 0, 43));
  add_instr(encode_i(0x13, 2, 0, 0, 6));
  add_instr(REM(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 1u);
}

TEST_F(RV32MTest, REM_NoRemainder) {

  add_instr(encode_i(0x13, 1, 0, 0, 42));
  add_instr(encode_i(0x13, 2, 0, 0, 6));
  add_instr(REM(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

TEST_F(RV32MTest, REM_ByZero) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0));
  add_instr(REM(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 100u);
}

TEST_F(RV32MTest, REMU_Basic) {
  add_instr(encode_i(0x13, 1, 0, 0, 43));
  add_instr(encode_i(0x13, 2, 0, 0, 6));
  add_instr(REMU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 1u);
}

TEST_F(RV32MTest, REMU_ByZero) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 0));
  add_instr(REMU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 100u);
}

TEST_F(RV32MTest, MULH_SmallNumbers) {

  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 200));
  add_instr(MULH(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

TEST_F(RV32MTest, MULHU_SmallNumbers) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 200));
  add_instr(MULHU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

TEST_F(RV32MTest, MULHSU_SmallNumbers) {
  add_instr(encode_i(0x13, 1, 0, 0, 100));
  add_instr(encode_i(0x13, 2, 0, 0, 200));
  add_instr(MULHSU(3, 1, 2));
  run_program(3);
  EXPECT_EQ(emu.cpu.x[3], 0u);
}

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

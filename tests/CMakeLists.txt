include(FetchContent)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

set(RV32I_GENERATED_HEADER ${CMAKE_CURRENT_BINARY_DIR}/rv32i_emulator.hpp)
add_custom_command(
    OUTPUT ${RV32I_GENERATED_HEADER}
    COMMAND ruby ${CMAKE_SOURCE_DIR}/ProtDSL/main.rb rv32i -o ${RV32I_GENERATED_HEADER}
    DEPENDS 
        ${CMAKE_SOURCE_DIR}/ProtDSL/main.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/32I.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/encoding.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/regfile.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generic/base.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generic/builder.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generator/standalone_generator.rb
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Generating RV32I emulator..."
)
add_custom_target(generate_rv32i DEPENDS ${RV32I_GENERATED_HEADER})

add_executable(test_rv32i
    test_rv32i.cpp
)
target_include_directories(test_rv32i PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(test_rv32i PRIVATE sim_base GTest::gtest_main)
add_dependencies(test_rv32i generate_rv32i)

set(RV32IM_GENERATED_HEADER ${CMAKE_CURRENT_BINARY_DIR}/rv32im_emulator.hpp)
add_custom_command(
    OUTPUT ${RV32IM_GENERATED_HEADER}
    COMMAND ruby ${CMAKE_SOURCE_DIR}/ProtDSL/main.rb rv32im -o ${RV32IM_GENERATED_HEADER}
    DEPENDS 
        ${CMAKE_SOURCE_DIR}/ProtDSL/main.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/32I.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/32M.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/encoding.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Target/RISC-V/regfile.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generic/base.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generic/builder.rb
        ${CMAKE_SOURCE_DIR}/ProtDSL/Generator/standalone_generator.rb
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    COMMENT "Generating RV32IM emulator..."
)
add_custom_target(generate_rv32im DEPENDS ${RV32IM_GENERATED_HEADER})

add_executable(test_rv32m
    test_rv32m.cpp
)
target_include_directories(test_rv32m PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(test_rv32m PRIVATE sim_base GTest::gtest_main)
add_dependencies(test_rv32m generate_rv32im)

include(GoogleTest)
gtest_discover_tests(test_rv32i
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_TIMEOUT 30
)
gtest_discover_tests(test_rv32m
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    DISCOVERY_TIMEOUT 30
)

add_test(NAME rv32i_tests COMMAND test_rv32i)
add_test(NAME rv32m_tests COMMAND test_rv32m)

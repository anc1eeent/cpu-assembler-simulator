cmake_minimum_required(VERSION 3.16)
project(cpu_assembler_simulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -pedantic)
endif()

add_executable(assemble src/assembler/main.cpp)
add_executable(simulate src/simulator/main.cpp)

# ---------------------------------------------------------------- tests
# Run with: ctest --test-dir build -C Debug
enable_testing()

set(ASM_TEST_SCRIPT ${CMAKE_SOURCE_DIR}/tests/run_assembler_test.cmake)
set(ASM_TEST_OUTPUT ${CMAKE_BINARY_DIR}/test-output)

# Valid programs: tests/assembler/valid/<name>.as must assemble into <name>.mc
file(GLOB ASM_VALID_TESTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/assembler/valid/*.as)
foreach(source ${ASM_VALID_TESTS})
    get_filename_component(name ${source} NAME_WE)
    get_filename_component(dir ${source} DIRECTORY)
    add_test(NAME assembler.valid.${name}
        COMMAND ${CMAKE_COMMAND}
            -DASSEMBLER=$<TARGET_FILE:assemble>
            -DINPUT=${source}
            -DEXPECTED=${dir}/${name}.mc
            -DOUTPUT=${ASM_TEST_OUTPUT}/valid/${name}.mc
            -P ${ASM_TEST_SCRIPT})
endforeach()

# Broken programs: tests/assembler/errors/<name>.as must fail with the message from <name>.err
file(GLOB ASM_ERROR_TESTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/assembler/errors/*.as)
foreach(source ${ASM_ERROR_TESTS})
    get_filename_component(name ${source} NAME_WE)
    get_filename_component(dir ${source} DIRECTORY)
    add_test(NAME assembler.errors.${name}
        COMMAND ${CMAKE_COMMAND}
            -DASSEMBLER=$<TARGET_FILE:assemble>
            -DINPUT=${source}
            -DERROR=${dir}/${name}.err
            -DOUTPUT=${ASM_TEST_OUTPUT}/errors/${name}.mc
            -P ${ASM_TEST_SCRIPT})
endforeach()

# Example program from the coursework guidelines
add_test(NAME assembler.example.count5
    COMMAND ${CMAKE_COMMAND}
        -DASSEMBLER=$<TARGET_FILE:assemble>
        -DINPUT=${CMAKE_SOURCE_DIR}/tests/examples/count5.as
        -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/examples/count5.mc
        -DOUTPUT=${ASM_TEST_OUTPUT}/examples/count5.mc
        -P ${ASM_TEST_SCRIPT})

# ---------------------------------------------------------------- simulator tests
set(SIM_TEST_SCRIPT ${CMAKE_SOURCE_DIR}/tests/run_simulator_test.cmake)
set(SIM_TEST_OUTPUT ${CMAKE_BINARY_DIR}/test-output/simulator)

# Valid programs: the machine code of every assembler test is executed and the final
# state must equal tests/simulator/expected/<name>.final; each must run 200+ instructions
foreach(source ${ASM_VALID_TESTS})
    get_filename_component(name ${source} NAME_WE)
    get_filename_component(dir ${source} DIRECTORY)
    add_test(NAME simulator.valid.${name}
        COMMAND ${CMAKE_COMMAND}
            -DSIMULATOR=$<TARGET_FILE:simulate>
            -DINPUT=${dir}/${name}.mc
            -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/simulator/expected/${name}.final
            -DMIN_INSTRUCTIONS=200
            -DOUTPUT=${SIM_TEST_OUTPUT}/valid/${name}.txt
            -P ${SIM_TEST_SCRIPT})
endforeach()

# Broken programs: tests/simulator/errors/<name>.mc must stop with the message from <name>.err
file(GLOB SIM_ERROR_TESTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/simulator/errors/*.mc)
foreach(source ${SIM_ERROR_TESTS})
    get_filename_component(name ${source} NAME_WE)
    get_filename_component(dir ${source} DIRECTORY)
    add_test(NAME simulator.errors.${name}
        COMMAND ${CMAKE_COMMAND}
            -DSIMULATOR=$<TARGET_FILE:simulate>
            -DINPUT=${source}
            -DERROR=${dir}/${name}.err
            -DOUTPUT=${SIM_TEST_OUTPUT}/errors/${name}.txt
            -P ${SIM_TEST_SCRIPT})
endforeach()

# Example program from the coursework guidelines
add_test(NAME simulator.example.count5
    COMMAND ${CMAKE_COMMAND}
        -DSIMULATOR=$<TARGET_FILE:simulate>
        -DINPUT=${CMAKE_SOURCE_DIR}/tests/examples/count5.mc
        -DEXPECTED=${CMAKE_SOURCE_DIR}/tests/simulator/expected/count5.final
        -DOUTPUT=${SIM_TEST_OUTPUT}/examples/count5.txt
        -P ${SIM_TEST_SCRIPT})

# ---------------------------------------------------------------- multiplication program
# programs/multiply.as is run with different operands; reg1 must hold their product
set(MUL_TEST_SCRIPT ${CMAKE_SOURCE_DIR}/tests/run_multiply_test.cmake)
set(MUL_TEST_CASES
    32766x10383     # operands written in the program
    0x12345         # zero multiplicand
    12345x0         # zero multiplier
    1x1
    32767x32767     # largest 15-bit operands
    2x16384         # only the highest multiplier bit is set
    21845x10922     # alternating bit patterns
)
foreach(case ${MUL_TEST_CASES})
    string(REPLACE "x" ";" operands ${case})
    list(GET operands 0 mcand)
    list(GET operands 1 mplier)
    add_test(NAME multiply.${case}
        COMMAND ${CMAKE_COMMAND}
            -DASSEMBLER=$<TARGET_FILE:assemble>
            -DSIMULATOR=$<TARGET_FILE:simulate>
            -DPROGRAM=${CMAKE_SOURCE_DIR}/programs/multiply.as
            -DMCAND=${mcand}
            -DMPLIER=${mplier}
            -DWORKDIR=${CMAKE_BINARY_DIR}/test-output/multiply/${case}
            -P ${MUL_TEST_SCRIPT})
endforeach()

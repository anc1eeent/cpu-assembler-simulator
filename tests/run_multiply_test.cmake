# Runs programs/multiply.as with the given operands and checks the product in reg1.
#
# Required variables:
#   ASSEMBLER, SIMULATOR  paths to the executables
#   PROGRAM               programs/multiply.as
#   MCAND, MPLIER         operands written into the mcand and mplier cells
#   WORKDIR               directory for the generated .as, .mc and simulator output

file(MAKE_DIRECTORY "${WORKDIR}")
set(source "${WORKDIR}/multiply.as")
set(machine_code "${WORKDIR}/multiply.mc")
set(output "${WORKDIR}/multiply.txt")

# Copy of the program with the operands of this test case
file(READ "${PROGRAM}" program)
foreach(cell mcand mplier)
    string(TOUPPER ${cell} variable)
    set(pattern "\n${cell}\t\\.fill\t-?[0-9]+")
    if(NOT program MATCHES "${pattern}")
        message(FATAL_ERROR "no '${cell} .fill <number>' line in ${PROGRAM}")
    endif()
    string(REGEX REPLACE "${pattern}" "\n${cell}\t.fill\t${${variable}}" program "${program}")
endforeach()
file(WRITE "${source}" "${program}")

execute_process(
    COMMAND "${ASSEMBLER}" "${source}" "${machine_code}"
    RESULT_VARIABLE exit_code
    ERROR_VARIABLE stderr
)
if(NOT exit_code EQUAL 0)
    message(FATAL_ERROR "assembler failed with exit code ${exit_code}:\n${stderr}")
endif()

execute_process(
    COMMAND "${SIMULATOR}" "${machine_code}"
    RESULT_VARIABLE exit_code
    OUTPUT_FILE "${output}"
    ERROR_VARIABLE stderr
)
if(NOT exit_code EQUAL 0)
    message(FATAL_ERROR "simulator failed with exit code ${exit_code}:\n${stderr}")
endif()

# reg1 in the final state of the machine
file(READ "${output}" text)
string(FIND "${text}" "machine halted" position)
if(position EQUAL -1)
    message(FATAL_ERROR "the program did not halt, see ${output}")
endif()
string(SUBSTRING "${text}" ${position} -1 final_state)
if(NOT final_state MATCHES "reg\\[ 1 \\] (-?[0-9]+)")
    message(FATAL_ERROR "no reg[ 1 ] in the final state, see ${output}")
endif()
set(product ${CMAKE_MATCH_1})

math(EXPR expected "${MCAND} * ${MPLIER}")
if(NOT product EQUAL expected)
    message(FATAL_ERROR "${MCAND} * ${MPLIER}: reg1 = ${product}, expected ${expected}")
endif()
message(STATUS "${MCAND} * ${MPLIER} = ${product}")

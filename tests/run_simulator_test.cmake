# Runs the simulator on one machine code program and checks the result.
#
# Required variables: SIMULATOR, INPUT, OUTPUT
# Valid program:  EXPECTED=<file.final> -> exit code 0, the state is printed before
#                                          every instruction, and everything from
#                                          "machine halted" to the end equals EXPECTED
#                 MIN_INSTRUCTIONS=<n>  -> (optional) the program must execute at least n instructions
# Broken program: ERROR=<file.err>      -> exit code 1 and the expected message on stderr

get_filename_component(output_dir "${OUTPUT}" DIRECTORY)
file(MAKE_DIRECTORY "${output_dir}")
file(REMOVE "${OUTPUT}")

execute_process(
    COMMAND "${SIMULATOR}" "${INPUT}"
    RESULT_VARIABLE exit_code
    OUTPUT_FILE "${OUTPUT}"
    ERROR_VARIABLE stderr
)

if(DEFINED EXPECTED)
    if(NOT exit_code EQUAL 0)
        message(FATAL_ERROR "simulator failed with exit code ${exit_code}:\n${stderr}")
    endif()
    file(READ "${OUTPUT}" output)

    # Number of executed instructions reported by the simulator
    string(REGEX MATCH "total of ([0-9]+) instructions executed" match "${output}")
    if(NOT match)
        message(FATAL_ERROR "no 'total of N instructions executed' line in ${OUTPUT}")
    endif()
    set(executed ${CMAKE_MATCH_1})
    if(DEFINED MIN_INSTRUCTIONS AND executed LESS MIN_INSTRUCTIONS)
        message(FATAL_ERROR "only ${executed} instructions executed, at least ${MIN_INSTRUCTIONS} required")
    endif()

    # The state is printed before every instruction and once more after halt
    string(REGEX MATCHALL "@@@" states "${output}")
    list(LENGTH states state_count)
    math(EXPR expected_states "${executed} + 1")
    if(NOT state_count EQUAL expected_states)
        message(FATAL_ERROR "${state_count} states printed, expected ${expected_states}")
    endif()

    # Final state of the machine
    string(FIND "${output}" "machine halted" position)
    string(SUBSTRING "${output}" ${position} -1 final_state)
    set(final_file "${OUTPUT}.final")
    file(WRITE "${final_file}" "${final_state}")
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${final_file}" "${EXPECTED}"
        RESULT_VARIABLE diff
    )
    if(NOT diff EQUAL 0)
        message(FATAL_ERROR "final state in ${final_file} differs from ${EXPECTED}")
    endif()
elseif(DEFINED ERROR)
    if(NOT exit_code EQUAL 1)
        message(FATAL_ERROR "expected exit code 1, got ${exit_code}")
    endif()
    file(READ "${ERROR}" expected_message)
    string(STRIP "${expected_message}" expected_message)
    string(FIND "${stderr}" "${expected_message}" position)
    if(position EQUAL -1)
        message(FATAL_ERROR "expected error:\n  ${expected_message}\ngot:\n  ${stderr}")
    endif()
else()
    message(FATAL_ERROR "either EXPECTED or ERROR must be set")
endif()

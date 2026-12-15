cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED COMPILER_EXECUTABLE OR NOT EXISTS "${COMPILER_EXECUTABLE}"
    OR NOT DEFINED LINT_EXECUTABLE OR NOT EXISTS "${LINT_EXECUTABLE}" OR NOT DEFINED TEST_DIRECTORY)
    message(FATAL_ERROR "Pass -DCOMPILER_EXECUTABLE=<gran_compile>, -DLINT_EXECUTABLE=<gran_lint>, and -DTEST_DIRECTORY=<scratch directory>")
endif()

file(MAKE_DIRECTORY "${TEST_DIRECTORY}")
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef test_prefix)
set(source "${TEST_DIRECTORY}/${test_prefix}-window.xml")
set(library "${TEST_DIRECTORY}/${test_prefix}-library.xml")
set(compiled "${TEST_DIRECTORY}/${test_prefix}-window.GrAnC")
set(corrupt "${TEST_DIRECTORY}/${test_prefix}-corrupt.granc")
set(deep_source "${TEST_DIRECTORY}/${test_prefix}-deep.xml")
set(deep_compiled "${TEST_DIRECTORY}/${test_prefix}-deep.granc")

set(library_xml [=[<Library namespace="urn:gran:compile-fixture">
  <Component name="Caption"><Text>From the library</Text></Component>
</Library>]=])
file(WRITE "${library}" "${library_xml}")
string(CONFIGURE [=[<?xml version="1.0" encoding="UTF-8"?>
<Window xmlns:xi="http://www.w3.org/2001/XInclude" xmlns:test="urn:gran:compile-fixture">
  <Resources>
    <Style name="highlight" color="#1255aa"/>
    <xi:include href="@test_prefix@-library.xml"/>
  </Resources>
  <Stack>
    <Text id="example">Before <Span style="highlight"><![CDATA[<&>]]></Span> after &amp; end.</Text>
    <test:Caption id="external"/>
  </Stack>
</Window>]=] source_xml @ONLY)
file(WRITE "${source}" "${source_xml}")

# Запускаем реальные утилиты без оболочки, одинаково на Windows и Linux.
# Invoke the real tools without a shell, on both Windows and Linux.
function(run_case label expected_status executable)
    execute_process(COMMAND "${executable}" ${ARGN} RESULT_VARIABLE status
        OUTPUT_VARIABLE output ERROR_VARIABLE diagnostic TIMEOUT 10 ENCODING UTF8)
    if(NOT "${status}" STREQUAL "${expected_status}")
        list(APPEND errors "${label}: expected status ${expected_status}, got ${status}\n${output}${diagnostic}")
    endif()
    set(errors "${errors}" PARENT_SCOPE)
    set(diagnostic "${diagnostic}" PARENT_SCOPE)
endfunction()

run_case(compile 0 "${COMPILER_EXECUTABLE}" "${source}" "${compiled}")
if(EXISTS "${compiled}")
    file(SHA256 "${compiled}" original_hash)
    file(REMOVE "${source}")
    run_case(load_without_source 0 "${LINT_EXECUTABLE}" "${compiled}")

    file(REMOVE "${library}")
    run_case(load_without_library 1 "${LINT_EXECUTABLE}" "${compiled}")
    file(WRITE "${library}" "${library_xml}")

    configure_file("${compiled}" "${corrupt}" COPYONLY)
    file(APPEND "${corrupt}" "not-part-of-the-artifact")
    file(SHA256 "${corrupt}" previous_hash)
    run_case(reject_compiled_input 2 "${COMPILER_EXECUTABLE}" "${compiled}" "${corrupt}")
    string(FIND "${diagnostic}" "${compiled}" input_location)
    if(input_location EQUAL -1)
        list(APPEND errors "reject_compiled_input: input path missing from stderr\n${diagnostic}")
    endif()
    if(EXISTS "${corrupt}")
        file(SHA256 "${corrupt}" rejected_hash)
        if(NOT rejected_hash STREQUAL previous_hash)
            list(APPEND errors "reject_compiled_input: changed the previous output")
        endif()
    else()
        list(APPEND errors "reject_compiled_input: deleted the previous output")
    endif()
    run_case(reject_trailing_bytes 1 "${LINT_EXECUTABLE}" "${corrupt}")

    file(WRITE "${source}" [=[<Window><Button width="invalid">Invalid</Button></Window>]=])
    run_case(reject_invalid_source 1 "${COMPILER_EXECUTABLE}" "${source}" "${compiled}")
    if(EXISTS "${compiled}")
        file(SHA256 "${compiled}" current_hash)
        if(NOT original_hash STREQUAL current_hash)
            list(APPEND errors "reject_invalid_source: changed the previous output")
        endif()
    else()
        list(APPEND errors "reject_invalid_source: deleted the previous output")
    endif()
else()
    list(APPEND errors "compile: output file missing")
endif()

# Глубина считается по элементам: текст внутри 256-го элемента допустим.
# Depth counts elements: text inside the 256th element is valid.
string(REPEAT "<Stack>" 254 open_stacks)
string(REPEAT "</Stack>" 254 close_stacks)
file(WRITE "${deep_source}" "<Window>${open_stacks}<Text>At the depth limit</Text>${close_stacks}</Window>")
run_case(compile_at_depth_limit 0 "${COMPILER_EXECUTABLE}" "${deep_source}" "${deep_compiled}")
file(REMOVE "${deep_source}")
run_case(load_at_depth_limit 0 "${LINT_EXECUTABLE}" "${deep_compiled}")
file(REMOVE "${deep_compiled}")

file(REMOVE "${source}" "${library}" "${compiled}" "${corrupt}")
if(errors)
    list(JOIN errors "\n" report)
    message(FATAL_ERROR "gran_compile CLI regression:\n${report}")
endif()

cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED LINT_EXECUTABLE OR NOT EXISTS "${LINT_EXECUTABLE}" OR NOT DEFINED TEST_DIRECTORY)
    message(FATAL_ERROR "Pass -DLINT_EXECUTABLE=<gran_lint> and -DTEST_DIRECTORY=<scratch directory>")
endif()

file(MAKE_DIRECTORY "${TEST_DIRECTORY}")
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef test_prefix)
set(valid "${TEST_DIRECTORY}/${test_prefix}-valid.xml")
set(name "${TEST_DIRECTORY}/${test_prefix}-name.xml")
set(contrast "${TEST_DIRECTORY}/${test_prefix}-contrast.xml")
set(size "${TEST_DIRECTORY}/${test_prefix}-size.xml")
set(unconstrained "${TEST_DIRECTORY}/${test_prefix}-unconstrained.xml")
set(assertion "${TEST_DIRECTORY}/${test_prefix}-assert.xml")
set(close_contrast "${TEST_DIRECTORY}/${test_prefix}-close.xml")
set(duplicate_key "${TEST_DIRECTORY}/${test_prefix}-duplicate-key.xml")
set(missing_ref "${TEST_DIRECTORY}/${test_prefix}-missing-ref.xml")
set(missing "${TEST_DIRECTORY}/${test_prefix}-missing.xml")

file(WRITE "${valid}" [=[<Window background="#ffffff" requireAccessibleName="true" minTargetSize="44"><Stack>
  <Text minTextContrast="4.5" color="#000000">High contrast</Text>
  <Button id="valid_target" text="Save" width="64" height="64"/>
</Stack>
</Window>]=])
file(WRITE "${name}" [=[<Window requireAccessibleName="true"><Input id="name_target"/></Window>]=])
file(WRITE "${unconstrained}" [=[<Window><Input id="unlabelled" width="12"/></Window>]=])
file(WRITE "${assertion}" [=[<Window><Button id="tiny" minTargetSize="40" width="12"/></Window>]=])
file(WRITE "${duplicate_key}" [=[<Window><Resources><Style name="repeated"/><Style name="repeated"/></Resources><Text/></Window>]=])
file(WRITE "${missing_ref}" [=[<Window><Text style="undefinedStyle">Text</Text></Window>]=])
file(WRITE "${close_contrast}" [=[<Window background="#ffffff" minTextContrast="1.0000001">
  <Text id="near_limit" color="#ffffff">White</Text>
</Window>]=])
file(WRITE "${contrast}" [=[<Window background="#ffffff" minTextContrast="4.5">
  <Text id="contrast_target" color="#cccccc">Low contrast</Text>
</Window>]=])
file(WRITE "${size}" [=[<Window minTargetSize="44">
  <Button id="size_target" text="Small" width="24" height="24"/>
</Window>]=])

# Проверяем фрагменты диагностики независимо от языка каталога.
# Check stable diagnostic fragments regardless of the message catalog language.
function(run_case label expected_status input)
    execute_process(COMMAND "${LINT_EXECUTABLE}" "${input}" ${ARGN}
        RESULT_VARIABLE status OUTPUT_VARIABLE output ERROR_VARIABLE diagnostic TIMEOUT 10 ENCODING UTF8)
    if(NOT "${status}" STREQUAL "${expected_status}")
        list(APPEND errors "${label}: expected status ${expected_status}, got ${status}\n${output}${diagnostic}")
    endif()
    set(errors "${errors}" PARENT_SCOPE)
    set(diagnostic "${diagnostic}" PARENT_SCOPE)
endfunction()

function(require_diagnostic label)
    foreach(fragment IN LISTS ARGN)
        string(FIND "${diagnostic}" "${fragment}" position)
        if(position EQUAL -1)
            list(APPEND errors "${label}: missing '${fragment}' in stderr\n${diagnostic}")
        endif()
    endforeach()
    set(errors "${errors}" PARENT_SCOPE)
endfunction()

run_case(valid 0 "${valid}")
if(NOT diagnostic STREQUAL "")
    list(APPEND errors "valid: unexpected stderr\n${diagnostic}")
endif()
run_case(previous_valid 0 "${valid}" --previous "${valid}")
run_case(no_declared_rules 0 "${unconstrained}")
run_case(name 1 "${name}")
require_diagnostic(name "${name}" "requireAccessibleName" "name_target")
run_case(contrast 1 "${contrast}")
require_diagnostic(contrast "${contrast}" "minTextContrast" "contrast_target")
run_case(close_contrast 1 "${close_contrast}")
require_diagnostic(close_contrast "near_limit" "1," "1.0000001")
run_case(size 1 "${size}")
require_diagnostic(size "${size}" "minTargetSize" "size_target" "44 × 44")
run_case(schema_assertion 1 "${assertion}")
require_diagnostic(schema_assertion "${assertion}" "minTargetSize" "/Window/Button")
run_case(schema_key 1 "${duplicate_key}")
require_diagnostic(schema_key "${duplicate_key}" "styleKey")
run_case(schema_keyref 1 "${missing_ref}")
require_diagnostic(schema_keyref "${missing_ref}" "styleRef")
run_case(previous 1 "${valid}" --previous "${missing}")
require_diagnostic(previous "${missing}")

file(REMOVE "${valid}" "${name}" "${contrast}" "${size}" "${unconstrained}" "${assertion}" "${close_contrast}")
file(REMOVE "${duplicate_key}" "${missing_ref}")
if(errors)
    list(JOIN errors "\n" report)
    message(FATAL_ERROR "gran_lint CLI regression:\n${report}")
endif()

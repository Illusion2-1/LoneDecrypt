add_executable(core_tests calendar_predictor_tests.cpp)
target_link_libraries(core_tests PRIVATE LoneDecrypt::Core)
target_compile_options(core_tests PRIVATE
    "$<$<CXX_COMPILER_ID:MSVC>:/W4;/permissive-;/Zc:__cplusplus;/utf-8>"
    "$<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>"
)
add_test(NAME core.unit COMMAND core_tests unit)
add_test(NAME core.history COMMAND core_tests history
    "${CMAKE_CURRENT_SOURCE_DIR}/data/nukaknights_history.csv")
set_tests_properties(core.unit PROPERTIES TIMEOUT 60)
# The full calendar sweep also runs under ASan/UBSan in local validation.
set_tests_properties(core.history PROPERTIES TIMEOUT 120)

find_package(Python3 QUIET COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME core.data_reproducible
        COMMAND "${Python3_EXECUTABLE}" "${PROJECT_SOURCE_DIR}/tools/update_calendar_data.py" --check)
endif()

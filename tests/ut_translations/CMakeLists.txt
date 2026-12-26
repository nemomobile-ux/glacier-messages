find_package(Qt6 COMPONENTS Test REQUIRED)

add_executable(ut_translations ut_translations.cpp)
target_compile_definitions(ut_translations PRIVATE TRANSLATIONS_DIR="${CMAKE_BINARY_DIR}")
target_link_libraries(ut_translations Qt6::Core Qt6::Test)
add_dependencies(ut_translations translations)
add_test(NAME ut_translations COMMAND ut_translations)

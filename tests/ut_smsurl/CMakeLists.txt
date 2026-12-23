find_package(Qt6 COMPONENTS Test REQUIRED)

add_executable(ut_smsurl ut_smsurl.cpp ${CMAKE_SOURCE_DIR}/src/smsurl.cpp)
target_include_directories(ut_smsurl PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(ut_smsurl Qt6::Core Qt6::Test)
add_test(NAME ut_smsurl COMMAND ut_smsurl)

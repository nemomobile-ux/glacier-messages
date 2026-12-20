add_executable(ut_messagesview main.cpp)
target_compile_definitions(ut_messagesview PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ut_messagesview Qt6::Gui Qt6::Qml Qt6::QuickTest)

add_test(NAME ut_messagesview COMMAND ut_messagesview)
set_tests_properties(ut_messagesview PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${CMAKE_CURRENT_SOURCE_DIR}/imports")

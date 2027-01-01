add_executable(ut_conversationpage main.cpp)
target_compile_definitions(ut_conversationpage PRIVATE QUICK_TEST_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(ut_conversationpage Qt6::Gui Qt6::Qml Qt6::QuickTest)

add_test(NAME ut_conversationpage COMMAND ut_conversationpage)
set_tests_properties(ut_conversationpage PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML_IMPORT_PATH=${CMAKE_CURRENT_SOURCE_DIR}/imports")

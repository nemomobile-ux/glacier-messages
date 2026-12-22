# messagesd with its own message history in the build folder; the modem is replaced by the test. Without a session bus
# the notifications fail at once instead of waiting 25 s for a notification server.
find_package(Qt6 COMPONENTS Test REQUIRED)

add_executable(ut_messagesd tst_messagesd.cpp ${CMAKE_SOURCE_DIR}/daemon/messageshandler.cpp)
target_include_directories(ut_messagesd PRIVATE ${CMAKE_SOURCE_DIR}/daemon)
target_link_libraries(ut_messagesd
        Qt6::Core
        Qt6::DBus
        Qt6::Test
        PkgConfig::QOFONO
        PkgConfig::NEMONOTIFICATIONS
        PkgConfig::COMMHISTORY)

add_test(NAME ut_messagesd COMMAND ut_messagesd)
set_tests_properties(ut_messagesd PROPERTIES
    ENVIRONMENT "XDG_DATA_HOME=${CMAKE_CURRENT_BINARY_DIR}/data;DBUS_SESSION_BUS_ADDRESS=disabled:")

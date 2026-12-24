# Scripted UI test: libglacierapp runs the steps of glacier-messages.steps in the app and saves the screenshots in
# build/screenshots, where the CI picks them up. The app runs in a new home folder with its own address book and
# message history, so the data of the user stays untouched. contacts.vcf: invented people of nemomobile-ux/nemo-data.
# The conversation list learns of a sent message over the session bus: dbus-run-session gives the app its own, without
# service activation (session-bus.conf).
find_package(Glacier 1.2.13 COMPONENTS App REQUIRED)

set(HOME ${CMAKE_CURRENT_BINARY_DIR}/home)
set(HOME_ENVIRONMENT HOME=${HOME} XDG_DATA_HOME=${HOME}/.local/share XDG_CONFIG_HOME=${HOME}/.config
    XDG_CACHE_HOME=${HOME}/.cache)

add_test(NAME ui_steps_home COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/prepare-home.sh ${HOME})
set_tests_properties(ui_steps_home PROPERTIES
    FIXTURES_SETUP ui_steps_home
    ENVIRONMENT "${HOME_ENVIRONMENT}")

add_test(NAME ui_steps COMMAND dbus-run-session --config-file=${CMAKE_CURRENT_SOURCE_DIR}/session-bus.conf --
    $<TARGET_FILE:glacier-messages>)
set_tests_properties(ui_steps PROPERTIES
    FIXTURES_REQUIRED ui_steps_home
    TIMEOUT 300
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;\
GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/glacier-messages.steps;\
GLACIER_TEST_DIR=${CMAKE_BINARY_DIR}/screenshots;${HOME_ENVIRONMENT}")

add_test(NAME ui_steps_sms_url COMMAND dbus-run-session --config-file=${CMAKE_CURRENT_SOURCE_DIR}/session-bus.conf --
    $<TARGET_FILE:glacier-messages> "sms:+420%20606-111-222?body=Hello%20there")
set_tests_properties(ui_steps_sms_url PROPERTIES
    FIXTURES_REQUIRED ui_steps_home
    TIMEOUT 300
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FORCE_STDERR_LOGGING=1;\
GLACIER_TEST_STEPS=${CMAKE_CURRENT_SOURCE_DIR}/glacier-messages-sms-url.steps;\
GLACIER_TEST_DIR=${CMAKE_BINARY_DIR}/screenshots;${HOME_ENVIRONMENT}")

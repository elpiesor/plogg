set(UI_TEST_SOURCES
    ${PROJECT_SOURCE_DIR}/plugins/pythonfilters.qrc
    ${CMAKE_CURRENT_SOURCE_DIR}/qtests_main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/logdata_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/logfiltereddata_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/crawlerwidget_test.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/highlightersdialog_test.cpp
)

if(NOT APPLE)
    LIST(APPEND UI_TEST_SOURCES  ${CMAKE_CURRENT_SOURCE_DIR}/mainwindow_test.cpp)
endif()

add_executable(plogg_itests ${UI_TEST_SOURCES} ${BACKWARD_ENABLE})

target_link_libraries(plogg_itests plogg_ui plogg_utils Catch2 Qt${QT_VERSION_MAJOR}::Test test_utils)
# The dialogs include the headers that are generated from their .ui files.
target_include_directories(plogg_itests PRIVATE ${CMAKE_BINARY_DIR}/src/ui/plogg_ui_autogen/include)
set_target_properties(plogg_itests PROPERTIES AUTOMOC ON AUTORCC ON)

add_backward(plogg_itests)

add_test(
    NAME plogg_itests
    COMMAND plogg_itests -platform offscreen
)

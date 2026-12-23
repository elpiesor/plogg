# Add test cpp file
add_executable(plogg_tests
    colorlabels_test.cpp
    linepositionarray_test.cpp
    patternmatcher_test.cpp
    tests_main.cpp
)

target_link_libraries(plogg_tests plogg_ui plogg_utils plogg_logging Catch2 Qt${QT_VERSION_MAJOR}::Test)
set_target_properties(plogg_tests PROPERTIES AUTOMOC ON)

add_test(
    NAME plogg_tests
    COMMAND plogg_tests -platform offscreen
)
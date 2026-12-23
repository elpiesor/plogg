find_package(QT NAMES Qt6 Qt5 COMPONENTS Test REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Test REQUIRED)

add_subdirectory(helpers)
add_subdirectory(unit)
add_subdirectory(ui)

add_dependencies(plogg_itests file_write_helper)

# The tests always run in portable mode and keep plogg.conf and plogg_session.conf
# next to their executable. Keep them out of the folder of plogg: there the files
# would switch plogg to portable mode too and reopen the windows of the tests.
# file_write_helper is started from the folder of plogg_itests.
set_target_properties(plogg_tests plogg_itests file_write_helper
                      PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/output/tests")
add_dependencies(ci_build plogg_tests plogg_itests)







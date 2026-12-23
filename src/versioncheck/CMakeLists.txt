add_library(
  plogg_versioncheck STATIC ${CMAKE_CURRENT_SOURCE_DIR}/include/versionchecker.h
                            ${CMAKE_CURRENT_SOURCE_DIR}/src/versionchecker.cpp
)

set_target_properties(plogg_versioncheck PROPERTIES AUTOMOC ON)

target_include_directories(plogg_versioncheck PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(
  plogg_versioncheck
  PUBLIC project_options
         project_warnings
         plogg_settings
         plogg_utils
         Qt${QT_VERSION_MAJOR}::Network
)

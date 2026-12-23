add_library(
  plogg_version STATIC ${CMAKE_CURRENT_SOURCE_DIR}/include/plogg_version.h
                       ${CMAKE_CURRENT_SOURCE_DIR}/src/plogg_version.cpp
)

target_include_directories(plogg_version PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(plogg_version PUBLIC project_options project_warnings Qt${QT_VERSION_MAJOR}::Core)

add_dependencies(plogg_version generate_version)

add_library(
  plogg_crash_handler STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/include/issuereporter.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/memory_info.h
  ${CMAKE_CURRENT_SOURCE_DIR}/src/issuereporter.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/memory_info.cpp
)

set_target_properties(plogg_crash_handler PROPERTIES AUTOMOC ON)

target_include_directories(plogg_crash_handler PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(
  plogg_crash_handler
  PUBLIC project_options
         project_warnings
         plogg_version
         plogg_utils
         tbb
         Qt${QT_VERSION_MAJOR}::Gui
         Qt${QT_VERSION_MAJOR}::Widgets
)

if(PLOGG_USE_LTO)
  set_property(TARGET plogg_crash_handler PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

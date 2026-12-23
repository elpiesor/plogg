add_library(
  plogg_filewatch STATIC ${CMAKE_CURRENT_SOURCE_DIR}/include/filewatcher.h
                         ${CMAKE_CURRENT_SOURCE_DIR}/src/filewatcher.cpp
)

set_target_properties(plogg_filewatch PROPERTIES AUTOMOC ON)

target_include_directories(plogg_filewatch PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(
  plogg_filewatch
  PUBLIC plogg_settings
         plogg_utils
         kdtoolbox
         efsw
)

if(PLOGG_USE_LTO)
  set_property(TARGET plogg_filewatch PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

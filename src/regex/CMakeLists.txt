add_library(
  plogg_regex STATIC
  ${CMAKE_CURRENT_SOURCE_DIR}/src/hsregularexpression.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/regularexpression.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/booleanevaluator.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/include/regularexpressionpattern.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/regularexpression.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/hsregularexpression.h
  ${CMAKE_CURRENT_SOURCE_DIR}/include/booleanevaluator.h
)
target_include_directories(plogg_regex PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(
  plogg_regex
  PUBLIC project_options
         project_warnings
         plogg_logging
         plogg_settings
         plogg_utils
         Qt${QT_VERSION_MAJOR}::Core
         robin_hood
         exprtk
)

if(PLOGG_USE_HYPERSCAN)
  target_link_libraries(plogg_regex PUBLIC plogg_hyperscan)
  target_compile_definitions(plogg_regex PUBLIC PLOGG_HAS_HS)
elseif(PLOGG_USE_VECTORSCAN)
  target_link_libraries(plogg_regex PUBLIC plogg_vectorscan)
  target_compile_definitions(plogg_regex PUBLIC PLOGG_HAS_HS)
endif()

if(PLOGG_USE_LTO)
  set_property(TARGET plogg_regex PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
endif()

set(sample "${PROJECT_SOURCE_DIR}/test/test.ncm")
add_executable(core_tests core.cpp)
target_link_libraries(core_tests PRIVATE ncmdump_core TagLib::tag)
add_test(NAME core COMMAND core_tests "${sample}")
add_test(NAME cli COMMAND ${CMAKE_COMMAND}
  "-DCLI=$<TARGET_FILE:ncmdump>" "-DSAMPLE=${sample}" "-DVERSION=${NCMDUMP_VERSION}"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/cli.cmake")
if(TARGET ncmdump_lib)
  add_executable(dll_tests dll.cpp)
  target_link_libraries(dll_tests PRIVATE ncmdump_lib)
  target_compile_features(dll_tests PRIVATE cxx_std_20)
  set_target_properties(dll_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
  add_test(NAME dll COMMAND dll_tests "${sample}")
endif()

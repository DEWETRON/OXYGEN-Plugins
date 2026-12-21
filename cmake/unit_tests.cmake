# Unit tests use cmake/mini_test.h: no external test framework is needed.

# add_plugin_test(<plugin name> <sources...>)
function(add_plugin_test name)
  add_executable(${name}.test ${ARGN})
  target_include_directories(${name}.test PRIVATE "${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
  add_test(NAME ${name} COMMAND ${name}.test)
endfunction()

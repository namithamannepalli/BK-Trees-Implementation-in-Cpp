cmake_minimum_required(VERSION 3.14)
project(BKTree VERSION 1.0.0 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# The library is header-only.
add_library(bktree INTERFACE)
target_include_directories(bktree INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(bktree INTERFACE cxx_std_17)

add_executable(bkLoad tools/bk_load.cpp)
add_executable(bkSearch tools/bk_search.cpp)
add_executable(test_bktree tests/test_bktree.cpp)

foreach(target bkLoad bkSearch test_bktree)
  target_link_libraries(${target} PRIVATE bktree)
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
  endif()
endforeach()

enable_testing()
add_test(NAME bktree COMMAND test_bktree)

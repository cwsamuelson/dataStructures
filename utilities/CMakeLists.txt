cmake_minimum_required(VERSION 3.21)
set(BASE_PROJECT ${PROJECT_NAME})
project(${BASE_PROJECT}_utilities LANGUAGES CXX)

find_package(error_support REQUIRED)

set(HEADERS
  header/base64.hh
  header/complex.hh
  header/environment.hh
  header/file_io/file_handling.hh
  #header/memory.hh
  header/roman.hh
  header/static_loops.hh
)
set(SOURCES
  source/environment.cc
  source/file_io.cc
  source/roman.cc
)

common_library(${PROJECT_NAME}
  ${HEADERS}
  ${SOURCES}
)

target_sources(${PROJECT_NAME}
  PUBLIC
  FILE_SET public_headers
  TYPE HEADERS
  BASE_DIRS header
  FILES ${HEADERS}
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC
  error_support::error_support
)

install(TARGETS ${PROJECT_NAME} FILE_SET public_headers)

enable_testing()
add_subdirectory(test)

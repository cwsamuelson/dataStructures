cmake_minimum_required(VERSION 3.21)
set(BASE_PROJECT ${PROJECT_NAME})
project(${BASE_PROJECT}_locking LANGUAGES CXX)

find_package(error_support REQUIRED)

set(HEADERS
  header/locking/latch.hh
  header/locking/light-mutex.hh
  header/locking/lock.hh
  header/locking/lockable.hh
  header/locking/mutex.hh
)
set(SOURCES
)

common_library(${PROJECT_NAME}
  INTERFACE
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
  INTERFACE
  error_support::error_support

  ${BASE_PROJECT}_core
)

install(TARGETS ${PROJECT_NAME} FILE_SET public_headers)

enable_testing()
add_subdirectory(test)

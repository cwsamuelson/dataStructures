set(BASE_PROJECT ${PROJECT_NAME})
project(${PROJECT_NAME}-coro LANGUAGES CXX)

find_package(cmake_scripts REQUIRED)
find_package(error_support REQUIRED)

set(HEADERS
  header/await-result.hh
  header/cancel-token.hh
  header/channel.hh
  header/context.hh
  header/fd-service.hh
  header/generator.hh
  header/get-cancel-token.hh
  header/get-context.hh
  header/join.hh
  header/promise-bases.hh
  header/race.hh
  header/sleeper.hh
  header/spawn.hh
  header/task.hh
)
set(SOURCES
  source/context.cc
  source/fd-service.cc
  source/get-cancel-token.cc
  source/get-context.cc
)

common_library(${PROJECT_NAME}
  ${SOURCES}
  ${HEADERS}

  SANITIZE
    LEAK
    ADDRESS
    UB
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC
  error_support::error_support
)

target_sources(${PROJECT_NAME}
  PUBLIC
  FILE_SET public_headers
  TYPE HEADERS
  BASE_DIRS header
  FILES ${HEADERS}
)

install(TARGETS ${PROJECT_NAME} FILE_SET public_headers)

add_subdirectory(demo)

enable_testing()
add_subdirectory(test)

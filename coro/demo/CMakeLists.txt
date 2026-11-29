set(BASE_PROJECT ${PROJECT_NAME})
project(${BASE_PROJECT}-demo LANGUAGES CXX)

find_package(cmake_scripts REQUIRED)
find_package(error_support REQUIRED)

set(SOURCES
  source/main.cc
)
set(HEADERS
)

common_executable(${PROJECT_NAME}
  ${SOURCES}
  ${HEADERS}

  # SANITIZE
  #   LEAK
  #   ADDRESS
  #   UB
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC
  error_support::error_support

  ${BASE_PROJECT}
)

target_sources(${PROJECT_NAME}
  PUBLIC
  FILE_SET public_headers
  TYPE HEADERS
  BASE_DIRS header
  FILES ${HEADERS}
)

install(TARGETS ${PROJECT_NAME} FILE_SET public_headers)

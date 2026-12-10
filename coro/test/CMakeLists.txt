set(BASE_PROJECT ${PROJECT_NAME})
project(${BASE_PROJECT}-test)

find_package(Catch2 REQUIRED)
find_package(rapidcheck REQUIRED)

common_test(${PROJECT_NAME}
  channel.cc
  concurrency.cc
  context.cc
  generator.cc
  join.cc
  sleeper.cc
  race.cc
  task.cc
)

target_link_libraries(${PROJECT_NAME}
  PUBLIC
  Catch2::Catch2WithMain
  rapidcheck::rapidcheck

  ${BASE_PROJECT}
)

enable_testing()
include(Catch)
catch_discover_tests(${PROJECT_NAME})

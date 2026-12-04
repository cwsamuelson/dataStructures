#include <context.hh>
#include <sleeper.hh>
#include <task.hh>

#include <catch2/catch_all.hpp>

using namespace flp;

Task<void> A1() {
  co_return;
}

Task<void> B1() {
  co_return;
}

TEST_CASE("`Coro`::Sleeper") {
}

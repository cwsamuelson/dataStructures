#include "task.hh"

#include <catch2/catch_all.hpp>

using namespace flp;

Task<void> no_result(bool& flag) {
  flag = true;
  co_return;
}

template<typename Type>
Task<Type> echo_result(const Type value) {
  co_return value;
}

Task<int> taskC() {
  static int i{4};
  i *= 2;
  co_return i;
}

Task<int> taskB() {
  static int i{-1};
  i += 6;
  co_return i;
}

Task<int> taskA() {
  co_return co_await taskB() + co_await taskC() + co_await taskB() + co_await taskC() + 2;
}

Task<void> throwing() {
  THROW("BOOOM");
  co_return;
}

Task<void> catch_throws(bool& flag) {
  CHECK_THROWS(co_await throwing());
  flag = true;
}

TEST_CASE("`Coro`::Task") {
  SECTION("Deferred execution") {
    bool flag = false;

    // running doesn't DO anything (lazy)
    auto handle = no_result(flag);
    CHECK(not flag);

    // but it can be run later on, through its handle
    handle();
    CHECK(flag);
  }

  SECTION("Produces a value") {
    auto handle = echo_result(42);
    CHECK(handle() == 42);
  }

  SECTION("Symmetric transfer") {
    CHECK(taskA()() == 42);
  }

  SECTION("Exceptions propagate") {
    bool flag = false;
    auto handle = catch_throws(flag);
    handle();
    CHECK(flag);
  }
}

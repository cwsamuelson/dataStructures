#include "generator.hh"

#include <catch2/catch_all.hpp>

using namespace flp;

Generator<int> generate_once(const int i = 42) {
  co_yield i;
}

Generator<int> generate_sequence(int value = 0, const int increment = 1) {
  while (true) {
    co_yield value;
    value += increment;
  }
}

Generator<int> generate_same(const int i = 42) {
  auto gen = generate_sequence(i, 0);
  while (true) {
    co_yield co_await gen;
  }
}

TEST_CASE("`Coro`::Generator") {
  SECTION("Single") {
    auto generator = generate_once();
    CHECK(generator() == 42);
  }

  SECTION("Sequence") {
    auto generator = generate_sequence();
    for (size_t i{}; i < 12; ++i) {
      CHECK(generator() == i);
    }
  }

  SECTION("Repeat") {
    auto generator = generate_same();
    for (size_t i{}; i < 12; ++i) {
      CHECK(generator() == 42);
    }
  }
}

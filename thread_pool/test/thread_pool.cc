#include <thread_pool.hh>

#include <catch2/catch_all.hpp>

#include <latch>

using namespace flp;

TEST_CASE("`ThreadPool`") {
  SECTION("Only one item gets to run") {
    ThreadPool pool(1);
    std::latch latch(1);

    int x{};
    pool.post([&x]{
      x = 42;
    });

    pool.post([&pool, &latch]{
      pool.stop();
      latch.count_down();
    });

    CHECK(x == 0);

    pool.run();

    latch.wait();

    CHECK(x == 42);
  }

  SECTION("Deferred execution") {
    ThreadPool pool(1);

    int x{};
    pool.post([&x]{ x = 42; });
    CHECK(x == 0);
  }
}

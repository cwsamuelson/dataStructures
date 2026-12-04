#include <context.hh>

#include <catch2/catch_all.hpp>

using namespace flp;

TEST_CASE("`Coro`::Context") {
  Context context;

  bool check = false;
  context.post([&check]{check = true;});
  CHECK(not check);

  // poll runs queued work
  context.poll();
  CHECK(check);

  // previous work is removed/isn't re-ran
  check = false;
  context.run();
  CHECK(not check);

  // run will also pick up queued work
  context.post([&check]{ check = true; });
  context.run();
  CHECK(check);
}

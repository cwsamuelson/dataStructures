#include <context.hh>
#include <get-context.hh>
#include <sleeper.hh>
#include <spawn.hh>
#include <task.hh>

#include <catch2/catch_all.hpp>

using namespace flp;

int a_flag = 0;
bool b_flag = false;

Task<void> A0() {
  using namespace std::chrono_literals;
  a_flag++;
  co_await Sleeper{co_await get_context(), 1s};
  a_flag++;
  co_return;
}

Task<void> B0() {
  // proves B ran while A sleeps
  b_flag = true;
  co_return;
}

TEST_CASE("`Coro`::Concurrency") {
  Context context;

  spawn(context, A0());
  CHECK(a_flag == 0);
  CHECK(not b_flag);

  context.poll();
  CHECK(a_flag == 1);
  CHECK(not b_flag);

  spawn(context, B0());
  CHECK(a_flag == 1);
  CHECK(not b_flag);

  context.run();
  CHECK(a_flag == 2);
  CHECK(b_flag);
}

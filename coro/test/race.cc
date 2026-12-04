#include "race.hh"

#include <context.hh>
#include <get-context.hh>
#include <sleeper.hh>
#include <spawn.hh>

#include <catch2/catch_all.hpp>

#include <chrono>

using namespace flp;
using namespace std::chrono_literals;

template<typename Type, typename Rep, typename Period>
Task<Type> race_(Type&& value, const std::chrono::duration<Rep, Period> time) {
  auto val = std::forward<Type>(value);
  co_await Sleeper{co_await get_context(), time};
  co_return std::move(val);
}

Task<int> raceA() {
  co_return co_await race_(1, 1s);
}

Task<int> raceB() {
  co_return co_await race_(2, 1s);
}

Task<int> raceC() {
  co_return co_await race_(3, 1s);
}

TEST_CASE("`Race`") {
  Context context;

  spawn(context, [] -> Task<void> {
    const auto winner = co_await race(raceA(), raceB(), raceC());

    CHECK(winner >= 1);
    CHECK(winner <= 3);
  }());

  context.run();
}

TEST_CASE("`Coro`::Context destroyed with pending sleep") {
  Context context;
  spawn(context, [] -> Task<void> {
    co_await Sleeper{co_await get_context(), 10s};
  }());
  context.poll();  // start the task so it suspends in the timer
}

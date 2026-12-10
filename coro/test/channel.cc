#include <channel.hh>
#include <context.hh>
#include <spawn.hh>
#include <task.hh>
#include <join.hh>

#include <catch2/catch_all.hpp>

using namespace flp;

Task<int> producer(Channel<int>&) {
  co_return 42;
}

Task<int> consumer(Channel<int>&) {
  co_return 42;
}

TEST_CASE("`Coro`::Channel") {
  Context context;
  Channel<int> channel;
  bool sentinel = false;
  bool start = false;

  spawn(context, [&start, &sentinel, &channel] -> Task<void> {
    start = true;
    co_await join(
      producer(channel),
      consumer(channel)
    );
    sentinel = true;
  }());

  context.run();

  CHECK(start);
  CHECK(sentinel);
}

// https://www.boost.org/doc/libs/latest/doc/html/boost_asio/example/cpp20/channels/mutual_exclusion_1.cpp
// https://www.boost.org/doc/libs/latest/doc/html/boost_asio/example/cpp20/channels/mutual_exclusion_2.cpp
// When a channel has buffer size of one, it effectively acts as a lock.  When
// channel buffer is empty, it is unlocked.  To lock it, send value into the
// channel.  If the channel is already locked, this will 'block' until it's
// released.  If it's unlocked, then the value is buffered, and you continue.
// To unlock it, simply 'receive' the data you buffered into the channel to
// lock it.
TEST_CASE("`Coro`::Channel::as mutex") {
}

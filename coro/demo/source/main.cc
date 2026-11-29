#include "context.hh"
#include "get-cancel-token.hh"
#include "get-context.hh"
#include "join.hh"
#include "promise-bases.hh"
#include "race.hh"
#include "sleeper.hh"
#include "spawn.hh"
#include "task.hh"

#include <chrono>
#include <print>
#include <type_traits>
#include <utility>

template<typename ...Args>
void println(std::format_string<Args...> format, Args&& ...args) {
  // std::println(std::move(format), std::forward<Args>(args)...);
}

flp::Task<void, void> things() {
  auto& context = co_await flp::get_context();

  println("things");

  co_await flp::Sleeper{context, std::chrono::seconds(0)};
}

flp::Task<void, int> generate() {
  auto& context = co_await flp::get_context();

  println("generate top");

  size_t i{};
  while (true) {
    println("generate iteration: {}", i);
    co_yield i++;
    co_await flp::Sleeper{context, std::chrono::seconds(1)};
    co_await things();
  }
  println("generate bottom");
}

template<typename ...Args>
flp::Task<int> coroutine(Args&& ...args) {
  auto& context = co_await flp::get_context();

  println("Coroutine sleep start");

  co_await flp::Sleeper{context, std::chrono::seconds(1)};

  co_await flp::Sleeper{context, std::chrono::seconds(0)};

  println("Coroutine sleeping done");

  auto gen = generate();

  for (size_t i{}; i < 12; ++i) {
    println("Coroutine loop");
    std::println("{} - {}", i, co_await gen);
  }

  co_return 42;
}

flp::Task<void> secondary() {
  auto& context = co_await flp::get_context();

  println("Extra work 1");
  co_await flp::Sleeper{context, std::chrono::seconds(5)};
  println("Extra work 2");
  co_await flp::Sleeper{context, std::chrono::seconds(5)};
  println("Extra work 3");
  co_await flp::Sleeper{context, std::chrono::seconds(5)};
  println("Extra work 4");

  co_return;
}

flp::Task<int> produce(const int i) {
  co_return i;
}

flp::Task<int> produce() {
  co_return co_await produce(42);
}

flp::Task<void> consume() {
  std::println("consumed: {}", co_await produce());
}

flp::Task<int> racer() {
  int i{12};
  co_return co_await flp::race(produce(i++), produce(i++), produce(i++), produce(i++));
}

flp::Task<void> race_test() {
  const auto& token = co_await flp::get_cancel_token();
  std::println("winner: {}", co_await racer());
}

flp::Task<std::tuple<int, int, int, int>> joiner() {
  int i{5};
  co_return co_await flp::join(produce(i++), produce(i++), produce(i++), produce(i++));
}

flp::Task<void> join_test() {
  std::println("joined: {}", co_await joiner());
}

int main() {
  flp::Context context;
  spawn(context, coroutine());
  spawn(context, secondary());
  spawn(context, consume());
  spawn(context, join_test());
  spawn(context, race_test());

  context.run();
}

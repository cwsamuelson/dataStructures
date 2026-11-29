#pragma once

#include "context.hh"
#include "fd-service.hh"

#include <chrono>
#include <coroutine>

namespace flp {

struct Sleeper {
  Context& context;
  std::chrono::steady_clock::duration duration;
};

inline auto operator co_await(const Sleeper& sleeper) {
  struct Awaitable {
    Context& context;
    std::chrono::steady_clock::time_point init_point;
    std::chrono::steady_clock::duration duration;

    bool await_ready() const {
      return std::chrono::steady_clock::now() > init_point + duration;
    }

    void await_suspend(std::coroutine_handle<> handle) {
      auto& service = context.get_service<FDService>();
      service.register_fd(duration, handle);
    }

    void await_resume() const {
    }
  };

  return Awaitable {
    .context = sleeper.context,
    .init_point = std::chrono::steady_clock::now(),
    .duration = sleeper.duration,
  };
}

}

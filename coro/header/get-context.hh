#pragma once

#include "context.hh"

#include <coroutine>

namespace flp {

struct GetContext {
  struct Promise;
  using promise_type = Promise;

  struct Promise {
    Context* context;

    GetContext get_return_object() noexcept;
    std::suspend_never initial_suspend() noexcept;
    std::suspend_never final_suspend() noexcept;
    void return_void() noexcept;
    void unhandled_exception();
  };

  Context* context{nullptr};

  bool await_ready() const noexcept;

  template<typename Promise>
  auto await_suspend(std::coroutine_handle<Promise> hnd) noexcept {
    context = hnd.promise().context;
    return hnd;
  }

  Context& await_resume() const noexcept;
};

GetContext get_context();

}

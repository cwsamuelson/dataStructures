#pragma once

#include "await-result.hh"
#include "context.hh"
#include "get-context.hh"
#include "promise-bases.hh"
#include "task.hh"

#include <coroutine>
#include <memory>
#include <optional>
#include <tuple>
#include <variant>
#include <vector>

namespace flp {

struct RaceChild {
  struct Promise;
  using promise_type = Promise;
  using Handle = std::coroutine_handle<Promise>;

  struct Promise {
    Context* context;
    std::exception_ptr exception;

    RaceChild get_return_object() noexcept {
      return { Handle::from_promise(*this) };
    }

    std::suspend_always initial_suspend() noexcept {
      return {};
    }

    std::suspend_never final_suspend() noexcept {
      return {};
    }

    void unhandled_exception() noexcept {
      exception = std::current_exception();
    }

    void return_void() {}
  };

  Handle handle;
};

// Outlives the parent: losing children keep running (and finish) after the
// winner has resumed the parent, so everything they touch lives here.
template<typename Result>
struct RaceShared {
  Result result;
  bool flag{};
};

template<size_t Index, typename Task, typename Shared>
RaceChild race_child(Task task, std::coroutine_handle<> parent, std::shared_ptr<Shared> shared) {
  auto& context = co_await get_context();

  auto value = co_await task;

  if (not shared->flag) {
    shared->flag = true;

    if constexpr (requires { shared->result.template emplace<Index>(std::move(value)); }) {
      shared->result.template emplace<Index>(std::move(value));
    } else {
      shared->result.emplace(std::move(value));
    }

    context.post(parent);
  }
}

template<size_t Index, typename Task, typename Shared>
void race_post_helper(Context& context, Task& task, std::coroutine_handle<> parent, const std::shared_ptr<Shared>& shared) {
  auto child = race_child<Index>(std::move(task), parent, shared);
  child.handle.promise().context = &context;
  context.post(child.handle);
}

template<typename Shared, typename ...Handles>
struct RaceAllDone {
  Context& context;
  std::shared_ptr<Shared> shared;
  std::tuple<Handles...> handles;

  bool await_ready() noexcept {
    return false;
  }

  template<typename Promise>
  void await_suspend(std::coroutine_handle<Promise> parent) noexcept {
    parent.promise().context = &context;

    [this, parent]<size_t... Ints>(std::index_sequence<Ints...>) {
      (race_post_helper<Ints>(context, std::get<Ints>(handles), parent, shared), ...);
    } (std::index_sequence_for<Handles...>{});
  }

  void await_resume() noexcept {}
};

// 'when_any'
template<typename First, typename ...Handles>
  requires (std::same_as<AwaitResult<First>, AwaitResult<Handles>> && ...)
Task<AwaitResult<First>>
race(First first, Handles ...handles) {
  using Shared = RaceShared<std::optional<AwaitResult<First>>>;
  auto shared = std::make_shared<Shared>();

  co_await RaceAllDone<Shared, First, Handles...> {
    .context = co_await get_context(),
    .shared = shared,
    .handles = std::make_tuple(std::move(first), std::move(handles)...),
  };

  co_return std::move(shared->result.value());
}

template<typename First, typename ...Handles>
  requires (not (std::same_as<AwaitResult<First>, AwaitResult<Handles>> && ...))
Task<std::variant<AwaitResult<First>, AwaitResult<Handles>...>>
race(First first, Handles ...handles) {
  using Shared = RaceShared<std::variant<AwaitResult<First>, AwaitResult<Handles>...>>;
  auto shared = std::make_shared<Shared>();

  co_await RaceAllDone<Shared, First, Handles...> {
    .context = co_await get_context(),
    .shared = shared,
    .handles = std::make_tuple(std::move(first), std::move(handles)...),
  };

  co_return std::move(shared->result);
}

}

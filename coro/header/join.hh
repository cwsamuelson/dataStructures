#pragma once

#include "await-result.hh"
#include "get-context.hh"
#include "promise-bases.hh"
#include "task.hh"

#include <coroutine>
#include <vector>

namespace flp {

struct JoinChild {
  struct Promise;
  using promise_type = Promise;
  using Handle = std::coroutine_handle<Promise>;

  struct Promise {
    Context* context;
    std::exception_ptr exception;

    JoinChild get_return_object() noexcept {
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

template<size_t Index, typename Task, typename State>
JoinChild join_child(Task&& task, auto parent, State& state, size_t& counter) {
  auto& context = co_await get_context();

  std::get<Index>(state) = co_await std::forward<Task>(task);

  if (++counter == std::tuple_size<State>{}) {
    context.post(parent);
  }
}

template<auto Int>
void join_post_helper(auto& context, auto& handle, auto& parent, auto& state, auto& counter) {
  auto child = join_child<Int>(handle, parent, state, counter);
  child.handle.promise().context = &context;
  context.post(child.handle);
}

template<typename ...Handles>
struct JoinAllDone {
  Context& context;
  std::tuple<AwaitResult<Handles>...>& state;
  std::tuple<Handles...> handles;
  size_t counter{};

  bool await_ready() noexcept {
    return false;
  }

  template<typename Promise>
  void await_suspend(std::coroutine_handle<Promise> parent) noexcept {
    parent.promise().context = &context;

    [this, parent]<size_t... Ints>(std::index_sequence<Ints...>) {
      (join_post_helper<Ints>(context, std::get<Ints>(handles), parent, state, counter), ...);
    } (std::index_sequence_for<Handles...>{});
  }

  void await_resume() noexcept {}
};

// 'when_all'
template<typename ...Handles>
Task<std::tuple<AwaitResult<Handles>...>>
join(Handles&& ...handles) {
  std::tuple<AwaitResult<Handles>...> state;
  co_await JoinAllDone<Handles...> {
    .context = co_await get_context(),
    .state = state,
    .handles = std::make_tuple(std::forward<Handles>(handles)...),
  };

  co_return std::move(state);
}

}

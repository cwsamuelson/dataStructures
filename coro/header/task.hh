#pragma once

#include "context.hh"
#include "promise-bases.hh"

#include <concepts>
#include <coroutine>
#include <optional>
#include <stdexcept>
#include <utility>

namespace flp {

template<typename ReturnType, typename YieldType = void>
struct Task {
  struct Promise;
  using promise_type = Promise;
  using Handle = std::coroutine_handle<Promise>;

  // If YieldType is given, then we are primarily a generator
  // Otherwise we'll directly produce the return result.
  using AwaitResult = std::conditional_t<
    not std::same_as<YieldType, void>,
    YieldType,
    ReturnType
  >;

  // When ReturnType and YieldType are both void, non-awaiting operations can
  // be made bool.  operator() reports whether it resumed and ovalue reports
  // whether it's completed
  static constexpr bool ValuelessTask = std::same_as<AwaitResult, void>;
  using StepResult = std::conditional_t<ValuelessTask, bool, AwaitResult>;
  using OptionalResult = std::conditional_t<ValuelessTask, bool, std::optional<AwaitResult>>;

  struct Promise : PromiseReturn<ReturnType>, PromiseYield<YieldType> {
    Context* context;
    std::exception_ptr exception;

    Task get_return_object() noexcept {
      return { Handle::from_promise(*this) };
    }

    std::suspend_always initial_suspend() noexcept {
      return {};
    }

    auto final_suspend() noexcept {
      struct FinalAwaiter {
        std::coroutine_handle<> continuation;

        bool await_ready() noexcept {
          return false;
        }

        std::coroutine_handle<> await_suspend(std::coroutine_handle<>) noexcept {
          return continuation ? continuation : std::noop_coroutine();
        }

        void await_resume() noexcept {}
      };

      return FinalAwaiter{PromiseBase::continuation};
    }

    void unhandled_exception() noexcept {
      exception = std::current_exception();
    }
  };

  Task(Handle hnd)
    : handle(hnd)
  {}

  Task(const Task&) = delete;
  Task(Task&& task) noexcept
    : handle(std::exchange(task.handle, {}))
  {}

  Task& operator=(const Task&) = delete;
  Task& operator=(Task&& task) noexcept {
    if (this != &task) {
      if (handle) {
        handle.destroy();
      }

      handle = std::exchange(task.handle, {});
    }

    return *this;
  }

  ~Task() {
    if (handle) {
      handle.destroy();
    }
  }

  bool await_ready() {
    return false;
  }

  template<typename Promise>
  auto await_suspend(std::coroutine_handle<Promise> caller) noexcept {
    handle.promise().context = caller.promise().context;
    handle.promise().continuation = caller;
    return handle;
  }

  AwaitResult await_resume() const {
    auto& promise = handle.promise();

    if (promise.exception != nullptr) {
      std::rethrow_exception(promise.exception);
    }

    if constexpr (not std::same_as<YieldType, void>) {
      return std::move(promise.template PromiseYield<YieldType>::value.value());
    } else if constexpr (not std::same_as<ReturnType, void>) {
      return std::move(promise.template PromiseReturn<ReturnType>::value.value());
    }
  }

  // template<typename Arg>
  // Awaitable operator()(Arg&& arg) {
  //   return {};
  // }

  [[nodiscard]]
  std::coroutine_handle<Promise> release() {
    return std::exchange(handle, {});
  }

  StepResult operator()() {
    if (handle and not handle.done()) {
      handle.resume();

      auto& promise = handle.promise();

      if constexpr (not std::same_as<YieldType, void>) {
        return std::move(promise.template PromiseYield<YieldType>::value.value());
      } else if constexpr (not std::same_as<ReturnType, void>) {
        return std::move(promise.template PromiseReturn<ReturnType>::value.value());
      } else {
        return true;
      }
    } else if constexpr (ValuelessTask) {
      return false;
    } else {
      THROW("Resuming completed task, or one with no handle");
    }
  }

  [[nodiscard]]
  explicit
  operator bool() const {
    return static_cast<bool>(handle) and not handle.done();
  }

  [[nodiscard]]
  AwaitResult operator*() const {
    return value();
  }

  [[nodiscard]]
  AwaitResult operator*() {
    return value();
  }

  [[nodiscard]]
  AwaitResult value() const {
    auto& promise = handle.promise();

    if constexpr (not std::same_as<YieldType, void>) {
      return promise.template PromiseYield<YieldType>::value.value();
    } else if constexpr (not std::same_as<ReturnType, void>) {
      return promise.template PromiseReturn<ReturnType>::value.value();
    }
  }

  [[nodiscard]]
  AwaitResult value() {
    auto& promise = handle.promise();

    if constexpr (not std::same_as<YieldType, void>) {
      return std::move(promise.template PromiseYield<YieldType>::value.value());
    } else if constexpr (not std::same_as<ReturnType, void>) {
      return std::move(promise.template PromiseReturn<ReturnType>::value.value());
    }
  }

  [[nodiscard]]
  OptionalResult ovalue() const {
    auto& promise = handle.promise();

    if constexpr (not std::same_as<YieldType, void>) {
      return promise.template PromiseYield<YieldType>::value;
    } else if constexpr (not std::same_as<ReturnType, void>) {
      return promise.template PromiseReturn<ReturnType>::value;
    } else {
      return handle.done();
    }
  }

  [[nodiscard]]
  OptionalResult ovalue() {
    auto& promise = handle.promise();

    if constexpr (not std::same_as<YieldType, void>) {
      return std::move(promise.template PromiseYield<YieldType>::value);
    } else if constexpr (not std::same_as<ReturnType, void>) {
      return std::move(promise.template PromiseReturn<ReturnType>::value);
    } else {
      return handle.done();
    }
  }

  void set_context(Context& context) {
    handle.promise().context = &context;
  }

  Handle handle;
};

}

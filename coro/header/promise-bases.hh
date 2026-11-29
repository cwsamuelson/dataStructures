#pragma once

#include <concepts>
#include <coroutine>
#include <optional>

namespace flp {

struct PromiseBase {
  std::coroutine_handle<> continuation;
};

template<typename Type>
struct PromiseReturn : virtual PromiseBase {
  std::optional<Type> value;

  template<typename PType>
  void return_value(PType&& val) noexcept {
    value.emplace(std::forward<PType>(val));
  }
};

template<>
struct PromiseReturn<void> : virtual PromiseBase {
  void return_void() noexcept {}
};

template<typename Type>
struct PromiseYield : virtual PromiseBase {
  std::optional<Type> value;

  template<std::convertible_to<Type> From>
  auto yield_value(From&& from) {
    struct Awaiter {
      std::coroutine_handle<> continuation;

      bool await_ready() noexcept {
        return false;
      }

      std::coroutine_handle<> await_suspend(std::coroutine_handle<>) noexcept {
        return continuation ? continuation : std::noop_coroutine();
      }

      void await_resume() noexcept {}
    };

    value.emplace(std::forward<From>(from));
    return Awaiter{continuation};
  }
};

template<>
struct PromiseYield<void> : virtual PromiseBase {
};

}

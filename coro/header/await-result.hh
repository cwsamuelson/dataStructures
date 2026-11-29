#pragma once

#include <utility>

namespace flp {

template<typename Type>
concept AwaitByMember = requires(Type&& awaiter) {
  std::forward<Type>(awaiter).operator co_await();
};

template<typename Type>
concept AwaitByFree = requires(Type&& awaiter) {
  operator co_await(std::forward<Type>(awaiter));
};

template<typename Type>
constexpr
decltype(auto) get_awaiter(Type&& awaiter) {
  if constexpr (AwaitByMember<Type>) {
    return std::forward<Type>(awaiter).operator co_await();
  } else if constexpr (AwaitByFree<Type>) {
    return operator co_await(std::forward<Type>(awaiter));
  } else {
    return std::forward<Type>(awaiter);
  }
}

template<typename Type>
using AwaitResult = decltype(get_awaiter(std::declval<Type>()).await_resume());

}

#pragma once

#include <core/attributes.hh>

#include <type_traits>

namespace flp {

// https://github.com/lefticus/tools/blob/main/include/lefticus/tools/forwarding_ref.hpp
template<typename Type>
struct [[nodiscard]] ForwardRef {
  using Pointer = std::add_pointer_t<std::remove_reference_t<Type>>;
  using Reference = Type;

  ForwardRef(ForwardRef&&) = delete;
  ForwardRef(const ForwardRef&) = delete;
  ForwardRef& operator=(ForwardRef&&) = delete;
  ForwardRef& operator=(const ForwardRef&) = delete;

  [[nodiscard]]
  constexpr
  ForwardRef(Reference ref FLP_LIFETIMEBOUND) noexcept
    : pointer(&ref)
  {}

  [[nodiscard]]
  constexpr
  operator Reference() noexcept FLP_LIFETIMEBOUND {
    return static_cast<Type>(*pointer);
  }

  Pointer pointer;
};

template<typename Type>
ForwardRef(Type&&) -> ForwardRef<Type&&>;

}

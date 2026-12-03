#pragma once

#include <core/attributes.hh>

#include <type_traits>
#include <utility>

namespace flp {

// https://github.com/lefticus/tools/blob/main/include/lefticus/tools/moving_ref.hpp
template<typename Type>
concept Movable =
      std::is_move_constructible_v<Type>
  and std::is_move_assignable_v<Type>
  and not std::is_const_v<Type>
  and not std::is_pointer_v<Type>
  and not std::is_reference_v<Type>
;

template<Movable Type>
struct [[nodiscard]] MoveRef {
  using Pointer = std::add_pointer_t<Type>;
  using Reference = std::add_rvalue_reference_t<Type>;

  MoveRef() = FLP_DELETE_BECAUSE("Can't have an empty reference");
  MoveRef(MoveRef&&) = FLP_DELETE_BECAUSE("Moving a reference");
  MoveRef(const MoveRef&) = FLP_DELETE_BECAUSE("copying a move reference???");
  MoveRef& operator=(MoveRef&&) = FLP_DELETE_BECAUSE("Moving a reference");
  MoveRef& operator=(const MoveRef&) = FLP_DELETE_BECAUSE("copying a move reference???");

  MoveRef(const Type&) = FLP_DELETE_BECAUSE("MoveRef is only to be used with rvalue references");

  [[nodiscard]]
  constexpr
  explicit
  MoveRef(Reference val FLP_LIFETIMEBOUND) noexcept
    : value(&val)
  {}

  [[nodiscard]]
  constexpr
  operator Reference() noexcept FLP_LIFETIMEBOUND {
    return std::move(*value);
  }

  Type* value;
};

}

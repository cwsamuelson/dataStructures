#pragma once

#include <core/aligned-buffer.hh>

#include <error_help.hh>

#include <core/maybe_const.hh>
#include <core/normal_iterator.hh>
#include <core/traits.hh>

#include <algorithm>
#include <memory>
#include <numbers>
#include <utility>

namespace flp {

template<typename Type>
class Vector {
public:
  using value_type      = Type;
  using pointer         = value_type*;
  using reference       = value_type&;
  using const_pointer   = const value_type*;
  using const_reference = const value_type&;
  using size_type       = size_t;

private:
  using Buffer = std::unique_ptr<AlignedTypeBuffer<value_type>[]>;
  Buffer buffer;
  size_type current_size {};
  size_type current_capacity {};

  static Buffer create_buffer(const size_type element_count) {
    return Buffer { new AlignedTypeBuffer<value_type>[element_count] };
  }

  static size_type next_capacity(const size_type current, const size_type required) {
    const auto grown_size = static_cast<size_type>(static_cast<float>(current) * std::numbers::phi_v<float>);
    return std::max({required, grown_size, size_type{4}});
  }

  void ensure_size(const size_type ensured_size) {
    if (ensured_size > current_capacity) {
      reserve(next_capacity(current_capacity, ensured_size));
    }

    VERIFY(current_capacity >= ensured_size,
           "Insufficient capacity available ({}).  Required: {}",
           current_capacity,
           ensured_size);
  }

  // This function is essentially just to help public functions return
  // const-correct references to member elements
  template<typename Self>
  auto& element(this Self&& self, const size_type index) noexcept {
    using Slot = MaybeConst<AlignedTypeBuffer<value_type>, IsConst<Self>>;
    return static_cast<Slot&>(self.buffer[index]).get();
  }

  void adopt(Buffer new_buffer, const size_type new_capacity) {
    for (size_type i {}; i < current_size; ++i) {
      new_buffer[i].construct(std::move(buffer[i].get()));
      buffer[i].destruct();
    }
    buffer = std::move(new_buffer);
    current_capacity = new_capacity;
  }

public:
  Vector() noexcept = default;

  Vector(const Vector& other) {
    reserve(other.size());
    for (const auto& element : other) {
      push_back(element);
    }
  }

  Vector(Vector&& other) noexcept(std::is_nothrow_move_constructible_v<value_type>)
    : buffer(std::exchange(other.buffer, nullptr))
    , current_size(std::exchange(other.current_size, 0))
    , current_capacity(std::exchange(other.current_capacity, 0))
  {}

  Vector& operator=(const Vector& other) {
    if (this != &other) {
      clear();
      reserve(other.size());

      for (const auto& element : other) {
        push_back(element);
      }
    }

    return *this;
  }

  Vector& operator=(Vector&& other) noexcept(std::is_nothrow_move_constructible_v<value_type>) {
    if (this != &other) {
      clear();
      reserve(other.size());

      buffer = std::exchange(other.buffer, nullptr);
      current_size = std::exchange(other.current_size, 0);
      current_capacity = std::exchange(other.current_capacity, 0);
    }

    return *this;
  }

  ~Vector() noexcept(std::is_nothrow_destructible_v<value_type>) {
    clear();
  }

  Vector(const size_type capacity) noexcept(noexcept(reserve(size_type{}))) {
    reserve(capacity);
  }

  Vector(const_reference val, size_type count) noexcept(noexcept(reserve(size_type{}))) {
    reserve(count);
    while (count-- > 0) {
      push_back(val);
    }
  }

  template<typename inputIter /*, typename = requireInputIter<inputIter>*/>
  Vector(inputIter first, inputIter last) {
    /*if constexpr (contiguous iterator?) {
      reserve(last - first);
    }*/

    for (; first != last; ++first) {
      push_back(*first);
    }
  }

  [[nodiscard]]
  decltype(auto) operator[](this auto&& self, const size_type index) {
    VERIFY(index < self.size(), "Index ({}) beyond bounds ({})", index, self.size());
    return self.element(index);
  }

  // deliberately excluding this
  // bounds safe by default
  /*[[nodiscard]]
  decltype(auto) at(this auto&& self, const size_type index) {
  }*/

  [[nodiscard]]
  decltype(auto) front(this auto&& self) {
    VERIFY(not self.empty(), "Accessing front element, but no data allocated");
    return self.element(0);
  }

  [[nodiscard]]
  decltype(auto) back(this auto&& self) {
    VERIFY(not self.empty(), "Accessing back element, but no data allocated");
    return self.element(self.size() - 1);
  }

  reference push_back(const_reference data) {
    return emplace_back(data);
  }

  reference push_back(value_type&& data) {
    return emplace_back(std::move(data));
  }

  template<typename... Args>
    requires std::is_constructible_v<value_type, Args...>
  reference emplace_back(Args&&... args) {
    // protect argument aliasing
    // `v.push_back(v.front());`
    if (current_size == current_capacity) {
      const auto new_capacity = next_capacity(current_capacity, current_size + 1);
      auto new_buffer = create_buffer(new_capacity);

      new_buffer[current_size].construct(std::forward<Args>(args)...);
      adopt(std::move(new_buffer), new_capacity);
    } else {
      buffer[current_size].construct(std::forward<Args>(args)...);
    }

    return buffer[current_size++].get();
  }

  void pop_back() {
    VERIFY(not empty(), "Popping element from empty container.");

    auto& aligned_buffer = buffer[size() - 1];
    aligned_buffer.destruct();
    --current_size;
  }

  void clear() noexcept(std::is_nothrow_destructible_v<value_type>) {
    while (not empty()) {
      pop_back();
    }
  }

  [[nodiscard]]
  bool empty() const noexcept {
    return size() == 0;
  }

  [[nodiscard]]
  size_type size() const noexcept {
    return current_size;
  }

  [[nodiscard]]
  size_type capacity() const noexcept {
    return current_capacity;
  }

  void resize(const size_type count_target)
    requires std::is_default_constructible_v<value_type>
  {
    reserve(count_target);

    while (size() < count_target) {
      emplace_back();
    }

    while (size() > count_target) {
      pop_back();
    }
  }

  void resize(const size_type count_target, const_reference value)
    requires std::is_copy_constructible_v<value_type>
  {
    reserve(count_target);

    while (size() < count_target) {
      push_back(value);
    }

    while (size() > count_target) {
      pop_back();
    }
  }

  void reserve(const size_type new_capacity) {
    if (new_capacity <= current_capacity) {
      return;
    }
    adopt(create_buffer(new_capacity), new_capacity);
  }

  void shrink_to_fit() {
    adopt(create_buffer(current_size), current_size);
  }

  //using iterator = normal_iterator<value_type, Vector>;
  using iterator = pointer;
  using const_iterator = const_pointer;
  template<bool IsConst>
  using maybe_iterator = MaybeConst<value_type, IsConst>*;

  [[nodiscard]]
  auto begin(this auto&& self) noexcept {
    using iter = maybe_iterator<IsConst<decltype(self)>>;

    if (self.empty()) {
      return iter{nullptr};
    }

    return iter{&self.buffer.get()->get()};
  }

  [[nodiscard]]
  auto end(this auto&& self) noexcept {
    using iter = maybe_iterator<IsConst<decltype(self)>>;

    if (self.empty()) {
      return iter{nullptr};
    }

    return iter{&self.buffer.get()->get() + self.current_size};
  }

  [[nodiscard]]
  auto cbegin() const noexcept {
    return begin();
  }

  [[nodiscard]]
  auto cend() const noexcept {
    return end();
  }

  [[nodiscard]]
  auto rbegin(this auto&& self) noexcept;

  [[nodiscard]]
  auto rend(this auto&& self) noexcept;

  [[nodiscard]]
  auto crbegin() const noexcept {
    return rbegin();
  }

  [[nodiscard]]
  auto crend() const noexcept {
    return rend();
  }
};

static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<const Vector<int>&>()[0])>>);

} // namespace flp

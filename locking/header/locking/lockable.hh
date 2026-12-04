#pragma once

namespace flp {

template<typename Type>
concept Lockable = requires(Type mutex) {
  { mutex.lock() };
  { mutex.unlock() };
};

}

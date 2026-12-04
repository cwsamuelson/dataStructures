#pragma once

namespace flp {

struct SpinMutex {
  void lock() {}
  void unlock() {}
  bool try_lock() {
    return false;
  }
};

} // namespace flp

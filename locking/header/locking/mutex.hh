#pragma once

namespace flp {

struct Mutex {
  void lock() {}
  void unlock() {}
  bool try_lock() {
    return false;
  }
};

} // namespace flp

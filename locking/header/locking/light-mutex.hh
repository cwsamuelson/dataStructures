#pragma once

#include "locking/lockable.hh"

#include <error_help.hh>

#include <atomic>

namespace flp {

struct LightMutex {
  std::atomic<bool> state{false};

  void lock() {
    while (not try_lock()) {
      state.wait(false);
    }
  }

  void unlock() {
    // not actually critical for the mutex itself, so maybe inappropriate
    VERIFY(state.load(), "Unlocking an unlocked mutex; state corrupted");

    bool expected{true};
    while (not state.compare_exchange_strong(expected, false)) {
      state.wait(true);
    }
  }

  bool try_lock() {
    bool expected{false};
    return state.compare_exchange_strong(expected, true);
  }

  bool locked() {
    return state.load();
  }
};

static_assert(Lockable<LightMutex>);

using FastMutex = LightMutex;

}

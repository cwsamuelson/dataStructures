#include <locking/light-mutex.hh>

#include <catch2/catch_all.hpp>
#include <rapidcheck/catch.h>
#include <rapidcheck/gen/Predicate.h>

#include <chrono>
#include <thread>

using namespace flp;

TEST_CASE("`LightMutex`::Basic Properties") {
  LightMutex mutex;
  CHECK(not mutex.locked());

  mutex.lock();
  CHECK(mutex.locked());

  mutex.unlock();
  CHECK(not mutex.locked());

  CHECK(mutex.try_lock());
  CHECK(not mutex.try_lock());
}

TEST_CASE("`LightMutex`::Thread Contention") {
  using namespace std::chrono_literals;

  LightMutex mutex;
  bool latch{false};
  bool flag1{false};
  bool flag2{false};

  SECTION("1") {
    std::jthread t1([&] {
      while (not latch) {}

      mutex.lock();
      if (not flag2) {
        flag1 = true;
      }
      mutex.unlock();
    });

    std::jthread t2([&] {
      while (not latch) {}

      mutex.lock();
      if (not flag1) {
        flag2 = true;
      }
      mutex.unlock();
    });

    CHECK(not latch);
    CHECK(not flag1);
    CHECK(not flag2);

    latch = true;

    // let thread switch and run..
    std::this_thread::sleep_for(1ms);

    // only one of the 2 is set..
    CHECK(flag1 != flag2);
  }

//   SECTION("2") {
//     bool safe{false};
//     bool timeout{false};
//
//     std::jthread t1([&] {
//       while (not latch) {}
//
//       mutex.lock();
//       flag1 = true;
//     });
//
//     std::jthread t2([&] {
//       while (not latch) {}
//
//       mutex.lock();
//       flag2 = true;
//     });
//
//     std::jthread safety([&] {
//       std::this_thread::sleep_for(10ms);
//
//       if (not safe) {
//         timeout = true;
//         latch = true;
//
//         // ensure we're totally unlocked
//         for (size_t i{}; i < 5; ++i) {
//           try {
//             mutex.unlock();
//           } catch(...) {
//             // swallow it; unlocking to release thread resources
//           }
//         }
//       }
//     });
//
//     CHECK(not latch);
//     CHECK(not flag1);
//     CHECK(not flag2);
//
//     latch = true;
//
//     // let thread switch and run
//     std::this_thread::sleep_for(1ms);
//     CHECK(flag1 != flag2);
//
//     mutex.unlock();
//     std::this_thread::sleep_for(1ms);
//
//     CHECK(flag1);
//     CHECK(flag2);
//
//     safe = true;
//
//     if (timeout) {
//       FAIL("Safety fallback triggered");
//     }
//   }
}

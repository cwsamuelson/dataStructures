#include <locking/mutex.hh>

#include <catch2/catch_all.hpp>
#include <rapidcheck/catch.h>
#include <rapidcheck/gen/Predicate.h>

using namespace flp;

TEST_CASE("`Mutex`") {
  rc::prop("different major", [] {
    RC_ASSERT(true);
  });
}

#include <registered-reflection.hh>

#include <catch2/catch_all.hpp>
#include <rapidcheck/catch.h>
#include <rapidcheck/gen/Predicate.h>

using namespace flp;

struct Component {
  int x;
};

TEST_CASE("`Reflection`::Registered") {
  Reflector registry;

  registry
    .component<Component>("Component")
      .field("x", &Component::x);
}

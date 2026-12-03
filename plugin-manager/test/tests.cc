#include <plugin-manager.hh>

#include <catch2/catch_all.hpp>

using namespace flp;

struct Service : PluginManager::Service {
  ~Service() noexcept = default;
  void build() override {}
};

TEST_CASE("`PluginManager`") {
  PluginManager plugin_manager;
  plugin_manager.add(std::make_shared<Service>());
  plugin_manager.thing();
}

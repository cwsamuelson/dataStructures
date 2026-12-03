#pragma once

#include <memory>
#include <vector>

namespace flp {

struct PluginManager {
  struct Service {
    virtual ~Service() noexcept = default;
    virtual void build() = 0;
  };

  void add(std::shared_ptr<Service> service) {
    services.push_back(std::move(service));
  }

  void thing() {
    for (const auto& service : services) {
      service->build();
    }
  }

  std::vector<std::shared_ptr<Service>> services;
};

} // namespace flp

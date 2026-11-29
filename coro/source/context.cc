#include "context.hh"

#include "fd-service.hh"

namespace flp {

Context::Context() {
  create_service<FDService>();
}

Context::Context(Context&& other) noexcept
  : ready_tasks(std::exchange(other.ready_tasks, {}))
{}

Context& Context::operator=(Context&& other) noexcept {
  if (this != &other) {
    clear();
    ready_tasks = std::exchange(other.ready_tasks, {});
  }
  return *this;
}

Context::~Context() {
  clear();
}

void Context::clear() {
  for (auto& handle : handles) {
    handle.destroy();
  }

  std::queue<Task> temp;
  ready_tasks.swap(temp);
}

void Context::poll() {
  while (not ready_tasks.empty()) {
    auto handle = ready_tasks.front();
    ready_tasks.pop();
    handle();
  }
}

void Context::run() {
  while (not ready_tasks.empty() or std::any_of(services.begin(), services.end(), [](const auto& pair) {
      auto&& [id, service_ptr] = pair;
      const auto& service = *service_ptr;

      return service.has_waiting();
    })) {
    while (not ready_tasks.empty()) {
      poll();
    }

    for (const auto& [id, service] : services) {
      service->poll();
    }
  }
}

void Context::post(std::coroutine_handle<> handle) {
  ready_tasks.emplace([=]() {
    if (not handle.done()) {
      handle.resume();
    }
  });
}

}

#pragma once

#include <error_help.hh>

#include <chrono>
#include <concepts>
#include <coroutine>
#include <functional>
#include <map>
#include <memory>
#include <queue>
#include <typeindex>
#include <vector>

namespace flp {

struct Context {
  struct Service {
    Context& context;

    Service(Context& ctx)
      : context(ctx)
    {}

    virtual ~Service() = default;

    virtual void poll() = 0;
    virtual bool has_waiting() const noexcept = 0;
    virtual void shutdown() = 0;
  };

  using Task = std::function<void()>;
  using ID = std::type_index;

  std::queue<Task> ready_tasks;
  std::map<ID, std::unique_ptr<Service>> services;
  std::vector<std::coroutine_handle<>> handles;

  Context();

  Context(const Context&) = delete;
  Context(Context&& other) noexcept;
  Context& operator=(const Context&) = delete;
  Context& operator=(Context&& other) noexcept;

  ~Context();

  template<std::derived_from<Service> Service, typename ...Args>
  Service& create_service(Args&& ...args) {
    const auto id = std::type_index(typeid(Service));

    if (not services.contains(id)) {
      services.emplace(id, std::make_unique<Service>(*this, std::forward<Args>(args)...));
    }

    return *static_cast<Service*>(services[id].get());
  }

  template<std::derived_from<Service> Service>
  [[nodiscard]]
  Service& get_service() {
    const auto id = std::type_index(typeid(Service));
    VERIFY(services.contains(id), "Attempt to use non-existant service");
    const auto it = services.find(id);
    return *static_cast<Service*>(it->second.get());
  }

  void clear();

  void poll();

  void run();

  void post(std::coroutine_handle<> handle);

  template<typename Functor>
    requires (not std::same_as<Functor, std::coroutine_handle<>>)
  void post(Functor&& functor) {
    ready_tasks.emplace(std::forward<Functor>(functor));
  }

  template<typename Handle>
  void spawn(Handle&& handle) {
    auto co_handle = std::forward<Handle>(handle).release();
    co_handle.promise().context = this;
    handles.push_back(co_handle);
    ready_tasks.emplace(co_handle);
  }
};

}

#pragma once

#include "context.hh"

#include <chrono>
#include <coroutine>
#include <map>

namespace flp {

struct FDService : Context::Service {
  using FD = int;

  std::coroutine_handle<> handle;
  std::map<FD, std::coroutine_handle<>> operations;

  FDService(Context& ctx);

  ~FDService();

  void register_fd(const std::chrono::steady_clock::duration duration, std::coroutine_handle<> handle);

  void register_fd(std::coroutine_handle<> handle);

  void poll() override;

  bool has_waiting() const noexcept override;

  void shutdown() override;
};

}

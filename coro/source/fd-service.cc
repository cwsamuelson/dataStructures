#include "fd-service.hh"

#include <poll.h>
#include <sys/epoll.h>
#include <sys/timerfd.h>

#include <unistd.h>

#include <vector>

namespace flp {

FDService::FDService(Context& ctx)
  : Context::Service(ctx)
{}

FDService::~FDService() {
  for (auto [fd, handle] : operations) {
    close(fd);
  }
}

void FDService::register_fd(const std::chrono::steady_clock::duration duration, std::coroutine_handle<> handle) {
  const auto seconds = std::chrono::duration_cast<std::chrono::seconds>(duration);
  const auto timer = timerfd_create(CLOCK_MONOTONIC, 0);
  itimerspec timer_spec {
    .it_interval = {
      .tv_sec = 0,
      .tv_nsec = 0,
    },
    .it_value = {
      .tv_sec = seconds.count(),
      .tv_nsec = 0,
    },
  };
  timerfd_settime(timer, 0, &timer_spec, nullptr);
  operations[timer] = handle;
}

void FDService::register_fd(std::coroutine_handle<> handle) {
  using namespace std::chrono_literals;
  register_fd(0s, handle);
}

void FDService::poll() {
  std::map<FD, std::coroutine_handle<>> file_handles;
  std::vector<pollfd> pfds;

  for (const auto& [fd, handle] : operations) {
    file_handles[fd] = handle;
    pfds.emplace_back(fd, POLLIN | POLLPRI | POLLRDHUP | POLLHUP, 0);
  }

  auto result = ::poll(pfds.data(), pfds.size(), 0);
  for (const auto& pfd : pfds) {
    if (pfd.revents != 0) {
      context.post(file_handles[pfd.fd]);
      operations.erase(pfd.fd);
    }
  }
}

bool FDService::has_waiting() const noexcept {
  return not operations.empty();
}

void FDService::shutdown() {
  operations.clear();
}

}

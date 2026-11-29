#include "get-context.hh"

namespace flp {

GetContext GetContext::Promise::get_return_object() noexcept {
  return {};
}

std::suspend_never GetContext::Promise::initial_suspend() noexcept { return {}; }

std::suspend_never GetContext::Promise::final_suspend() noexcept { return {}; }

void GetContext::Promise::return_void() noexcept {}

void GetContext::Promise::unhandled_exception() {}

bool GetContext::await_ready() const noexcept {
  return false;
}

Context& GetContext::await_resume() const noexcept {
  return *context;
}

GetContext get_context() {
  co_return;
}

}

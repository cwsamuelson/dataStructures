#include "get-cancel-token.hh"

namespace flp {

GetCancellationToken GetCancellationToken::Promise::get_return_object() noexcept {
  return {};
}

std::suspend_never GetCancellationToken::Promise::initial_suspend() noexcept { return {}; }

std::suspend_never GetCancellationToken::Promise::final_suspend() noexcept { return {}; }

void GetCancellationToken::Promise::return_void() noexcept {}

void GetCancellationToken::Promise::unhandled_exception() {}

bool GetCancellationToken::await_ready() const noexcept {
  return false;
}

CancellationToken& GetCancellationToken::await_resume() const noexcept {
  static CancellationToken token{};
  return token;
}

GetCancellationToken get_cancel_token() {
  co_return;
}

}

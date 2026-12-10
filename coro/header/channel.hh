#pragma once

#include <coroutine>

namespace flp {

template<typename Type>
struct Channel {
  struct ReadOp {
  };

  struct WriteOp {
  };

  bool is_open() const;
  void close();

  ReadOp read();
  WriteOp write(const Type&);
};

template<typename Type>
auto operator co_await(const typename Channel<Type>::ReadOp& op) {
  struct Awaitable {
    bool await_ready() const {
      return false;
    }

    void await_suspend(std::coroutine_handle<> handle) {
      // auto& service = context.get_service<FDService>();
      // service.register_fd(duration, handle);
    }

    void await_resume() const {
    }
  };

  return Awaitable {
  };
}

template<typename Type>
auto operator co_await(const typename Channel<Type>::WriteOp& op) {
  struct Awaitable {
    bool await_ready() const {
      return true;
    }

    void await_suspend(std::coroutine_handle<> handle) {
      // auto& service = context.get_service<FDService>();
      // service.register_fd(duration, handle);
    }

    void await_resume() const {
    }
  };

  return Awaitable {
  };
}

}

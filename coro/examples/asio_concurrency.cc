// Three ways to spread work across threads with Boost.Asio.
//   1. one io_context, N threads calling run()        (shared queue)
//   2. N io_contexts, round-robin executor             (queue per thread, no balancing)
//   3. N queues + work stealing (custom executor)      (queue per thread, balanced)
#include <boost/asio.hpp>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

namespace asio = boost::asio;
using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

// Pretend CPU work.
static void work(std::chrono::milliseconds d) { std::this_thread::sleep_for(d); }

// ---------------------------------------------------------------------------
// 1. Shared queue. io_context::run() is safe to call from many threads.
//    Handlers may run concurrently; protect shared state with strands.
//    (Asio already keeps a thread-private queue for work posted from inside a
//    handler, so contention is lower than "one locked queue" suggests.)
// ---------------------------------------------------------------------------
static void demo_shared_queue(unsigned n) {
  asio::io_context ctx{static_cast<int>(n)};  // concurrency hint
  for (int i = 0; i < 40; ++i) asio::post(ctx, [] { work(10ms); });
  std::vector<std::jthread> ts;
  for (unsigned i = 0; i < n; ++i) ts.emplace_back([&] { ctx.run(); });
}

// ---------------------------------------------------------------------------
// 2. io_context-per-thread + round-robin. (Same shape as Asio's HTTP server
//    example "io_context_pool".) Dispatch is blind to load.
// ---------------------------------------------------------------------------
class io_context_pool {
public:
  explicit io_context_pool(unsigned n) {
    for (unsigned i = 0; i < n; ++i) {
      ctxs_.push_back(std::make_unique<asio::io_context>(1));  // 1 = no locking needed
      guards_.emplace_back(asio::make_work_guard(*ctxs_.back()));
    }
    for (auto& c : ctxs_) threads_.emplace_back([&c] { c->run(); });
  }
  ~io_context_pool() {
    guards_.clear();  // let run() return once drained
  }
  asio::io_context::executor_type get_executor() {
    return ctxs_[next_++ % ctxs_.size()]->get_executor();
  }
private:
  std::vector<std::unique_ptr<asio::io_context>> ctxs_;
  std::vector<asio::executor_work_guard<asio::io_context::executor_type>> guards_;
  std::vector<std::jthread> threads_;  // declared last: joined first
  std::atomic<std::size_t> next_{0};
};

// ---------------------------------------------------------------------------
// 3. Work stealing. Asio doesn't ship one, so here is a minimal pool plus an
//    executor that Asio's post/dispatch/co_spawn accept.
//    Each worker: own deque (pop newest = cache-warm), steal oldest from others.
// ---------------------------------------------------------------------------
class ws_pool : public asio::execution_context {
  struct queue {
    std::mutex m;
    std::deque<std::move_only_function<void()>> q;
  };
public:
  class executor_type {
  public:
    explicit executor_type(ws_pool& p) : pool_(&p) {}
    template <class F> void execute(F&& f) const { pool_->submit(std::forward<F>(f)); }
    asio::execution_context& query(asio::execution::context_t) const noexcept { return *pool_; }
    // post()/co_spawn() ask for these; submit() never runs the task inline.
    static constexpr asio::execution::blocking_t::never_t query(asio::execution::blocking_t) noexcept { return {}; }
    executor_type require(asio::execution::blocking_t::never_t) const noexcept { return *this; }
    friend bool operator==(const executor_type&, const executor_type&) noexcept = default;
  private:
    ws_pool* pool_;
  };

  ws_pool(unsigned n, bool steal = true) : queues_(n), steal_(steal) {
    for (unsigned i = 0; i < n; ++i) queues_[i] = std::make_unique<queue>();
    for (unsigned i = 0; i < n; ++i) threads_.emplace_back([this, i] { worker(i); });
  }
  ~ws_pool() {
    wait_idle();
    stop_ = true;
    cv_.notify_all();
    threads_.clear();  // jthreads join
    shutdown();
  }

  executor_type get_executor() noexcept { return executor_type(*this); }

  // Push to a specific queue (used by the demo to create deliberate imbalance).
  void submit_to(unsigned i, std::move_only_function<void()> f) {
    pending_.fetch_add(1);
    { std::scoped_lock l(queues_[i]->m); queues_[i]->q.push_back(std::move(f)); }
    cv_.notify_one();
  }
  void submit(std::move_only_function<void()> f) {
    // From a worker: own queue (no contention in the common case).
    // From outside: round-robin.
    unsigned i = (tls_pool == this) ? tls_index : next_++ % queues_.size();
    submit_to(i, std::move(f));
  }
  void wait_idle() {
    std::unique_lock l(idle_m_);
    idle_cv_.wait(l, [&] { return pending_.load() == 0; });
  }

private:
  bool try_pop_own(unsigned i, std::move_only_function<void()>& out) {
    std::scoped_lock l(queues_[i]->m);
    if (queues_[i]->q.empty()) return false;
    out = std::move(queues_[i]->q.back()); queues_[i]->q.pop_back();
    return true;
  }
  bool try_steal(unsigned self, std::move_only_function<void()>& out) {
    const auto n = queues_.size();
    thread_local std::minstd_rand rng{std::random_device{}()};
    const auto start = rng() % n;
    for (std::size_t k = 0; k < n; ++k) {
      auto v = (start + k) % n;
      if (v == self) continue;
      std::unique_lock l(queues_[v]->m, std::try_to_lock);  // don't wait on a busy victim
      if (!l || queues_[v]->q.empty()) continue;
      out = std::move(queues_[v]->q.front()); queues_[v]->q.pop_front();  // oldest
      return true;
    }
    return false;
  }
  void worker(unsigned i) {
    tls_pool = this; tls_index = i;
    std::move_only_function<void()> task;
    while (true) {
      if (try_pop_own(i, task) || (steal_ && try_steal(i, task))) {
        task();
        task = {};
        if (pending_.fetch_sub(1) == 1) { std::scoped_lock l(idle_m_); idle_cv_.notify_all(); }
      } else {
        std::unique_lock l(cv_m_);
        if (stop_) return;
        cv_.wait_for(l, 1ms);  // simple; real code would use a proper parking protocol
      }
    }
  }

  std::vector<std::unique_ptr<queue>> queues_;
  bool steal_;
  std::atomic<std::size_t> next_{0}, pending_{0};
  std::atomic<bool> stop_{false};
  std::mutex cv_m_, idle_m_;
  std::condition_variable cv_, idle_cv_;
  std::vector<std::jthread> threads_;
  static inline thread_local ws_pool* tls_pool = nullptr;
  static inline thread_local unsigned tls_index = 0;
};

static double timed(auto&& f) {
  auto t0 = Clock::now(); f();
  return std::chrono::duration<double>(Clock::now() - t0).count();
}

// A coroutine bound to the stealing executor; each co_await post may resume
// on a different thread (so: no thread_local assumptions, no unsynchronised
// state shared between coroutines).
static asio::awaitable<void, ws_pool::executor_type> coro(std::atomic<int>& done) {
  for (int i = 0; i < 3; ++i) {
    work(5ms);
    co_await asio::post(co_await asio::this_coro::executor,
                        asio::use_awaitable_t<ws_pool::executor_type>{});
  }
  ++done;
}

int main() {
  const unsigned n = 4;
  std::printf("shared io_context, %u threads      : %.3fs\n", n, timed([&] { demo_shared_queue(n); }));

  // Skewed load: 1 huge task then 60 small ones, all landing on ONE queue.
  // (Worst case for blind dispatch: that queue's thread is the only one working.)
  auto skewed = [&](bool steal) {
    ws_pool pool(n, steal);
    return timed([&] {
      pool.submit_to(0, [] { work(200ms); });
      for (int i = 0; i < 60; ++i) pool.submit_to(0, [] { work(10ms); });
      pool.wait_idle();
    });
  };
  std::printf("skewed, no stealing               : %.3fs\n", skewed(false));
  std::printf("skewed, work stealing             : %.3fs\n", skewed(true));

  {  // Round-robin pool: balanced only when tasks are uniform.
    double t = timed([&] {
      io_context_pool p(n);
      for (int i = 0; i < 40; ++i) asio::post(p.get_executor(), [] { work(10ms); });
    });
    std::printf("round-robin io_context pool       : %.3fs\n", t);
  }

  {  // Coroutines on the stealing pool.
    std::atomic<int> done{0};
    ws_pool pool(n);
    for (int i = 0; i < 16; ++i) asio::co_spawn(pool.get_executor(), coro(done), asio::detached);
    pool.wait_idle();
    std::printf("coroutines finished               : %d/16\n", done.load());
  }
}

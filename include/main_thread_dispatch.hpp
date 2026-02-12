#pragma once

#include <condition_variable>
#include <cstdint>
#include <functional>
#include <future>
#include <mutex>
#include <queue>

namespace xwasm {

class MainThreadDispatch {
public:
  using Job = std::function<void()>;

  void set_main_thread();
  bool is_main_thread() const;

  // Fire-and-forget; safe from any thread.
  void post(Job job);

  // Synchronous RPC to main thread; blocks caller until completion.
  // If already on main thread, runs inline.
  template <typename Fn>
  auto call_sync(Fn&& fn) -> decltype(fn()) {
    using R = decltype(fn());
    if (is_main_thread()) {
      return fn();
    }

    auto promise = std::make_shared<std::promise<R>>();
    auto fut = promise->get_future();

    post([promise, f = std::forward<Fn>(fn)]() mutable {
      try {
        if constexpr (std::is_void_v<R>) {
          f();
          promise->set_value();
        } else {
          promise->set_value(f());
        }
      } catch (...) {
        promise->set_exception(std::current_exception());
      }
    });

    return fut.get();
  }

  // Called from X-Plane main thread (flight loop callback) to execute queued jobs.
  void drain(std::size_t max_jobs = 1024);

private:
  mutable std::mutex mu_;
  std::queue<Job> q_;
  std::thread::id main_tid_{};
};

MainThreadDispatch& dispatch();

} // namespace xwasm

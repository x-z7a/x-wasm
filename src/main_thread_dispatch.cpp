#include "main_thread_dispatch.hpp"

#include <thread>

namespace xwasm {

void MainThreadDispatch::set_main_thread() { main_tid_ = std::this_thread::get_id(); }

bool MainThreadDispatch::is_main_thread() const { return std::this_thread::get_id() == main_tid_; }

void MainThreadDispatch::post(Job job) {
  std::scoped_lock lk(mu_);
  q_.push(std::move(job));
}

void MainThreadDispatch::drain(std::size_t max_jobs) {
  std::size_t count = 0;
  while (count < max_jobs) {
    Job job;
    {
      std::scoped_lock lk(mu_);
      if (q_.empty()) break;
      job = std::move(q_.front());
      q_.pop();
    }
    if (job) job();
    ++count;
  }
}

MainThreadDispatch& dispatch() {
  static MainThreadDispatch g;
  return g;
}

} // namespace xwasm

#ifndef GRAPH_FLOW_CORE_PARALLEL_H
#define GRAPH_FLOW_CORE_PARALLEL_H

#include <algorithm>
#include <atomic>
#include <exception>
#include <mutex>
#include <thread>
#include <vector>

namespace GraphFlow::Core {
/**
 * \brief Calls body(i) for every i in [0, n) using at most nThreads threads.
 *
 * Returns once all calls are done. If some of them throw, the first exception
 * is rethrown to the caller.
 */
template <class TBody>
void parallelFor(size_t n, int nThreads, const TBody& body) {
  std::atomic<size_t> next{0};
  std::exception_ptr error;
  std::mutex errorMutex;

  auto work = [&]() {
    try {
      for (size_t i = next++; i < n; i = next++) body(i);
    } catch (...) {
      std::lock_guard<std::mutex> lock(errorMutex);
      if (!error) error = std::current_exception();
    }
  };

  std::vector<std::thread> threads(
      std::min(n, static_cast<size_t>(std::max(nThreads, 1))));
  for (auto& t : threads) t = std::thread(work);
  for (auto& t : threads) t.join();

  if (error) std::rethrow_exception(error);
}
}  // namespace GraphFlow::Core

#endif  // GRAPH_FLOW_CORE_PARALLEL_H

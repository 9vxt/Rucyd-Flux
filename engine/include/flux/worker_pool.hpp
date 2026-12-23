#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

namespace flux {

/// Reusable pool of worker threads.
///
/// The calling thread participates in each parallelFor call, so threadCount()
/// is the total number of workers including the caller. Threads are created
/// once in the constructor and reused until destruction.
///
/// parallelFor splits [0, count) into contiguous slices, one per worker, and
/// calls fn(begin, end, workerIndex). The same input always produces the same
/// slices, so a caller that only reads and writes per-index data keeps a
/// deterministic result. Calls are blocking and must not be nested or started
/// concurrently from several threads.
class WorkerPool {
public:
    /// Throws std::invalid_argument when threadCount is 0.
    explicit WorkerPool(std::size_t threadCount);
    ~WorkerPool();

    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;
    WorkerPool(WorkerPool&&) = delete;
    WorkerPool& operator=(WorkerPool&&) = delete;

    [[nodiscard]] std::size_t threadCount() const noexcept;

    /// Calls fn(begin, end, workerIndex) for each worker slice of [0, count).
    /// With threadCount() == 1 or count == 0, fn runs directly on the caller.
    void parallelFor(std::size_t count,
                     const std::function<void(std::size_t, std::size_t, std::size_t)>& fn);

private:
    void workerLoop(std::size_t workerIndex);

    std::size_t threadCount_;
    std::vector<std::thread> workers_;
    std::mutex mutex_;
    std::condition_variable wake_;
    std::condition_variable done_;
    std::uint64_t generation_{0};
    std::size_t pending_{0};
    const std::function<void(std::size_t, std::size_t, std::size_t)>* task_{nullptr};
    std::size_t count_{0};
    std::exception_ptr error_{nullptr};
    bool stop_{false};
};

}  // namespace flux

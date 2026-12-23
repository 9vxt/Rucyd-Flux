#include "flux/worker_pool.hpp"

#include <stdexcept>

namespace flux {

WorkerPool::WorkerPool(std::size_t threadCount) : threadCount_(threadCount) {
    if (threadCount_ == 0) {
        throw std::invalid_argument("WorkerPool threadCount must be at least 1");
    }
    workers_.reserve(threadCount_ - 1);
    try {
        for (std::size_t i = 1; i < threadCount_; ++i) {
            workers_.emplace_back(&WorkerPool::workerLoop, this, i);
        }
    } catch (...) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            stop_ = true;
            ++generation_;
        }
        wake_.notify_all();
        for (std::thread& worker : workers_) {
            if (worker.joinable()) {
                worker.join();
            }
        }
        throw;
    }
}

WorkerPool::~WorkerPool() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
        ++generation_;
    }
    wake_.notify_all();
    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}

std::size_t WorkerPool::threadCount() const noexcept {
    return threadCount_;
}

void WorkerPool::parallelFor(
    std::size_t count,
    const std::function<void(std::size_t, std::size_t, std::size_t)>& fn) {
    if (count == 0) {
        return;
    }
    if (threadCount_ == 1 || count < threadCount_) {
        fn(0, count, 0);
        return;
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        task_ = &fn;
        count_ = count;
        error_ = nullptr;
        pending_ = threadCount_ - 1;
        ++generation_;
    }
    wake_.notify_all();

    // Slice for worker index 0 is the calling thread.
    const std::size_t mainEnd = (count * 1) / threadCount_;
    try {
        if (mainEnd > 0) {
            fn(0, mainEnd, 0);
        }
    } catch (...) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!error_) {
            error_ = std::current_exception();
        }
    }

    std::exception_ptr failure;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        done_.wait(lock, [this] { return pending_ == 0; });
        task_ = nullptr;
        count_ = 0;
        failure = error_;
        error_ = nullptr;
    }
    if (failure) {
        std::rethrow_exception(failure);
    }
}

void WorkerPool::workerLoop(std::size_t workerIndex) {
    std::uint64_t seen = 0;
    for (;;) {
        const std::function<void(std::size_t, std::size_t, std::size_t)>* task = nullptr;
        std::size_t count = 0;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this, seen] { return stop_ || generation_ != seen; });
            if (stop_) {
                return;
            }
            seen = generation_;
            task = task_;
            count = count_;
        }
        try {
            if (task != nullptr) {
                const std::size_t begin = (count * workerIndex) / threadCount_;
                const std::size_t end = (count * (workerIndex + 1)) / threadCount_;
                if (begin < end) {
                    (*task)(begin, end, workerIndex);
                }
            }
        } catch (...) {
            std::lock_guard<std::mutex> lock(mutex_);
            if (!error_) {
                error_ = std::current_exception();
            }
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (pending_ > 0 && --pending_ == 0) {
                done_.notify_one();
            }
        }
    }
}

}  // namespace flux
